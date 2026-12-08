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
namespace Storm::_3rdparty::PKWARE::implode {

// Function declarations
// PKWARE Data Compression Library implode(): the callback-driven compressor, sibling of
// PKWARE_explode at 006b01b0.
// @basis six parameters in DCL implode order - (read callback, write callback, work buffer, user param,
// *type, *dict_size) - and exactly one caller in the binary,
// Storm::Source::SSComp::SCOMP_PKWareImplode, which passes SCOMP_PKWareReadCallback (0041dec0),
// SCOMP_PKWareWriteCallback (0041df00), an allocated work buffer, the stream state, &nCompType and
// &nDictSize. Nothing else references it, and the six-argument shape with two trailing uint out-params
// belongs to no other function in the DCL.
// @note Still filed under compiler:: for the same reason as PKWARE_explode - the DCL is third-party
// code statically linked into several modules and which translation unit owns it is not established.
uint32_t implode(pfnPkwareRead pfnRead, pfnPkwareWrite pfnWrite, struct TCmpStruct * pWorkBuf, void * pUserData, uint32_t * pnType, uint32_t * pnDictSize);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
void WriteCmpData(struct TCmpStruct * pCmp);
int FindRep(struct TCmpStruct * pCmpState, uint8_t * pbSrcPos);
void OutputBits(struct TCmpStruct * pCmp, uint32_t nBitCount, uint32_t nBitValue);
void lmemcpy(uint32_t * pDst, uint32_t * pSrc, uint32_t nSize);
void lmemset(uint32_t * pDst, uint8_t byFill, uint32_t nSize);
void FlushBuf(struct TCmpStruct * pCmp);
void SortBuffer(struct TCmpStruct * pCmp, uint8_t * pbStart, uint8_t * pbEnd);
#endif // D2_MODULE_Storm

} // namespace Storm::_3rdparty::PKWARE::implode