// The battle's buttons on the message box's band (BATTLE BUTTONS: STRIP) in the Gen 5 games:
// what Black and White's strip (frontend/bw1.h) and Black 2 and White 2's (here) both use, and
// Black 2 and White 2's strip itself.
//
// On the DS the battle's buttons are on the touch screen, drawn on a big Poke Ball. The strip
// puts them on the top screen's message box, right of its text, in their own shapes without the
// Ball behind them, so that they look like part of the battle's own screen rather than a piece of
// the other one. Every piece keeps its place relative to the others (scaled), so that a click
// lands on the button it shows and the D-pad moves the cursor as it looks; the game's own cursor
// comes with the button it is on.
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

#include "merged.h"

namespace Gen5Strip
{
// Whether a screen is all one colour (black or white between two pages, as it fades).
inline bool OneColour(const ScreenImage& screen)
{
    if (!screen.pixels) return false;
    const uint32_t c = screen.pixels[0] & 0xFFFFFF;
    for (int i = 1; i < 256 * 192; i++)
        if ((screen.pixels[i] & 0xFFFFFF) != c) return false;
    return true;
}

// Where the battle's message ("What will Tepig do?") ends: the rightmost column of its white
// letters on the message box's band (rows 150-186 of the top screen).
inline int MessageEnd(const ScreenImage& top)
{
    if (!top.pixels) return 0;
    for (int x = 255; x >= 0; x--)
    {
        int n = 0;
        for (int y = 150; y < 187; y++)
        {
            const uint32_t c = top.pixels[y * 256 + x];
            n += ((c >> 16) & 0xFF) > 220 && ((c >> 8) & 0xFF) > 220 && (c & 0xFF) > 220;
        }
        if (n >= 2) return x + 1;
    }
    return 0;
}

// The box around the cursor's brackets on the touch screen (below its status bar): the pixels
// of their colour, which nothing else on these screens has. False when it is not shown.
inline bool CursorBox(const uint32_t* px, uint32_t colour, int& x0, int& y0, int& x1, int& y1)
{
    x0 = 256, y0 = 192, x1 = -1, y1 = -1;
    if (!px) return false;
    for (int y = 16; y < 192; y++)
        for (int x = 0; x < 256; x++)
            if ((px[y * 256 + x] & 0xFFFFFF) == colour)
            {
                x0 = std::min(x0, x); y0 = std::min(y0, y);
                x1 = std::max(x1, x); y1 = std::max(y1, y);
            }
    return x1 >= 0;
}

// The HP boxes where the battle had them a moment ago (against the view's edges, the wide arena
// showing where they were), for a scene of the battle's top screen made without them (a choice in
// the battle, a fade): battleTop is the battle's top piece as it was (its holes), boxes the boxes'
// pieces, inserted into the list at `at`. They do not jump back to the screen's places and out
// again.
inline void KeepBoxes(Scene& sc, const Element& battleTop, const std::vector<Element>& boxes, size_t at)
{
    if (sc.items.empty() || !battleTop.holeCount || boxes.empty()) return;
    sc.items[0].holeCount = battleTop.holeCount;
    std::copy(&battleTop.holes[0][0], &battleTop.holes[0][0] + 8, &sc.items[0].holes[0][0]);
    sc.items.insert(sc.items.begin() + std::min(at, sc.items.size()), boxes.begin(), boxes.end());
}

// A battle whose setup was not seen (a snapshot loaded mid-battle): 1 a single battle, one box
// at each of its places (the foe's within rows 20-99 of the left half, 32 rows at most; the
// player's within rows 60-141 of the right half, 34 at most), 2 any other. Rows that are 2D at
// both of the screen's edges are left out, as no box reaches across the screen: a Pokestar Studios
// shoot's SCENE banner (sprites over rows 88-103) is one. (From row 20: a shoot's film strip is
// above the foe's box, rows 2-14.)
inline int BattleKindByBoxes(const uint8_t* flags)
{
    auto is2D = [&](int x, int y) {
        const uint8_t cl = LayerClass(flags[y * 256 + x]);
        return cl != LAYER_3D && cl != LAYER_BACKDROP;
    };
    auto height = [&](int x0, int y0, int x1, int y1) {
        int top = 999, bottom = -1;
        for (int y = y0; y < y1; y++)
        {
            if (is2D(0, y) && is2D(255, y)) continue;
            for (int x = x0; x < x1; x++)
                if (is2D(x, y)) { top = std::min(top, y); bottom = std::max(bottom, y); }
        }
        return bottom - top + 1;
    };
    const int enemyH = height(0, 20, 128, 100), mineH = height(128, 60, 256, 142);
    return enemyH > 0 && enemyH <= 32 && mineH > 0 && mineH <= 34 ? 1 : 2;
}

// Whether a Pokestar Studios shoot's speech bubbles are on the touch screen (StudioLinesScene): their
// near-white insides below the status bar, some 5,000 pixels each. Not while the battle's idle Poke
// Ball is still there as the choice begins, nor while the screen fades from black into them (master
// brightness: they are grey then). `going`: once they have been shown, any light colour counts, for
// the line picked flashing blue, the others greying as they go and the picked one left over the Ball.
inline bool StudioBubblesShown(const ScreenImage& touch, bool going = false)
{
    if (!touch.pixels) return false;
    int light = 0;
    for (int i = 16 * 256; i < 192 * 256 && light < 2000; i++)
    {
        const uint32_t c = touch.pixels[i];
        const int r = (c >> 16) & 0xFF, g = (c >> 8) & 0xFF, b = c & 0xFF;
        light += going ? r + g + b > 400 : r > 200 && g > 200 && b > 200;
    }
    return light >= 2000;
}

// A Pokestar Studios film played in the theater (Black 2 and White 2): the battle on the top screen
// letterboxed, its 3D between two black bands of the backdrop (rows 0-7 and 158-191), the film's
// subtitles on the lower one. Whether the top screen is so, and where the bands end: rows from the
// top (4 to 40 of them) and from the bottom (16 to 64, which may carry 2D: the subtitles) with no
// 3D in them and their backdrop black, and something other than that black on the first row
// between them. (A battle has its arena on its top rows; a fade to black has no rows between.)
inline bool FilmLetterbox(const ScreenImage& top, int& barTop, int& barBottom)
{
    barTop = 0;
    barBottom = 192;
    if (!top.pixels || !top.flags) return false;
    auto bar = [&](int y, bool words) {
        for (int x = 0; x < 256; x++)
        {
            const uint8_t cl = LayerClass(top.flags[y * 256 + x]);
            const uint32_t c = top.pixels[y * 256 + x];
            if (cl == LAYER_3D) return false;
            if (cl == LAYER_BACKDROP ? ((c >> 16) & 0xFF) + ((c >> 8) & 0xFF) + (c & 0xFF) > 48 : !words) return false;
        }
        return true;
    };
    while (barTop < 41 && bar(barTop, false)) barTop++;
    while (barBottom > 127 && bar(barBottom - 1, true)) barBottom--;
    return barTop >= 4 && barTop <= 40 && 192 - barBottom >= 16 && 192 - barBottom <= 64 && !bar(barTop, true);
}

// A choice on the touch screen in a battle, its question on the top screen ("Will you switch your
// Pokemon?"): two bars (BG1, long hexagons as the moves are, x 9-246, rows 34-77 and 82-125, their
// words on BG2) with the backdrop around them, the cursor's brackets (sprites) beside the one it
// is on. As the moves are: in their own shapes on the message box's band (rows bandTop to bandTop
// + bandHeight), right of the question, as tall as the band (0.44, smaller if the question leaves
// less room), instead of the touch screen's pieces already in the scene, and only once they are in
// their places (the bars' insides in the middle below their words, the backdrop between them and
// beside them): not the Ball turning into them, before. False when they are not in their places
// (the scene then has no pieces of the touch screen).
inline bool ChoiceBars(Scene& sc, float right, const ScreenImage* screens, float bandTop, float bandHeight,
    float availRoom = -1.0f)
{
    sc.items.erase(std::remove_if(sc.items.begin(), sc.items.end(), [](const Element& e) { return e.screen == 1; }),
        sc.items.end());
    const uint8_t* fl = screens[1].flags;
    auto layer = [&](int x, int y) { return LayerClass(fl[y * 256 + x]); };
    if (!fl || layer(128, 70) != LAYER_BG1 || layer(128, 118) != LAYER_BG1 || layer(128, 80) != LAYER_BACKDROP ||
        layer(0, 80) != LAYER_BACKDROP || layer(255, 80) != LAYER_BACKDROP)
        return false;
    const float room = availRoom > 0.0f ? availRoom : (right - (MessageEnd(screens[0]) + 4));
    const float s = std::max(0.36f, std::min(0.44f, room / 256));
    Element bars = Crop(1, 0, 32, 256, 96);
    bars.scale = s;
    bars.dx = right - 256 * s;
    bars.dy = bandTop + (bandHeight - 96 * s) / 2;
    bars.drop = LAYER_BACKDROP;
    sc.items.push_back(bars);
    return true;
}

// Where the parties' rows of balls go (top screen pixels; a right edge < 0: not drawn).
struct PartyPlaces { float foeRight = -1, foeTop = 0, mineRight = -1, mineTop = 0; };

// The parties' rows of balls (sprites: a ball for each Pokemon, a dot for each empty place),
// which every one of these menus has, the foe trainer's above the buttons and the player's below
// them: not with the buttons but by the HP boxes, as the game's own bars of balls show them as a
// trainer battle starts. The foe's under the foes' boxes, as large as they are; the player's
// under the player's (in a single battle: in the others its boxes reach the band) at 0.75,
// between the box and the band. foe, mine: their pieces of the touch screen.
inline void PartyRows(Scene& sc, const PartyPlaces& party, Element foe, Element mine)
{
    const uint8_t allBackgrounds = LAYER_BG0 | LAYER_BG1 | LAYER_BG2 | LAYER_BG3 | LAYER_BACKDROP;
    if (party.foeRight >= 0)
    {
        foe.dx = party.foeRight - foe.sw;
        foe.dy = party.foeTop;
        foe.drop = allBackgrounds;
        foe.crisp = true;
        sc.items.push_back(foe);
    }
    if (party.mineRight >= 0)
    {
        mine.scale = 0.75f;
        mine.dx = party.mineRight - mine.sw * mine.scale;
        mine.dy = party.mineTop;
        mine.drop = allBackgrounds;
        sc.items.push_back(mine);
    }
}

// The strip's rounded buttons: the command menu's (Commands) and the ones below the moves (back,
// SHIFT, the rotation's), as the battle's other buttons are rounded (the moves, the Pokemon a
// move is aimed at, the party). Each is in the colours of the game's own button, read off the
// touch screen every frame (its inside, its outline), so that it lights up as the game's does
// while it is pressed and dims with it, with the game's own label or icon on it: its colours and
// its light greys, the dark around them left out. A click anywhere on one goes to the game's
// button.
struct RoundButton
{
    int label[4];            // its label or icon on the touch screen (x, y, w, h)
    int touch[4];            // where a click on it goes (x, y, w, h: inside the game's button)
    int fill[2];             // where its inside is read (4 x 4 pixels of its pattern, averaged)
    int outline[2];          // where its outline is read
    uint32_t outlineColour;  // ... its colour where a sprite covers that pixel
    float labelScale;        // the label's size, times the grid's
    uint32_t key;            // a colour of the label's surroundings not drawn either (0: none)
    bool plain;              // the label drawn whole (the dark around it is the inside's colour)
    uint32_t plateFill = 0;  // optional clean styled body colour (0: sample directly from touch screen)
    uint32_t plateAccent = 0; // optional crisp accent border colour (0: sample/outlineColour)
};

// Averages a 4 x 4 pixel patch on the touch screen so fill tones follow button press/dim animations.
inline void SampleFillRGB(const uint32_t* px, const int pt[2], unsigned& r, unsigned& g, unsigned& bl)
{
    r = g = bl = 0;
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 4; i++)
        {
            const uint32_t c = px[(pt[1] + j) * 256 + pt[0] + i];
            r += (c >> 16) & 0xFF;
            g += (c >> 8) & 0xFF;
            bl += c & 0xFF;
        }
    r /= 16;
    g /= 16;
    bl /= 16;
}

