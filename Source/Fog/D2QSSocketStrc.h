#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Fog)
#error "Fog header included by a module that may not use Fog (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Fog) && !defined(D2_LOADS_Fog)
#error "internal Fog header included from another module; include Fog's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2QSQueueEntryStrc;
#ifndef RECON_FPTD_fpD2QSSocketPacketHandler
#define RECON_FPTD_fpD2QSSocketPacketHandler
typedef int (__fastcall *fpD2QSSocketPacketHandler)(uint8_t * pPacketBuf, int nPacketSize, void * pContext);
#endif

// Data types
#include "Source/Fog/Fog.h"
#include "Source/Fog/Fog.h"
#include "Source/Fog/Fog.h"