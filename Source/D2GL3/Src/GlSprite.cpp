// Sprites for the OpenGL 3.3 renderer: the frame cache and the 2D draw calls.
//
// A DC6 frame is decoded to 8-bit palette indices (as the D3D renderer does) and kept in a layer
// of a GL_R8 texture array, one array per size class (256x256, 128x128, 32x32). The shader looks
// the index up in a 256-entry palette texture, so a palette change needs no re-upload. Which layer
// a frame occupies is recorded in the frame's cell node (aModes[mode].nSizeClass / nCacheNode, the
// slots the D3D cache uses), and the sprite cache tells us through the pixel-data-free callback
// when a cell node goes away. All draws are batched in painter's order; a layer is only
// overwritten after the batch that may use it is flushed.
#include "Source/D2GL3/Src/GlState.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include <string.h>

#include "Source/D2CMP/D2CMP.h"
#include "Source/D2CMP/D2GfxCellNodeStrc.h"
#include "Source/D2Client/D2GfxDataStrc.h"
#include "Source/D2Client/D2GfxSettingsStrc.h"
#include "Source/D2gfx/D2gfx.public.h"
#include "Source/Fog/Fog.h"

using namespace D2GL3::Core;
namespace gl = D2GL3::gl;

namespace D2GL3 {
namespace {

constexpr int kClasses = 3;
constexpr float kSelStride = 8192.0f;

struct Node {
    D2GfxCellNodeStrc* pOwner;
    int nMode;       // the aModes slot of the owner that points here
    BYTE* pPalette;  // the remap table the frame was decoded with
};

struct Pool {
    GLuint nTexture = 0;
    int nDim = 0;
    int nLayers = 0;
    Node* aNodes = nullptr;  // nLayers entries
    int* aFree = nullptr;    // a stack of free layers, nLayers entries
    int nFree = 0;
    int nHand = 0;
};

Pool gPools[kClasses];  // index = size class - 1: 256, 128, 32
uint8_t gPixels[0x10000];
uint8_t gOutline[0x10000];

// What the draw calls pass around for one frame.
struct Frame {
    D2GfxDataStrc* pSprite;
    SpriteInfo info;
};

bool IsPerspectiveEnabled() {
    return pD2GFXRenderedDataStrc && pD2GFXRenderedDataStrc->bPerspectiveCapable &&
           pD2GFXRenderedDataStrc->bPerspectiveEnabled;
}

bool Extract(D2GfxDataStrc* pSprite, Frame* pFrame) {
    if (!D2CMP::SRC::SpriteCache::SPRITECACHE_GetOrLoadSprite(pSprite, 0, 1)) {
        return false;
    }
    if (!pSprite->pDC6Block) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"error loading sprite unit:%d  class:%d  mode:%d  %s",
                                                        pSprite->eUnitType, pSprite->nClassId, pSprite->nMode,
                                                        pSprite->szFilename);
        return false;
    }
    pFrame->pSprite = pSprite;
    SpriteInfo& i = pFrame->info;
    i = {};
    i.nWidth = D2CMP::SRC::CelCmp::GetDC6Width(pSprite->pDC6Block);
    i.nOffsetX = D2CMP::SRC::CelCmp::GetDC6OffsetX(pSprite->pDC6Block);
    i.nHeight = D2CMP::SRC::CelCmp::GetDC6Height(pSprite->pDC6Block);
    i.nOffsetY = D2CMP::SRC::CelCmp::GetDC6OffsetY(pSprite->pDC6Block);
    return true;
}

// The sprite cache frees a cell node: release the layers it holds.
void __fastcall PixelDataFreeCallback(int* pIndices) {
    if (GetState() && GetState()->bContext) {
        Flush(GetState());
    }
    for (int i = 0; i < 5; i++) {
        const int nClass = pIndices[i * 2] - 1;
        const int nNode = pIndices[i * 2 + 1] - 1;
        if (nClass < 0 || nClass >= kClasses || nNode < 0) {
            continue;
        }
        Pool& rPool = gPools[nClass];
        if (nNode < rPool.nLayers && rPool.aNodes[nNode].pOwner) {
            rPool.aNodes[nNode].pOwner = nullptr;
            rPool.aFree[rPool.nFree++] = nNode;
        }
    }
}

