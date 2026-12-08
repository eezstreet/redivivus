#include "Source/D2Common/DataTbls/TokTbls.h"
#include "Source/D2Common/Composit/Composit.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/Inventory/Inventory.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/DataTbls/TokTbls.data.h"

static int nTxtInventorySize = 0; D2_STATIC_GUARD(nTxtInventorySize, "nTxtInventorySize");
static D2InventoryTxt * pTxtInventory = 0; D2_STATIC_GUARD(pTxtInventory, "pTxtInventory");

namespace D2Common::DATATBLS::TokTbls {

// Builds the D2BinFieldInputStrc schema describing inventory.txt (the equipment/inventory grid layout panel) and compiles it via DataTbls::CompileTxt into the pTxtInventory table. Fields map per body-location screen rectangles (invLeft/Right/Top/Bottom, gridX/Y, gridBox W/H, and per-slot rArm/torso/lArm/head/neck/rHand/lHand/belt/feet/gloves left/right/top/bottom/width/height). Asserts the produced record count is exactly 0x20 (else fatal Fog error). Called once during table init; allocates from the passed D2PoolManagerStrc.
// 1.14d mac: 0014228b
void __fastcall TXT_AllocTxt_inventory(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc inventory[73] = {
      {"invLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"invRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"invTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"invBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"gridX", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10, 0},
      {"gridY", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11, 0},
      {"gridLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"gridRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"gridTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"gridBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"gridBoxWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x24, 0},
      {"gridBoxHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25, 0},
      {"rArmLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"rArmRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"rArmTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"rArmBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"rArmWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x38, 0},
      {"rArmHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x39, 0},
      {"torsoLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"torsoRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"torsoTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"torsoBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"torsoWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4c, 0},
      {"torsoHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4d, 0},
      {"lArmLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"lArmRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"lArmTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"lArmBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"lArmWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x60, 0},
      {"lArmHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x61, 0},
      {"headLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"headRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"headTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"headBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"headWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x74, 0},
      {"headHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x75, 0},
      {"neckLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x78, 0},
      {"neckRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x7c, 0},
      {"neckTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x80, 0},
      {"neckBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x84, 0},
      {"neckWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x88, 0},
      {"neckHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x89, 0},
      {"rHandLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x8c, 0},
      {"rHandRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x90, 0},
      {"rHandTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x94, 0},
      {"rHandBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x98, 0},
      {"rHandWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9c, 0},
      {"rHandHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9d, 0},
      {"lHandLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa0, 0},
      {"lHandRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa4, 0},
      {"lHandTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa8, 0},
      {"lHandBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xac, 0},
      {"lHandWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xb0, 0},
      {"lHandHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xb1, 0},
      {"beltLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb4, 0},
      {"beltRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb8, 0},
      {"beltTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xbc, 0},
      {"beltBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc0, 0},
      {"beltWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc4, 0},
      {"beltHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc5, 0},
      {"feetLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 200, 0},
      {"feetRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xcc, 0},
      {"feetTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd0, 0},
      {"feetBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd4, 0},
      {"feetWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd8, 0},
      {"feetHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd9, 0},
      {"glovesLeft", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xdc, 0},
      {"glovesRight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe0, 0},
      {"glovesTop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe4, 0},
      {"glovesBottom", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe8, 0},
      {"glovesWidth", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xec, 0},
      {"glovesHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xed, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    pTxtInventory = (D2InventoryTxt*)DataTbls::CompileTxt(pMemory, "inventory", inventory, &nTxtInventorySize, 0xf0);
    if (nTxtInventorySize == 0x20) {
      return;
    }

    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x70);
    exit(-1);
}

// 1.14d mac: 0014233b
void __stdcall FreeInventoryTable() {
    DataTbls::UnloadBin(pTxtInventory);
}

// nIndex in EAX: returns &pTxtInventory[nIndex], or NULL when nIndex > nTxtInventorySize (the bound is inclusive in the binary). Halts (InvTbls.cpp line 127, sgptInventoryInitStats) when the table is not loaded.
// Unreferenced in 1.14d (entry: aligned start after padding); was undefined code hidden by a CALL_RETURN override on its halt call. Lines from docs/data/win-assert-oracle.tsv.
// 1.14d mac: 001423bb
static D2InventoryTxt * __stdcall TXT_Inventory_GetLine(uint32_t nIndex) {
    if (!pTxtInventory) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x7f);
      exit(-1);
    }
    if (nIndex > (uint32_t)nTxtInventorySize) {
      return nullptr;
    }

    return pTxtInventory + nIndex;
}

// 1.14d mac: 0014235a
void __stdcall GetInvDimensions(int32_t neInventoryPage, int32_t nScreenMode, D2InventoryScreenCoordinates * pOutput) {
    uint32_t nTxtIndex = nScreenMode * 0x10 + neInventoryPage;
    if (!pTxtInventory) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x7f);
      exit(-1);
    } else {
      D2InventoryTxt* pTxtEntry;
      pTxtEntry = nTxtIndex > (uint32_t)nTxtInventorySize ? nullptr : pTxtInventory + nTxtIndex;
      if (!pTxtEntry) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x8c);
        exit(-1);
      }

      pOutput->nLeft = pTxtEntry->invLeft;
      pOutput->nRight = pTxtEntry->invRight;
      pOutput->nTop = pTxtEntry->nTop;
      pOutput->nBottom = pTxtEntry->invBottom;
      return;
    }
}

// Fills a D2GridScreenCoordinates struct with grid layout data for the given inventory page and screen mode. Indexes pTxtInventory by (nScreenMode*16 + eInventoryPage) and copies gridX/Y, pixel bounds (left/right/top/bottom), and cell size (width/height). Halts with an internal error if the table is null or index is out of range.
// 1.14d mac: 00142413
void __stdcall GetGridDimensions(int32_t neInventoryPage, int32_t nScreenMode, D2GridScreenCoordinates * pOutput) {
    uint32_t nTxtIndex = nScreenMode * 0x10 + neInventoryPage;
    if (!pTxtInventory) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x7f);
      exit(-1);
    } else {
      D2InventoryTxt* pTxtEntry;
      pTxtEntry = nTxtIndex > (uint32_t)nTxtInventorySize ? nullptr : pTxtInventory + nTxtIndex;
      if (!pTxtEntry) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x97);
        exit(-1);
      }

      *pOutput = pTxtEntry->sGrid;
      return;
    }
}

// 1.14d mac: 00142477
void __stdcall GetBodyDimensions(int32_t neInventoryPage, int32_t nScreenMode, D2InventoryEntryStrc * pOutput, eInventoryBodyLoc eBodyLoc) {
    D2InventoryEntryStrc* pDVar1;
    uint8_t byHeight;
    uint16_t wPadCopy;
    uint32_t nTxtIndex = nScreenMode * 0x10 + neInventoryPage;
    if (!pTxtInventory) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x7f);
      exit(-1);
    }
    D2InventoryTxt* pRow;
    if (nTxtIndex > (uint32_t)nTxtInventorySize) {
      goto bad_row;
    }
    pRow = pTxtInventory + nTxtIndex;
    if (!pRow) {
      bad_row:
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xa3);
      exit(-1);
    }
    pDVar1 = &pRow->pBody.rArm + eBodyLoc;
    if (!pDVar1) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xa5);
      exit(-1);
    }

    *pOutput = *pDVar1;
}

static void * keep_0065c140 = (0 ? (TXT_Inventory_GetLine(*(uint32_t *)0), (void *)0) : (void *)0);

} // namespace D2Common::DATATBLS::TokTbls
