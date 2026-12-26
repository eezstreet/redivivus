#include "Source/D2Common/DataTbls/OverlayTbls.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/Dungeon/Dungeon.h"
#include "Source/D2Common/Drlg/Drlg.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/DataTbls/MonsterTbls.inline.h"
#include "Source/D2Common/DataTbls/OverlayTbls.data.h"

uint32_t gaOverlayVariantCodes2[12] = {
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x0,
    0x2074696c,
    0x20736564,
    0x20797668,
    0x20776273
}; D2_GLOBAL_GUARD(gaOverlayVariantCodes2, "gaOverlayVariantCodes2");

namespace D2Common::DATATBLS::OverlayTbls {

// Compiles Overlay.txt into the in-memory overlay table during data-table init. Declares the column schema (overlay name, filename, version, Frames, PreDraw, 1ofN, Dir, animrate, Beta, X/Yoffset, height/range/light fields, Trans, RGB color, NumDirections, LocalBlood) with field types and struct offsets, creates the overlay TxtLink lookup (STRUCT_CreateTxtLinkStrc) into sgtDataTable.pTxtOverlayLink, then calls DataTbls::CompileTxt (record size 0x84) storing the result in sgtDataTable.pTxtOverlay / nTxtOverlaySize. Allocates from pMemory. (Several column-name string literals decompile as raw global addresses; they are the in-binary .rdata column names.)
// 1.14d mac: 0014af34
void __fastcall TXT_AllocTxt_overlay(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc aFieldDefs[26] = {
      {"overlay", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &MonsterTbls::sgtDataTable.pTxtOverlayLink},
      {"Filename", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 2, 0},
      {"version", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x42, 0},
      {"Frames", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0}, //@ The number of frames of the overlay animation.
      {"PreDraw", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x48, 0},
      {"1ofN", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"Dir", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x50, 0}, //@ The number of directions of the overlay animation.
      {"Open", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x51, 0}, //@ 1 = the overlay is opened by the game (the first frames of it are played when the overlay starts). (Described from the data, not verified in the game code.)
      {"Beta", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x52, 0}, //@ 1 = the overlay is only used in the beta of the game. (Described from the data, not verified in the game code.)
      {"Xoffset", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"Yoffset", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"Height1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"Height2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"Height3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"Height4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"AnimRate", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"LoopWaitTime", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x78, 0},
      {"Trans", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x7c, 0},
      {"InitRadius", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"Radius", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0},
      {"Red", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x7d, 0},
      {"Green", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x7e, 0},
      {"Blue", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x7f, 0},
      {"NumDirections", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x80, 0},
      {"LocalBlood", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x81, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtOverlayLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\OverlayTbls.cpp", 0x38);
    MonsterTbls::sgtDataTable.pTxtOverlay = (D2OverlayTxt*)DataTbls::CompileTxt(pMemory, "overlay", aFieldDefs, &MonsterTbls::sgtDataTable.nTxtOverlaySize, 0x84);
}

// 1.14d mac: 0014afe1
void __stdcall OVERLAYTBLS_FreeOverlayTables() {
    Fog::Src::Excel::STRUCT_FreeTxtLink(MonsterTbls::sgtDataTable.pTxtOverlayLink);
    DataTbls::UnloadBin(MonsterTbls::sgtDataTable.pTxtOverlay);
    MonsterTbls::sgtDataTable.pTxtOverlay = 0;
}

// 1.14d mac: 0014b01e
int32_t __stdcall OVERLAYTBLS_Get1ofN(int32_t nOverlayId) {
    D2OverlayTxt* pOverlayTxt = nOverlayId >= 0 && nOverlayId < ITEMS::Items::sgptDataTable->nTxtOverlaySize ? ITEMS::Items::sgptDataTable->pTxtOverlay + nOverlayId : nullptr;
    if (!pOverlayTxt) {
      return 0;
    }

    return pOverlayTxt->_1ofN;
}

// 2022.01.09 - dzik
uint32_t __stdcall GetComponentsData(D2UnitStrc * pUnit, uint32_t nIndex) {
    if (pUnit && pUnit->eUnitType == eD2UnitType::UNIT_MONSTER) {
      D2MonStats2Txt* pMonStats2;
      if (nIndex >= 0x10) {
        return 0;
      }

      pMonStats2 = MonsterTbls::TXT_MonStats_GetMonStats2(pUnit->nClassId);
      if (!pMonStats2) {
        return 0;
      }

      return (uint32_t)pMonStats2->aComponents[nIndex];
    }

    return 0;
}

// Resolves the graphic-component (DCC/COF token) for one of a monster's render components by index and variant. Validates the unit is a monster, reads its MonStats2 component table, bounds-checks the variant, and looks up the base comp-code via DATATBLS_GetCompCodeByIndex. For Act II monsters it may override the component from the gnOverlayTblsCount / gnOverlayTblsMaxId tables depending on the monster's validated base class id (special-cases base id 0xaa). Returns the resolved component token (cast as D2UnitStrc*), or NULL for non-monsters / out-of-range component or variant.
// 1.14d mac: 0017bf6d
uint32_t __stdcall MONSTER_GetComponentOverlay(D2UnitStrc * pUnit, uint32_t nComponentIdx, uint32_t nVariantIdx) {
    // Static local variables (originally global data)
    static uint32_t * gnOverlayTblsCount[16] = {
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes,
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[37],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[7],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[7],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[7],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[10],
    nullptr,
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[20],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[25],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[25],
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr
}; D2_STATIC_GUARD(gnOverlayTblsCount, "D2Common::DATATBLS::OverlayTbls::MONSTER_GetComponentOverlay::gnOverlayTblsCount");
    static uint32_t * gnOverlayTblsMaxId[16] = {
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[40],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[37],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[40],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[40],
    (uint32_t*)&D2Common::DATATBLS::OverlayTbls::gaOverlayVariantCodes[40],
    nullptr,
    (uint32_t*)&gaOverlayVariantCodes2[11],
    nullptr,
    gaOverlayVariantCodes2,
    gaOverlayVariantCodes2,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr
}; D2_STATIC_GUARD(gnOverlayTblsMaxId, "D2Common::DATATBLS::OverlayTbls::MONSTER_GetComponentOverlay::gnOverlayTblsMaxId");

    if ((pUnit ? pUnit->eUnitType : eD2UnitType::UNIT_COUNT) == eD2UnitType::UNIT_MONSTER) {
      D2MonStats2Txt* pMonStats2 = nComponentIdx < 0x10 ? MonsterTbls::TXT_MonStats_GetMonStats2(pUnit->nClassId) : 0;
      if (!pMonStats2) {
        return 0;
      }
      if (pMonStats2->aComponents[nComponentIdx] <= nVariantIdx) {
        return 0;
      }

      uint32_t nResult = DataTbls::DATATBLS_GetCompCodeByIndex((uint32_t)pMonStats2->aCompCodes[nVariantIdx + nComponentIdx * 0xc]);
      D2RoomStrc* pRoom = Units::UNITS_GetRoom(pUnit);
      if (pRoom && Drlg::GetActNoFromLevelNumber(DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom)) == eAct::ACT_II) {
        int32_t nBaseClassId = MonsterTbls::ValidateClassId(MonsterTbls::TXT_MonStats_GetBaseId(pUnit));
        if (nBaseClassId) {
          if (nBaseClassId == eD2MonsterClassId::MonsterUnitSkeletonArcher && gnOverlayTblsMaxId[nComponentIdx]) {
            nResult = gnOverlayTblsMaxId[nComponentIdx][nVariantIdx];
          }
        } else if (gnOverlayTblsCount[nComponentIdx]) {
          nResult = gnOverlayTblsCount[nComponentIdx][nVariantIdx];
        }
      }

      return nResult;
    }

    return 0;
}

// 2022.01.09 - dzik
uint32_t __stdcall OVERLAYTBLS_GetMonsterComponentOverlay(int32_t nMonStatId, uint32_t nComponentIdx, uint32_t nVariantIdx) {
    if (nComponentIdx >= 0x10) {
      return 0;
    }

    D2MonStats2Txt* pMonStats2 = nullptr;
    if (nMonStatId >= 0 && nMonStatId < ITEMS::Items::sgptDataTable->nTxtMonStatsSize) {
      int nMonStats2Idx = (int)ITEMS::Items::sgptDataTable->pTxtMonStats[nMonStatId].MonStatsEx;
      pMonStats2 = nMonStats2Idx >= 0 && nMonStats2Idx < ITEMS::Items::sgptDataTable->nTxtMonStatsExSize ? ITEMS::Items::sgptDataTable->pTxtMonStatsEx + nMonStats2Idx : nullptr;
    }
    if (!pMonStats2) {
      return 0;
    }
    if (pMonStats2->aComponents[nComponentIdx] <= nVariantIdx) {
      return 0;
    }

    return DataTbls::DATATBLS_GetCompCodeByIndex((uint32_t)pMonStats2->aCompCodes[nVariantIdx + nComponentIdx * 0xc]);
}

} // namespace D2Common::DATATBLS::OverlayTbls