// A stretched FillRect across fractional view bounds (x, y, w, h).
inline Element MakePlateRect(float x, float y, float w, float h, uint32_t rgb)
{
    Element e = FillRect(x, y, 1000, std::max(1, (int)std::lround(1000 * h / std::max(w, 0.01f))), rgb);
    e.scale = w / 1000;
    return e;
}

// The rounded button b in the view's rectangle (x, y, w, h), its label at s * b.labelScale, shift
// view pixels right of the middle. The label's left edge in the view.
inline float Round(Scene& sc, const ScreenImage& touch, const RoundButton& b, float x, float y, float w, float h,
    float s, float shift = 0, bool authentic = false, int labelScreen = 1, uint8_t labelDrop = 0)
{
    const uint32_t* px = touch.pixels;
    const uint8_t* fl = touch.flags;
    unsigned r = 0, g = 0, bl = 0;
    SampleFillRGB(px, b.fill, r, g, bl);
    uint32_t bodyRgb = (r << 16) | (g << 8) | bl;
    unsigned br = r, bg = g, bbl = bl;
    if (b.plateFill)
    {
        // Modulate the clean styled body gently with live touch-screen brightness so button press
        // flashes and dimmed states remain responsive without exposing BW1's muddy lens texture.
        const int delta = std::clamp((int)((r + g + bl) / 3) - 56, -24, 42);
        br = (unsigned)std::clamp((int)((b.plateFill >> 16) & 0xFF) + delta, 0, 255);
        bg = (unsigned)std::clamp((int)((b.plateFill >> 8) & 0xFF) + delta, 0, 255);
        bbl = (unsigned)std::clamp((int)(b.plateFill & 0xFF) + delta, 0, 255);
        bodyRgb = (br << 16) | (bg << 8) | bbl;
    }
    Element e = MakePlateRect(x, y, w, h, bodyRgb);
    e.border = true;
    const int o = b.outline[1] * 256 + b.outline[0];
    e.borderColor = b.plateAccent ? b.plateAccent
        : (fl && LayerClass(fl[o]) == LAYER_OBJ ? b.outlineColour : px[o] & 0xFFFFFF);
    e.borderRadius = b.plateFill ? 2.8f : 2.5f;
    if (b.plateFill) e.borderWidth = 6;
    sc.items.push_back(e);
    if (authentic)
    {
        if (b.plateFill)
        {
            // Clean modern Pokémon bevel: subtle top specular sheen + bottom depth lip.
            const uint32_t topCol = (((std::min(255u, br + 34)) << 16) | (std::min(255u, bg + 34) << 8) | std::min(255u, bbl + 34));
            const uint32_t botCol = (((br > 24 ? br - 24 : 0u) << 16) | ((bg > 24 ? bg - 24 : 0u) << 8) | (bbl > 24 ? bbl - 24 : 0u));
            const float padX = std::min(2.0f, w * 0.06f);
            const float barW = std::max(1.0f, w - 2.0f * padX);
            Element topHi = MakePlateRect(x + padX, y + 1.0f, barW, std::max(1.0f, h * 0.14f), topCol);
            topHi.borderRadius = 0.8f;
            sc.items.push_back(topHi);
            Element botShade = MakePlateRect(x + padX, y + h - std::max(1.2f, h * 0.14f) - 0.6f, barW, std::max(1.0f, h * 0.12f), botCol);
            botShade.borderRadius = 0.6f;
            sc.items.push_back(botShade);
        }
        else
        {
            // Subtle metallic bevel + B2W2 horizontal accent trim framing a dark high-contrast center band.
            const uint32_t bevel = (((std::min(255u, r + 28)) << 16) | (std::min(255u, g + 28) << 8) | std::min(255u, bl + 28));
            Element topHi = MakePlateRect(x + 2.0f, y + 1.5f, std::max(1.0f, w - 4.0f), std::max(0.6f, h * 0.04f), bevel);
            topHi.borderRadius = 0.5f;
            sc.items.push_back(topHi);
            if (b.outlineColour != 0xFBFBFB && b.outlineColour != 0xF3F3FB)
            {
                const uint32_t barCol = b.key ? b.key : b.outlineColour;
                const float barH = std::max(1.2f, h * 0.08f);
                const float barW = std::max(2.0f, w - 3.0f);
                sc.items.push_back(MakePlateRect(x + 1.5f, y + h * 0.22f, barW, barH, barCol));
                sc.items.push_back(MakePlateRect(x + 1.5f, y + h * 0.78f - barH, barW, barH, barCol));
            }
        }
    }
    // (At most as large as leaves it 3 grid pixels clear of the button's sides. Expand single-line
    // word labels safely within the button's interior so localized labels like ¡LUCHAR! or BOLSA
    // are never clipped.)
    int lx = b.label[0], ly = b.label[1], lw = b.label[2], lh = b.label[3];
    if (lh <= 18 && b.key == 0 && b.touch[2] > lw)
    {
        const int bgLum = (int)(r + g + bl);
        const int safeX0 = std::clamp(b.touch[0] + 4, 0, lx);
        const int safeX1 = std::clamp(b.touch[0] + b.touch[2] - 4, lx + lw, 256);
        int tx0 = lx, tx1 = lx + lw;
        for (int yy = ly; yy < ly + lh && yy < 192; yy++)
            for (int xx = safeX0; xx < safeX1; xx++)
            {
                const uint32_t c = px[yy * 256 + xx];
                const int cr = (int)((c >> 16) & 0xFF), cg = (int)((c >> 8) & 0xFF), cb = (int)(c & 0xFF);
                const int mx = std::max({ cr, cg, cb }), mn = std::min({ cr, cg, cb });
                if (mx > 130 && ((cr + cg + cb) - bgLum > 120 || mx - mn > 45))
                {
                    tx0 = std::min(tx0, xx);
                    tx1 = std::max(tx1, xx + 1);
                }
            }
        lx = tx0;
        lw = tx1 - tx0;
    }
    const float ls = std::min({ s * b.labelScale, (w - 6 * s) / lw, (h - 6 * s) / lh });
    Element l = Crop(labelScreen, lx, ly, lw, lh);
    l.drop = labelDrop;
    l.scale = ls;
    l.dx = x + (w - lw * ls) / 2 + shift;
    l.dy = y + (h - lh * ls) / 2;
    if (!b.plain)
    {
        // (Greys as light as the inside and a little lighter: the dark around the label, and
        // any outlines of its letters.)
        l.keyGrey = (int)std::max({ r, g, bl }) + 40;
        if (b.key) l.keys[0] = b.key;
    }
    else if (b.plateFill)
    {
        // Key out BW1's reddish-brown Poké Ball lens fill behind FIGHT! / ¡LUCHAR! while keeping
        // both the crisp white letters and their 1-px black outline intact on the clean crimson plate.
        l.keys[0] = (r << 16) | (g << 8) | bl;
        l.keyTolerance = 34;
        const int fx = std::clamp(b.fill[0], 0, 255);
        l.keys[1] = px[std::clamp(ly, 0, 191) * 256 + fx] & 0xFFFFFF;
        l.keys[2] = px[std::clamp(ly + lh / 2, 0, 191) * 256 + fx] & 0xFFFFFF;
        l.keys[3] = px[std::clamp(ly + lh - 1, 0, 191) * 256 + fx] & 0xFFFFFF;
    }
    sc.items.push_back(l);
    return l.dx;
}