// A free layer of the pool, evicting one when none is left. Flushes first so the old contents
// are still there for draws already batched.
int AllocNode(State* p, Pool& rPool) {
    if (rPool.nFree > 0) {
        const int nNode = rPool.aFree[--rPool.nFree];
        return nNode;
    }
    Flush(p);
    const int nVictim = rPool.nHand;
    rPool.nHand = (rPool.nHand + 1) % rPool.nLayers;
    Node& rNode = rPool.aNodes[nVictim];
    rNode.pOwner = nullptr;  // the old owner's slot is rejected by the owner check in Acquire
    return nVictim;
}

// Decodes the frame to indices in gPixels (or gOutline for mode 3) and returns the buffer to upload.
const uint8_t* Decode(const Frame& rFrame, BYTE* pPalette, uint8_t nOutlineColor, int nMode) {
    const SpriteInfo& i = rFrame.info;
    memset(gPixels, 0, (size_t)i.nTexWidth * i.nTexHeight);
    if (nMode == 3) {
        D2CMP::SRC::CelCmp::CELCMP_DrawCelFrame(rFrame.pSprite, 1 - i.nOffsetX, i.nTexHeight - i.nOffsetY - 2, 0, 0,
                                                gPixels, i.nTexHeight, i.nTexWidth, nullptr, nullptr, nullptr);
        memset(gOutline, 0, (size_t)i.nTexWidth * i.nTexHeight);
        const uint8_t* pSrc = gPixels + i.nTexWidth;
        uint8_t* pDst = gOutline + i.nTexWidth;
        const int nCount = i.nTexWidth * i.nTexHeight - 2 * i.nTexWidth;
        for (int n = 0; n < nCount; n++) {
            if (*pSrc++) {
                pDst[-i.nTexWidth] = nOutlineColor;
                pDst[-1] = nOutlineColor;
                pDst[1] = nOutlineColor;
                pDst[i.nTexWidth] = nOutlineColor;
            }
            pDst++;
        }
        return gOutline;
    }

    D2CMP::SRC::CelCmp::CELCMP_DrawCelFrame(rFrame.pSprite, -i.nOffsetX, i.nTexHeight - i.nOffsetY - 1, 0, 0, gPixels,
                                            i.nTexHeight, i.nTexWidth, nullptr, nullptr, pPalette);
    if (nMode == 2) {
        const BYTE* pRemap = gpPaletteTable[0x46];
        for (int n = 0; n < i.nTexWidth * i.nTexHeight; n++) {
            if (gPixels[n]) {
                gPixels[n] = pRemap[gPixels[n]];
            }
        }
    }
    return gPixels;
}

