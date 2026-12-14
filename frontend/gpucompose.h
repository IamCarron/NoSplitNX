// Draws a merged-view scene with the SDL renderer: every piece is uploaded at DS
// resolution and the graphics card does the scaling, so the cost no longer depends on
// the size of the window. MergedCompose in merged.h draws the same picture on the CPU
// and is what the headless tests use; the two have to be kept in step.
#pragma once

#include <chrono>
#include <cstring>
#include <vector>
#include <SDL.h>
#include "merged.h"

class GpuCompositor
{
public:
    explicit GpuCompositor(SDL_Renderer* renderer) : R(renderer)
    {
        // Filtered pieces with holes in them are drawn with premultiplied alpha, so that
        // the colour of a pixel that is left out does not bleed into its neighbours.
        Premultiplied = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
    }

    void Draw(const Scene& scene, const ScreenImage screens[2], int outW, int outH, bool smooth, const WideImage* wide)
    {
        uint32_t bg = 0;
        if (scene.bgScreen >= 0 && screens[scene.bgScreen].pixels)
            bg = screens[scene.bgScreen].pixels[std::clamp(scene.bgY, 0, 191) * 256 + std::clamp(scene.bgX, 0, 255)] & 0xFFFFFF;
        else if (scene.bgColor)
            bg = scene.bgColor & 0xFFFFFF;
        const bool useWide = scene.wide && !scene.narrow && wide && wide->pixels && wide->w > 0 && wide->h > 0;
        const MergedView v = MergedMakeView(outW, outH);

        SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_NONE);
        SDL_SetRenderDrawColor(R, useWide ? 0 : (bg >> 16) & 0xFF, useWide ? 0 : (bg >> 8) & 0xFF, useWide ? 0 : bg & 0xFF, 255);
        SDL_RenderClear(R);

        if (useWide) DrawWide(scene, screens, outW, outH, v, smooth, *wide);
        else if (scene.edgeFill && !scene.items.empty() && scene.items[0].screen >= 0 && scene.items[0].screen < 2 && screens[scene.items[0].screen].pixels)
            DrawEdgeFill(screens[scene.items[0].screen], outW, v);
        else if ((scene.softBars || (scene.wide && scene.narrow)) && !scene.items.empty() && scene.items[0].screen >= 0 && scene.items[0].screen < 2 && screens[scene.items[0].screen].pixels && v.originX > 0)
        {
            const bool held = scene.wide && scene.narrow && wide && MergedHeldWorld(*wide, screens[scene.items[0].screen], outW, outH);
            if (held) DrawWide(scene, screens, outW, outH, v, smooth, *wide);
            DrawNarrowBars(scene, screens[scene.items[0].screen], outW, outH, v, scene.wide && scene.narrow, held);
            // (Otherwise the 3D in front of the picture over the bars: WideImage::liveOver.)
            if (!held && scene.wide && scene.narrow && wide && wide->liveOver && !wide->held && !wide->placed && wide->pixels &&
                wide->w > 0 && wide->h > 0)
                DrawLiveOver(outW, outH, v, smooth, *wide);
        }

        int slot = 0;
        bool first = true;
        for (const Element& item : scene.items)
        {
            Element el = item;
            const bool isFirst = first;
            first = false;
            if (useWide && isFirst && wide->placed) continue;
            if (useWide && isFirst) el.drop |= LAYER_3D;
            // (Over the world, its backdrop where the world has something is left out: see
            // MergedWideCovers.)
            const bool overWorld = useWide && isFirst && !wide->placed;
            if (el.wideOnly && !useWide) continue;
            if (!useWide) el.holeCount = 0;
            const float s = v.unit * el.scale;
            SDL_Rect dst;
            dst.x = (int)(v.originX + el.dx * v.unit);
            dst.y = (int)(v.originY + el.dy * v.unit);
            dst.w = (int)(el.sw * s * el.stretchX + 0.5f);
            dst.h = (int)(el.sh * s + 0.5f);
            if (dst.w <= 0 || dst.h <= 0 || el.sw <= 0 || el.sh <= 0) continue;
            // The outline first, for a plain rectangle as for a piece (the chosen battle button's
            // outline is drawn around its backing rectangle: here it was left out, so the Switch
            // showed no outline on the chosen button).
            if (el.border)
            {
                int t = (int)(v.unit * (el.borderWidth ? el.borderWidth : 6) / 8.0f + 0.5f);
                if (t < 1) t = 1;
                SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_NONE);
                SDL_SetRenderDrawColor(R, (el.borderColor >> 16) & 0xFF, (el.borderColor >> 8) & 0xFF, el.borderColor & 0xFF, 255);
                if (el.borderRadius <= 0)
                {
                    const SDL_Rect frame[4] = {
                        { dst.x - t, dst.y - t, dst.w + 2 * t, t }, { dst.x - t, dst.y + dst.h, dst.w + 2 * t, t },
                        { dst.x - t, dst.y, t, dst.h }, { dst.x + dst.w, dst.y, t, dst.h },
                    };
                    SDL_RenderFillRects(R, frame, 4);
                }
                else
                {
                    // A rounded outline, one row of spans at a time.
                    Spans.clear();
                    const float r = el.borderRadius * v.unit;
                    for (int y = dst.y - t; y < dst.y + dst.h + t; y++)
                        OutlineRow(dst.x, dst.y, dst.w, dst.h, t, r, y, [&](int xa, int xb) { Spans.push_back({ xa, y, xb - xa, 1 }); });
                    SDL_RenderFillRects(R, Spans.data(), (int)Spans.size());
                }
            }

