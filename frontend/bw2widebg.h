// Black 2 and White 2's battles across a wide view: a move's background drawn in 2D over the whole
// top screen, a text background as large as its map (Agility's streaks, Psychic's waves, both BG3,
// 512 x 512, scrolled), drawn beside the screen too, from its map as the hardware would show it
// there. It stopped at the screen's edges: beside them only some rows of its edge were carried on,
// in bands, black between them (the battle's 3D ground is hidden while it shows).
//
// Beside the screen each pixel is that background's (the frontmost one where there are several),
// with the brightness effect the game gives the layer, in front of the 3D world or behind it by
// their priorities (the 3D is BG0: in front at the same priority), blended with it where the game
// blends them. The world image (the 3D across the view) gets it beside the screen; the screen's own
// edge is then not carried on in the rows where the background is at it (Scene::besideBg).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "NDS.h"
#include "GPU2D_Soft.h"
#include "merged.h"

namespace Bw2WideBg
{
// The layer classes drawn beside the screen (LAYER_BG1...); 0: none, `out` not used. vw: the view's
// width in base pixels.
inline uint8_t Build(melonDS::NDS& nds, const ScreenImage& top, const WideImage& world, float vw, std::vector<uint32_t>& out)
{
    using namespace melonDS;
    if (!world.pixels || world.placed || world.w <= 0 || world.h <= 0 || !top.flags || vw < 260) return 0;
    const GPU2D::Unit& u = nds.GPU.GPU2D_A;
    const u32 disp = u.DispCnt;
    const int mode = disp & 7;
    // (Text layers alone, BG3 left out in mode 1, where it is affine; the normal display, not
    // blanked. A 256-colour layer with extended palettes is left as it was.)
    if (mode > 1 || ((disp >> 16) & 3) != 1 || (disp & 0x80)) return 0;
    const u8 shown = (disp & 0xE000) ? u.WinCnt[2] : 0x3F; // (beside the screen: outside every window)

    // Which layers: over the screen's edges on a third of the rows or more, both sides counted (the
    // message's box, the 40 rows at the bottom, is not; a move's background behind the Pokemon is).
    int edgeRows[4] = {};
    for (int y = 0; y < 192; y++)
        for (int side = 0; side < 2; side++)
        {
            const uint8_t c = LayerClass(top.flags[y * 256 + (side ? 255 : 0)]);
            for (int b = 0; b < 4; b++)
                if (c == (1 << b)) edgeRows[b]++;
        }
    struct Layer { int num, prio; bool c256; u32 charBase, mapBase; int mapW, mapH; };
    Layer layers[4];
    int n = 0;
    uint8_t mask = 0;
    for (int prio = 0; prio < 4; prio++)
        for (int b = 0; b < 4; b++)
        {
            const u16 cnt = u.BGCnt[b];
            if (!(disp & (0x100 << b)) || !(shown & (1 << b)) || (b == 0 && (disp & 8)) || (b == 3 && mode == 1)) continue;
            if ((cnt & 3) != prio || edgeRows[b] < 128) continue;
            if ((cnt & 0x80) && (disp & (1u << 30))) continue;
            Layer& l = layers[n++];
            l.num = b;
            l.prio = prio;
            l.c256 = cnt & 0x80;
            l.mapW = (cnt & 0x4000) ? 512 : 256;
            l.mapH = (cnt & 0x8000) ? 512 : 256;
            l.charBase = ((cnt >> 2) & 0xF) * 0x4000 + ((disp >> 24) & 7) * 0x10000;
            l.mapBase = ((cnt >> 8) & 0x1F) * 0x800 + ((disp >> 27) & 7) * 0x10000;
            mask |= 1 << b;
        }
    if (!n) return 0;

    auto& r = static_cast<GPU2D::SoftRenderer&>(nds.GPU.GetRenderer2D());
    const u8* pal = r.PalSnap[0];
    auto palette = [&](u32 off) -> u16 { u16 v; memcpy(&v, pal + (off & 0x3FE), 2); return v; };
    const int prio3D = u.BGCnt[0] & 3;
    // A colour with the brightness effect the layer gets (BLDCNT's target 1, effects 2 and 3), on the
    // line's own registers; 8 bits a channel as the 2D engine's output has it. (The master brightness,
    // a fade, is the world image's own: WideImage::fadeMode.)
    auto colour = [&](u16 c, int num, int y) -> uint32_t {
        const u16 blend = r.LineBlend[0][y][0];
        const int effect = (blend & (1 << num)) ? (blend >> 6) & 3 : 0;
        const int evy = std::min<int>(16, r.LineBlend[0][y][1]);
        int ch[3] = { (c & 0x1F) << 1, ((c >> 5) & 0x1F) << 1, ((c >> 10) & 0x1F) << 1 };
        for (int& v : ch)
        {
            if (effect == 2) v += ((63 - v) * evy + 8) >> 4;
            else if (effect == 3) v -= (v * evy + 7) >> 4;
        }
        auto to8 = [](int v) { return (uint32_t)((v << 2) | (v >> 4)); };
        return 0xFF000000u | (to8(ch[0]) << 16) | (to8(ch[1]) << 8) | to8(ch[2]);
    };

    // The columns beside the screen, at base resolution: `extend` on each side; for each the frontmost
    // background pixel (0: none), its layer and priority. A layer whose map has less beside the screen than
    // the whole of it (Psychic's waves fill only the screen's width of their map and 16 pixels more,
    // scrolled up and down) is repeated every screen width instead, as what the screen shows of it.
    const int extend = (int)std::ceil((vw - 256) / 2) + 1, cols = 2 * extend;
    static thread_local std::vector<uint32_t> bgPx;
    static thread_local std::vector<uint8_t> bgNum;
    // (The palette index of a layer's pixel at the screen's x (any, the map wrapping round) and row y.)
    auto index = [&](const Layer& l, int x, int y) {
        const int sx = ((int)r.LineScroll[0][y][l.num][0] + x) & (l.mapW - 1);
        const int sy = ((int)r.LineScroll[0][y][l.num][1] + y) & (l.mapH - 1);
        const int tx = sx >> 3, ty = sy >> 3;
        const u32 block = (u32)((tx >> 5) + (ty >> 5) * (l.mapW / 256));
        const u16 e = nds.GPU.ReadVRAM_ABG<u16>(l.mapBase + block * 0x800 + (((ty & 31) << 5) + (tx & 31)) * 2);
        const int py = (e & 0x800) ? 7 - (sy & 7) : sy & 7, px = (e & 0x400) ? 7 - (sx & 7) : sx & 7;
        if (l.c256) return (int)nds.GPU.ReadVRAM_ABG<u8>(l.charBase + (e & 0x3FF) * 64 + py * 8 + px);
        const u8 two = nds.GPU.ReadVRAM_ABG<u8>(l.charBase + (e & 0x3FF) * 32 + py * 4 + (px >> 1));
        const int v = (px & 1) ? two >> 4 : two & 0xF;
        return v ? v + (e >> 12) * 16 : 0;
    };
    bool wrap[4] = {};
    for (int i = 0; i < n; i++)
    {
        int samples = 0, opaque = 0;
        for (int y = 2; y < 192; y += 6)
            for (int k = 0; k < cols; k += 3, samples++)
                opaque += index(layers[i], k < extend ? k - extend : 256 + (k - extend), y) != 0;
        wrap[layers[i].num] = opaque * 10 < samples * 9;
    }
    bgPx.assign((size_t)cols * 192, 0);
    bgNum.assign((size_t)cols * 192, 0);
    for (int y = 0; y < 192; y++)
        for (int k = 0; k < cols; k++)
        {
            const int xBeside = k < extend ? k - extend : 256 + (k - extend);
            for (int i = 0; i < n; i++)
            {
                const Layer& l = layers[i];
                const int idx = index(l, wrap[l.num] ? ((xBeside % 256) + 256) % 256 : xBeside, y);
                if (!idx) continue;
                bgPx[(size_t)y * cols + k] = colour(palette(idx * 2), l.num, y);
                bgNum[(size_t)y * cols + k] = (uint8_t)(1 + l.num);
                break;
            }
        }

    // Into a copy of the world image beside the screen: the background where it is in front of the 3D or
    // the 3D has nothing there; blended with the 3D where the game blends that layer (its target 1, the
    // 3D a target 2, alpha blending: eva and evb of the frame).
    const int ww = world.w, wh = world.h;
    out.assign(world.pixels, world.pixels + (size_t)ww * wh);
    const float perCol = vw / ww, left = (vw - 256) / 2;
    const u16 blend = u.BlendCnt;
    const int eva = std::min<int>(16, u.EVA), evb = std::min<int>(16, u.EVB);
    for (int wy = 0; wy < wh; wy++)
    {
        const int y = std::clamp((int)((wy + 0.5f) * 192 / wh), 0, 191);
        uint32_t* row = out.data() + (size_t)wy * ww;
        const uint32_t* bgRow = bgPx.data() + (size_t)y * cols;
        const uint8_t* numRow = bgNum.data() + (size_t)y * cols;
        for (int wx = 0; wx < ww; wx++)
        {
            const int x = (int)std::floor((wx + 0.5f) * perCol - left);
            if (x >= 0 && x < 256) { wx = std::max(wx, (int)std::ceil((256 + left) / perCol - 0.5f) - 1); continue; }
            const int k = x < 0 ? x + extend : x - 256 + extend;
            if (k < 0 || k >= cols || !numRow[k]) continue;
            const uint32_t bg = bgRow[k], w = row[wx];
            const int num = numRow[k] - 1;
            const int prio = (u.BGCnt[num] & 3);
            if (!(w >> 24)) { row[wx] = bg; continue; }
            if (prio3D <= prio) continue; // (the 3D in front, as it is in its picture)
            if (((blend >> 6) & 3) == 1 && (blend & (1 << num)) && (blend & 0x100) && eva < 16)
            {
                uint32_t mix = 0xFF000000u;
                for (int shift = 0; shift < 24; shift += 8)
                    mix |= (uint32_t)std::min(255, (int)(((bg >> shift) & 0xFF) * eva + ((w >> shift) & 0xFF) * evb) / 16) << shift;
                row[wx] = mix;
            }
            else row[wx] = bg;
        }
    }
    return mask;
}
} // namespace Bw2WideBg
