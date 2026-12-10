// Renderer-independent geometry for tiles: the wall corner table, the wall strip builder, the
// orthographic wall quad and the floor mesh. Produces vertices and index lists only; a backend
// uploads them and draws. No D3D, Glide or GL types.
//
// Ported from the 1.14d Direct3D renderer (d3dWall.cpp, since removed from the tree), which the Glide and OpenGL
// renderers each carry their own copy of. Vertex colours are 0xAARRGGBB.
#pragma once

#include <stdint.h>
#include "Source/D2GL3/Core/RenderMath.h"

namespace D2GL3::Core {

struct Vertex {
    float fX, fY;
    float fU, fV;
    uint32_t dwDiffuse;
};

// A rectangle in game pixels a tile must touch to be drawn.
struct ClipRect {
    int32_t nLeft, nTop, nRight, nBottom;
    int32_t nXOffset;  // added to every perspective x (the view is shifted when a panel is open)
};

// nPanels: 0 full view, 1 left panel open, 2 right panel open (the screen-shift state).
// Orthographic tile clip: 32 px of margin left and below, 47 px for the bottom panel.
// nUiWidth is the width of the HUD canvas whose halves the panels cover (0: the window's; a larger screen than the
// 800x600 canvas has the panels on its sides). bFullHeight draws the world to the bottom of the window, behind the bar.
ClipRect OrthoClipRect(int32_t nWindowWidth, int32_t nWindowHeight, int32_t nPanels, int32_t nUiWidth = 0, bool bFullHeight = false, bool bNoSideClip = false);
// Perspective clip, with the half-width view shift in nXOffset.
ClipRect PerspectiveClipRect(int32_t nWindowWidth, int32_t nWindowHeight, int32_t nPanels, int32_t nUiWidth = 0, bool bFullHeight = false, bool bNoSideClip = false);

// ---- Walls -------------------------------------------------------------------------------

constexpr int kWallDirections = 10;
constexpr int kWallCorners = 6;   // a wall tile has up to 5 subtile columns, so 6 edges
constexpr int kWallStripVertexCount = 15;  // 3 columns x 5 rows
constexpr int kWallStripIndexCount = 22;

struct WallCorner {
    int32_t nX, nY;  // in tiles, shifted left by 16 by the user (16.16 world units)
    int32_t nZ;      // height, not shifted
};

extern const WallCorner kWallCornerTable[kWallDirections][kWallCorners];
extern const uint16_t kWallStripIndices[kWallStripIndexCount];  // triangle strip

// The strip's texture coordinates are fixed: 3 columns x 5 rows, inset by half a texel of the
// 32x32 subtile texture so neighbours do not bleed.
float WallStripU(int nColumn);
float WallStripV(int nRow);

// Orthographic subtile quad: a 32x32 square whose bottom-left is (nX, nBottom), as a triangle
// fan (0,0)-(0,1)-(1,1)-(1,0). Left vertices take lightLeft, right ones lightRight.
void WallQuadBuild(const LightTable* pLight, int32_t nX, int32_t nBottom, uint32_t dwLightLeft,
                   uint32_t dwLightRight, uint8_t byAlpha, Vertex pOut[4]);

// Perspective subtile strip for column nColumn (0-4) of a wall of direction nDirection (0-9).
// nTileX / nTileY are the tile position shifted left by 13, nHeight the subtile's y offset.
// Returns false when the direction or column is out of range, or when none of the four outer
// corners is inside the clip rect (nothing to draw). Otherwise fills 15 vertices, drawn with
// kWallStripIndices.
bool WallStripBuild(const PerspectiveState* pPerspective, const LightTable* pLight,
                    const ClipRect& rClip, int nDirection, int nColumn, int32_t nTileX, int32_t nTileY,
                    int32_t nHeight, uint32_t dwLightLeft, uint32_t dwLightRight, uint8_t byAlpha,
                    Vertex pOut[kWallStripVertexCount]);

// ---- Floors ------------------------------------------------------------------------------

constexpr int kFloorGrid = 6;
constexpr int kFloorVertexCount = 36;
constexpr int kFloorStripIndexCount = 65;  // 5 strips of 12, each followed by a repeat of its last

// One point of the floor tile's light grid. Same layout as the client's D2GfxLightExStrc:
// a packed light (intensity | R<<8 | G<<16 | B<<24) and the point's screen position.
struct FloorLightPoint {
    uint32_t dwLight;
    int32_t nX, nY;
};
static_assert(sizeof(FloorLightPoint) == 12, "FloorLightPoint must match D2GfxLightExStrc");

extern const uint16_t kFloorLowQualityIndices[4];  // corners 0, 5, 35, 30, a triangle fan

// The 36 texture coordinates of the mesh for a floor texture of nTexWidth x nTexHeight. The tile
// is a 160x80 diamond; rows and columns shear it (u moves with col-row, v with col+row), and the
// border points are pulled one texel in.
void FloorBuildUV(int nTexWidth, int nTexHeight, float pU[kFloorVertexCount], float pV[kFloorVertexCount]);

// 5 triangle strips of the 6x6 mesh, joined by degenerate triangles.
void FloorBuildStripIndices(uint16_t pOut[kFloorStripIndexCount]);

// Vertices of one floor tile. In low quality only the four corners (kFloorLowQualityIndices) are
// filled; otherwise all 36. pU and pV come from FloorBuildUV.
void FloorBuildVertices(const LightTable* pLight, const FloorLightPoint pPoints[kFloorVertexCount],
                        const float* pU, const float* pV, uint8_t byAlpha, bool bLowQuality,
                        Vertex pOut[kFloorVertexCount]);

// ---- Shadow tiles ------------------------------------------------------------------------
// A shadow tile reuses the floor subtile textures; every vertex gets one colour, built by
// the caller with LightPackShadow (global light colour, alpha 0xff or 0xc0 when blended).

// Orthographic: one 32x32 quad for the subtile at (nOffsetX, nOffsetY) of the tile at
// (nTilePosX, nTilePosY). Returns false when it is outside the clip rect.
bool ShadowSubtileQuadBuild(const ClipRect& rClip, int32_t nTilePosX, int32_t nTilePosY, int32_t nOffsetX,
                            int32_t nOffsetY, uint32_t dwDiffuse, Vertex pOut[4]);

// Perspective: the subtile as a 3x5 strip on the ground plane (drawn with kWallStripIndices).
// Returns false when none of the four outer corners is inside the clip rect.
bool ShadowStripBuild(const PerspectiveState* pPerspective, const ClipRect& rClip, int32_t nTilePosX,
                      int32_t nTilePosY, int32_t nOffsetX, int32_t nOffsetY, uint32_t dwDiffuse,
                      Vertex pOut[kWallStripVertexCount]);

} // namespace D2GL3::Core
