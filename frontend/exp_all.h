// EXP. ALL (off to start): every Pokemon in the party that can still battle (not an egg, not fainted)
// gets the whole of a win's Exp. Points, and its EVs, as if it had fought. Changed in the game's own
// battle code while its battle overlay is in memory, and put back as it was when turned off.
//
// Diamond, Pearl, Platinum, HeartGold, SoulSilver (pokeplatinum's battle_script.c): BtlCmd_CalcExpGain
// counts the Pokemon that fought (sideGetExpMask) and divides the Exp. Points between them; the get-Exp.
// task gives them to the ones in the mask. Six changes: in the count, the HP check calls the game's own
// Pokemon_CanBattle instead (HP and not an egg) and the mask test is gone; both divisions by the count
// divide by 1; in the task, the search for the next Pokemon stops at every slot, its HP check is
// Pokemon_CanBattle too and the mask test before "gained Exp." is gone.
// Black, White, Black 2, White 2: the Exp. Points are worked out per party slot from the list of the
// Pokemon that fought; two branches go (the list's count counts every Pokemon on it, and every party
// Pokemon gets each one's share), so each gets the whole amount (the second is the branch DeadSkullzJr's
// "All Party Pokemon Earns EXP and EVs" Action Replay code takes out). The party loop's own check skips
// only a fainted Pokemon, so it calls the battle's check that skips an egg too.
//
// Everything is found in the player's ROM by the instructions themselves, not by addresses, so every
// release and language with the same code works (checked on the US, European, Spanish, German, French,
// Italian, Japanese and Korean carts of all nine games; not the first Japanese Diamond and Pearl, whose
// battle code is laid out otherwise: there it is N/A). A ROM hack whose battle code is not the same is
// N/A as well.
#pragma once
#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "ndsoverlays.h"

#ifndef FULLDEX_NO_MELONDS
#include "NDS.h"
#endif

class ExpAll
{
public:
    bool on = false;

    struct Patch { uint32_t at; uint16_t from, to; };

    // Finds the changes in the ROM (at the game's start). gameCode: the ROM's four letters.
    void Init(const std::string& romPath, const std::string& gameCode)
    {
        patches.clear();
        retarget.clear();
        state = NONE;
        frames = 0;
        canBattle = 0;
        if (gameCode.size() < 3) return;
        const std::string g = gameCode.substr(0, 3);
        int overlay = -1;
        gen5 = false;
        if (g == "ADA" || g == "APA") overlay = 11;
        else if (g == "CPU") overlay = 16;
        else if (g == "IPK" || g == "IPG") overlay = 12;
        else if (g == "IRB" || g == "IRA") { overlay = 93; gen5 = true; }
        else if (g == "IRE" || g == "IRD") { overlay = 167; gen5 = true; }
        if (overlay < 0) return;
        NdsOverlays rom;
        const NdsOverlays::Overlay* ov = rom.Open(romPath) ? rom.Get((uint32_t)overlay) : nullptr;
        if (!ov) { fprintf(stderr, "[exp all] could not read the battle overlay: EXP. ALL is N/A\n"); state = FAILED; return; }
        const bool found = gen5 ? FindGen5(ov->data, ov->ram) : FindGen4(ov->data, ov->ram);
        if (!found)
        {
            patches.clear();
            retarget.clear();
            state = FAILED;
            fprintf(stderr, "[exp all] the battle's Exp. Points code is not as in the released games: EXP. ALL is N/A\n");
            return;
        }
        state = gen5 ? READY : ARM9;
        fprintf(stderr, "[exp all] %zu changes found in overlay %d%s\n", patches.size() + retarget.size() * 2, overlay,
                gen5 ? "" : " (Pokemon_CanBattle looked for once the game runs)");
    }

    // Not N/A: found (Gen 4: Pokemon_CanBattle still to be found, or found).
    bool Supported() const { return state == ARM9 || state == READY; }

#ifndef FULLDEX_NO_MELONDS
    // After every frame (the emulation's thread).
    void DoFrame(melonDS::NDS& nds)
    {
        if (state == ARM9)
        {
            if (!on || ++frames < 120) return; // (the main program is in place by then)
            if (!FindCanBattle(nds)) { state = FAILED; fprintf(stderr, "[exp all] Pokemon_CanBattle not found: EXP. ALL does nothing here\n"); return; }
            state = READY;
        }
        if (state != READY) return;
        // (Checked every frame and put right: the overlay loaded or not, a state loaded, a reset, the setting
        // changed. Only when every place holds what it should before: another overlay at these addresses is
        // left alone.)
        if (on ? Holds(nds, false) : Holds(nds, true))
        {
            for (const Patch& p : patches) nds.ARM9Write16(p.at, on ? p.to : p.from);
            for (const Bl& b : retarget)
            {
                nds.ARM9Write16(b.at, on ? b.to[0] : b.from[0]);
                nds.ARM9Write16(b.at + 2, on ? b.to[1] : b.from[1]);
            }
            if (on != applied) fprintf(stderr, "[exp all] %s\n", on ? "on in this battle code" : "put back");
            applied = on;
        }
    }
#endif

