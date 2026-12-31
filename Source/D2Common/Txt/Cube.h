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
struct D2PoolManagerStrc;
struct D2UnitStrc;

// Data types
#include "Source/D2Common/D2Common.h"
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
struct D2CubeModStrc {
    /* 0x00 */ int nNameId;
    /* 0x04 */ short nParam;
    /* 0x06 */ short nMin;
    /* 0x08 */ short nMax;
    /* 0x0A */ short nChance;
};

#endif // D2_MODULE_D2Common
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
// =============================================================================
// Global data (co-located with struct definitions)
// =============================================================================

namespace D2Common::Txt::Cube {

extern struct D2CubeMainTxt * pTxtCubeMain;

} // namespace D2Common::Txt::Cube

namespace D2Common::Txt::Cube {

// Function declarations
// Returns a pointer to a cube recipe by index. Validates index against nTxtCubeMainSize and returns pTxtCubeMain[index]. Returns NULL if index is out of bounds.
struct D2CubeMainTxt * __stdcall CUBE_GetRecipeByIndex(int32_t nIndex);
// Returns the total number of cube recipes loaded from CubMain.txt. Returns nTxtCubeMainSize global.
int32_t __stdcall CUBE_GetRecipeCount();
void __stdcall nullsub(struct D2UnitStrc * pUnit, uint32_t dwParam2);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
// Wrapper for parsing a single input item field from CubMain.txt. Calls CUBE_ParseInputItem to populate a D2CubeInputStrc at the specified index in the recipe's pInputItem array. Used during CubMain.txt loading.
void __fastcall CUBE_ParseInputItemField(char * pszField, struct D2CubeMainTxt * pLine, int32_t index, uint32_t dwUnused1, uint32_t dwUnused2, uint32_t dwUnused3);
// Parses a cubemain-style item description (see Vendors.txt). Returns 0 when the text names no item.
BOOL __stdcall ParseItemSpec(char * pszField, struct D2CubeInputStrc * pInput);
// Wrapper for parsing a single output item field from CubMain.txt. Calls CUBE_ParseOutputItem to populate a D2CubeOutputStrc at the specified index in the recipe's pOutputItem array. Used during CubMain.txt loading.
void __fastcall CUBE_ParseOutputItemField(char * pszField, struct D2CubeMainTxt * pLine, int32_t index, uint32_t dwUnused1, uint32_t dwUnused2, uint32_t dwUnused3);
void __fastcall DATATBLS_LinkerItemStatCost(char * pszStatName, int32_t * pnStatId, int32_t nParam3, int32_t nParam4, int32_t nParam5, int32_t nParam6);
// Loads and parses CubMain.txt (or cubeserver.txt/bin) into the pTxtCubeMain table. Allocates D2CubeMainTxt array, parses each line with 50+ fields including enabled, ladder, difficulty, class, op/param/value (conditions), nNumInputs, wVersion, 7 input descriptors (item code, quality, quantity, sockets, ethereal, etc.), and 3 output descriptors (type, level, quality, affixes, mods). Handles both text and binary formats. Stores result in pTxtCubeMain global.
void __fastcall CUBE_LoadCubeMainTable(struct D2PoolManagerStrc * pMemory);
// Frees the CubMain.txt table from memory. Called during game shutdown to clean up cube recipe data.
void __stdcall CUBE_FreeCubeMainTable();
void __stdcall FIELDTBLS_AllocPlayerData_NoOp(struct D2UnitStrc * dwUnused);
void __fastcall FIELDTBLS_FreePlayerData_STUB(struct D2UnitStrc * pUnit);
void __fastcall FIELDTBLS_InitTxtFiles_NoOp(struct D2PoolManagerStrc * pMemory);
void __stdcall FIELDTBLS_FreeTables_NoOp();
#endif // D2_MODULE_D2Common
// 5 internal functions (defined in .cpp)

} // namespace D2Common::Txt::Cube