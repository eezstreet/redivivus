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

// Forward declarations
struct D2BinFieldInputStrc;
struct D2CharSelCompStrc;
struct D2CharSelStrc;
struct D2GfxDataStrc;
struct D2PoolManagerStrc;
struct DC6;

// Data types
#include "Source/D2Win/D2Win.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2Win/D2Win.h"
namespace D2Win::Src::D2Comp {

// Function declarations
void __stdcall D2COMP_DestroyCompositeUnit(struct D2CharSelCompStrc * pCharSel, int32_t bUnlink);
void __stdcall D2COMP_SetUnitDisplayStrings(struct D2CharSelCompStrc * pCompUnit, uint16_t * wszText1, uint16_t * wszText2, uint16_t * wszText3, uint16_t * wszText4, int32_t nDisplayFlags, int32_t nExtraData);
BOOL __fastcall D2COMP_SetAnimationMode(struct D2CharSelCompStrc * pCompUnit, int32_t nAnimMode);
void __stdcall D2COMP_SetSelectionAndAuraImages(struct DC6 * pDC6, struct DC6 * pDC62);
void __stdcall D2COMP_CreateCompositeUnit(struct D2CharSelCompStrc * pCompUnit, uint32_t nPlayerClassId, uint32_t nAnimMode, uint8_t * pbyEquipSlots, char * szText);
void __stdcall D2COMP_FreeAllCompositeUnits();
void __stdcall D2COMP_SetAnimationSpeed(struct D2CharSelCompStrc * pCompUnit, uint8_t bySpeed);
int __stdcall D2COMP_GetNumFrames(struct D2CharSelCompStrc * pCompUnit);
void __stdcall D2COMP_SetCurrentFrame(struct D2CharSelCompStrc * pCompUnit, uint32_t nTargetFrame);
void __stdcall D2COMP_SetScreenX(struct D2CharSelCompStrc * pCompUnit, int32_t nScreenX);
void __stdcall D2COMP_SetScreenY(struct D2CharSelCompStrc * pCompUnit, int32_t nScreenY);
uint32_t __stdcall D2COMP_GetFlags(struct D2CharSelCompStrc * pCompUnit);
void __stdcall D2COMP_SetFlags(struct D2CharSelCompStrc * pCharSel, uint32_t dwFlags);
char * __stdcall D2COMP_GetTitlePrefix(uint32_t nCharClass, uint32_t nTitleRank, int32_t bExpansion);
struct D2CharSelCompStrc * __stdcall AllocCharSelectComponent(uint32_t nPlayerClassId, int32_t nAnimMode, uint8_t * pbyEquipSlots, char * szText);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Win)
void __fastcall D2COMP_PopulateComponentFromCOF(struct D2CharSelCompStrc * pCOFData, struct D2GfxDataStrc * pGfxData);
uint8_t * __fastcall D2COMP_GetPaletteTransformTable(uint32_t nPaletteShift);
void __fastcall D2COMP_DrawUnitShadow(struct D2CharSelCompStrc * pCompUnit);
BOOL __fastcall D2COMP_DrawCompositeUnit(struct D2CharSelCompStrc * pCompUnit, int32_t nDrawColor);
int32_t __stdcall D2COMP_TruncateStringToFitWidth(uint16_t * wszText, int32_t nMaxWidth);
void __stdcall D2COMP_AddTextLineToLayout(uint16_t * wszText, uint8_t * pLayoutBase, int * pnLineCount, int * pnMaxWidth, int * pnTotalHeight);
void * __fastcall D2COMP_ZeroBuffer512(void * pBuffer);
void __fastcall D2COMP_UnlinkCompositeUnit(struct D2CharSelStrc * pCharSel);
void * __stdcall D2COMP_LoadExcelTxtFile(struct D2PoolManagerStrc * pMemory, char * szFileBaseName, char * szFileExt, uint32_t * pnSize);
void * __stdcall LoadTxt(struct D2PoolManagerStrc * pMemory, char * szTxtName, struct D2BinFieldInputStrc * pBinFields, uint32_t * pSize, int32_t nLineLength);
void __fastcall D2COMP_AllocTxt_Items(struct D2PoolManagerStrc * pMemory);
int32_t __stdcall D2COMP_IsItemTypeDescendant(int32_t nItemType, int32_t nAncestorType);
struct D2CharSelCompStrc * __stdcall D2COMP_GetCompositeUnitListHead();
struct D2CharSelCompStrc * __stdcall D2COMP_GetNextCompositeUnit(struct D2CharSelCompStrc * pCompUnit);
void __stdcall D2COMP_LoadAllItemPalettes();
void __stdcall D2COMP_InitEmblemColorTables();
int __fastcall D2COMP_DrawUnitNameAndTitle(struct D2CharSelCompStrc * pCompUnit);
BOOL __fastcall DRAW_OOG_ChannelPlayers(struct D2CharSelCompStrc * pA3Q6Data);
void __stdcall D2COMP_AllocTxt_EverythingItems();
#endif // D2_MODULE_D2Win
// 16 internal functions (defined in .cpp)

} // namespace D2Win::Src::D2Comp