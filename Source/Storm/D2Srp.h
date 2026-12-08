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
#include "Source/Bnclient/SRP/SRP.h"
#include "Source/Storm/Source/SBig.h"

// Data types
D2_PACKED_BEGIN struct __attribute__((packed)) BigData {
    /* 0x000 */ BigBuffer sPrimary; // the number itself; every SBig* wrapper passes the handle as this BigBuffer
    /* 0x014 */ BigStack sStack; // scratch stack at +0x14; SBigMul/Div/PowMod pass handle+0x14 as the BigStack
    /* 0x158 */ TSGrowableArray_Uc sOutBuffer; // byte output buffer at +0x158 filled by SBigToBinary*/ToStr*/ToStream*
}; D2_PACKED_END

#include "Source/Storm/Storm.h"