// The cursor's brackets (sprites, 16 x 16 at the corners of its box x0-x1, y0-y1 on the touch
// screen, their outlines included) at the corners of the view's rectangle (x, y, w, h), 3 grid
// pixels outside it, at the grid's scale s. (mirrorRight: the right ones drawn as the left ones
// turned over, as the game draws them, where other sprites are under the right ones: Boundless
// Black 2's TERRAIN and WEATHER boxes, Black2FieldEffects.)
inline void Brackets(Scene& sc, int x0, int y0, int x1, int y1, float x, float y, float w, float h, float s, bool mirrorRight = false)
{
    for (int k = 0; k < 4; k++)
    {
        const bool right = k & 1, down = k & 2;
        const bool mirror = right && mirrorRight && x0 >= 1;
        const int sx = std::clamp(right && !mirror ? x1 - 14 : x0 - 1, 0, 240), sy = std::clamp(down ? y1 - 14 : y0 - 1, 0, 176);
        // (The box's corner pixel on the rectangle's corner pixel, moved out.)
        const float cx = right ? x + w - s + 3 * s : x - 3 * s, cy = down ? y + h - s + 3 * s : y - 3 * s;
        Element e = Crop(1, sx, sy, 16, 16);
        e.scale = s;
        e.dx = cx - ((right ? x1 : x0) - (mirror ? x1 - 14 : sx)) * s;
        e.dy = cy - ((down ? y1 : y0) - sy) * s;
        e.flipX = mirror;
        e.drop = LAYER_BG0 | LAYER_BG1 | LAYER_BG2 | LAYER_BG3 | LAYER_BACKDROP;
        sc.items.push_back(e);
    }
}

// Where a click on the view's rectangle (x, y, w, h) goes: onto t (x, y, w, h) of the touch
// screen, laid over it and not drawn.
inline void TouchArea(Scene& sc, const int t[4], float x, float y, float w, float h)
{
    Element e = Crop(1, t[0], t[1], t[2], t[3]);
    e.dx = x;
    e.dy = y;
    e.scale = h / t[3];
    e.stretchX = w / (t[2] * e.scale);
    e.alpha = 0;
    sc.items.push_back(e);
}

// Pieces of the touch screen kept from earlier frames, drawn where the game covers them now.
struct KeptTab
{
    uint32_t* pixels = nullptr; int screen = -1; bool valid = false;
    // The FIGHT! button's label as it was last seen whole (at its place on the touch screen):
    // labelValid, of the label at label[] (x, y, w, h). Commands.
    bool labelValid = false; int label[4] = {};
};
// The one main.cpp keeps (its g_keptTab as screen 7), for the WEATHER tab and the FIGHT! label.
inline KeptTab& Kept() { static KeptTab k; return k; }

// The command menu as the strip draws it, in both games: FIGHT!, BAG, RUN and POKEMON as rounded
// buttons (Round) on the moves' grid, so that the menu and the moves take the same rows of the
// band: FIGHT! across the upper row and BAG, RUN and POKEMON under it, left to right, as the
// touch screen has them (the D-pad moves the cursor as it looks). FIGHT! has the icons of the
// player's Pokemon in a double or triple battle beside its label (the one being given its
// command lit), as the touch screen has them below it. The cursor's brackets come to the corners
// of the button it is on.
struct CommandLook
{
    int cell[4][4];          // FIGHT!, BAG, RUN, POKEMON on the moves' grid (x, y, w, h)
    RoundButton button[4];
    int art[4][4];           // authentic DS crops (x, y, w, h): FIGHT! banner, BAG, RUN, POKEMON
    uint32_t cursor;         // the colour of the cursor's brackets
    bool cleanPlates = false; // draw uniform styled rounded plates instead of raw Poké Ball crops (BW1)
    bool ownWords = false;   // its words not FIGHT, BAG and RUN: shown as the game has them
};

