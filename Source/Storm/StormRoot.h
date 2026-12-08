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
#include "Source/Storm/Source/SFile.h"

// Forward declarations
struct D2MPQFileStrc;
struct D2StormAsyncCompletionStrc;
#ifndef RECON_FPTD_fnStormAsyncCompletion
#define RECON_FPTD_fnStormAsyncCompletion
typedef uint32_t (__stdcall *fnStormAsyncCompletion)(void * pReadBuffer, uint32_t nBytesRead, struct D2StormAsyncCompletionStrc * pSelf);
#endif

// Data types
#include "Source/Storm/Storm.h"
#include "Source/Storm/Storm.h"
#include "Source/Storm/Source/SComp.h"
namespace Storm {

// Function declarations
// @blizzard SMsgBreakHandlerChain (SMSG.CPP)
int __stdcall SMsgBreakHandlerChain(void * pUnderMouse);

} // namespace Storm
