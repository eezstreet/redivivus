// Floor, wall and shadow tiles for the OpenGL 3.3 renderer (ports of d3dWall.cpp / d3dBlocks.cpp).
//
// Tiles are cached as palette indices, like sprites: a floor tile is one 256x128 layer of a GL_R8
// texture array, a wall/shadow subtile one 32x32 layer of another. The client keeps the cache slot
// in the tile (D2TileLibraryEntryStrc::nTextureCacheIndex) and subtile (D2GroundSubTileStrc::
// nTextureCacheIndex), 1-based, 0 = none; a slot is only trusted when the node still names that
// owner, since tiles can be freed and reused without us hearing about it.
#include "Source/D2GL3/Src/GlState.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include <string.h>

#include "Source/D2GL3/Core/RenderGeometry.h"
#include "Source/D2CMP/D2CMP.h"
#include "Source/D2CMP/Src/SubTile.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Client/Game/Draw.h"
#include "Source/D2Client/D2GfxSettingsStrc.h"
#include "Source/D2gfx/D2gfx.public.h"

using namespace D2GL3::Core;
namespace gl = D2GL3::gl;

namespace D2GL3 {
namespace {

constexpr float kSelStride = 8192.0f;
constexpr int kFloorW = 256, kFloorH = 128;

struct Pool {
    GLuint nTexture = 0;
    int nLayers = 0;
    const void** aOwners = nullptr;  // nLayers entries
    int* aFree = nullptr;            // a stack of free layers
    int nFree = 0;
    int nHand = 0;
};
Pool gFloor;    // selector class 4
Pool gSubtile;  // selector class 5

bool PoolInit(Pool& r, int nUnit, int nW, int nH, int nWanted) {
    GLint nMax = 0;
    gl::GetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &nMax);
    r.nLayers = nWanted < nMax ? nWanted : nMax;
    if (r.nLayers < 16) {
        return false;
    }
    r.aOwners = (const void**)GlAlloc(sizeof(void*) * r.nLayers);
    r.aFree = (int*)GlAlloc(sizeof(int) * r.nLayers);
    r.nFree = 0;
    for (int n = r.nLayers - 1; n >= 0; n--) {
        r.aFree[r.nFree++] = n;
    }
    r.nHand = 0;
    gl::GenTextures(1, &r.nTexture);
    gl::ActiveTexture(GL_TEXTURE0 + nUnit);
    gl::BindTexture(GL_TEXTURE_2D_ARRAY, r.nTexture);
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl::TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8, nW, nH, r.nLayers, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
    gl::TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return true;
}

void PoolFree(Pool& r) {
    if (r.nTexture) {
        gl::DeleteTextures(1, &r.nTexture);
    }
    GlFree(r.aOwners);
    GlFree(r.aFree);
    r = Pool();
}

// A layer for a new owner, evicting one when none is free (flushing first: batched quads may
// still sample the old contents).
int PoolAlloc(State* p, Pool& r) {
    if (r.nFree > 0) {
        const int n = r.aFree[--r.nFree];
        return n;
    }
    Flush(p);
    const int n = r.nHand;
    r.nHand = (r.nHand + 1) % r.nLayers;
    r.aOwners[n] = nullptr;
    return n;
}

// The sprite cache frees a tile: release its layers.
void __fastcall TileFreeCallback(void* pEntry) {
    State* p = GetState();
    D2TileLibraryEntryStrc* pTile = (D2TileLibraryEntryStrc*)pEntry;
    if (!p || !p->bContext || !pTile) {
        return;
    }
    Flush(p);  // the layers about to be freed may be referenced by batched quads
    if (pTile->nTextureCacheIndex > 0 && pTile->nTextureCacheIndex <= gFloor.nLayers &&
        gFloor.aOwners[pTile->nTextureCacheIndex - 1] == pTile) {
        gFloor.aOwners[pTile->nTextureCacheIndex - 1] = nullptr;
        gFloor.aFree[gFloor.nFree++] = pTile->nTextureCacheIndex - 1;
    }
    pTile->nTextureCacheIndex = 0;
    if (!pTile->pSubTiles) {
        return;
    }
    for (int i = 0; i < pTile->nSubTiles; i++) {
        D2GroundSubTileStrc* pSub = &pTile->pSubTiles[i];
        const int nIdx = pSub->nTextureCacheIndex;
        if (nIdx > 0 && nIdx <= gSubtile.nLayers && gSubtile.aOwners[nIdx - 1] == pSub) {
            gSubtile.aOwners[nIdx - 1] = nullptr;
            gSubtile.aFree[gSubtile.nFree++] = nIdx - 1;
        }
        pSub->nTextureCacheIndex = 0;
    }
}

// ---- Decoding ----------------------------------------------------------------------------

uint8_t gSubtilePixels[32 * 32];
uint8_t gFloorPixels[kFloorW * kFloorH];

void DecodeSubtile(const uint8_t* pSrc, uint8_t* pDest) {
    int nRowsLeft = 32;
    uint8_t* pRow = pDest;
    uint8_t* pPixel = pDest;
    memset(pDest, 0, 32 * 32);
    do {
        const uint8_t nSkip = *pSrc++;
        uint8_t nCount = *pSrc++;
        if (!nSkip && !nCount) {
            --nRowsLeft;
            pRow += 32;
            pPixel = pRow;
        } else {
            pPixel += nSkip;
            while (nCount--) {
                *pPixel++ = *pSrc++;
            }
        }
    } while (nRowsLeft);
}

void DecodeFloor(const D2TileLibraryEntryStrc* pTile, uint8_t* pDst, int nPitch) {
    memset(pDst, 0, kFloorW * kFloorH);
    for (int i = 0; i < pTile->nSubTiles; ++i) {
        const D2GroundSubTileStrc* pSub = &pTile->pSubTiles[i];
        if (!(pSub->wFormat & 1)) {
            continue;
        }
        uint8_t* pDest = pDst + pSub->nOffsetY * nPitch + pSub->nOffsetX;
        const uint8_t* pData = pSub->pPixelData;
        if (pSub->wFormat & 4) {
            int nRowsLeft = 15;
            uint8_t* pRow = pDest;
            uint8_t* pPixel = pDest;
            do {
                const uint8_t nSkip = *pData++;
                uint8_t nCount = *pData++;
                if (!nSkip && !nCount) {
                    pRow += nPitch;
                    --nRowsLeft;
                    pPixel = pRow;
                } else {
                    pPixel += nSkip;
                    while (nCount) {
                        --nCount;
                        *pPixel++ = *pData++;
                    }
                }
            } while (nRowsLeft);
        } else {
            int nRowWidth = 4;
            uint8_t* pRow = pDest + 14;
            for (int nRow = 0; nRow < 15; nRow++) {
                memcpy(pRow, pData, nRowWidth);
                pData += nRowWidth;
                if (nRow < 7) {
                    pRow += nPitch - 2;
                    nRowWidth += 4;
                } else {
                    pRow += nPitch + 2;
                    nRowWidth -= 4;
                }
            }
        }
    }
}

// Makes a floor tile resident; returns its selector or -1.
float AcquireFloor(State* p, D2TileLibraryEntryStrc* pTile) {
    if (!D2CMP::SRC::SpriteCache::SPRITECACHE_AllocEntry(pTile, 1, 0) || gFloor.nLayers == 0) {
        return -1.0f;
    }
    int nIdx = pTile->nTextureCacheIndex;
    if (nIdx > 0 && nIdx <= gFloor.nLayers && gFloor.aOwners[nIdx - 1] == pTile) {
        return 4.0f * kSelStride + (float)(nIdx - 1);
    }
    const int nLayer = PoolAlloc(p, gFloor);
    gFloor.aOwners[nLayer] = pTile;
    pTile->nTextureCacheIndex = (short)(nLayer + 1);
    DecodeFloor(pTile, gFloorPixels, kFloorW);
    gl::ActiveTexture(GL_TEXTURE0 + 4);
    gl::BindTexture(GL_TEXTURE_2D_ARRAY, gFloor.nTexture);
    gl::TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, nLayer, kFloorW, kFloorH, 1, GL_RED, GL_UNSIGNED_BYTE, gFloorPixels);
    return 4.0f * kSelStride + (float)nLayer;
}

