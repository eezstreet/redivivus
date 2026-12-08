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
#include "Source/D2Common/D2StatInfoStrc.h"

// Forward declarations
struct D2PoolManagerStrc;
struct D2UnitStrc;
struct SGAMEDATA;
enum class eD2Skills : uint32_t;
enum class eD2States : uint32_t;
enum class eD2UnitType : uint32_t;
struct D2StatListExStrc;
#ifndef RECON_FPTD_PFN_StatExpireCallback
#define RECON_FPTD_PFN_StatExpireCallback
typedef void (__fastcall *PFN_StatExpireCallback)(struct D2UnitStrc * pUnit, eD2States eState, struct D2StatListExStrc * nParam);
#endif
#ifndef RECON_FPTD_fpStatListExChangeCb
#define RECON_FPTD_fpStatListExChangeCb
typedef void (__fastcall *fpStatListExChangeCb)(::SGAMEDATA * pGame, struct D2UnitStrc * pUnit, struct D2UnitStrc * pItemOwner, eD2Skills eSkill, int32_t nOldValue, int32_t nNewValue);
#endif

struct D2StatListExStrc;

// Data types
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"