// Makes the frame resident and returns its selector, or -1 when it cannot be drawn. nMode: 1 normal,
// 2 remapped through palette table 0x46, 3 outline, 4 shadow (shares the normal frame's slot).
float Acquire(State* p, const Frame& rFrame, BYTE* pPalette, uint8_t nOutlineColor, int nMode) {
    const SpriteInfo& i = rFrame.info;
    const int nClass = SpriteSizeClass(i.nWidth, i.nHeight);
    if (nClass == 0 || !rFrame.pSprite->pDC6Block) {
        return -1.0f;
    }
    Pool& rPool = gPools[nClass - 1];
    if (rPool.nLayers == 0) {
        return -1.0f;
    }

    D2GfxCellNodeStrc* pCell = (D2GfxCellNodeStrc*)D2CMP::SRC::CelCmp::CELCMP_GetDC6BlockPixelData(rFrame.pSprite->pDC6Block);
    const int nOrigMode = nMode;
    if (nMode == 4) {
        nMode = 1;
    }
    D2GfxCellModeCacheStrc* pSlot = &pCell->aModes[nMode];
    if (pSlot->nSizeClass == 0) {
        pSlot->nSizeClass = nClass;
    }

    // A slot is only trusted if the node still says it belongs to this cell node: the sprite
    // cache can free a cell node without our callback running, and nodes get reused.
    if (pSlot->nCacheNode > 0 && pSlot->nCacheNode <= rPool.nLayers) {
        Node& rHit = rPool.aNodes[pSlot->nCacheNode - 1];
        if (rHit.pOwner == pCell && rHit.nMode == nMode && (rHit.pPalette == pPalette || nOrigMode == 4)) {
            return (float)nClass * kSelStride + (float)(pSlot->nCacheNode - 1);
        }
        if (rHit.pOwner == pCell && rHit.nMode == nMode) {
            // same layer, different palette: re-upload in place
        } else {
            pSlot->nCacheNode = AllocNode(p, rPool) + 1;
        }
    } else {
        pSlot->nCacheNode = AllocNode(p, rPool) + 1;
    }

    // (Re)upload.
    const int nLayer = pSlot->nCacheNode - 1;
    Node& rNode = rPool.aNodes[nLayer];
    rNode.pOwner = pCell;
    rNode.nMode = nMode;
    rNode.pPalette = pPalette;
    const uint8_t* pBits = Decode(rFrame, pPalette, nOutlineColor, nMode);
    gl::ActiveTexture(GL_TEXTURE0 + (nClass - 1));
    gl::BindTexture(GL_TEXTURE_2D_ARRAY, rPool.nTexture);
    gl::TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, nLayer, i.nTexWidth, i.nTexHeight, 1, GL_RED, GL_UNSIGNED_BYTE, pBits);
    return (float)nClass * kSelStride + (float)nLayer;
}

// The textured quad of one frame: lit by a packed light, or tinted by a palette-table colour.
void DrawPalettedQuad(State* p, const Frame& rFrame, float fSel, int nPosX, int nPosY, uint32_t dwLight,
                      int nPaletteIndex, uint8_t byAlpha, bool bOutline, BlendMode eBlend) {
    uint32_t dwDiffuse;
    if (!nPaletteIndex && !bOutline) {
        dwDiffuse = LightPackSprite(&p->lightTable, dwLight, byAlpha);
    } else {
        const BYTE* pColor = gpPaletteTable[0x45] + nPaletteIndex * 3;
        dwDiffuse = (uint32_t)byAlpha << 24 | (uint32_t)pColor[0] << 16 | (uint32_t)pColor[1] << 8 | pColor[2];
    }
    Vertex q[4];
    SpriteQuadBuild(rFrame.info, nPosX, nPosY, p->persp.nSpriteScale, IsPerspectiveEnabled(), dwDiffuse, q);
    EmitQuad(p, eBlend, q, fSel);
}

}  // namespace

bool SpritesInit(State* p) {
    GLint nMaxLayers = 0;
    gl::GetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &nMaxLayers);
    static const int kDims[kClasses] = { 256, 128, 32 };
    static const int kWanted[kClasses] = { 256, 1024, 4096 };
    for (int c = 0; c < kClasses; c++) {
        Pool& rPool = gPools[c];
        rPool.nDim = kDims[c];
        rPool.nLayers = kWanted[c] < nMaxLayers ? kWanted[c] : nMaxLayers;
        if (rPool.nLayers < 16) {
            LogGl("OpenGL renderer: texture arrays too small (%s)", "MAX_ARRAY_TEXTURE_LAYERS");
            return false;
        }
        rPool.aNodes = (Node*)GlAlloc(sizeof(Node) * rPool.nLayers);
        rPool.aFree = (int*)GlAlloc(sizeof(int) * rPool.nLayers);
        rPool.nFree = 0;
        for (int n = rPool.nLayers - 1; n >= 0; n--) {
            rPool.aFree[rPool.nFree++] = n;
        }
        rPool.nHand = 0;
        gl::GenTextures(1, &rPool.nTexture);
        gl::ActiveTexture(GL_TEXTURE0 + c);
        gl::BindTexture(GL_TEXTURE_2D_ARRAY, rPool.nTexture);
        gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl::TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8, rPool.nDim, rPool.nDim, rPool.nLayers, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
        gl::TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl::TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl::TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl::TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    gl::GenTextures(1, &p->nPaletteTexture);
    gl::ActiveTexture(GL_TEXTURE0 + 3);
    gl::BindTexture(GL_TEXTURE_2D, p->nPaletteTexture);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    p->bPaletteDirty = true;

    D2CMP::SRC::CelCmp::CELCMP_SetPixelDataFreeCallback(&PixelDataFreeCallback);
    return true;
}