    // (tests and tools/expall: what was found)
    const std::vector<Patch>& Patches() const { return patches; }
    size_t Retargets() const { return retarget.size(); }

private:
    enum { NONE, FAILED, ARM9, READY } state = NONE;
    bool gen5 = false, applied = false;
    int frames = 0;
    struct Bl { uint32_t at; uint16_t from[2], to[2]; };
    std::vector<Patch> patches;
    std::vector<Bl> retarget; // (Gen 4: the two HP checks' calls, to Pokemon_CanBattle once it is found)
    uint32_t getValue = 0, canBattle = 0;
    int hp = 0;

    static uint16_t H(const std::vector<uint8_t>& b, size_t o) { return o + 2 <= b.size() ? (uint16_t)(b[o] | b[o + 1] << 8) : 0; }
    static uint32_t W(const std::vector<uint8_t>& b, size_t o) { return o + 4 <= b.size() ? (uint32_t)(b[o] | b[o + 1] << 8 | b[o + 2] << 16 | (uint32_t)b[o + 3] << 24) : 0; }

    // A Thumb BL (or BLX) at address `at` with halfwords h1, h2: where it goes; 0 if it is not one.
    static uint32_t BlTarget(uint32_t at, uint16_t h1, uint16_t h2)
    {
        if ((h1 >> 11) != 0x1E || ((h2 >> 11) != 0x1F && (h2 >> 11) != 0x1D)) return 0;
        int32_t off = (int32_t)(((h1 & 0x7FF) << 12) | ((h2 & 0x7FF) << 1));
        if (off & 0x400000) off -= 0x800000;
        uint32_t t = at + 4 + (uint32_t)off;
        if ((h2 >> 11) == 0x1D) t &= ~3u;
        return t;
    }
    static void BlTo(uint32_t at, uint32_t target, uint16_t out[2])
    {
        const int32_t off = (int32_t)(target - (at + 4));
        out[0] = (uint16_t)(0xF000 | ((off >> 12) & 0x7FF));
        out[1] = (uint16_t)(0xF800 | ((off >> 1) & 0x7FF));
    }
    uint32_t BlAt(const std::vector<uint8_t>& b, uint32_t ram, size_t o) const { return BlTarget(ram + (uint32_t)o, H(b, o), H(b, o + 2)); }

    // The first place from `start` to `end` holding the halfwords (0xFFFFFFFF: any one).
    static long Find(const std::vector<uint8_t>& b, size_t start, size_t end, std::initializer_list<uint32_t> pat)
    {
        for (size_t o = start; o + 2 * pat.size() <= std::min(end, b.size()); o += 2)
        {
            size_t i = 0;
            bool same = true;
            for (uint32_t p : pat) { if (p != 0xFFFFFFFFu && H(b, o + 2 * i) != p) { same = false; break; } i++; }
            if (same) return (long)o;
        }
        return -1;
    }

