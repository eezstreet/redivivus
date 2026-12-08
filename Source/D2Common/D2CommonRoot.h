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

// Forward declarations
struct D2MissileCalcContextStrc;
struct D2RoomExStrc;
struct D2UnitStrc;

namespace D2Common {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
int __fastcall ITEMTBLS_CalcExpr_ParseTokenType(char * szKey);
int __fastcall ITEMTBLS_CalcExpr_GetConstTwo(int nFunctionIndex);
// Callback used by missile calc VM evaluator; maps calc opcode/context to GetSpecialParamValue.
int32_t __fastcall MISSILE_CalcVMCallback_GetSpecialParam(uint32_t nCalcOp, struct D2MissileCalcContextStrc * pCalcCtx);
#endif // D2_MODULE_D2Common
// 2 internal functions (defined in .cpp)

} // namespace D2Common