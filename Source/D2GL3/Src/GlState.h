// Shared state and the batched vertex stream of the OpenGL 3.3 renderer. Internal to
// Source/D2GL3/Src.
#pragma once

#include "Source/D2Headers/d2_platform.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include <windows.h>
#include <stdarg.h>
#include "Source/D2GL3/Src/GlApi.h"
#include "Source/D2GL3/Core/RenderMath.h"
#include "Source/D2GL3/Core/RenderSprite.h"
#include "Source/D2gfx/D2gfx.public.h"

struct D2GfxDataStrc;
struct D2TileLibraryEntryStrc;
struct D2GfxLightExStrc;
struct D2GfxLightStrc;

namespace D2GL3 {

// A core Vertex plus the texture it samples: fSel < 0 draws the vertex colour alone, otherwise
// fSel = size class * 8192 + layer in that class's texture array (see GlSprite.cpp).
struct GlVertex {
    float fX, fY, fU, fV;
    uint32_t dwDiffuse;
    float fSel;
};
static_assert(sizeof(GlVertex) == 24, "GlVertex is streamed to the GPU as 24 bytes");

constexpr int kMaxBatchVertices = 1 << 16;

struct State {
    HWND hWnd = nullptr;
    Context ctx = {};
    bool bContext = false;

    int nWidth = 640;   // the game's resolution (RENDERER_nWindowWidth / Height)
    int nHeight = 480;
    bool bWindowed = true;

    GLuint nFbo = 0;
    GLuint nFboTexture = 0;
    GLuint nVao = 0;
    GLuint nVbo = 0;
    GLuint nProgram = 0;
    GLint nSizeUniform = -1;

    GLuint nPaletteTexture = 0;
    bool bPaletteDirty = true;
    uint8_t aPalette[256][3] = {};
    BYTE* apPaletteTable[72] = {};

    GlVertex aVertices[kMaxBatchVertices];
    int nVertices = 0;
    GLenum ePrimitive = GL_TRIANGLES;
    Core::BlendMode eBlend = Core::kBlendOpaque;

    Core::PerspectiveState persp = {};
    Core::LightTable lightTable = {};
    int nGlobalLight[3] = { 255, 255, 255 };
    int nOptionD3D = 0;
    int aStatistics[32] = {};
};

State* GetState();

// Batching. Reserve flushes first when the primitive or blend state changes or the buffer is full.
void Flush(State* p);
GlVertex* Reserve(State* p, GLenum ePrimitive, Core::BlendMode eBlend, int nCount);
// A quad given as a fan (0-1-2-3) becomes two triangles.
void EmitQuad(State* p, Core::BlendMode eBlend, const Core::Vertex pQuad[4], float fSel);
uint32_t PaletteColor(const State* p, uint8_t nIndex, uint8_t nAlpha);
void LogGl(const char* szFormat, const char* szArg);
// Zeroed memory from the game's own allocator (Storm SMem), like every other module; no STL in the renderer.
void* GlAllocAt(uint32_t nBytes, const char* szFile, int nLine);
void GlFreeAt(void* p, const char* szFile, int nLine);
#define GlAlloc(nBytes) GlAllocAt((uint32_t)(nBytes), __FILE__, __LINE__)
#define GlFree(p) GlFreeAt((p), __FILE__, __LINE__)

// A file of the game's own file system, read whole: a loose file in the game folder with -direct, otherwise from the
// MPQs, mods first. The path is the game path ("data\global\..."). The buffer is GlAlloc'd, one NUL byte longer than
// the file; free it with GlFree. nullptr, quietly, when the file is not there.
uint8_t* GlLoadGameFile(const char* szPath, int* pnSize);

// ---- Sprites (GlSprite.cpp) --------------------------------------------------------------

bool SpritesInit(State* p);
void SpritesShutdown();
// Texture units 0-2 are the size-class arrays, 3 the palette; the program needs them bound.
void SpritesBind();

// ---- Tiles (GlTile.cpp) ------------------------------------------------------------------
bool TilesInit(State* p);
void TilesShutdown();
void TilesBind();
void __fastcall DrawGroundTile(D2TileLibraryEntryStrc*, D2GfxLightExStrc*, int, int, int, int, BYTE, int, void*);
BOOL __fastcall DrawWallTile(D2TileLibraryEntryStrc*, int, int, D2GfxLightStrc*, int);
BOOL __fastcall DrawTransWallTile(D2TileLibraryEntryStrc*, int, int, D2GfxLightStrc*, int, BYTE);
BOOL __fastcall DrawShadowTile(D2TileLibraryEntryStrc*, int, int, int, int);

// ---- Post-processing (GlPost.cpp) ----------------------------------------------------------
bool PostInit(State* p);
void PostResize(State* p);
// Loads the LUT now in Settings::szLut (none: no grading), after the one that was loaded.
void PostReload(State* p);
void PostShutdown();
void PostWorld(State* p, int nLeft, int nTop, int nRight, int nBottom);
// The game's brightness slider (D2GFX_SetGamma) and contrast option (option 0xb), applied at present.
void PostSetGamma(int nGamma);
void PostSetContrast(int nContrast);
bool PostPresent(State* p, int nClientW, int nClientH);

// Where the game's frame goes in a window of this client size: as large as fits with the frame's aspect, centred
// (GL's bottom-left origin; the frame is centred so the same x, y work from the top). Used by the present and
// by the mouse mapping.
void PresentRect(const State* p, int nClientW, int nClientH, int* pX, int* pY, int* pW, int* pH);

// ---- Cutscenes (GlCutscene.cpp) ------------------------------------------------------------
void PlayBinkVideo(State* p, char* szVideoPath, int nAudioMode, fnBinkFrameCallback pfnFrame);

// ---- The cheat menu's Dear ImGui context (GlImGui.cpp) -------------------------------------
bool ImGuiInit(State* p);
void ImGuiShutdown();
void ImGuiRender(State* p, int nClientW, int nClientH);

// ---- Debug text (GlText.cpp) -------------------------------------------------------------
bool TextInit();
void TextShutdown();
void TextBind();
void TextBeginFrame();
void __fastcall DrawString(int, int, char*, va_list);

// The table entries for sprites.
void __fastcall DrawPerspectiveImage(struct D2GfxDataStrc*, int, int, DWORD, int, int, BYTE*);
BOOL __fastcall DrawImage(struct D2GfxDataStrc*, int, int, DWORD, int, BYTE*);
void __fastcall DrawShiftedImage(struct D2GfxDataStrc*, int, int, DWORD, DRAWMODE, GLOBALPALLETE);
void __fastcall DrawVerticalCropImage(struct D2GfxDataStrc*, int, int, int, int, int);
void __fastcall DrawShadow(struct D2GfxDataStrc*, int, int);
void __fastcall DrawImageFast(struct D2GfxDataStrc*, int, int, BYTE);
void __fastcall DrawClippedImage(struct D2GfxDataStrc*, int, int, void*, int);

}  // namespace D2GL3

#endif