void SpritesShutdown() {
    D2CMP::SRC::CelCmp::CELCMP_SetPixelDataFreeCallback(nullptr);
    for (Pool& rPool : gPools) {
        if (rPool.nTexture) {
            gl::DeleteTextures(1, &rPool.nTexture);
        }
        rPool.nTexture = 0;
        rPool.nLayers = 0;
        GlFree(rPool.aNodes);
        GlFree(rPool.aFree);
        rPool.aNodes = nullptr;
        rPool.aFree = nullptr;
        rPool.nFree = 0;
    }
}

void SpritesBind() {
    State* p = GetState();
    for (int c = 0; c < kClasses; c++) {
        gl::ActiveTexture(GL_TEXTURE0 + c);
        gl::BindTexture(GL_TEXTURE_2D_ARRAY, gPools[c].nTexture);
    }
    gl::ActiveTexture(GL_TEXTURE0 + 3);
    gl::BindTexture(GL_TEXTURE_2D, p->nPaletteTexture);
    if (p->bPaletteDirty) {
        uint8_t aRgba[256 * 4];
        for (int n = 0; n < 256; n++) {
            aRgba[n * 4 + 0] = p->aPalette[n][0];
            aRgba[n * 4 + 1] = p->aPalette[n][1];
            aRgba[n * 4 + 2] = p->aPalette[n][2];
            aRgba[n * 4 + 3] = 255;
        }
        gl::TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE, aRgba);
        p->bPaletteDirty = false;
    }
}

// ---- Table entries (ports of d3dSprite.cpp) ---------------------------------------------

void __fastcall DrawPerspectiveImage(D2GfxDataStrc* pData, int nPosX, int nPosY, DWORD dwGamma, int nDrawMode,
                                     int nScreenMode, BYTE* pPalette) {
    State* p = GetState();
    Frame f;
    if (!Extract(pData, &f) || !SpriteCalcTexture(&f.info)) {
        return;
    }
    const DrawModeInfo mode = SpriteDrawMode(nDrawMode);
    Vertex q[4];
    if (!PerspectiveSpriteBuild(&p->persp, f.info, nPosX, nPosY, nScreenMode,
                                LightPackSprite(&p->lightTable, dwGamma, mode.byAlpha), q)) {
        return;
    }
    const float fSel = Acquire(p, f, pPalette, 0, 1);
    if (fSel >= 0.0f) {
        EmitQuad(p, mode.eBlend, q, fSel);
    }
}

BOOL __fastcall DrawImage(D2GfxDataStrc* pData, int nPosX, int nPosY, DWORD dwGamma, int nDrawMode, BYTE* pPalette) {
    State* p = GetState();
    Frame f;
    if (!Extract(pData, &f)) {
        return 0;
    }
    if (SpriteIsOffscreen(f.info, nPosX, nPosY, RENDERER_nWindowWidth, RENDERER_nWindowHeight)) {
        return 0;
    }
    if (SpriteCalcTexture(&f.info)) {
        const DrawModeInfo mode = SpriteDrawMode(nDrawMode);
        const float fSel = Acquire(p, f, pPalette, 0, nDrawMode == 7 ? 2 : 1);
        if (fSel >= 0.0f) {
            DrawPalettedQuad(p, f, fSel, nPosX, nPosY, dwGamma, 0, mode.byAlpha, false, mode.eBlend);
        }
    }
    return 1;
}

