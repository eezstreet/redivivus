#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/Quests/Core/QuestBits.h"
#include "Source/D2Common/D2ParsedTreasureClassStrc.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/DataTbls/AnimTbls.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/DataTbls/DataTbls.inline.h"
#include "Source/D2Headers/d2_pool.h"
#include "Source/D2Common/Vendor/Vendors.h"
#include "Source/D2Common/Skills/SkillExperience.h"

#ifndef D2_REALLOC_POOL_AT
#define D2_REALLOC_POOL_AT(pPool, p, size, szFile, nLine) Fog::Memory::ReAllocServerMemory((pPool), (p), (size), (szFile), (nLine), 0)
#endif

static D2MonItemPercentTxt * pMonItemPercentTxt = 0; D2_STATIC_GUARD(pMonItemPercentTxt, "pMonItemPercentTxt");
static D2UniqueNameTablesStrc gsTxtUniqueNameTables = {}; D2_STATIC_GUARD(gsTxtUniqueNameTables, "gsTxtUniqueNameTables");
static unsigned int gnAutoItemTypeTCCount = {}; D2_STATIC_GUARD(gnAutoItemTypeTCCount, "gnAutoItemTypeTCCount");
static unsigned short gwMonsterTblsDefaultId = {}; D2_STATIC_GUARD(gwMonsterTblsDefaultId, "gwMonsterTblsDefaultId");

namespace D2Common::DATATBLS::MonsterTbls {

static inline void FilterNameString(char * szText1, char * szText2) {
    char cChar;
    if (*szText1 == '\0') {
      cChar = ' ';
      *szText2 = ' ';
      szText2[1] = ' ';
      szText2[2] = ' ';
    } else {
      *szText2 = *szText1;
      if (szText1[1] == '\0') {
        szText2[1] = ' ';
        szText2[2] = ' ';
        szText2[3] = ' ';
        return;
      }

      szText2[1] = szText1[1];
      if (szText1[2] == '\0') {
        szText2[2] = ' ';
        szText2[3] = ' ';
        return;
      }

      szText2[2] = szText1[2];
      cChar = szText1[3];
      if (cChar == '\0') {
        szText2[3] = ' ';
        return;
      }
    }

    szText2[3] = cChar;
}

// Post-processes all MonStats entries after TXT load: for each monster resolves its base MonStats ID (fixing out-of-range back-references), then queries AnimData to compute and store the scaled walk-anim frame count (offset +0x26) and run-anim frame count (offset +0x28), clamped to 0x7FFF, accounting for Velocity/Run speed overrides from the base monster.
void __stdcall MONSTERTBLS_AllocateTransformArrays(int32_t nMonStatsSize) {
    int nMonIdx = 0;
    if (nMonStatsSize <= 0) {
      return;
    }

    do {
      int nBaseMonStatsId = sgtDataTable.pTxtMonStats[nMonIdx].BaseId;
      if (nBaseMonStatsId < 0 || nBaseMonStatsId >= nMonStatsSize) {
        sgtDataTable.pTxtMonStats[nMonIdx].BaseId = (short int)nMonIdx;
        nBaseMonStatsId = nMonIdx;
      }

      D2AnimDataRecordStrc* pAnimData = AnimTbls::ANIMDATA_GetAnimDataForUnit(nullptr, nBaseMonStatsId, 2, 1, nullptr);
      uint32_t nSpeed = pAnimData->nAnimSpeed;
      if (nBaseMonStatsId != nMonIdx && sgtDataTable.pTxtMonStats[nBaseMonStatsId].Velocity > 0) {
        nSpeed = sgtDataTable.pTxtMonStats[nMonIdx].Velocity * nSpeed / sgtDataTable.pTxtMonStats[nBaseMonStatsId].Velocity;
      }
      nSpeed = nSpeed > 0 ? nSpeed : 0;
      sgtDataTable.pTxtMonStats[nMonIdx].wWalkAnimSpeed = (short int)(nSpeed < 0x7fff ? nSpeed : 0x7fff);

      if (nMonIdx >= 0x19a) {
        nSpeed = AnimTbls::ANIMDATA_GetAnimDataForUnit(nullptr, nBaseMonStatsId, 0xf, 1, nullptr)->nAnimSpeed;
      } else {
        nSpeed = sgtDataTable.pTxtMonStats[nBaseMonStatsId].wWalkAnimSpeed / 2;
      }
      if (nBaseMonStatsId != nMonIdx && sgtDataTable.pTxtMonStats[nBaseMonStatsId].Run > 0) {
        nSpeed = sgtDataTable.pTxtMonStats[nMonIdx].Run * nSpeed / sgtDataTable.pTxtMonStats[nBaseMonStatsId].Run;
      }
      nSpeed = nSpeed > 0 ? nSpeed : 0;
      sgtDataTable.pTxtMonStats[nMonIdx].wRunAnimSpeed = (short int)(nSpeed < 0x7fff ? nSpeed : 0x7fff);
      nMonIdx++;
    } while (nMonIdx < nMonStatsSize);
}

void __stdcall MONSTERTBLS_FreeTransformArrays() {
    for (short int nMonIdx = 0; nMonIdx < sgtDataTable.nTxtMonStatsSize; nMonIdx++) {
      D2MonStatsTxt* pMonStats = sgtDataTable.pTxtMonStats;
      short int nClassMember = pMonStats[nMonIdx].BaseId;
      int nChainId = 0;
      short int nNextInClass;
      do {
        if (nClassMember == nMonIdx) {
          pMonStats[nMonIdx].nChainId = (uint8_t)nChainId;
          pMonStats = sgtDataTable.pTxtMonStats;
        }

        nNextInClass = pMonStats[nClassMember].NextInClass;
        nChainId++;
      } while (nClassMember != nNextInClass && nChainId <= 0xff && (nClassMember = nNextInClass, nNextInClass >= 0));

      pMonStats[nMonIdx].nMaxChainId = (uint8_t)nChainId;
    }
}

// 1.14d mac: 00146c43
int32_t __stdcall MONSTERTBLS_GetUpgradeDataByMonStatsId(int32_t nMonStatsId, uint32_t * pnMaxChainId, int32_t * pnChainId) {
    if (nMonStatsId >= 0 && nMonStatsId < sgtDataTable.nTxtMonStatsSize) {
      if (pnMaxChainId) {
        *pnMaxChainId = (uint32_t)sgtDataTable.pTxtMonStats[nMonStatsId].nMaxChainId;
      }
      if (pnChainId) {
        *pnChainId = (uint32_t)sgtDataTable.pTxtMonStats[nMonStatsId].nChainId;
      }

      return (uint32_t)sgtDataTable.pTxtMonStats[nMonStatsId].nChainId;
    }
    if (pnMaxChainId) {
      *pnMaxChainId = 0;
    }
    if (pnChainId) {
      *pnChainId = 0;
    }

    return 0;
}

// TXT field linker for a MonStats skill slot (index nSkillIdx, max 7): zeroes the skill mode byte and sequence ID, then resolves szText as a monster mode name (via FilterNameString + monmode link) or falls back to a monster sequence ID (via monseq link). Writes mode byte to pMonStats+0x180+idx and seq short to +0x188+idx*2.
// 1.14d mac: 00146cc0
void __fastcall MONSTERTBLS_ParseMonStatsField(char * szText, char * pRecord, uint32_t nSkillIdx, int32_t nMonStatsOffset, int32_t nReserved1, int32_t nReserved2) {
    if (!(pRecord && nSkillIdx <= 7)) {
      return;
    }

    pRecord[nSkillIdx + 0x180] = '\0';
    short int nSkillId = *(short int*)(pRecord + (nSkillIdx * 2 + 0x170));
    *(short int*)(pRecord + (nSkillIdx * 2 + 0x188)) = -1;
    if (!(nSkillId >= 0 && szText)) {
      return;
    }

    if (strlen(szText) <= 3) {
      char szModeName[4];
      uint32_t dwModeCode;
      strcpy(szModeName, szText);
      FilterNameString(szModeName, (char*)&dwModeCode);
      char nModeId = (char)Fog::Src::Excel::GetClassIdFromName(sgtDataTable.pTxtMonModeLink, dwModeCode, 1);
      pRecord[nSkillIdx + 0x180] = nModeId;
      if (nModeId >= 0 && nModeId != '\x0e') {
        return;
      }
    }

    pRecord[nSkillIdx + 0x180] = '\x0e';
    *(short int*)(pRecord + (nSkillIdx * 2 + 0x188)) = (short int)Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtMonSeqLink, szText, 1);
}

