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
struct StormLinkStrc;

namespace Storm::Source::SSystem {

// Function declarations
BOOL __stdcall SSYSTEM_SetSystemOption(uint32_t nOptionId, uint32_t * pValue, int32_t nValueSize);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
void __stdcall SSYSTEM_Initialize();
// @blizzard StormGetInstance (STORM.CPP)
HMODULE __stdcall StormGetInstance();
void __stdcall __break();
void __stdcall SSYSTEM_SetShutdownFlag(BOOL bShutdown);
void __stdcall StaticInit_6ca890();
#endif // D2_MODULE_Storm

} // namespace Storm::Source::SSystem