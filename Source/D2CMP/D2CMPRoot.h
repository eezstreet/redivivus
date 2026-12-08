#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2CMP)
#error "D2CMP header included by a module that may not use D2CMP (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2CMP) && !defined(D2_LOADS_D2CMP)
#error "internal D2CMP header included from another module; include D2CMP's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2LRUCacheNodeStrc;
struct D2TileLibraryEntryStrc;

namespace D2CMP {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2CMP)
void __fastcall SPRITECACHE_LRU_FreeEntryCallback(struct D2LRUCacheNodeStrc * pEntry);
void __fastcall SPRITECACHE_LRU_RemoveCacheEntryCallback(struct D2LRUCacheNodeStrc * pEntry);
#endif // D2_MODULE_D2CMP

} // namespace D2CMP