// The four buttons for `look`, the grid's touch-screen pixel (x, y) at (left + x * s, top + y * s).
// authentic: draw authentic BW1 / B2W2 FIGHT! metallic plate and real DS BAG/RUN/POKEMON shapes
// instead of flat Round() plates.
inline void Commands(Scene& sc, const ScreenImage& touch, const CommandLook& look, float left, float top, float s,
    bool authentic = false, bool mirrorRight = false, bool boundedIcons = false)
{
    const uint32_t* px = touch.pixels;
    const uint8_t* fl = touch.flags;
    if (!px) return;
    // The icons of a double or triple battle (sprites, x 78-176, rows 109-125; none in a single
    // battle, the player's row of balls starting at row 127).
    int ix0 = 256, iy0 = 192, ix1 = -1, iy1 = -1;
    if (fl)
        // Boundless can show unrelated sprites on the outskirts of this crop.
        // Limit the source to the actual badge row; button geometry is unchanged.
        for (int y = boundedIcons ? 109 : 100; y < (boundedIcons ? 126 : 127); y++)
            for (int x = boundedIcons ? 78 : 60; x < (boundedIcons ? 177 : 197); x++)
                if (LayerClass(fl[y * 256 + x]) == LAYER_OBJ)
                {
                    ix0 = std::min(ix0, x); iy0 = std::min(iy0, y);
                    ix1 = std::max(ix1, x); iy1 = std::max(iy1, y);
                }
    const bool icons = ix1 - ix0 >= 8;
    auto rect = [&](int i, float& x, float& y, float& w, float& h) {
        const int* c = look.cell[i];
        x = left + c[0] * s; y = top + c[1] * s; w = c[2] * s; h = c[3] * s;
    };
    float drawnRect[4][4] = {};
    for (int i = 0; i < 4; i++)
    {
        float x, y, w, h;
        rect(i, x, y, w, h);
        drawnRect[i][0] = x; drawnRect[i][1] = y; drawnRect[i][2] = w; drawnRect[i][3] = h;
        if (authentic && !look.cleanPlates && i == 0)
        {
            unsigned r = 0, g = 0, bl = 0;
            SampleFillRGB(px, look.button[0].fill, r, g, bl);
            Element fightBg = MakePlateRect(x, y, w, h, (r << 16) | (g << 8) | bl);
            fightBg.border = true;
            fightBg.borderRadius = 2.0f;
            fightBg.borderColor = look.button[0].outlineColour;
            fightBg.borderWidth = 5;
            sc.items.push_back(fightBg);

            const int* fa = look.art[0];
            float fs = std::min((h - 2.0f) / fa[3], (w - 4.0f) / fa[2]);
            if (icons)
            {
                const int iw = ix1 - ix0 + 1, ih = iy1 - iy0 + 1;
                const float gap = 8.0f * s;
                float is = std::min(s * look.button[0].labelScale, (h - 2.0f) / ih);
                const float rawW = fa[2] * fs + iw * is;
                if (rawW + gap > w - 4.0f && rawW > 0.01f)
                {
                    const float fit = (w - 4.0f - gap) / rawW;
                    fs *= fit;
                    is *= fit;
                }
                const float totalW = fa[2] * fs + gap + iw * is;
                Element banner = Crop(1, fa[0], fa[1], fa[2], fa[3]);
                banner.scale = fs;
                banner.dx = x + (w - totalW) / 2.0f;
                banner.dy = y + (h - fa[3] * fs) / 2.0f;
                if (fl) banner.drop = LAYER_OBJ;
                sc.items.push_back(banner);

                Element ic = Crop(1, ix0, iy0, iw, ih);
                ic.scale = is;
                ic.dx = banner.dx + fa[2] * fs + gap;
                ic.dy = y + (h - ih * is) / 2.0f;
                ic.drop = LAYER_BG0 | LAYER_BG1 | LAYER_BG2 | LAYER_BG3 | LAYER_BACKDROP;
                sc.items.push_back(ic);
            }
            else
            {
                Element banner = Crop(1, fa[0], fa[1], fa[2], fa[3]);
                banner.scale = fs;
                banner.dx = x + (w - fa[2] * fs) / 2.0f;
                banner.dy = y + (h - fa[3] * fs) / 2.0f;
                sc.items.push_back(banner);
            }
        }
        else if (authentic && !look.cleanPlates)
        {
            const int* a = look.art[i];
            const float scA = std::min(w / a[2], h / a[3]);
            const float aw = a[2] * scA, ah = a[3] * scA;
            const float ax = x + (w - aw) / 2.0f, ay = y + (h - ah) / 2.0f;
            Element e = Crop(1, a[0], a[1], a[2], a[3]);
            e.dx = ax;
            e.dy = ay;
            e.scale = scA;
            e.drop = LAYER_BACKDROP;
            if (!fl)
            {
                e.border = true;
                e.borderRadius = 2.0f;
                e.borderColor = look.button[i].outlineColour;
            }
            sc.items.push_back(e);
            drawnRect[i][0] = ax; drawnRect[i][1] = ay; drawnRect[i][2] = aw; drawnRect[i][3] = ah;
        }
        else if (i == 0 && icons)
        {
            // The label and the icons side by side, 10 pixels apart, in the middle together.
            const RoundButton& b = look.button[0];
            const float ls = s * b.labelScale;
            const int iw = ix1 - ix0 + 1, ih = iy1 - iy0 + 1, gap = 10;
            // Where icons cover the label (Boundless Black 2's reach up over it), the label as it was
            // last seen whole, kept; until then without the icons' pieces. (The icons beside it here
            // left their tops on it, and were drawn without them.)
            bool covered = false;
            for (int yy = b.label[1]; yy < b.label[1] + b.label[3] && !covered; yy++)
                for (int xx = b.label[0]; xx < b.label[0] + b.label[2] && !covered; xx++)
                    covered = LayerClass(fl[yy * 256 + xx]) == LAYER_OBJ;
            KeptTab& kept = Kept();
            const bool same = kept.labelValid && !memcmp(kept.label, b.label, sizeof kept.label);
            int labelScreen = 1;
            uint8_t labelDrop = 0;
            if (!covered && kept.pixels)
            {
                for (int yy = b.label[1]; yy < b.label[1] + b.label[3]; yy++)
                    memcpy(kept.pixels + yy * 256 + b.label[0], px + yy * 256 + b.label[0], b.label[2] * 4);
                memcpy(kept.label, b.label, sizeof kept.label);
                kept.labelValid = true;
            }
            else if (covered && same && kept.pixels && kept.screen >= 0)
            {
                for (int yy = b.label[1]; yy < b.label[1] + b.label[3]; yy++)
                {
                    const uint8_t* frow = fl + yy * 256;
                    uint32_t* row = kept.pixels + yy * 256;
                    for (int xx = b.label[0]; xx < b.label[0] + b.label[2]; xx++)
                    {
                        if (LayerClass(frow[xx]) == LAYER_OBJ) continue;
                        if (row[xx] != px[yy * 256 + xx]) continue;
                        int from = -1;
                        for (int d = 1; d < 16 && from < 0; d++)
                        {
                            if (xx - d >= b.label[0] && LayerClass(frow[xx - d]) != LAYER_OBJ) from = xx - d;
                            else if (xx + d < b.label[0] + b.label[2] && LayerClass(frow[xx + d]) != LAYER_OBJ) from = xx + d;
                        }
                        row[xx] = from >= 0 ? px[yy * 256 + from] : 0x202020;
                    }
                }
                labelScreen = kept.screen;
            }
            else if (covered) labelDrop = LAYER_OBJ;
            const float labelX = Round(sc, touch, b, x, y, w, h, s, -(gap + iw) * ls / 2, authentic, labelScreen, labelDrop);
            const Element& lbl = sc.items.back();
            Element e = Crop(1, ix0, iy0, iw, ih);
            e.scale = std::min(ls, (h - 2.0f) / ih);
            e.dx = labelX + lbl.sw * lbl.scale + gap * s;
            e.dy = y + (h - ih * e.scale) / 2;
            e.drop = LAYER_BG0 | LAYER_BG1 | LAYER_BG2 | LAYER_BG3 | LAYER_BACKDROP;
            sc.items.push_back(e);
        }
        else
            Round(sc, touch, look.button[i], x, y, w, h, s, 0, authentic);
    }
    // The cursor's box: FIGHT!'s is the whole upper part of the screen (the only one that tall);
    // BAG's, RUN's and POKEMON's are below row 120, left, middle and right.
    int x0, y0, x1, y1;
    if (CursorBox(px, look.cursor, x0, y0, x1, y1))
    {
        const int middle = (x0 + x1) / 2;
        const int on = y1 - y0 >= 80 ? 0 : y0 < 120 ? -1 : middle < 85 ? 1 : middle > 171 ? 3 : 2;
        if (on >= 0)
            Brackets(sc, x0, y0, x1, y1, drawnRect[on][0], drawnRect[on][1], drawnRect[on][2], drawnRect[on][3], s, mirrorRight);
    }
    for (int i = 0; i < 4; i++)
    {
        float x, y, w, h;
        rect(i, x, y, w, h);
        TouchArea(sc, look.button[i].touch, x, y, w, h);
    }
}

