// Nintendo Switch (homebrew, libnx) parts of the frontend. See switch_platform.h.
#ifdef __SWITCH__
#include "switch_platform.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <set>
#include <string>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <switch.h>
#include <zlib.h>

#include "testrun.h"
// (stb_image's code here, for the game list's pictures: only JPEG and PNG.)
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "thirdparty/stb_image.h"
#undef STB_IMAGE_IMPLEMENTATION
#include "launcher.h"
#include "rom_music.h"
#include "ui_lang_sdl.h"
#include "controls.h"
#include "switch_layout.h"
#ifdef SSR_GBA
#include <map>
#include "gba_games.h" // Pokemon GBA Widescreen, built in: its GBA games (CMakeLists.txt, SSR_GBA_DIR)
#include "gba_host_ui.h"
#include "gba_ra.h"    // RetroAchievements for those games, the same account as the DS games
#endif
#ifdef SSR_ALL_GAMES
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include "thirdparty/stb_image_write.h"
#include "switch_forwarder.h"
#include "cover_fetch.h"
#ifdef SSR_UPDATER
#include "updater.h"
#endif
#endif
#ifdef SSR_PC_ART
// The game list's pictures built into the program (pc_art.cpp, CMakeLists.txt: SSR_PC_ART).
namespace PcLauncher { const unsigned char* BuiltInArt(const char* code, size_t& size); }
#endif

// How many chunks the program's SoulSilver tables have: none in a build for the Black games only.
extern const uint32_t rc_num_chunks;
bool rc_portable_knows(const char code[4]); // (runtime/recomp_api.h)

namespace Achievements
{
void ShutdownNetwork();
}

extern "C" void userAppExit(void)
{
    Achievements::ShutdownNetwork();
}

namespace SwitchPlatform
{
namespace
{
std::vector<std::string> g_args;
std::vector<char*> g_argv;
// A test run from test.txt (testrun.h), and the .nro to start again for the next one.
TestRun::State g_test;
std::string g_self, g_rootDir;

// Owns native Nintendo Switch audout playback on a background thread while PickGame is on
// screen and tears it down completely before handing off to the main emulator SDL audio loop.
struct MusicAudioSession
{
    static int ParseVolume(const std::string& s)
    {
        return s.empty() ? 100 : std::clamp(atoi(s.c_str()), 0, 100);
    }

    static constexpr int kBufCount = 2;
    static constexpr size_t kBufFrames = 1024;
    static constexpr size_t kBufBytes = kBufFrames * 4;
    static_assert(kBufBytes % 0x1000 == 0 && (kBufCount * kBufBytes) % 0x1000 == 0,
                  "Switch audout buffers must stay 4 KB aligned");

    RomMusic::Player player;
    std::mutex mtx;
    std::atomic<bool> quit{false};
    bool audoutReady = false;
    bool threadStarted = false;
    Thread audioThread{};
    uint8_t* pool = nullptr;
    AudioOutBuffer bufs[kBufCount]{};
    int pendingIdx = -1;
    int loadedIdx = -1;
    int failedIdx = -1;
    int settleFrames = 0;
    int lastVolPct = -1;
    float bands[RomMusic::Player::kBandCount] = {};
    bool bandsActive = false;

    static void AudioThreadMain(void* arg)
    {
        static_cast<MusicAudioSession*>(arg)->AudioLoop();
    }

    void FillBuffer(AudioOutBuffer& buf)
    {
        int16_t* dst = static_cast<int16_t*>(buf.buffer);
        {
            std::lock_guard<std::mutex> lock(mtx);
            // Mix zeroes output and decays band meters automatically when paused or muted.
            player.Mix(dst, (int)kBufFrames);
        }
        armDCacheFlush(buf.buffer, kBufBytes);
    }

    void AudioLoop()
    {
        FillBuffer(bufs[0]);
        if (R_FAILED(audoutAppendAudioOutBuffer(&bufs[0]))) return;
        int cur = 1;
        while (!quit.load(std::memory_order_acquire))
        {
            FillBuffer(bufs[cur]);
            AudioOutBuffer* released = nullptr;
            if (R_FAILED(audoutPlayBuffer(&bufs[cur], &released))) break;
            if (released == &bufs[0]) cur = 0;
            else if (released == &bufs[1]) cur = 1;
            else cur ^= 1;
        }
    }

    MusicAudioSession(bool enable, int initialVol)
    {
        player.SetVolume(initialVol);
        if (!enable) return;
        const Result initRc = audoutInitialize();
        if (R_FAILED(initRc))
        {
            fprintf(stderr, "[music] audoutInitialize failed: 0x%x\n", (unsigned)initRc);
            return;
        }
        const Result startRc = audoutStartAudioOut();
        if (R_FAILED(startRc))
        {
            fprintf(stderr, "[music] audoutStartAudioOut failed: 0x%x\n", (unsigned)startRc);
            audoutExit();
            return;
        }
        // Horizon audout requires 4 KB-aligned buffers; newlib provides aligned_alloc (not posix_memalign).
        void* mem = aligned_alloc(0x1000, (size_t)kBufCount * kBufBytes);
        if (!mem)
        {
            fprintf(stderr, "[music] aligned audio buffer alloc failed\n");
            audoutStopAudioOut();
            audoutExit();
            return;
        }
        pool = static_cast<uint8_t*>(mem);
        memset(pool, 0, (size_t)kBufCount * kBufBytes);
        for (int i = 0; i < kBufCount; i++)
        {
            bufs[i].next = nullptr;
            bufs[i].buffer = pool + (size_t)i * kBufBytes;
            bufs[i].buffer_size = kBufBytes;
            bufs[i].data_size = kBufBytes;
            bufs[i].data_offset = 0;
        }
        audoutReady = true;
        quit.store(false, std::memory_order_release);
        if (R_SUCCEEDED(threadCreate(&audioThread, AudioThreadMain, this, nullptr, 0x20000, 0x2B, -2)))
        {
            if (R_SUCCEEDED(threadStart(&audioThread))) threadStarted = true;
            else threadClose(&audioThread);
        }
        AudioOutState state = AudioOutState_Stopped;
        (void)audoutGetAudioOutState(&state);
        fprintf(stderr, "[music] audout started (rate=%u ch=%u state=%u thread=%d)\n",
                (unsigned)audoutGetSampleRate(), (unsigned)audoutGetChannelCount(),
                (unsigned)state, (int)threadStarted);
    }

    ~MusicAudioSession() { Shutdown(); }

    void Shutdown()
    {
        quit.store(true, std::memory_order_release);
        if (threadStarted)
        {
            threadWaitForExit(&audioThread);
            threadClose(&audioThread);
            threadStarted = false;
        }
        if (audoutReady)
        {
            audoutStopAudioOut();
            audoutExit();
            audoutReady = false;
        }
        if (pool)
        {
            free(pool);
            pool = nullptr;
        }
        {
            std::lock_guard<std::mutex> lock(mtx);
            player.Clear();
        }
        bandsActive = false;
    }

