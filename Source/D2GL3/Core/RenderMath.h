// Renderer-independent maths for the accelerated video backends: the perspective projection
// and the light colour tables. No D3D, Glide or GL types, no game globals, so any backend can
// use it and it can be tested on its own.
//
// This is the one copy of logic that d3dPerspective.cpp / glPerspective.cpp / oglPerspective.cpp
// and d3dVertex.cpp / glVertex.cpp / oglVertex.cpp each carry. The formulas are those of the
// 1.14d renderers (d3dPerspective.cpp of the Direct3D renderer, since removed from the tree, was the reference) and must stay
// bit-for-bit the same, because tile and sprite positions are derived from them.
#pragma once

#include <stdint.h>

namespace D2GL3::Core {

// ---- Perspective -------------------------------------------------------------------------

constexpr int kPerspectiveTableSize = 0x2000;
constexpr int kDefaultSpriteScale = 0x100;

struct PerspectiveState {
    int32_t nOriginX;      // view origin, 16.16 world units (D2GFX_SetPerspectiveScale)
    int32_t nOriginY;
    int32_t nWindowWidth;  // output size in game pixels
    int32_t nWindowHeight;
    int32_t nSpriteScale;  // apparent vertical scale of the last PerspectiveScalePosition; 0x100 = none
    int32_t aZDivision[kPerspectiveTableSize];
};

// Fills the Z-division table: 0x2ee000 / (clamp(z, -2999, 2999) - 3000) for z = -0x1000 .. 0xFFF,
// and resets the sprite scale. Does not touch origin or window size.
void PerspectiveInit(PerspectiveState* pState);

void PerspectiveSetOrigin(PerspectiveState* pState, int32_t nOriginX, int32_t nOriginY);
void PerspectiveSetWindow(PerspectiveState* pState, int32_t nWidth, int32_t nHeight);
void PerspectiveSetDefaultScale(PerspectiveState* pState);

// Projects a world position (16.16) at height nBias (wall / roof Z) to screen pixels.
void PerspectiveAdjustPosition(const PerspectiveState* pState, int32_t nPosX, int32_t nPosY,
                               int32_t nBias, int32_t* pScreenX, int32_t* pScreenY);

// Projects a unit anchor and sets pState->nSpriteScale. bOrder picks the factor for ordered
// (ground) objects, 0x4cc, over the one for upright units, 0x466. nAngle is unused by the
// original and kept for call compatibility.
void PerspectiveScalePosition(PerspectiveState* pState, int32_t nPosX, int32_t nPosY, int32_t nAngle,
                              int32_t* pScreenX, int32_t* pScreenY, bool bOrder);

// ---- Light -------------------------------------------------------------------------------

// 256x256 table of (row * col) / 255: multiplies an 8-bit light by an 8-bit colour.
struct LightTable {
    uint8_t aMul[256 * 256];
};

void LightTableInit(LightTable* pTable);

// Packed light as the client hands it over: intensity | R << 8 | G << 16 | B << 24.
// Returns a diffuse vertex colour 0xAARRGGBB (alpha = byAlpha), each channel the colour
// multiplied by the intensity.
uint32_t LightPackSprite(const LightTable* pTable, uint32_t dwPackedLight, uint8_t byAlpha);

// Shadows use the global light colour instead of a per-sprite one.
uint32_t LightPackShadow(const LightTable* pTable, uint8_t nIntensity, uint8_t byGlobalR,
                         uint8_t byGlobalG, uint8_t byGlobalB, uint8_t byAlpha);

} // namespace D2GL3::Core