// A button the touch screen has below the moves (back, SHIFT, the rotation's), as the strip
// draws it: a rounded button (Round) as tall as the moves' two rows, left of them.
struct BelowButton
{
    RoundButton look;
    int x0, x1;              // its columns on the touch screen (where its cursor is)
    int width;               // its width on the grid
};

// The buttons below the moves, `n` of them in the touch screen's order, right to left from the
// view's x `from` (gap view pixels apart, at the grid's scale s), in the rows y to y + h; the
// cursor's brackets (colour `cursor`) on the one it is on.
inline void Below(Scene& sc, const ScreenImage& touch, const BelowButton* const* buttons, int n, float from, float y,
    float h, float s, float gap, uint32_t cursor, bool authentic = false)
{
    int x0, y0, x1, y1;
    const bool on = touch.pixels && CursorBox(touch.pixels, cursor, x0, y0, x1, y1) && y0 >= 132;
    float x = from;
    for (int i = n - 1; i >= 0; i--)
    {
        const BelowButton& b = *buttons[i];
        const float w = b.width * s;
        x -= gap + w;
        Round(sc, touch, b.look, x, y, w, h, s, 0, authentic);
        if (on && (x0 + x1) / 2 >= b.x0 && (x0 + x1) / 2 <= b.x1) Brackets(sc, x0, y0, x1, y1, x, y, w, h, s);
        TouchArea(sc, b.look.touch, x, y, w, h);
    }
}

// Black 2 and White 2's command menu (Commands): the touch screen's FIGHT! plate (x 82-173, rows
// 50-138: inside 0x202020, outline 0xF3F3FB, its banner x 84-171, rows 87-104) and BAG, RUN and
// POKEMON (hexagons of dotted grey, 0x282828 and 0x383838, each with a bar across it in its
// label's colour, 0xFBCB28, 0x20A2FB and 0x71DB30, the label on the bar).
inline const CommandLook& Black2Commands()
{
    static const CommandLook look = {
        { { 2, 35, 252, 42 }, { 2, 83, 80, 42 }, { 88, 83, 80, 42 }, { 174, 83, 80, 42 } },
        {
            { { 84, 87, 88, 18 }, { 100, 60, 56, 60 }, { 126, 66 }, { 128, 53 }, 0xF3F3FB, 1.2f, 0, false },
            { { 23, 163, 32, 10 }, { 8, 150, 60, 36 }, { 38, 148 }, { 60, 160 }, 0xFBCB28, 1.2f, 0, false },
            { { 112, 175, 32, 10 }, { 100, 158, 56, 30 }, { 126, 160 }, { 128, 173 }, 0x20A2FB, 1.2f, 0, false },
            { { 190, 161, 57, 11 }, { 188, 150, 60, 36 }, { 214, 148 }, { 185, 160 }, 0x71DB30, 1.2f, 0, false },
        },
        { { 82, 74, 92, 34 }, { 6, 146, 68, 40 }, { 94, 154, 68, 36 }, { 182, 146, 68, 40 } },
        0xC31028,
    };
    return look;
}

// Pokestar Studios' command menu in a film's shoot (Black 2 and White 2): ACTION! where FIGHT! is, and SCENARIO
// (purple, 0xC371FB, its label x 8-66, rows 164-171) and RETIRE (x 110-146, rows 176-183) for BAG and RUN, longer
// than the labels Black2Commands cuts: they came out as "ENAR" and "RETIRI".
inline const CommandLook& Black2StudioCommands()
{
    static const CommandLook look = [] {
        CommandLook l = Black2Commands();
        const int scenario[4] = { 7, 163, 61, 10 }, retire[4] = { 109, 175, 39, 10 };
        std::copy(scenario, scenario + 4, l.button[1].label);
        l.button[1].outlineColour = 0xC371FB;
        std::copy(retire, retire + 4, l.button[2].label);
        l.cleanPlates = true; // draw dynamic SCENARIO/RETIRE labels with Round() rather than cropped BAG/RUN art
        l.ownWords = true;
        return l;
    }();
    return look;
}

// Whether the command menu on the touch screen is a shoot's (Black2StudioCommands): SCENARIO's purple along the
// top of its bar (row 160), where BAG's is yellow.
inline bool Black2IsStudio(const ScreenImage& touch)
{
    if (!touch.pixels) return false;
    int purple = 0;
    for (int x = 30; x <= 60; x++)
    {
        const uint32_t c = touch.pixels[160 * 256 + x];
        purple += std::abs((int)((c >> 16) & 0xFF) - 0xC3) < 24 && std::abs((int)((c >> 8) & 0xFF) - 0x71) < 24 &&
                  std::abs((int)(c & 0xFF) - 0xFB) < 24;
    }
    return purple >= 10;
}

// Black 2 and White 2's buttons below the moves (Below): SHIFT (x 0-78, shaped and coloured as
// BAG is, its label x 25-58, rows 164-171), the two that turn the Pokemon round in a rotation
// battle (x 8-71 and 88-151, grey, 0x929292, a white icon across a bar whose light lines, 0xD3D3D3,
// run through it) and back (x 176-255, blue, 0x20A2FB, its white arrow x 210-220, rows 162-173).
inline const BelowButton& Black2Shift()
{
    static const BelowButton b = { { { 24, 163, 36, 10 }, { 8, 150, 60, 36 }, { 38, 148 }, { 60, 160 }, 0xFBCB28, 1.5f, 0, false }, 0, 78, 70 };
    return b;
}
inline const BelowButton& Black2Turn(int which)
{
    static const BelowButton b[2] = {
        { { { 28, 160, 26, 30 }, { 20, 160, 40, 28 }, { 22, 163 }, { 40, 156 }, 0x929292, 1.5f, 0xD3D3D3, false }, 8, 71, 56 },
        { { { 108, 160, 26, 30 }, { 100, 160, 40, 28 }, { 102, 163 }, { 120, 156 }, 0x929292, 1.5f, 0xD3D3D3, false }, 88, 151, 56 },
    };
    return b[which];
}
inline const BelowButton& Black2Back()
{
    static const BelowButton b = { { { 209, 161, 13, 14 }, { 186, 150, 60, 36 }, { 228, 149 }, { 230, 160 }, 0x20A2FB, 2.0f, 0, false }, 176, 255, 56 };
    return b;
}

