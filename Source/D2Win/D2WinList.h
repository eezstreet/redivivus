#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Win)
#error "D2Win header included by a module that may not use D2Win (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Win) && !defined(D2_LOADS_D2Win)
#error "internal D2Win header included from another module; include D2Win's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/D2ControlStrc.h"

// Forward declarations
struct D2WinListEntry;

// Data types
#include "Source/D2Win/D2Win.h"
D2_PACKED_BEGIN struct __attribute__((packed)) D2WinList {
    /* 0x00 */ D2ControlStrc sControl;
    /* 0x40 */ D2WinListEntries sEntriesControl; // D2WinList +0x40..+0x6b (allocation is 0x6c). Ctor: +0x00 font type, +0x04 font table value, +0x08 that >>2, +0x10 item count, +0x14 = -1, +0x18 visible rows - 1. +0x20 widest text, +0x24 entry chain head, +0x28 selected entry
}; D2_PACKED_END
