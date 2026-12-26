// Public interface of D2gfx: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2gfx)
#error "D2gfx header included by a module that may not use D2gfx (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2GamePalShiftGreenBloodStrc;
struct D2GfxDataStrc;
struct D2GfxHelperStrc;
struct D2GfxLightExStrc;
struct D2GfxLightStrc;
struct D2GfxSettingsStrc;
struct D2GfxTileRectStrc;
struct D2RenderStatisticsStrc;
#ifndef D2_DEFINED_D2RendererCoreStrc
#define D2_DEFINED_D2RendererCoreStrc
struct D2RendererCoreStrc {
    /* 0x00 */ CRITICAL_SECTION sLock; // the renderer's lock; only Enter/LeaveCriticalSection touch it
};
#endif // D2_DEFINED_D2RendererCoreStrc
struct D2RendererFunctionsStrc;
struct D2SmackerContextStrc;
struct D2TileLibraryEntryStrc;

#ifndef RECON_FPTD_fnBinkFrameCallback
#define RECON_FPTD_fnBinkFrameCallback
typedef void (__stdcall *fnBinkFrameCallback)();
#endif
#ifndef RECON_FPTD_fpDrawBlendedVisTile
#define RECON_FPTD_fpDrawBlendedVisTile
typedef void (__fastcall *fpDrawBlendedVisTile)(uint8_t * a1, int a2, int a3, uint8_t a4);
#endif
#ifndef RECON_FPTD_fpDrawGroundTile
#define RECON_FPTD_fpDrawGroundTile
typedef BOOL (__fastcall *fpDrawGroundTile)(struct D2TileLibraryEntryStrc * a1, int a2, int a3, struct D2GfxLightExStrc * a4);
#endif
#ifndef RECON_FPTD_fpDrawRoofTile
#define RECON_FPTD_fpDrawRoofTile
typedef void (__fastcall *fpDrawRoofTile)(uint8_t * a1, int a2, int a3, int * a4, uint8_t a5);
#endif
#ifndef RECON_FPTD_fpDrawVisTile
#define RECON_FPTD_fpDrawVisTile
typedef void (__fastcall *fpDrawVisTile)(uint8_t * pbTileData, int32_t nScreenX, int32_t nScreenY);
#endif
#ifndef RECON_FPTD_fpDrawWallTile
#define RECON_FPTD_fpDrawWallTile
typedef void (__fastcall *fpDrawWallTile)(uint8_t * a1, int a2, int a3, int32_t * a4);
#endif
#ifndef RECON_FPTD_fpEndScene1
#define RECON_FPTD_fpEndScene1
typedef BOOL (__fastcall *fpEndScene1)();
#endif
#ifndef RECON_FPTD_fpEndScene2
#define RECON_FPTD_fpEndScene2
typedef BOOL (__fastcall *fpEndScene2)();
#endif
#ifndef RECON_FPTD_fpFillYBufferTable
#define RECON_FPTD_fpFillYBufferTable
typedef void (__fastcall *fpFillYBufferTable)(void * ppvBits, int nWidth, int nHeight, int a4);
#endif