// Boundless Black 2's Mega Evolution button (a hack of Black 2, the button its own): its Key Stone,
// a sphere drawn on BG2 in a 32 x 32 window below the moves (x 112-143, rows 144-175; x 144-175 in a
// double battle), on the dark of the touch screen's Ball (0x383838), grey until it is pressed (Y,
// or a tap on it) and in colours while the Pokemon is to Mega Evolve. Its window's left edge, -1
// when it is not there (no other screen has BG2 there: the moves' words are above it).
inline int Black2Mega(const ScreenImage& touch)
{
    const uint8_t* fl = touch.flags;
    if (!fl) return -1;
    for (int x : { 112, 144 })
        if (LayerClass(fl[150 * 256 + x + 16]) == LAYER_BG2 && LayerClass(fl[166 * 256 + x + 16]) == LAYER_BG2 &&
            LayerClass(fl[158 * 256 + x + 4]) == LAYER_BG2 && LayerClass(fl[158 * 256 + x + 27]) == LAYER_BG2)
            return x;
    return -1;
}

// The native move cursor's red brackets pulse across the corners of one of the four
// slots. Keep the game's navigation and extend the row only once it reaches its last move.
inline bool Black2MegaAtRightEdge(const uint32_t* pixels)
{
    if (!pixels) return false;
    int selected = -1, largest = 20;
    for (int slot = 0; slot < 4; slot++)
    {
        const int x = (slot % 2) * 128, y = 31 + (slot / 2) * 48;
        int red = 0;
        for (int j = 0; j < 48; j++)
            for (int i = 0; i < 24; i++)
            {
                red += (pixels[(y + j) * 256 + x + i] & 0xFFFFFF) == 0xC31028;
                red += (pixels[(y + j) * 256 + x + 127 - i] & 0xFFFFFF) == 0xC31028;
            }
        if (red > largest) { selected = slot; largest = red; }
    }
    if (selected < 0) return false;
    if (selected % 2) return true;
    // A short moveset can have an empty right slot. The move name (not the PP
    // counters, frame, or brackets) distinguishes the empty slot in that row.
    const int y = 44 + (selected / 2) * 48;
    int light = 0;
    for (int j = y; j < y + 11; j++)
        for (int x = 152; x < 232; x++)
        {
            const uint32_t c = pixels[j * 256 + x];
            light += ((c >> 16) & 0xFF) > 200 && ((c >> 8) & 0xFF) > 200 && (c & 0xFF) > 200;
        }
    return light < 12;
}

// Whether the cursor is on the Mega Evolution button this frame (main.cpp sets it from Black2MegaNav).
inline bool& MegaFocusedNow() { static bool f = false; return f; }

// The moves' piece of the touch screen (rows 32-127 of e, its source) while the cursor is on the Mega
// Evolution button: in four, a move each, without the game's cursor's brackets at the move's corners
// (sprites, as the moves' types are, which are not at the corners). Otherwise e as it is. (PR #281)
inline void MovesPiece(Scene& sc, const Element& e)
{
    if (!MegaFocusedNow()) { sc.items.push_back(e); return; }
    const size_t first = sc.items.size();
    for (int row = 0; row < 2; row++)
        for (int col = 0; col < 2; col++)
        {
            const int sx0 = std::max(e.sx, col * 128), sx1 = std::min(e.sx + e.sw, col * 128 + 128);
            const int sy0 = std::max(e.sy, row ? 80 : 0), sy1 = std::min(e.sy + e.sh, row ? 192 : 80);
            if (sx1 <= sx0 || sy1 <= sy0) continue;
            Element p = e;
            p.sx = sx0; p.sy = sy0; p.sw = sx1 - sx0; p.sh = sy1 - sy0;
            p.dx = e.dx + (sx0 - e.sx) * e.scale;
            p.dy = e.dy + (sy0 - e.sy) * e.scale;
            p.dropSpriteCorner = 16;
            p.border = false;
            sc.items.push_back(p);
        }
    if (e.border)
    {
        // (The panel's outline, once, around the four.)
        Element o = FillRect(e.dx, e.dy, 1000, (int)std::lround(1000.0f * e.sh / e.sw), 0);
        o.scale = e.sw * e.scale / 1000;
        o.alpha = 0;
        o.border = true;
        o.borderColor = e.borderColor;
        sc.items.insert(sc.items.begin() + first, o);
    }
}

class Black2MegaNav
{
    uint32_t previous = 0, captured = 0;

public:
    enum : uint32_t // DS key mask: kept independent of the frontend's physical key bindings.
    {
        A = 1u << 0, B = 1u << 1, Right = 1u << 4, Left = 1u << 5,
        Up = 1u << 6, Down = 1u << 7, Y = 1u << 11
    };
    bool focused = false;

    uint32_t Update(uint32_t keys, bool shown, bool rightEdge, bool touching)
    {
        const uint32_t edge = keys & ~previous;
        previous = keys;
        captured &= keys;
        uint32_t toggle = 0;
        const uint32_t focusKeys = A | Right | Left | Up | Down;
        if (!shown || touching) focused = false;
        else if (focused)
        {
            // Keep the game's cursor where it was. Let B cancel normally; Left
            // returns to that same move. Never leak a held A into move confirmation.
            captured |= keys & focusKeys;
            if (edge & (B | Left)) focused = false;
            else if (edge & A) toggle = Y; // Native Mega toggle, including eligibility checks.
        }
        else if (rightEdge && (edge & Right) && !(keys & (A | B | Left | Y)))
        {
            focused = true;
            captured |= keys & focusKeys;
        }
        return (keys & ~captured) | toggle;
    }
};

// That button at the right end of the moves as the strip draws them, as Heartfelt Gold's is
// (HeartGold and SoulSilver's strip): a rounded button in the Ball's dark as tall as their two rows
// (x, y, w, h in the view), the sphere in its middle without the dark around it, at most as large as
// leaves it 3 grid pixels clear of the button's sides (s: the grid's scale). A click on it goes to
// the game's button.
inline void Black2MegaButton(Scene& sc, const ScreenImage& touch, int windowX, float x, float y, float w, float h, float s,
                             bool focused = false)
{
    sc.black2MegaShown = true;
    const uint32_t* px = touch.pixels;
    unsigned r = 0, g = 0, bl = 0;
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++)
        {
            const uint32_t c = px[(144 + j) * 256 + windowX + i];
            r += (c >> 16) & 0xFF;
            g += (c >> 8) & 0xFF;
            bl += c & 0xFF;
        }
    Element e = FillRect(x, y, 1000, (int)std::lround(1000 * h / w), (r / 4) << 16 | (g / 4) << 8 | (bl / 4));
    e.scale = w / 1000;
    e.border = true;
    e.borderColor = focused ? 0x72E5FF : 0xC3C3C3;
    if (focused) e.borderWidth = 12;
    e.borderRadius = 2.5f;
    sc.items.push_back(e);
    // A small label in the existing control, without moving or shrinking the moves.
    static constexpr unsigned label[5][4] = {
        { 0x11, 0x1F, 0x0F, 0x0E }, { 0x1B, 0x10, 0x10, 0x11 }, { 0x15, 0x1E, 0x13, 0x1F },
        { 0x11, 0x10, 0x11, 0x11 }, { 0x11, 0x1F, 0x0F, 0x11 }
    };
    const float unit = w / 28, labelX = x + (w - 23 * unit) / 2, labelY = y + h - 8 * unit;
    for (int row = 0; row < 5; row++)
        for (int letter = 0; letter < 4; letter++)
            for (int col = 0; col < 5; col++)
                if (label[row][letter] & (0x10u >> col))
                {
                    Element dot = FillRect(labelX + (letter * 6 + col) * unit, labelY + row * unit, 1, 1,
                                           focused ? 0xA4F0FF : 0xE8E8E8);
                    dot.scale = unit;
                    sc.items.push_back(dot);
                }
    Element k = Crop(1, windowX, 144, 32, 32);
    const float iconH = labelY - y;
    k.scale = std::min({ 2.0f * s, (w - 6 * s) / 32, (iconH - 4 * s) / 32 });
    k.dx = x + (w - 32 * k.scale) / 2;
    k.dy = y + (iconH - 32 * k.scale) / 2;
    k.drop = LAYER_BG0 | LAYER_BG1 | LAYER_BG3 | LAYER_OBJ | LAYER_BACKDROP;
    sc.items.push_back(k);
    const int t[4] = { windowX + 2, 146, 28, 28 };
    TouchArea(sc, t, x, y, w, h);
}

