#include <stdio.h>
#include "Source/D2Common/Vendor/Vendors.h"
#include "Source/D2Common/Quests/Core/QuestBits.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/Txt/Cube.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/d2_pool.h"

// Redivivus: what a vendor sells is a row of Vendors.txt, not columns of weapons.txt, armor.txt and misc.txt. A row has up to
// D2_MAX_VENDOR_SLOTS stock slots; Npc.txt points an NPC at its row.
static D2VendorsTxt * sgpTxtVendors = 0;
static int nTxtVendorsSize = 0;
static D2TxtLinkStrc * sgpTxtVendorsLink = 0;

// The column names of the slots: Item1, Min1, Max1, MagicMin1, MagicMax1, MagicLvl1, Quest1, Item2, ...
#define D2_VENDOR_SLOT_COLUMNS 7
static char gaVendorColumnNames[D2_MAX_VENDOR_SLOTS * D2_VENDOR_SLOT_COLUMNS][16];

namespace D2Common::Vendors {

D2TxtLinkStrc * * __stdcall GetVendorsLink() {
    return &sgpTxtVendorsLink;
}

// Compiles Vendors.txt. Must run before Npc.txt, which links to it by name.
void __fastcall TXT_AllocTxt_vendors(D2PoolManagerStrc * pMemory) {
    //@file vendors | Vendors.txt | This file lists what the vendors of the game sell. Each row is one vendor, and Npc.txt names the row of an NPC in its Vendor column. A vendor has up to 64 stock slots, numbered Item1 to Item64 with the columns Min, Max, MagicMin, MagicMax, MagicLvl and Quest after each.
    D2BinFieldInputStrc aVendors[5 + D2_MAX_VENDOR_SLOTS * D2_VENDOR_SLOT_COLUMNS + 1] = {
      {"Vendor", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0x00, &sgpTxtVendorsLink}, //@ A name for the vendor. Npc.txt names it in its Vendor column. It must be different for every row.
      {"Act", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x04, 0}, //@ The act of the vendor, from 0 (act I) to 4 (act V). It caps the level of the items in the store in normal difficulty.
      {"Repair", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x08, 0}, //@ 1 = the vendor repairs items.
      {"Gamble", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x0c, 0}, //@ 1 = the vendor lets the player gamble.
      // Slot 1 is written out so that the schema of the file can read it; slots 2 to 64 are added by the loop below.
      {"Item1", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x10, 0}, //@ What the slot sells, written like an input of CubeMain.txt: an item code, an item type, a unique or set item name, followed by quality and flag tokens (for example "mag", "eth", "sock"). An item type sells every item of the type that can spawn. | repeat 64
      {"Min1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0}, //@ The least number of normal items of the slot in the store. | repeat 64
      {"Max1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0}, //@ The most number of normal items of the slot in the store. | repeat 64
      {"MagicMin1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0}, //@ The least number of magic items of the slot in the store. | repeat 64
      {"MagicMax1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0}, //@ The most number of magic items of the slot in the store. | repeat 64
      {"MagicLvl1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0}, //@ The store level from which the magic items of the slot appear. | repeat 64
      {"Quest1", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x64, 0}, //@ The key of a quest. The slot is sold only to a player who finished it. Empty = always sold. | repeat 64
    };
    int32_t nField = 4 + D2_VENDOR_SLOT_COLUMNS;
    for (int32_t i = 1; i < D2_MAX_VENDOR_SLOTS; i++) {
      const int32_t nBase = 0x10 + i * sizeof(D2VendorSlotTxt);
      char* szNames = gaVendorColumnNames[i * D2_VENDOR_SLOT_COLUMNS];
      snprintf(szNames + 0 * 16, 16, "Item%d", i + 1);
      snprintf(szNames + 1 * 16, 16, "Min%d", i + 1);
      snprintf(szNames + 2 * 16, 16, "Max%d", i + 1);
      snprintf(szNames + 3 * 16, 16, "MagicMin%d", i + 1);
      snprintf(szNames + 4 * 16, 16, "MagicMax%d", i + 1);
      snprintf(szNames + 5 * 16, 16, "MagicLvl%d", i + 1);
      snprintf(szNames + 6 * 16, 16, "Quest%d", i + 1);
      aVendors[nField++] = {szNames + 0 * 16, eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, nBase + 0x00, 0}; //@ What the slot sells, written like an input of CubeMain.txt: an item code, an item type, a unique or set item name, followed by quality and flag tokens (for example "mag", "eth", "sock"). An item type sells every item of the type that can spawn.
      aVendors[nField++] = {szNames + 1 * 16, eD2BinFieldInputType::FIELDTYPE_INT, 0, nBase + 0x40, 0}; //@ The least number of normal items of the slot in the store.
      aVendors[nField++] = {szNames + 2 * 16, eD2BinFieldInputType::FIELDTYPE_INT, 0, nBase + 0x44, 0}; //@ The most number of normal items of the slot in the store.
      aVendors[nField++] = {szNames + 3 * 16, eD2BinFieldInputType::FIELDTYPE_INT, 0, nBase + 0x48, 0}; //@ The least number of magic items of the slot in the store.
      aVendors[nField++] = {szNames + 4 * 16, eD2BinFieldInputType::FIELDTYPE_INT, 0, nBase + 0x4c, 0}; //@ The most number of magic items of the slot in the store.
      aVendors[nField++] = {szNames + 5 * 16, eD2BinFieldInputType::FIELDTYPE_INT, 0, nBase + 0x50, 0}; //@ The store level from which the magic items of the slot appear.
      aVendors[nField++] = {szNames + 6 * 16, eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, nBase + 0x54, 0}; //@ The key of a quest. The slot is sold only to a player who finished it. Empty = always sold.
    }

    aVendors[nField] = {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0};
    sgpTxtVendorsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\Vendor\\Vendors.cpp", 0x20);
    sgpTxtVendors = (D2VendorsTxt*)D2Common::DATATBLS::DataTbls::CompileTxt(pMemory, "vendors", aVendors, &nTxtVendorsSize, sizeof(D2VendorsTxt));
    if (nTxtVendorsSize > D2_MAX_VENDORS) {
      nTxtVendorsSize = D2_MAX_VENDORS;
    }

    // The quest gates of the slots are read once, here (see ValidateQuestGates).
    for (int32_t nRow = 0; nRow < nTxtVendorsSize; nRow++) {
      for (int32_t nSlot = 0; nSlot < D2_MAX_VENDOR_SLOTS; nSlot++) {
        D2Common::QuestBits::QUESTBITS_ParseGate(sgpTxtVendors[nRow].aSlots[nSlot].szQuest, &sgpTxtVendors[nRow].aSlots[nSlot].sGate);
      }
    }
}

void __stdcall TXT_FreeTxt_Vendors() {
    if (sgpTxtVendors) {
      D2Common::DATATBLS::DataTbls::UnloadBin(sgpTxtVendors);
    }

    if (sgpTxtVendorsLink) {
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgpTxtVendorsLink);
    }

    sgpTxtVendors = 0;
    sgpTxtVendorsLink = 0;
    nTxtVendorsSize = 0;
}

int32_t __stdcall GetVendorCount() {
    return nTxtVendorsSize;
}

D2VendorsTxt * __stdcall GetVendorLine(int32_t nVendor) {
    if (nVendor < 0 || nVendor >= nTxtVendorsSize) {
      return nullptr;
    }

    return &sgpTxtVendors[nVendor];
}

D2NpcTxt * __stdcall GetNpcLine(int32_t nMonsterClass) {
    return D2Common::DATATBLS::MonsterTbls::TXT_npc_GetLine(nMonsterClass);
}

int32_t __stdcall GetVendorOfNpc(int32_t nMonsterClass) {
    const D2NpcTxt* pNpcTxt = D2Common::DATATBLS::MonsterTbls::TXT_npc_GetLine(nMonsterClass);
    if (!pNpcTxt || pNpcTxt->nVendor < 0 || pNpcTxt->nVendor >= nTxtVendorsSize) {
      return -1;
    }

    return pNpcTxt->nVendor;
}

// Appends one problem of a gate to the report. Returns 1 when there was one.
static int32_t VENDORS_CheckGate(const D2QuestGateStrc * pGate, const char * szGate, const char * szWhere, char * szOut, int32_t nSize) {
    char szWhy[160];
    if (D2Common::QuestBits::QUESTBITS_GateIsValid(pGate, szGate, szWhy, sizeof(szWhy))) {
      return 0;
    }

    const int32_t nLen = (int32_t)strlen(szOut);
    snprintf(szOut + nLen, nSize - nLen, "%s: %s\n", szWhere, szWhy);
    return 1;
}

int32_t __stdcall ValidateQuestGates(char * szOut, int32_t nSize) {
    int32_t nProblems = 0;
    char szWhere[96];
    if (nSize > 0) {
      szOut[0] = '\0';
    }

    for (int32_t nRow = 0; nRow < D2Common::DATATBLS::MonsterTbls::TXT_npc_GetCount(); nRow++) {
      const D2NpcTxt * pNpcTxt = D2Common::DATATBLS::MonsterTbls::TXT_npc_GetRow(nRow);
      const char * aszGates[7] = {pNpcTxt->szHireQuest, pNpcTxt->szIdentifyQuest, pNpcTxt->szImbueQuest, pNpcTxt->szSocketQuest, pNpcTxt->szPersonalizeQuest, pNpcTxt->szRespecQuest, pNpcTxt->szTravelQuest};
      static const char * aszColumns[7] = {"HireQuest", "IdentifyQuest", "ImbueQuest", "SocketQuest", "PersonalizeQuest", "RespecQuest", "TravelQuest"};
      for (int32_t nGate = 0; nGate < 7; nGate++) {
        snprintf(szWhere, sizeof(szWhere), "Npc.txt, the NPC of monster class %d, %s", pNpcTxt->npc, aszColumns[nGate]);
        nProblems += VENDORS_CheckGate(&pNpcTxt->aGates[nGate], aszGates[nGate], szWhere, szOut, nSize);
      }
    }

    for (int32_t nRow = 0; nRow < nTxtVendorsSize; nRow++) {
      for (int32_t nSlot = 0; nSlot < D2_MAX_VENDOR_SLOTS; nSlot++) {
        const D2VendorSlotTxt * pSlot = &sgpTxtVendors[nRow].aSlots[nSlot];
        snprintf(szWhere, sizeof(szWhere), "Vendors.txt, row %d, Quest%d", nRow + 1, nSlot + 1);
        nProblems += VENDORS_CheckGate(&pSlot->sGate, pSlot->szQuest, szWhere, szOut, nSize);
      }
    }

    return nProblems;
}

int32_t __stdcall ParseItemSpec(char * pszField, D2CubeInputStrc * pInput) {
    return D2Common::Txt::Cube::ParseItemSpec(pszField, pInput);
}

} // namespace D2Common::Vendors
