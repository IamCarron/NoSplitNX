// Boundless Black 2's Mega Evolution in a double or triple battle: its sphere drawn beside the screen, half
// of it or a slice at the edge, while the Pokemon it is for is somewhere else.
//
// The hack draws the sphere (and the light and the pieces around it) in the 3D engine's screen space,
// over the battle, centred where the Pokemon Mega Evolving is on the screen: worked out once, from the
// Pokemon's place in the arena through the battle camera's matrices, as the effect starts, and kept.
// The camera then is the one every turn starts from, which in a triple battle has the player's left
// Pokemon 49 pixels past the screen's left edge and the right one at its right edge, and in a double
// battle the player's left one 16 pixels in from the left edge. The hack's own camera move to the Pokemon
// comes a second and a half later, after the sphere has grown, and the sphere stays where it was worked
// out. On a DS too.
//
// Done here instead, from outside the game, in double and triple battles: as the hack starts the effect
// for a battle position (its state, at HackWork, switched on), if the Pokemon at that position is more
// than a quarter of the screen from its middle, the battle camera starts the move the hack makes later
// anyway (the game's own camera for that position in that kind of battle, over 24 frames, the way the
// game moves it), and while it moves the hack's kept place is forgotten after each frame, so that it is
// worked out again where the Pokemon is. The camera is where it goes well before the sphere shows (some
// 70 frames on). It then stays on the Pokemon until the effect is over: the hack moves it back to where
// every turn starts after the sphere has burst, before the Pokemon's new form is shown, which would show
// that over another Pokemon. Each camera move meanwhile (BtlvCamera_MoveTo, seen as it starts: MoveTo
// below) goes where the camera already is instead, and the last one's own place is where the camera goes
// once the effect is over.
//
// Black 2's battle code (overlay 168, the same in the hack) and the hack's own code at these places are
// checked first, every frame: anything else there (another version of the hack, or no battle) and
// nothing is done. The game's memory is reached through Bb2Memory (melonDS's in the frontend,
// bb2_mega_camera_nds.h).
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

struct Bb2Memory
{
    virtual ~Bb2Memory() = default;
    virtual uint32_t Read(uint32_t addr) = 0;              // a word of main RAM
    virtual void Write(uint32_t addr, uint32_t value) = 0; // and written
    virtual uint32_t* At(uint32_t addr) = 0;               // a word as the game's processor sees it (its data TCM, where its
                                                           // stack is, before main RAM); null elsewhere
    virtual uint32_t Reg(int r) = 0;                       // the game's processor's register r
};

class Bb2MegaCamera
{
public:
    void Init(const std::string& gameCode, Bb2Memory* memory)
    {
        mem = gameCode == "IMWE" ? memory : nullptr;
        wasOn = moving = holding = haveAfter = false;
    }
    bool On() const { return mem != nullptr; }

    // After every frame (the emulation's thread).
    void DoFrame()
    {
        if (!mem) return;
        if (!CodeMatches()) { wasOn = moving = holding = haveAfter = false; return; }
        const uint32_t g = W(BtlvGlobal);
        const uint32_t cam = InRam(g) ? W(g + 0x19C) : 0; // (BtlvEffect_GetCamera)
        if (!InRam(cam)) { wasOn = moving = holding = haveAfter = false; return; }
        if (!W(HackWork + 0x10))
        {
            // (The effect over: the camera where the hack last moved it, if it is still.)
            if (holding && haveAfter && !(W(cam + 0x14) & 3)) StartMove(cam, after);
            wasOn = moving = holding = haveAfter = false;
            return;
        }
        if (!wasOn)
        {
            wasOn = true;
            const uint32_t pos = W(HackWork + 0x14), style = W(g + 0x1BC);
            // (A double battle, positions 2 to 5, or a triple battle, 2 to 7; the camera still.)
            const uint32_t* table = style == 1 ? DoubleCameras : style == 2 ? TripleCameras : nullptr;
            double x;
            if (table && pos >= 2 && pos <= (style == 1 ? 5u : 7u) && !(W(cam + 0x14) & 3) && ScreenX(g, pos, x) && std::fabs(x) > 64)
            {
                for (int k = 0; k < 6; k++) held[k] = W(table[k / 3] + 12 * (pos - 2) + 4 * (k % 3));
                StartMove(cam, held);
                moving = holding = true;
            }
        }
        if (moving)
        {
            if (W(cam + 0x14) & 3) mem->Write(HackWork + 0x20, 0); // (worked out again in the next frame)
            else moving = false; // (worked out in this one where the camera stopped: kept)
        }
    }

    // BtlvCamera_MoveTo(camera, place, look at, frames, ...) starting (called from the emulated processor:
    // the frontend's FuncWatch::AddOnEnter): while the camera is kept on the Pokemon, its place and what it
    // looks at (vectors of 3, either may be null) are the kept ones, and the ones it was given are kept
    // for later.
    static void MoveTo(void* user)
    {
        Bb2MegaCamera& self = *static_cast<Bb2MegaCamera*>(user);
        if (!self.mem || !self.holding) return;
        for (int v = 0; v < 2; v++)
        {
            const uint32_t at = self.mem->Reg(1 + v);
            if (!at) continue;
            for (int k = 0; k < 3; k++)
            {
                uint32_t* w = self.mem->At(at + 4 * k);
                if (!w) return;
                self.after[v * 3 + k] = *w;
                *w = self.held[v * 3 + k];
            }
        }
        self.haveAfter = true;
    }