// Boundless Black 2's TERRAIN and WEATHER (a hack of Black 2: a battle's terrain and weather shown
// on the command menu's touch screen, in its upper right corner over the Ball): each a tab with its
// name (rows 20-27) over a picture of it (rows 29-52), sprites 40 x 33, right-aligned in two places 48
// pixels apart (x 211-250: the one alone, or WEATHER; x 163-202: TERRAIN beside it). Drawn at the
// view's (x, y) instead, at `scale`, left to right as the touch screen has them, as Ultra Sun and Ultra
// Moon's weather is drawn in the corner of the screen; a click on one goes to the game's.
// kept: an image the compositor reads as a screen of its own (its number `screen`), the tab's
// pixels at the touch screen's places, the rest 0xFF00FF (not drawn). The view's width they take.

// Whether one of those is in its place at x sx (163 or 211): a picture all sprite, and the tab's
// left half (nothing else of the command menu is).
inline bool Black2FieldEffect(const ScreenImage& touch, int sx)
{
    const uint8_t* fl = touch.flags;
    if (!touch.pixels || !fl) return false;
    auto obj = [&](int xx, int yy) { return LayerClass(fl[yy * 256 + xx]) == LAYER_OBJ; };
    int sprite = 0, all = 0;
    for (int yy = 31; yy < 51; yy += 2)
        for (int xx = sx + 2; xx < sx + 38; xx += 2, all++) sprite += obj(xx, yy);
    for (int xx = sx + 2; xx < sx + 20; xx += 2, all++) sprite += obj(xx, 24);
    return sprite * 20 >= all * 19;
}
inline float Black2FieldEffects(Scene& sc, const ScreenImage& touch, float x, float y, float scale, KeptTab* kept = nullptr)
{
    const uint32_t* px = touch.pixels;
    const uint8_t* fl = touch.flags;
    if (!px || !fl) return 0;
    auto obj = [&](int xx, int yy) { return LayerClass(fl[yy * 256 + xx]) == LAYER_OBJ; };
    const uint32_t none = 0xFF00FF;
    auto tab = [&](int xx, int yy) { return obj(xx, yy) ? px[yy * 256 + xx] & 0xFFFFFF : none; };
    float at = x;
    for (int sx : { 163, 211 })
    {
        if (!Black2FieldEffect(touch, sx)) continue;
        auto piece = [&](int cx, int cy, int cw, int ch, int screen) {
            Element e = Crop(screen, cx, cy, cw, ch);
            e.scale = scale;
            e.dx = at + (cx - sx) * scale;
            e.dy = y + (cy - 20) * scale;
            e.drop = screen == 1 ? LAYER_BG0 | LAYER_BG1 | LAYER_BG2 | LAYER_BG3 | LAYER_BACKDROP : 0;
            sc.items.push_back(e);
            return &sc.items.back();
        };
        bool bracket = false;
        for (int yy = 20; yy <= 31 && sx == 211 && !bracket; yy++)
            for (int xx = 239; xx < 256 && !bracket; xx++) bracket = obj(xx, yy) && (px[yy * 256 + xx] & 0xFFFFFF) == 0xC31028;
        if (!bracket)
        {
            piece(sx, 20, 40, 33, 1);
            if (sx == 211 && kept && kept->pixels)
            {
                for (int yy = 20; yy <= 28; yy++)
                    for (int xx = 211; xx <= 250; xx++) kept->pixels[yy * 256 + xx] = tab(xx, yy);
                for (int yy = 29; yy <= 52; yy++)
                    for (int xx = 246; xx <= 250; xx++) kept->pixels[yy * 256 + xx] = tab(xx, yy);
                kept->valid = true;
            }
        }
        else
        {
            bool same = kept && kept->pixels && kept->valid && kept->screen >= 0;
            for (int yy = 20; yy <= 27 && same; yy++)
                for (int xx = 211; xx <= 238 && same; xx++) same = kept->pixels[yy * 256 + xx] == tab(xx, yy);
            piece(211, 20, 28, 33, 1);
            piece(239, 29, 7, 24, 1);
            if (kept && kept->pixels && kept->screen >= 0)
            {
                for (int yy = 29; yy <= 52; yy++)
                    for (int xx = 246; xx <= 250; xx++)
                    {
                        const uint32_t c = tab(xx, yy);
                        const bool cursor = c == 0x282828 || c == 0xF3F3FB || c == 0xC31028 || c == 0xEB7192 || c == 0x828282;
                        uint32_t& k = kept->pixels[yy * 256 + xx];
                        k = !cursor ? c : same ? k : none;
                    }
                piece(246, 29, 5, 24, kept->screen)->keys[0] = none;
            }
            else
            {
                Element* corner = piece(246, 29, 5, 24, 1);
                corner->keys[0] = 0xC31028; corner->keys[1] = 0xEB7192; corner->keys[2] = 0x828282; corner->keys[3] = 0x282828;
            }
            if (same) piece(239, 20, 12, 9, kept->screen)->keys[0] = none;
            else
            {
                Element dark = FillRect(at + 28 * scale, y, 10, 8, 0x202020);
                dark.scale = scale;
                sc.items.push_back(dark);
            }
        }
        const int t[4] = { sx, 20, 40, 33 };
        TouchArea(sc, t, at, y, 40 * scale, 33 * scale);
        at += 48 * scale;
    }
    return at > x ? at - x - 8 * scale : 0;
}

// Black and White's command menu (Commands): clean uniformly-proportioned rounded Pokémon buttons
// instead of raw crops of BW1's circular Poké Ball lens and mismatched slanted octagons. FIGHT!
// sits on a rich crimson plate (keying out the dark reddish lens while keeping white letters and
// their black outline) and BAG, RUN and POKÉMON sit on sleek dark-slate plates accented in their
// label colours (gold, blue, green).
inline const CommandLook& BlackCommands()
{
    static const CommandLook look = {
        { { 2, 34, 252, 44 }, { 2, 82, 80, 44 }, { 88, 82, 80, 44 }, { 174, 82, 80, 44 } },
        {
            { { 100, 81, 56, 13 }, { 70, 70, 116, 36 }, { 73, 84 }, { 40, 135 }, 0xFBFBFB, 1.45f, 0, true, 0xA62434u, 0xEE5864u },
            { { 29, 163, 22, 10 }, { 12, 145, 56, 40 }, { 38, 148 }, { 40, 135 }, 0xFBFBFB, 1.35f, 0, false, 0x222A38u, 0xF4BE2Au },
            { { 116, 173, 23, 10 }, { 100, 158, 56, 30 }, { 126, 160 }, { 128, 151 }, 0xFBFBFB, 1.35f, 0, false, 0x222A38u, 0x2FA8FAu },
            { { 195, 160, 52, 13 }, { 188, 145, 56, 40 }, { 214, 148 }, { 216, 135 }, 0xFBFBFB, 1.35f, 0, false, 0x222A38u, 0x4ED85Cu },
        },
        { { 54, 70, 148, 34 }, { 3, 134, 72, 52 }, { 91, 150, 74, 40 }, { 180, 134, 72, 52 } },
        0xFB0092,
        true,
    };
    return look;
}