float AcquireSubtile(State* p, D2GroundSubTileStrc* pSub) {
    if (gSubtile.nLayers == 0) {
        return -1.0f;
    }
    int nIdx = pSub->nTextureCacheIndex;
    if (nIdx > 0 && nIdx <= gSubtile.nLayers && gSubtile.aOwners[nIdx - 1] == pSub) {
        return 5.0f * kSelStride + (float)(nIdx - 1);
    }
    const int nLayer = PoolAlloc(p, gSubtile);
    gSubtile.aOwners[nLayer] = pSub;
    pSub->nTextureCacheIndex = (short)(nLayer + 1);
    DecodeSubtile(pSub->pPixelData, gSubtilePixels);
    gl::ActiveTexture(GL_TEXTURE0 + 5);
    gl::BindTexture(GL_TEXTURE_2D_ARRAY, gSubtile.nTexture);
    gl::TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, nLayer, 32, 32, 1, GL_RED, GL_UNSIGNED_BYTE, gSubtilePixels);
    return 5.0f * kSelStride + (float)nLayer;
}

// ---- Emitting ----------------------------------------------------------------------------

// A triangle strip as a triangle list, skipping the degenerate joins.
void EmitStrip(State* p, BlendMode eBlend, const Vertex* pVerts, const uint16_t* pIdx, int nIdx, float fSel) {
    for (int i = 0; i + 2 < nIdx; i++) {
        const uint16_t a = pIdx[i], b = pIdx[i + 1], c = pIdx[i + 2];
        if (a == b || b == c || a == c) {
            continue;
        }
        GlVertex* v = Reserve(p, GL_TRIANGLES, eBlend, 3);
        const uint16_t t[3] = { a, b, c };
        for (int k = 0; k < 3; k++) {
            const Vertex& s = pVerts[t[k]];
            v[k] = { s.fX, s.fY, s.fU, s.fV, s.dwDiffuse, fSel };
        }
    }
}

