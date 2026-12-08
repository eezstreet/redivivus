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
#include "Source/Storm/3rdparty/zlib/trees.h"

// Forward declarations
#ifndef RECON_FPTD_z_alloc_func
#define RECON_FPTD_z_alloc_func
typedef void * (__fastcall *z_alloc_func)(void * opaque, uint32_t items, uint32_t size);
#endif
#ifndef RECON_FPTD_z_free_func
#define RECON_FPTD_z_free_func
typedef void (__fastcall *z_free_func)(void * opaque, void * address);
#endif

// Data types
#include "Source/Storm/Storm.h"
#include "Source/Storm/Storm.h"
#include "Source/Storm/Storm.h"
#include "Source/Storm/Storm.h"
#include "Source/Storm/Storm.h"
namespace Storm::_3rdparty::zlib::deflate {

// Function declarations
uint32_t __fastcall deflate(z_stream * strm, int32_t flush);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
int __fastcall deflateResetKeep(z_stream * strm);
int __fastcall deflateSetHeader(z_stream * strm, gz_header * head);
int __fastcall deflatePending(z_stream * strm, uint32_t * pending, int * bits);
int __fastcall deflatePrime(z_stream * strm, int32_t bits, int32_t value);
int __fastcall deflateTune(z_stream * strm, int32_t good_length, int32_t max_lazy, int32_t nice_length, int32_t max_chain);
int32_t __fastcall deflateBound(z_stream * strm, uint32_t sourceLen);
uint32_t __fastcall deflateEnd(z_stream * strm);
int __fastcall deflateCopy(z_stream * dest, z_stream * source);
int32_t __fastcall deflate_stored(deflate_state * s, int32_t flush);
// zlib deflate_fast() - hash-chain matching, single pass compression strategy
int32_t __fastcall deflate_fast(deflate_state * s, int32_t flush);
int32_t __fastcall deflate_slow(deflate_state * s, int32_t flush);
int __fastcall deflateSetDictionary(z_stream * strm, uint8_t * dictionary, uint32_t dictLength);
int32_t __fastcall deflateReset(z_stream * strm);
int32_t __fastcall deflateInit2_(z_stream * strm, uint32_t level, int32_t method, int32_t windowBits, int32_t memLevel, uint32_t strategy, char * version, int32_t stream_size);
uint32_t __fastcall deflateParams(z_stream * strm, int32_t level, uint32_t strategy);
int __fastcall deflateInit_(z_stream * strm, uint32_t level, char * version, int32_t stream_size);
#endif // D2_MODULE_Storm
// 7 internal functions (defined in .cpp)

} // namespace Storm::_3rdparty::zlib::deflate