// Data types
#ifndef D2_DEFINED_D2GFXWindowPlacementStrc
#define D2_DEFINED_D2GFXWindowPlacementStrc
D2_PACKED_BEGIN struct __attribute__((packed)) D2GFXWindowPlacementStrc {
    /* 0x00 */ HWND pHWND;
    /* 0x04 */ WINDOWPLACEMENT pWindowPLacement;
}; D2_PACKED_END
#endif // D2_DEFINED_D2GFXWindowPlacementStrc
#ifndef D2_DEFINED_D2RendererFunctionsStrc
#define D2_DEFINED_D2RendererFunctionsStrc
struct D2RendererFunctionsStrc {
    /* 0x00 */ BOOL (__fastcall *nfpInitialize)(HINSTANCE);
    /* 0x04 */ BOOL (__fastcall *nfpInitPerspective)(struct D2GfxSettingsStrc *, ::D2GfxHelperStrc *);
    /* 0x08 */ BOOL (__fastcall *nfpRelease)();
    /* 0x0C */ BOOL (__fastcall *nfpCreateWindow)(HWND, int);
    /* 0x10 */ BOOL (__stdcall *nfpDestroyWindow)();
    /* 0x14 */ void (__fastcall *nfpEndCutScene)(HWND, int, int);
    /* 0x18 */ BOOL (__fastcall *nfpBeginScene)(BOOL, BYTE, BYTE, BYTE);
    /* 0x1C */ BOOL (__fastcall *fpEndScene1)();
    /* 0x20 */ BOOL (__fastcall *fpEndScene2)();
    /* 0x24 */ BOOL (__fastcall *nfpResizeWindow)(HWND, BOOL);
    /* 0x28 */ BOOL (__fastcall *nfpGetBackBuffer)(BYTE *);
    /* 0x2C */ BOOL (__fastcall *nfpActivateWindow)(BOOL);
    /* 0x30 */ BOOL (__fastcall *nfpSetOption)(int, intptr_t); // nValue is a value or an out pointer, by option
    /* 0x34 */ BOOL (__stdcall *nfpBeginCutScene)();
    /* 0x38 */ void (__fastcall *nfpPlayCutScene)(char *, int, fnBinkFrameCallback);
    /* 0x3C */ BOOL (__fastcall *nfpCheckCutScene)();
    /* 0x40 */ void (__fastcall *nfpDecodeSmacker)(char *, struct D2SmackerContextStrc *, int);
    /* 0x44 */ void (__fastcall *nfpPlayerSmacker)(struct D2SmackerContextStrc *);
    /* 0x48 */ void (__fastcall *nfpCloseSmacker)(struct D2SmackerContextStrc *);
    /* 0x4C */ int * (__fastcall *nfpGetRenderStatistics)();
    /* 0x50 */ int (__fastcall *nfpGetScreenSize)(int *, int *);
    /* 0x54 */ void (__fastcall *nfpUpdateScaleFactor)(int);
    /* 0x58 */ void (__fastcall *nfpSetGamma)(int);
    /* 0x5C */ int (__fastcall *nfpCheckGamma)();
    /* 0x60 */ void (__fastcall *nfpSetPerspectiveScale)(int, int);
    /* 0x64 */ void (__fastcall *nfpAdjustPerspectivePosition)(int, int, int, int *, int *);
    /* 0x68 */ void (__fastcall *nfpPerspectiveScalePosition)(int, int, int, int *, int *, BOOL);
    /* 0x6C */ void (__fastcall *nfpSetDefaultPerspectiveFactor)();
    /* 0x70 */ void (__fastcall *nfpSetPalette)(LPPALETTEENTRY);
    /* 0x74 */ void (__fastcall *nfpSetPaletteTable)(BYTE * *);
    /* 0x78 */ void (__fastcall *nfpSetGlobalLight)(int, int, int);
    /* 0x7C */ void (__fastcall *nfpDrawGroundTile)(struct D2TileLibraryEntryStrc *, struct D2GfxLightExStrc *, int, int, int, int, BYTE, int, void *);
    /* 0x80 */ void (__fastcall *nfpDrawPerspectiveImage)(struct D2GfxDataStrc *, int, int, DWORD, int, int, BYTE *);
    /* 0x84 */ BOOL (__fastcall *nfpDrawImage)(struct D2GfxDataStrc *, int, int, DWORD, int, BYTE *);
    /* 0x88 */ void (__fastcall *nfpDrawShiftedImage)(struct D2GfxDataStrc *, int, int, DWORD, DRAWMODE, GLOBALPALLETE);
    /* 0x8C */ void (__fastcall *nfpDrawVerticalCropImage)(struct D2GfxDataStrc *, int, int, int, int, int);
    /* 0x90 */ void (__fastcall *nfpDrawShadow)(struct D2GfxDataStrc *, int, int);
    /* 0x94 */ void (__fastcall *nfpDrawImageFast)(struct D2GfxDataStrc *, int, int, BYTE);
    /* 0x98 */ void (__fastcall *nfpDrawClippedImage)(struct D2GfxDataStrc *, int, int, void *, int);
    /* 0x9C */ BOOL (__fastcall *nfpDrawWallTile)(struct D2TileLibraryEntryStrc *, int, int, struct D2GfxLightStrc *, int);
    /* 0xA0 */ BOOL (__fastcall *nfpDrawTransWallTile)(struct D2TileLibraryEntryStrc *, int, int, struct D2GfxLightStrc *, int, BYTE);
    /* 0xA4 */ BOOL (__fastcall *nfpDrawShadowTile)(struct D2TileLibraryEntryStrc *, int, int, int, int);
    /* 0xA8 */ void (__fastcall *nfpDrawRect)(RECT *, BYTE);
    /* 0xAC */ void (__fastcall *nfpDrawRectEx)(RECT *, BYTE);
    /* 0xB0 */ void (__fastcall *nfpDrawSolidRect)(RECT *, BYTE);
    /* 0xB4 */ void (__fastcall *nfpDrawSolidSquare)(POINT *, BYTE, BYTE);
    /* 0xB8 */ void (__fastcall *nfpDrawSolidRectEx)(int, int, int, int, BYTE, DRAWMODE);
    /* 0xBC */ void (__fastcall *nfpDrawSolidRectAlpha)(int, int, int, int, DWORD, BYTE);
    /* 0xC0 */ void (__fastcall *nfpDrawLine)(int, int, int, int, BYTE, BYTE);
    /* 0xC4 */ void (__fastcall *nfpClearScreen)(BOOL);
    /* 0xC8 */ void (__fastcall *nfpDrawString)(int, int, char *, va_list);
    /* 0xCC */ void (__fastcall *nfpDrawLight)(DWORD *, DWORD *, int, int);
    /* 0xD0 */ void (__fastcall *nfpDebugFillBackBuffer)(int, int);
    /* 0xD4 */ void (__fastcall *nfpClearCaches)();
};
#endif // D2_DEFINED_D2RendererFunctionsStrc

