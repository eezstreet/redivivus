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
    //@file arena | Arena.txt | This file controls the scoring of the arena (player versus player) mode. It has a single row.
    D2BinFieldInputStrc arena[8] = {
      {"Suicide", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0}, //@ The change of the arena score when a player kills themselves. (Described from the data, not verified in the game code.)
      {"PlayerKill", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0}, //@ The change of the arena score of a player who kills another player. (Described from the data, not verified in the game code.)
      {"PlayerKillPercent", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0}, //@ The percentage of the experience (or score) of the killed player that the killer receives. (Described from the data, not verified in the game code.)
      {"MonsterKill", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0}, //@ The change of the arena score of a player who kills a monster. (Described from the data, not verified in the game code.)
      {"PlayerDeath", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0}, //@ The change of the arena score of a player who is killed by another player. (Described from the data, not verified in the game code.)
      {"PlayerDeathPercent", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0}, //@ The percentage that the killed player loses. (Described from the data, not verified in the game code.)
      {"MonsterDeath", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0}, //@ The change of the arena score of a player who is killed by a monster. (Described from the data, not verified in the game code.)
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
    //@file chartemplate | CharTemplate.txt | This file holds premade characters (name, class, attributes, skills and equipment). It is used by the arena and by the test and debug character creation.
    D2BinFieldInputStrc chartemplate[79] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1d, 0, 0}, //@ The name of the template character.
      {"class", eD2BinFieldInputType::FIELDTYPE_CODE_CHAR, 0, 0x1e, &ITEMS::Items::sgptDataTable->pTxtPlayerClassLink}, //@ The class of the template character.
      {"act", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x20, 0}, //@ The act that the template character starts in.
      {"level", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1f, 0}, //@ The level of the template character.
      {"str", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x21, 0}, //@ The strength of the template character.
      {"dex", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x22, 0}, //@ The dexterity of the template character.
      {"vit", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x24, 0}, //@ The vitality of the template character.
      {"int", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x23, 0}, //@ The energy of the template character.
      {"Hitpoints", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x26, 0}, //@ The hit points of the template character.
      {"Mana", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x25, 0}, //@ The mana of the template character.
      {"ManaRegenBonus", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x27, 0}, //@ The mana regeneration bonus of the template character.
      {"Velocity", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x28, 0}, //@ The walk and run speed of the template character, in percent.
      {"AttackRate", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x29, 0}, //@ The attack rate of the template character, in percent.
      {"OtherRate", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2a, 0}, //@ The speed of the other actions of the template character (cast, hit recovery), in percent.
      {"RightSkill", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0}, //@ The skill that is on the right mouse button of the template character.
      {"Skill1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0}, //@ The skill of the first slot. There are nine.
      {"SkillLevel1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0}, //@ The level of the skill of the first slot.
      {"Skill2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0}, //@ ditto
      {"SkillLevel2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0}, //@ ditto
      {"Skill3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0}, //@ ditto
      {"SkillLevel3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0}, //@ ditto
      {"Skill4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0}, //@ ditto
      {"SkillLevel4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0}, //@ ditto
      {"Skill5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0}, //@ ditto
      {"SkillLevel5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0}, //@ ditto
      {"Skill6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0}, //@ ditto
      {"SkillLevel6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0}, //@ ditto
      {"Skill7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0}, //@ ditto
      {"SkillLevel7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0}, //@ ditto
      {"Skill8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0}, //@ ditto
      {"SkillLevel8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0}, //@ ditto
      {"Skill9", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0}, //@ ditto
      {"SkillLevel9", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0}, //@ ditto
      {"item1", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x78, 0}, //@ The code of the item in the first slot. There are fifteen.
      {"item1loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x7c, 0}, //@ Where the item of the first slot is put on the character.
      {"item1count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x7d, 0}, //@ How many of the item of the first slot there are.
      {"item2", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x80, 0}, //@ ditto
      {"item2loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x84, 0}, //@ ditto
      {"item2count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x85, 0}, //@ ditto
      {"item3", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x88, 0}, //@ ditto
      {"item3loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x8c, 0}, //@ ditto
      {"item3count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x8d, 0}, //@ ditto
      {"item4", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x90, 0}, //@ ditto
      {"item4loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x94, 0}, //@ ditto
      {"item4count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x95, 0}, //@ ditto
      {"item5", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0x98, 0}, //@ ditto
      {"item5loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9c, 0}, //@ ditto
      {"item5count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x9d, 0}, //@ ditto
      {"item6", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xa0, 0}, //@ ditto
      {"item6loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa4, 0}, //@ ditto
      {"item6count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xa5, 0}, //@ ditto
      {"item7", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xa8, 0}, //@ ditto
      {"item7loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xac, 0}, //@ ditto
      {"item7count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xad, 0}, //@ ditto
      {"item8", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xb0, 0}, //@ ditto
      {"item8loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xb4, 0}, //@ ditto
      {"item8count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xb5, 0}, //@ ditto
      {"item9", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xb8, 0}, //@ ditto
      {"item9loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xbc, 0}, //@ ditto
      {"item9count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xbd, 0}, //@ ditto
      {"item10", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xc0, 0}, //@ ditto
      {"item10loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc4, 0}, //@ ditto
      {"item10count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xc5, 0}, //@ ditto
      {"item11", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 200, 0}, //@ ditto
      {"item11loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcc, 0}, //@ ditto
      {"item11count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xcd, 0}, //@ ditto
      {"item12", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xd0, 0}, //@ ditto
      {"item12loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd4, 0}, //@ ditto
      {"item12count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xd5, 0}, //@ ditto
      {"item13", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xd8, 0}, //@ ditto
      {"item13loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xdc, 0}, //@ ditto
      {"item13count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xdd, 0}, //@ ditto
      {"item14", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xe0, 0}, //@ ditto
      {"item14loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe4, 0}, //@ ditto
      {"item14count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe5, 0}, //@ ditto
      {"item15", eD2BinFieldInputType::FIELDTYPE_RAW4, 0, 0xe8, 0}, //@ ditto
      {"item15loc", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xec, 0}, //@ ditto
      {"item15count", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xed, 0}, //@ ditto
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