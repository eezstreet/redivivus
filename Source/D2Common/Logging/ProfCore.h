#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Common)
#error "D2Common header included by a module that may not use D2Common (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Common) && !defined(D2_LOADS_D2Common)
#error "internal D2Common header included from another module; include D2Common's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Data types
#include "Source/D2Common/D2Common.h"
namespace D2Common::Logging::ProfCore {

// Function declarations
void __stdcall CloseProfCore();
// @sourcefile .\Logging\ProfCore.cpp
void __stdcall D2ProfileDump();
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
// Adds the QueryPerformanceCounter ticks elapsed since liStart to gaProfilingDumpFrequency[nIndex].liTime and counts the call.
// Provenance: 1.14d asm 00611660-006116a3 (SUB/SBB [EBP+8]/[EBP+0xc], RET 8).
void __fastcall PROFCORE_AccumulateTime(int nIndex, LARGE_INTEGER liStart);
#endif // D2_MODULE_D2Common

} // namespace D2Common::Logging::ProfCore