// Functions
namespace D2gfx {
void __fastcall fpDrawVisTile(uint8_t * pbTileData, int32_t nScreenX, int32_t nScreenY);
// Stack-slot reuse: with perspective on, the low byte of the pCoords slot caches the first byte read through pCoords (tested against 0xf8).
void __fastcall fpDrawWallTile(uint8_t * pTileData, int32_t nScreenX, int32_t nScreenY, int32_t * pnLightCorners);
void __fastcall fpDrawBlendedVisTile(uint8_t * pTileData, int32_t nScreenX, int32_t nScreenY, uint8_t nAlpha);
void __fastcall fpDrawRoofTile(uint8_t * pTileData, int32_t nScreenX, int32_t nScreenY, int * pCoords, uint8_t nAlpha);
// Renders a single ground tile at isometric coordinates with perspective lighting. Checks collision bounds and dispatches to perspective or flat-shaded path based on RenderMode and quality settings.
BOOL __fastcall fpDrawGroundTile(struct D2TileLibraryEntryStrc * nTileBlockPtr, int32_t nScreenX, int32_t nScreenY, struct D2GfxLightExStrc * nLightTablePtr);
void __fastcall fpFillYBufferTable(void * ppvBits, int32_t nWidth, int32_t nHeight, int32_t a4);
} // namespace D2gfx
// Redivivus: the ground fog of the level the player is in. The game fills it every frame before D2GFX_PostWorld; a renderer with
// post-processing draws it in its hook. nDensity is 0 (no fog) to 1000. The origin is the world position, in pixels, of the top-left of the
// view, so the fog stays in place in the world as the camera moves. nTimeMs is a free-running millisecond clock.
struct D2GfxFogStrc {
    int nDensity;
    int nRed;
    int nGreen;
    int nBlue;
    int nSpeed;
    int nScale;
    int nHeight;
    int nOriginX;
    int nOriginY;
    int nTimeMs;
};
namespace D2gfx::D2GFX {
BOOL __stdcall D2GFX_Release();
eD2RendererMode __stdcall D2GFX_GetRendererMode();
DWORD __stdcall D2GFX_GetResolutionMode();
BOOL __stdcall D2GFX_GetPerspectiveCapable();
BOOL __stdcall D2GFX_GetFixAspect();
void __stdcall D2GFX_SetPerspectiveCapable(BOOL bResult);
uint32_t __stdcall IsAccelerated();
uint32_t __stdcall D2GFX_IsPerspectiveActive();
void __stdcall D2GFX_SetPerspective(BOOL bPerspective);
void __stdcall D2GFX_SetBlendedShadows(BOOL bResult);
BOOL __stdcall D2GFX_GetLowQuality();
void __stdcall D2GFX_SetLowQuality(BOOL bResult);
void __stdcall D2GFX_SetGamma(DWORD dwGamma);
BOOL __stdcall D2GFX_CheckGamma();
void __stdcall D2GFX_EnableVSync();
void __stdcall D2GFX_SetUnlockedFrames(BOOL bUnlocked);
// Redivivus: called by the game between the world and the UI with the world's rectangle, so a renderer that
// has post-processing can change the world and nothing else. A renderer installs its hook when it starts.
typedef void (__stdcall *pfnPostWorldHook)(int nLeft, int nTop, int nRight, int nBottom);
void __stdcall D2GFX_SetPostWorldHook(pfnPostWorldHook pfnHook);
void __stdcall D2GFX_PostWorld(int nLeft, int nTop, int nRight, int nBottom);
void __stdcall D2GFX_SetPostFog(const D2GfxFogStrc* pFog);
const D2GfxFogStrc* __stdcall D2GFX_GetPostFog();
// Redivivus: a renderer that shows the game's frame scaled into the window (letterboxed) maps the mouse between
// window coordinates and game coordinates. The hook maps in place; bToGame is 1 for window -> game (the game's
// frame, clamped to it) and 0 for game -> window. No hook: coordinates are the same.
typedef void (__stdcall *pfnMouseMapHook)(int bToGame, int* pX, int* pY);
void __stdcall D2GFX_SetMouseMapHook(pfnMouseMapHook pfnHook);
// Redivivus: video settings the player changes in game (ESC menu). The renderer that has one installs a hook that
// answers it: a read (bSet 0) returns the value, a write (bSet 1) applies nValue, or szValue for a name, and
// returns the value now in force. -1 when no renderer has the setting.
enum { D2GFX_VIDEO_VSYNC = 1, D2GFX_VIDEO_LUT = 2, D2GFX_VIDEO_ACT = 3 };
typedef int (__stdcall *pfnVideoSettingHook)(int nSetting, int bSet, const char* szValue, int nValue);
void __stdcall D2GFX_SetVideoSettingHook(pfnVideoSettingHook pfnHook);
int __stdcall D2GFX_VideoSetting(int nSetting, int bSet, const char* szValue, int nValue);
// Redivivus: the cheat menu (Dear ImGui). The renderer that has an immediate-mode UI installs an input hook, which the
// window procedure offers every message first (it returns nonzero for a message the UI used, which the game then
// does not see), and draws the UI over the finished frame, calling the draw hook that the client installs between the
// UI's frame start and its render. No renderer, no hooks: nothing is drawn and every message goes to the game.
typedef int (__stdcall *pfnOverlayInputHook)(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void __stdcall D2GFX_SetOverlayInputHook(pfnOverlayInputHook pfnHook);
int __stdcall D2GFX_OverlayMessage(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
typedef void (__stdcall *pfnOverlayDrawHook)();
void __stdcall D2GFX_SetOverlayDrawHook(pfnOverlayDrawHook pfnHook);
void __stdcall D2GFX_DrawOverlay();
// The game's cursor is drawn into the frame, under the overlay. While the overlay has a cursor hook, the game leaves its own
// cursor out of the frame (D2GFX_OverlayCursorActive) and the renderer calls the hook after the overlay, over the window.
void __stdcall D2GFX_SetOverlayCursorHook(pfnOverlayDrawHook pfnHook);
int __stdcall D2GFX_OverlayCursorActive();
void __stdcall D2GFX_DrawOverlayCursor();
// An lParam of a mouse message with its position mapped to game coordinates.
LPARAM __stdcall D2GFX_MapMouseMessage(LPARAM lParam);
// The lParam of a mouse message for a position given in game coordinates (the reverse of the above), for the
// messages the game sends itself.
LPARAM __stdcall D2GFX_MakeMouseMessage(int nX, int nY);
// SetCursorPos for a position given in game coordinates.
void __stdcall D2GFX_SetCursorPosGame(int nX, int nY);
// Redivivus: a whole line or block of game text, for a renderer that draws it with its own font. nX is the left
// edge (or the box's left edge when bCenter), nY the bottom of the first line as for the font sprites, nLineStep
// the y added per newline, nFont the game font id. Returns 0 when the renderer does not draw it (no hook, or
// something in the string it cannot show), and the caller draws the font sprites.
// Where the sprite font puts its text, so the HD text can sit where the sprites would: the capital letters' bottom
// edge as a row offset from nY, and their height. The clip rows are a band of the screen the text is cut to (the
// scrolling NPC speech); top equal to bottom means no clip.
struct D2HdTextBoxStrc {
    int nCapBaseOffset, nCapHeight;
    int nClipTop, nClipBottom;
    int nClipLeft, nClipRight;  // likewise for columns (the ticker text of a text box cell)
    int nAlpha;  // 0 = opaque, otherwise 1 to 255: how opaque the text and its shadow are (faded text)
};
typedef int (__stdcall *pfnDrawStringHook)(const unsigned short* wsz, int nX, int nY, int nWidth, int nPalette, int bCenter, int nFont, int nLineStep, const D2HdTextBoxStrc* pBox);
void __stdcall D2GFX_SetDrawStringHook(pfnDrawStringHook pfnHook);
int __stdcall D2GFX_DrawHdString(const unsigned short* wsz, int nX, int nY, int nWidth, int nPalette, int bCenter, int nFont, int nLineStep, const D2HdTextBoxStrc* pBox);
void __stdcall D2GFX_DisableFixAspect();
DWORD * __stdcall D2GFX_GetRenderStatistics();
void __fastcall D2GFX_SetOverlayMode(DWORD dwMode);
BOOL __fastcall D2GFX_SetOption(int32_t nOption, intptr_t nValue);
BOOL __stdcall D2GFX_Initialize(HINSTANCE hInstance, WNDPROC pfWndProc, eD2RendererMode eRenderedMode, BOOL bWindowed);
BOOL __stdcall D2GFX_ToggleLowQuality();
void __stdcall D2GFX_GetWindowSizeByResolutionMode(int32_t nResolutionMode, int * nWidth, int * nHeight);
// Redivivus: the size of resolution mode 2 (in game). Anything under 800x600 means the stock 800x600.
void __stdcall D2GFX_SetCustomResolution(int32_t nWidth, int32_t nHeight);
// Redivivus: the in-game UI is laid out for 800x600 on a screen that may be larger. D2GFX_SetUiOrigin offsets every
// 2D draw by the origin of the panel being drawn; the world size is the size of the screen.
void __stdcall D2GFX_SetUiOrigin(int32_t nX, int32_t nY);
void __stdcall D2GFX_GetUiOrigin(int32_t* pnX, int32_t* pnY);
int32_t __stdcall D2GFX_GetWorldWidth();
int32_t __stdcall D2GFX_GetWorldHeight();
BOOL __stdcall D2GFX_CreateWindow(BOOL bWindowed, int32_t nResolution);
BOOL __stdcall D2GFX_DestroyWindow();
void __stdcall D2GFX_OnActivationChange(BOOL bActive);
HWND __stdcall GetHwnd();
int32_t __stdcall D2GFX_GetScreenSize(int * pWidth, int * pHeight);
void __stdcall UpdateOSCursorVisibilty(int32_t shouldHide);
uint32_t __stdcall IsFullscreen();
BOOL __stdcall D2GFX_ResizeWindow(int32_t nResolution, BOOL bForceResize);
BOOL __stdcall D2GFX_UpdateWindowSize(int32_t nResolutionMode);
void __stdcall D2GFX_ClearCaches();
BOOL __stdcall D2GFX_BeginCutScene();
void __stdcall D2GFX_PlayCutScene(char * szFile, int32_t nResolution, void * pfFrame);
BOOL __stdcall D2GFX_CheckCutScene();
void __stdcall D2GFX_DecodeSmacker(char * szSmacker, struct D2SmackerContextStrc * pBuffer, int32_t nVersion);
void __stdcall D2GFX_PlayerSmacker(struct D2SmackerContextStrc * pContext);
void __stdcall D2GFX_CloseSmacker(struct D2SmackerContextStrc * pContext);
void D2GFX_ResetViewport();
void __stdcall D2GFX_EndCutScene();
int32_t __stdcall D2GFX_EndCutSceneReturnSceneState();
void __stdcall EndCutScene(int32_t nResolution);
// Start render frame. Dispatches to backend (Glide/D3D/OpenGL) via vtable.
// bClear=1 clears backbuffer. RGB sets clear color (level-specific darkness).
BOOL __stdcall D2GFX_BeginScene(BOOL bClear, DWORD nRed, DWORD nGreen, DWORD nBlue);
// End render frame. Dispatches EndScene1/2 to backend, then Sleep() for frame pacing.
// 5ms frame budget enforced - if frame took <5ms, sleeps remainder to throttle FPS.
BOOL __stdcall D2GFX_EndScene();
BOOL __stdcall D2GFX_GetBackBuffer(BYTE * pBuffer);
uint32_t __stdcall D2GFX_IsWindowActive();
void __stdcall D2GFX_DrawRectEx(RECT * pRect, BYTE nPaletteIndex);
void __stdcall D2GFX_DrawSolidRectEx(int32_t nXStart, int32_t nYStart, int32_t nXEnd, int32_t nYEnd, BYTE nColor, DRAWMODE nDrawMode);
void __stdcall D2GFX_DrawSolidRectAlpha(int32_t nXStart, int32_t nYStart, int32_t nXEnd, int32_t nYEnd, DWORD dwColor, DWORD nAlpha);
void __stdcall D2GFX_DrawLine(int32_t nXStart, int32_t nYStart, int32_t nXEnd, int32_t nYEnd, DWORD nColor, DWORD nAlpha);
void __stdcall D2GFX_ClearScreen(BOOL bPartial);
void __stdcall D2GFX_SetPalette(LPPALETTEENTRY pPalette);
void __stdcall D2GFX_SetPaletteTable(BYTE * * ppPaletteTable);
void __stdcall D2GFX_SetGlobalLight(int nRed, int nGreen, int nBlue);
void __stdcall D2GFX_DrawPerspectiveImage(struct D2GfxDataStrc * pData, int32_t nPosX, int32_t nPosY, DWORD dwGamma, int32_t nDrawMode, int32_t nScreenMode, BYTE * pPalette);
BOOL __stdcall D2GFX_DrawImage(struct D2GfxDataStrc * pGfxData, int32_t nPositionX, int32_t nPositionY, int32_t dwGamma, DRAWMODE eDrawMode, struct D2GamePalShiftGreenBloodStrc * pPalette);
void __stdcall D2GFX_DrawShiftedImage(struct D2GfxDataStrc * pDC6Context, int32_t nPositionX, int32_t nPositionY, int32_t dwGamma, DRAWMODE eMode, GLOBALPALLETE nGlobalPaletteShift);
void __stdcall D2GFX_DrawVerticalCropImage(struct D2GfxDataStrc * pDC6Context, int32_t nPositionX, int32_t nPositionY, int32_t nPercentHideFromBottom, int32_t nPercentShowFromBottom, DRAWMODE nDrawMode);
void __stdcall D2GFX_DrawSprite6(struct D2GfxDataStrc * pDC6Context, int32_t nPosX, int32_t nPosY, struct D2GfxTileRectStrc * pClipRect, int32_t nDrawMode);
void __stdcall D2GFX_DrawShadow(struct D2GfxDataStrc * pDC6Context, int32_t nPositionX, int32_t nPositionY);
void __stdcall D2GFX_DrawImageColoredShape(struct D2GfxDataStrc * pDC6Context, int32_t nPositionX, int32_t nPositionY, BYTE nPaletteIndex);
void __stdcall D2GFX_UpdateScaleFactor();
int32_t __stdcall D2GFX_GetScaleFactor();
void __stdcall D2GFX_SetDefaultScaleFactor();
void __stdcall D2GFX_SetPerspectiveScale(int32_t nXScale, int32_t nYScale);
uint32_t __stdcall D2GFX_IsInPerspectiveBounds(int32_t nXpos, int32_t nYpos);
void __stdcall D2GFX_AdjustPerspectivePosition(int32_t nXpos, int32_t nYpos, int32_t nBais, int * pXAdjust, int * pYAdjust);
void __stdcall D2GFX_PerspecitveScalePosition(int32_t nXpos, int32_t nYpos, int32_t nAngle, int * pXpos, int * pYpos, BOOL bOrder);
void __stdcall D2GFX_SetDefaultPerspectiveFactor();
void D2GFX_DrawString(int32_t nProbablyX, int32_t nProbablyY, char * szFormatString, ...);
void __stdcall D2GFX_DrawLight(DWORD * pLight, DWORD * pPlayerLight, int32_t nXpos, int32_t nYpos);
void __stdcall D2GFX_DrawGroundTile(struct D2TileLibraryEntryStrc * pTile, struct D2GfxLightExStrc * pLight, int32_t nPosX, int32_t nPosY, int32_t nWorldXpos, int32_t nWorldYpos, BYTE nAlpha, int32_t nScreenPanels, void * pTileData);
BOOL __stdcall D2GFX_DrawWallTile(struct D2TileLibraryEntryStrc * pTile, int32_t nPosX, int32_t nPosY, struct D2GfxLightStrc * pLight, int32_t nScreenPanels);
BOOL __stdcall D2GFX_DrawTransWallTile(struct D2TileLibraryEntryStrc * pTile, int32_t nPosX, int32_t nPosY, struct D2GfxLightStrc * pLight, int32_t nScreenPanels, BYTE nAlpha);
BOOL __stdcall D2GFX_DrawShadowTile(struct D2TileLibraryEntryStrc * pTile, int32_t nPosX, int32_t nPosY, int32_t nDrawMode, int32_t nScreenPanels);
} // namespace D2gfx::D2GFX

// Globals
extern ::D2GfxHelperStrc * D2GfxRendereInitFunctionsStrc;
extern uint8_t gaDirectDrawDitherPaletteRemap[1024];
extern HWND gnGlideWindowHandle;
extern int gnRenderState;
extern D2RenderStatisticsStrc gnTextureMemoryUsageBytes;
extern BYTE * * gpPaletteTable;
// ppvBits parameter of CreateDIBSection
extern BYTE * gpRenderBackBufferBits;
extern D2GfxSettingsStrc * pD2GFXRenderedDataStrc;
extern D2RendererFunctionsStrc * RENDERER_CurrentRenderedFunctions;
extern int RENDERER_nWindowHeight;
extern int RENDERER_nWindowWidth;
extern D2RendererCoreStrc * RENDERER_SelectedRendererCore;
// struct tagRECT rInitialWindowRect
// lpRect parameter of GetWindowRect
extern tagRECT rInitialWindowRect;
namespace D2gfx::D2GFX {
extern eD2RendererMode eRendererMode;
} // namespace D2gfx::D2GFX
// Hand-written addition, so other modules reach the registry through the public header:
#include "Source/D2gfx/Src/RendererRegistry.h"
