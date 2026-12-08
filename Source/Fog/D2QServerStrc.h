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

// Data types
#ifndef D2_DEFINED_D2QServerClientIpHashBucketTable
#define D2_DEFINED_D2QServerClientIpHashBucketTable
typedef struct D2QServerClientConnectionStrc * * D2QServerClientIpHashBucketTable;

#endif // D2_DEFINED_D2QServerClientIpHashBucketTable
#include "Source/Fog/Fog.h"
#include "Source/Fog/Fog.h"