// Black and White's buttons below the moves (Below): clean rounded plates matching BlackCommands'
// styling — SHIFT (gold accent), rotation turns (silver-slate), and back (blue accent).
inline const BelowButton& BlackShift()
{
    static const BelowButton b = { { { 24, 163, 33, 10 }, { 12, 145, 56, 40 }, { 38, 148 }, { 40, 135 }, 0xFBFBFB, 1.5f, 0, false, 0x222A38u, 0xF4BE2Au }, 0, 77, 64 };
    return b;
}
inline const BelowButton& BlackTurn(int which)
{
    static const BelowButton b[2] = {
        { { { 25, 160, 31, 31 }, { 14, 155, 52, 34 }, { 57, 170 }, { 40, 151 }, 0xFBFBFB, 1.5f, 0, false, 0x222A38u, 0x94A3B8u }, 2, 77, 56 },
        { { { 105, 160, 31, 31 }, { 94, 155, 52, 34 }, { 137, 170 }, { 120, 151 }, 0xFBFBFB, 1.5f, 0, false, 0x222A38u, 0x94A3B8u }, 82, 157, 56 },
    };
    return b[which];
}
inline const BelowButton& BlackBack()
{
    static const BelowButton b = { { { 202, 153, 25, 22 }, { 190, 145, 56, 40 }, { 214, 148 }, { 216, 135 }, 0xFBFBFB, 1.5f, 0, false, 0x222A38u, 0x2FA8FAu }, 178, 255, 56 };
    return b;
}

// Whether Black 2 / White 2's battle touch screen has finished sliding its command or move
// buttons into place (or flags are unavailable). Avoids showing mid-animation Poke Ball slices.
inline bool Black2ButtonsReady(const ScreenImage& touch, bool& gridOut, bool targetActive = false)
{
    const uint8_t* fl = touch.flags;
    if (!fl) return true;
    auto layer = [&](int x, int y) { return LayerClass(fl[y * 256 + x]); };
    const bool commands = layer(39, 170) == LAYER_BG0 && layer(127, 180) == LAYER_BG0 &&
                          layer(216, 170) == LAYER_BG0 && layer(128, 70) == LAYER_BACKDROP &&
                          layer(39, 146) == LAYER_BG0 && layer(127, 156) == LAYER_BG0 && layer(216, 146) == LAYER_BG0;
    auto clear = [&](int x, int y) { const int l = layer(x, y); return l == LAYER_BACKDROP || l == LAYER_OBJ; };
    const bool buttons = layer(40, 74) == LAYER_BG1 && layer(216, 74) == LAYER_BG1 &&
                         layer(40, 120) == LAYER_BG1 && layer(216, 120) == LAYER_BG1 &&
                         clear(0, 80) && clear(255, 80);
    // A target can use different layers than a move; the game's own
    // active target poll is a better signal than those four pixels.
    const bool targetGrid = targetActive && !commands && touch.pixels && !OneColour(touch);
    if (!commands && !buttons && !targetGrid) return false;
    gridOut = buttons || targetGrid;
    return true;
}

// Black 2 and White 2's battle buttons (STRIP / MODERN), on the message box's
// band (rows 148-187) right of its text: party Poké Ball rows under both HP boxes, Commands
// (authentic DS plates when authentic=true, or flat Round()) on command menus, and
// real hexagonal move/target cards (drop = LAYER_BACKDROP) plus SHIFT / Rotation / Back on move
// and target menus.
inline void Black2(Scene& sc, float viewRight, const ScreenImage* screens, bool grid, const PartyPlaces& party,
    float availRoom = -1.0f, bool authentic = true, bool targetActive = false, bool boundedIcons = false,
    bool showMega = true, bool megaFocused = false)
{
    const uint8_t* fl = screens[1].flags;
    auto layer = [&](int x, int y) { return fl ? LayerClass(fl[y * 256 + x]) : 0; };
    if (fl && !Black2ButtonsReady(screens[1], grid, targetActive)) return;
    float right = viewRight - 2;
    // The buttons are drawn smaller where they would reach the message (a long name on a narrow
    // view): at least 4 pixels clear of it. When AdaptGen5BattlePrompt already resized the tray,
    // use its computed room directly.
    const float room = availRoom > 0.0f ? availRoom : (right - (MessageEnd(screens[0]) + 4));
    // The rows of balls: the foe's x 105-151, rows 44-51 on the command menu and 20-27 on the
    // others; the player's x 80-171, rows 128-142.
    PartyRows(sc, party, Crop(1, 104, grid ? 19 : 43, 49, 10), Crop(1, 79, 127, 94, 16));
    if (!grid)
    {
        const float s = std::clamp(room / 256, 0.36f, 0.44f);
        Commands(sc, screens[1], Black2IsStudio(screens[1]) ? Black2StudioCommands() : Black2Commands(),
            right - 256 * s, 148 + (40 - 96 * s) / 2 - 32 * s, s, authentic,
            (showMega || boundedIcons) && Black2FieldEffect(screens[1], 211), boundedIcons);
        return;
    }
    const BelowButton* below[3];
    int n = 0;
    if (layer(39, 175) == LAYER_BG0 && layer(39, 150) == LAYER_BG0) below[n++] = &Black2Shift();
    else if (layer(39, 175) == LAYER_BG0) below[n++] = &Black2Turn(0);
    if (layer(120, 175) == LAYER_BG0) below[n++] = &Black2Turn(1);
    const bool back = layer(216, 175) == LAYER_BG0;
    // (Boundless Black 2's Mega Evolution button, at the right end: Black2Mega.)
    const int mega = showMega && !targetActive ? Black2Mega(screens[1]) : -1, megaWidth = 56;
    const float gap = 3;
    auto fit = [&](bool withBack) {
        float w = 256, k = 0;
        for (int i = 0; i < n; i++) { w += below[i]->width; k++; }
        if (withBack) { w += Black2Back().width; k++; }
        if (mega >= 0) { w += megaWidth; k++; }
        return (room - gap * k) / w;
    };
    const bool drawBack = back && (fit(true) >= 0.36f || !fl);
    const float s = std::max(0.36f, std::min(0.44f, fit(drawBack)));
    if (drawBack) below[n++] = &Black2Back();
    if (mega >= 0)
    {
        Black2MegaButton(sc, screens[1], mega, right - megaWidth * s, 148 + (40 - 96 * s) / 2 + 3 * s,
            megaWidth * s, 90 * s, s, megaFocused);
        right -= megaWidth * s + gap;
    }
    const float left = right - 256 * s, top = 148 + (40 - 96 * s) / 2 - 32 * s;
    Element buttons = Crop(1, 0, 32, 256, 96);
    buttons.scale = s;
    buttons.dx = left;
    buttons.dy = top + 32 * s;
    buttons.drop = LAYER_BACKDROP;
    if (mega >= 0) MovesPiece(sc, buttons);
    else sc.items.push_back(buttons);
    Below(sc, screens[1], below, n, left, top + 35 * s, 90 * s, s, gap, 0xC31028, authentic);
}
} // namespace Gen5Strip
