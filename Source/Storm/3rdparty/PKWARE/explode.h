#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Storm)
#error "Storm header included by a module that may not use Storm (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Storm) && !defined(D2_LOADS_Storm)
#error "internal Storm header included from another module; include Storm's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
#ifndef RECON_FPTD_pfnPkwareRead
#define RECON_FPTD_pfnPkwareRead
typedef uint32_t (*pfnPkwareRead)(void * pBuf, uint32_t * pnSize, void * pParam);
#endif
#ifndef RECON_FPTD_pfnPkwareWrite
#define RECON_FPTD_pfnPkwareWrite
typedef void (*pfnPkwareWrite)(void * pBuf, uint32_t * pnSize, void * pParam);
#endif

// Data types
#include "Source/Storm/Storm.h"
namespace Storm::_3rdparty::PKWARE::explode {

// Function declarations
// PKWARE Data Compression Library explode(): callback-driven decompressor.
uint8_t explode(pfnPkwareRead pfnRead, pfnPkwareWrite pfnWrite, struct TDcmpStruct * pWorkBuf, void * pUserData);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
uint32_t Expand(struct TDcmpStruct * pItemData);
uint32_t DecodeLit(struct TDcmpStruct * pDcmp);
int DecodeDist(struct TDcmpStruct * pClientSideData, int nMatchLength);
BOOL WasteBits(struct TDcmpStruct * pClientSideData, uint32_t nBitCount);
void GenDecodeTabs(int nCount, uint8_t * pBitsTable, uint8_t * pBaseTable, char * pOutTable);
void GenAscTabs(struct TDcmpStruct * pState);
void lmemcpy(uint32_t * pDst, uint32_t * pSrc, uint32_t nSize);
#endif // D2_MODULE_Storm

} // namespace Storm::_3rdparty::PKWARE::explode