    bool FindGen4(const std::vector<uint8_t>& b, uint32_t ram)
    {
        // (The battle commands' table: the longest run of Thumb pointers into this overlay, 215 to 230 of them;
        // command 39 CalcExpGain, 40 StartGetExpTask, whose task is the first literal it loads into r0.)
        size_t best = 0, at = 0;
        for (size_t i = 0; i + 4 <= b.size();)
        {
            size_t j = i;
            while (j + 4 <= b.size()) { const uint32_t w = W(b, j); if ((w & 1) && w >= ram && w < ram + b.size()) j += 4; else break; }
            if ((j - i) / 4 > best) { best = (j - i) / 4; at = i; }
            i = j > i ? j + 4 : i + 4;
        }
        if (best < 215 || best > 230) return false;
        const size_t calc = (W(b, at + 39 * 4) & ~1u) - ram, start = (W(b, at + 40 * 4) & ~1u) - ram;
        if (calc >= b.size() || start >= b.size()) return false;
        size_t task = 0;
        for (size_t o = start; o < start + 0x40; o += 2)
        {
            const uint16_t h = H(b, o);
            if ((h >> 11) == 0x09 && ((h >> 8) & 7) == 0) { task = (W(b, (((ram + o + 4) & ~3u) - ram) + (h & 0xFF) * 4) & ~1u) - ram; break; }
        }
        if (!task || task >= b.size()) return false;
        const size_t calcEnd = calc + 0x180, taskEnd = task + 0x400;
        // CalcExpGain's count: [movs r1,#HP; movs r2,#0; bl Pokemon_GetValue] (HP 0xA3, Diamond and Pearl 0xA2).
        long c1 = -1;
        for (size_t o = calc; o < calcEnd; o += 2)
            if ((H(b, o) & 0xFFFE) == 0x21A2 && H(b, o + 2) == 0x2200 && BlAt(b, ram, o + 4)) { c1 = (long)o; break; }
        if (c1 < 0) return false;
        hp = H(b, c1) & 0xFF;
        getValue = BlAt(b, ram, c1 + 4);
        // ... then [tst r0,r1; beq]: the beq goes.
        const long c2 = Find(b, c1, calcEnd, { 0x4208, 0xFFFFFFFF });
        if (c2 < 0 || (H(b, c2 + 2) >> 8) != 0xD0) return false;
        // The division by 7 (Exp. Points = base * level / 7) tells the divide function; [ldr r1,[sp,#4]] just
        // before a call to it is the count: twice (with and without an Exp. Share held), each made 1.
        const long seven = Find(b, calc, calcEnd, { 0x2107 });
        if (seven < 0) return false;
        const uint32_t div = BlAt(b, ram, seven + 2);
        if (!div) return false;
        std::vector<size_t> divs;
        for (size_t o = calc; o < calcEnd; o += 2)
            if (H(b, o) == 0x9901 && (BlAt(b, ram, o + 2) == div || BlAt(b, ram, o + 4) == div)) divs.push_back(o);
        if (divs.size() != 2) return false;
        // The task's search for the next Pokemon: [tst r0,r2; bne found] becomes [b found].
        const long t1 = Find(b, task, task + 0x100, { 0x4210, 0xFFFFFFFF });
        if (t1 < 0 || (H(b, t1 + 2) >> 8) != 0xD1 || (H(b, t1 + 2) & 0x80)) return false;
        // Its [movs r1,#HP; bl Pokemon_GetValue] followed by the level's (HP - 2) check.
        long t2 = -1;
        for (size_t o = task; o < taskEnd; o += 2)
            if (H(b, o) == (0x2100 | hp) && BlAt(b, ram, o + 2) == getValue && Find(b, o + 6, o + 20, { (uint32_t)(0x2100 | (hp - 2)), 0x2200 }) >= 0) { t2 = (long)o; break; }
        if (t2 < 0) return false;
        // ... then [tst r0,r1; beq]: the beq goes.
        const long t3 = Find(b, t2, t2 + 0x40, { 0x4208, 0xFFFFFFFF });
        if (t3 < 0 || (H(b, t3 + 2) >> 8) != 0xD0) return false;

        auto add = [&](size_t o, uint16_t to) { patches.push_back({ ram + (uint32_t)o, H(b, o), to }); };
        add(c2 + 2, 0x46C0);
        for (size_t o : divs) add(o, 0x2101);
        add(t1 + 2, (uint16_t)(0xE000 | (H(b, t1 + 2) & 0xFF)));
        add(t3 + 2, 0x46C0);
        for (size_t o : { (size_t)c1 + 4, (size_t)t2 + 2 })
            retarget.push_back({ ram + (uint32_t)o, { H(b, o), H(b, o + 2) }, { 0, 0 } });
        return true;
    }