            if (el.screen < 0)
            {
                SDL_SetRenderDrawBlendMode(R, el.alpha == 255 ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(R, (el.keys[0] >> 16) & 0xFF, (el.keys[0] >> 8) & 0xFF, el.keys[0] & 0xFF, el.alpha);
                if (el.borderRadius <= 0)
                    SDL_RenderFillRect(R, &dst);
                else
                {
                    // With its corners rounded like its outline (as MergedCompose draws it): filled
                    // square, it covered the outline's corners.
                    Spans.clear();
                    const float r = el.borderRadius * v.unit;
                    for (int y = dst.y; y < dst.y + dst.h; y++)
                    {
                        int xa = dst.x, xb = dst.x + dst.w;
                        RoundedRowExtent(dst.x, dst.y, dst.w, dst.h, r, y, xa, xb);
                        if (xb > xa) Spans.push_back({ xa, y, xb - xa, 1 });
                    }
                    SDL_RenderFillRects(R, Spans.data(), (int)Spans.size());
                }
                continue;
            }
            if (!screens[el.screen].pixels) continue;
            const ScreenImage& src = screens[el.screen];

            const bool nearest = MergedNearest(el, s, smooth);
            // Sharp pixels at an uneven scale (#69): expand by an integer factor then filter.
            const bool sharp = nearest && MergedSharp(s * el.stretchX, s);
            const bool keyed = el.keys[0] != 0xFFFFFFFF || el.keyGrey;
            const bool spriteKey = el.dropSpriteCorner > 0 && src.flags;
            const bool plain = !(el.drop && src.flags) && !keyed && !spriteKey && !el.whiteBoxText && el.alpha == 255 && el.cutX >= 256 && !el.holeCount;
            const int slotIndex = slot++;
            SDL_Texture* tex = Slot(slotIndex, el.sw, el.sh);
            if (!tex) continue;
            Tex& cached = Slots[slotIndex];
            const SDL_ScaleMode scaleMode = (nearest || sharp) ? SDL_ScaleModeNearest : SDL_ScaleModeLinear;
            if (!cached.hasScale || cached.scale != scaleMode)
            {
                SDL_SetTextureScaleMode(tex, scaleMode);
                cached.scale = scaleMode;
                cached.hasScale = true;
            }
            // Uploading every piece every frame cost the Switch 13 ms a frame in a Gen 4
            // battle waiting for a command (the strip's thirty-odd pieces, none of them
            // changing): a piece the same as last frame keeps its texture. (Not the piece under
            // the widescreen world, whose holes follow the world's picture.)
            const bool canCache = !overWorld || (wide->serial != 0 && !wide->liveOver);
            const uint64_t ws = overWorld ? wide->serial : 0;
            const bool steadyWorld = !overWorld || cached.wideSerial == ws;
            cached.wideSerial = ws;
            uint64_t sig = 0;
            bool cacheHit = false;
            // When the 3D scene animates on every frame (60 fps interpolation), wide->serial changes
            // every tick so overWorld cannot match last frame's texture. Skip hashing all 49,152
            // pixels and flags until a static frame holds its serial steady.
            if (canCache && steadyWorld)
            {
                const auto tp = std::chrono::steady_clock::now();
                sig = Signature(el, src, plain, nearest) ^ (overWorld ? ws * 1099511628211ull : 0ull);
                if (!sig) sig = 1;
                SignatureMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tp).count();
                cacheHit = cached.hasSig && cached.sig == sig;
            }
            if (cacheHit)
            {
                if (cached.empty) continue;
                const SDL_BlendMode bm = plain ? SDL_BLENDMODE_NONE : (!nearest && slotIndex < (int)CachedPremul.size() && CachedPremul[slotIndex]) ? Premultiplied : SDL_BLENDMODE_BLEND;
                if (!cached.hasBlend || cached.blend != bm)
                {
                    SDL_SetTextureBlendMode(tex, bm);
                    cached.blend = bm;
                    cached.hasBlend = true;
                }
                DrawPiece(tex, dst, el, sharp ? slotIndex : -1, true, true, sig);
                if (sharp && !el.whiteBoxText) DrawCrisp(el, src, dst, slotIndex, keyed, true, !plain, sig);
                continue;
            }
            cached.hasSig = false;
            cached.sig = sig;
            cached.empty = false;
            const auto tu = std::chrono::steady_clock::now();
            bool uploaded = false;
            if (plain)
            {
                if (!cached.hasBlend || cached.blend != SDL_BLENDMODE_NONE)
                {
                    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
                    cached.blend = SDL_BLENDMODE_NONE;
                    cached.hasBlend = true;
                }
                uploaded = SDL_UpdateTexture(tex, nullptr, src.pixels + el.sy * 256 + el.sx, 256 * 4) == 0;
            }
            else
            {
                // Pixels that are left out get alpha 0.
                bool premul = !nearest;
                if (premul)
                {
                    if (!cached.hasBlend || cached.blend != Premultiplied)
                    {
                        premul = SDL_SetTextureBlendMode(tex, Premultiplied) == 0;
                        if (premul) { cached.blend = Premultiplied; cached.hasBlend = true; }
                    }
                }
                if (!premul && (!cached.hasBlend || cached.blend != SDL_BLENDMODE_BLEND))
                {
                    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
                    cached.blend = SDL_BLENDMODE_BLEND;
                    cached.hasBlend = true;
                }
                if ((int)CachedPremul.size() <= slotIndex) CachedPremul.resize(slotIndex + 1);
                CachedPremul[slotIndex] = premul;
                Buf.resize((size_t)el.sw * el.sh);
                const uint32_t al = el.alpha;
                const bool useWideMask = overWorld && src.flags && wide && wide->pixels && wide->w > 0 && wide->h > 0;
                int wideCol[256];
                if (useWideMask)
                {
                    const int n = std::min(el.sw, 256);
                    for (int x = 0; x < n; x++)
                    {
                        const int wx = (int)std::floor(MergedWideX(v.originX + (el.sx + x + 0.5f) * v.unit, wide->w, outW, outH));
                        wideCol[x] = (wx >= 0 && wx < wide->w) ? wx : -1;
                    }
                }
                const bool fastLayerOnly = !(overWorld && wide->liveOver) && !keyed && !spriteKey && !el.whiteBoxText && al == 255 && !el.holeCount && el.cutX >= 256 && el.sx + el.sw <= 256;
                auto div255 = [](uint32_t val) -> uint32_t { return (val + 1u + (val >> 8)) >> 8; };
                bool anyOpaque = false;
                for (int y = 0; y < el.sh; y++)
                {
                    const int sy = el.sy + y;
                    const uint32_t* row = src.pixels + sy * 256 + el.sx;
                    const uint8_t* frow = src.flags ? src.flags + sy * 256 + el.sx : nullptr;
                    const uint32_t* wideRow = nullptr;
                    if (useWideMask)
                    {
                        const int wy = (int)((v.originY + (sy + 0.5f) * v.unit) * wide->h / outH);
                        if (wy >= 0 && wy < wide->h) wideRow = wide->pixels + (size_t)wy * wide->w;
                    }
                    uint32_t* out = &Buf[(size_t)y * el.sw];
                    if (fastLayerOnly && frow)
                    {
                        const uint8_t dropMask = el.drop;
                        if (wideRow)
                        {
                            for (int x = 0; x < el.sw; x++)
                            {
                                const uint32_t c = row[x] & 0xFFFFFF;
                                const uint8_t lc = LayerClass(frow[x]);
                                const bool skip = (lc & dropMask) ||
                                    (lc == LAYER_BACKDROP && wideCol[x] >= 0 && (wideRow[wideCol[x]] >> 24) != 0);
                                if (!skip) anyOpaque = true;
                                out[x] = skip ? 0 : (0xFF000000u | c);
                            }
                        }
                        else
                        {
                            for (int x = 0; x < el.sw; x++)
                            {
                                const uint32_t c = row[x] & 0xFFFFFF;
                                const bool skip = (LayerClass(frow[x]) & dropMask) != 0;
                                if (!skip) anyOpaque = true;
                                out[x] = skip ? 0 : (0xFF000000u | c);
                            }
                        }
                        continue;
                    }
                    for (int x = 0; x < el.sw; x++)
                    {
                        uint32_t c = row[x] & 0xFFFFFF;
                        const bool hasWorld = wideRow && x < 256 && wideCol[x] >= 0;
                        const uint32_t worldPx = hasWorld ? wideRow[wideCol[x]]
                            : (useWideMask ? MergedWidePixelAt(*wide, v, outW, outH, el.sx + x, sy) : 0u);
                        bool skip = el.Skips(el.sx + x, sy) ||
                            (el.drop && frow && (LayerClass(frow[x]) & el.drop) &&
                                !(overWorld && wide->liveOver && MergedKeepSeeThrough(*wide, frow[x], worldPx, el.sx + x, sy))) ||
                            (wideRow && frow && LayerClass(frow[x]) == LAYER_BACKDROP &&
                                (x < 256 ? (wideCol[x] >= 0 && (wideRow[wideCol[x]] >> 24) != 0)
                                         : MergedWideCovers(*wide, v, outW, outH, el.sx + x, sy))) ||
                            (spriteKey && LayerClass(frow[x]) == LAYER_OBJ && std::min(x, el.sw - 1 - x) < el.dropSpriteCorner &&
                                std::min(y, el.sh - 1 - y) < el.dropSpriteCorner) ||
                            (keyed && MergedKeyed(el, c) &&
                                (!el.keyRing || std::min({ x, el.sw - 1 - x, y, el.sh - 1 - y }) < el.keyRing));
                        if (!skip && el.whiteBoxText)
                        {
                            if (!MergedWhiteBoxPixel(src, el.sx + x, sy, el.sx, el.sy, c))
                                skip = true;
                        }
                        if (skip)
                            out[x] = 0;
                        else if (premul && al != 255)
                        {
                            if (al) anyOpaque = true;
                            out[x] = (al << 24) | (div255(((c >> 16) & 0xFF) * al) << 16) |
                                (div255(((c >> 8) & 0xFF) * al) << 8) | div255((c & 0xFF) * al);
                        }
                        else
                        {
                            if (al) anyOpaque = true;
                            out[x] = (al << 24) | c;
                        }
                    }
                }
                if (!anyOpaque)
                {
                    cached.empty = true;
                    cached.hasSig = canCache && steadyWorld;
                    (overWorld ? UnderWorldMs : UploadMs) += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tu).count();
                    continue;
                }
                uploaded = SDL_UpdateTexture(tex, nullptr, Buf.data(), el.sw * 4) == 0;
            }
            cached.hasSig = uploaded && canCache && steadyWorld; // (A failed upload retries next frame.)
            (overWorld ? UnderWorldMs : UploadMs) += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tu).count();
            Uploads++;
            DrawPiece(tex, dst, el, sharp ? slotIndex : -1, false, cached.hasSig, sig);
            if (sharp && !el.whiteBoxText) DrawCrisp(el, src, dst, slotIndex, keyed, false, cached.hasSig && !plain, sig);
        }
        if (!useWide && scene.edgeFill && !scene.items.empty() && scene.items[0].screen >= 0 && scene.items[0].screen < 2 && screens[scene.items[0].screen].pixels)
        {
            DrawEdgeCover(screens[scene.items[0].screen], v);
            if (scene.wideBox[0] >= 0) DrawWideBox(screens[scene.items[0].screen], v, scene.wideBox[0], scene.wideBox[1], smooth);
        }
    }

