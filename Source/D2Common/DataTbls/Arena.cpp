#include "Source/D2Common/DataTbls/ArenaTbls.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/DataTbls/ArenaTbls.data.h"

static int sgCharTemplateLevelIndex[64] = {}; D2_STATIC_GUARD(sgCharTemplateLevelIndex, "sgCharTemplateLevelIndex");
static D2CharTemplateTxt * sgpTxtCharTemplate = 0; D2_STATIC_GUARD(sgpTxtCharTemplate, "sgpTxtCharTemplate");
int nTxtCharTemplateSize = 0; D2_GLOBAL_GUARD(nTxtCharTemplateSize, "nTxtCharTemplateSize");
static D2ArenaTxt * sgpTxtArena = 0; D2_STATIC_GUARD(sgpTxtArena, "sgpTxtArena");

namespace D2Common::DATATBLS::ArenaTbls {

// Defines the binary field layout for arena.txt (Suicide, PlayerKill, PlayerKillPercent, MonsterKill, PlayerDeath, PlayerDeathPercent, MonsterDeath — all INT) and calls CompileTxt to parse and store the result into sgpTxtArena. In: pMemory pool.
// 1.14d mac: 00139fea
void __fastcall TXT_LoadArenaTxt(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc arena[8] = {
      {"Suicide", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"PlayerKill", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"PlayerKillPercent", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"MonsterKill", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"PlayerDeath", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"PlayerDeathPercent", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"MonsterDeath", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtArena = (D2ArenaTxt*)DataTbls::CompileTxt(pMemory, "arena", arena, nullptr, 0x1c);
}

// 1.14d mac: 0013a06d
D2ArenaTxt * __fastcall GetArenaTxtRecord(int32_t nArenaType) {
    if (nArenaType >= 1) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x41);
      exit(-1);
    }

    return sgpTxtArena + nArenaType;
}

// 1.14d mac: 0013a0b1
void __stdcall FreeArenaTxt() {
    DataTbls::UnloadBin(sgpTxtArena);
    sgpTxtArena = 0;
}

// Builds sgCharTemplateLevelIndex (int[64]): for each CharTemplate level the index of its first row. Rows (stride 0xf0, level byte at +0x1f) must be sorted by ascending level; halts at line 0x5c otherwise.
static void __stdcall TXT_BuildCharTemplateLevelIndex(D2CharTemplateTxt * pCharTemplateTxt, int32_t nCount) {
    memset(sgCharTemplateLevelIndex, 0, sizeof(sgCharTemplateLevelIndex));
    int nPrevLevel = 0;
    int i = 0;
    if (nCount <= 0) {
      return;
    }

    do {
      int nLevel;
      nLevel = (int)pCharTemplateTxt[i].level;
      if (nPrevLevel > nLevel) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x5c);
        exit(-1);
      }
      if (nLevel > nPrevLevel) {
        sgCharTemplateLevelIndex[nLevel] = i;
        nPrevLevel = nLevel;
      }

      i++;
    } while (i < nCount);
}

// Arena preset-fighter roster loader (= beta D2Common ARENA_LoadCharTemplatesTxt, DATATBLS\Arena.cpp). LIVE in 1.14d: called by TXT_InitTxtFiles at game init, compiles chartemplate.txt into the level-indexed ArenaCharTemplate[] (0xF8-byte records: Name, class->index, level, str/int/Hitpoints/Mana/ManaRegenBonus/Velocity/AttackRate/OtherRate, RightSkill, Skill1-9+SkillLevel1-9, item1-15 (code/loc/count)). Retail ships no chartemplate.txt so it loads 0 rows. Provide the data file to populate the arena roster for arena mode; spawn via the GetCharTemplateRecord(level,n) accessors. Arena GAMEPLAY (rounds/combat) was the part actually cut.
// 1.14d mac: 0013a0da
void __fastcall TXT_LoadCharTemplateTxt(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc chartemplate[79] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1d, 0, 0},
      {"class", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x1e, &ITEMS::Items::sgptDataTable->pTxtPlayerClassLink},
      {"act", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x20, 0},
      {"level", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1f, 0},
      {"str", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x21, 0},
      {"dex", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x22, 0},
      {"vit", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x24, 0},
      {"int", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23, 0},
      {"Hitpoints", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x26, 0},
      {"Mana", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25, 0},
      {"ManaRegenBonus", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x27, 0},
      {"Velocity", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x28, 0},
      {"AttackRate", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x29, 0},
      {"OtherRate", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2a, 0},
      {"RightSkill", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"Skill1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"SkillLevel1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"Skill2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"SkillLevel2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"Skill3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"SkillLevel3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"Skill4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"SkillLevel4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"Skill5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"SkillLevel5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"Skill6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"SkillLevel6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"Skill7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"SkillLevel7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"Skill8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"SkillLevel8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"Skill9", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"SkillLevel9", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0},
      {"item1", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x78, 0},
      {"item1loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x7c, 0},
      {"item1count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x7d, 0},
      {"item2", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x80, 0},
      {"item2loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x84, 0},
      {"item2count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x85, 0},
      {"item3", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x88, 0},
      {"item3loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x8c, 0},
      {"item3count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x8d, 0},
      {"item4", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x90, 0},
      {"item4loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x94, 0},
      {"item4count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x95, 0},
      {"item5", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x98, 0},
      {"item5loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9c, 0},
      {"item5count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9d, 0},
      {"item6", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xa0, 0},
      {"item6loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa4, 0},
      {"item6count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa5, 0},
      {"item7", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xa8, 0},
      {"item7loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xac, 0},
      {"item7count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xad, 0},
      {"item8", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xb0, 0},
      {"item8loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xb4, 0},
      {"item8count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xb5, 0},
      {"item9", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xb8, 0},
      {"item9loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xbc, 0},
      {"item9count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xbd, 0},
      {"item10", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xc0, 0},
      {"item10loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc4, 0},
      {"item10count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc5, 0},
      {"item11", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 200, 0},
      {"item11loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcc, 0},
      {"item11count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcd, 0},
      {"item12", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xd0, 0},
      {"item12loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd4, 0},
      {"item12count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd5, 0},
      {"item13", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xd8, 0},
      {"item13loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xdc, 0},
      {"item13count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xdd, 0},
      {"item14", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xe0, 0},
      {"item14loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe4, 0},
      {"item14count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe5, 0},
      {"item15", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xe8, 0},
      {"item15loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xec, 0},
      {"item15count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xed, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtCharTemplate = (D2CharTemplateTxt*)DataTbls::CompileTxt(pMemory, "chartemplate", chartemplate, &nTxtCharTemplateSize, 0xf0);
    TXT_BuildCharTemplateLevelIndex(sgpTxtCharTemplate, nTxtCharTemplateSize);
}

// 1.14d mac: 0013b1ae
void __stdcall FreeCharTemplateTxt() {
    DataTbls::UnloadBin(sgpTxtCharTemplate);
    sgpTxtCharTemplate = 0;
}

// 1.14d mac: 0013b255
uint32_t __fastcall GetClassFromCharTemplateTxt(int32_t nTemplate, int32_t nLevel) {
    if (nTemplate <= 0) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xf5);
      exit(-1);
    } else {
      int nRowIdx;
      nRowIdx = sgCharTemplateLevelIndex[nLevel] - 1 + nTemplate;
      if (!(nRowIdx < nTxtCharTemplateSize)) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xf8);
        exit(-1);
      }

      return (uint32_t)sgpTxtCharTemplate[nRowIdx]._class;
    }
}

} // namespace D2Common::DATATBLS::ArenaTbls