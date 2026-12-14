# NoSplitNX

**A Nintendo Switch–first widescreen Pokémon collection: DS, GBA and GB/GBC in one console-native 16:9 homebrew with 60 fps interpolation, a Poké-Modern UI, PokeDaisy Companion, Field HUD, Quick Menu (`L3`) and Rewind.**

NoSplitNX brings DS, Game Boy Advance and Game Boy / Color Pokémon titles together in a single standalone Nintendo Switch `.nro`. Every screen is built for **1280×720** handheld and docked play: no two-screen clutter, no PC menus bolted onto a controller, and no ROM bytes or third-party artwork bundled in the release.

| Latest Release | Install Guide | Target Platform |
|---|---|---|
| [**nosplitnx-switch.zip**](../../releases/latest) | [Quick Setup](#quick-setup) | Nintendo Switch (`Atmosphère` / full-RAM Homebrew) |

![NoSplitNX Poké-Modern Switch Launcher](docs/screenshots/switch-launcher.png)

---

## Why NoSplitNX

- **Poké-Modern 60 fps Switch Launcher:** hardware-style cartridge cards with **All**, **DS**, **GBA** and **GB/C** tabs, a hero showcase card with live 9-band ROM-music visualiser, 7 colour themes (`Red`, `Blue`, `Green`, `Purple`, `Gold`, `Pink`, `Teal`), custom wallpapers, touch + controller navigation and L1/sprite-cached 60 fps rendering.
- **Floating Side-Drawer Pause Menu (`+`):** translucent left-hand drawer that keeps your live 16:9 game visible alongside toggles, volume/slot controls, save backups, cheats and synced **7-language** UI (`English`, `Spanish`, `Italian`, `French`, `German`, `Japanese`, `Korean`).
- **One 16:9 Widescreen Picture:** deko3D hardware-accelerated wide 3D + adaptive 60 fps interpolation on DS, static & dynamic widescreen (`WIDE`) on GBA and GB/GBC, **Screen Layout** / dedicated **Battle Layout** switching, and **Overworld / Battle Zoom**.
- **Built-in PokeDaisy Companion, Field HUD & Quick Menu (`L3`):** live Pokédex, Party, Bag, World Map (smartly gated when ROM hacks lack valid map data), minimalist Field HUD bar, **Quick Menu (`L3`)** for owned key items/actions, Battle Strip plates and **Rewind**.
- **Self-Contained SD Card & OTA Updates:** everything lives cleanly inside `/switch/nosplitnx/` with automatic ZIP unpacking, on-the-fly ROM hack soft patching (`.ips`, `.ups`, `.bps`, `.xdelta`), HOME Menu icon forwarders, cover downloads and built-in **Stable / Beta** updates.

| Floating Pause Drawer (`+`) | Console-Native Settings |
|---|---|
| ![NoSplitNX floating pause drawer](docs/screenshots/switch-pause-menu.png) | ![NoSplitNX Switch settings](docs/screenshots/switch-settings.png) |

---

## What You Can Play

| System | Supported Games & Hacks | Presentation |
|---|---|---|
| **Nintendo DS** | Black 2, White 2, Black, White, SoulSilver, HeartGold, Platinum, plus Diamond and Pearl (experimental) | Unified 16:9 widescreen, GPU-rendered wide 3D (deko3D), adaptive 60 fps interpolation, touch plates beside the action |
| **Game Boy Advance** | Emerald, FireRed, LeafGreen, Ultra Violet, Generation 3 Evolved, plus dozens of decomp hacks (*Lazarus*, *Seaglass*, *Odyssey*, *Gaia*, *SoulGold*, *Heart & Soul*, *Recharged Yellow*, etc.) | Full-patch widescreen & extended battle scenes, or dynamic `WIDE` overworld widescreen + **Zoom & Look-Around** |
| **Game Boy / Color** | Red, Blue, Yellow, Gold, Silver, Crystal, plus *Crystal Legacy*, *Crystal Clear*, *Polished Crystal* and more | True widescreen GBC view with PokeDaisy Companion & Rewind |
| **ROM Hacks & Patches** | Pre-patched ROMs or `.ips`, `.ups`, `.bps` and `.xdelta` patches placed beside clean base ROMs | Isolated `.sav` per hack + automatic base ROM matching and soft patching |
| **Regional Versions** | 42 exact DS ROM builds across English, Spanish, French, German, Italian, Japanese & Korean ([details](#regional-versions)) | Auto-detected ROM fingerprints, separate regional saves, synced Companion & UI strings |

### Boundless Black 2

NoSplitNX natively recognises **Boundless Black 2 v1.0, v1.0.9 and v1.1.0 (EN & ES)** directly from their ARM9 signatures:

- Use your original ROM (`IMWE`) or an already-adjusted `IREO` copy without modifying headers; each build starts cleanly with isolated **1 MB flash saves**. Unrecognised Boundless builds are blocked before save load to protect existing data.
- Boundless uses retail single-screen layouts and controller-driven battle buttons; Companion, Field HUD and Modern battle strip remain disabled for Boundless because retail Black 2 RAM offsets do not match the hack.
- Adaptive 3D interpolation backs off automatically during heavy cutscenes or sustained slowdown on Switch (disabling **60 FPS** removes extra 3D frames; the FPS counter counts presented frames).

---

## Quick Setup

1. **Download [`nosplitnx-switch.zip`](../../releases/latest)** and extract it to the root of your Switch SD card. This sets up `/switch/nosplitnx/`.
2. **Copy your ROMs** (`.nds`, `.gba`, `.gb`, `.gbc`) into `/switch/nosplitnx/roms/`. Loose files, 1-level subfolders (`roms/DS/`, `roms/GBA/`, etc.), ROM hack patch files and `.zip` archives (unpacked once automatically) all work.
3. Under **Atmosphère**, hold **R** while launching any installed title on your HOME Menu to open the Homebrew Menu with full memory (*Album / Applet mode does not have enough memory*).
4. Launch **NoSplitNX**, press **Y** for Settings if you want to customise language, theme, covers or HOME Menu icons, and pick a game.

### SD Card Layout (`/switch/nosplitnx/`)

All user data stays organised inside a single directory so your SD root and `/switch/` never get cluttered:

| Folder | Purpose |
|---|---|
| `roms/` | DS, GBA and GB/C ROMs, `.zip` packages, soft patches and 1-level subfolders |
| `saves/` | Isolated per-game & per-hack saves (`.sav`) |
| `states/` | Save states (`1–3`) and quick / auto-resume states |
| `backups/` | Automatic dated save backups (created at boot and every 30 minutes) |
| `cheats/` | Action Replay `usrcheat.dat` database and per-game `.txt` cheat files |
| `icons/` | Custom or downloaded cover art (`<CODE>.png` or ROM name) and `background.png` / `.jpg` |
| `config/` | `settings.cfg`, `gba-settings.ini`, `sgdb_api_key.txt`, `firmware.bin`, caches and PokeDaisy data |
| `logs/` | Diagnostic logs (`game.log`, `game-previous.log`) |

---

## Switch Launcher, Covers & HOME Menu Icons

- **ROM Soundtrack Preview:** selecting a title extracts and plays its own title/music track straight from your ROM alongside a live 9-band audio visualiser (volume configurable in Settings).
- **Custom Looks:** pick from 7 accent colours in **Settings → Game List → Colour**, or place `background.jpg` / `background.png` (`1280×720` or `1920×1080`) inside `/switch/nosplitnx/` or `icons/` and set **Background** to **Your Picture**.
- **Download Covers:** in Launcher Settings (**Y**), choose **Download Covers** to fetch missing box art into `icons/` — Libretro Thumbnails is used automatically for official titles, and [SteamGridDB](https://www.steamgriddb.com) is used for ROM hacks when you add a free key to `/switch/nosplitnx/config/sgdb_api_key.txt`.
- **HOME Menu Icons (Forwarders):** press **Y → HOME Menu Icons** directly on your Switch (sigpatches required, no PC needed) to install standalone HOME Menu shortcuts using each game's cover art or a generated cartridge icon.

---

## Controls

Every action can be remapped under **Controls → Keys and Buttons** (for Pro Controller, Joy-Con or adapters via `sys-con` / MissionControl). Both handheld touch and full controller navigation are supported in every menu.

| Input | In Game | In Launcher / Menus |
|---|---|---|
| **D-pad / Left Stick** | Move | Navigate carousel / drawer |
| **A / B** | Game A / B | Confirm / Back |
| **X / Y** | Game X / Y | **Y**: Settings · **X**: Random game |
| **L / R** | Game L / R | Switch platform tabs (`ALL`, `DS`, `GBA`, `GB/C`) |
| **ZR** | Fast forward (hold or toggle, configure in Controls) | – |
| **ZL** | Tap touch screen at cursor | – |
| **Right Stick** | Move touch cursor (docked) / pan zoomed overworld | – |
| **L3** *(click Left Stick)* | Open **Quick Menu** (owned items, Field HUD, Companion, Flight) | – |
| **R3** *(click Right Stick)* | Swap / reveal second DS screen or cycle Overworld Zoom | – |
| **+** | Open floating Pause Drawer (`+` and `−` together press GBA Start) | Quit to Homebrew Menu |
| **−** *(Select)* | DS Select · `SELECT + L / R` Save / Load quick state (when enabled) | – |
| **Touchscreen** | Direct touch on DS lower screen / plates (handheld) | Tap buttons, tabs & drag carousel |

---

## In-Game Features

- **Flexible Display & Zoom:** keep **Merged** widescreen as default or switch to **Hybrid**, **Side**, **Stacked**, **Top Only** or **Bottom Only**; assign a separate **Battle Layout** automatically during battles; zoom DS overworlds (`1.1×–1.5×`, `2×`) with Right-Stick panning + **Auto Zoom In** on dialogues, plus Gen 5 **Battle Zoom** (`1.25×`, `1.5×`).
- **Battle Strip Styles:** use **Modern** (live PokeDaisy Battle Strip, default) or classic **Strip / Standard** DS plates, with Mega Evolution support for *HG-Engine* ROM hacks.
- **Fast Forward Audio & Speed:** toggle **ZR** fast forward with **Fast Forward Music** set to **Steady** (normal speed & pitch) or **Sped Up** across both DS and GBA/GBC.
- **Save States, Rewind & Recovery:** 3 save-state slots, `SELECT + L / R` shortcuts, **Rewind** on GBA/GBC, **Undo Last Load**, **Retry Last Battle**, **Undo Turn** and automatic **Save Backups** restorable from the pause drawer.
- **Time, Slot 2 & Memory Link:** advance the **Game Clock** for time-of-day/seasonal events, mount a GBA cartridge in **Slot 2** for Gen 4 Pal Park / dual-slot spawns, and trigger **Memory Link** from Black/White into Black 2/White 2.
- **Optional Gameplay Modifiers (OFF by default):** under **Settings → Gameplay** enable **HMs Without Teaching / No HMs**, **Exp All / Exp Share**, **Perfect IVs**, **No EVs**, **Level Cap**, **Shiny Odds**, **Reusable TMs**, **Instant Text**, **Run Indoors** or **Wild Encounters** (pauses RetroAchievements automatically while active).
- **Cheats & RetroAchievements:** 15 built-in Action Replay codes per DS game plus external `usrcheat.dat` and `<CODE>.txt` cheat lists in `cheats/`, alongside casual-mode **RetroAchievements** (`Modern` or `Classic` unlock banners via Wi-Fi).

---

## Screenshots & Regional Versions

| Game / Feature | Preview |
|---|---|
| **Black 2 / White 2** *(Single, Double, Triple, Rotation & Gen 5 Widescreen)* | ![Black 2 battle](docs/screenshots/black2-black-kyurem-battle.jpg) ![White 2 battle](docs/screenshots/white2-white-kyurem-battle.jpg) |
| **HeartGold / SoulSilver** *(Partner follower, Johto/Kanto & Battle Yes/No plates)* | ![SoulSilver battle](docs/screenshots/soulsilver-lugia-battle.gif) ![SoulSilver following](docs/screenshots/soulsilver-lugia-following.jpg) |
| **Black / White** *(Unova overworld & widescreen double battles)* | ![Black Reshiram double](docs/screenshots/black-reshiram-double.jpg) ![Nimbasa City](docs/screenshots/black-nimbasa.jpg) |
| **Platinum / Diamond / Pearl** *(Sinnoh weather, Underground & Pokétch swap)* | ![Platinum battle](docs/screenshots/platinum-infernape-battle.jpg) ![Platinum Snowpoint](docs/screenshots/platinum-snowpoint.jpg) |
| **GBA & GB/C** *(Widescreen overworlds, extended battles & dynamic decomp hacks)* | ![Emerald Rayquaza battle](docs/screenshots/gba-emerald-rayquaza-battle.gif) |

### Regional Versions

42 exact DS ROM builds are validated before launch across **English, Spanish, French, German, Italian, Japanese and Korean** (Black, White, Black 2, White 2, SoulSilver, HeartGold, Platinum; plus Diamond/Pearl as experimental). GBA widescreen patches support English, French, German, Spanish, Italian and Japanese editions.

### Using Existing Saves

Place `.sav` files inside `/switch/nosplitnx/saves/` (`black2.sav`, `white2.sav`, `black.sav`, `white.sav`, `soulsilver.sav`, `heartgold.sav`, `platinum.sav`, `emerald.sav`, `firered.sav`, `leafgreen.sav`). Regional editions (e.g. `heartgold-es.sav`) and ROM hacks automatically use isolated save names. Legacy `.dsv` / `.duc` saves can be converted with [`tools/bw2/convert_save.py`](tools/bw2/convert_save.py).

---

## Recommended `sys-clk` Clocks

NoSplitNX leaves console clocks untouched; for locked 60 fps in heavy 3D DS towns and battles, configuring [sys-clk](https://github.com/retronx-team/sys-clk) is recommended:

| Profile | Handheld | Docked |
|---|---|---|
| **CPU** | 1581 MHz *(or 1785 MHz)* | 1785 MHz |
| **GPU** | 460 MHz | 768 MHz |
| **Memory** | 1600 MHz | 1600 MHz |

---

## Under the Hood

NoSplitNX pairs the [melonDS](https://melonds.kuribo64.net) DS JIT core with a customised widescreen [mGBA](https://mgba.io) core and a Switch **deko3D** wide-3D + 60 fps interpolation renderer. Above the emulation cores, a scene-aware layout engine tracks overworld, battle, bag and menu states to compose one unified 16:9 picture alongside the PokeDaisy Companion runtime. CI builds compile natively for Switch via devkitPro and verify core logic with host C++/Python regression suites — see [AGENTS.md](AGENTS.md) for codebase architecture.

---

## Credits and Licence

NoSplitNX builds upon the open-source Pokémon emulation ecosystem:

- [mamesj/fulldex](https://github.com/mamesj/fulldex) (**Tripp Lyons**, `PR #320` HG/SS transitions, and upstream contributors): multi-game Switch foundation, layouts, regional mappings and QoL base.
- **[@Zannael](https://github.com/Zannael)**: initial [Pokémon Boundless Black 2](docs/boundless-compatibility.md) compatibility (v1.0 & v1.0.9), growable 1 MB Flash saves for ROM hacks, Switch compositor overlay fixes and adaptive 3D interpolation backoff.
- [ClickingMaster/ssrecomp](https://github.com/ClickingMaster/ssrecomp): original single-screen SoulSilver recompiler project.
- [PokeDaisy](https://github.com/lidor30/pokedaisy) by Lidor Itzhari (`Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy`, `GPL-3.0`): dynamic GBA/GBC `WIDE` widescreen rebuild, Rewind, Field HUD, Quick Menu, Boundless Black 2 build signatures (`d006d66`) and the live Companion across GB, GBC, GBA and DS.
- [melonDS](https://melonds.kuribo64.net) & [mGBA](https://mgba.io) / Pokémon GBA Widescreen: DS and GBA/GBC emulation cores.
- [sphaira](https://github.com/ITotalJustice/sphaira): on-console HOME Menu forwarder generation.
- DeadSkullzJr, libretro-database, Libretro Thumbnails and SteamGridDB: cheat databases and cover artwork sources.

Licensed under **GPL-3.0-or-later** (see [LICENSE](LICENSE)).
*Not affiliated with or endorsed by Nintendo, Game Freak or The Pokémon Company. Pokémon is a trademark of its respective owners.*

Made with ♥ by [IamCarron](https://github.com/IamCarron). Built with the help of AI.