    void Update(const std::vector<Launcher::Game>& games, int selectedIdx, int volPct)
    {
        if (volPct != lastVolPct)
        {
            std::lock_guard<std::mutex> lock(mtx);
            player.SetVolume(volPct);
            lastVolPct = volPct;
        }

        const int targetIdx = (selectedIdx >= 0 && selectedIdx < (int)games.size() &&
                               !games[selectedIdx].comingSoon && !games[selectedIdx].rom.empty())
                            ? selectedIdx : -1;

        if (targetIdx != pendingIdx)
        {
            pendingIdx = targetIdx;
            failedIdx = -1;
            settleFrames = 9; // ~150 ms debounce so fast carousel scrolling stays fluid
            if (targetIdx != loadedIdx)
            {
                {
                    std::lock_guard<std::mutex> lock(mtx);
                    player.Clear();
                }
                bandsActive = false;
                std::fill(std::begin(bands), std::end(bands), 0.0f);
            }
        }

        if (pendingIdx != loadedIdx)
        {
            if (settleFrames > 0) --settleFrames;
            if (settleFrames == 0)
            {
                loadedIdx = pendingIdx;
                if (loadedIdx >= 0 && volPct > 0)
                {
                    RomMusic::Player nextPlayer;
                    nextPlayer.SetVolume(volPct);
                    const bool ok = nextPlayer.LoadFromRom(games[loadedIdx].rom, games[loadedIdx].platform, games[loadedIdx].code);
                    if (!ok) failedIdx = loadedIdx;
                    fprintf(stderr, "[music] %s (%s): %s\n", games[loadedIdx].code.c_str(),
                            games[loadedIdx].platform == 1 ? "GBA" : "NDS", ok ? "loaded" : "no audio track");
                    std::lock_guard<std::mutex> lock(mtx);
                    player = std::move(nextPlayer);
                }
                else
                {
                    std::lock_guard<std::mutex> lock(mtx);
                    player.Clear();
                }
            }
        }
        else if (loadedIdx >= 0 && loadedIdx != failedIdx && volPct > 0)
        {
            bool needLoad = false;
            {
                std::lock_guard<std::mutex> lock(mtx);
                needLoad = !player.IsLoaded();
            }
            if (needLoad)
            {
                RomMusic::Player nextPlayer;
                nextPlayer.SetVolume(volPct);
                const bool ok = nextPlayer.LoadFromRom(games[loadedIdx].rom, games[loadedIdx].platform, games[loadedIdx].code);
                if (!ok) failedIdx = loadedIdx;
                fprintf(stderr, "[music] %s (%s): %s\n", games[loadedIdx].code.c_str(),
                        games[loadedIdx].platform == 1 ? "GBA" : "NDS", ok ? "loaded" : "no audio track");
                std::lock_guard<std::mutex> lock(mtx);
                if (!player.IsLoaded()) player = std::move(nextPlayer);
            }
        }

        {
            std::lock_guard<std::mutex> lock(mtx);
            if (volPct <= 0 || !player.IsLoaded())
            {
                bandsActive = false;
                for (float& b : bands) b *= 0.80f;
                return;
            }
            if (!threadStarted)
            {
                int16_t dummy[kBufFrames * 2];
                player.Mix(dummy, (int)kBufFrames);
            }
            player.GetBands(bands, bandsActive);
        }
    }
};

// Shows a message on the console's screen until + is pressed. Used only before SDL starts.
void ShowMessage(const std::string& text)
{
    fprintf(stderr, "%s\n", text.c_str());
    fflush(stderr);
    consoleInit(nullptr);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    const char* footer = (UiLang::lang == 1)
        ? "  Pulsa + para volver al Homebrew Menu."
        : "  Press + to return to the Homebrew Menu.";
    printf("\n  NoSplitNX\n\n%s\n\n%s\n", text.c_str(), footer);
    while (appletMainLoop())
    {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & HidNpadButton_Plus) break;
        consoleUpdate(nullptr);
    }
    consoleExit(nullptr);
}

// The program's romfs (the Black games' function tables), mounted on demand and unmounted before
// self-update swaps the running .nro on sdmc:/.
static bool g_romfsMounted = false;
bool RomfsReady()
{
    if (!g_romfsMounted) g_romfsMounted = R_SUCCEEDED(romfsInit());
    return g_romfsMounted;
}
void RomfsClose()
{
    if (g_romfsMounted)
    {
        romfsExit();
        g_romfsMounted = false;
    }
}

// Whether this build plays a game: SoulSilver and HeartGold need the program's own tables, the
// Black games and Platinum a function table (the player's own funcs.txt beside the game, or the
// build's).
bool Playable(const Launcher::Game& g)
{
    if (g.platform == Launcher::GBA || g.platform == Launcher::GB) return true; // (any GBA / GB / GBC game plays)
    if (!g.known) return false;
    const char* hackBase = Launcher::HackBaseCode(g.code);
    if (IsGame(g.code, "IPGE") || IsGame(g.code, "IPKE") || (hackBase && (!strcmp(hackBase, "IPGE") || !strcmp(hackBase, "IPKE"))))
        return rc_num_chunks > 0 && rc_portable_knows(g.code.c_str());
    struct stat st;
    if (stat((g.folder + "/funcs.txt").c_str(), &st) == 0) return true;
    if (!RomfsReady()) return false;
    if (stat(("romfs:/funcs/" + g.code + ".txt").c_str(), &st) == 0) return true;
    if (stat(("romfs:/funcs/" + BaseGameCode(g.identity.build ? g.identity.familyCode : g.code) + ".txt").c_str(), &st) == 0) return true;
    if (hackBase && stat(("romfs:/funcs/" + std::string(hackBase) + ".txt").c_str(), &st) == 0) return true;
    return false;
}

// The settings: config/settings.cfg inside the app's root folder (migrating legacy root files).
std::string SettingsPath(const std::string& dir)
{
    const SwitchLayout::Paths p = SwitchLayout::MakePaths(dir);
    struct stat cst;
    if (stat(p.settingsCfg.c_str(), &cst) != 0)
    {
        for (const std::string& legacy : { dir + "/settings.cfg", dir + "/ssrecomp.cfg" })
        {
            if (stat(legacy.c_str(), &cst) == 0)
            {
                mkdir(p.config.c_str(), 0777);
                rename(legacy.c_str(), p.settingsCfg.c_str());
                break;
            }
        }
    }
    return p.settingsCfg;
}

#ifdef SSR_ALL_GAMES
std::string UpperAscii(std::string s)
{
    for (char& c : s) c = (char)toupper((unsigned char)c);
    return s;
}

std::string ForwarderSlug(const std::string& path)
{
    const size_t slash = path.find_last_of('/');
    const size_t dot = path.find_last_of('.');
    const size_t start = (slash == std::string::npos) ? 0 : slash + 1;
    const size_t end = (dot != std::string::npos && dot > start) ? dot : path.size();
    std::string out;
    bool dash = true;
    for (size_t i = start; i < end && out.size() < 48; i++)
    {
        const unsigned char ch = (unsigned char)path[i];
        if (isalnum(ch)) { out += (char)toupper(ch); dash = false; }
        else if (!dash) { out += '-'; dash = true; }
    }
    while (!out.empty() && out.back() == '-') out.pop_back();
    return out;
}

std::string ForwarderKey(const Launcher::Game& g, std::vector<std::string>& used)
{
    std::string base = UpperAscii(g.code);
    if (g.hack && (base.size() <= 4 || base.compare(0, 4, "GBA-") != 0))
    {
        const std::string slug = ForwarderSlug(g.rom);
        base += slug.empty() ? "-HACK" : "-" + slug;
    }
    if (base.empty()) base = "GAME";
    std::string key = base;
    for (int n = 2; std::find(used.begin(), used.end(), key) != used.end(); n++)
        key = base + "-" + std::to_string(n);
    used.push_back(key);
    return key;
}

// The game's picture as the HOME Menu's icon: a 256x256 JPEG (over the list's dark grey where
// the picture is see-through, as a DS icon is; falls back to the cartridge tile for ROM hacks
// or GBA ROMs without a custom cover).
std::vector<uint8_t> IconJpeg(const Launcher::Game& g)
{
    std::vector<uint32_t> px = Launcher::GamePicture(g, 256);
    if (px.empty())
    {
        Canvas card;
        card.Resize(256, 256);
        std::fill(card.px.begin(), card.px.end(), 0xFF121826u);
        Launcher::DrawCartridgeCase(card, 0, 0, 256, 256, g.platform, g.hasIcon ? g.icon : nullptr,
                                    g.code, g.name, 2, false, true);
        px = std::move(card.px);
    }
    std::vector<uint8_t> rgb((size_t)256 * 256 * 3);
    for (size_t i = 0; i < px.size(); i++)
    {
        const uint32_t p = px[i], a = p >> 24;
        for (int c = 0; c < 3; c++)
        {
            const uint32_t v = (p >> (16 - 8 * c)) & 255;
            rgb[i * 3 + c] = (uint8_t)((v * a + 0x1c * (255 - a)) / 255);
        }
    }
    std::vector<uint8_t> jpeg;
    stbi_write_jpg_to_func([](void* ctx, void* data, int size) {
        auto* out = (std::vector<uint8_t>*)ctx;
        out->insert(out->end(), (uint8_t*)data, (uint8_t*)data + size);
    }, &jpeg, 256, 256, 3, rgb.data(), 92);
    return jpeg;
}

// HOME MENU ICONS (the settings page): one HOME Menu entry per game in the list, each starting
// this program with "--game CODE" (switch_forwarder.cpp). What came of it, for the page.
std::string InstallHomeIcons(const std::vector<Launcher::Game>& games)
{
    if (g_self.empty()) return "FAILED: NO PROGRAM PATH";
    std::vector<SwitchForwarder::Entry> entries;
    std::vector<std::string> done;
    const std::string dir = !g_rootDir.empty() ? g_rootDir : SwitchLayout::ResolveRootDir(g_self.c_str());
    for (const Launcher::Game& g : games)
    {
        if (!Playable(g)) continue;
        const std::string key = ForwarderKey(g, done);
        SwitchForwarder::Entry e;
        const Launcher::KnownGame* k = !g.hack ? Launcher::Known(g.code) : nullptr;
        e.name = k ? k->name : Launcher::TitleCase(g.name);
        e.args = "--game " + key;
        // The icon: the player's own picture (icons/<code|stem> or beside the ROM) if there is one,
        // else the box art built into the program for standard releases, else the DS banner icon or
        // cartridge tile (never skipping GBA games or ROM hacks).
        Launcher::Game pic = g;
        if (pic.art.empty()) Launcher::FindArt(pic, dir);
#ifdef SSR_PC_ART
        size_t size = 0;
        std::vector<uint32_t> art;
        if (pic.art.empty() && !g.hack)
            if (const unsigned char* data = PcLauncher::BuiltInArt(g.code.c_str(), size))
                if (Launcher::LoadArt(data, size, art)) pic.art = art;
#endif
        e.icon = IconJpeg(pic);
        if (e.icon.empty()) continue;
        // (For checking: the icons also written to a forwarder-debug folder beside the program, if there.)
        const std::string debugDir = dir + "/forwarder-debug";
        struct stat ds;
        if (stat(debugDir.c_str(), &ds) == 0)
            if (FILE* f = fopen((debugDir + "/" + key + ".jpg").c_str(), "wb"))
            {
                fwrite(e.icon.data(), 1, e.icon.size(), f);
                fclose(f);
            }
        entries.push_back(std::move(e));
    }
    if (entries.empty()) return "NO GAMES TO ADD";
    {
        const std::string debugDir = dir + "/forwarder-debug";
        struct stat ds;
        SwitchForwarder::SetDebugFolder(stat(debugDir.c_str(), &ds) == 0 ? debugDir : "");
    }
    // The forwarder's parts are in the romfs, mounted the first time something needs it: the list
    // mounts it only to look for a game's function table, which it did not need with only
    // SoulSilver and HeartGold, or games with their own funcs.txt (then: THIS BUILD HAS NO
    // FORWARDER).
    if (!RomfsReady()) fprintf(stderr, "[switch] the program's romfs could not be mounted\n");
    std::string error;
    const int made = SwitchForwarder::Install(g_self, entries, error);
    fprintf(stderr, "[switch] HOME Menu icons: %d of %d%s%s\n", made, (int)entries.size(), error.empty() ? "" : ", ", error.c_str());
    // (Short, as the row has room for: the longer "8 ON THE HOME MENU" ran over the row's name.
    // What went wrong is in game.log, above. Each said in the list's language: "8" + " ADDED".)
    if (made == (int)entries.size()) return std::to_string(made) + " ADDED";
    if (made > 0) return "SOME FAILED (SEE GAME.LOG)";
    return "FAILED (SEE GAME.LOG)";
}
#endif

// The game list (launcher.h) on the screen until a game is chosen: its index, or -1 for +.
// Shown with libnx's framebuffer, before the game's own window exists.
// autoFrames > 0: the list is shown that many frames and the selected game played (test runs:
// "arg --show-list" in test.txt, to time a game started after the list).
// cfgPath: the settings file, for the settings page (Y).
int PickGame(std::vector<Launcher::Game>& games, int selected, const std::string& cfgPath,
             const std::string& rootDir = "", int autoFrames = 0)
{
    Framebuffer fb;
    if (R_FAILED(framebufferCreate(&fb, nwindowGetDefault(), 1280, 720, PIXEL_FORMAT_RGBA_8888, 2))) return selected;
    framebufferMakeLinear(&fb);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    Canvas canvas;
    canvas.Resize(1280, 720);
    // The touch screen (handheld): SETTINGS at the right of the title band, BACK at its left in
    // the settings, as on a PC or a phone (pc_launcher.cpp). A tap counts as the finger lifts.
    hidInitializeTouchScreen();
    bool touching = false, touchMoved = false;
    int touchX = 0, touchY = 0, touchStartX = 0, touchStartY = 0, touchLastX = 0, touchLastY = 0;
    bool followScroll = true;
    // SETTINGS or the tabs chosen with the D-pad: up from the first row of games the tabs (left
    // and right change the tab), up again SETTINGS.
    bool onSettings = false, onTabs = false;
    // The tab shown (ALL first, the list opens on it), how far down it is scrolled; selected: a
    // game in that tab, or -1 when it has none (Launcher::MakeView, Step).
    int tab = 0, scroll = 0, held = 0, result = -1;
    auto view = [&]() { return Launcher::MakeView(canvas, games, tab); };
    bool guide = false; // the settings page (Launcher::SettingsPage)
    Launcher::SettingsPage page;
    // The buttons changed in KEYS AND BUTTONS (controls.h): the list follows them (A plays, Y the
    // settings, B leaves), and the settings page's CONTROLS changes them here too. A controller's
    // buttons by their labels, as main.cpp reads them on the Switch (Controls::IN_*).
    Controls::Bindings ctl;
    ctl.Load(cfgPath);
    auto mask = [](int in) -> u64 {
        static const u64 m[Controls::IN_COUNT] = { HidNpadButton_A, HidNpadButton_B, HidNpadButton_X, HidNpadButton_Y,
            HidNpadButton_Minus, 0, HidNpadButton_Plus, HidNpadButton_StickL, HidNpadButton_StickR, HidNpadButton_L,
            HidNpadButton_R, HidNpadButton_Up, HidNpadButton_Down, HidNpadButton_Left, HidNpadButton_Right,
            HidNpadButton_ZL, HidNpadButton_ZR };
        return in >= 0 && in < Controls::IN_COUNT ? m[in] : 0;
    };
    auto action = [&](int a) { return mask(ctl.Pad(a, true)); };
    bool keysOpen = false;
    int keysCapture = -1;
    u64 keysUntil = 0;
    Menu keysMenu;
    Menu choiceMenu;
    std::string choiceTitle;
    MusicAudioSession music(autoFrames == 0, MusicAudioSession::ParseVolume(Launcher::ConfigValue(cfgPath, "volume")));
    auto keysBuild = [&]() {
        keysMenu.items.clear();
        for (int a = 0; a < Controls::COUNT; a++)
            keysMenu.items.push_back({ Controls::ActionName(a), keysCapture == a ? "PRESS A BUTTON" : Controls::InputName(ctl.Pad(a, true)) });
        keysMenu.items.push_back({ "RESET ALL", "" });
        keysMenu.items.push_back({ "BACK", "" });
    };
    std::string note;
    std::string modalTitle, modalMsg, modalDetail;
    int shown = 0;
#ifdef SSR_ALL_GAMES
    bool installIcons = false; // (HOME MENU ICONS chosen: done after INSTALLING is on the screen)
    bool downloadCovers = false; // (DOWNLOAD COVERS chosen: runs after status modal appears)
#ifdef SSR_UPDATER
    bool updateWork = false; // (CHECK FOR UPDATES: done after CHECKING... is on the screen)
    bool launchCheck = false; // (Once, after the list's first picture is on the screen)
    bool updateAsked = false;
    bool modalProgress = false;
    unsigned updateSeen = 0;
    Menu updateMenu;
#endif
#endif
    // The list's look (GAME LIST on the settings page: COLOUR, and BACKGROUND, a picture in
    // icons/ or the app root), read again when one of them changes.
    const std::string listDir = !rootDir.empty() ? rootDir : cfgPath.substr(0, cfgPath.find_last_of('/'));
    Launcher::Theme theme;
    Launcher::Background background;
    UiLang::DetectSystem();
    Launcher::LoadLook(cfgPath, listDir, theme, background);
    std::vector<uint32_t> presentRow(1280);
    auto presentFrame = [&]() {
        u32 stride;
        if (u32* out = (u32*)framebufferBegin(&fb, &stride))
        {
            const size_t dstStride = stride / 4;
            uint32_t* tmp = presentRow.data();
            for (int y = 0; y < 720; y++)
            {
                const uint32_t* src = &canvas.px[(size_t)y * 1280];
                // Convert ARGB in L1 cache and burst-copy into Switch WC framebuffer via memcpy.
                for (int x = 0; x < 1280; x++)
                {
                    const uint32_t p = src[x];
                    tmp[x] = 0xFF000000u | ((p & 0xFFu) << 16) | (p & 0xFF00u) | ((p >> 16) & 0xFFu);
                }
                memcpy(out + (size_t)y * dstStride, tmp, 1280 * sizeof(uint32_t));
            }
            framebufferEnd(&fb);
        }
    };
    auto drawBackdrop = [&]() {
        if (guide)
        {
            page.Draw(canvas, page.group < 0 ? "UP / DOWN: CHOOSE    A: OPEN    B: BACK"
                                             : "UP / DOWN: CHOOSE    LEFT / RIGHT / A: CHANGE    B: BACK", theme);
        }
        else Launcher::Draw(canvas, games, tab, onSettings || onTabs ? -1 : selected, scroll, note, std::string(), theme, followScroll, onTabs,
                            music.bandsActive ? music.bands : nullptr);
    };
    auto showStatusModal = [&](const std::string& title, const std::string& msg, const std::string& detail,
                               const std::string& hint, bool busy, int progressPct = -1) {
        drawBackdrop();
        Launcher::DrawStatusModal(canvas, title, msg, detail, hint, busy, progressPct, theme);
        presentFrame();
    };
#ifdef SSR_UPDATER
    auto onUpdaterStatus = [&](const Updater::Status& st) {
        if (!modalProgress) return;
        const bool busy = (st.state == Updater::State::Checking || st.state == Updater::State::Downloading);
        std::string detail;
        if (st.state == Updater::State::Downloading) detail = "PLEASE WAIT...";
        else if (!st.page.empty() && st.state == Updater::State::Failed) detail = st.page;
        showStatusModal("UPDATE", st.text, detail, std::string(), busy);
    };
    Updater::SetStatusCallback([](const Updater::Status& st, void* user) {
        (*static_cast<decltype(&onUpdaterStatus)>(user))(st);
    }, &onUpdaterStatus);
#endif
    auto applySettingKey = [&](const char* key) {
        if (key && !strncmp(key, "list_", 5))
        {
            theme = Launcher::ThemeNamed(page.Stored("list_colour"));
            Launcher::LoadLook(cfgPath, listDir, theme, background);
        }
        if (key && !strcmp(key, "!keys"))
        {
            ctl.Load(cfgPath);
            keysOpen = true;
            keysCapture = -1;
            keysMenu.selected = 0;
            keysMenu.open = true;
            keysBuild();
            return;
        }
#ifdef SSR_ALL_GAMES
        if (key && !strcmp(key, "!forwarders") && !installIcons)
        {
            for (auto* list : { &page.items, &page.all })
                for (Launcher::Setting& st : *list)
                    if (st.key && !strcmp(st.key, "!forwarders") && !st.values.empty()) st.values[0].second = "INSTALLING...";
            installIcons = true;
        }
        if (key && !strcmp(key, "!covers") && !downloadCovers)
        {
            for (auto* list : { &page.items, &page.all })
                for (Launcher::Setting& st : *list)
                    if (st.key && !strcmp(st.key, "!covers") && !st.values.empty()) st.values[0].second = "DOWNLOADING...";
            downloadCovers = true;
        }
#ifdef SSR_UPDATER
        if (key && !strcmp(key, "update_channel"))
        {
            Updater::ResetCheck();
            updateAsked = false;
            updateSeen = 0;
            for (auto* list : { &page.items, &page.all })
                for (Launcher::Setting& st : *list)
                    if (st.key && !strcmp(st.key, "!updates") && !st.values.empty()) st.values[0].second = "CHECK";
        }
        // CHECK FOR UPDATES: the work runs on this thread after CHECKING... is on the screen
        // (a second thread here stops the program).
        if (key && !strcmp(key, "!updates") && !updateWork)
        {
            const char* label = Updater::Get().state == Updater::State::Available ? "DOWNLOADING..." : "CHECKING...";
            for (auto* list : { &page.items, &page.all })
                for (Launcher::Setting& st : *list)
                    if (st.key && !strcmp(st.key, "!updates") && !st.values.empty()) st.values[0].second = label;
            updateWork = true;
        }
#endif
#else
        (void)key;
#endif
    };
    auto change = [&](int d) { applySettingKey(page.Change(d)); };
    while (appletMainLoop())
    {
#ifdef SSR_ALL_GAMES
        // (Draw an opaque modal immediately so synchronous Switch work never stalls silently behind Settings.)
        if (installIcons)
        {
            showStatusModal("HOME MENU ICONS", "INSTALLING...", "PLEASE WAIT...", std::string(), true);
            const std::string res = InstallHomeIcons(games);
            for (auto* list : { &page.items, &page.all })
                for (Launcher::Setting& st : *list)
                    if (st.key && !strcmp(st.key, "!forwarders") && !st.values.empty()) st.values[0].second = res;
            installIcons = false;
            modalTitle = "HOME MENU ICONS";
            modalMsg = res;
            modalDetail.clear();
        }
        if (downloadCovers)
        {
            const std::string dataDir = !rootDir.empty() ? rootDir : listDir;
            showStatusModal("DOWNLOAD COVERS", "DOWNLOADING...", "PLEASE WAIT...", std::string(), true, 0);
            auto httpGet = [](const std::string& url, const std::string& auth, int& st, std::string& body, std::string& err) {
                return Achievements::HttpGet(url, auth, "NoSplitNX/1.2", 15L, 8u << 20, st, body, err);
            };
            auto onProg = [&](int done, int total, const std::string& name) {
                const int pct = total > 0 ? done * 100 / total : 100;
                showStatusModal("DOWNLOAD COVERS", "DOWNLOADING...", name.empty() ? "PLEASE WAIT..." : name, std::string(), true, pct);
            };
            const CoverFetch::Result r = CoverFetch::DownloadMissing(dataDir, cfgPath, games, httpGet, onProg);
            const std::string res = r.downloaded > 0 ? std::to_string(r.downloaded) + " COVERS SAVED"
                                  : r.hadNetworkError ? "NO INTERNET"
                                  : r.checked == 0 ? "ALL COVERS PRESENT" : "NO COVERS FOUND";
            for (auto* list : { &page.items, &page.all })
                for (Launcher::Setting& st : *list)
                    if (st.key && !strcmp(st.key, "!covers") && !st.values.empty()) st.values[0].second = res;
            downloadCovers = false;
            modalTitle = "DOWNLOAD COVERS";
            modalMsg = res;
            modalDetail = (r.skippedHacksNoKey > 0 && !r.usedSgdb)
                        ? "PUT A FREE STEAMGRIDDB API KEY IN CONFIG/SGDB_API_KEY.TXT FOR ROM HACK COVERS."
                        : std::string();
        }
#ifdef SSR_UPDATER
        if (updateWork)
        {
            const bool wasAvailable = (Updater::Get().state == Updater::State::Available);
            showStatusModal("UPDATE", wasAvailable ? "DOWNLOADING..." : "CHECKING...", "PLEASE WAIT...", std::string(), true);
            modalProgress = true;
            if (wasAvailable) RomfsClose();
            const std::string url = Updater::Choose();
            modalProgress = false;
            if (!url.empty()) note = "NEW VERSION: GITHUB.COM/IAMCARRON/NOSPLITNX/RELEASES";
            const Updater::Status u = Updater::Get();
            for (auto* list : { &page.items, &page.all })
                for (Launcher::Setting& st : *list)
                    if (st.key && !strcmp(st.key, "!updates") && !st.values.empty()) st.values[0].second = u.text;
            if (!guide && u.state == Updater::State::Failed) note = u.text;
            updateSeen = u.serial;
            updateWork = false;
            if (u.state == Updater::State::Installed && Updater::RestartPending())
            {
                showStatusModal("UPDATE", "INSTALLING...", "PLEASE WAIT...", std::string(), true);
                break;
            }
            if (!wasAvailable && u.state == Updater::State::Available)
            {
                updateAsked = false;
                updateSeen = 0;
            }
            else if (u.state == Updater::State::UpToDate || u.state == Updater::State::Failed)
            {
                modalTitle = "UPDATE";
                modalMsg = u.text;
                modalDetail = !url.empty() ? url : u.page;
            }
        }
#endif
#endif
        if (autoFrames > 0 && ++shown > autoFrames)
        {
            result = selected;
            break;
        }
#ifdef SSR_UPDATER
        // The update check and install (on this thread): shown on CHECK FOR UPDATES, a new
        // version said under the list too, and the list closed for the new program to start.
        {
            const Updater::Status u = Updater::Get();
            if (u.serial != updateSeen)
            {
                updateSeen = u.serial;
                for (auto* list : { &page.items, &page.all })
                    for (Launcher::Setting& st : *list)
                        if (st.key && !strcmp(st.key, "!updates") && !st.values.empty()) st.values[0].second = u.text;
                if (u.state == Updater::State::Available && !updateAsked)
                {
                    updateAsked = true;
                    updateMenu.items = { { u.canInstall ? Updater::PopupInstall() : Updater::PopupOpen(), "" },
                                         { Updater::PopupLater(), "" } };
                    updateMenu.selected = 0;
                    updateMenu.open = true;
                }
                if (u.state == Updater::State::Downloading || u.state == Updater::State::Installed) updateMenu.open = false;
                if (u.state == Updater::State::Installed && Updater::RestartPending()) break;
            }
        }
#endif
        padUpdate(&pad);
        const u64 down = padGetButtonsDown(&pad), now = padGetButtons(&pad);
#ifdef SSR_UPDATER
        const bool modalActive = !modalMsg.empty() || keysOpen || choiceMenu.open || updateMenu.open;
#else
        const bool modalActive = !modalMsg.empty() || keysOpen || choiceMenu.open;
#endif
        const int s = std::max(1, canvas.h / 240);
        int tapX = -1, tapY = -1;
        {
            HidTouchScreenState ts = {};
            if (hidGetTouchScreenStates(&ts, 1) && ts.count > 0)
            {
                touchX = (int)ts.touches[0].x;
                touchY = (int)ts.touches[0].y;
                if (!touching)
                {
                    touching = true;
                    touchMoved = false;
                    touchStartX = touchLastX = touchX;
                    touchStartY = touchLastY = touchY;
                }
                else
                {
                    // Treat movements beyond 16px as a swipe/drag so lifting the finger does not fire a tap.
                    if (!touchMoved && (std::abs(touchX - touchStartX) > 16 || std::abs(touchY - touchStartY) > 16))
                        touchMoved = true;
                    if (touchMoved && !modalActive)
                    {
                        if (guide && !keysOpen)
                        {
                            const int stepPx = std::max(24, 14 * s);
                            while (touchLastY - touchY >= stepPx) { page.Move(1); touchLastY -= stepPx; }
                            while (touchY - touchLastY >= stepPx) { page.Move(-1); touchLastY += stepPx; }
                            touchLastX = touchX;
                        }
                        else if (!guide)
                        {
                            const int maxSc = Launcher::MaxScroll(view());
                            if (maxSc > 0)
                            {
                                scroll = std::max(0, std::min(scroll - (touchX - touchLastX), maxSc));
                                followScroll = false;
                            }
                            touchLastX = touchX;
                            touchLastY = touchY;
                        }
                    }
                    else
                    {
                        touchLastX = touchX;
                    }
                }
            }
            else if (touching)
            {
                touching = false;
                if (!touchMoved)
                {
                    tapX = touchX;
                    tapY = touchY;
                }
                touchMoved = false;
            }
        }
        const int bandH = 22 * s;
        const bool tapSettings = Launcher::TapInSettingsPill(canvas, tapX, tapY);
        const bool tapBack = Launcher::TapInSettingsBack(canvas, tapX, tapY) || (tapY >= 0 && tapY < bandH && tapX < canvas.w / 4);
        // The arrows (or a stick) move through the grid, and keep moving while held.
        const bool up = now & HidNpadButton_AnyUp, dn = now & HidNpadButton_AnyDown;
        const bool lf = now & HidNpadButton_AnyLeft, rt = now & HidNpadButton_AnyRight;
        held = (up || dn || lf || rt) ? held + 1 : 0;
        if (!modalMsg.empty())
        {
            if (tapX >= 0 || (down & (HidNpadButton_A | HidNpadButton_B | HidNpadButton_Plus)))
            {
                modalTitle.clear();
                modalMsg.clear();
                modalDetail.clear();
            }
        }
        else
#ifdef SSR_UPDATER
        if (updateMenu.open)
        {
            const bool step = held == 1 || (held > 20 && held % 6 == 0);
            MenuInput nav;
            nav.up = step && up;
            nav.down = step && dn;
            nav.accept = (down & HidNpadButton_A) != 0;
            if ((down & HidNpadButton_B) || tapBack) updateMenu.open = false;
            if (tapX >= 0)
            {
                const int row = updateMenu.ItemAt(tapX, tapY);
                if (row >= 0) { updateMenu.selected = row; nav.accept = true; }
                else if (row == -2) updateMenu.open = false;
            }
            int dir = 0;
            const int hit = updateMenu.Update(nav, dir);
            if (hit == 0)
            {
                updateMenu.open = false;
                note = "DOWNLOADING...";
                for (auto* list : { &page.items, &page.all })
                    for (Launcher::Setting& st : *list)
                        if (st.key && !strcmp(st.key, "!updates") && !st.values.empty()) st.values[0].second = "DOWNLOADING...";
                updateWork = true;
            }
            else if (hit == 1) updateMenu.open = false;
            if (down & HidNpadButton_Plus) break;
        }
        else
#endif
        // KEYS AND BUTTONS: choose one with the D-pad and A, then press the button it should be
        // (5 seconds without one: as it was); B goes back to the settings page.
        if (guide && keysOpen)
        {
            if (keysCapture >= 0)
            {
                for (int in = 0; in < Controls::IN_COUNT; in++)
                    if (mask(in) && (down & mask(in)))
                    {
                        ctl.SetPad(keysCapture, in, true);
                        ctl.SaveTo(cfgPath);
                        page.Open(cfgPath, true);
                        keysCapture = -1;
                        break;
                    }
                if (keysCapture >= 0 && armGetSystemTick() > keysUntil) keysCapture = -1;
                keysBuild();
            }
            else
            {
                MenuInput nav;
                const bool step = held == 1 || (held > 20 && held % 6 == 0);
                nav.up = step && up;
                nav.down = step && dn;
                nav.accept = (down & HidNpadButton_A) != 0;
                if ((down & HidNpadButton_B) || tapBack) keysOpen = false;
                if (tapX >= 0)
                {
                    const int row = keysMenu.ItemAt(tapX, tapY);
                    if (row >= 0) { keysMenu.selected = row; nav.accept = true; }
                    else if (row == -2) keysOpen = false;
                }
                int dir = 0;
                const int hit = keysMenu.Update(nav, dir);
                if (hit >= 0 && hit < Controls::COUNT)
                {
                    keysCapture = hit;
                    keysUntil = armGetSystemTick() + armNsToTicks(5000000000ULL);
                }
                else if (hit == Controls::COUNT)
                {
                    ctl.Reset();
                    ctl.SaveTo(cfgPath);
                    page.Open(cfgPath, true);
                }
                else if (hit == Controls::COUNT + 1) keysOpen = false;
                keysBuild();
            }
        }
        else if (guide && choiceMenu.open)
        {
            const bool step = held == 1 || (held > 20 && held % 6 == 0);
            MenuInput nav;
            nav.up = step && up;
            nav.down = step && dn;
            nav.accept = (down & HidNpadButton_A) != 0;
            if ((down & (HidNpadButton_B | HidNpadButton_Y)) || tapBack) choiceMenu.open = false;
            if (tapX >= 0 && !tapBack)
            {
                const int row = choiceMenu.ItemAt(tapX, tapY);
                if (row >= 0) { choiceMenu.selected = row; nav.accept = true; }
                else if (row == -2) choiceMenu.open = false;
            }
            int dir = 0;
            const int hit = choiceMenu.Update(nav, dir);
            if (hit >= 0)
            {
                applySettingKey(page.SelectIndex(hit));
                choiceMenu.open = false;
            }
            if (down & HidNpadButton_Plus) break;
        }
        // Y: the settings page: up and down choose; A/tap toggles switches, runs actions, or opens multi-choice lists.
        else if (guide)
        {
            const bool step = held == 1 || (held > 20 && held % 6 == 0);
            if (step && (up || dn)) page.Move(up ? -1 : 1);
            auto canSide = [&]() {
                if (page.selected < 0 || page.selected >= (int)page.items.size()) return false;
                const auto kind = Launcher::SettingsPage::KindOf(page.items[page.selected]);
                return kind == Launcher::SettingsPage::CTRL_TOGGLE || kind == Launcher::SettingsPage::CTRL_CHOICE;
            };
            auto activate = [&]() {
                if (page.selected < 0 || page.selected >= (int)page.items.size()) return;
                const Launcher::Setting& st = page.items[page.selected];
                if (Launcher::SettingsPage::KindOf(st) == Launcher::SettingsPage::CTRL_CHOICE)
                {
                    choiceMenu.items.clear();
                    for (const auto& v : st.values) choiceMenu.items.push_back({ v.second, "" });
                    const int cur = page.ValueIndex(st);
                    choiceMenu.selected = cur >= 0 ? cur : 0;
                    choiceTitle = st.name;
                    choiceMenu.open = true;
                }
                else
                {
                    change(1);
                }
            };
            if (step && (lf || rt) && canSide()) change(lf ? -1 : 1);
            if (down & HidNpadButton_A) activate();
            // (B: from a group back to the groups first; Y closes the page.)
            if (((down & HidNpadButton_B) || tapBack) && !page.Back()) guide = false;
            else if (tapX >= 0 && !tapBack)
            {
                const int row = page.ItemAt(tapY);
                if (row >= 0) { page.selected = row; activate(); }
            }
            if (down & HidNpadButton_Y) guide = false;
            if (down & HidNpadButton_Plus) break;
        }
        else if ((down & (ctl.PadCustom() ? action(Controls::Y) : (u64)HidNpadButton_Y)) || tapSettings ||
                 (onSettings && (down & (ctl.PadCustom() ? action(Controls::A) : (u64)HidNpadButton_A))))
        {
            guide = true;
            onSettings = false;
            page.Open(cfgPath);
            held = 0;
        }
        else
        {
            // L and R (or the buttons CONTROLS gave them): the tabs, keeping the chosen game if
            // it is in the new one.
            const u64 tl = ctl.PadCustom() ? action(Controls::L) : (u64)HidNpadButton_L;
            const u64 tr = ctl.PadCustom() ? action(Controls::R) : (u64)HidNpadButton_R;
            auto setTab = [&](int by) {
                tab = (tab + by + Launcher::TABS) % Launcher::TABS;
                scroll = 0;
                followScroll = true;
                const Launcher::View v = view();
                if (v.SpotOf(selected) < 0) selected = Launcher::FirstIn(v);
                if (Launcher::FirstIn(v) < 0) onTabs = true; // (no games: left and right go on)
                note.clear();
            };
            if (down & (tl | tr)) setTab((down & tr) ? 1 : -1);
            if (tapX >= 0)
            {
                const int hitTab = Launcher::TabAt(canvas, tapX, tapY);
                const int arr = hitTab < 0 ? Launcher::CarouselArrowAt(canvas, view(), scroll, tapX, tapY) : 0;
                const int tile = (hitTab < 0 && arr == 0) ? Launcher::TileAt(view(), scroll, tapX, tapY) : -1;
                if (hitTab >= 0)
                {
                    tab = hitTab;
                    scroll = 0;
                    followScroll = true;
                    const Launcher::View v = view();
                    if (v.SpotOf(selected) < 0) selected = Launcher::FirstIn(v);
                    onTabs = (Launcher::FirstIn(v) < 0);
                    onSettings = false;
                    note.clear();
                }
                else if (arr != 0)
                {
                    onTabs = false;
                    onSettings = false;
                    followScroll = true;
                    const int to = Launcher::Step(view(), selected, arr < 0 ? 1 : 2);
                    if (to >= 0) { selected = to; note.clear(); }
                }
                else if (Launcher::TapInBannerPlay(canvas, tapX, tapY) && selected >= 0 && !onTabs && !onSettings)
                {
                    if (Playable(games[selected])) { result = selected; break; }
                    note = games[selected].comingSoon ? games[selected].name + ": " + UiLang::Tr("COMING SOON")
                         : games[selected].known ? "THIS DOWNLOAD DOES NOT HAVE THIS GAME" : "THIS GAME IS NOT ONE THAT THIS PLAYS";
                }
                else if (tile >= 0)
                {
                    onTabs = false;
                    onSettings = false;
                    followScroll = true;
                    if (tile == selected)
                    {
                        if (Playable(games[selected])) { result = selected; break; }
                        note = games[selected].comingSoon ? games[selected].name + ": " + UiLang::Tr("COMING SOON")
                             : games[selected].known ? "THIS DOWNLOAD DOES NOT HAVE THIS GAME" : "THIS GAME IS NOT ONE THAT THIS PLAYS";
                    }
                    else { selected = tile; note.clear(); }
                }
            }
            const bool step = held == 1 || (held > 20 && held % 6 == 0);
            const int dir = !step ? 0 : lf ? 1 : rt ? 2 : up ? 3 : dn ? 4 : 0;
            const bool aDown = (down & (ctl.PadCustom() ? action(Controls::A) : (u64)HidNpadButton_A)) != 0;
            const bool wasNav = onSettings || onTabs; // (A there is not a game's: it is not played as well)
            if (dir) followScroll = true;
            if (onSettings)
            {
                // (Down from SETTINGS: the tabs.)
                if (dir == 4)
                {
                    onSettings = false;
                    onTabs = true;
                }
            }
            else if (onTabs)
            {
                // Left and right: the tabs; down (or A): into the tab's games.
                if (dir == 1 || dir == 2) setTab(dir == 2 ? 1 : -1);
                else if ((dir == 4 || aDown) && Launcher::FirstIn(view()) >= 0)
                {
                    onTabs = false;
                    followScroll = true;
                    if (view().SpotOf(selected) < 0) selected = Launcher::FirstIn(view());
                }
            }
            else if (dir)
            {
                const int to = Launcher::Step(view(), selected, dir);
                if (to < 0 && dir == 3) onTabs = true; // (up from the first row)
                else if (to >= 0 && to != selected)
                {
                    selected = to;
                    note.clear();
                }
            }
            const u64 btnX = ctl.PadCustom() ? action(Controls::X) : (u64)HidNpadButton_X;
            if (!wasNav && !onSettings && !onTabs && (down & btnX))
            {
                std::vector<int> playable;
                for (size_t i = 0; i < games.size(); ++i)
                    if (Playable(games[i]) && !games[i].comingSoon && Launcher::InTab(games[i].platform, tab))
                        playable.push_back((int)i);
                if (!playable.empty())
                {
                    selected = playable[rand() % playable.size()];
                    followScroll = true;
                    note.clear();
                }
            }
            if (!wasNav && !onSettings && !onTabs && selected >= 0 && (down & (ctl.PadCustom() ? action(Controls::A) : (u64)HidNpadButton_A)))
            {
                if (Playable(games[selected]))
                {
                    result = selected;
                    break;
                }
                note = games[selected].comingSoon ? games[selected].name + ": " + UiLang::Tr("COMING SOON")
                     : games[selected].known ? "THIS DOWNLOAD DOES NOT HAVE THIS GAME" : "THIS GAME IS NOT ONE THAT THIS PLAYS";
            }
            if (down & (HidNpadButton_Plus | (ctl.PadCustom() ? action(Controls::B) : (u64)HidNpadButton_B))) break;
        }
        // (The game list only when the settings page is not open: drawn over it, the page was
        // hidden while it took the buttons, and the list seemed frozen.)
        music.Update(games, selected, MusicAudioSession::ParseVolume(page.Stored("volume")));
        drawBackdrop();
        if (guide && keysOpen)
        {
            std::string kh = keysCapture >= 0 ? "OR WAIT 5 SECONDS: AS IT WAS" : "A: CHANGE   B: BACK";
            if (keysCapture < 0)
                if (const char* h = Controls::ActionHint(keysMenu.selected)) kh = h;
            keysMenu.Draw(canvas, "KEYS AND BUTTONS", kh);
        }
        else if (guide && choiceMenu.open)
        {
            choiceMenu.Draw(canvas, choiceTitle, "A: CHOOSE    B: BACK");
        }
#ifdef SSR_UPDATER
        if (updateMenu.open)
        {
            updateMenu.Draw(canvas, Updater::PopupTitle(), "A: CHOOSE    B: LATER",
                            Updater::PopupNote(Updater::Get().canInstall));
        }
#endif
        if (!modalMsg.empty())
            Launcher::DrawStatusModal(canvas, modalTitle, modalMsg, modalDetail, "A: CLOSE", false, -1, theme);
        presentFrame();
#ifdef SSR_UPDATER
        // After the list is on the screen: one check at launch, on this thread (a second
        // thread here stops the program). A new version is only said, never installed unasked.
        if (!launchCheck && autoFrames == 0)
        {
            launchCheck = true;
            Updater::Check(true);
        }
#endif
    }
    music.Shutdown();
    {
        u32 stride;
        if (u32* out = (u32*)framebufferBegin(&fb, &stride))
        {
            for (int y = 0; y < 720; y++)
            {
                u32* dst = out + (size_t)y * (stride / 4);
                for (int x = 0; x < 1280; x++) dst[x] = 0xFF000000u;
            }
            framebufferEnd(&fb);
        }
    }
#ifdef SSR_UPDATER
    Updater::SetStatusCallback(nullptr, nullptr);
#endif
    framebufferClose(&fb);
    return result;
}

// The saves of the games in a folder go in its saves/ folder: those an older build left beside the
// ROMs (game.sav, emerald.sav, and their .sav1, .bak...) are moved there, none replaced.
// Whether a folder is Fulldex's own (its settings, or a Pokemon program in it). Another app's
// folder (melonDS keeps its saves beside its ROMs) is left exactly as it is.
static bool FulldexFolder(const std::string& folder)
{
    struct stat st;
    if (stat((folder + "/config/settings.cfg").c_str(), &st) == 0 ||
        stat((folder + "/settings.cfg").c_str(), &st) == 0 ||
        stat((folder + "/ssrecomp.cfg").c_str(), &st) == 0)
        return true;
    DIR* d = opendir(folder.c_str());
    if (!d) return false;
    bool own = false;
    while (dirent* e = readdir(d))
    {
        std::string n = e->d_name;
        for (char& c : n) c = (char)tolower((unsigned char)c);
        if (n.size() > 4 && n.compare(n.size() - 4, 4, ".nro") == 0 && (n.find("pokemon") != std::string::npos || n.find("nosplitnx") != std::string::npos)) { own = true; break; }
    }
    closedir(d);
    return own;
}

static void MoveSavesIn(const std::string& folder)
{
    if (!FulldexFolder(folder)) return;
    DIR* d = opendir(folder.c_str());
    if (!d) return;
    std::vector<std::string> names;
    while (dirent* e = readdir(d))
    {
        struct stat st;
        const std::string n = e->d_name;
        if (n[0] != '.' && n.find(".sav") != std::string::npos && stat((folder + "/" + n).c_str(), &st) == 0 && S_ISREG(st.st_mode))
            names.push_back(n);
    }
    closedir(d);
    if (names.empty()) return;
    const std::string saves = folder + "/saves", states = folder + "/states";
    mkdir(saves.c_str(), 0777);
    for (const std::string& n : names)
    {
        struct stat st;
        const std::string& dstDir = SwitchLayout::detail::IsDsOrGbaStateName(n) ? states : saves;
        if (&dstDir == &states) mkdir(states.c_str(), 0777);
        if (stat((dstDir + "/" + n).c_str(), &st) != 0 && rename((folder + "/" + n).c_str(), (dstDir + "/" + n).c_str()) == 0)
            fprintf(stderr, "[switch] %s moved into %s\n", n.c_str(), dstDir.c_str());
    }
}

// Where a DS game's save is: the saves folder of the game's folder (MoveSavesIn), made when missing.
static std::string SavePathFor(const Launcher::Game& g, const std::string& name)
{
    if (!FulldexFolder(g.folder)) return g.folder + "/" + name; // (another app's folder: beside the ROM, as it was)
    mkdir((g.folder + "/saves").c_str(), 0777);
    return g.folder + "/saves/" + name;
}
static std::string SavePath(const Launcher::Game& g) { return SavePathFor(g, g.saveName); }

// One-time ZIP ROM unpacking beside each .zip in roms/ and its subfolders, tracked in config/zips-unpacked.txt
// so ROMs removed later are not extracted again while the .zip stays on the SD card.
static uint16_t ZipLe16(const unsigned char* p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static uint32_t ZipLe32(const unsigned char* p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static bool ZipRomUnpack(const std::string& zip, std::string& made, std::string& why)
{
    made.clear();
    why.clear();
    FILE* f = fopen(zip.c_str(), "rb");
    if (!f) { why = "cannot open it"; return false; }
    auto fail = [&](const char* w) { fclose(f); why = w; return false; };
    if (fseek(f, 0, SEEK_END) != 0) return fail("cannot read it");
    const long len = ftell(f);
    if (len < 22) return fail("not a zip");
    const long tailLen = std::min(len, 22L + 65535L);
    std::vector<unsigned char> tail((size_t)tailLen);
    if (fseek(f, len - tailLen, SEEK_SET) != 0 || fread(tail.data(), 1, tail.size(), f) != tail.size())
        return fail("cannot read it");
    long e = tailLen - 22;
    for (; e >= 0; e--) if (ZipLe32(&tail[(size_t)e]) == 0x06054b50u) break;
    if (e < 0) return fail("not a zip");
    const unsigned count = ZipLe16(&tail[(size_t)e + 10]);
    const uint32_t cdSize = ZipLe32(&tail[(size_t)e + 12]), cdOff = ZipLe32(&tail[(size_t)e + 16]);
    if (cdSize > (8u << 20) || (long)cdOff + (long)cdSize > len) return fail("not a zip this can read (zip64?)");
    std::vector<unsigned char> cd(cdSize);
    if (fseek(f, (long)cdOff, SEEK_SET) != 0 || fread(cd.data(), 1, cd.size(), f) != cd.size())
        return fail("cannot read it");
    const size_t zs = zip.find_last_of("/\\");
    const std::string dir = zs == std::string::npos ? std::string(".") : zip.substr(0, zs);
    int roms = 0;
    auto add = [&](const std::string& t) { made += (made.empty() ? "" : "\n") + t; roms++; };
    size_t at = 0;
    for (unsigned i = 0; i < count; i++)
    {
        if (at + 46 > cd.size() || ZipLe32(&cd[at]) != 0x02014b50u) { why = "its list is damaged"; break; }
        const unsigned method = ZipLe16(&cd[at + 10]), nameLen = ZipLe16(&cd[at + 28]);
        const unsigned extraLen = ZipLe16(&cd[at + 30]), commentLen = ZipLe16(&cd[at + 32]);
        const uint32_t crc = ZipLe32(&cd[at + 16]), csize = ZipLe32(&cd[at + 20]);
        const uint32_t usize = ZipLe32(&cd[at + 24]), local = ZipLe32(&cd[at + 42]);
        if (at + 46 + nameLen > cd.size()) { why = "its list is damaged"; break; }
        std::string name((const char*)&cd[at + 46], nameLen);
        at += 46 + nameLen + extraLen + commentLen;
        if (name.empty() || name.back() == '/' || name.find("..") != std::string::npos) continue;
        std::string low = name;
        for (char& c : low) c = (char)tolower((unsigned char)c);
        const auto hasExt = [&](const char* ext) {
            const size_t el = strlen(ext);
            return low.size() > el && low.compare(low.size() - el, el, ext) == 0;
        };
        std::string ext;
        if (hasExt(".nds")) ext = ".nds";
        else if (hasExt(".gba")) ext = ".gba";
        else if (hasExt(".gbc")) ext = ".gbc";
        else if (hasExt(".gb")) ext = ".gb";
        else continue;
        const size_t slash = name.find_last_of("/\\");
        const std::string target = dir + "/" + (slash == std::string::npos ? name : name.substr(slash + 1));
        if (FILE* there = fopen(target.c_str(), "rb")) { fclose(there); add(target); continue; }
        {
            std::string same;
            if (DIR* dd = opendir(dir.c_str()))
            {
                while (dirent* de = readdir(dd))
                {
                    std::string on = de->d_name;
                    for (char& c : on) c = (char)tolower((unsigned char)c);
                    if (on.size() <= ext.size() || on.compare(on.size() - ext.size(), ext.size(), ext) != 0) continue;
                    const std::string op = dir + "/" + de->d_name;
                    struct stat ost;
                    if (stat(op.c_str(), &ost) != 0 || !S_ISREG(ost.st_mode) || (uint64_t)ost.st_size != usize) continue;
                    FILE* of = fopen(op.c_str(), "rb");
                    if (!of) continue;
                    std::vector<unsigned char> other(usize);
                    const bool got = fread(other.data(), 1, other.size(), of) == other.size();
                    fclose(of);
                    if (got && (uint32_t)crc32(0L, other.data(), (uInt)other.size()) == crc) { same = op; break; }
                }
                closedir(dd);
            }
            if (!same.empty()) { add(same); continue; }
        }
        if (method != 0 && method != 8) { why = "squeezed in a way this cannot unpack (not deflate)"; continue; }
        if (usize == 0 || usize > (1u << 30) || csize > (1u << 30)) { why = "a ROM in it is too large"; continue; }
        unsigned char lh[30];
        if (fseek(f, (long)local, SEEK_SET) != 0 || fread(lh, 1, 30, f) != 30 || ZipLe32(lh) != 0x04034b50u)
        {
            why = "it is damaged";
            continue;
        }
        if (fseek(f, (long)local + 30 + ZipLe16(lh + 26) + ZipLe16(lh + 28), SEEK_SET) != 0)
        {
            why = "it is damaged";
            continue;
        }
        std::vector<unsigned char> body(usize);
        {
            std::vector<unsigned char> packed(csize);
            if (fread(packed.data(), 1, packed.size(), f) != packed.size()) { why = "it is cut short"; continue; }
            if (method == 0)
            {
                if (csize != usize) { why = "it is damaged"; continue; }
                body.swap(packed);
            }
            else
            {
                z_stream z = {};
                if (inflateInit2(&z, -MAX_WBITS) != Z_OK) { why = "zlib error"; continue; }
                z.next_in = packed.data();
                z.avail_in = (uInt)packed.size();
                z.next_out = body.data();
                z.avail_out = (uInt)body.size();
                const int rc = inflate(&z, Z_FINISH);
                const uLong got = z.total_out;
                inflateEnd(&z);
                if (rc != Z_STREAM_END || got != usize) { why = "it is damaged"; continue; }
            }
        }
        if ((uint32_t)crc32(0L, body.data(), (uInt)body.size()) != crc)
        {
            why = "it is damaged (its check failed)";
            continue;
        }
        const std::string part = target + ".part";
        FILE* o = fopen(part.c_str(), "wb");
        if (!o) { why = "cannot write beside it"; continue; }
        const bool wrote = fwrite(body.data(), 1, body.size(), o) == body.size();
        if (fclose(o) != 0 || !wrote || rename(part.c_str(), target.c_str()) != 0)
        {
            remove(part.c_str());
            why = "cannot write beside it";
            continue;
        }
        add(target);
    }
    fclose(f);
    if (roms) return true;
    if (why.empty()) why = "no .nds or .gba in it";
    return false;
}

static void UnpackZipRoms(const std::string& rootRomsDir, const std::string& doneFile)
{
    static std::set<std::string> zipsTried;
    std::set<std::string> zipsDone;
    if (FILE* df = fopen(doneFile.c_str(), "rb"))
    {
        char line[4096];
        while (fgets(line, sizeof line, df))
        {
            std::string l = line;
            while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
            if (!l.empty()) zipsDone.insert(l);
        }
        fclose(df);
    }
    std::vector<std::string> scanDirs = { rootRomsDir };
    for (const std::string& sub : Launcher::SubFolders(rootRomsDir)) scanDirs.push_back(sub);
    for (const std::string& d : scanDirs)
    {
        DIR* dir = opendir(d.c_str());
        if (!dir) continue;
        std::vector<std::string> zips;
        while (dirent* e = readdir(dir))
        {
            std::string n = e->d_name, low = n;
            for (char& c : low) c = (char)tolower((unsigned char)c);
            if (low.size() >= 5 && low.compare(low.size() - 4, 4, ".zip") == 0) zips.push_back(n);
        }
        closedir(dir);
        std::sort(zips.begin(), zips.end());
        for (const std::string& n : zips)
        {
            const std::string zp = d + "/" + n;
            if (!zipsTried.insert(zp).second) continue;
            struct stat st;
            if (stat(zp.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
            const std::string mark = zp + "\t" + std::to_string((unsigned long long)st.st_size);
            if (zipsDone.count(mark)) continue;
            std::string made, why;
            if (ZipRomUnpack(zp, made, why))
                fprintf(stderr, "[switch] zip %s: %s%s%s\n", n.c_str(), made.c_str(), why.empty() ? "" : "; not all: ", why.c_str());
            else if (why != "no .nds or .gba in it")
                fprintf(stderr, "[switch] zip %s: not unpacked: %s\n", n.c_str(), why.c_str());
            if (why.empty() || why == "no .nds or .gba in it")
            {
                zipsDone.insert(mark);
                if (FILE* df = fopen(doneFile.c_str(), "ab"))
                {
                    fprintf(df, "%s\n", mark.c_str());
                    fclose(df);
                }
            }
        }
    }
}

// The games to choose from: rom.nds, or the ROMs in the program's folder (and its roms/ folder);
// in the all-games program also those in the other folders of /switch (the one-game programs'
// folders), each played with the save in its own folder's saves/ (SavePath), so that the two
// kinds of download share a game's save.
std::vector<Launcher::Game> FindGames(const std::string& dir, bool& ownFolder)
{
    const SwitchLayout::Paths paths = SwitchLayout::MakePaths(dir);
    UnpackZipRoms(paths.roms, paths.config + "/zips-unpacked.txt");
    std::vector<Launcher::Game> games;
    Launcher::Game g;
    ownFolder = true;
    // (ReadGame and ScanFolder look for a save beside the ROMs: the DS games' are in saves/.)
    auto savesIn = [](std::vector<Launcher::Game>& list) {
        struct stat st;
        for (Launcher::Game& x : list)
            if (x.platform == Launcher::DS) x.hasSave = stat(SavePath(x).c_str(), &st) == 0;
    };
    MoveSavesIn(dir);
#ifndef SSR_ALL_GAMES
    if (Launcher::ReadGame(dir + "/rom.nds", dir, g))
    {
        games = { g };
        savesIn(games);
        return games;
    }
    // (A one-game program: its own folder only, as always.)
    Launcher::ScanFolder(dir, games, false);
#else
    Launcher::ScanFolder(dir, games);
    {
        const size_t own = games.size();
        if (DIR* d = opendir("sdmc:/switch"))
        {
            while (dirent* e = readdir(d))
            {
                const std::string folder = std::string("sdmc:/switch/") + e->d_name;
                if (e->d_name[0] == '.' || folder == dir) continue;
                struct stat st;
                if (stat(folder.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) continue;
                const size_t had = games.size();
                Launcher::ScanFolder(folder, games);
                if (games.size() > had) MoveSavesIn(folder); // (only a folder with DS games of its own)
            }
            closedir(d);
        }
        ownFolder = own > 0;
    }
#ifdef SSR_GBA
    // The GBA games: in this folder's roms (their saves in saves/ with the DS games') and a GBA folder in
    // it (with that folder's saves), and in Pokemon GBA Widescreen's own folder if it is on the
    // card too (with its saves, so they carry on).
    {
        std::map<std::string, std::vector<uint32_t>> art;
        const size_t before = games.size();
        GbaGames::AddWithGbaFolder(paths.roms, paths.saves, games, art, paths.cache);
        for (const std::string& sub : Launcher::SubFolders(paths.roms))
        {
            std::string leaf = SwitchLayout::Basename(sub);
            for (char& c : leaf) c = (char)tolower((unsigned char)c);
            if (leaf == "gba" || leaf == "gb" || leaf == "gbc") continue;
            GbaGames::Add(sub, paths.saves, games, art, paths.cache);
        }
        const std::string gbaApp = "sdmc:/switch/pokemon-gba-wide";
        struct stat st;
        if (dir != gbaApp && stat((gbaApp + "/roms").c_str(), &st) == 0)
        {
            const size_t mine = games.size();
            GbaGames::Add(gbaApp + "/roms", gbaApp + "/saves", games, art, paths.cache);
            for (size_t i = mine; i < games.size(); i++)
                for (size_t j = before; j < mine; j++)
                    if (games[j].code == games[i].code) games[i].where = "IN GBA-WIDE";
        }
        ownFolder |= games.size() > before;
    }
#endif
#endif
    savesIn(games);
    Launcher::SplitSharedSaves(games, SavePathFor);
    Launcher::Sort(games);
    // The same game in two folders (two ROMs, two saves): each says where it is.
    for (size_t i = 0; i < games.size(); i++)
        for (size_t j = 0; j < games.size(); j++)
            if (i != j && games[i].platform == Launcher::DS && games[i].code == games[j].code && games[i].folder != dir)
            {
                // (pokemon-black2-wide: IN BLACK2)
                std::string name = games[i].folder.substr(games[i].folder.find_last_of('/') + 1);
                if (name.rfind("pokemon-", 0) == 0) name = name.substr(8);
                if (name.size() > 5 && name.compare(name.size() - 5, 5, "-wide") == 0) name.resize(name.size() - 5);
                games[i].where = "IN " + name.substr(0, 14);
            }
    return games;
}

// Set when the game list was shown: the pause menu can then go back to it.
bool g_canChange = false, g_changeGame = false;
}

// Set while a start with the JIT (and with its fast memory) has not yet run for a few
// seconds (see JitStarted).
static std::string g_jitMarker, g_fastMemMarker;

bool Start(int& argc, char**& argv)
{
    // The folder the .nro was started from (or sdmc:/switch/nosplitnx when placed at SD root or /switch/).
    const char* selfArg = argc > 0 ? argv[0] : nullptr;
    const std::string dir = SwitchLayout::ResolveRootDir(selfArg);
    g_rootDir = dir;
    const SwitchLayout::Paths paths = SwitchLayout::MakePaths(dir);
    std::vector<std::string> migNotes;
    SwitchLayout::Migrate(dir, selfArg, &migNotes);
    chdir(dir.c_str());
    if (argc > 0 && argv[0] && argv[0][0])
    {
        g_self = argv[0];
        if (g_self.find('/') == std::string::npos) g_self = dir + "/" + g_self;
    }
    if (g_self.empty()) g_self = dir + "/nosplitnx.nro";
    // A test run (testrun.h) from test.txt, if there is one to do: its log goes to its folder.
    std::vector<std::string> testArgs;
    std::string testNotes;
    // (Not when started with arguments, which are then used as they are.)
    const bool testRun = argc < 2 && TestRun::Setup(dir, testArgs, g_test, testNotes);
    const std::string logPath = testRun ? g_test.results + "/game.log" : paths.gameLog;

    // Messages go to logs/game.log, as run.sh does on a PC, with the frame timing,
    // so that a log can be sent with a bug report. The last session's log is kept as
    // logs/game-previous.log: QUIT to the game list starts the program again, which would otherwise
    // replace the log of the game just played with the list's few lines. (Only a log longer
    // than the list's is kept, so going to the list twice keeps the game's.)
    if (!testRun)
    {
        struct stat ls;
        if (stat(logPath.c_str(), &ls) == 0 && ls.st_size > 1024)
        {
            const std::string prev = paths.prevLog;
            remove(prev.c_str());
            rename(logPath.c_str(), prev.c_str());
        }
    }
    if (!freopen(logPath.c_str(), "w", stderr)) freopen("game.log", "w", stderr);
    // Use an 8 KB block buffer instead of line buffering so incidental stderr messages never
    // stall emulation or rendering on synchronous FAT32 SD writes; perf summaries and exits flush.
    setvbuf(stderr, nullptr, _IOFBF, 8192);
    setenv("SSR_PERF", "1", 0);
    fprintf(stderr, "[switch] started from %s (root %s)\n", argc > 0 && argv[0] ? argv[0] : "?", dir.c_str());
    for (const std::string& noteLine : migNotes) fprintf(stderr, "%s\n", noteLine.c_str());
    fputs(testNotes.c_str(), stderr);
    UiLang::DetectSystem();
    {
        const std::string savedLang = Launcher::ConfigValue(SettingsPath(dir), "list_lang");
        const std::string legacyLang = savedLang.empty() ? Launcher::ConfigValue(SettingsPath(dir), "language") : savedLang;
        if (!legacyLang.empty()) UiLang::Set(legacyLang);
    }

    // Started from the album (applet mode) a homebrew program only gets a few hundred MB of
    // memory; the game's code alone is larger. Started in place of a game (holding R) it gets
    // nearly all of it.
    const AppletType type = appletGetAppletType();
    fprintf(stderr, "[switch] applet type %d\n", (int)type);
    fflush(stderr);
    if (type != AppletType_Application && type != AppletType_SystemApplication)
    {
        ShowMessage(UiLang::lang == 1
            ? "  NoSplitNX necesita toda la memoria de la consola.\n"
              "  Abrelo desde un juego en lugar del Album:\n"
              "  manten pulsado R al abrir cualquier juego y elige NoSplitNX\n"
              "  (o abrelo desde su icono en el menu HOME)."
            : "  This needs the console's full memory.\n"
              "  Start it from a game instead of the album:\n"
              "  hold R while starting any game, then choose this game\n"
              "  (or start it from its forwarder on the HOME Menu).");
        return false;
    }
    u64 total = 0, used = 0;
    svcGetInfo(&total, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
    svcGetInfo(&used, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    fprintf(stderr, "[switch] memory: %llu MB in use of %llu MB\n", (unsigned long long)(used >> 20),
        (unsigned long long)(total >> 20));

    // "--game IREO" (the HOME Menu icons: switch_forwarder.cpp): that game at once, without the
    // list. Other arguments (e.g. sent with nxlink while testing) are used as they are.
    std::string direct;
#ifdef SSR_ALL_GAMES
    if (argc == 3 && !strcmp(argv[1], "--game"))
    {
        direct = argv[2];
        for (char& c : direct) c = (char)toupper((unsigned char)c);
    }
    else
#endif
    if (argc >= 2) return true;

    // The game: the only one there is, or the one chosen from the list (launcher.h).
    bool ownFolder = true;
    std::vector<Launcher::Game> games = FindGames(dir, ownFolder);
#ifdef SSR_ALL_GAMES
    // The all-games download comes with an empty roms folder; made here too, in case it was lost
    // in copying, so that the message below points somewhere that is there.
    mkdir((dir + "/roms").c_str(), 0777);
    const std::string romsDir = dir + "/roms/";
#else
    const std::string romsDir = dir + "/";
#endif
    if (games.empty())
    {
        ShowMessage(UiLang::lang == 1
            ? "  No se encontraron juegos. Copia tus ROMs de Pokemon DS o GBA en:\n  " + romsDir
            : "  No game found. Copy your Pokemon DS or GBA ROMs into:\n  " + romsDir);
        return false;
    }
    int chosen = 0;
#ifndef SSR_ALL_GAMES
    // The one-game programs have no game list (only the all-games download does).
    if (games.size() > 1)
    {
        ShowMessage("  More than one .nds file in\n  " + dir + "\n  Rename the one to play to rom.nds.");
        return false;
    }
#else
    int directGame = -1;
    if (!direct.empty())
    {
        std::vector<std::string> done;
        for (size_t i = 0; i < games.size(); i++)
        {
            if (!Playable(games[i])) continue;
            if (ForwarderKey(games[i], done) == direct) { directGame = (int)i; break; }
        }
        for (size_t i = 0; i < games.size() && directGame < 0; i++)
            if (UpperAscii(games[i].code) == direct && Playable(games[i]) &&
                (directGame < 0 || (games[directGame].hack && !games[i].hack)))
                directGame = (int)i;
    }
    if (!direct.empty() && directGame < 0) fprintf(stderr, "[switch] --game %s: not in the list\n", direct.c_str());
    if (directGame >= 0)
    {
        // (Noted as the game played last, so that the list starts on it after QUIT.)
        chosen = directGame;
        Launcher::SetConfigValue(SettingsPath(dir), "last_game", games[chosen].rom);
        remove((dir + "/last-game.txt").c_str());
        fprintf(stderr, "[switch] --game %s: %s\n", direct.c_str(), games[chosen].rom.c_str());
        g_canChange = true;
    }
    else if (!games.empty())
    {
        // The list starts on the game played last (stored in settings.cfg; migrates legacy last-game.txt).
        const std::string legacyLast = dir + "/last-game.txt";
        std::string last = Launcher::ConfigValue(SettingsPath(dir), "last_game");
        if (last.empty())
        {
            if (FILE* f = fopen(legacyLast.c_str(), "r"))
            {
                char line[768] = {};
                if (fgets(line, sizeof(line), f)) last = line;
                fclose(f);
                while (!last.empty() && (last.back() == '\n' || last.back() == '\r')) last.pop_back();
                if (!last.empty()) Launcher::SetConfigValue(SettingsPath(dir), "last_game", last);
            }
        }
        remove(legacyLast.c_str());
        for (size_t i = 0; i < games.size(); i++)
            if (games[i].rom == last) chosen = (int)i;
        const auto showList = std::find(testArgs.begin(), testArgs.end(), "--show-list");
        if (testRun && showList != testArgs.end())
        {
            // (Shown for 90 frames, then the game played last, as if chosen.)
            testArgs.erase(showList);
            for (Launcher::Game& g : games) Launcher::FindArt(g, dir);
            chosen = PickGame(games, chosen, SettingsPath(dir), dir, 90);
            fprintf(stderr, "[switch] test run: %s, after the game list\n", games[chosen].rom.c_str());
        }
        else if (testRun)
        {
            // (A test run, test.txt, plays the game played last without the list: no one is there.)
            fprintf(stderr, "[switch] test run: %s, without the game list\n", games[chosen].rom.c_str());
        }
        else
        {
            // A game chosen from the list is played in a fresh start of the program: the list
            // leaves something behind in the graphics (not the window's settings: those put back
            // made no difference) that slowed the game drawn after it, putting each picture
            // together taking HeartGold 12 ms a frame on the Switch instead of 4, and a start
            // after it was as fast as ever (test runs, "arg --show-list"). So the choice is noted
            // in settings.cfg and start-chosen, the program starts again (as QUIT does to show
            // the list), and that start plays the game without showing the list.
            const std::string chosenMarker = paths.cache + "/start-chosen";
            struct stat ms;
            const bool alreadyChosen = stat(chosenMarker.c_str(), &ms) == 0;
            if (alreadyChosen) remove(chosenMarker.c_str());
            else
            {
                // Each game's picture, if the player has one (Launcher::FindArt).
                for (Launcher::Game& g : games) Launcher::FindArt(g, dir);
                // A game with no picture of its own takes one another copy of it has (the icon of
                // its one-game program, say).
#ifdef SSR_PC_ART
                // Else the box art built into the program (before another copy's picture, which is
                // its one-game program's icon: that can be a placeholder).
                for (Launcher::Game& g : games)
                {
                    size_t size = 0;
                    if (g.art.empty() && !g.hack)
                        if (const unsigned char* data = PcLauncher::BuiltInArt(g.code.c_str(), size)) Launcher::LoadArt(data, size, g.art);
                }
#endif
                for (Launcher::Game& g : games)
                    for (const Launcher::Game& other : games)
                        if (g.art.empty() && !g.hack && !other.hack && !other.art.empty() && other.code == g.code) g.art = other.art;
#ifdef SSR_UPDATER
                {
                    const size_t selfSlash = g_self.find_last_of('/');
                    const std::string progDir = selfSlash != std::string::npos ? g_self.substr(0, selfSlash) : dir;
                    Updater::Init(progDir, paths.config, g_self);
                }
#endif
                chosen = PickGame(games, chosen, SettingsPath(dir), dir);
#ifdef SSR_UPDATER
                // (Installed: the new .nro started as this one ends.)
                if (chosen < 0 && Updater::RestartPending()) Updater::Restart();
#endif
                if (chosen < 0) return false;
                Launcher::SetConfigValue(SettingsPath(dir), "last_game", games[chosen].rom);
                remove((dir + "/last-game.txt").c_str());
                if (!g_self.empty() && envHasNextLoad())
                {
                    if (FILE* f = fopen(chosenMarker.c_str(), "wb")) fclose(f);
                    const std::string cmd = g_self.find(' ') == std::string::npos ? g_self : "\"" + g_self + "\"";
                    const Result rc = envSetNextLoad(g_self.c_str(), cmd.c_str());
                    fprintf(stderr, "[switch] %s chosen: the program starts again to play it (0x%x)\n",
                        games[chosen].rom.c_str(), (unsigned)rc);
                    if (R_SUCCEEDED(rc))
                    {
                        Achievements::ShutdownNetwork();
                        return false;
                    }
                    remove(chosenMarker.c_str());
                }
            }
            g_canChange = true;
        }
    }
#endif
#ifdef SSR_GBA
    // A GBA game (chosen in the list, which started the program again for it, or from its HOME
    // Menu icon): played here, Pokemon GBA Widescreen built in; then the program starts again for
    // the list, as QUIT does for a DS game.
    if (games[chosen].platform == Launcher::GBA || games[chosen].platform == Launcher::GB)
    {
        const Launcher::Game& game = games[chosen];
        GbaWide::Options o;
        o.roms = game.rom.substr(0, game.rom.find_last_of('/'));
        o.saves = game.folder;
        o.data = paths.config;
        o.states = paths.states;
        o.cacheDir = paths.cache;
        o.cheatsDir = paths.cheats;
        o.fullscreen = true;
        o.ui = GbaHostUi::Api();
        o.accent = Launcher::ConfigValue(SettingsPath(dir), "list_colour");
        Launcher::SyncGbaSettings(SettingsPath(dir), o.data);
        fprintf(stderr, "[switch] GBA: %s, saves in %s\n", game.rom.c_str(), game.folder.c_str());
        GbaRa::Play(game.rom, o, SettingsPath(dir));
        if (!g_self.empty() && envHasNextLoad())
        {
            const std::string cmd = g_self.find(' ') == std::string::npos ? g_self : "\"" + g_self + "\"";
            envSetNextLoad(g_self.c_str(), cmd.c_str());
        }
        return false;
    }
#endif
    const Launcher::Game& game = games[chosen];
    const std::string rom = game.rom, gameDir = game.folder;
    char code[5] = {};
    const std::string layoutCode = game.identity.build ? game.identity.familyCode : game.code;
    memcpy(code, layoutCode.data(), std::min<size_t>(4, layoutCode.size()));
    // SoulSilver and HeartGold (US): the same program, layouts from its own tables.
    const bool heartSilver = IsGame(code, "IPGE") || IsGame(code, "IPKE");
    // The save is named after the game (SoulSilver's name is the one earlier builds used), in
    // the saves folder of the game's own folder.
    fprintf(stderr, "[switch] %s (game code %s), save %s%s\n", rom.c_str(), code[0] ? code : "?",
        SavePath(game).c_str(), ownFolder ? "" : " (from another folder)");
    // The settings: config/settings.cfg inside the app's root folder.
    const std::string cfgPath = SettingsPath(dir);
    g_args = { argc > 0 && argv[0] ? argv[0] : "pokemon-ds-wide", rom, "--save", SavePath(game), "--fullscreen",
               "--config", cfgPath, "--state-dir", paths.states, "--backup-dir", paths.backups,
               "--data-dir", paths.config };
    // A game that is not recompiled (Black, White, Black 2, White 2) comes with its function table, made on the
    // PC by tools/bw2/funcmap.py or tools/bw1/funcmap.py; its layouts follow the functions that
    // run. SoulSilver and HeartGold need none (their layouts come from their own tables, built into the program)
    // and must not be given one: a function table switches to the Black games' layouts.
    // A funcs.txt beside the game is used first (made from the player's ROM by
    // tools/switch/build_game.sh); otherwise the shared build's own, one per version in its
    // romfs (tools/switch/build_game.sh bw), whose overlay bytes are read from the ROM.
    struct stat st;
    std::string funcsPath;
    if (!heartSilver)
    {
        const std::string own = gameDir + "/funcs.txt", builtIn = std::string("romfs:/funcs/") + code + ".txt";
        const std::string builtInBase = std::string("romfs:/funcs/") + BaseGameCode(code) + ".txt";
        const char* hackBase = Launcher::HackBaseCode(code);
        const std::string builtInHack = hackBase ? std::string("romfs:/funcs/") + hackBase + ".txt" : "";
        if (stat(own.c_str(), &st) == 0) funcsPath = own;
        else if (RomfsReady() && stat("romfs:/funcs", &st) == 0)
        {
            if (stat(builtIn.c_str(), &st) == 0) funcsPath = builtIn;
            else if (stat(builtInBase.c_str(), &st) == 0) funcsPath = builtInBase;
            else if (!builtInHack.empty() && stat(builtInHack.c_str(), &st) == 0) funcsPath = builtInHack;
            else
            {
                ShowMessage(std::string("  ") + rom.substr(rom.find_last_of('/') + 1) + " is a game this program does not know\n"
                            "  (game code " + (code[0] ? code : "?") + ").\n\n"
                            "  It plays the English versions of:\n"
                            "    Pokemon Black 2 (IREO), Pokemon White 2 (IRDO), Pokemon Black (IRBO)\n"
                            "    and Pokemon White (IRAO), US and Europe;\n"
                            "    Pokemon SoulSilver (IPGE) and Pokemon HeartGold (IPKE), US, with the\n"
                            "    SoulSilver and HeartGold download;\n"
                            "    Pokemon Platinum (CPUE), with the Platinum download;\n"
                            "    Pokemon Diamond (ADAE) and Pearl (APAE);\n"
                            "    and in Spanish: Black (IRBS), White (IRAS), Black 2 (IRES), White 2 (IRDS),\n"
                            "    Platinum (CPUS), SoulSilver (IPGS), HeartGold (IPKS) and Diamond (ADAS);\n"
                            "    Diamond also in German and Italian, Pearl in French, Spanish, German and Korean.\n"
                            "  Other languages put the game's code in other places.");
                return false;
            }
        }
    }
    const bool funcs = !funcsPath.empty();
    if (funcs)
    {
        fprintf(stderr, "[switch] function table %s\n", funcsPath.c_str());
        g_args.push_back("--funcs");
        g_args.push_back(funcsPath);
    }
    // Black and Black 2 run on melonDS's JIT or its interpreter; so do SoulSilver and HeartGold in a build
    // with the JIT (tools/switch/build.sh with SSR_JIT=ON: about 1.7 times as fast as its
    // recompiled code; a build without the JIT runs the recompiled code, given neither option).
#ifdef JIT_ENABLED
    if (funcs || heartSilver)
    {
        // melonDS's JIT (code translated for the Switch's processor as it runs), unless the
        // L is held while the game starts, or the last start with the JIT never got going (a
        // file made before the start and removed a few seconds into the game says so).
        // Fast memory (the DS's memory mapped where the JIT's code reads it directly, see
        // melonDS/src/ARMJIT_Memory.cpp) likewise: if a start with it did not get going, the
        // next start goes without it, and the one after tries it again.
        bool jit = true, fastMem = true;
        if (FILE* f = fopen(cfgPath.c_str(), "r"))
        {
            char line[128];
            while (fgets(line, sizeof(line), f))
            {
                // (FAST JIT always: "jit=" and "fastmem=" from older versions' EMULATION
                // menu are not read any more, so no one is left on the slower choices.)
                // The widescreen drawing threads on core 0 too (melonDS/src/SsrThreads.h).
                if (!strncmp(line, "wide_core0=", 11) && line[11] == '0') setenv("SSR_WIDE_CORE0", "0", 1);
            }
            fclose(f);
        }
        PadState pad;
        padConfigureInput(1, HidNpadStyleSet_NpadStandard);
        padInitializeDefault(&pad);
        padUpdate(&pad);
        if (jit && (padGetButtons(&pad) & HidNpadButton_L))
        {
            jit = false;
            fprintf(stderr, "[switch] L held: the interpreter this time\n");
        }
        const std::string marker = paths.cache + "/jit-starting", fastMemMarker = paths.cache + "/fastmem-starting";
        if (stat(fastMemMarker.c_str(), &st) == 0)
        {
            // (Fast memory is the likelier cause, so the JIT stays on this time.)
            remove(fastMemMarker.c_str());
            remove(marker.c_str());
            if (jit && fastMem)
            {
                fastMem = false;
                fprintf(stderr, "[switch] the last start with fast memory did not get going: "
                    "the JIT without it this time\n");
            }
        }
        // Switch Frame Tap (a streaming sysmodule, program 0100000000000C20) reads the game's frames
        // as a debugger attached to it. The JIT's fast memory works by memory faults, and those then
        // go to the debugger, not to this program: the game ended as the stream connected. With
        // Frame Tap running, the JIT without fast memory (pm:dmnt asked; failing that, its boot flag).
        if (jit && fastMem && [] {
                constexpr u64 frameTap = 0x0100000000000C20ULL;
                if (R_SUCCEEDED(pmdmntInitialize()))
                {
                    u64 pid = 0;
                    const bool running = R_SUCCEEDED(pmdmntGetProcessId(&pid, frameTap)) && pid != 0;
                    pmdmntExit();
                    return running;
                }
                struct stat flag;
                return stat("sdmc:/atmosphere/contents/0100000000000C20/flags/boot2.flag", &flag) == 0;
            }())
        {
            fastMem = false;
            fprintf(stderr, "[switch] Switch Frame Tap is running (it attaches to the game as a debugger): "
                "the JIT without fast memory\n");
        }
        if (jit && stat(marker.c_str(), &st) == 0)
        {
            jit = false;
            remove(marker.c_str());
            fprintf(stderr, "[switch] the last start with the JIT did not get going: the interpreter this time\n");
        }
        if (jit)
        {
            if (FILE* f = fopen(marker.c_str(), "wb")) fclose(f);
            g_jitMarker = marker;
            if (fastMem)
            {
                if (FILE* f = fopen(fastMemMarker.c_str(), "wb")) fclose(f);
                g_fastMemMarker = fastMemMarker;
            }
        }
        // (Read by the core, melonDS/src/ARMJIT_Memory.cpp, and by MakeConsole.)
        if (!fastMem) setenv("SSR_JIT_NOFASTMEM", "1", 1);
        g_args.push_back(jit ? "--jit" : "--interp");
    }
#else
    if (funcs) g_args.push_back("--interp");
#endif
    if (testRun)
    {
        g_args.insert(g_args.end(), testArgs.begin(), testArgs.end());
        // Each frame is shown alongside the next one's emulation, as in play (see
        // "pipelined" in main.cpp), pictures or not.
        setenv("SSR_PIPELINE", "1", 1);
    }
    for (auto& a : g_args) g_argv.push_back(a.data());
    g_argv.push_back(nullptr);
    argc = (int)g_args.size();
    argv = g_argv.data();
    return true;
}

bool CanChangeGame() { return g_canChange && envHasNextLoad(); }
void ChangeGame() { g_changeGame = true; }

bool LocalTime(int& year, int& month, int& day, int& hour, int& minute, int& second)
{
    // newlib's localtime() knows no time zone here and gives UTC; the game lights the world
    // by the hour, so the console's own zone is asked for.
    u64 now = 0;
    if (R_FAILED(timeGetCurrentTime(TimeType_UserSystemClock, &now))) return false;
    TimeCalendarTime cal;
    TimeCalendarAdditionalInfo info;
    if (R_FAILED(timeToCalendarTimeWithMyRule(now, &cal, &info))) return false;
    year = cal.year;
    month = cal.month;
    day = cal.day;
    hour = cal.hour;
    minute = cal.minute;
    second = cal.second;
    return true;
}

bool IsHandheld()
{
    return appletGetOperationMode() == AppletOperationMode_Handheld;
}

const char* SystemLanguage()
{
    static std::string detected;
    if (!detected.empty()) return detected.c_str();

    Result rc = setInitialize();
    if (R_SUCCEEDED(rc))
    {
        u64 languageCode = 0;
        if (R_SUCCEEDED(setGetSystemLanguage(&languageCode)))
        {
            SetLanguage lang = SetLanguage_ENUS;
            if (R_SUCCEEDED(setMakeLanguage(languageCode, &lang)))
            {
                switch (lang)
                {
                case SetLanguage_JA:    detected = "ja"; break;
                case SetLanguage_ENUS:
                case SetLanguage_ENGB:  detected = "en"; break;
                case SetLanguage_FR:
                case SetLanguage_FRCA:  detected = "fr"; break;
                case SetLanguage_DE:    detected = "de"; break;
                case SetLanguage_IT:    detected = "it"; break;
                case SetLanguage_ES:
                case SetLanguage_ES419: detected = "es"; break;
                case SetLanguage_ZHCN:
                case SetLanguage_ZHTW:
                case SetLanguage_ZHHANS:
                case SetLanguage_ZHHANT: detected = "zh"; break;
                case SetLanguage_KO:    detected = "ko"; break;
                case SetLanguage_NL:    detected = "nl"; break;
                case SetLanguage_PT:
                case SetLanguage_PTBR:  detected = "pt"; break;
                case SetLanguage_RU:    detected = "ru"; break;
                default:                detected = "en"; break;
                }
            }
            else
            {
                char langStr[9] = {0};
                std::memcpy(langStr, &languageCode, sizeof(u64));
                detected = langStr;
            }
            fprintf(stderr, "[switch] detected system language: %s (code 0x%llx, enum %d)\n",
                detected.c_str(), (unsigned long long)languageCode, (int)lang);
        }
        setExit();
    }
    if (detected.empty()) detected = "en";
    return detected.c_str();
}

static Thread g_emuThread;

bool StartThread(void (*entry)(void*), void* arg)
{
    if (R_FAILED(threadCreate(&g_emuThread, entry, arg, nullptr, 0x400000, 0x2C, 0))) return false;
    if (R_FAILED(threadStart(&g_emuThread)))
    {
        threadClose(&g_emuThread);
        return false;
    }
    return true;
}

void JoinThread()
{
    threadWaitForExit(&g_emuThread);
    threadClose(&g_emuThread);
}

void MoveMainThread()
{
    const Result rc = svcSetThreadCoreMask(CUR_THREAD_HANDLE, 2, 1 << 2);
    fprintf(stderr, "[switch] main thread to core 2: 0x%x\n", (unsigned)rc);
}

void JitStarted()
{
    if (!g_fastMemMarker.empty())
    {
        remove(g_fastMemMarker.c_str());
        g_fastMemMarker.clear();
    }
    if (g_jitMarker.empty()) return;
    remove(g_jitMarker.c_str());
    g_jitMarker.clear();
    fprintf(stderr, "[switch] the JIT is running\n");
}

std::string Status()
{
    // Test runs only, one session at a time, each closed straight after. The clocks come from
    // the system's pcv service and the temperatures from ptm, and pcv stops the whole console
    // when it has no room for another session (fatal 2011-0102, "out of session memory"; sys-clk
    // opens its own several times a second). That happened twice, both times a few seconds into
    // a game, at this line's first reading, when the three clock sessions were opened and kept
    // for the whole game. A player's log does without these numbers.
    if (!g_test.active) return {};
    char buf[128];
    int n = 0;
    buf[0] = 0;
    u32 mhz[3] = {};
    bool clocks = hosversionAtLeast(8, 0, 0) && R_SUCCEEDED(clkrstInitialize());
    if (clocks)
    {
        const PcvModuleId modules[3] = { PcvModuleId_CpuBus, PcvModuleId_GPU, PcvModuleId_EMC };
        for (int i = 0; i < 3 && clocks; i++)
        {
            ClkrstSession s;
            clocks = R_SUCCEEDED(clkrstOpenSession(&s, modules[i], 3));
            if (!clocks) break;
            clocks = R_SUCCEEDED(clkrstGetClockRate(&s, &mhz[i]));
            clkrstCloseSession(&s);
        }
        clkrstExit();
    }
    if (clocks)
        n += snprintf(buf + n, sizeof(buf) - n, "cpu %u gpu %u mem %u MHz", mhz[0] / 1000000, mhz[1] / 1000000, mhz[2] / 1000000);
    if (hosversionAtLeast(10, 0, 0) && R_SUCCEEDED(tsInitialize()))
    {
        const TsDeviceCode places[2] = { TsDeviceCode_LocationExternal, TsDeviceCode_LocationInternal };
        float temp[2] = {};
        bool ok = true;
        for (int i = 0; i < 2 && ok; i++)
        {
            TsSession s;
            ok = R_SUCCEEDED(tsOpenSession(&s, places[i]));
            if (!ok) break;
            ok = R_SUCCEEDED(tsSessionGetTemperature(&s, &temp[i]));
            tsSessionClose(&s);
        }
        if (ok) n += snprintf(buf + n, sizeof(buf) - n, "%schip %.0fC board %.0fC", n ? ", " : "", temp[0], temp[1]);
        tsExit();
    }
    return buf;
}

void ForceExit()
{
    fflush(stderr);
    svcExitProcess();
    for (;;) {}
}

extern "C" void SsrJitRelease();

void Finish()
{
    JitStarted(); // (an ordinary exit: the JIT did start)
    SsrJitRelease(); // (the JIT's code memory given back: without that the Homebrew Menu cannot start the game list again)
    // QUIT in the pause menu, for a game chosen from the game list: the Homebrew Menu's loader
    // starts the program again, which shows the list.
    if (g_changeGame && !g_self.empty())
    {
        const std::string cmd = g_self.find(' ') == std::string::npos ? g_self : "\"" + g_self + "\"";
        const Result rc = envSetNextLoad(g_self.c_str(), cmd.c_str());
        fprintf(stderr, "[switch] back to the game list: 0x%x\n", (unsigned)rc);
    }
    fflush(stderr);
    if (TestRun::Finish(g_test))
    {
        // The next run: the Homebrew Menu's loader starts the .nro again once this one ends
        // (if it cannot, starting it again by hand does the same).
        if (!g_self.empty() && envHasNextLoad())
        {
            const std::string cmd = g_self.find(' ') == std::string::npos ? g_self : "\"" + g_self + "\"";
            const Result rc = envSetNextLoad(g_self.c_str(), cmd.c_str());
            fprintf(stderr, "[test] starting again for the next run: 0x%x\n", (unsigned)rc);
        }
        else fprintf(stderr, "[test] start the game again for the next run\n");
        fflush(stderr);
    }
    Achievements::ShutdownNetwork();
}
}
#endif
