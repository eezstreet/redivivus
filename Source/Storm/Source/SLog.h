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

// Data types
#include "Source/Storm/Storm.h"
namespace Storm::Source::SLog {

// Function declarations
// @blizzard SLogClose (SLOG.CPP)
void __stdcall SLogClose(uint32_t nHandle);
// @blizzard SLogCreate (SLOG.CPP)
BOOL __stdcall SLogCreate(LPCSTR szFileName, uint32_t dwUnused, int * pnHandleOut);
// Adds nDelta to the log's indent (D2SLogStrc.nIndent) and returns the previous indent; 0 if nHandle has no log.
// Provenance: 1.14d asm 00420120 (SLOG_LockLog, [ctx+0x14] += delta); caller BNET_LogIndent.
int32_t __stdcall SLogSetIndent(uint32_t nHandle, int32_t nDelta);
// @blizzard SLogWrite (SLOG.CPP)
void SLogWrite(uint32_t nHandle, char * szFormat, ...);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
// @blizzard SLogInitialize (SLOG.CPP)
void __stdcall SLogInitialize();
#endif // D2_MODULE_Storm
// 7 internal functions (defined in .cpp)

} // namespace Storm::Source::SLog
