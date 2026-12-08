// Public interface of D2Glide: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Glide)
#error "D2Glide header included by a module that may not use D2Glide (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2GfxCellNodeStrc;
struct D2GlideVertexStrc;
struct D2GroundSubTileStrc;
struct D2RendererFunctionsStrc;
struct D2TileLibraryEntryStrc;
struct GlFloorCacheNodeStrc;
struct GlSubtileCacheNodeStrc;
struct GlTextureCacheNodeStrc;
struct GlTextureCacheStrc;

// Data types
#include "Source/D2Glide/Renderer/Glide.h"
#include "Source/D2Glide/Renderer/Glide.h"
#include "Source/D2Glide/Renderer/Glide.h"
#include "Source/D2Glide/Renderer/Glide.h"
#include "Source/D2Glide/Renderer/Glide.h"
#include "Source/D2Glide/Src/glFloorCache.h"
#include "Source/D2Glide/Src/glFloorCache.h"
#include "Source/D2Glide/Src/glSubtileCache.h"
#include "Source/D2Glide/Src/glSubtileCache.h"
#include "Source/D2Glide/Src/glTextureCache.h"

// Functions
namespace D2Glide::Renderer::Glide {
BOOL __fastcall CreateWindow(HWND hWnd, int32_t nResolutionMode);
} // namespace D2Glide::Renderer::Glide

// Globals
namespace D2Glide::Renderer::Glide {
extern D2RendererFunctionsStrc GlideFunctionTable;
} // namespace D2Glide::Renderer::Glide