    bool FindGen5(const std::vector<uint8_t>& b, uint32_t ram)
    {
        // [ldr r1,[sp,#12]; cmp r1,r0; bne; ldr r1,[r5,r6]; ldr r0,[sp,#24]; adds r0,r1,r0; str r0,[r5,r6]]: a
        // party slot gets a share when it is the one on the list. Exactly one in the overlay.
        long add = -1;
        int hits = 0;
        for (size_t o = 0; o + 14 <= b.size(); o += 2)
            if (H(b, o) == 0x9903 && H(b, o + 2) == 0x4281 && (H(b, o + 4) >> 8) == 0xD1 && H(b, o + 6) == 0x59A9 &&
                H(b, o + 10) == 0x1808 && H(b, o + 12) == 0x51A8) { add = (long)o; hits++; }
        if (hits != 1) return false;
        // The list's count before it: [cmp r0,#0; bne; adds r0,r6,#1] (a Pokemon on it that can battle).
        const long count = Find(b, add > 0x80 ? add - 0x80 : 0, add, { 0x2800, 0xFFFFFFFF, 0x1C70 });
        if (count < 0 || (H(b, count + 2) >> 8) != 0xD1) return false;
        // The party loop around them skips a fainted Pokemon (a call, [cmp r0,#0; bne next]), not an egg: it calls
        // the battle's own "can battle" check instead (the function after: not an egg, then not fainted), [beq next].
        const uint32_t fainted = BlAt(b, ram, count - 4);
        const long loop = Find(b, add > 0x40 ? add - 0x40 : 0, add, { 0x1C04, 0xFFFFFFFF, 0xFFFFFFFF, 0x2800, 0xFFFFFFFF });
        if (!fainted || loop < 0 || BlAt(b, ram, loop + 2) != fainted || (H(b, loop + 8) >> 8) != 0xD1) return false;
        long can = -1;
        for (size_t o = 0; o + 28 <= b.size(); o += 2)
            if (H(b, o) == 0xB538 && H(b, o + 2) == 0x1C05 && H(b, o + 4) == 0x6828 && H(b, o + 6) == 0x214C && H(b, o + 8) == 0x2200 &&
                H(b, o + 10) == 0x2400 && BlAt(b, ram, o + 12) && H(b, o + 16) == 0x2800 && H(b, o + 24) == 0x1C28 && BlAt(b, ram, o + 26) == fainted)
            { can = (long)o; break; }
        if (can < 0) return false;
        patches.push_back({ ram + (uint32_t)count + 2, H(b, count + 2), 0x46C0 });
        patches.push_back({ ram + (uint32_t)add + 4, H(b, add + 4), 0x46C0 });
        patches.push_back({ ram + (uint32_t)loop + 8, H(b, loop + 8), (uint16_t)(0xD000 | (H(b, loop + 8) & 0xFF)) });
        Bl bl = { ram + (uint32_t)loop + 2, { H(b, loop + 2), H(b, loop + 4) }, { 0, 0 } };
        BlTo(bl.at, ram + (uint32_t)can, bl.to);
        retarget.push_back(bl);
        return true;
    }

#ifndef FULLDEX_NO_MELONDS
    static uint16_t Read16(melonDS::NDS& nds, uint32_t at)
    {
        uint16_t v;
        memcpy(&v, &nds.MainRAM[at & nds.MainRAMMask], 2);
        return v;
    }
    // Pokemon_CanBattle in the main program: [push {r4,lr}; movs r1,#HP; movs r2,#0; adds r4,r0,#0;
    // bl Pokemon_GetValue; cmp r0,#0; bne; movs r0,#0; pop {r4,pc}; adds r0,r4,#0; movs r1,#IS_EGG (0x4C); ...].
    bool FindCanBattle(melonDS::NDS& nds)
    {
        const uint32_t from = 0x02000000, to = 0x02100000;
        for (uint32_t a = from; a < to; a += 2)
        {
            if (Read16(nds, a) != 0xB510 || Read16(nds, a + 2) != (0x2100 | hp) || Read16(nds, a + 4) != 0x2200 || Read16(nds, a + 6) != 0x1C04) continue;
            if (BlTarget(a + 8, Read16(nds, a + 8), Read16(nds, a + 10)) != getValue) continue;
            if (Read16(nds, a + 12) != 0x2800 || Read16(nds, a + 20) != 0x1C20 || Read16(nds, a + 22) != 0x214C || Read16(nds, a + 24) != 0x2200) continue;
            canBattle = a;
            for (Bl& b : retarget) BlTo(b.at, canBattle, b.to);
            fprintf(stderr, "[exp all] Pokemon_CanBattle at %08X\n", (unsigned)canBattle);
            return true;
        }
        return false;
    }
    // Every place holds its unchanged (or changed) halfwords.
    bool Holds(melonDS::NDS& nds, bool changed) const
    {
        for (const Patch& p : patches) if (Read16(nds, p.at) != (changed ? p.to : p.from)) return false;
        for (const Bl& b : retarget)
            if (Read16(nds, b.at) != (changed ? b.to[0] : b.from[0]) || Read16(nds, b.at + 2) != (changed ? b.to[1] : b.from[1])) return false;
        return true;
    }
#endif
};