    static constexpr uint32_t BtlvGlobal = 0x021F4240;    // Black 2's battle view
    // Its camera for each position (from 2): its place, and what it looks at; in a double battle, and a triple one.
    static constexpr uint32_t DoubleCameras[2] = { 0x021F4084, 0x021F40B4 };
    static constexpr uint32_t TripleCameras[2] = { 0x021F40E4, 0x021F412C };
    static constexpr uint32_t CameraMtx = 0x02143A58;     // the camera's matrix (4x3) and the projection (4x4)
    static constexpr uint32_t ProjMtx = 0x02143A14;
    static constexpr uint32_t HackWork = 0x023D0514;      // the hack's effect: +0x10 on, +0x14 the position, +0x20 its place kept

    struct CodeWord { uint32_t at, word; };
    static const CodeWord* Code(size_t& count)
    {
        static const CodeWord code[] = {
            // BtlvEffect_GetBattleStyle and BtlvEffect_GetCamera: ldr r0, =BtlvGlobal ... ldr r0, [r1, #0x1BC / #0x19C]
            { 0x021E00E8, 0x68014802 }, { 0x021E00EC, 0x0080206F }, { 0x021E00F0, 0x47705808 }, { 0x021E00F4, BtlvGlobal },
            { 0x021E005C, 0x68014802 }, { 0x021E0060, 0x00802067 }, { 0x021E0064, 0x47705808 }, { 0x021E0068, BtlvGlobal },
            // BtlvEffvm_CmdCameraMovePreset's tables for a double and a triple battle
            { 0x021E18AC, DoubleCameras[0] }, { 0x021E18B8, DoubleCameras[1] }, { 0x021E18C4, TripleCameras[0] }, { 0x021E18D0, TripleCameras[1] },
            // the hack's place of its effect (0x023CF8E8) and how it works out a Pokemon's place (0x023CF7E8)
            { 0x023CF8E8, 0x4C0FB570 }, { 0x023CF8EC, 0x6923000D }, { 0x023CF8F0, 0xD0142B00 }, { 0x023CF928, HackWork },
            { 0x023CF7E8, 0x4B38B5F0 }, { 0x023CF7EC, 0x681BB09B }, { 0x023CF8D0, CameraMtx }, { 0x023CF8D8, ProjMtx },
        };
        count = sizeof code / sizeof code[0];
        return code;
    }

private:
    Bb2Memory* mem = nullptr;
    bool wasOn = false, moving = false;
    bool holding = false;       // the camera kept on the Pokemon until the effect is over
    uint32_t held[6] = {};      // there: its place and what it looks at
    bool haveAfter = false;     // where the hack last moved it meanwhile
    uint32_t after[6] = {};

    static bool InRam(uint32_t a) { return a >= 0x02000000 && a < 0x02400000 && !(a & 3); }
    uint32_t W(uint32_t a) const { return mem->Read(a); }
    double F(uint32_t a) const { return (int32_t)W(a) / 4096.0; }

    bool CodeMatches() const
    {
        size_t n;
        const CodeWord* code = Code(n);
        for (size_t i = 0; i < n; i++)
            if (W(code[i].at) != code[i].word) return false;
        return true;
    }

    // Where the Pokemon at battle position `pos` is across the screen, -128 to 128, as the hack works it out:
    // its sprite's place in the arena (BtlvMcss's entry for the position: the sprite's place and its
    // offset), through the camera's matrix and the projection.
    bool ScreenX(uint32_t g, uint32_t pos, double& x) const
    {
        const uint32_t table = W(g + 0x190);
        if (!InRam(table)) return false;
        for (uint32_t e = table + 8; e < table + 0x510; e += 0x5C)
        {
            const uint32_t mcss = W(e);
            if (!InRam(mcss) || W(e + 0x48) != pos) continue;
            const double v[3] = { F(mcss + 0xE0) + F(mcss + 0x11C), F(mcss + 0xE4) + F(mcss + 0x120), F(mcss + 0xE8) + F(mcss + 0x124) };
            double c[4] = { 0, 0, 0, 1 };
            for (int j = 0; j < 3; j++)
            {
                for (int k = 0; k < 3; k++) c[j] += v[k] * F(CameraMtx + (k * 3 + j) * 4);
                c[j] += F(CameraMtx + (9 + j) * 4);
            }
            double p[4] = {};
            for (int j = 0; j < 4; j++)
                for (int k = 0; k < 4; k++) p[j] += c[k] * F(ProjMtx + (k * 4 + j) * 4);
            if (p[3] <= 0) return false;
            x = p[0] / p[3] * 128;
            return true;
        }
        return false;
    }

    // BtlvCamera_MoveTo's work, to `to` (its place, then what it looks at): where it goes (+0x30 its place,
    // +0x3C what it looks at), a step each frame (+0x48, +0x54; never 0 short of the end, so that it
    // gets there), no waits (+0x6C, +0x70, +0x74), and both moving (+0x14).
    void StartMove(uint32_t cam, const uint32_t* to)
    {
        constexpr int32_t frames = 24;
        for (int k = 0; k < 6; k++)
        {
            const int32_t d = (int32_t)to[k] - (int32_t)W(cam + 0x18 + 4 * k);
            int32_t step = d / frames;
            if (!step && d) step = d > 0 ? 1 : -1;
            mem->Write(cam + 0x30 + 4 * k, to[k]);
            mem->Write(cam + 0x48 + 4 * k, (uint32_t)step);
        }
        mem->Write(cam + 0x6C, 0);
        mem->Write(cam + 0x70, 0);
        mem->Write(cam + 0x74, 0);
        mem->Write(cam + 0x14, W(cam + 0x14) | 3);
    }
};