bool IsPerspective() {
    return pD2GFXRenderedDataStrc && pD2GFXRenderedDataStrc->bPerspectiveCapable &&
           pD2GFXRenderedDataStrc->bPerspectiveEnabled;
}

ClipRect ClipFor(int nPanels) {
    // A screen larger than the 800x600 HUD canvas: the panels are the canvas' halves, at the sides, and the world
    // goes to the bottom of the window.
    const bool bLarge = RENDERER_nWindowWidth > 800 || RENDERER_nWindowHeight > 600;
    // A panel is half the UI width wide: the 640 layout's on a screen wider than 800 (the panels are flush with its edges).
    const int nUiWidth = RENDERER_nWindowWidth > 800 ? 640 : RENDERER_nWindowWidth;
    // On a screen wider than the canvas the panels do not cover the world's whole height (they are anchored to the bottom),
    // so the world is drawn under them rather than clipped to the space they leave.
    const bool bWide = RENDERER_nWindowWidth > 800;
    return IsPerspective() ? PerspectiveClipRect(RENDERER_nWindowWidth, RENDERER_nWindowHeight, nPanels, nUiWidth, bLarge, bWide)
                           : OrthoClipRect(RENDERER_nWindowWidth, RENDERER_nWindowHeight, nPanels, nUiWidth, bLarge, bWide);
}