void __fastcall DrawShiftedImage(D2GfxDataStrc* pData, int nPosX, int nPosY, DWORD dwGamma, DRAWMODE nDrawMode,
                                 GLOBALPALLETE nGlobalPaletteShift) {
    State* p = GetState();
    Frame f;
    if (!Extract(pData, &f)) {
        return;
    }
    if (SpriteIsOffscreen(f.info, nPosX, nPosY, RENDERER_nWindowWidth, RENDERER_nWindowHeight)) {
        return;
    }
    if (!SpriteCalcTexture(&f.info)) {
        return;
    }
    const float fSel = Acquire(p, f, nullptr, 0, 1);
    if (fSel >= 0.0f) {
        const DrawModeInfo mode = SpriteDrawMode((int)nDrawMode);
        DrawPalettedQuad(p, f, fSel, nPosX, nPosY, dwGamma, (int)nGlobalPaletteShift, mode.byAlpha, false, mode.eBlend);
    }
}

void __fastcall DrawVerticalCropImage(D2GfxDataStrc* pData, int nPosX, int nPosY, int nSkipLines, int nDrawLines,
                                      int nDrawMode) {
    State* p = GetState();
    const DrawModeInfo mode = SpriteDrawMode(nDrawMode);
    Frame f;
    if (!Extract(pData, &f) || !SpriteCalcTexture(&f.info)) {
        return;
    }
    const float fSel = Acquire(p, f, nullptr, 0, 1);
    if (fSel < 0.0f) {
        return;
    }
    SpriteCropVertical(&f.info, &nPosY, nSkipLines, nDrawLines);
    DrawPalettedQuad(p, f, fSel, nPosX, nPosY, 0xFFFFFFFFu, 0, mode.byAlpha, false, mode.eBlend);
}

void __fastcall DrawClippedImage(D2GfxDataStrc* pData, int nPosX, int nPosY, void* pCropRect, int nDrawMode) {
    State* p = GetState();
    const DrawModeInfo mode = SpriteDrawMode(nDrawMode);
    Frame f;
    if (!Extract(pData, &f) || !SpriteCalcTexture(&f.info)) {
        return;
    }
    const float fSel = Acquire(p, f, nullptr, 0, 1);
    if (fSel < 0.0f) {
        return;
    }
    // D2gfx passes {left, right, top, bottom}.
    const CropRect* pCrop = (const CropRect*)pCropRect;
    if (!SpriteClipToRect(&f.info, &nPosX, &nPosY, *pCrop, RENDERER_nWindowWidth, RENDERER_nWindowHeight)) {
        return;
    }
    DrawPalettedQuad(p, f, fSel, nPosX, nPosY, 0xFFFFFFFFu, 0, mode.byAlpha, false, mode.eBlend);
}

void __fastcall DrawShadow(D2GfxDataStrc* pData, int nPosX, int nPosY) {
    State* p = GetState();
    Frame f;
    if (!Extract(pData, &f) || !SpriteCalcTexture(&f.info)) {
        return;
    }
    const float fSel = Acquire(p, f, nullptr, 0, 4);
    if (fSel < 0.0f) {
        return;
    }
    const bool bBlended = pD2GFXRenderedDataStrc && pD2GFXRenderedDataStrc->bBlendedShadows;
    Vertex q[4];
    ShadowSpriteQuadBuild(f.info, nPosX, nPosY, p->persp.nSpriteScale, IsPerspectiveEnabled(), bBlended ? 0xc0 : 0xff, q);
    EmitQuad(p, bBlended ? kBlendAlpha : kBlendOpaque, q, fSel);
}

void __fastcall DrawImageFast(D2GfxDataStrc* pData, int nPosX, int nPosY, BYTE nPaletteIndex) {
    State* p = GetState();
    Frame f;
    if (!Extract(pData, &f)) {
        return;
    }
    f.info.nWidth += 2;
    f.info.nHeight += 2;
    if (!SpriteCalcTexture(&f.info)) {
        return;
    }
    const float fSel = Acquire(p, f, nullptr, nPaletteIndex, 3);
    if (fSel >= 0.0f) {
        DrawPalettedQuad(p, f, fSel, nPosX - 1, nPosY + 1, 0xFFFFFFFFu, 0, 0x40, true, kBlendAlpha);
    }
}

}  // namespace D2GL3

#endif