private:
    // A texture, and for the pieces' slots what was last uploaded to it (Signature): a piece
    // whose pixels and settings are as last frame's is not uploaded again.
    struct Tex
    {
        SDL_Texture* t = nullptr;
        int w = 0, h = 0;
        uint64_t sig = 0;
        uint64_t pieceSig = 0;
        uint64_t wideSerial = 0;
        bool hasSig = false;
        bool hasPieceSig = false;
        bool empty = false;
        SDL_Rect crispBounds {};
        SDL_ScaleMode scale = SDL_ScaleModeNearest;
        SDL_BlendMode blend = SDL_BLENDMODE_NONE;
        bool hasScale = false, hasBlend = false;
    };

    SDL_Texture* Make(Tex& x, int w, int h)
    {
        if (x.t && x.w == w && x.h == h) return x.t;
        if (x.t) SDL_DestroyTexture(x.t);
        x.t = SDL_CreateTexture(R, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
        x.hasSig = false;
        x.hasPieceSig = false;
        x.empty = false;
        x.crispBounds = {};
        x.hasScale = false;
        x.hasBlend = false;
        x.w = w;
        x.h = h;
        return x.t;
    }

    void BlitCrisp(Tex& x, const Element& el, const SDL_Rect& dst)
    {
        SDL_Texture* t = x.t;
        if (!t) return;
        if (!x.hasScale || x.scale != SDL_ScaleModeNearest)
        {
            SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest);
            x.scale = SDL_ScaleModeNearest;
            x.hasScale = true;
        }
        if (!x.hasBlend || x.blend != SDL_BLENDMODE_BLEND)
        {
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
            x.blend = SDL_BLENDMODE_BLEND;
            x.hasBlend = true;
        }
        if (el.flipX || el.flipY)
            SDL_RenderCopyEx(R, t, nullptr, &dst, 0.0, nullptr,
                (SDL_RendererFlip)((el.flipX ? SDL_FLIP_HORIZONTAL : 0) | (el.flipY ? SDL_FLIP_VERTICAL : 0)));
        else
            SDL_RenderCopy(R, t, nullptr, &dst);
    }

    // TEXT STAYS SHARP (GitHub #183): a piece drawn with MergedSharp's even pixels has its
    // seams blended, which softened the text of message boxes and menus. Its 2D background
    // layers (the game's text boxes, menus and windows: they do not move with the camera, so
    // they cannot shimmer) are drawn again over it with nearest pixels, as before 1.6.
    // Only the crisp 2D BG pixels themselves are hashed and uploaded, so animating 3D frames
    // behind a static text box hit the cache and empty frames do zero texture uploads or draws.
    void DrawCrisp(const Element& el, const ScreenImage& src, const SDL_Rect& dst, int slotIndex, bool keyed,
        bool pieceCacheHit = false, bool canCachePiece = false, uint64_t pieceSig = 0)
    {
        const uint8_t keepBg = (uint8_t)(0x0F & ~el.drop);
        if (!src.flags || el.alpha != 255 || !keepBg) return;
        if ((int)Crisp.size() <= slotIndex) { Crisp.resize(slotIndex + 1); CrispAny.resize(slotIndex + 1, 0); }
        Tex& x = Crisp[slotIndex];
        if (pieceCacheHit && canCachePiece && pieceSig && x.hasPieceSig && x.pieceSig == pieceSig &&
            (!CrispAny[slotIndex] || (x.w == el.sw && x.h == el.sh)))
        {
            if (CrispAny[slotIndex]) BlitCrisp(x, el, dst);
            return;
        }
        uint64_t h = 1469598103934665603ull;
        auto mix = [&h](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
        mix((uint64_t)(el.screen + 1) << 48 | (uint64_t)el.sx << 32 | (uint64_t)el.sy << 16 | (uint64_t)el.sw);
        mix((uint64_t)el.sh << 32 | (uint64_t)el.drop << 16 | (keyed ? 1u : 0u));
        for (uint32_t k : el.keys) mix(k);
        mix((uint64_t)el.keyTolerance << 32 | (uint32_t)el.keyRing);
        mix((uint64_t)(uint32_t)el.keyGrey);
        mix((uint64_t)el.cutX << 32 | (uint32_t)el.cutY);
        mix((uint32_t)el.holeCount);
        for (int i = 0; i < el.holeCount; i++)
            for (int j = 0; j < 4; j++) mix((uint32_t)el.holes[i][j]);
        const uint64_t keepRep = (uint64_t)keepBg * 0x0101010101010101ull;
        bool any = false;
        int minX = el.sw, minY = el.sh, maxX = -1, maxY = -1;
        for (int y = 0; y < el.sh; y++)
        {
            const int sy = el.sy + y;
            const uint32_t* row = src.pixels + sy * 256 + el.sx;
            const uint8_t* f = src.flags + sy * 256 + el.sx;
            int i = 0;
            while (i + 7 < el.sw)
            {
                uint64_t w;
                memcpy(&w, f + i, 8);
                if ((w & keepRep) == 0) { i += 8; continue; }
                const uint64_t hi = (w & 0x8080808080808080ull) | ((w & 0x4040404040404040ull) << 1) |
                    ((w & 0x1010101010101010ull) << 3);
                if ((~hi & 0x8080808080808080ull) == 0) { i += 8; continue; }
                for (int end = i + 8; i < end; i++)
                {
                    const uint8_t fv = f[i];
                    if ((fv & 0xD0) != 0 || (fv & 0x0F) == 0 || ((fv & 0x0F) & el.drop)) continue;
                    if (el.Skips(el.sx + i, sy)) continue;
                    const uint32_t c = row[i] & 0xFFFFFF;
                    if (keyed && MergedKeyed(el, c) &&
                        (!el.keyRing || std::min({ i, el.sw - 1 - i, y, el.sh - 1 - y }) < el.keyRing))
                        continue;
                    mix(((uint64_t)y << 40) | ((uint64_t)i << 24) | c);
                    if (!any) { minX = maxX = i; minY = maxY = y; any = true; }
                    else
                    {
                        if (i < minX) minX = i;
                        if (i > maxX) maxX = i;
                        if (y < minY) minY = y;
                        if (y > maxY) maxY = y;
                    }
                }
            }
            for (; i < el.sw; i++)
            {
                const uint8_t fv = f[i];
                if ((fv & 0xD0) != 0 || (fv & 0x0F) == 0 || ((fv & 0x0F) & el.drop)) continue;
                if (el.Skips(el.sx + i, sy)) continue;
                const uint32_t c = row[i] & 0xFFFFFF;
                if (keyed && MergedKeyed(el, c) &&
                    (!el.keyRing || std::min({ i, el.sw - 1 - i, y, el.sh - 1 - y }) < el.keyRing))
                    continue;
                mix(((uint64_t)y << 40) | ((uint64_t)i << 24) | c);
                if (!any) { minX = maxX = i; minY = maxY = y; any = true; }
                else
                {
                    if (i < minX) minX = i;
                    if (i > maxX) maxX = i;
                    if (y < minY) minY = y;
                    if (y > maxY) maxY = y;
                }
            }
        }
        if (!any)
        {
            x.hasSig = true;
            x.sig = h;
            x.hasPieceSig = canCachePiece && pieceSig != 0;
            x.pieceSig = pieceSig;
            // An empty overlay leaves the old texture allocated at its original size.
            // Make uses those dimensions to tell whether the next overlay needs a new texture.
            x.crispBounds = {};
            CrispAny[slotIndex] = 0;
            return;
        }
        SDL_Texture* t = Make(x, el.sw, el.sh);
        if (!t) return;
        if (!x.hasSig || x.sig != h)
        {
            x.hasSig = false;
            x.sig = h;
            CrispBuf.assign((size_t)el.sw * el.sh, 0);
            for (int y = minY; y <= maxY; y++)
            {
                const int sy = el.sy + y;
                const uint32_t* row = src.pixels + sy * 256 + el.sx;
                const uint8_t* f = src.flags + sy * 256 + el.sx;
                uint32_t* dstRow = &CrispBuf[(size_t)y * el.sw];
                for (int i = minX; i <= maxX; i++)
                {
                    const uint8_t fv = f[i];
                    if ((fv & 0xD0) != 0 || (fv & 0x0F) == 0 || ((fv & 0x0F) & el.drop) || el.Skips(el.sx + i, sy)) continue;
                    const uint32_t c = row[i] & 0xFFFFFF;
                    if (keyed && MergedKeyed(el, c) &&
                        (!el.keyRing || std::min({ i, el.sw - 1 - i, y, el.sh - 1 - y }) < el.keyRing))
                        continue;
                    dstRow[i] = 0xFF000000u | c;
                }
            }
            const int crispRc = SDL_UpdateTexture(t, nullptr, CrispBuf.data(), el.sw * 4);
            if (crispRc != 0) return;
            x.hasSig = true;
        }
        x.hasPieceSig = canCachePiece && pieceSig != 0;
        x.pieceSig = pieceSig;
        CrispAny[slotIndex] = 1;
        BlitCrisp(x, el, dst);
    }

    void DrawPiece(SDL_Texture* tex, const SDL_Rect& dst, const Element& el, int sharpSlot = -1,
        bool isCacheHit = false, bool canCacheSharp = false, uint64_t pieceSig = 0)
    {
        // Sharp pixels at an uneven scale (#69): upscale by an integer factor with nearest
        // sampling into a cached render target, then blit with linear filtering at the seams.
        // Skip the render-target pass on subsequent identical frames so static UI costs zero FBO swaps.
        int tw = 0, th = 0;
        if (sharpSlot >= 0 && SDL_RenderTargetSupported(R) &&
            SDL_QueryTexture(tex, nullptr, nullptr, &tw, &th) == 0 && tw > 0 && th > 0)
        {
            const int k = std::clamp((int)std::ceil(std::max((float)dst.w / tw, (float)dst.h / th)), 1, 8);
            if ((int)Sharp.size() <= sharpSlot) Sharp.resize(sharpSlot + 1);
            Tex& x = Sharp[sharpSlot];
            if (!x.t || x.w != tw * k || x.h != th * k)
            {
                if (x.t) SDL_DestroyTexture(x.t);
                x.t = SDL_CreateTexture(R, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, tw * k, th * k);
                x.w = tw * k;
                x.h = th * k;
                x.hasSig = false;
                x.hasScale = false;
                x.hasBlend = false;
            }
            if (x.t)
            {
                SDL_BlendMode mode = SDL_BLENDMODE_BLEND;
                SDL_GetTextureBlendMode(tex, &mode);
                if (!(isCacheHit && canCacheSharp && pieceSig != 0 && x.hasSig && x.sig == pieceSig))
                {
                    x.hasSig = false;
                    SDL_Texture* was = SDL_GetRenderTarget(R);
                    if (SDL_SetRenderTarget(R, x.t) == 0)
                    {
                        SDL_SetTextureScaleMode(tex, SDL_ScaleModeNearest);
                        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
                        const bool copied = SDL_RenderCopy(R, tex, nullptr, nullptr) == 0;
                        SDL_SetTextureBlendMode(tex, mode);
                        SDL_SetRenderTarget(R, was);
                        // (An enhancement failure must not replace fresh source pixels with an old target.)
                        if (copied)
                        {
                            x.hasSig = canCacheSharp && pieceSig != 0;
                            x.sig = pieceSig;
                            if (!x.hasScale || x.scale != SDL_ScaleModeLinear)
                            {
                                SDL_SetTextureScaleMode(x.t, SDL_ScaleModeLinear);
                                x.scale = SDL_ScaleModeLinear;
                                x.hasScale = true;
                            }
                            if (!x.hasBlend || x.blend != mode)
                            {
                                SDL_SetTextureBlendMode(x.t, mode);
                                x.blend = mode;
                                x.hasBlend = true;
                            }
                            tex = x.t;
                        }
                    }
                }
                else
                {
                    if (!x.hasBlend || x.blend != mode)
                    {
                        SDL_SetTextureBlendMode(x.t, mode);
                        x.blend = mode;
                        x.hasBlend = true;
                    }
                    tex = x.t;
                }
            }
        }
        // (A mirrored piece, as MergedCompose draws it: the message box's closing edge in
        // the battle strip was drawn the wrong way round here, a dark line beside the text.)
        if (el.flipX || el.flipY)
            SDL_RenderCopyEx(R, tex, nullptr, &dst, 0.0, nullptr,
                (SDL_RendererFlip)((el.flipX ? SDL_FLIP_HORIZONTAL : 0) | (el.flipY ? SDL_FLIP_VERTICAL : 0)));
        else
            SDL_RenderCopy(R, tex, nullptr, &dst);
    }

    // What a piece's texture is made from: its source pixels (and their layers, when they
    // decide what is left out) and everything else that goes into the upload.
    static uint64_t Signature(const Element& el, const ScreenImage& src, bool plain, bool nearest)
    {
        uint64_t h = 1469598103934665603ull;
        auto mix = [&h](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
        mix((uint64_t)(el.screen + 1) << 48 | (uint64_t)el.sx << 32 | (uint64_t)el.sy << 16 | (uint64_t)el.sw);
        mix((uint64_t)el.sh << 32 | (uint64_t)el.alpha << 24 | (uint64_t)el.drop << 16 |
            (plain ? 1u : 0u) | (nearest ? 2u : 0u) | (el.whiteBoxText ? 4u : 0u));
        for (uint32_t k : el.keys) mix(k);
        mix((uint64_t)el.keyTolerance << 32 | (uint32_t)el.keyRing);
        mix((uint64_t)(uint32_t)el.keyGrey);
        mix((uint64_t)el.cutX << 32 | (uint32_t)el.cutY);
        mix((uint64_t)el.dropSpriteCorner << 32 | (uint32_t)el.holeCount);
        for (int i = 0; i < el.holeCount; i++)
            for (int j = 0; j < 4; j++) mix((uint32_t)el.holes[i][j]);
        const bool flags = !plain && src.flags;
        uint64_t h1 = h ^ 0x9E3779B97F4A7C15ULL;
        for (int y = 0; y < el.sh; y++)
        {
            const uint32_t* row = src.pixels + (el.sy + y) * 256 + el.sx;
            int x = 0;
            for (; x + 3 < el.sw; x += 4)
            {
                uint64_t w0, w1;
                memcpy(&w0, row + x, 8);
                memcpy(&w1, row + x + 2, 8);
                h = (h ^ w0) * 1099511628211ULL;
                h1 = (h1 ^ w1) * 1099511628211ULL;
            }
            for (; x + 1 < el.sw; x += 2)
            {
                uint64_t w0;
                memcpy(&w0, row + x, 8);
                h = (h ^ w0) * 1099511628211ULL;
            }
            if (x < el.sw) h = (h ^ row[x]) * 1099511628211ULL;
            if (flags)
            {
                const uint8_t* f = src.flags + (el.sy + y) * 256 + el.sx;
                int i = 0;
                for (; i + 15 < el.sw; i += 16)
                {
                    uint64_t w0, w1;
                    memcpy(&w0, f + i, 8);
                    memcpy(&w1, f + i + 8, 8);
                    h = (h ^ w0) * 1099511628211ULL;
                    h1 = (h1 ^ w1) * 1099511628211ULL;
                }
                for (; i + 7 < el.sw; i += 8)
                {
                    uint64_t w0;
                    memcpy(&w0, f + i, 8);
                    h = (h ^ w0) * 1099511628211ULL;
                }
                if (i < el.sw)
                {
                    uint64_t tail = 0;
                    memcpy(&tail, f + i, (size_t)(el.sw - i));
                    h1 = (h1 ^ tail) * 1099511628211ULL;
                }
            }
        }
        return h ^ (h1 * 1099511628211ULL);
    }

    SDL_Texture* Slot(int i, int w, int h)
    {
        if ((int)Slots.size() <= i) Slots.resize(i + 1);
        return Make(Slots[i], w, h);
    }

    void DrawBackdropWing(const Scene& scene, const ScreenImage& top, const WideImage& wide,
        int outW, int outH, const MergedView& v, bool smooth, int side, bool handled[192])
    {
        if (!scene.keepWideOverBackdrop || !wide.transparentRear) return;
        const int wingStart = side ? std::max(0, (int)(v.originX + 255 * v.unit)) : 0;
        const int wingEnd = side ? outW : std::min(outW, (int)std::ceil(v.originX + v.unit - 0.5f));
        const int seam = side ? (int)(v.originX + 256 * v.unit) : (int)std::ceil(v.originX - 0.5f);
        const int width = wingEnd - wingStart;
        if ((side ? seam >= outW : seam <= 0) || width <= 0) return;

        BackdropWing.clear();
        BackdropCoverage.resize(width);
        for (int y = 0; y < 192; ++y)
        {
            if (!top.edgeFlat || !(top.edgeFlat[y * 2 + side] & melonDS::SsrEdge3DGap)) continue;
            const auto c = MergedEdgeContinuation(scene, top, y, side);
            const int col = MergedEdgeColumn(top, y, side);
            if (!MergedBackdropGap(scene, top, wide, y, col, side, c) || MergedBlankRow(top, y)) continue;
            const MergedWingCoverage coverage(wide, v, outW, outH, y, smooth);
            const int start = side && col == 255 ? seam : wingStart;
            const int end = !side && col == 0 ? seam : wingEnd;
            int covered = 0;
            for (int x = start; x < end; ++x)
            {
                BackdropCoverage[x - wingStart] = coverage.Opaque(x);
                covered += BackdropCoverage[x - wingStart];
            }
            if (!covered) continue;
            handled[y] = true;
            if (covered == end - start) continue;
            for (int x = start; x < end; ++x)
            {
                if (BackdropCoverage[x - wingStart]) continue;
                if (BackdropWing.empty()) BackdropWing.assign((size_t)width * 192, 0);
                BackdropWing[(size_t)y * width + x - wingStart] = 0xFF000000u | c.rgb;
            }
        }

        // Reuse a small texture spanning only the margin. A fully covered wing needs no upload.
        if (!BackdropWing.empty())
        {
            SDL_Texture* tex = Make(BackdropWingTex[side], width, 192);
            const SDL_Rect dst = { wingStart, (int)v.originY, width, (int)(192 * v.unit + 0.5f) };
            if (!tex || SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND) != 0 ||
                SDL_SetTextureScaleMode(tex, SDL_ScaleModeNearest) != 0 ||
                SDL_UpdateTexture(tex, nullptr, BackdropWing.data(), width * 4) != 0 ||
                SDL_RenderCopy(R, tex, nullptr, &dst) != 0)
            {
                std::fill_n(handled, 192, false);
                return;
            }
        }
    }

    // The widescreen 3D picture with the game's fade, and the continuation of whatever 2D
    // reaches the left or right edge of the top screen (a wipe closing in, a flash).
    void DrawWide(const Scene& scene, const ScreenImage screens[2], int outW, int outH, const MergedView& v, bool smooth,
        const WideImage& wide)
    {
        if (!wide.pixels || wide.w <= 0 || wide.h <= 0) return;
        SDL_Texture* tex = Make(WideTex, wide.w, wide.h);
        if (!tex) return;
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
        SDL_SetTextureScaleMode(tex, smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
        const int fillX0 = (int)std::floor(MergedWideX(v.originX, wide.w, outW, outH));
        const int fillX1 = (int)std::ceil(MergedWideX(v.originX + 256 * v.unit, wide.w, outW, outH));
        const uint64_t wideSig = wide.serial ? (wide.serial ^ ((uint64_t)outW << 32) ^ (uint32_t)outH ^
            ((uint64_t)fillX0 << 16) ^ (uint32_t)fillX1) : 0;
        if (wide.placed || !wideSig || !WideTex.hasSig || WideTex.sig != wideSig || wide.liveOver)
        {
            const auto t0 = std::chrono::steady_clock::now();
            const uint32_t* px = wide.placed ? wide.pixels
                : MergedFillWideHoles(wide, fillX0, fillX1, WideFilled);
            if (!px) return;
            // (With the 3D in front of a picture, its see-through pixels over black: MergedSeeThroughOverBlack.)
            if (wide.liveOver && !wide.placed)
            {
                WideOver.resize((size_t)wide.w * wide.h);
                for (size_t i = 0; i < WideOver.size(); i++) WideOver[i] = MergedSeeThroughOverBlack(px[i]);
                px = WideOver.data();
            }
            const bool uploaded = SDL_UpdateTexture(tex, nullptr, px, wide.w * 4) == 0;
            WideUploadMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            WideUploads++;
            WideTex.hasSig = uploaded && !wide.placed && wideSig != 0 && !wide.liveOver;
            WideTex.sig = wideSig;
        }
        if (wide.placed)
        {
            // The widened top screen, at its place in the view.
            SDL_SetTextureColorMod(tex, 255, 255, 255);
            const SDL_FRect dst = { v.originX + wide.baseX * v.unit, v.originY, wide.w * v.unit, wide.h * v.unit };
            SDL_RenderCopyF(R, tex, nullptr, &dst);
            return;
        }
        int k = 255;
        if (wide.fadeMode == 2) k = 255 * (16 - wide.fade) / 16;
        SDL_SetTextureColorMod(tex, k, k, k);
        int x0, x1;
        MergedViewColumns(outW, outH, x0, x1);
        const SDL_Rect worldRect = { x0, 0, x1 - x0, outH };
        SDL_RenderCopy(R, tex, nullptr, &worldRect);
        if (wide.fadeMode == 1 && wide.fade)
        {
            SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(R, 255, 255, 255, 255 * wide.fade / 16);
            SDL_RenderFillRect(R, nullptr);
        }

        if (scene.items.empty() || scene.items[0].screen < 0 || scene.items[0].screen > 1) return;
        const ScreenImage& top = screens[scene.items[0].screen];
        if (!top.flags || !top.pixels) return;
        const int left = (int)v.originX, right = (int)(v.originX + 256 * v.unit);
        const int y0 = (int)v.originY, h = (int)(192 * v.unit + 0.5f);
        // Rows of the top screen that are only black backdrop (a door's wipe): black across the view.
        {
            SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_NONE);
            SDL_SetRenderDrawColor(R, 0, 0, 0, 255);
            for (int y = 0; y < 192;)
            {
                if (!MergedBlankRow(top, y)) { y++; continue; }
                int e = y;
                while (e < 192 && MergedBlankRow(top, e)) e++;
                const int rh = (int)(e * v.unit + 0.5f) - (int)(y * v.unit);
                if (rh > 0)
                {
                    const SDL_Rect r = { 0, y0 + (int)(y * v.unit), outW, rh };
                    SDL_RenderFillRect(R, &r);
                }
                y = e;
            }
        }
        // Each row's continuation is rgb * eva / 16 + world * evb / 16 (see EdgeContinuation):
        // drawn premultiplied, with evb / 16 as the alpha that the world below is multiplied
        // by. Where the renderer can't blend that way, the usual blending comes close.
        if (EdgeMode == SDL_BLENDMODE_INVALID)
            EdgeMode = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
                SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
        for (int side = 0; side < 2; side++)
        {
            bool backdropHandled[192] = {};
            DrawBackdropWing(scene, top, wide, outW, outH, v, smooth, side, backdropHandled);
            // A 16-pixel-wide texture per side, repeated outwards from the screen's edge: a
            // row that goes on as a pattern has its 16 edge pixels in it, any other row its
            // one colour 16 times.
            bool any = false, anyInner = false;
            uint64_t edgeSig = 1469598103934665603ULL;
            uint64_t edgeInSig = 1469598103934665603ULL;
            for (int y = 0; y < 192; y++)
            {
                const EdgeContinuation c = backdropHandled[y] ? EdgeContinuation{ 0, 0, 16 }
                    : MergedEdgeContinuation(scene, top, y, side);
                any |= !c.none();
                // (Continued from the next column in: the outermost column, the 3D world alone,
                // is covered by the same, or a slit shows at the screen's edge. Elsewhere: left as it is.)
                const bool inner = !c.none() && MergedEdgeColumn(top, y, side) != (side ? 255 : 0);
                anyInner |= inner;
                uint32_t inPx = EdgeCustomFailed ? 0u : 0xFF000000u;
                uint32_t* row = &Edge[y * 16];
                if (c.pattern)
                {
                    const int from = c.row >= 0 ? c.row : y; // (another of the band's rows where a sprite is over this one's edge)
                    if (inner && top.pixels) inPx = (EdgeCustomFailed ? 0xFF000000u : 0u) | (top.pixels[from * 256 + (side ? 239 : 16)] & 0xFFFFFF);
                    for (int k = 0; k < 16; k++)
                    {
                        row[k] = (EdgeCustomFailed ? 0xFF000000u : 0u) | (top.pixels ? (top.pixels[from * 256 + (side ? 240 : 0) + k] & 0xFFFFFF) : 0u);
                        edgeSig = (edgeSig ^ row[k]) * 1099511628211ULL;
                    }
                    std::fill(&EdgeIn[y * 8], &EdgeIn[y * 8] + 8, inPx);
                    edgeInSig = (edgeInSig ^ inPx) * 1099511628211ULL;
                    continue;
                }
                uint32_t r = (c.rgb >> 16) & 0xFF, g = (c.rgb >> 8) & 0xFF, b = c.rgb & 0xFF;
                uint32_t px;
                if (!EdgeCustomFailed)
                {
                    r = std::min(255u, r * c.eva / 16);
                    g = std::min(255u, g * c.eva / 16);
                    b = std::min(255u, b * c.eva / 16);
                    px = (uint32_t)std::min(255, c.evb * 255 / 16) << 24 | r << 16 | g << 8 | b;
                }
                else
                {
                    // src * a + world * (1 - a), with a = 1 - evb / 16 and src scaled to match.
                    const int a = 16 - std::min(c.evb, 16);
                    if (a > 0)
                    {
                        r = std::min(255u, r * c.eva / a);
                        g = std::min(255u, g * c.eva / a);
                        b = std::min(255u, b * c.eva / a);
                    }
                    px = (uint32_t)(a * 255 / 16) << 24 | r << 16 | g << 8 | b;
                }
                std::fill(row, row + 16, px);
                edgeSig = (edgeSig ^ px) * 1099511628211ULL;
                if (inner) inPx = px;
                std::fill(&EdgeIn[y * 8], &EdgeIn[y * 8] + 8, inPx);
                edgeInSig = (edgeInSig ^ inPx) * 1099511628211ULL;
            }
            if (!any) continue;
            const float barW = side == 0 ? (float)left : (float)(outW - right);
            if (barW <= 0) continue;
            SDL_Texture* e = Make(EdgeTex[side], 16, 192);
            if (!e) continue;
            if (EdgeCustomFailed || SDL_SetTextureBlendMode(e, EdgeMode) != 0)
            {
                if (!EdgeCustomFailed)
                {
                    EdgeCustomFailed = true;
                    side--; // the same side again, with the colours for the usual blending
                    continue;
                }
                SDL_SetTextureBlendMode(e, SDL_BLENDMODE_BLEND);
            }
            SDL_SetTextureScaleMode(e, SDL_ScaleModeNearest);
            if (!EdgeTex[side].hasSig || EdgeTex[side].sig != edgeSig)
            {
                SDL_UpdateTexture(e, nullptr, Edge, 16 * 4);
                EdgeTex[side].sig = edgeSig;
                EdgeTex[side].hasSig = true;
            }
            // Copies 16 base pixels wide, outwards from the screen's edge (the last one cut at
            // the edge of the view).
            const float tw = 16 * v.unit;
            for (int k = 0; k * tw < barW; k++)
            {
                const float x = side == 0 ? v.originX - (k + 1) * tw : v.originX + 256 * v.unit + k * tw;
                const float x0 = std::max(x, 0.0f), x1 = std::min(x + tw, (float)outW);
                if (x1 <= x0) continue;
                const SDL_Rect src = { (int)std::lround((x0 - x) / v.unit), 0,
                    std::max(1, (int)std::lround((x1 - x0) / v.unit)), 192 };
                const SDL_FRect dst = { x0, (float)y0, x1 - x0, (float)h };
                SDL_RenderCopyF(R, e, &src, &dst);
            }
            if (anyInner)
                if (SDL_Texture* in = Make(EdgeInTex[side], 8, 192))
                {
                    SDL_SetTextureBlendMode(in, EdgeCustomFailed ? SDL_BLENDMODE_BLEND : EdgeMode);
                    SDL_SetTextureScaleMode(in, SDL_ScaleModeNearest);
                    if (!EdgeInTex[side].hasSig || EdgeInTex[side].sig != edgeInSig)
                    {
                        SDL_UpdateTexture(in, nullptr, EdgeIn, 8 * 4);
                        EdgeInTex[side].sig = edgeInSig;
                        EdgeInTex[side].hasSig = true;
                    }
                    const SDL_Rect src = { 0, 0, 1, 192 };
                    const SDL_FRect dst = { side ? v.originX + 255 * v.unit : v.originX, (float)y0, v.unit, (float)h };
                    SDL_RenderCopyF(R, in, &src, &dst);
                }
        }
        // The weather's particles beside the screen (Scene::weatherObj, weatherRepeat, weatherBg).
        if (const uint8_t classes = scene.WeatherClasses(); (classes || scene.weatherBg) && (left > 0 || right < outW))
        {
            bool anyWeather = false;
            uint64_t weatherSig = 1469598103934665603ULL;
            // Extract the weather sprite/background pixels once for both sides instead of duplicating work.
            for (int y = 0; y < 192; y++)
            {
                uint32_t* row = &Weather[y * 256];
                if (!MergedWeatherRow(scene, top, y))
                {
                    std::fill(row, row + 256, 0u);
                    continue;
                }
                for (int x = 0; x < 256; x++)
                {
                    const int i = y * 256 + x;
                    const uint8_t lc = LayerClass(top.flags[i]);
                    const uint32_t px = (lc & classes) ? 0xFF000000u | (top.pixels[i] & 0xFFFFFF)
                        : (scene.weatherBg && lc == scene.weatherBg) ? 0xC0000000u | (top.pixels[i] & 0xFFFFFF) : 0u;
                    row[x] = px;
                    if (px)
                    {
                        anyWeather = true;
                        weatherSig = (weatherSig ^ ((uint64_t)i << 32 | px)) * 1099511628211ULL;
                    }
                }
            }
            if (anyWeather)
            {
                SDL_Texture* w = Make(WeatherTex[0], 256, 192);
                if (w)
                {
                    if (!WeatherTex[0].hasSig || WeatherTex[0].sig != weatherSig)
                    {
                        SDL_SetTextureBlendMode(w, SDL_BLENDMODE_BLEND);
                        SDL_SetTextureScaleMode(w, SDL_ScaleModeNearest);
                        SDL_UpdateTexture(w, nullptr, Weather, 256 * 4);
                        WeatherTex[0].sig = weatherSig;
                        WeatherTex[0].hasSig = true;
                    }
                    if (left > 0)
                    {
                        const SDL_FRect dst = { v.originX - 256 * v.unit, (float)y0, 256 * v.unit, (float)h };
                        SDL_RenderCopyF(R, w, nullptr, &dst);
                    }
                    if (right < outW)
                    {
                        const SDL_FRect dst = { v.originX + 256 * v.unit, (float)y0, 256 * v.unit, (float)h };
                        SDL_RenderCopyF(R, w, nullptr, &dst);
                    }
                }
            }
        }
        (void)outH;
    }

    // The 3D drawn now beside a 4:3 picture, over the bars there as over the picture.
    void DrawLiveOver(int outW, int outH, const MergedView& v, bool smooth, const WideImage& wide)
    {
        SDL_Texture* tex = Make(LiveTex, wide.w, wide.h);
        if (!tex || SDL_UpdateTexture(tex, nullptr, wide.pixels, wide.w * 4) != 0) return;
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(tex, smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
        const int k = wide.fadeMode == 2 ? 255 * (16 - wide.fade) / 16 : 255;
        SDL_SetTextureColorMod(tex, k, k, k);
        int x0, x1;
        MergedViewColumns(outW, outH, x0, x1);
        const SDL_Rect worldRect = { x0, 0, x1 - x0, outH };
        const int left = (int)v.originX, right = (int)(v.originX + 256 * v.unit);
        const SDL_Rect sides[2] = { { x0, 0, left - x0, outH }, { right, 0, x1 - right, outH } };
        for (const SDL_Rect& clip : sides)
        {
            if (clip.w <= 0) continue;
            SDL_RenderSetClipRect(R, &clip);
            SDL_RenderCopy(R, tex, nullptr, &worldRect);
        }
        SDL_RenderSetClipRect(R, nullptr);
    }

    // The bars beside a 4:3 picture on a wide view (MergedNarrowBars): a colour per row.
    void DrawNarrowBars(const Scene& scene, const ScreenImage& top, int outW, int outH, const MergedView& v, bool calm, bool held = false)
    {
        if (!top.pixels) return;
        uint32_t bars[2][192];
        MergedNarrowBars(top, bars[0], bars[1], calm);
        if (held) std::fill(&bars[0][0], &bars[0][0] + 2 * 192, 0u);
        if (calm) MergedNarrowBands(scene, top, bars[0], bars[1]);
        const int left = (int)v.originX, right = (int)(v.originX + 256 * v.unit);
        const float y0 = v.originY, h = 192 * v.unit;
        for (int side = 0; side < 2; side++)
        {
            SDL_Texture* t = Make(NarrowTex[side], 8, 192);
            if (!t) continue;
            SDL_SetTextureBlendMode(t, held ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
            SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest);
            uint64_t narrowSig = 1469598103934665603ULL ^ (held ? 1ull : 0ull);
            for (int y = 0; y < 192; y++)
            {
                std::fill(&NarrowBuf[y * 8], &NarrowBuf[y * 8] + 8, bars[side][y]);
                narrowSig = (narrowSig ^ bars[side][y]) * 1099511628211ULL;
            }
            if (!NarrowTex[side].hasSig || NarrowTex[side].sig != narrowSig)
            {
                SDL_UpdateTexture(t, nullptr, NarrowBuf, 8 * 4);
                NarrowTex[side].sig = narrowSig;
                NarrowTex[side].hasSig = true;
            }
            const SDL_Rect src = { 0, 0, 1, 192 };
            const SDL_FRect dst = side == 0 ? SDL_FRect { 0, y0, (float)left, h } : SDL_FRect { (float)right, y0, (float)(outW - right), h };
            if (dst.w > 0) SDL_RenderCopyF(R, t, &src, &dst);
        }
        (void)outH;
    }

    // The bars beside a battle: each row's outermost pixel that isn't black (EdgeFillColour),
    // darkening outwards (see Scene::edgeFill). The darkening is baked into a 16-pixel-wide texture per side.
    void DrawEdgeFill(const ScreenImage& top, int outW, const MergedView& v)
    {
        if (!top.pixels) return;
        const int left = (int)v.originX, right = (int)(v.originX + 256 * v.unit);
        if (left <= 0) return;
        const int y0 = (int)v.originY, h = (int)(192 * v.unit + 0.5f);
        for (int side = 0; side < 2; side++)
        {
            uint64_t fillSig = 1469598103934665603ULL;
            for (int y = 0; y < 192; y++)
            {
                const uint32_t c = EdgeFillColour(top, y, side);
                fillSig = (fillSig ^ c) * 1099511628211ULL;
                for (int x = 0; x < 16; x++)
                {
                    // Column 0 is the outer edge on the left side, the inner one on the right.
                    const int d = side ? x : 15 - x;
                    const uint32_t k = 256 - (256 - EdgeFillOuter) * d / 15;
                    Fill[y * 16 + x] = 0xFF000000 | ((((c >> 16) & 0xFF) * k >> 8) << 16) | ((((c >> 8) & 0xFF) * k >> 8) << 8) | ((c & 0xFF) * k >> 8);
                }
            }
            SDL_Texture* t = Make(FillTex[side], 16, 192);
            if (!t) continue;
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE);
            SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
            if (!FillTex[side].hasSig || FillTex[side].sig != fillSig)
            {
                SDL_UpdateTexture(t, nullptr, Fill, 16 * 4);
                FillTex[side].sig = fillSig;
                FillTex[side].hasSig = true;
            }
            const SDL_Rect dst = side == 0 ? SDL_Rect { 0, y0, left, h } : SDL_Rect { right, y0, outW - right, h };
            SDL_RenderCopy(R, t, nullptr, &dst);
        }
    }

    // After the screen: its own black outermost columns beside an edge fill take the bar's
    // colour (EdgeFillInset, as MergedCompose does), two columns a side, the rest left clear.
    void DrawEdgeCover(const ScreenImage& top, const MergedView& v)
    {
        const int left = (int)v.originX, right = (int)(v.originX + 256 * v.unit);
        if (left <= 0) return;
        const int y0 = (int)v.originY, h = (int)(192 * v.unit + 0.5f), w = (int)(2 * v.unit + 0.5f);
        for (int side = 0; side < 2; side++)
        {
            bool any = false;
            uint64_t coverSig = 1469598103934665603ULL;
            for (int y = 0; y < 192; y++)
            {
                const int inset = EdgeFillInset(top, y, side);
                const uint32_t c = EdgeFillColour(top, y, side) & 0xFFFFFF;
                for (int x = 0; x < 2; x++)
                {
                    // Column 0 is the screen's column 0 on the left side, its column 254 on the right.
                    const bool on = side ? x >= 2 - inset : x < inset;
                    const uint32_t px = on ? 0xFF000000 | c : 0;
                    Cover[y * 8 + x] = px;
                    coverSig = (coverSig ^ px) * 1099511628211ULL;
                    any |= on;
                }
            }
            if (!any) continue;
            SDL_Texture* t = Make(CoverTex[side], 8, 192);
            if (!t) continue;
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest);
            if (!CoverTex[side].hasSig || CoverTex[side].sig != coverSig)
            {
                SDL_UpdateTexture(t, nullptr, Cover, 8 * 4);
                CoverTex[side].sig = coverSig;
                CoverTex[side].hasSig = true;
            }
            const SDL_Rect src = { 0, 0, 2, 192 };
            const SDL_Rect dst = side == 0 ? SDL_Rect { left, y0, w, h } : SDL_Rect { right - w, y0, w, h };
            SDL_RenderCopy(R, t, &src, &dst);
        }
    }

    // A text box widened to the view (Scene::wideBox), over the screen: its rows as WideBoxPixel
    // gives them, one texture from `shift` columns left of the screen to as far right of it.
    void DrawWideBox(const ScreenImage& top, const MergedView& v, int y0, int y1, bool smooth)
    {
        const int shift = WideBoxShift(v.originX, v.unit);
        if (shift <= 0 || y0 < 0 || y1 >= 192 || y1 < y0) return;
        const int w = 256 + 2 * shift, h = y1 - y0 + 1;
        BoxBuf.resize((size_t)w * h);
        uint64_t boxSig = 1469598103934665603ULL ^ ((uint64_t)w << 32 | (uint32_t)h);
        for (int y = 0; y < h; y++)
        {
            const WideBoxRow f = WideBoxFill(top, y0 + y);
            for (int x = 0; x < w; x++)
            {
                const uint32_t px = 0xFF000000 | WideBoxPixel(top, y0 + y, x - shift, shift, f);
                BoxBuf[(size_t)y * w + x] = px;
                boxSig = (boxSig ^ px) * 1099511628211ULL;
            }
        }
        SDL_Texture* t = Make(BoxTex, w, h);
        if (!t) return;
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE);
        SDL_SetTextureScaleMode(t, smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
        if (!BoxTex.hasSig || BoxTex.sig != boxSig)
        {
            SDL_UpdateTexture(t, nullptr, BoxBuf.data(), w * 4);
            BoxTex.sig = boxSig;
            BoxTex.hasSig = true;
        }
        const SDL_Rect dst = { (int)(v.originX - shift * v.unit), (int)(v.originY + y0 * v.unit),
                               (int)(w * v.unit + 0.5f), (int)(h * v.unit + 0.5f) };
        SDL_RenderCopy(R, t, nullptr, &dst);
    }