BOOL DrawWallCommon(D2TileLibraryEntryStrc* pTile, int nPosX, int nPosY, D2GfxLightStrc* pLight, int nPanels,
                    uint8_t nAlpha) {
    State* p = GetState();
    if (!D2CMP::SRC::SpriteCache::SPRITECACHE_AllocEntry(pTile, 1, 0)) {
        return 0;
    }
    const BlendMode eBlend = nAlpha != 0xff ? kBlendAlpha : kBlendOpaque;
    const ClipRect clip = ClipFor(nPanels);
    const uint32_t* pLights = (const uint32_t*)pLight;
    BOOL bDrawn = 0;

    if (IsPerspective()) {
        for (int i = 0; i < pTile->nSubTiles; ++i) {
            D2GroundSubTileStrc* pSub = &pTile->pSubTiles[i];
            const int nCol = pSub->nOffsetX >> 5;
            if (nCol < 0 || nCol > 4) {
                continue;
            }
            Vertex v[kWallStripVertexCount];
            if (!WallStripBuild(&p->persp, &p->lightTable, clip, pTile->nDirection, nCol, nPosX << 13, nPosY << 13,
                                pSub->nOffsetY, pLights[nCol], pLights[nCol + 1], nAlpha, v)) {
                continue;
            }
            const float fSel = AcquireSubtile(p, pSub);
            if (fSel < 0.0f) {
                continue;
            }
            EmitStrip(p, eBlend, v, kWallStripIndices, kWallStripIndexCount, fSel);
            bDrawn = 1;
        }
        return bDrawn;
    }

    nPosY += 32;
    for (int i = 0; i < pTile->nSubTiles; ++i) {
        D2GroundSubTileStrc* pSub = &pTile->pSubTiles[i];
        const int nX = nPosX + pSub->nOffsetX;
        const int nY = nPosY + pSub->nOffsetY;
        if (!(nX >= clip.nLeft && nX < clip.nRight && nY >= clip.nTop && nY < clip.nBottom)) {
            continue;
        }
        const int nCol = pSub->nOffsetX >> 5;
        const float fSel = AcquireSubtile(p, pSub);
        if (fSel < 0.0f) {
            continue;
        }
        Vertex q[4];
        WallQuadBuild(&p->lightTable, nX, nY, pLights[nCol], pLights[nCol + 1], nAlpha, q);
        EmitQuad(p, eBlend, q, fSel);
        bDrawn = 1;
    }
    return bDrawn;
}

}  // namespace

bool TilesInit(State*) {
    if (!PoolInit(gFloor, 4, kFloorW, kFloorH, 384) || !PoolInit(gSubtile, 5, 32, 32, 4096)) {
        LogGl("OpenGL renderer: could not allocate tile textures (%s)", "texture arrays");
        return false;
    }
    D2CMP::SRC::CelCmp::GFX_SetSpriteCacheFreeCallback((pfnLruFreeEntry)&TileFreeCallback);
    return true;
}

void TilesShutdown() {
    D2CMP::SRC::CelCmp::GFX_SetSpriteCacheFreeCallback(nullptr);
    PoolFree(gFloor);
    PoolFree(gSubtile);
}

void TilesBind() {
    gl::ActiveTexture(GL_TEXTURE0 + 4);
    gl::BindTexture(GL_TEXTURE_2D_ARRAY, gFloor.nTexture);
    gl::ActiveTexture(GL_TEXTURE0 + 5);
    gl::BindTexture(GL_TEXTURE_2D_ARRAY, gSubtile.nTexture);
}

