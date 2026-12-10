// Renderer-independent sprite geometry: texture size classes, draw modes, the sprite, shadow,
// ground-plane and cropped quads. Produces vertices only; a backend uploads the texture and
// draws them. No D3D, Glide or GL types.
//
// Ported from the 1.14d Direct3D renderer's d3dSprite.cpp (since removed from the tree). Sprites are 8-bit frames that
// a backend puts in a power-of-two texture (32, 128 or 256 square) at the top left; the
// SpriteInfo UVs cover the whole texture and the quad is clipped/cropped by changing them.
#pragma once

#include <stdint.h>
#include "Source/D2GL3/Core/RenderGeometry.h"

namespace D2GL3::Core {

struct SpriteInfo {
    int32_t nWidth, nHeight;      // frame size in pixels
    int32_t nOffsetX, nOffsetY;   // frame origin; nOffsetY is the bottom edge, so a quad starts at nOffsetY - nTexHeight
    int32_t nTexWidth, nTexHeight;
    float fU0, fV0, fU1, fV1;
};

// Size class of the texture a frame needs: 3 = 32x32, 2 = 128x128, 1 = 256x256, 0 = does not
// fit (frames wider or taller than 256 are not drawn by the original renderers).
int SpriteSizeClass(int32_t nWidth, int32_t nHeight);

// Sets nTexWidth/nTexHeight to the class size and the UVs to the whole texture. Returns false
// when the frame does not fit any class.
bool SpriteCalcTexture(SpriteInfo* pInfo);

// True when the frame at (nPosX, nPosY) lies wholly outside the window.
bool SpriteIsOffscreen(const SpriteInfo& rInfo, int32_t nPosX, int32_t nPosY, int32_t nWindowWidth,
                       int32_t nWindowHeight);

// ---- Draw modes --------------------------------------------------------------------------

enum BlendMode : uint8_t {
    kBlendOpaque = 1,    // colour keyed: palette index 0 is transparent
    kBlendAdditive = 2,  // ONE, ONE
    kBlendMultiply = 3,  // ZERO, SRCCOLOR
    kBlendAlpha = 4,     // SRCALPHA, INVSRCALPHA
};

struct DrawModeInfo {
    BlendMode eBlend;
    uint8_t byAlpha;
};

// The game's draw mode 0-7: 0/1/2 = 25/50/75 % alpha, 3 additive, 4 multiply, 5 and 7 opaque,
// anything else full-alpha blend.
DrawModeInfo SpriteDrawMode(int nDrawMode);

// ---- Quads -------------------------------------------------------------------------------

constexpr int32_t kNoSpriteScale = 0x100;

// Upright sprite: a quad at (nPosX + offset, nPosY + offset - texHeight). When bPerspective is
// set and the scale from PerspectiveScalePosition is not 0x100, offset and size are scaled
// by nSpriteScale / 256. All four vertices get dwDiffuse. Triangle fan 0-1-2-3.
void SpriteQuadBuild(const SpriteInfo& rInfo, int32_t nPosX, int32_t nPosY, int32_t nSpriteScale,
                     bool bPerspective, uint32_t dwDiffuse, Vertex pOut[4]);

// Sprite shadow: the frame squashed to half height and sheared right, diffuse = alpha << 24.
void ShadowSpriteQuadBuild(SpriteInfo info, int32_t nPosX, int32_t nPosY, int32_t nSpriteScale,
                           bool bPerspective, uint8_t byAlpha, Vertex pOut[4]);

// Sprite lying on the ground plane (ordered objects): the four corners go through the
// perspective projection. nScreenMode shifts x by a quarter window for the left (1) or right (2)
// panel. Returns false when no corner is on screen. dwDiffuse goes to all vertices.
bool PerspectiveSpriteBuild(const PerspectiveState* pPerspective, SpriteInfo info, int32_t nPosX,
                            int32_t nPosY, int32_t nScreenMode, uint32_t dwDiffuse, Vertex pOut[4]);

// Draws only nDrawLines rows of the frame, skipping nSkipLines from the top. Adjusts the info
// (UVs and texture height) and nPosY for SpriteQuadBuild.
void SpriteCropVertical(SpriteInfo* pInfo, int32_t* pPosY, int32_t nSkipLines, int32_t nDrawLines);

// Crop rectangle for a clipped draw.
struct CropRect {
    int32_t nLeft, nRight, nTop, nBottom;
};

// Clips a frame to a rectangle and the window and adjusts info and position for
// SpriteQuadBuild. Returns false when nothing is left to draw.
bool SpriteClipToRect(SpriteInfo* pInfo, int32_t* pPosX, int32_t* pPosY, const CropRect& rCrop,
                      int32_t nWindowWidth, int32_t nWindowHeight);

} // namespace D2GL3::Core
