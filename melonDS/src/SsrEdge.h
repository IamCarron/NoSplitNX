#ifndef SSR_EDGE_H
#define SSR_EDGE_H

namespace melonDS
{
// EdgeFlat bit 2: this backdrop is visible because an enabled 3D sample had no alpha.
inline constexpr unsigned SsrEdge3DGap = 4;
inline constexpr unsigned SsrEdgeSeeThrough = 8; // (see-through 3D over a blended bitmap background, PR #281)
}

#endif