// Loads and compiles monstats.txt into the engine's runtime MonStats table. Builds the column schema as a stack D2BinFieldInputStrc array (Id/BaseId/NextInClass/NameStr/DescStr/Code/TransLvl/... with per-field type/offset/linker), wiring the field linkers to sgtDataTable.pTxtMonStatsLink (most fields), pTxtMonSoundsLink (sound fields), and DATATBLS_LookupStringId for the string-key name/desc columns, then hands the schema + pMemory to the standard DATATBLS bin-compile/alloc routine to populate the MonStats table. pMemory passed in ECX (thiscall/fastcall-style); large alloca'd stack frame.
// 1.14d mac: 00146df7
void __fastcall TXT_AllocTxt_monstats(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc monstats[254] = {
      {"Id", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &sgtDataTable.pTxtMonStatsLink},
      {"BaseId", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 2, &sgtDataTable.pTxtMonStatsLink},
      {"NextInClass", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 4, &sgtDataTable.pTxtMonStatsLink},
      {"NameStr", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 6, (void*)DataTbls::DATATBLS_LookupStringId},
      {"DescStr", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 8, (void*)DataTbls::DATATBLS_LookupStringId},
      {"Code", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x10, 0},
      {"TransLvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4d, 0},
      {"MonSound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x14, &sgtDataTable.pTxtMonSoundsLink},
      {"UMonSound", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x16, &sgtDataTable.pTxtMonSoundsLink},
      {"MonStatsEx", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x18, &sgtDataTable.pTxtMonStats2Link},
      {"MonType", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1c, &sgtDataTable.pTxtMonTypeLink},
      {"MonProp", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1a, &sgtDataTable.pTxtMonPropLink},
      {"AI", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x1e, &sgtDataTable.pTxtMonAiLink},
      {"spawn", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x20, &sgtDataTable.pTxtMonStatsLink},
      {"spawnx", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x22, 0},
      {"spawny", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23, 0},
      {"spawnmode", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x24, &sgtDataTable.pTxtMonModeLink},
      {"minion1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x26, &sgtDataTable.pTxtMonStatsLink},
      {"minion2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x28, &sgtDataTable.pTxtMonStatsLink},
      {"PartyMin", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2c, 0},
      {"PartyMax", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2d, 0},
      {"Rarity", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2e, 0},
      {"MinGrp", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2f, 0},
      {"MaxGrp", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x30, 0},
      {"sparsePopulate", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x31, 0},
      {"Velocity", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x32, 0},
      {"Run", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x34, 0},
      {"Align", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4c, 0},
      {"enabled", eD2BinFieldInputType::FIELDTYPE_BIT, 0x19, 0xc, 0},
      {"rangedtype", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1c, 0xc, 0},
      {"placespawn", eD2BinFieldInputType::FIELDTYPE_BIT, 0x17, 0xc, 0},
      {"isSpawn", eD2BinFieldInputType::FIELDTYPE_BIT, 0, 0xc, 0},
      {"isMelee", eD2BinFieldInputType::FIELDTYPE_BIT, 1, 0xc, 0},
      {"noRatio", eD2BinFieldInputType::FIELDTYPE_BIT, 2, 0xc, 0},
      {"SetBoss", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 0xc, 0},
      {"BossXfer", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 0xc, 0},
      {"boss", eD2BinFieldInputType::FIELDTYPE_BIT, 6, 0xc, 0},
      {"primeevil", eD2BinFieldInputType::FIELDTYPE_BIT, 7, 0xc, 0},
      {"opendoors", eD2BinFieldInputType::FIELDTYPE_BIT, 3, 0xc, 0},
      {"npc", eD2BinFieldInputType::FIELDTYPE_BIT, 8, 0xc, 0},
      {"interact", eD2BinFieldInputType::FIELDTYPE_BIT, 9, 0xc, 0},
      {"inventory", eD2BinFieldInputType::FIELDTYPE_BIT, 0x18, 0xc, 0},
      {"inTown", eD2BinFieldInputType::FIELDTYPE_BIT, 10, 0xc, 0},
      {"lUndead", eD2BinFieldInputType::FIELDTYPE_BIT, 0xb, 0xc, 0},
      {"hUndead", eD2BinFieldInputType::FIELDTYPE_BIT, 0xc, 0xc, 0},
      {"demon", eD2BinFieldInputType::FIELDTYPE_BIT, 0xd, 0xc, 0},
      {"flying", eD2BinFieldInputType::FIELDTYPE_BIT, 0xe, 0xc, 0},
      {"killable", eD2BinFieldInputType::FIELDTYPE_BIT, 0xf, 0xc, 0},
      {"switchai", eD2BinFieldInputType::FIELDTYPE_BIT, 0x10, 0xc, 0},
      {"noaura", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1b, 0xc, 0},
      {"nomultishot", eD2BinFieldInputType::FIELDTYPE_BIT, 0x11, 0xc, 0},
      {"neverCount", eD2BinFieldInputType::FIELDTYPE_BIT, 0x12, 0xc, 0},
      {"petIgnore", eD2BinFieldInputType::FIELDTYPE_BIT, 0x13, 0xc, 0},
      {"deathDmg", eD2BinFieldInputType::FIELDTYPE_BIT, 0x14, 0xc, 0},
      {"genericSpawn", eD2BinFieldInputType::FIELDTYPE_BIT, 0x15, 0xc, 0},
      {"zoo", eD2BinFieldInputType::FIELDTYPE_BIT, 0x16, 0xc, 0},
      {"MissA1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3a, &sgtDataTable.pTxtMissilesLink},
      {"MissA2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3c, &sgtDataTable.pTxtMissilesLink},
      {"MissS1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3e, &sgtDataTable.pTxtMissilesLink},
      {"MissS2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x40, &sgtDataTable.pTxtMissilesLink},
      {"MissS3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x42, &sgtDataTable.pTxtMissilesLink},
      {"MissS4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x44, &sgtDataTable.pTxtMissilesLink},
      {"MissC", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x46, &sgtDataTable.pTxtMissilesLink},
      {"MissSQ", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x48, &sgtDataTable.pTxtMissilesLink},
      {"TreasureClass1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x86, &sgtDataTable.pTxtMonsterTblsLink}, //@ The treasure class that the monster drops from in Normal difficulty. There are four, one for each kind of monster: 1 = normal, 2 = champion, 3 = unique, 4 = quest. | ref treasureclassex.Treasure Class
      {"TreasureClass2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x88, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TreasureClass3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x8a, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TreasureClass4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x8c, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TreasureClass1(N)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x8e, &sgtDataTable.pTxtMonsterTblsLink}, //@ The same as TreasureClass1 in Nightmare difficulty. | ref treasureclassex.Treasure Class
      {"TreasureClass2(N)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x90, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TreasureClass3(N)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x92, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TreasureClass4(N)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x94, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TreasureClass1(H)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x96, &sgtDataTable.pTxtMonsterTblsLink}, //@ The same as TreasureClass1 in Hell difficulty. | ref treasureclassex.Treasure Class
      {"TreasureClass2(H)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x98, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TreasureClass3(H)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x9a, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TreasureClass4(H)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x9c, &sgtDataTable.pTxtMonsterTblsLink}, //@ ditto
      {"TCQuestId", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9e, 0},
      {"TCQuestCP", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9f, 0},
      {"threat", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4e, 0},
      {"aidel", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x4f, 0},
      {"aidel(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x50, 0},
      {"aidel(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x51, 0},
      {"aidist", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x52, 0},
      {"aidist(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x53, 0},
      {"aidist(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x54, 0},
      {"aip1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x56, 0},
      {"aip1(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x58, 0},
      {"aip1(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x5a, 0},
      {"aip2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x5c, 0},
      {"aip2(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x5e, 0},
      {"aip2(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x60, 0},
      {"aip3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x62, 0},
      {"aip3(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 100, 0},
      {"aip3(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x66, 0},
      {"aip4", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x68, 0},
      {"aip4(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x6a, 0},
      {"aip4(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x6c, 0},
      {"aip5", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x6e, 0},
      {"aip5(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x70, 0},
      {"aip5(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x72, 0},
      {"aip6", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x74, 0},
      {"aip6(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x76, 0},
      {"aip6(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x78, 0},
      {"aip7", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x7a, 0},
      {"aip7(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x7c, 0},
      {"aip7(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x7e, 0},
      {"aip8", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x80, 0},
      {"aip8(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x82, 0},
      {"aip8(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x84, 0},
      {"Level", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xaa, 0},
      {"Level(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xac, 0},
      {"Level(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xae, 0},
      {"SkillDamage", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xa8, &sgtDataTable.pTxtSkillsLink},
      {"NoShldBlock", eD2BinFieldInputType::FIELDTYPE_BIT, 0x1a, 0xc, 0}, //@ 1 = the attacks of the monster cannot be blocked with a shield.
      {"Drain", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa0, 0},
      {"Drain(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa1, 0},
      {"Drain(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa2, 0},
      {"ToBlock", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa3, 0},
      {"ToBlock(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa4, 0},
      {"ToBlock(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa5, 0},
      {"Crit", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa6, 0},
      {"MinHP", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb0, 0},
      {"MinHP(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb2, 0},
      {"MinHP(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb4, 0},
      {"MaxHP", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb6, 0},
      {"MaxHP(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xb8, 0},
      {"MaxHP(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xba, 0},
      {"AC", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xbc, 0},
      {"AC(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xbe, 0},
      {"AC(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xc0, 0},
      {"Exp", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xd4, 0},
      {"Exp(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xd6, 0},
      {"Exp(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xd8, 0},
      {"A1TH", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xc2, 0},
      {"A1TH(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xc4, 0},
      {"A1TH(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xc6, 0},
      {"A1MinD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xda, 0},
      {"A1MinD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xdc, 0},
      {"A1MinD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xde, 0},
      {"A1MaxD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xe0, 0},
      {"A1MaxD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xe2, 0},
      {"A1MaxD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xe4, 0},
      {"A2TH", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 200, 0},
      {"A2TH(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xca, 0},
      {"A2TH(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xcc, 0},
      {"A2MinD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xe6, 0},
      {"A2MinD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xe8, 0},
      {"A2MinD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xea, 0},
      {"A2MaxD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xec, 0},
      {"A2MaxD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xee, 0},
      {"A2MaxD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf0, 0},
      {"S1TH", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xce, 0},
      {"S1TH(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xd0, 0},
      {"S1TH(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xd2, 0},
      {"S1MinD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf2, 0},
      {"S1MinD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf4, 0},
      {"S1MinD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf6, 0},
      {"S1MaxD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xf8, 0},
      {"S1MaxD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xfa, 0},
      {"S1MaxD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xfc, 0},
      {"El1Mode", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0xfe, &sgtDataTable.pTxtMonModeLink},
      {"El1Type", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x101, &sgtDataTable.pTxtElemTypesLink},
      {"El1Pct", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x104, 0},
      {"El1Pct(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x105, 0},
      {"El1Pct(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x106, 0},
      {"El1MinD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x10e, 0},
      {"El1MinD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x110, 0},
      {"El1MinD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x112, 0},
      {"El1MaxD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x120, 0},
      {"El1MaxD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x122, 0},
      {"El1MaxD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x124, 0},
      {"El1Dur", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x132, 0},
      {"El1Dur(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x134, 0},
      {"El1Dur(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x136, 0},
      {"El2Mode", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0xff, &sgtDataTable.pTxtMonModeLink},
      {"El2Type", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x102, &sgtDataTable.pTxtElemTypesLink},
      {"El2Pct", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x107, 0},
      {"El2Pct(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x108, 0},
      {"El2Pct(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x109, 0},
      {"El2MinD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x114, 0},
      {"El2MinD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x116, 0},
      {"El2MinD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x118, 0},
      {"El2MaxD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x126, 0},
      {"El2MaxD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x128, 0},
      {"El2MaxD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x12a, 0},
      {"El2Dur", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x138, 0},
      {"El2Dur(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x13a, 0},
      {"El2Dur(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x13c, 0},
      {"El3Mode", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x100, &sgtDataTable.pTxtMonModeLink},
      {"El3Type", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x103, &sgtDataTable.pTxtElemTypesLink},
      {"El3Pct", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10a, 0},
      {"El3Pct(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10b, 0},
      {"El3Pct(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10c, 0},
      {"El3MinD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x11a, 0},
      {"El3MinD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x11c, 0},
      {"El3MinD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x11e, 0},
      {"El3MaxD", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 300, 0},
      {"El3MaxD(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x12e, 0},
      {"El3MaxD(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x130, 0},
      {"El3Dur", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x13e, 0},
      {"El3Dur(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x140, 0},
      {"El3Dur(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x142, 0},
      {"ColdEffect", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x168, 0},
      {"ColdEffect(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x169, 0},
      {"ColdEffect(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x16a, 0},
      {"ResDm", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x144, 0},
      {"ResDm(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x146, 0},
      {"ResDm(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x148, 0},
      {"ResMa", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x14a, 0},
      {"ResMa(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x14c, 0},
      {"ResMa(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x14e, 0},
      {"ResFi", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x150, 0},
      {"ResFi(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x152, 0},
      {"ResFi(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x154, 0},
      {"ResLi", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x156, 0},
      {"ResLi(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x158, 0},
      {"ResLi(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x15a, 0},
      {"ResCo", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x15c, 0},
      {"ResCo(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x15e, 0},
      {"ResCo(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x160, 0},
      {"ResPo", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x162, 0},
      {"ResPo(N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x164, 0},
      {"ResPo(H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x166, 0},
      {"SendSkills", eD2BinFieldInputType::FIELDTYPE_UINT, 0, 0x16c, 0},
      {"Skill1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x170, &sgtDataTable.pTxtSkillsLink},
      {"Sk1mode", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 0, (void*)MONSTERTBLS_ParseMonStatsField},
      {"Sk1lvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x198, 0},
      {"Skill2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x172, &sgtDataTable.pTxtSkillsLink},
      {"Sk2mode", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 1, (void*)MONSTERTBLS_ParseMonStatsField},
      {"Sk2lvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x199, 0},
      {"Skill3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x174, &sgtDataTable.pTxtSkillsLink},
      {"Sk3mode", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 2, (void*)MONSTERTBLS_ParseMonStatsField},
      {"Sk3lvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19a, 0},
      {"Skill4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x176, &sgtDataTable.pTxtSkillsLink},
      {"Sk4mode", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 3, (void*)MONSTERTBLS_ParseMonStatsField},
      {"Sk4lvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19b, 0},
      {"Skill5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x178, &sgtDataTable.pTxtSkillsLink},
      {"Sk5mode", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 4, (void*)MONSTERTBLS_ParseMonStatsField},
      {"Sk5lvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19c, 0},
      {"Skill6", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x17a, &sgtDataTable.pTxtSkillsLink},
      {"Sk6mode", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 5, (void*)MONSTERTBLS_ParseMonStatsField},
      {"Sk6lvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19d, 0},
      {"Skill7", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x17c, &sgtDataTable.pTxtSkillsLink},
      {"Sk7mode", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 6, (void*)MONSTERTBLS_ParseMonStatsField},
      {"Sk7lvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19e, 0},
      {"Skill8", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x17e, &sgtDataTable.pTxtSkillsLink},
      {"Sk8mode", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 7, (void*)MONSTERTBLS_ParseMonStatsField},
      {"Sk8lvl", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19f, 0},
      {"DamageRegen", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1a0, 0},
      {"SplEndDeath", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a4, 0},
      {"SplGetModeChart", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a5, 0},
      {"SplEndGeneric", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a6, 0},
      {"SplClientEnd", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a7, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonStatsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0x209);
    sgtDataTable.pTxtMonStats = (D2MonStatsTxt*)DataTbls::CompileTxt(pMemory, "monstats", monstats, &sgtDataTable.nTxtMonStatsSize, 0x1a8);
#if !defined(_WIN32) && D2_OS_MAC
    {
      // The 16-bit fields of the record, as offset pairs the Mac build byte-swaps in place.
      int aSwapFields[] = {2, 0x188, 2, 0x18a, 2, 0x18c, 2, 0x18e, 2, 0x190, 2, 0x192, 2, 0x194, 2, 0x196, 0, 0};
      DataTbls::DATATBLS_SwapTableRecords(aSwapFields, sgtDataTable.nTxtMonStatsSize, sgtDataTable.pTxtMonStats, 0x1a8);
    }
#endif
    if (sgtDataTable.nTxtMonStatsSize >= 0x7fff) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x21c);
      exit(-1);
    }

    MONSTERTBLS_FreeTransformArrays();
    MONSTERTBLS_AllocateTransformArrays(sgtDataTable.nTxtMonStatsSize);
}

// Computes level/difficulty-scaled monster combat stats from monstats.txt + monlvl.txt into the caller-supplied pnOutStats[] array. Inputs: nMonStatsId (monstats row), bIsChampion (selects champion HP/AC/XP/TH/DM column triplet), nDifficultyIdx (0-2, clamped), nMonLevel (clamped to monlvl table), nStatFlags (bitmask 0x1..0x100 selecting which stat groups to fill: HP, AC, XP, to-hit/damage, elemental). Per the monstat noRatio flag, values are either taken raw from the monstats row or scaled against the monlvl base via D2ApplyPercent(base, percent, 100). Returns 1 on success, 0 if the monstats/monlvl row is out of range or null. Pure stat computation; no unit mutation.
// 1.14d mac: 00147118
BOOL __stdcall MONSTER_CalculateLevelScaledStats(int32_t nMonStatsId, int32_t bIsChampion, uint32_t nDifficultyIdx, int32_t nMonLevel, uint32_t nStatFlags, D2MonStatsInitStrc * pOutStats) {
    int32_t nScaledStat;
    D2MonStatsTxt* pMonStatsTxt = nMonStatsId >= 0 && nMonStatsId < ITEMS::Items::sgptDataTable->nTxtMonStatsSize ? ITEMS::Items::sgptDataTable->pTxtMonStats + nMonStatsId : nullptr;
    if (!pMonStatsTxt) {
      return 0;
    }

    int nClampedLevel = ITEMS::Items::sgptDataTable->nTxtMonLvlSize - 1;
    if (nMonLevel < nClampedLevel) {
      nClampedLevel = nMonLevel;
    }

    D2MonLvlTxt* pMonLvlEntry = nClampedLevel >= 0 && nClampedLevel < ITEMS::Items::sgptDataTable->nTxtMonLvlSize ? ITEMS::Items::sgptDataTable->pTxtMonLvl + nClampedLevel : nullptr;
    if (!pMonLvlEntry) {
      return 0;
    }

    uint32_t nClampedDiff = (int)nDifficultyIdx <= 0 ? 0 : nDifficultyIdx;
    if ((int)nClampedDiff >= 2) {
      nClampedDiff = 2;
    }

    uint32_t nChampionIdx = (uint32_t)(bIsChampion != 0);
    if (nStatFlags & 1) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nMinHP = (int)pMonStatsTxt->aMinHP[nClampedDiff];
        pOutStats->nMaxHP = (int)pMonStatsTxt->aMaxHP[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->HP[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aMinHP[nClampedDiff], 100);
        pOutStats->nMinHP = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->HP[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aMaxHP[nClampedDiff], 100);
        pOutStats->nMaxHP = nScaledStat;
      }
    }
    if (nStatFlags & 2) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nAC = (int)pMonStatsTxt->aAC[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->AC[nClampedDiff + nChampionIdx * 3], (int)pMonStatsTxt->aAC[nClampedDiff], 100);
        pOutStats->nAC = nScaledStat;
      }
    }
    if (nStatFlags & 4) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nExp = (int)pMonStatsTxt->aExp[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->XP[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aExp[nClampedDiff], 100);
        pOutStats->nExp = nScaledStat;
      }
    }
    if (nStatFlags & 8) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nTH = (int)pMonStatsTxt->aA1TH[nClampedDiff];
        pOutStats->nA1MinD = (int)pMonStatsTxt->aA1MinD[nClampedDiff];
        pOutStats->nA1MaxD = (int)pMonStatsTxt->aA1MaxD[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->TH[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aA1TH[nClampedDiff], 100);
        pOutStats->nTH = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aA1MinD[nClampedDiff], 100);
        pOutStats->nA1MinD = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aA1MaxD[nClampedDiff], 100);
        pOutStats->nA1MaxD = nScaledStat;
      }
    }
    if (nStatFlags & 0x10) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nTH = (int)pMonStatsTxt->aA2TH[nClampedDiff];
        pOutStats->nA2MinD = (int)pMonStatsTxt->aA2MinD[nClampedDiff];
        pOutStats->nA2MaxD = (int)pMonStatsTxt->aA2MaxD[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->TH[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aA2TH[nClampedDiff], 100);
        pOutStats->nTH = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aA2MinD[nClampedDiff], 100);
        pOutStats->nA2MinD = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aA2MaxD[nClampedDiff], 100);
        pOutStats->nA2MaxD = nScaledStat;
      }
    }
    if (nStatFlags & 0x20) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nTH = (int)pMonStatsTxt->aS1TH[nClampedDiff];
        pOutStats->nS1MinD = (int)pMonStatsTxt->aS1MinD[nClampedDiff];
        pOutStats->nS1MaxD = (int)pMonStatsTxt->aS1MaxD[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->TH[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aS1TH[nClampedDiff], 100);
        pOutStats->nTH = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aS1MinD[nClampedDiff], 100);
        pOutStats->nS1MinD = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aS1MaxD[nClampedDiff], 100);
        pOutStats->nS1MaxD = nScaledStat;
      }
    }
    if (nStatFlags & 0x40) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nS1MinD = (int)pMonStatsTxt->aEl1MinD[nClampedDiff];
        pOutStats->nS1MaxD = (int)pMonStatsTxt->aEl1MaxD[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aEl1MinD[nClampedDiff], 100);
        pOutStats->nElMinD = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aEl1MaxD[nClampedDiff], 100);
        pOutStats->nElMaxD = nScaledStat;
      }

      pOutStats->nElDur = (int)pMonStatsTxt->aEl1Dur[nClampedDiff];
    }
    if (nStatFlags & 0x80) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nS1MinD = (int)pMonStatsTxt->aEl2MinD[nClampedDiff];
        pOutStats->nS1MaxD = (int)pMonStatsTxt->aEl2MaxD[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aEl2MinD[nClampedDiff], 100);
        pOutStats->nElMinD = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aEl2MaxD[nClampedDiff], 100);
        pOutStats->nElMaxD = nScaledStat;
      }

      pOutStats->nElDur = (int)pMonStatsTxt->aEl2Dur[nClampedDiff];
    }
    if (nStatFlags & 0x100) {
      if (pMonStatsTxt->aFlagBytes[0] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
        pOutStats->nS1MinD = (int)pMonStatsTxt->aEl3MinD[nClampedDiff];
        pOutStats->nS1MaxD = (int)pMonStatsTxt->aEl3MaxD[nClampedDiff];
      } else {
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aEl3MinD[nClampedDiff], 100);
        pOutStats->nElMinD = nScaledStat;
        nScaledStat = DataTbls::D2ApplyPercent(pMonLvlEntry->DM[nChampionIdx * 3 + nClampedDiff], (int)pMonStatsTxt->aEl3MaxD[nClampedDiff], 100);
        pOutStats->nElMaxD = nScaledStat;
      }

      pOutStats->nElDur = (int)pMonStatsTxt->aEl3Dur[nClampedDiff];
    }

    return 1;
}

// The walk steps a whole record view one table pointer at a time, so anSize[0] of the view is
// anSize[i] only while a pointer and an int have one size: on 64-bit it would reach anSize[2]
// and then 8 bytes past the record (the low half of pMonItemPercentTxt). There each table is
// indexed.
// 1.14d mac: 001480df
void __stdcall TXT_UnloadUniqueMonsterNameTables() {
#if D2_ARCH_X86
    D2UniqueNameTablesStrc* ppEntry = &gsTxtUniqueNameTables;
    do {
      if (ppEntry->apTable[0]) {
        DataTbls::UnloadBin(ppEntry->apTable[0]);
        ppEntry->apTable[0] = 0;
        ppEntry->anSize[0] = 0;
      }

      ppEntry = (D2UniqueNameTablesStrc*)(ppEntry->apTable + 1);
    } while ((intptr_t)ppEntry < (intptr_t)(gsTxtUniqueNameTables.apTable + _countof(gsTxtUniqueNameTables.apTable)));
#elif D2_ARCH_X64 || D2_ARCH_ARM64
    for (size_t nTable = 0; nTable < _countof(gsTxtUniqueNameTables.apTable); nTable++) {
      if (gsTxtUniqueNameTables.apTable[nTable]) {
        DataTbls::UnloadBin(gsTxtUniqueNameTables.apTable[nTable]);
        gsTxtUniqueNameTables.apTable[nTable] = 0;
        gsTxtUniqueNameTables.anSize[nTable] = 0;
      }
    }
#else
#error "MonsterTbls.cpp: no record layout for this architecture"
#endif
}

// 1.14d mac: 001481a3
uint16_t * __fastcall MONSTER_GetRandomUniquePrefix(D2UnitStrc * pUnit) {
    if (!(pUnit && gsTxtUniqueNameTables.anSize[1] > 0)) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    uint32_t nRandIdx = Seed::RANDOM_RandomNumberSelector(&pUnit->sSeed, gsTxtUniqueNameTables.anSize[1]);
    if (!gsTxtUniqueNameTables.apTable[1][nRandIdx]) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    uint16_t* pLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(gsTxtUniqueNameTables.apTable[1][nRandIdx]);
    if (!pLocaleStr) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    return pLocaleStr;
}

// 1.14d mac: 001481c1
uint16_t * __fastcall MONSTER_GetRandomUniqueSuffix(D2UnitStrc * pUnit) {
    if (!(pUnit && gsTxtUniqueNameTables.anSize[2] > 0)) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    uint32_t nRandIdx = Seed::RANDOM_RandomNumberSelector(&pUnit->sSeed, gsTxtUniqueNameTables.anSize[2]);
    if (!gsTxtUniqueNameTables.apTable[2][nRandIdx]) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    uint16_t* pLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(gsTxtUniqueNameTables.apTable[2][nRandIdx]);
    if (!pLocaleStr) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    return pLocaleStr;
}

// 1.14d mac: 001481df
uint16_t * __fastcall MONSTER_GetRandomUniqueAppelation(D2UnitStrc * pUnit) {
    if (!(pUnit && gsTxtUniqueNameTables.anSize[3] > 0)) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    uint32_t nRandIdx = Seed::RANDOM_RandomNumberSelector(&pUnit->sSeed, gsTxtUniqueNameTables.anSize[3]);
    if (!gsTxtUniqueNameTables.apTable[3][nRandIdx]) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    uint16_t* pLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(gsTxtUniqueNameTables.apTable[3][nRandIdx]);
    if (!pLocaleStr) {
      return (uint16_t*)&gwMonsterTblsDefaultId;
    }

    return pLocaleStr;
}

// 1.14d mac: 001481fd
D2ParsedTreasureClassStrc * __fastcall TC_ExtendTreasureClassSize(char * szText) {
    Fog::Src::Excel::FOG_ParseStringField(sgtDataTable.pTxtMonsterTblsLink, szText);
    uint32_t nAllocMask = sgtDataTable.nParsedTreasureClassSize % 16;
    if (!nAllocMask) {
      sgtDataTable.pParsedTreasureClass = (D2ParsedTreasureClassStrc*)D2_REALLOC_POOL_AT(nullptr, sgtDataTable.pParsedTreasureClass, (sgtDataTable.nParsedTreasureClassSize + 0x10) * sizeof(D2ParsedTreasureClassStrc), ".\\DATATBLS\\MonsterTbls.cpp", 0x3a2);
    }

    memset(sgtDataTable.pParsedTreasureClass + sgtDataTable.nParsedTreasureClassSize, 0, sizeof(D2ParsedTreasureClassStrc));
    D2ParsedTreasureClassStrc* pNewEntry = sgtDataTable.pParsedTreasureClass + sgtDataTable.nParsedTreasureClassSize;
    sgtDataTable.nParsedTreasureClassSize++;
    return pNewEntry;
}

// 1.14d mac: 001482ab
void __fastcall ResizeParsedTCEntries(D2ParsedTreasureClassStrc * pParsedTC, int32_t nCount) {
    D2ParsedTreasureClassEntriesStrc* pNewEntries = (D2ParsedTreasureClassEntriesStrc*)D2_REALLOC_POOL_AT(nullptr, pParsedTC->pEntries, nCount * sizeof(D2ParsedTreasureClassEntriesStrc), ".\\DATATBLS\\MonsterTbls.cpp", 0x3ba);
    pParsedTC->pEntries = pNewEntries;
    memset(pNewEntries + pParsedTC->nEntriesCount, 0, (nCount - pParsedTC->nEntriesCount) * sizeof(D2ParsedTreasureClassEntriesStrc));
    pParsedTC->nEntriesCount = nCount;
}

D2ParsedTreasureClassEntriesStrc * __fastcall AddOneParsedTCEntry(D2ParsedTreasureClassStrc * pParsedTC) {
    int nNewEntryIdx = pParsedTC->nEntriesCount;
    ResizeParsedTCEntries(pParsedTC, nNewEntryIdx + 1);
    pParsedTC->pEntries[nNewEntryIdx].nCumulativeWeightClassic = pParsedTC->nTotalWeightClassic;
    pParsedTC->pEntries[nNewEntryIdx].nCumulativeWeightExpansion = pParsedTC->nTotalWeightExpansion;
    return pParsedTC->pEntries + nNewEntryIdx;
}

// Fixes up the cumulative weight arrays in a parsed TreasureClass after a single entry's rarity changes. Updates the expansion cumulative weights for all subsequent entries and the total, and (when bIsNotVersion100==0) does the same for classic cumulative weights. In: pParsedTC, pParsedTCEntry, new nRarity value, bIsNotVersion100 flag.
// 1.14d mac: 0014831b
void __fastcall AdjustRarities(D2ParsedTreasureClassStrc * pParsedTC, D2ParsedTreasureClassEntriesStrc * pParsedTCEntry, int32_t nRarity, BOOL bIsNotVersion100) {
    intptr_t nClassicCumul;
    int32_t iVar1;
    uint8_t* pCumulEntry;
    intptr_t nEntryIdx = ((intptr_t)pParsedTCEntry - (intptr_t)pParsedTC->pEntries) / 0x1c;
    if (nEntryIdx == pParsedTC->nEntriesCount - 1) {
      iVar1 = pParsedTC->nTotalWeightExpansion;
    } else {
      iVar1 = pParsedTC->pEntries[nEntryIdx + 1].nCumulativeWeightExpansion;
    }

    int nExpCumul = iVar1 - pParsedTCEntry->nCumulativeWeightExpansion;
    if (nExpCumul != nRarity) {
      intptr_t nRarityDelta;
      nExpCumul = nRarity - nExpCumul;
      pParsedTC->nTotalWeightExpansion += nExpCumul;
      nClassicCumul = nEntryIdx + 1;
      if (nClassicCumul < pParsedTC->nEntriesCount) {
        nRarityDelta = nClassicCumul * 0x1c;
        do {
          pCumulEntry = pParsedTC->pEntries->pad26 + nRarityDelta - 0x16;
          *(int*)pCumulEntry += nExpCumul;
          nClassicCumul++;
          nRarityDelta += 0x1c;
        } while (nClassicCumul < pParsedTC->nEntriesCount);
      }
    }
    if (bIsNotVersion100) {
      return;
    }
    if (nEntryIdx == pParsedTC->nEntriesCount - 1) {
      iVar1 = pParsedTC->nTotalWeightClassic;
      nExpCumul = iVar1 - pParsedTCEntry->nCumulativeWeightClassic;
    } else {
      iVar1 = pParsedTC->pEntries[nEntryIdx + 1].nCumulativeWeightClassic;
      nExpCumul = iVar1 - pParsedTCEntry->nCumulativeWeightClassic;
    }
    if (nExpCumul == nRarity) {
      return;
    }

    nExpCumul = nRarity - nExpCumul;
    pParsedTC->nTotalWeightClassic += nExpCumul;
    nEntryIdx++;
    if (nEntryIdx >= pParsedTC->nEntriesCount) {
      return;
    }

    nClassicCumul = nEntryIdx * 0x1c;
    do {
      pCumulEntry = pParsedTC->pEntries->pad26 + nClassicCumul - 0x1a;
      *(int*)pCumulEntry += nExpCumul;
      nEntryIdx++;
      nClassicCumul += 0x1c;
    } while (nEntryIdx < pParsedTC->nEntriesCount);
}

// One-time initialization that auto-generates level-banded treasure classes for each spawnable item type. For every ItemTypes.txt record that has auto-TC enabled (szCode[0x1d] != 0), creates TC entries named "&lt;typeCode&gt;&lt;level&gt;" (level 3..96 step 3) via TC_ExtendTreasureClassSize, then populates each TC with items whose nLevel falls within the band, excluding missile potions and marking LoD-only items with TC_Expansion. Calls AdjustRarities to finalize drop weights.
void __stdcall TC_GenerateAutoItemTypeTreasureClasses() {
    char* szItemTypeCode;
    BOOL nTCLinkIdx;
    D2ParsedTreasureClassStrc* pNewTC;
    D2ItemsTxt* pItemsTxt;
    uint32_t bTypeMatch;
    uint32_t bIsMissilePotion;
    D2ItemTypesTxt* pItemTypesTxt;
    D2ParsedTreasureClassEntriesStrc* pTCEntry;
    uint32_t nItemClassIdx;
    uint32_t nRarity;
    int nLevelStep;
    int nItemTypeStride;
    char szTCName[32];
    char szTCLinkCode[8];
    TC_ExtendTreasureClassSize("");
    D2ItemsTableStrc* pnTotalItems = ItemTbls::TXT_Items_GetSize();
    int nItemTypesCount = ITEMS::Items::sgptDataTable->nTxtItemTypesSize;
    eD2ItemTypes nRecordId = eD2ItemTypes::ITEMTYPE_None1;
    if (nItemTypesCount > 0) {
      nItemTypeStride = 0;
      do {
        if (nItemTypeStride < 0) {
          break;
        }
        if ((int)nRecordId >= nItemTypesCount) {
          break;
        }

        szItemTypeCode = ITEMS::Items::sgptDataTable->pTxtItemTypes[nItemTypeStride].code;
        if (!szItemTypeCode) {
          break;
        }
        if (szItemTypeCode[0x1d] != '\0') {
          *(uint16_t*)(char*)&gnAutoItemTypeTCCount = (short int)gnAutoItemTypeTCCount + 1;
          nLevelStep = 3;
          do {
            nTCLinkIdx = Fog::Src::Excel::FOG_GetTxtLinkRecord(sgtDataTable.pTxtItemTypesLink, static_cast<int>(nRecordId), szTCLinkCode);
            if (nTCLinkIdx) {
              Storm::Source::SSTR::SStrPrintf(szTCName, 0x20, "%s%d", szTCLinkCode, nLevelStep);
              pNewTC = TC_ExtendTreasureClassSize(szTCName);
              if (pNewTC) {
                pNewTC->nProb = 1;
                pNewTC->nGroup = 0;
                pNewTC->nLevel = (short int)nLevelStep - 3;
                nItemClassIdx = 0;
                if (pnTotalItems->nSize > 0) {
                  do {
                    pItemsTxt = ItemTbls::TXT_Items_GetLine(nItemClassIdx);
                    if (pItemsTxt && pItemsTxt->bQuest == '\0' && pItemsTxt->bSpawnable != '\0') {
                      bTypeMatch = ITEMS::Items::TXT_ItemTypes_CheckEquivalence(nItemClassIdx, nRecordId);
                      if (bTypeMatch && (nItemTypeStride == 38 || (bIsMissilePotion = ITEMS::Items::TXT_ItemTypes_CheckEquivalence(nItemClassIdx, eD2ItemTypes::ITEMTYPE_MissilePotion) , !bIsMissilePotion)) && (int)(uint32_t)(uint8_t)pItemsTxt->nLevel > nLevelStep - 3 && (int)(uint32_t)(uint8_t)pItemsTxt->nLevel <= nLevelStep) {
                        pItemTypesTxt = ITEMS::Items::ItemTypes_GetLine((int)pItemsTxt->wType);
                        if (pItemTypesTxt) {
                          if ((uint8_t)pItemTypesTxt->rarity > 1) {
                            nRarity = (uint32_t)(uint8_t)pItemTypesTxt->rarity;
                          } else {
                            nRarity = 1;
                          }

                          pTCEntry = AddOneParsedTCEntry(pNewTC);
                          pTCEntry->nItemClassId = (int16_t)nItemClassIdx;
                          if ((uint16_t)pItemsTxt->wVersion >= 100) {
                            pTCEntry->nFlags |= eTCFlags::TC_Expansion;
                          }

                          AdjustRarities(pNewTC, pTCEntry, nRarity, (uint16_t)pItemsTxt->wVersion >= 100);
                        }
                      }
                    }

                    nItemClassIdx++;
                  } while ((int)nItemClassIdx < pnTotalItems->nSize);
                }
              }
            }

            nLevelStep += 3;
          } while (nLevelStep <= 0x60);
        }

        nItemTypesCount = ITEMS::Items::sgptDataTable->nTxtItemTypesSize;
        nRecordId = static_cast<eD2ItemTypes>(static_cast<uint32_t>(nRecordId) + static_cast<uint32_t>(eD2ItemTypes::ITEMTYPE_None2));
        nItemTypeStride++;
      } while ((int)nRecordId < nItemTypesCount);
    }
}

static char * __stdcall Unreferenced_006543c0(char * szText) {
    if (*szText == '\"') {
      szText++;
    }

    for (char* pCursor = szText; *pCursor; pCursor++) {
      if (*pCursor == '\"') {
        *pCursor = '\0';
      }
    }

    return szText;
}

// Cuts the field at the next cSeparator and moves the cursor past it (nullptr when there is none); returns the token.
static inline char * TC_SplitNextToken(char cSeparator, char * * ppCursor) {
    char* pToken = *ppCursor;
    *ppCursor = strchr(pToken, cSeparator);
    if (*ppCursor) {
      **ppCursor = '\0';
      ++*ppCursor;
    }

    return pToken;
}

// 1.14d mac: 0014ab27
static int32_t TC_ExtractNextIntModifier(char * * ppCursor, char cSeparator) {
    return atoi(TC_SplitNextToken(cSeparator, ppCursor));
}

// Parses one TreasureClasses.txt drop entry (item code + probability) into a parsed-TC node and appends it to pParsedTC. Strips quotes, splits the field on ',', and resolves the code: a <5-char item code becomes an item-class entry (tagging TC_Expansion by items.txt version); otherwise it tries the monster-TC, unique-items, then set-items link tables (tagging TC_Monster/TC_Unique/TC_Set and the link node id). Calls AddOneParsedTCEntry then AdjustRarities with the probability and expansion flag. After the base entry it parses optional trailing modifiers ("mul","cu","cs","cr","cm","ce","cg","ma","mg") via _atol / TC_ExtractNextIntModifier, storing them into the entry's nUniqueMod/nSetMod/nRareMod/nMagicMod/etc fields. Returns 1 on success, 0 if prob<1 or no code resolves. Custom convention: szItemCode in EAX, pParsedTC/nProb on stack.
static int32_t __stdcall TC_ParseTreasureClassEntry(D2ParsedTreasureClassStrc * pParsedTC, int32_t nProb, char * szItemCode) {
    D2ParsedTreasureClassEntriesStrc* pTCEntry;
    if (nProb <= 0) {
      return 0;
    }

    char* szItem = szItemCode;
    if (*szItem == '\"') {
      ++szItem;
    }

    char* pChar = szItem;
    while (*pChar) {
      if (*pChar == '\"') {
        *pChar = '\0';
      }
      ++pChar;
    }

    char* pCursor = strchr(szItem, ',');
    if (pCursor) {
      *pCursor = '\0';
      ++pCursor;
    }

    D2ItemsTxt* pItemsTxt = nullptr;
    int nItemClassId;
    if (strlen(szItem) <= 4) {
      FilterNameString(szItem, (char*)&nItemClassId);
      pItemsTxt = ItemTbls::ConvertItemCodeToClassIdAndGetItemsTxtLine(nItemClassId, &nItemClassId);
    }

    if (pItemsTxt) {
      pTCEntry = AddOneParsedTCEntry(pParsedTC);
      pTCEntry->nItemClassId = (int16_t)nItemClassId;
      if ((uint16_t)pItemsTxt->wVersion >= 100) {
        pTCEntry->nFlags |= eTCFlags::TC_Expansion;
      }

      AdjustRarities(pParsedTC, pTCEntry, nProb, (uint16_t)pItemsTxt->wVersion >= 100);
    } else {
      int32_t nNodeId = Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtMonsterTblsLink, szItem, 0);
      if (nNodeId > 0) {
        pTCEntry = AddOneParsedTCEntry(pParsedTC);
        pTCEntry->nFlags |= eTCFlags::TC_Monster;
        pTCEntry->nItemClassId = (int16_t)nNodeId;
        if (!sgtDataTable.pParsedTreasureClass[nNodeId].nTotalWeightClassic) {
          pTCEntry->nFlags |= eTCFlags::TC_Expansion;
        }

        AdjustRarities(pParsedTC, pTCEntry, nProb, sgtDataTable.pParsedTreasureClass[nNodeId].nTotalWeightClassic == 0);
      } else if (sgtDataTable.pTxtUniqueItemsLink && (nNodeId = Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtUniqueItemsLink, szItem, 0)) > 0) {
        pTCEntry = AddOneParsedTCEntry(pParsedTC);
        int nUniqueClassId;
        ItemTbls::ConvertItemCodeToClassIdAndGetItemsTxtLine(sgtDataTable.pTxtUniqueItems[nNodeId].dwItemCode, &nUniqueClassId);
        pTCEntry->nItemClassId = (int16_t)nUniqueClassId;
        pTCEntry->nFlags |= eTCFlags::TC_Unique;
        pTCEntry->nItemLinkNodeId = (int16_t)nNodeId;
        AdjustRarities(pParsedTC, pTCEntry, nProb, 1);
      } else if (sgtDataTable.pTxtSetItemsLink && (nNodeId = Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtSetItemsLink, szItem, 0)) >= 0) {
        pTCEntry = AddOneParsedTCEntry(pParsedTC);
        int nSetClassId;
        ItemTbls::ConvertItemCodeToClassIdAndGetItemsTxtLine(sgtDataTable.pTxtSetItems[nNodeId].dwItemCode, &nSetClassId);
        pTCEntry->nItemClassId = (int16_t)nSetClassId;
        pTCEntry->nFlags |= eTCFlags::TC_Set;
        pTCEntry->nItemLinkNodeId = (int16_t)nNodeId;
        AdjustRarities(pParsedTC, pTCEntry, nProb, 1);
      } else {
        return 0;
      }
    }

    while (pCursor) {
      char* szKey = pCursor;
      pCursor = strchr(pCursor, '=');
      if (!pCursor) {
        break;
      }

      *pCursor = '\0';
      ++pCursor;
      if (!pCursor) {
        break;
      }

      if (!strcmp(szKey, "mul")) {
        char* szValue = pCursor;
        pCursor = strchr(szValue, ',');
        if (pCursor) {
          *pCursor = '\0';
          ++pCursor;
        }

        pTCEntry->nItemLinkNodeId = (int16_t)atoi(szValue);
      } else if (!strcmp(szKey, "cu")) {
        char* szValue = pCursor;
        pCursor = strchr(szValue, ',');
        if (pCursor) {
          *pCursor = '\0';
          ++pCursor;
        }

        pTCEntry->nUniqueMod = (int16_t)atoi(szValue);
      } else if (!strcmp(szKey, "cs")) {
        char* szValue = pCursor;
        pCursor = strchr(szValue, ',');
        if (pCursor) {
          *pCursor = '\0';
          ++pCursor;
        }

        pTCEntry->nSetMod = (int16_t)atoi(szValue);
      } else if (!strcmp(szKey, "cr")) {
        pTCEntry->nRareMod = (int16_t)TC_ExtractNextIntModifier(&pCursor, ',');
      } else if (!strcmp(szKey, "cm")) {
        pTCEntry->nMagicMod = (int16_t)TC_ExtractNextIntModifier(&pCursor, ',');
      } else if (!strcmp(szKey, "ce")) {
        pTCEntry->nFromTC0x30Mod = (int16_t)TC_ExtractNextIntModifier(&pCursor, ',');
      } else if (!strcmp(szKey, "cg")) {
        pTCEntry->nFromTC0x32Mod = (int16_t)TC_ExtractNextIntModifier(&pCursor, ',');
      } else if (!strcmp(szKey, "ma") || !strcmp(szKey, "mg")) {
        pTCEntry->nItemLinkNodeId = (int16_t)TC_ExtractNextIntModifier(&pCursor, ',');
      } else {
        break;
      }
    }

    return 1;
}

// Loads and compiles TreasureClassEx.txt (drop tables). Builds the D2BinFieldInputStrc descriptor array (treasure class name, group, level, picks, unique/set/rare/magic chances, nodrop, and item1..item10 with prob1..prob10), compiles into D2TreasureClassExTxt records, then post-processes each line: allocates a parsed-TC record via TC_ExtendTreasureClassSize, fills group(+base offset)/level/prob(min 1)/nodrop/magic/rare/set/unique, and parses up to 10 item entries via TC_ParseTreasureClassEntry. Frees the raw bin afterward (UnloadBin). One-time table init; allocates from pMemory. Note: many fields accessed via raw pointer arithmetic over D2PoolManagerStrc casts (decompiler smell), not real pool fields.
void __stdcall TXT_AllocTxt_TreasureClassEx(D2PoolManagerStrc * pMemory) {
    int nTxtTreasureClassExSize;
    D2BinFieldInputStrc treasureclassex[30] = {
      {"treasure class", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x20, 0, 0},
      {"group", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x24, 0},
      {"level", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x26, 0},
      {"picks", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"unique", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x2e, 0},
      {"set", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x2c, 0},
      {"rare", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x2a, 0},
      {"magic", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x28, 0},
      {"nodrop", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"item1", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x38, 0},
      {"prob1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2b8, 0},
      {"item2", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x78, 0},
      {"prob2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 700, 0},
      {"item3", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0xb8, 0},
      {"prob3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c0, 0},
      {"item4", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0xf8, 0},
      {"prob4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c4, 0},
      {"item5", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x138, 0},
      {"prob5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c8, 0},
      {"item6", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x178, 0},
      {"prob6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2cc, 0},
      {"item7", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x1b8, 0},
      {"prob7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2d0, 0},
      {"item8", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x1f8, 0},
      {"prob8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2d4, 0},
      {"item9", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x238, 0},
      {"prob9", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2d8, 0},
      {"item10", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x40, 0x278, 0},
      {"prob10", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2dc, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };

    D2TreasureClassExTxt* pTxtTreasureClassEx = (D2TreasureClassExTxt*)DataTbls::CompileTxt(pMemory, "treasureclassex", treasureclassex, &nTxtTreasureClassExSize, 0x2e0);
    for (int nIndex = 0; nIndex < nTxtTreasureClassExSize; nIndex++) {
      if (!pTxtTreasureClassEx[nIndex].treasure_class[0]) {
        break;
      }

      D2ParsedTreasureClassStrc* pParsedTC = TC_ExtendTreasureClassSize(pTxtTreasureClassEx[nIndex].treasure_class);
      if (pParsedTC) {
        if (pTxtTreasureClassEx[nIndex].group) {
          pParsedTC->nGroup = pTxtTreasureClassEx[nIndex].group + (short int)gnAutoItemTypeTCCount;
        }

        pParsedTC->nLevel = pTxtTreasureClassEx[nIndex].level;
        pParsedTC->nProb = pTxtTreasureClassEx[nIndex].picks;
        if (!pParsedTC->nProb) {
          pParsedTC->nProb = 1;
        }

        pParsedTC->nNoDrop = pTxtTreasureClassEx[nIndex].nodrop;
        for (int nChance = 0; nChance < 6; nChance++) {
          (&pParsedTC->nMagic)[nChance] = (&pTxtTreasureClassEx[nIndex].magic)[nChance];
        }
        for (int nItem = 0; nItem < 10; nItem++) {
          if (!pTxtTreasureClassEx[nIndex].item[nItem][0]) {
            break;
          }

          TC_ParseTreasureClassEntry(pParsedTC, pTxtTreasureClassEx[nIndex].prob[nItem], pTxtTreasureClassEx[nIndex].item[nItem]);
        }
      }
    }

    DataTbls::UnloadBin(pTxtTreasureClassEx);
}

// 1.14d mac: 00149081
void __stdcall FreeParsedTC() {
    Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtMonsterTblsLink);
    for (int nIdx = 0; nIdx < sgtDataTable.nParsedTreasureClassSize; nIdx++) {
      if ((void*)sgtDataTable.pParsedTreasureClass[nIdx].pEntries) {
        D2_FREE_POOL_AT(nullptr, (void*)sgtDataTable.pParsedTreasureClass[nIdx].pEntries, ".\\DATATBLS\\MonsterTbls.cpp", 0x643);
      }
    }

    D2_FREE_POOL_AT(nullptr, sgtDataTable.pParsedTreasureClass, ".\\DATATBLS\\MonsterTbls.cpp", 0x647);
    sgtDataTable.pParsedTreasureClass = 0;
    sgtDataTable.nParsedTreasureClassSize = 0;
}

// TC level-variant selector. TCs with same nGroup form a chain, select best match where TC.nLevel <= nLevel. Linear scan through variants, returns highest applicable TC or base TC if no variants.
// 1.14d mac: 001483de
D2ParsedTreasureClassStrc * __stdcall TC_GetParsedTreasureClassByLevel(uint16_t nTreasureClassId, int32_t nLevel) {
    if (nTreasureClassId > 0 && (int)(uint32_t)nTreasureClassId < sgtDataTable.nParsedTreasureClassSize) {
      D2ParsedTreasureClassStrc* pBestTC = &sgtDataTable.pParsedTreasureClass[nTreasureClassId];
      if (nLevel > 0 && pBestTC->nGroup) {
        for (D2ParsedTreasureClassStrc* pNextTC = pBestTC + 1; pNextTC->nGroup == pBestTC->nGroup; pNextTC++) {
          if (pNextTC->nLevel > nLevel) {
            break;
          }

          pBestTC = pNextTC;
        }
      }

      return pBestTC;
    }

    return nullptr;
}

// Redivivus: a treasure class by the name it has in TreasureClassEx.txt, or null if there is none.
D2ParsedTreasureClassStrc * __stdcall TC_FindParsedTreasureClassByName(const char * szName) {
    const int32_t nIdx = Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtMonsterTblsLink, (char*)szName, 0);
    return nIdx > 0 && nIdx < sgtDataTable.nParsedTreasureClassSize ? &sgtDataTable.pParsedTreasureClass[nIdx] : nullptr;
}

// Redivivus: a treasure class by its row in TreasureClassEx.txt (the value of a treasure class column, as MonStats.txt has them), or null for none (0xFFFF) or out of range.
D2ParsedTreasureClassStrc * __stdcall TC_GetParsedTreasureClassByIndex(uint32_t nIdx) {
    return nIdx > 0 && nIdx < (uint32_t)sgtDataTable.nParsedTreasureClassSize ? &sgtDataTable.pParsedTreasureClass[nIdx] : nullptr;
}

// 1.14d mac: 0014843a
D2ParsedTreasureClassStrc * __stdcall DATATBLS_GetChestTreasureClass(int32_t nDifficulty, int32_t nAct, int32_t nTier) {
    const int32_t nDiff = nDifficulty <= 0 ? 0 : nDifficulty;
    const int32_t nClampedDiff = nDiff < 2 ? nDiff : 2; // steer-ok: the original clamps difficulty, then act, then chest; the order of the subscripts is unspecified
    const int32_t nActIdx = nAct <= 0 ? 0 : nAct;
    const int32_t nClampedAct = nActIdx < 4 ? nActIdx : 4; // steer-ok: the original clamps difficulty, then act, then chest; the order of the subscripts is unspecified
    const int32_t nChest = nTier <= 0 ? 0 : nTier;
    const int32_t nClampedChest = nChest < 2 ? nChest : 2; // steer-ok: the original clamps difficulty, then act, then chest; the order of the subscripts is unspecified
    return sgtDataTable.pParsedTreasureClassDiffActChestABC.Difficulty[nClampedDiff].Act[nClampedAct].Chest[nClampedChest];
}

// Compile body locations txt - monster hit location armor percentages
// 1.14d mac: 0014915a
void __fastcall DATATBLS_LoadMonItemPercentTxt(D2PoolManagerStrc * pMemory) {
    //@file monitempercent | MonItemPercent.txt | This file gives the chances that a monster carries a heart, a body part, a treasure class or its component items. All the values are 0 in the original data.
    D2BinFieldInputStrc aFields[5] = {
      {"HeartPercent", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0, 0}, //@ The chance in percent that the monster has a heart. 0 in the original data. (Described from the data, not verified in the game code.)
      {"BodyPartPercent", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 1, 0}, //@ The chance in percent that the monster has a body part. 0 in the original data. (Described from the data, not verified in the game code.)
      {"TreasureClassPercent", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 2, 0}, //@ The chance in percent that the monster uses its treasure class. 0 in the original data. (Described from the data, not verified in the game code.)
      {"ComponentPercent", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 3, 0}, //@ The chance in percent that the monster has the component items. 0 in the original data. (Described from the data, not verified in the game code.)
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    pMonItemPercentTxt = (D2MonItemPercentTxt*)DataTbls::CompileTxt(pMemory, "monitempercent", aFields, (int*)&gnMonItemPercentTxtRecordCount, 4);
}

// 1.14d mac: 001491d7
void __stdcall DATATBLS_UnloadMonItemPercentTxt() {
    DataTbls::UnloadBin(pMonItemPercentTxt);
}

// Defines and compiles the MonUMod.txt field schema into the global data table. Sets up 16 D2BinFieldInputStrc entries (uniquemod, version, enabled, xfer, champion, fpick, exclude1/2, cpick/upick per difficulty, constants), calls CompileTxt to parse the file, allocates the MonUMod link table, and caps nTxtMonUmodSize at 256.
// 1.14d mac: 001491f6
void __fastcall TXT_AllocTxt_monumod(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc monumod[16] = {
      {"uniquemod", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &sgtDataTable.pTxtMonUmodLink},
      {"version", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 4, 0},
      {"enabled", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 6, 0},
      {"xfer", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 7, 0},
      {"champion", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 8, 0},
      {"fpick", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 9, 0},
      {"exclude1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 10, &sgtDataTable.pTxtMonTypeLink},
      {"exclude2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc, &sgtDataTable.pTxtMonTypeLink},
      {"cpick", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xe, 0},
      {"cpick (N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x10, 0},
      {"cpick (H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x12, 0},
      {"upick", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x14, 0},
      {"upick (N)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x16, 0},
      {"upick (H)", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x18, 0},
      {"constants", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonUmodLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0x6ff);
    sgtDataTable.pTxtMonUmod = (D2MonUModTxt*)DataTbls::CompileTxt(pMemory, "monumod", monumod, &sgtDataTable.nTxtMonUmodSize, 0x20);
    if (0x100 >= sgtDataTable.nTxtMonUmodSize) {
      return;
    }

    sgtDataTable.nTxtMonUmodSize = 0x100;
}

// Loads and compiles superuniques.txt into sgtDataTable. Declares the column schema (Superunique key, Name string-id, Class->MonStats link, hcIdx, MonSound link, Mod1-3, Min/MaxGrp, AutoPos, EClass, Stacks, Replaceable, Utrans/(N)/(H), TC/(N)/(H)->MonsterTbls links) and a TxtLink, then compiles via CompileTxt into pTxtSuperUniques (cap 0x200 rows). Builds the aTxtSuperUniquesHardcoded[] reverse-lookup array (init -1) mapping each row's hcIdx (<66) to its first row index, then asserts every hardcoded slot was filled (unrecoverable-halt at line 0x782 if any is still -1). Side effect: populates global superunique data table and hardcoded index map. Server-side D2Common DataTbls (MonsterTbls).
// 1.14d mac: 00149318
void __fastcall TXT_AllocTxt_superuniques(D2PoolManagerStrc * pMemory) {
    //@enum SuperUniqueSpawnOwner | Who the spawned monsters belong to.
    //@value 0 = Nobody: they are placed around the super unique
    //@value 1 = They are the minions of the super unique
    //@value 2 = The super unique is made their leader
    D2BinFieldInputStrc superuniques[44] = {
      {"Superunique", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &sgtDataTable.pTxtSuperUniquesLink},
      {"Name", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 2, (void*)DataTbls::DATATBLS_LookupStringId},
      {"Class", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 4, &sgtDataTable.pTxtMonStatsLink},
      {"hcIdx", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"MonSound", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x18, &sgtDataTable.pTxtMonSoundsLink},
      {"Mod1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"Mod2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"Mod3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"MinGrp", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"MaxGrp", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"AutoPos", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x24, 0},
      {"EClass", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25, 0}, //@ A flag that the game reads for the super unique (0 or 1 in the original data). Its effect is not documented.
      {"Stacks", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x26, 0},
      {"Replaceable", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x27, 0},
      {"Utrans", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x28, 0},
      {"Utrans(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x29, 0},
      {"Utrans(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2a, 0},
      {"TC", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x2c, &sgtDataTable.pTxtMonsterTblsLink},
      {"TC(N)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x2e, &sgtDataTable.pTxtMonsterTblsLink},
      {"TC(H)", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x30, &sgtDataTable.pTxtMonsterTblsLink},
      {"SpawnState1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x34, &sgtDataTable.pTxtStatesLink}, //@ A state that the super unique gets when it is created. | ref states.state
      {"SpawnState2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x36, &sgtDataTable.pTxtStatesLink}, //@ A second state that the super unique gets when it is created. | ref states.state
      {"AiFunc", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0}, //@ The AI function that replaces the one of the monster, as in the AI column of MonStats.txt. 0 = unchanged.
      {"SpawnRadius", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0}, //@ How far from the super unique the monsters of the Spawn columns are placed.
      {"SpawnFlags", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0}, //@ The flags passed to the routine that creates the monsters of the Spawn columns. The original bosses use 64.
      {"SpawnOwner", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x44, 0}, //@ Who the monsters of the Spawn columns belong to. | enum SuperUniqueSpawnOwner
      {"QuestSpawn", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x45, 0}, //@ 1 = the quests are told that the super unique has spawned (for the quest that waits for it).
      {"SpawnResolve", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x46, 0}, //@ 1 = the class in the Spawn columns is replaced by the base class of the monster, so the minions are of the right difficulty.
      {"Spawn1Class", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x48, &sgtDataTable.pTxtMonStatsLink}, //@ The class of the monsters of the first group that spawn with the super unique. There are five groups. | ref monstats.Id
      {"Spawn2Class", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x4c, &sgtDataTable.pTxtMonStatsLink}, //@ ditto
      {"Spawn3Class", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x50, &sgtDataTable.pTxtMonStatsLink}, //@ ditto
      {"Spawn4Class", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x54, &sgtDataTable.pTxtMonStatsLink}, //@ ditto
      {"Spawn5Class", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x58, &sgtDataTable.pTxtMonStatsLink}, //@ ditto
      {"Spawn1Min", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0}, //@ The least number of monsters in the first group.
      {"Spawn2Min", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0}, //@ ditto
      {"Spawn3Min", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x64, 0}, //@ ditto
      {"Spawn4Min", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0}, //@ ditto
      {"Spawn5Min", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0}, //@ ditto
      {"Spawn1Max", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0}, //@ The most monsters in the first group. If it is higher than the least number, the number is picked with the seed of the game.
      {"Spawn2Max", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0}, //@ ditto
      {"Spawn3Max", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x78, 0}, //@ ditto
      {"Spawn4Max", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x7c, 0}, //@ ditto
      {"Spawn5Max", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x80, 0}, //@ ditto
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtSuperUniquesLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0x744);
    sgtDataTable.pTxtSuperUniques = (D2SuperUniquesTxt*)DataTbls::CompileTxt(pMemory, "superuniques", superuniques, &sgtDataTable.nTxtSuperUniquesSize, 0x84);
    if (sgtDataTable.nTxtSuperUniquesSize >= 0x200) {
      sgtDataTable.nTxtSuperUniquesSize = 0x200;
    }

    for (int i = 0; i < (int)(sizeof(sgtDataTable.aTxtSuperUniquesHardcoded) / sizeof(sgtDataTable.aTxtSuperUniquesHardcoded[0])); i++) {
      sgtDataTable.aTxtSuperUniquesHardcoded[i] = -1;
    }

    for (int i = 0; i < sgtDataTable.nTxtSuperUniquesSize; i++) {
      uint32_t nHardcodedIdx = (uint32_t)sgtDataTable.pTxtSuperUniques[i].hcIdx;
      if (nHardcodedIdx <= 65 && (uint16_t)sgtDataTable.aTxtSuperUniquesHardcoded[nHardcodedIdx] == 0xffff) {
        sgtDataTable.aTxtSuperUniquesHardcoded[nHardcodedIdx] = (short int)i;
      }
    }

    // redivivus: a hcIdx slot may stay empty (0xffff); its callers get no super unique
}

// 1.14d mac: 0014950e
D2SuperUniquesTxt * __stdcall TXT_SuperUniques_GetLine(int32_t nSuperUnique) {
    if (nSuperUnique >= sgtDataTable.nTxtSuperUniquesSize) {
      return nullptr;
    }

    return sgtDataTable.pTxtSuperUniques + nSuperUnique;
}

// 1.14d mac: 00149539
int32_t __stdcall MONSTERTBLS_GetSuperUniquesTxtCount() {
    return sgtDataTable.nTxtSuperUniquesSize;
}

// Loads and compiles hireling.txt into sgtDataTable.pTxtHireling (record stride 0x118). Builds the column-binding descriptor (version/id/class/act/difficulty/seller/gold/level, namefirst/namelast, per-level stat-growth columns, 6 skill/mode/chance/level groups linked to the Skills table, hiredesc linked to the HireDesc table, equipment slots) and calls CompileTxt. Afterward initializes the nTxtHirelingIdLines lookup table to -1, resolves namefirst/namelast string-table ids, validates them on expansion games (error-halts on missing/ordering/range violations), and fills the (class,act-difficulty) -> row-index map. __fastcall(pMemory). Side effect: populates global hireling data table.
// 1.14d mac: 00149550
void __fastcall TXT_AllocTxt_hireling(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc hireling[70] = {
      {"version", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0, 0},
      {"id", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"class", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"act", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"difficulty", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"seller", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"gold", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"level", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"namefirst", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x20, 0xd3, 0},
      {"namelast", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x20, 0xf3, 0},
      {"exp/lvl", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"hp", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"hp/lvl", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"defense", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"def/lvl", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"str", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"str/lvl", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"dex", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"dex/lvl", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"ar", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"ar/lvl", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"share", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0}, //@ Read by the game, not in the original Hireling.txt. Its effect is not documented. (Described from the data, not verified in the game code.)
      {"dmg-min", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"dmg-max", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"dmg/lvl", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"resist", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0}, //@ The resistance of the hireling to all elements, in percent, at its first level. (Described from the data, not verified in the game code.)
      {"resist/lvl", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0}, //@ The resistance that the hireling gains each level. (Described from the data, not verified in the game code.)
      {"hiredesc", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0xd2, &sgtDataTable.pTxtHireDescLink},
      {"defaultchance", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"skill1", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x78, &sgtDataTable.pTxtSkillsLink},
      {"mode1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc0, 0},
      {"chance1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x90, 0},
      {"chanceperlvl1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa8, 0},
      {"level1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc6, 0},
      {"lvlperlvl1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcc, 0},
      {"skill2", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x7c, &sgtDataTable.pTxtSkillsLink},
      {"mode2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc1, 0},
      {"chance2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x94, 0},
      {"chanceperlvl2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xac, 0},
      {"level2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 199, 0},
      {"lvlperlvl2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcd, 0},
      {"skill3", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x80, &sgtDataTable.pTxtSkillsLink},
      {"mode3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc2, 0},
      {"chance3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x98, 0},
      {"chanceperlvl3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb0, 0},
      {"level3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 200, 0},
      {"lvlperlvl3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xce, 0},
      {"skill4", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x84, &sgtDataTable.pTxtSkillsLink},
      {"mode4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc3, 0},
      {"chance4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x9c, 0},
      {"chanceperlvl4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb4, 0},
      {"level4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc9, 0},
      {"lvlperlvl4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcf, 0},
      {"skill5", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x88, &sgtDataTable.pTxtSkillsLink},
      {"mode5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc4, 0},
      {"chance5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa0, 0},
      {"chanceperlvl5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb8, 0},
      {"level5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xca, 0},
      {"lvlperlvl5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd0, 0},
      {"skill6", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x8c, &sgtDataTable.pTxtSkillsLink},
      {"mode6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc5, 0},
      {"chance6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa4, 0},
      {"chanceperlvl6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xbc, 0},
      {"level6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcb, 0},
      {"lvlperlvl6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd1, 0},
      {"head", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0}, //@ The head item that the hireling wears (a code from the item files). (Described from the data, not verified in the game code.)
      {"torso", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0}, //@ The body armor that the hireling wears (a code from the item files). (Described from the data, not verified in the game code.)
      {"weapon", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0}, //@ The weapon that the hireling wears (a code from the item files). (Described from the data, not verified in the game code.)
      {"shield", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0}, //@ The shield that the hireling wears (a code from the item files). (Described from the data, not verified in the game code.)
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtHireling = (D2HirelingTxt*)DataTbls::CompileTxt(pMemory, "hireling", hireling, &sgtDataTable.nTxtHirelingSize, 0x118);
    for (int nId = 0; nId < 0x100; nId++) {
      sgtDataTable.nTxtHirelingIdLines[nId] = -1;
      sgtDataTable.nTxtHirelingIdLines[0x100 + nId] = -1;
    }

    BOOL bIsExpansion = Fog::D2CheckExpansionGame();
    for (int nCounter = 0; nCounter < sgtDataTable.nTxtHirelingSize; nCounter++) {
      uint16_t* pwStrLookup = 0;
      sgtDataTable.pTxtHireling[nCounter].nNameFirst = D2Lang::StrTable::strtable::STRTABLE_LookupString((uint8_t*)sgtDataTable.pTxtHireling[nCounter].namefirst, &pwStrLookup);
      sgtDataTable.pTxtHireling[nCounter].nNameLast = D2Lang::StrTable::strtable::STRTABLE_LookupString((uint8_t*)sgtDataTable.pTxtHireling[nCounter].namelast, &pwStrLookup);
      if (bIsExpansion) {
        if (sgtDataTable.pTxtHireling[nCounter].nNameFirst <= 0) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x816);
          exit(-1);
        }
        if (sgtDataTable.pTxtHireling[nCounter].nNameLast <= sgtDataTable.pTxtHireling[nCounter].nNameFirst) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x817);
          exit(-1);
        }
        if (sgtDataTable.pTxtHireling[nCounter].id >= 0x100) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x818);
          exit(-1);
        }
      }

      if (sgtDataTable.pTxtHireling[nCounter].id < 0x100) {
        int nVersion = sgtDataTable.pTxtHireling[nCounter].version >= 100;
        if (sgtDataTable.nTxtHirelingIdLines[nVersion * 0x100 + sgtDataTable.pTxtHireling[nCounter].id] < 0) {
          sgtDataTable.nTxtHirelingIdLines[nVersion * 0x100 + sgtDataTable.pTxtHireling[nCounter].id] = nCounter;
        }
      }
    }
}

// 1.14d mac: 001497a6
void __stdcall MONSTERTBLS_FreeHirelingTxt() {
    DataTbls::UnloadBin(sgtDataTable.pTxtHireling);
    sgtDataTable.nTxtHirelingSize = 0;
    int* pIdLine = sgtDataTable.nTxtHirelingIdLines + 0x100;
    do {
      pIdLine[-0x100] = -1;
      *pIdLine = -1;
      pIdLine++;
    } while ((intptr_t)pIdLine < (intptr_t)(sgtDataTable.nTxtHirelingIdLines + sizeof(sgtDataTable.nTxtHirelingIdLines) / sizeof(sgtDataTable.nTxtHirelingIdLines[0])));
}

// 1.14d mac: 001497f3
D2HirelingTxt * __stdcall GetHirelingText(int32_t bIsExpansion, int32_t nHirelingId, int32_t nLevel) {
    D2HirelingTxt* pResult = nullptr;
    if (nHirelingId >= 0x100) {
      return pResult;
    }

    uint16_t nVersion = bIsExpansion ? 100 : 0;
    int nLineIdx = sgtDataTable.nTxtHirelingIdLines[((bIsExpansion != 0) << 8) + nHirelingId];
    if (nLineIdx < 0) {
      return nullptr;
    }

    for (int i = nLineIdx; i < sgtDataTable.nTxtHirelingSize; i++) {
      D2HirelingTxt* pEntry = &sgtDataTable.pTxtHireling[i];
      if (pEntry->id == nHirelingId && pEntry->version == nVersion) {
        if (!pResult) {
          pResult = pEntry;
        } else {
          if (pEntry->level > nLevel) {
            return pResult;
          }

          pResult = pEntry;
        }
      } else if (pEntry->id > nHirelingId) {
        return pResult;
      }
    }

    return pResult;
}

// 1.14d mac: 001498a5
D2HirelingTxt * __stdcall GetHirelingEntryByNameId(BOOL bIsExpansion, uint16_t nMercNameId, D2HirelingTxt * pPrevEntry) {
    D2HirelingTxt* pHireling = nullptr;
    uint16_t wVersion = bIsExpansion ? 100 : 0;
    int nStart = 0;
    if (pPrevEntry) {
      nStart = pPrevEntry - sgtDataTable.pTxtHireling + 1;
    }

    for (int i = nStart; i < sgtDataTable.nTxtHirelingSize; i++) {
      if (sgtDataTable.pTxtHireling[i].nNameFirst <= nMercNameId && sgtDataTable.pTxtHireling[i].nNameLast >= nMercNameId && sgtDataTable.pTxtHireling[i].version == wVersion) {
        pHireling = &sgtDataTable.pTxtHireling[i];
        break;
      }
    }

    return pHireling;
}

// 1.14d mac: 0014993b
D2HirelingTxt * __stdcall GetHirelingEntryByClassId(BOOL bIsExpansion, int32_t nClassId, D2HirelingTxt * pPrevEntry) {
    D2HirelingTxt* pHireling = nullptr;
    uint16_t wVersion = bIsExpansion ? 100 : 0;
    int nStart = 0;
    if (pPrevEntry) {
      nStart = pPrevEntry - sgtDataTable.pTxtHireling + 1;
    }

    for (int i = nStart; i < sgtDataTable.nTxtHirelingSize; i++) {
      if (sgtDataTable.pTxtHireling[i].classId == nClassId && sgtDataTable.pTxtHireling[i].version == wVersion) {
        pHireling = &sgtDataTable.pTxtHireling[i];
        break;
      }
    }

    return pHireling;
}

// 1.14d mac: 001499c3
D2HirelingTxt * __stdcall GetHirelingEntry(int32_t bIsExpansion, int32_t nNpcClassId, int32_t nDifficulty, D2HirelingTxt * pPrevEntry) {
    D2HirelingTxt* pEntry = nullptr;
    uint16_t nVersion = bIsExpansion ? 100 : 0;
    int nIndex = 0;
    if (pPrevEntry) {
      nIndex = pPrevEntry - sgtDataTable.pTxtHireling + 1;
    }

    int nDifficultyId = nDifficulty + 1;
    for (int i = nIndex; i < sgtDataTable.nTxtHirelingSize; i++) {
      if (sgtDataTable.pTxtHireling[i].seller == nNpcClassId && sgtDataTable.pTxtHireling[i].difficulty == nDifficultyId && sgtDataTable.pTxtHireling[i].version == nVersion) {
        pEntry = &sgtDataTable.pTxtHireling[i];
        break;
      }
    }

    return pEntry;
}

// 1.14d mac: 00149a45
D2HirelingTxt * __stdcall GetHirelingDataTable(int32_t nVersion, int32_t nAct, int32_t nDifficulty, D2HirelingTxt * pHirelingTxt) {
    nAct++;
    nDifficulty++;

    uint16_t nHirelingVersion = nVersion ? 100 : 0;
    int nIndex = 0;
    int nLevel = 0;
    if (pHirelingTxt) {
      nIndex = pHirelingTxt - sgtDataTable.pTxtHireling + 1;
      nLevel = pHirelingTxt->level;
    }

    for (int i = nIndex; i < sgtDataTable.nTxtHirelingSize; i++) {
      D2HirelingTxt* pEntry = &sgtDataTable.pTxtHireling[i];
      if (pEntry->act == nAct && pEntry->difficulty == nDifficulty && pEntry->version == nHirelingVersion && (!nLevel || pEntry->level == nLevel)) {
        return pEntry;
      }
    }

    return nullptr;
}

// Loads and compiles the npc.txt data table (vendor pricing). Builds a D2BinFieldInputStrc field-definition array (npc name linked to MonStats, sell/buy/rep mult, questflag A/B/C, per-quest sell/buy/rep multipliers, and max buy gold per difficulty) and passes it to DataTbls::CompileTxt with row size 0x4C, storing the result into sgtDataTable.pTxtNpc and the row count into sgtDataTable.nTxtNpcSize. Allocates from the supplied D2PoolManagerStrc. Called once during data-table init.
void __fastcall TXT_AllocTxt_npc(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc aNpcFieldDefs[38] = {
      {"npc", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0, &sgtDataTable.pTxtMonStatsLink},
      {"sell mult", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"buy mult", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"rep mult", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"questflag A", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"questflag B", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"questflag C", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"questsellmult A", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"questsellmult B", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"questsellmult C", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"questbuymult A", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"questbuymult B", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"questbuymult C", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"questrepmult A", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"questrepmult B", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"questrepmult C", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"max buy", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"max buy (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"max buy (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"Vendor", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x4c, D2Common::Vendors::GetVendorsLink()}, //@ The row of Vendors.txt that says what the NPC sells and whether it repairs or gambles. Empty = the NPC is not a vendor. | ref vendors.Vendor
      {"Hire", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0}, //@ 1 = the menu offers hiring a mercenary.
      {"HireMinLevel", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0}, //@ The hire option also opens once the player reaches this level, whatever HireQuest says. 0 = no such rule.
      {"Resurrect", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0}, //@ 1 = the menu offers resurrecting a dead mercenary of the player.
      {"Identify", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0}, //@ 1 = the menu offers identifying items.
      {"Imbue", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0}, //@ 1 = the menu offers imbuing an item.
      {"Socket", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x64, 0}, //@ 1 = the menu offers adding sockets to an item.
      {"Personalize", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0}, //@ 1 = the menu offers personalizing an item.
      {"Respec", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0}, //@ 1 = the menu offers the free respec of the player.
      {"TravelLevel", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0}, //@ The row of Levels.txt (the level index) the travel option takes the player to. 0 = the NPC has no travel option.
      {"HireQuest", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x74, 0}, //@ The gate of the hire option: the key of a quest that must be finished. Add ":started" to open it once the quest started, or ":active" while it goes on. Empty = always open.
      {"IdentifyQuest", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0xb4, 0}, //@ The gate of the identify option (see HireQuest).
      {"ImbueQuest", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0xf4, 0}, //@ The gate of the imbue option (see HireQuest).
      {"SocketQuest", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x134, 0}, //@ The gate of the socket option (see HireQuest).
      {"PersonalizeQuest", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x174, 0}, //@ The gate of the personalize option (see HireQuest).
      {"RespecQuest", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x1b4, 0}, //@ The gate of the respec option (see HireQuest).
      {"TravelQuest", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x1f4, 0}, //@ The gate of the travel option (see HireQuest).
      {"TravelText", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x234, 0}, //@ The key of redivivus.tbl (or string.tbl) with the text of the travel option.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtNpc = (D2NpcTxt*)DataTbls::CompileTxt(pMemory, "npc", aNpcFieldDefs, &sgtDataTable.nTxtNpcSize, sizeof(D2NpcTxt));
    // The quest gates are read once, here. A gate that does not read, or names no quest, is reported at startup (Vendors::ValidateQuestGates).
    for (int nRow = 0; nRow < sgtDataTable.nTxtNpcSize; nRow++) {
      D2NpcTxt* pNpcRow = &sgtDataTable.pTxtNpc[nRow];
      D2Common::QuestBits::QUESTBITS_ParseGate(pNpcRow->szHireQuest, &pNpcRow->aGates[D2NPC_GATE_HIRE]);
      D2Common::QuestBits::QUESTBITS_ParseGate(pNpcRow->szIdentifyQuest, &pNpcRow->aGates[D2NPC_GATE_IDENTIFY]);
      D2Common::QuestBits::QUESTBITS_ParseGate(pNpcRow->szImbueQuest, &pNpcRow->aGates[D2NPC_GATE_IMBUE]);
      D2Common::QuestBits::QUESTBITS_ParseGate(pNpcRow->szSocketQuest, &pNpcRow->aGates[D2NPC_GATE_SOCKET]);
      D2Common::QuestBits::QUESTBITS_ParseGate(pNpcRow->szPersonalizeQuest, &pNpcRow->aGates[D2NPC_GATE_PERSONALIZE]);
      D2Common::QuestBits::QUESTBITS_ParseGate(pNpcRow->szRespecQuest, &pNpcRow->aGates[D2NPC_GATE_RESPEC]);
      D2Common::QuestBits::QUESTBITS_ParseGate(pNpcRow->szTravelQuest, &pNpcRow->aGates[D2NPC_GATE_TRAVEL]);
    }
}

int32_t __stdcall TXT_npc_GetCount() {
    return sgtDataTable.nTxtNpcSize;
}

D2NpcTxt * __stdcall TXT_npc_GetRow(int32_t nRow) {
    return nRow >= 0 && nRow < sgtDataTable.nTxtNpcSize ? &sgtDataTable.pTxtNpc[nRow] : nullptr;
}

// 1.14d mac: 00149afd
D2NpcTxt * __stdcall TXT_npc_GetLine(int32_t nNpc) {
    for (int nIndex = 0; nIndex < sgtDataTable.nTxtNpcSize; nIndex++) {
      D2NpcTxt* pNpcTxt = &sgtDataTable.pTxtNpc[nIndex];
      if (pNpcTxt->npc == nNpc) {
        return pNpcTxt;
      }
    }
    return nullptr;
}

// Table loader for monsounds.txt. Builds a stack array of D2BinFieldInputStrc column descriptors (Id, Attack1/2 + delay/prob, Weapon1/2 + delay/vol, HitSound, DeathSound, footsteps, Neutral, Init, Taunt, Flee, CvtMo/CvtSk/CvtTgt 1-3, etc., each with field type/offset into a 0x94-byte record), creates the linker strc, then calls CompileTxt to parse the txt into sgtDataTable.pTxtMonSounds and store the row count in sgtDataTable.nTxtMonSoundsSize. pMemory = pool for the compiled table. Pure data-table init; no game-state side effects.
void __fastcall TXT_AllocTxt_monsounds(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc monsounds[41] = {
      {"Id", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &sgtDataTable.pTxtMonSoundsLink},
      {"Attack1", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 4, &sgtDataTable.pTxtSoundsLink},
      {"Att1Del", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"Att1Prb", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"Attack2", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x1c, &sgtDataTable.pTxtSoundsLink},
      {"Att2Del", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"Att2Prb", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"Weapon1", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x10, &sgtDataTable.pTxtSoundsLink},
      {"Wea1Del", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"Wea1Vol", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"Weapon2", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x28, &sgtDataTable.pTxtSoundsLink},
      {"Wea2Del", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"Wea2Vol", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"HitSound", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x34, &sgtDataTable.pTxtSoundsLink},
      {"HitDelay", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"DeathSound", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x3c, &sgtDataTable.pTxtSoundsLink},
      {"DeaDelay", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"Skill1", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x44, &sgtDataTable.pTxtSoundsLink},
      {"Skill2", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x48, &sgtDataTable.pTxtSoundsLink},
      {"Skill3", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x4c, &sgtDataTable.pTxtSoundsLink},
      {"Skill4", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x50, &sgtDataTable.pTxtSoundsLink},
      {"Footstep", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x54, &sgtDataTable.pTxtSoundsLink},
      {"FootstepLayer", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x58, &sgtDataTable.pTxtSoundsLink},
      {"FsCnt", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"FsOff", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"FsPrb", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"Neutral", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x68, &sgtDataTable.pTxtSoundsLink},
      {"NeuTime", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"Init", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x70, &sgtDataTable.pTxtSoundsLink},
      {"Taunt", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x74, &sgtDataTable.pTxtSoundsLink},
      {"Flee", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x78, &sgtDataTable.pTxtSoundsLink},
      {"CvtMo1", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x7c, &sgtDataTable.pTxtMonModeLink},
      {"CvtMo2", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x84, &sgtDataTable.pTxtMonModeLink},
      {"CvtMo3", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x8c, &sgtDataTable.pTxtMonModeLink},
      {"CvtSk1", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x80, &sgtDataTable.pTxtSkillsLink},
      {"CvtSk2", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x88, &sgtDataTable.pTxtSkillsLink},
      {"CvtSk3", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x90, &sgtDataTable.pTxtSkillsLink},
      {"CvtTgt1", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x7d, &sgtDataTable.pTxtMonModeLink},
      {"CvtTgt2", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x85, &sgtDataTable.pTxtMonModeLink},
      {"CvtTgt3", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x8d, &sgtDataTable.pTxtMonModeLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonSoundsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0x96f);
    sgtDataTable.pTxtMonSounds = (D2MonSoundsTxt*)DataTbls::CompileTxt(pMemory, "monsounds", monsounds, &sgtDataTable.nTxtMonSoundsSize, 0x94);
}

// 1.14d mac: 00149b7b
D2MonSoundsTxt * __stdcall TxtGetMonSoundsLine(int32_t nSoundId) {
    if (sgtDataTable.pTxtMonSounds && nSoundId >= 0 && nSoundId < sgtDataTable.nTxtMonSoundsSize) {
      return sgtDataTable.pTxtMonSounds + nSoundId;
    }

    return nullptr;
}

// 1.14d mac: 00149bb3
D2MonSoundsTxt * __stdcall MONSTERTBLS_GetMonSoundsTxtRecord(int32_t nMonStatsId) {
    if (sgtDataTable.pTxtMonSounds && sgtDataTable.pTxtMonStats && nMonStatsId < sgtDataTable.nTxtMonStatsSize) {
      int nMonSoundId;
      nMonSoundId = (int)sgtDataTable.pTxtMonStats[nMonStatsId].MonSound;
      if (nMonSoundId >= 0 && nMonSoundId < sgtDataTable.nTxtMonSoundsSize) {
        return sgtDataTable.pTxtMonSounds + nMonSoundId;
      }
    }

    return nullptr;
}

// Parses one comma-separated component-code field of a MonSeq/monster txt row into the row's compiled code table. For sequence slot nSeqSlot (<0x10) it clears the slot's count byte and three code entries, strips surrounding quotes, then tokenizes the input string on commas; each <=4-char token is packed into a 4-char code (space-padded), resolved to a class id via Excel GetClassIdFromName against pTxtCompCodeLink, and stored as a byte. Writes the resolved code count back to offset 0x15+nSeqSlot (max 12 codes). On the final slot (0xf) it sums frame counts across the parsed component groups and stores the clamped (<=0xfe) total at offset 0x25. Pure table-build side effects; no return.
// 1.14d mac: 00149c0e
void __fastcall MONSTERTBLS_ParseMonStats2ComponentVariants(char * szText, char * pRecord, uint32_t nComponent, int32_t nLinkerCtx1, int32_t nLinkerCtx2, int32_t nLinkerCtx3) {
    D2MonStats2Txt* pMonStats2Txt = (D2MonStats2Txt*)pRecord;
    char szCode[4];
    if (!pMonStats2Txt || nComponent > 15) {
      return;
    }

    pMonStats2Txt->aComponents[nComponent] = 0;
    memset(&pMonStats2Txt->aCompCodes[nComponent * 12], -1, 12);
    if (!szText) {
      return;
    }

    char* pNext = szText;
    if (*szText == '"') {
      pNext = szText + 1;
    }

    for (char* pChar = pNext; *pChar; pChar++) {
      if (*pChar == '"') {
        *pChar = '\0';
      }
    }

    int nCount = 0;
    do {
      char* szToken = pNext;
      pNext = strchr(pNext, ',');
      if (pNext) {
        *pNext = '\0';
        pNext++;
      }

      if (!szToken || !*szToken || strlen(szToken) > 4) {
        break;
      }

      FilterNameString(szToken, szCode);
      pMonStats2Txt->aCompCodes[nComponent * 12 + nCount] = (uint8_t)Fog::Src::Excel::GetClassIdFromName(sgtDataTable.pTxtCompCodeLink, *(uint32_t*)szCode, 1);
      nCount++;
    } while (pNext && nCount < 12);

    pMonStats2Txt->aComponents[nComponent] = (uint8_t)nCount;

    if (nComponent == 15) {
      int nTotal = 0;
      for (int i = 0; i < 16; i++) {
        if (pMonStats2Txt->aComponents[i] > 1) {
          nTotal += pMonStats2Txt->aComponents[i] - 1;
        }
      }

      if (nTotal > 254) {
        nTotal = 254;
      }

      pMonStats2Txt->byTotalFrames = (uint8_t)nTotal;
    }
}

// Builds the field-descriptor table for monstats2.txt and compiles it into the in-memory MonStatsEx binary table. Fills a 126-entry D2BinFieldInputStrc array mapping every monstats2 column (Height, sizes, gfx component vectors mode-link bits HD/TR/.../S8 with MONSTERTBLS_ParseMonSeqField linkers, selection/collision flags, light/transform, Heart/BodyPart, Inferno, ResurrectMode/Skill), creates the txt link strc, then calls DataTbls::CompileTxt to allocate sgtDataTable.pTxtMonStatsEx (record size 0x134) and store its row count. __fastcall, pMemory(ECX)=pool allocator; no return.
void __fastcall TXT_AllocTxt_monstats2(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc monstats2[126] = {
      {"Id", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &sgtDataTable.pTxtMonStats2Link},
      {"Height", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xb, 0},
      {"overlayHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc, 0},
      {"pixHeight", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd, 0},
      {"SizeX", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 8, 0},
      {"SizeY", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 9, 0},
      {"spawnCol", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 10, 0},
      {"MeleeRng", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe, 0},
      {"BaseW", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x10, 0},
      {"HitClass", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x14, 0},
      {"HDv", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 0, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"TRv", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 1, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"LGv", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 2, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"Rav", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 3, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"Lav", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 4, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"RHv", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 5, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"LHv", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 6, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"SHv", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 7, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"S1v", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 8, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"S2v", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 9, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"S3v", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 10, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"S4v", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 0xb, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"S5v", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 0xc, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"S6v", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 0xd, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"S7v", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 0xe, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"S8v", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 0xf, (void*)MONSTERTBLS_ParseMonStats2ComponentVariants},
      {"HD", eD2BinFieldInputType::FIELDTYPE_BIT, 0, 0xe8, 0},
      {"TR", eD2BinFieldInputType::FIELDTYPE_BIT, 1, 0xe8, 0},
      {"LG", eD2BinFieldInputType::FIELDTYPE_BIT, 2, 0xe8, 0},
      {"RA", eD2BinFieldInputType::FIELDTYPE_BIT, 3, 0xe8, 0},
      {"LA", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 0xe8, 0},
      {"RH", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 0xe8, 0},
      {"LH", eD2BinFieldInputType::FIELDTYPE_BIT, 6, 0xe8, 0},
      {"SH", eD2BinFieldInputType::FIELDTYPE_BIT, 7, 0xe8, 0},
      {"S1", eD2BinFieldInputType::FIELDTYPE_BIT, 8, 0xe8, 0},
      {"S2", eD2BinFieldInputType::FIELDTYPE_BIT, 9, 0xe8, 0},
      {"S3", eD2BinFieldInputType::FIELDTYPE_BIT, 10, 0xe8, 0},
      {"S4", eD2BinFieldInputType::FIELDTYPE_BIT, 0xb, 0xe8, 0},
      {"S5", eD2BinFieldInputType::FIELDTYPE_BIT, 0xc, 0xe8, 0},
      {"S6", eD2BinFieldInputType::FIELDTYPE_BIT, 0xd, 0xe8, 0},
      {"S7", eD2BinFieldInputType::FIELDTYPE_BIT, 0xe, 0xe8, 0},
      {"S8", eD2BinFieldInputType::FIELDTYPE_BIT, 0xf, 0xe8, 0},
      {"TotalPieces", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xec, 0},
      {"mDT", eD2BinFieldInputType::FIELDTYPE_BIT, 0, 0xf0, 0},
      {"mNU", eD2BinFieldInputType::FIELDTYPE_BIT, 1, 0xf0, 0},
      {"mWL", eD2BinFieldInputType::FIELDTYPE_BIT, 2, 0xf0, 0},
      {"mGH", eD2BinFieldInputType::FIELDTYPE_BIT, 3, 0xf0, 0},
      {"mA1", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 0xf0, 0},
      {"mA2", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 0xf0, 0},
      {"mBL", eD2BinFieldInputType::FIELDTYPE_BIT, 6, 0xf0, 0},
      {"mSC", eD2BinFieldInputType::FIELDTYPE_BIT, 7, 0xf0, 0},
      {"mS1", eD2BinFieldInputType::FIELDTYPE_BIT, 8, 0xf0, 0},
      {"mS2", eD2BinFieldInputType::FIELDTYPE_BIT, 9, 0xf0, 0},
      {"mS3", eD2BinFieldInputType::FIELDTYPE_BIT, 10, 0xf0, 0},
      {"mS4", eD2BinFieldInputType::FIELDTYPE_BIT, 0xb, 0xf0, 0},
      {"mDD", eD2BinFieldInputType::FIELDTYPE_BIT, 0xc, 0xf0, 0},
      {"mKB", eD2BinFieldInputType::FIELDTYPE_BIT, 0xd, 0xf0, 0},
      {"mSQ", eD2BinFieldInputType::FIELDTYPE_BIT, 0xe, 0xf0, 0},
      {"mRN", eD2BinFieldInputType::FIELDTYPE_BIT, 0xf, 0xf0, 0},
      {"dDT", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf4, 0},
      {"dNU", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf5, 0},
      {"dWL", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf6, 0},
      {"dGH", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf7, 0},
      {"dA1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf8, 0},
      {"dA2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf9, 0},
      {"dBL", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xfa, 0},
      {"dSC", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xfb, 0},
      {"dS1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xfc, 0},
      {"dS2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xfd, 0},
      {"dS3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xfe, 0},
      {"dS4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xff, 0},
      {"dDD", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x100, 0},
      {"dKB", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x101, 0},
      {"dSQ", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x102, 0},
      {"dRN", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x103, 0},
      {"A1mv", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 0x104, 0},
      {"A2mv", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 0x104, 0},
      {"SCmv", eD2BinFieldInputType::FIELDTYPE_BIT, 7, 0x104, 0},
      {"S1mv", eD2BinFieldInputType::FIELDTYPE_BIT, 8, 0x104, 0},
      {"S2mv", eD2BinFieldInputType::FIELDTYPE_BIT, 9, 0x104, 0},
      {"S3mv", eD2BinFieldInputType::FIELDTYPE_BIT, 10, 0x104, 0},
      {"S4mv", eD2BinFieldInputType::FIELDTYPE_BIT, 0xb, 0x104, 0},
      {"noGfxHitTest", eD2BinFieldInputType::FIELDTYPE_BIT, 0, 4, 0},
      {"htTop", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x10e, 0},
      {"htLeft", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x110, 0},
      {"htWidth", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x112, 0},
      {"htHeight", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x114, 0},
      {"restore", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x130, 0},
      {"automapCel", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x118, 0},
      {"noMap", eD2BinFieldInputType::FIELDTYPE_BIT, 1, 4, 0},
      {"noOvly", eD2BinFieldInputType::FIELDTYPE_BIT, 2, 4, 0},
      {"isSel", eD2BinFieldInputType::FIELDTYPE_BIT, 3, 4, 0},
      {"alSel", eD2BinFieldInputType::FIELDTYPE_BIT, 4, 4, 0},
      {"noSel", eD2BinFieldInputType::FIELDTYPE_BIT, 5, 4, 0},
      {"shiftSel", eD2BinFieldInputType::FIELDTYPE_BIT, 6, 4, 0},
      {"corpseSel", eD2BinFieldInputType::FIELDTYPE_BIT, 7, 4, 0},
      {"revive", eD2BinFieldInputType::FIELDTYPE_BIT, 8, 4, 0},
      {"isAtt", eD2BinFieldInputType::FIELDTYPE_BIT, 9, 4, 0},
      {"large", eD2BinFieldInputType::FIELDTYPE_BIT, 0xb, 4, 0},
      {"small", eD2BinFieldInputType::FIELDTYPE_BIT, 10, 4, 0},
      {"soft", eD2BinFieldInputType::FIELDTYPE_BIT, 0xc, 4, 0},
      {"critter", eD2BinFieldInputType::FIELDTYPE_BIT, 0xd, 4, 0},
      {"inert", eD2BinFieldInputType::FIELDTYPE_BIT, 0x11, 4, 0},
      {"objCol", eD2BinFieldInputType::FIELDTYPE_BIT, 0x12, 4, 0},
      {"deadCol", eD2BinFieldInputType::FIELDTYPE_BIT, 0x13, 4, 0},
      {"unflatDead", eD2BinFieldInputType::FIELDTYPE_BIT, 0x14, 4, 0},
      {"shadow", eD2BinFieldInputType::FIELDTYPE_BIT, 0xe, 4, 0},
      {"noUniqueShift", eD2BinFieldInputType::FIELDTYPE_BIT, 0xf, 4, 0},
      {"compositeDeath", eD2BinFieldInputType::FIELDTYPE_BIT, 0x10, 4, 0},
      {"localBlood", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11c, 0},
      {"bleed", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11d, 0},
      {"light", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11e, 0},
      {"light-r", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x11f, 0},
      {"light-g", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x120, 0},
      {"light-b", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x121, 0},
      {"Utrans", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x122, 0},
      {"Utrans(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x123, 0},
      {"Utrans(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x124, 0},
      {"Heart", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x128, 0}, //@ The code of the heart item of the monster. xxx = none. (Described from the data, not verified in the game code.)
      {"BodyPart", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 300, 0}, //@ The code of the body part item of the monster. xxx = none. (Described from the data, not verified in the game code.)
      {"InfernoLen", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x108, 0},
      {"InfernoAnim", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x109, 0},
      {"InfernoRollback", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x10a, 0},
      {"ResurrectMode", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x10b, &sgtDataTable.pTxtMonModeLink},
      {"ResurrectSkill", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x10c, &sgtDataTable.pTxtSkillsLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonStats2Link = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0xa91);
    sgtDataTable.pTxtMonStatsEx = (D2MonStats2Txt*)DataTbls::CompileTxt(pMemory, "monstats2", monstats2, &sgtDataTable.nTxtMonStatsExSize, 0x134);
}

// Breadth-first traversal of the monstypes.txt equiv1/equiv2/equiv3 parent-type hierarchy to test whether monster type nMonTypeId belongs to type nCheckTypeId. Returns 1 if found, 0 if not found, out-of-range, or stack depth exceeds 124. Despite its name, behaves as a monster-type membership test (analogous to ITEMTBLS_CheckItemTypeRecursive but for MonType with three equiv slots).
BOOL __fastcall MONSTERTBLS_CheckNestedMonsterTypes(int32_t nMonTypeId, int32_t nCheckTypeId) {
    int32_t nTypeStack[128];
    if (nCheckTypeId <= 0) {
      return 0;
    }
    if (nMonTypeId <= 0 || nMonTypeId >= sgtDataTable.nTxtMonTypeSize) {
      return 0;
    }

    nTypeStack[0] = nMonTypeId;
    int nStackSize = 1;
    do {
      int nTypeId = nTypeStack[--nStackSize];
      if (nCheckTypeId == nTypeId) {
        return 1;
      }
      if (nTypeId >= sgtDataTable.nTxtMonTypeSize) {
        return 0;
      }
      if (nStackSize > 0x7c) {
        return 0;
      }

      D2MonTypeTxt* pMonType = &sgtDataTable.pTxtMonType[nTypeId];
      if (pMonType->equiv1 > 0) {
        nTypeStack[nStackSize++] = pMonType->equiv1;
        if (pMonType->equiv2) {
          nTypeStack[nStackSize++] = pMonType->equiv2;
          if (pMonType->equiv3) {
            nTypeStack[nStackSize++] = pMonType->equiv3;
          }
        }
      }
    } while (nStackSize);

    return 0;
}

// Loads and compiles the montype.txt data table into sgtDataTable.pTxtMonType. Defines 7 field descriptors (type, equiv1-3, strsing, strplur, end), calls CompileTxt, then allocates and populates a bitfield matrix (nTxtMonTypeSize x ceil(nTxtMonTypeSize/32) words) encoding the transitive type-membership graph by calling MONSTERTBLS_GetMonSeqFrameCount for every (row, col) type pair.
// 1.14d mac: 00149ed9
void __fastcall TXT_AllocTxt_montype(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc aFieldDefs[7] = {
      {"type", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &sgtDataTable.pTxtMonTypeLink},
      {"equiv1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 2, &sgtDataTable.pTxtMonTypeLink},
      {"equiv2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 4, &sgtDataTable.pTxtMonTypeLink},
      {"equiv3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 6, &sgtDataTable.pTxtMonTypeLink},
      {"strsing", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 8, (void*)DataTbls::DATATBLS_LookupStringId}, //@ The text key of the name of the monster type, in the singular. (Described from the data, not verified in the game code.)
      {"strplur", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 10, (void*)DataTbls::DATATBLS_LookupStringId},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonTypeLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0xaf6);
    sgtDataTable.pTxtMonType = (D2MonTypeTxt*)DataTbls::CompileTxt(pMemory, "montype", aFieldDefs, &sgtDataTable.nTxtMonTypeSize, 0xc);
    sgtDataTable.nMonTypeEquivRowDwords = (sgtDataTable.nTxtMonTypeSize + 0x1f) / 32;
    int nBitMatrixDwords = sgtDataTable.nMonTypeEquivRowDwords * sgtDataTable.nTxtMonTypeSize;
    sgtDataTable.pTxtMonTypeUnknown = D2_ALLOC_POOL_AT(nullptr, nBitMatrixDwords * sizeof(uint32_t), ".\\DATATBLS\\MonsterTbls.cpp", 0xafc);
    memset(sgtDataTable.pTxtMonTypeUnknown, 0, nBitMatrixDwords * sizeof(uint32_t));
    for (int nRowTypeIdx = 0; nRowTypeIdx < sgtDataTable.nTxtMonTypeSize; nRowTypeIdx++) {
      uint32_t* pRowBits = (uint32_t*)sgtDataTable.pTxtMonTypeUnknown + nRowTypeIdx * sgtDataTable.nMonTypeEquivRowDwords;
      for (int nBitIdx = 0; nBitIdx < sgtDataTable.nTxtMonTypeSize; nBitIdx++) {
        if (MONSTERTBLS_CheckNestedMonsterTypes(nRowTypeIdx, nBitIdx)) {
          pRowBits[nBitIdx >> 5] |= Fog::BitBuffer::gadwBitMasks[nBitIdx & 0x1f];
        }
      }
    }
}

// 1.14d mac: 0014a007
void __stdcall DATATBLS_UnloadMonTypeTxt() {
    if (!sgtDataTable.pTxtMonType) {
      return;
    }

    DataTbls::UnloadBin(sgtDataTable.pTxtMonType);
    Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtMonTypeLink);
    D2_FREE_POOL_AT(nullptr, sgtDataTable.pTxtMonTypeUnknown, ".\\DATATBLS\\MonsterTbls.cpp", 0xb16);
    sgtDataTable.pTxtMonType = 0;
    sgtDataTable.pTxtMonTypeLink = 0;
}

// Builds the field-descriptor table for monprop.txt and compiles it into sgtDataTable.pTxtMonProp (record stride 0x138). Declares an Id link field plus 6 property groups (prop/par/chance/min/max) for each of Normal, Nightmare (N), and Hell (H) difficulties, each prop field linked via the property linker (0x96bcd8) and an Id link strc created by STRUCT_CreateTxtLinkStrc. Allocates from gTxtCompilationMemPool; sets sgtDataTable.pTxtMonPropLink and nTxtMonPropSize as side effects.
void __fastcall TXT_AllocTxt_monprop(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc monprop[92] = {
      {"Id", eD2BinFieldInputType::FIELDTYPE_NAME_I_INT, 0, 0, &sgtDataTable.pTxtMonPropLink}, //@ The monster that the properties are given to (the Id of MonStats.txt). | ref monstats.Id
      {"prop1", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 4, &sgtDataTable.pTxtPropertiesLink},
      {"par1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"chance1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x124, 0},
      {"min1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"max1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"prop2", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x14, &sgtDataTable.pTxtPropertiesLink},
      {"chance2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x125, 0},
      {"par2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"min2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"max2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"prop3", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x24, &sgtDataTable.pTxtPropertiesLink},
      {"chance3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x126, 0},
      {"par3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"min3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"max3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"prop4", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x34, &sgtDataTable.pTxtPropertiesLink},
      {"chance4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x127, 0},
      {"par4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"min4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"max4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"prop5", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x44, &sgtDataTable.pTxtPropertiesLink},
      {"chance5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x128, 0},
      {"par5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"min5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"max5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"prop6", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x54, &sgtDataTable.pTxtPropertiesLink},
      {"chance6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x129, 0},
      {"par6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"min6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"max6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"prop1 (N)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 100, &sgtDataTable.pTxtPropertiesLink},
      {"chance1 (N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12a, 0},
      {"par1 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"min1 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"max1 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"prop2 (N)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x74, &sgtDataTable.pTxtPropertiesLink},
      {"chance2 (N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 299, 0},
      {"par2 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x78, 0},
      {"min2 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x7c, 0},
      {"max2 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x80, 0},
      {"prop3 (N)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x84, &sgtDataTable.pTxtPropertiesLink},
      {"chance3 (N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 300, 0},
      {"par3 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x88, 0},
      {"min3 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x8c, 0},
      {"max3 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x90, 0},
      {"prop4 (N)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x94, &sgtDataTable.pTxtPropertiesLink},
      {"chance4 (N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12d, 0},
      {"par4 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x98, 0},
      {"min4 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x9c, 0},
      {"max4 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa0, 0},
      {"prop5 (N)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0xa4, &sgtDataTable.pTxtPropertiesLink},
      {"chance5 (N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12e, 0},
      {"par5 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xa8, 0},
      {"min5 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xac, 0},
      {"max5 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb0, 0},
      {"prop6 (N)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0xb4, &sgtDataTable.pTxtPropertiesLink},
      {"chance6 (N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x12f, 0},
      {"par6 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xb8, 0},
      {"min6 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xbc, 0},
      {"max6 (N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc0, 0},
      {"prop1 (H)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0xc4, &sgtDataTable.pTxtPropertiesLink},
      {"chance1 (H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x130, 0},
      {"par1 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 200, 0},
      {"min1 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xcc, 0},
      {"max1 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd0, 0},
      {"prop2 (H)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0xd4, &sgtDataTable.pTxtPropertiesLink},
      {"chance2 (H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x131, 0},
      {"par2 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xd8, 0},
      {"min2 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xdc, 0},
      {"max2 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe0, 0},
      {"prop3 (H)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0xe4, &sgtDataTable.pTxtPropertiesLink},
      {"chance3 (H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x132, 0},
      {"par3 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xe8, 0},
      {"min3 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xec, 0},
      {"max3 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf0, 0},
      {"prop4 (H)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0xf4, &sgtDataTable.pTxtPropertiesLink},
      {"chance4 (H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x133, 0},
      {"par4 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xf8, 0},
      {"min4 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xfc, 0},
      {"max4 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x100, 0},
      {"prop5 (H)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x104, &sgtDataTable.pTxtPropertiesLink},
      {"chance5 (H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x134, 0},
      {"par5 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x108, 0},
      {"min5 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10c, 0},
      {"max5 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x110, 0},
      {"prop6 (H)", eD2BinFieldInputType::FIELDTYPE_NAME_INT, 0, 0x114, &sgtDataTable.pTxtPropertiesLink},
      {"chance6 (H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x135, 0},
      {"par6 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x118, 0},
      {"min6 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x11c, 0},
      {"max6 (H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x120, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonPropLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0xb89);
    sgtDataTable.pTxtMonProp = (D2MonPropTxt*)DataTbls::CompileTxt(pMemory, "monprop", monprop, &sgtDataTable.nTxtMonPropSize, 0x138);
}

// Builds the monlvl.txt field-binding table (AC/TH/HP/DM/XP normal+nightmare+hell columns and their per-level L- variants, each an INT field with a target struct offset) on the stack, then calls DataTbls::CompileTxt to parse data/global/excel/monlvl.txt into the sgtDataTable.pTxtMonLvl array (count in nTxtMonLvlSize). Holds per-area-level monster scaling stats used to compute monster AC/to-hit/HP/damage/experience by level. Uses the gTxtCompilationMemPool; takes the game memory pool via ECX.
void __fastcall TXT_AllocTxt_monlvl(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc aMonLvlFieldTable[31] = {
      {"AC", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"AC(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"AC(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"TH", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"TH(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"TH(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"HP", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"HP(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"HP(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"DM", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"DM(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"DM(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"XP", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"XP(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"XP(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"L-AC", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"L-AC(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"L-AC(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"L-TH", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"L-TH(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"L-TH(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"L-HP", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"L-HP(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"L-HP(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"L-DM", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"L-DM(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"L-DM(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"L-XP", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"L-XP(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"L-XP(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonLvl = (D2MonLvlTxt*)DataTbls::CompileTxt(pMemory, "monlvl", aMonLvlFieldTable, &sgtDataTable.nTxtMonLvlSize, 0x78);
}

int32_t __stdcall MONSTERTBLS_FindSuperUniqueByName(char * szName) {
    if (!szName || !sgtDataTable.pTxtSuperUniquesLink) {
      return -1;
    }

    return Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtSuperUniquesLink, szName, 0);
}

// 1.14d mac: 0014a0c7
void __fastcall DATATBLS_LinkerMonsterPreset(char * pName, char * pRecord, int32_t nOffset, int32_t nSize, int32_t nTxtRow, int32_t nTxtColumn) {
    if (!pRecord) {
      return;
    }

    pRecord[1] = '\0';
    *(short int*)(pRecord + 2) = 0;
    if (!(pName && *pName != '\0')) {
      return;
    }

    int32_t nLinkIdx = Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtSuperUniquesLink, pName, 0);
    if (nLinkIdx >= 0) {
      pRecord[1] = '\x02';
      *(short int*)(pRecord + 2) = (short int)nLinkIdx;
      return;
    }

    nLinkIdx = Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtMonStatsLink, pName, 0);
    if (nLinkIdx >= 0) {
      pRecord[1] = '\x01';
      *(short int*)(pRecord + 2) = (short int)nLinkIdx;
      return;
    }

    nLinkIdx = Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtMonPlaceLink, pName, 1);
    if (nLinkIdx < 0) {
      return;
    }

    pRecord[1] = '\0';
    *(short int*)(pRecord + 2) = (short int)nLinkIdx;
}

// Parses monpreset.txt (Act/CHAR + Place/LINKER_BIT) via CompileTxt, then builds the per-act index arrays sgtDataTable.pTxtMonPresetPerAct[] and pTxtMonPresetPerActId[] so presets can be looked up by act number. Side-effects: sgtDataTable.pTxtMonPresetPlace, pTxtMonPresetPerAct, pTxtMonPresetPerActId.
// 1.14d mac: 0014a173
void __fastcall TXT_AllocTxt_monpreset(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc monpreset[3] = {
      {"Act", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0, 0},
      {"Place", eD2BinFieldInputType::FIELDTYPE_LINKER_BIT, 0, 0, (void*)DATATBLS_LinkerMonsterPreset},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    int nMonPresetSize = 0;
    D2MonPresetTxt* pTxtMonPreset = (D2MonPresetTxt*)DataTbls::CompileTxt(pMemory, "monpreset", monpreset, &nMonPresetSize, 4);
#if !defined(_WIN32) && D2_OS_MAC
    {
      int aSwapFields[] = {2, 2, 0, 0};
      DataTbls::DATATBLS_SwapTableRecords(aSwapFields, nMonPresetSize, pTxtMonPreset, 4);
    }
#endif
    sgtDataTable.pTxtMonPresetPlace = (D2MonPresetTxtPlace*)pTxtMonPreset;
    D2MonPresetTxt* pPreset = pTxtMonPreset;
    sgtDataTable.pTxtMonPresetPerAct[0] = pTxtMonPreset;
    int nActIdx = 0;
    int nPresetIdxInAct = 0;
    for (int i = 0; i < nMonPresetSize; i++) {
      while (pPreset->nAct > nActIdx + 1) {
        sgtDataTable.pTxtMonPresetPerActId[nActIdx] = nPresetIdxInAct;
        nActIdx++;
        sgtDataTable.pTxtMonPresetPerAct[nActIdx] = pPreset;
        nPresetIdxInAct = 0;
      }

      nPresetIdxInAct++;
      pPreset++;
    }

    sgtDataTable.pTxtMonPresetPerActId[nActIdx] = nPresetIdxInAct;
}

// 1.14d mac: 0014a282
void __stdcall MONSTERTBLS_FreeMonPresetTxt() {
    if (sgtDataTable.pTxtMonPresetPlace) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonPresetPlace);
    }

    sgtDataTable.pTxtMonPresetPerAct[0] = 0;
    sgtDataTable.pTxtMonPresetPerActId[0] = 0;
    sgtDataTable.pTxtMonPresetPerAct[1] = 0;
    sgtDataTable.pTxtMonPresetPerActId[1] = 0;
    sgtDataTable.pTxtMonPresetPerAct[2] = 0;
    sgtDataTable.pTxtMonPresetPerActId[2] = 0;
    sgtDataTable.pTxtMonPresetPerAct[3] = 0;
    sgtDataTable.pTxtMonPresetPerActId[3] = 0;
    sgtDataTable.pTxtMonPresetPerAct[4] = 0;
    sgtDataTable.pTxtMonPresetPerActId[4] = 0;
}

// 1.14d mac: 0014a2cd
D2MonPresetTxt * __stdcall MONSTERTBLS_GetMonPresetRecord(uint32_t nAct, int * pnRecordCount) {
    if (!pnRecordCount) {
      return nullptr;
    }
    if (nAct <= 4 && sgtDataTable.pTxtMonPresetPlace) {
      *pnRecordCount = sgtDataTable.pTxtMonPresetPerActId[nAct];
      return sgtDataTable.pTxtMonPresetPerAct[nAct];
    }

    *pnRecordCount = 0;
    return nullptr;
}

// 1.14d mac: 0014a312
int32_t __stdcall MONSTERTBLS_MapSuperUniqueId(int32_t nType, int32_t nSuperUniqueId) {
    switch (nType) {
      case 0:
        nSuperUniqueId += sgtDataTable.nTxtSuperUniquesSize;
      case 2:
        nSuperUniqueId += ITEMS::Items::sgptDataTable->nTxtMonStatsSize;
        break;
    }

    return nSuperUniqueId;
}

// 1.14d mac: 0014a346
void __fastcall TXT_AllocTxt_sounds(D2PoolManagerStrc * pMemory) {
    if (!sgtDataTable.bUseTxt) {
      return;
    }

    D2BinFieldInputStrc aSoundsFields[2] = {
      {"Sound", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &sgtDataTable.pTxtSoundsLink},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtSoundsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0xc99);
    sgtDataTable.pTxtSounds = (D2SoundsTxtSmall*)DataTbls::CompileTxt(pMemory, "sounds", aSoundsFields, &sgtDataTable.nTxtSoundsSize, 2);
}

// 1.14d mac: 0014a3c1
void __stdcall TXT_FreeTxt_sounds() {
    if (!sgtDataTable.pTxtSounds) {
      return;
    }

    DataTbls::UnloadBin(sgtDataTable.pTxtSounds);
    Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtSoundsLink);
    sgtDataTable.nTxtSoundsSize = 0;
}

// Loads and compiles the MonSeq.txt data table into sgtDataTable. Defines the six binary field descriptors (sequence, mode, frame, dir, event, end), compiles the TXT via CompileTxt, then builds the pMonSeqMonsterTbls lookup array indexed by sequence ID, setting each entry's pMonSeqTxt pointer and counting rows per sequence. Called once at startup during data-table initialization.
// 1.14d mac: 0014a402
void __fastcall TXT_AllocTxt_monseq(D2PoolManagerStrc * pMemory) {
    int nSeqId;
    D2BinFieldInputStrc monseq[6] = {
      {"sequence", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0, &sgtDataTable.pTxtMonSeqLink},
      {"mode", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 2, &sgtDataTable.pTxtMonModeLink},
      {"frame", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 3, 0},
      {"dir", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 4, 0},
      {"event", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 5, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonSeqLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0xcc3);
    sgtDataTable.pTxtMonSeq = (D2MonSeqTxt*)DataTbls::CompileTxt(pMemory, "monseq", monseq, &sgtDataTable.nTxtMonSeqSize, 6);
    if (sgtDataTable.nTxtMonSeqSize <= 0) {
      return;
    }

    sgtDataTable.nMonSeqMonsterTblsSize = sgtDataTable.pTxtMonSeq[sgtDataTable.nTxtMonSeqSize - 1].sequence + 1;
    sgtDataTable.pMonSeqMonsterTbls = (D2MonSeqMonsterTbls*)D2_ALLOC_POOL_AT(nullptr, sgtDataTable.nMonSeqMonsterTblsSize * sizeof(D2MonSeqMonsterTbls), ".\\DATATBLS\\MonsterTbls.cpp", 0xccc);
    memset(sgtDataTable.pMonSeqMonsterTbls, 0, sgtDataTable.nMonSeqMonsterTblsSize * sizeof(D2MonSeqMonsterTbls));
    int i = 0;
    if (sgtDataTable.nTxtMonSeqSize <= 0) {
      return;
    }

    do {
      D2MonSeqTxt* pDVar1;
      pDVar1 = &sgtDataTable.pTxtMonSeq[i];
      nSeqId = (short int)pDVar1->sequence;
      if (!sgtDataTable.pMonSeqMonsterTbls[nSeqId].pMonSeqTxt) {
        sgtDataTable.pMonSeqMonsterTbls[nSeqId].pMonSeqTxt = pDVar1;
      }

      sgtDataTable.pMonSeqMonsterTbls[nSeqId].nCounter1++;
      sgtDataTable.pMonSeqMonsterTbls[nSeqId].nCounter2++;
      i++;
    } while (i < sgtDataTable.nTxtMonSeqSize);
}

// 1.14d mac: 0014a515
void __stdcall DATATBLS_UnloadMonSeqTxt() {
    if (sgtDataTable.pTxtMonSeq) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonSeq);
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtMonSeqLink);
      sgtDataTable.nTxtMonSeqSize = 0;
    }
    if (!sgtDataTable.pMonSeqMonsterTbls) {
      return;
    }

    D2_FREE_POOL_AT(nullptr, sgtDataTable.pMonSeqMonsterTbls, ".\\DATATBLS\\MonsterTbls.cpp", 0xcea);
    sgtDataTable.nMonSeqMonsterTblsSize = 0;
}

// 2022.01.09 - dzik
// 1.14d mac: 0014a598
D2MonSeqMonsterTbls * __stdcall GetMonsterSequenceTableByIndex(int32_t nIndex) {
    if (nIndex >= 0 && nIndex < sgtDataTable.nMonSeqMonsterTblsSize) {
      return sgtDataTable.pMonSeqMonsterTbls + nIndex;
    }

    return nullptr;
}

// Loads and compiles the MonEquip.txt data table at startup. Declares the column schema (monster link, level, oninit, three item/loc/mod triplets with BodyLocs/Items excel linkers) and calls CompileTxt to allocate sgtDataTable.pTxtMonEquip (record size 0x1c). Halts with fatal error 0xd1c if the row count overflows 0x7fff. Post-processes: back-links each MonStats row to its first MonEquip row (nMonEquipId) and validates each equipment slot's loc and item code (blanks slots whose item name isn't a valid excel class id). Side effects only; no return.
// 1.14d mac: 0014a5c3
void __fastcall TXT_AllocTxt_MonEquip(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc monequip[13] = {
      {"monster", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0, &sgtDataTable.pTxtMonStatsLink},
      {"level", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 2, 0},
      {"oninit", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 4, 0},
      {"item1", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 8, &sgtDataTable.sTxtItemsLink},
      {"loc1", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x14, &sgtDataTable.pTxtBodyLocsLink},
      {"mod1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x17, 0},
      {"item2", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xc, &sgtDataTable.sTxtItemsLink},
      {"loc2", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x15, &sgtDataTable.pTxtBodyLocsLink},
      {"mod2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18, 0},
      {"item3", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x10, &sgtDataTable.sTxtItemsLink},
      {"loc3", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x16, &sgtDataTable.pTxtBodyLocsLink},
      {"mod3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgtDataTable.pTxtMonEquip = (D2MonEquipTxt*)DataTbls::CompileTxt(pMemory, "monequip", monequip, &sgtDataTable.nTxtMonEquipSize, 0x1c);
    if (!(sgtDataTable.nTxtMonEquipSize < 0x7fff)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xd1c);
      exit(-1);
    }

    for (int nMonStatsId = 0; nMonStatsId < ITEMS::Items::sgptDataTable->nTxtMonStatsSize; nMonStatsId++) {
      sgtDataTable.pTxtMonStats[nMonStatsId].nMonEquipId = -1;
    }

    for (int nEquipRow = 0; nEquipRow < sgtDataTable.nTxtMonEquipSize; nEquipRow++) {
      D2MonEquipTxt* pMonEquipTxt = &sgtDataTable.pTxtMonEquip[nEquipRow];
      if (pMonEquipTxt->monster >= 0 && pMonEquipTxt->monster < ITEMS::Items::sgptDataTable->nTxtMonStatsSize) {
        if (sgtDataTable.pTxtMonStats[pMonEquipTxt->monster].nMonEquipId < 0) {
          sgtDataTable.pTxtMonStats[pMonEquipTxt->monster].nMonEquipId = (short int)nEquipRow;
        }

        signed char* pLoc = pMonEquipTxt->loc;
        int* pItemCode = pMonEquipTxt->item;
        for (int nSlot = 0; nSlot < 3; nSlot++) {
          if (*pLoc <= 0 || *pLoc >= 11) {
            *pLoc = 0;
          } else if (*pItemCode != 0x20202020 && Fog::Src::Excel::GetClassIdFromName(ITEMS::Items::sgptDataTable->sTxtItemsLink, *pItemCode, 1) < 0) {
            *pLoc = 0;
          }

          pItemCode++;
          pLoc++;
        }
      }
    }
}

// Frees all monster-related data tables from sgtDataTable. Unloads MonEquip, Npc, MonLvl, MonPreset, SuperUniques (+ txt link), MonUmod (+ txt link), MonStats (+ txt link), MonStats2 (+ txt link), MonProp (+ txt link), MonSounds (+ txt link), then delegates to MONSTERTBLS_FreeMonPropTxt, FreeParsedTC, and TXT_UnloadUniqueMonsterNameTables. Called during game shutdown or data table reload.
// 1.14d mac: 0014aa94
void __stdcall MONSTERTBLS_UnloadMonsterTxts() {
    if (sgtDataTable.pTxtMonEquip) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonEquip);
      sgtDataTable.nTxtMonEquipSize = 0;
    }

    DataTbls::UnloadBin(sgtDataTable.pTxtNpc);
    D2Common::Vendors::TXT_FreeTxt_Vendors();
    D2Common::SkillExperience::TXT_FreeTxt_SkillExperience();
    MONSTERTBLS_FreeHirelingTxt();
    MONSTERTBLS_FreeMonPresetTxt();
    if (sgtDataTable.pTxtSuperUniquesLink) {
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtSuperUniquesLink);
    }
    if (sgtDataTable.pTxtSuperUniques) {
      DataTbls::UnloadBin(sgtDataTable.pTxtSuperUniques);
      sgtDataTable.pTxtSuperUniques = 0;
    }

    sgtDataTable.nTxtSuperUniquesSize = 0;
    if (sgtDataTable.pTxtMonUmodLink) {
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtMonUmodLink);
      sgtDataTable.pTxtMonUmodLink = 0;
    }
    if (sgtDataTable.pTxtMonUmod) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonUmod);
      sgtDataTable.pTxtMonUmod = 0;
    }

    sgtDataTable.nTxtMonUmodSize = 0;
    if (sgtDataTable.pTxtMonStats) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonStats);
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtMonStatsLink);
    }

    sgtDataTable.pTxtMonStats = 0;
    if (sgtDataTable.pTxtMonStatsEx) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonStatsEx);
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtMonStats2Link);
    }
    if (sgtDataTable.pTxtMonProp) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonProp);
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtMonPropLink);
    }

    sgtDataTable.nTxtMonPropSize = 0;
    if (sgtDataTable.pTxtMonSounds) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonSounds);
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgtDataTable.pTxtMonSoundsLink);
      sgtDataTable.nTxtMonSoundsSize = 0;
    }

    DATATBLS_UnloadMonSeqTxt();
    FreeParsedTC();
    if (sgtDataTable.pTxtMonLvl) {
      DataTbls::UnloadBin(sgtDataTable.pTxtMonLvl);
      sgtDataTable.nTxtMonLvlSize = 0;
    }

    TXT_UnloadUniqueMonsterNameTables();
}

// Populates sgtDataTable.pParsedTreasureClassDiffActChestABC by looking up each "Act N&lt;diff&gt; Chest &lt;A|B|C&gt;" TreasureClass name (formatted via sprintf) in the treasure-class link table for all 3 difficulties × 5 acts × 3 chest types (A/B/C). Stores a pointer to the resolved D2ParsedTreasureClassStrc or NULL for each slot.
void __stdcall TXT_AllocParsedTreasureClassDiffActChestABC() {
    // Static local variables (originally global data)
    static char * gaszTreasureClassChestColumnNames[3] = { (char*)"A", (char*)"B", (char*)"C" }; D2_STATIC_GUARD(gaszTreasureClassChestColumnNames, "D2Common::DATATBLS::MonsterTbls::TXT_AllocParsedTreasureClassDiffActChestABC::gaszTreasureClassChestColumnNames");
    static char * gapTreasureClassChestParsedData[3] = { (char*)"", (char*)" (N)", (char*)" (H)" }; D2_STATIC_GUARD(gapTreasureClassChestParsedData, "D2Common::DATATBLS::MonsterTbls::TXT_AllocParsedTreasureClassDiffActChestABC::gapTreasureClassChestParsedData");

    char szTCName[256];
    for (int nDifficulty = 0; nDifficulty < (int)_countof(gapTreasureClassChestParsedData); nDifficulty++) {
      for (int nAct = 0; nAct < 5; nAct++) {
        for (int nChest = 0; nChest < (int)_countof(gaszTreasureClassChestColumnNames); nChest++) {
          Storm::Source::SSTR::SStrPrintf(szTCName, 0x100, "Act %d%s Chest %s", nAct + 1, gapTreasureClassChestParsedData[nDifficulty], gaszTreasureClassChestColumnNames[nChest]);
          int nTCIdx = Fog::Src::Excel::GetLinkNodeIndex(sgtDataTable.pTxtMonsterTblsLink, szTCName, 0);
          sgtDataTable.pParsedTreasureClassDiffActChestABC.Difficulty[nDifficulty].Act[nAct].Chest[nChest] = nTCIdx >= 0 ? &sgtDataTable.pParsedTreasureClass[nTCIdx] : NULL;
        }
      }
    }
}

// 1.14d mac: 00148494
void __stdcall TXT_AllocItemDropData(D2PoolManagerStrc * pMemory) {
    sgtDataTable.pTxtMonsterTblsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\DATATBLS\\MonsterTbls.cpp", 0x60e);
    TC_GenerateAutoItemTypeTreasureClasses();
    TXT_AllocTxt_TreasureClassEx(pMemory);
    TXT_AllocParsedTreasureClassDiffActChestABC();
    if (sgtDataTable.nParsedTreasureClassSize < 0xffff) {
      return;
    }

    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x616);
    exit(-1);
}

// Allocates and compiles all monster-related TXT data tables into the given memory pool. Loads uniquetitle/uniqueprefix/uniquesuffix/uniqueappellation (each keyed on the 'Name' column via DATATBLS_LookupStringId), then delegates to per-table alloc helpers for monlvl, monstats/monstats2, monprop, monsounds, monseq, monumod, superuniques, monpreset, hireling, npc, and MonEquip. Called once at startup during data-table initialization.
// 1.14d mac: 0014a723
void __fastcall TXT_AllocMonsterTables(D2PoolManagerStrc * pMemory) {
    //@file uniquetitle | UniqueTitle.txt | This file lists the title parts of the names of unique monsters (the part of a name that comes from the title tables). The rows marked unused are empty slots.
    D2BinFieldInputStrc aFieldDefs[2] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_KEY_WORD, 0, 0, (void*)DataTbls::DATATBLS_LookupStringId}, //@ The text key of the title. unused marks an empty slot.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    gsTxtUniqueNameTables.apTable[0] = (uint16_t*)DataTbls::CompileTxt(pMemory, "uniquetitle", aFieldDefs, gsTxtUniqueNameTables.anSize, 2);
    aFieldDefs[0].szName = "Name";
    aFieldDefs[0].eType = eD2BinFieldInputType::FIELDTYPE_KEY_WORD;
    aFieldDefs[0].nSize = 0;
    aFieldDefs[0].nOffset = 0;
    aFieldDefs[0].fpLinker = (void*)DataTbls::DATATBLS_LookupStringId;
    aFieldDefs[1].szName = "end";
    aFieldDefs[1].eType = eD2BinFieldInputType::FIELDTYPE_END;
    aFieldDefs[1].nSize = 0;
    aFieldDefs[1].nOffset = 0;
    aFieldDefs[1].fpLinker = 0;
    gsTxtUniqueNameTables.apTable[1] = (uint16_t*)DataTbls::CompileTxt(pMemory, "uniqueprefix", aFieldDefs, gsTxtUniqueNameTables.anSize + 1, 2);
    aFieldDefs[0].szName = "Name";
    aFieldDefs[0].eType = eD2BinFieldInputType::FIELDTYPE_KEY_WORD;
    aFieldDefs[0].nSize = 0;
    aFieldDefs[0].nOffset = 0;
    aFieldDefs[0].fpLinker = (void*)DataTbls::DATATBLS_LookupStringId;
    aFieldDefs[1].szName = "end";
    aFieldDefs[1].eType = eD2BinFieldInputType::FIELDTYPE_END;
    aFieldDefs[1].nSize = 0;
    aFieldDefs[1].nOffset = 0;
    aFieldDefs[1].fpLinker = 0;
    gsTxtUniqueNameTables.apTable[2] = (uint16_t*)DataTbls::CompileTxt(pMemory, "uniquesuffix", aFieldDefs, gsTxtUniqueNameTables.anSize + 2, 2);
    aFieldDefs[0].szName = "Name";
    aFieldDefs[0].eType = eD2BinFieldInputType::FIELDTYPE_KEY_WORD;
    aFieldDefs[0].nSize = 0;
    aFieldDefs[0].nOffset = 0;
    aFieldDefs[0].fpLinker = (void*)DataTbls::DATATBLS_LookupStringId;
    aFieldDefs[1].szName = "end";
    aFieldDefs[1].eType = eD2BinFieldInputType::FIELDTYPE_END;
    aFieldDefs[1].nSize = 0;
    aFieldDefs[1].nOffset = 0;
    aFieldDefs[1].fpLinker = 0;
    gsTxtUniqueNameTables.apTable[3] = (uint16_t*)DataTbls::CompileTxt(pMemory, "uniqueappellation", aFieldDefs, gsTxtUniqueNameTables.anSize + 3, 2);
    TXT_AllocTxt_monlvl(pMemory);
    TXT_AllocItemDropData(pMemory);
    TXT_AllocTxt_monstats2(pMemory);
    TXT_AllocTxt_monprop(pMemory);
    TXT_AllocTxt_monsounds(pMemory);
    TXT_AllocTxt_monseq(pMemory);
    TXT_AllocTxt_monstats(pMemory);
    TXT_AllocTxt_monumod(pMemory);
    TXT_AllocTxt_superuniques(pMemory);
    TXT_AllocTxt_monpreset(pMemory);
    TXT_AllocTxt_hireling(pMemory);
    D2Common::Vendors::TXT_AllocTxt_vendors(pMemory);
    D2Common::SkillExperience::TXT_AllocTxt_skillexperience(pMemory);
    TXT_AllocTxt_npc(pMemory);
    TXT_AllocTxt_MonEquip(pMemory);
}

static void * keep_006543c0 = (0 ? (Unreferenced_006543c0(*(char * *)0), (void *)0) : (void *)0);
static void * keep_006543f0 = (0 ? (TC_SplitNextToken(*(char *)0, *(char * * *)0), (void *)0) : (void *)0);

} // namespace D2Common::DATATBLS::MonsterTbls

static_assert(sizeof(void*) != 4 || sizeof(D2MonSeqMonsterTbls) == 0xc, "D2MonSeqMonsterTbls is 0xc bytes on x86");
static_assert(sizeof(void*) != 4 || sizeof(D2ParsedTreasureClassEntriesStrc) == 0x1c, "D2ParsedTreasureClassEntriesStrc is 0x1c bytes on x86");