void __fastcall DrawGroundTile(D2TileLibraryEntryStrc* pTile, D2GfxLightExStrc* pLight, int, int, int, int,
                               BYTE nAlpha, int, void*) {
    State* p = GetState();
    const float fSel = AcquireFloor(p, pTile);
    if (fSel < 0.0f) {
        return;
    }
    static float aU[kFloorVertexCount], aV[kFloorVertexCount];
    static uint16_t aIdx[kFloorStripIndexCount];
    static bool bBuilt = false;
    if (!bBuilt) {
        FloorBuildUV(kFloorW, kFloorH, aU, aV);
        FloorBuildStripIndices(aIdx);
        bBuilt = true;
    }
    const bool bLow = pD2GFXRenderedDataStrc && pD2GFXRenderedDataStrc->bLowQuality;
    const BlendMode eBlend = nAlpha != 0xff ? kBlendAlpha : kBlendOpaque;
    Vertex v[kFloorVertexCount];
    FloorBuildVertices(&p->lightTable, (const FloorLightPoint*)pLight, aU, aV, nAlpha, bLow, v);
    if (bLow) {
        const Vertex q[4] = { v[kFloorLowQualityIndices[0]], v[kFloorLowQualityIndices[1]],
                              v[kFloorLowQualityIndices[2]], v[kFloorLowQualityIndices[3]] };
        EmitQuad(p, eBlend, q, fSel);
    } else {
        EmitStrip(p, eBlend, v, aIdx, kFloorStripIndexCount, fSel);
    }
}

BOOL __fastcall DrawWallTile(D2TileLibraryEntryStrc* pTile, int nPosX, int nPosY, D2GfxLightStrc* pLight, int nPanels) {
    return DrawWallCommon(pTile, nPosX, nPosY, pLight, nPanels, 0xff);
}

BOOL __fastcall DrawTransWallTile(D2TileLibraryEntryStrc* pTile, int nPosX, int nPosY, D2GfxLightStrc* pLight,
                                  int nPanels, BYTE nAlpha) {
    return DrawWallCommon(pTile, nPosX, nPosY, pLight, nPanels, nAlpha);
}

BOOL __fastcall DrawShadowTile(D2TileLibraryEntryStrc* pTile, int nPosX, int nPosY, int nDrawMode, int nPanels) {
    State* p = GetState();
    if (!D2CMP::SRC::SpriteCache::SPRITECACHE_AllocEntry(pTile, 1, 0)) {
        return 0;
    }
    const bool bBlended = pD2GFXRenderedDataStrc && pD2GFXRenderedDataStrc->bBlendedShadows;
    const uint8_t nAlpha = bBlended ? 0xc0 : 0xff;
    const BlendMode eBlend = bBlended ? kBlendAlpha : kBlendOpaque;
    const uint32_t dwDiffuse = LightPackShadow(&p->lightTable, (uint8_t)nDrawMode, (uint8_t)p->nGlobalLight[0],
                                               (uint8_t)p->nGlobalLight[1], (uint8_t)p->nGlobalLight[2], nAlpha);
    const ClipRect clip = ClipFor(nPanels);
    BOOL bDrawn = 0;
    for (int i = 0; i < pTile->nSubTiles; ++i) {
        D2GroundSubTileStrc* pSub = &pTile->pSubTiles[i];
        Vertex v[kWallStripVertexCount];
        if (IsPerspective()) {
            if (!ShadowStripBuild(&p->persp, clip, nPosX, nPosY, pSub->nOffsetX, pSub->nOffsetY, dwDiffuse, v)) {
                continue;
            }
            const float fSel = AcquireSubtile(p, pSub);
            if (fSel >= 0.0f) {
                EmitStrip(p, eBlend, v, kWallStripIndices, kWallStripIndexCount, fSel);
                bDrawn = 1;
            }
        } else {
            if (!ShadowSubtileQuadBuild(clip, nPosX, nPosY, pSub->nOffsetX, pSub->nOffsetY, dwDiffuse, v)) {
                continue;
            }
            const float fSel = AcquireSubtile(p, pSub);
            if (fSel >= 0.0f) {
                EmitQuad(p, eBlend, v, fSel);
                bDrawn = 1;
            }
        }
    }
    return bDrawn;
}

}  // namespace D2GL3

#endif
