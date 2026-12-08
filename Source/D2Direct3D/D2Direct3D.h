// Public interface of D2Direct3D: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Direct3D)
#error "D2Direct3D header included by a module that may not use D2Direct3D (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2GfxCellNodeStrc;
struct D2D3DDisplayModeStrc;
struct D2GroundSubTileStrc;
struct D2RendererFunctionsStrc;
struct D2TileLibraryEntryStrc;
struct D3DFloorCacheNodeStrc;
struct D3DSubtileCacheNodeStrc;
struct D3DTextureCacheNodeStrc;
struct DDPIXELFORMAT;
struct DDSURFACEDESC;
struct DDSURFACEDESC2;
struct Direct3D7Vtable;
struct Direct3DDevice7Vtable;
struct IDirect3DDevice;
struct IDirect3DInterface7;
struct IDirect3DTexture2;
struct IDirect3DTexture2Vtbl;
struct IDirect3DVertexBuffer;
struct IDirect3DVertexBufferVtbl;
struct IDirect3DViewport3;
struct IDirect3DViewport3Vtbl;
struct IDirectDraw;
struct IDirectDraw1;
struct IDirectDraw1Vtbl;
struct IDirectDrawGammaControlVtbl;
struct IDirectDrawPalette;
struct IDirectDrawSurface1;
struct IDirectDrawSurface7;
struct IDirectDrawSurface7Vtbl;

#ifndef RECON_FPTD_AddRef
#define RECON_FPTD_AddRef
typedef ULONG (__stdcall *AddRef)(struct IDirectDraw * This);
#endif
#ifndef RECON_FPTD_D3DEnumPixelFormatsCallback
#define RECON_FPTD_D3DEnumPixelFormatsCallback
typedef HRESULT (__stdcall *D3DEnumPixelFormatsCallback)(struct DDPIXELFORMAT * lpDDPixFmt, DWORD * lpContext);
#endif
#ifndef RECON_FPTD_QueryInterface
#define RECON_FPTD_QueryInterface
typedef HRESULT (__stdcall *QueryInterface)(struct IDirectDraw * This, IID * riid, LPVOID * ppvObj);
#endif
#ifndef RECON_FPTD_Release
#define RECON_FPTD_Release
typedef ULONG (__stdcall *Release)(struct IDirectDraw * This);
#endif

// Data types
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#include "Source/D2Direct3D/Src/d3dFloorCache.h"
#include "Source/D2Direct3D/Src/d3dFloorCache.h"
#include "Source/D2Direct3D/Src/d3dSubtileCache.h"
#include "Source/D2Direct3D/Src/d3dSubtileCache.h"
#include "Source/D2Direct3D/Src/d3dTextureCache.h"
#include "Source/D2Direct3D/Src/d3dTextureCache.h"
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#ifndef D2_DEFINED_IDirect3DDevice
#define D2_DEFINED_IDirect3DDevice
struct IDirect3DDevice {
    /* 0x00 */ struct Direct3DDevice7Vtable * lpVtbl;
};
#endif // D2_DEFINED_IDirect3DDevice
#ifndef D2_DEFINED_IDirect3DInterface7
#define D2_DEFINED_IDirect3DInterface7
struct IDirect3DInterface7 {
    /* 0x00 */ struct Direct3D7Vtable * lpVtbl;
};
#endif // D2_DEFINED_IDirect3DInterface7
#ifndef D2_DEFINED_IDirect3DTexture2
#define D2_DEFINED_IDirect3DTexture2
struct IDirect3DTexture2 {
    /* 0x00 */ struct IDirect3DTexture2Vtbl * lpVtbl;
};
#endif // D2_DEFINED_IDirect3DTexture2
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#ifndef D2_DEFINED_IDirect3DVertexBuffer
#define D2_DEFINED_IDirect3DVertexBuffer
struct IDirect3DVertexBuffer {
    /* 0x00 */ struct IDirect3DVertexBufferVtbl * lpVtbl;
};
#endif // D2_DEFINED_IDirect3DVertexBuffer
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#ifndef D2_DEFINED_IDirect3DViewport3
#define D2_DEFINED_IDirect3DViewport3
struct IDirect3DViewport3 {
    /* 0x00 */ struct IDirect3DViewport3Vtbl * lpVtbl;
};
#endif // D2_DEFINED_IDirect3DViewport3
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#ifndef D2_DEFINED_IDirectDraw1
#define D2_DEFINED_IDirectDraw1
struct IDirectDraw1 {
    /* 0x00 */ struct IDirectDraw1Vtbl * lpVtbl;
};
#endif // D2_DEFINED_IDirectDraw1
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#ifndef D2_DEFINED_IDirectDrawGammaControl
#define D2_DEFINED_IDirectDrawGammaControl
struct IDirectDrawGammaControl {
    /* 0x00 */ struct IDirectDrawGammaControlVtbl * lpVtbl;
};
#endif // D2_DEFINED_IDirectDrawGammaControl
#include "Source/D2Direct3D/Renderer/Direct3D.h"
#ifndef D2_DEFINED_IDirectDrawSurface7
#define D2_DEFINED_IDirectDrawSurface7
struct IDirectDrawSurface7 {
    /* 0x00 */ struct IDirectDrawSurface7Vtbl * lpVtbl;
};
#endif // D2_DEFINED_IDirectDrawSurface7
#include "Source/D2Direct3D/Renderer/Direct3D.h"

// Functions
namespace D2Direct3D::Renderer {
void __fastcall SetPalette(LPPALETTEENTRY pPalette);
BOOL __fastcall Initialize(HINSTANCE hInstance);
// @sourcefile .\Src\d3dCore.cpp
BOOL Release();
BOOL __fastcall CreateWindow(HWND hWnd, int nResolutionMode);
BOOL __fastcall BeginScene(BOOL bClear, BYTE nRed, BYTE nGreen, BYTE nBlue);
} // namespace D2Direct3D::Renderer

// Globals
namespace D2Direct3D::Renderer {
extern D2RendererFunctionsStrc Direct3DFunctionTable;
} // namespace D2Direct3D::Renderer