public:
    // Time spent handing the widescreen picture to the renderer (for the frontend's timing line).
    double WideUploadMs = 0;
    unsigned WideUploads = 0;
    // (For SSR_EMU_PROF: the pieces' signatures, the piece under the world, the other pieces
    // that were uploaded, and how many were.)
    double SignatureMs = 0, UnderWorldMs = 0, UploadMs = 0;
    unsigned Uploads = 0;

private:
    SDL_Renderer* R;
    SDL_BlendMode Premultiplied;
    std::vector<Tex> Slots;
    std::vector<Tex> Sharp; // (each slot's piece blown up for MergedSharp)
    std::vector<Tex> Crisp;          // (its 2D background layers, drawn again over Sharp with whole pixels: #183)
    std::vector<uint8_t> CrispAny;   // (whether Crisp[slot] has any pixel to draw)
    std::vector<uint32_t> CrispBuf;
    std::vector<bool> CachedPremul; // (each slot's last blend mode, for a texture not uploaded again)
    Tex WideTex, LiveTex, EdgeTex[2], EdgeInTex[2], FillTex[2], CoverTex[2], NarrowTex[2], WeatherTex[2];
    Tex BackdropWingTex[2];
    std::vector<uint32_t> BackdropWing;
    std::vector<uint8_t> BackdropCoverage;
    uint32_t Fill[16 * 192];
    uint32_t Cover[8 * 192];
    Tex BoxTex;
    std::vector<uint32_t> BoxBuf;
    std::vector<SDL_Rect> Spans;
    std::vector<uint32_t> Buf, WideFilled, WideOver;
    uint32_t Edge[16 * 192];
    uint32_t EdgeIn[8 * 192]; // the screen's own outermost column, where a row is continued from the next one in
    uint32_t NarrowBuf[8 * 192]; // 32-byte stride aligned buffer for side bars
    uint32_t Weather[256 * 192];
    SDL_BlendMode EdgeMode = SDL_BLENDMODE_INVALID;
    bool EdgeCustomFailed = false;
};
