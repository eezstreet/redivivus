#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Composit/Composit.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"

namespace D2Common::Merc {

// Returns the animation index for the weapon currently held by a mercenary unit by walking the global gaMercWeaponAnimMap table (14 entries) and matching nWeaponClass. Returns -1 if no match found.
static int32_t MERC_GetWeaponAnimIndex(D2UnitStrc * pUnit) {
    // Static local variables (originally global data)
    static D2MercWeaponAnimMapStrc gaMercWeaponAnimMap[14] = {
    {},
    {
        /* .nAnimIndex = */ 0x1,
        /* .nWeaponClass = */ 0x3
    },
    {
        /* .nAnimIndex = */ 0x2,
        /* .nWeaponClass = */ 0x6
    },
    {
        /* .nAnimIndex = */ 0x3,
        /* .nWeaponClass = */ 0x2
    },
    {
        /* .nAnimIndex = */ 0x4,
        /* .nWeaponClass = */ 0x5
    },
    {
        /* .nAnimIndex = */ 0x5,
        /* .nWeaponClass = */ 0x1
    },
    {
        /* .nAnimIndex = */ 0x6,
        /* .nWeaponClass = */ 0x7
    },
    {
        /* .nAnimIndex = */ 0x7,
        /* .nWeaponClass = */ 0x4
    },
    {
        /* .nAnimIndex = */ 0x8,
        /* .nWeaponClass = */ 0x8
    },
    {
        /* .nAnimIndex = */ 0x9,
        /* .nWeaponClass = */ 0x9
    },
    {
        /* .nAnimIndex = */ 0xa,
        /* .nWeaponClass = */ 0xa
    },
    {
        /* .nAnimIndex = */ 0xb,
        /* .nWeaponClass = */ 0xb
    },
    {
        /* .nAnimIndex = */ 0xc,
        /* .nWeaponClass = */ 0xc
    },
    {
        /* .nAnimIndex = */ 0xd,
        /* .nWeaponClass = */ 0xd
    }
}; D2_STATIC_GUARD(gaMercWeaponAnimMap, "D2Common::Merc::MERC_GetWeaponAnimIndex::gaMercWeaponAnimMap");

    int nWeaponClass;
    COMPOSIT::Composit::COMPOSIT_GetWeaponClassWithTransform(pUnit, pUnit->pInventory, (uint32_t*)&nWeaponClass, -1, 1);
    int iMapIdx = 0;
    do {
      if (nWeaponClass == gaMercWeaponAnimMap[iMapIdx].nWeaponClass) {
        return gaMercWeaponAnimMap[iMapIdx].nAnimIndex;
      }

      iMapIdx++;
    } while (iMapIdx < 0xe);

    return -1;
}

// Returns the D2MonSeqMonsterTbls entry for the unit's current skill sequence. For player-type units (mercs), resolves via apFixedSequenceTable indexed by weapon anim index. For monster units, looks up the monster's MonStats entry then retrieves by sequence ID. Returns null if no current skill or sequence ID &lt; 1.
// 1.14d mac: 0014b077
static D2MonSeqMonsterTbls * __stdcall GetMonsterSequenceTable(D2UnitStrc * pUnit) {
    // Static local variables (originally global data)
    static D2MonSeqMonsterTbls * apFixedSequenceTable[24] = {
    nullptr,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007468a0,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00746978,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00746a80,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00746b88,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00746c58,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::gaMonSeqMonsterTblData,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::gaMonSeqMonsterTblsExtra,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747088,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007471f0,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007472c8,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007473d8,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007474f8,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::gaMonSeqMonsterTbls,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747918,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747a08,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747b58,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747c78,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747ea0,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747d98,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00747fb0,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007480e8,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_007481f0,
    (D2MonSeqMonsterTbls*)&D2Common::Merc::D2MonSeqMonsterTbls_ARRAY_00748310
}; D2_STATIC_GUARD(apFixedSequenceTable, "D2Common::Merc::GetMonsterSequenceTable::apFixedSequenceTable");

    int32_t nWeaponClass;
    D2MonStatsTxt* pMonStatsTxt;
    D2MonSeqMonsterTbls* pFixedSeqTable;
    D2SkillStrc* pCurSkill = Units::GetCurrentSkill(pUnit);
    if (!pCurSkill) {
      return nullptr;
    }

    uint32_t nSequenceId = Skills::GetSequenceId(pUnit, pCurSkill);
    if ((int)nSequenceId <= 0) {
      return nullptr;
    }

    eD2UnitType eUnitType = eD2UnitType::UNIT_COUNT;
    if (pUnit) {
      eUnitType = pUnit->eUnitType;
    }

    D2MonSeqMonsterTbls* pSeqTable = 0;
    if (eUnitType == eD2UnitType::UNIT_PLAYER) {
      pFixedSeqTable = apFixedSequenceTable[nSequenceId];
      nWeaponClass = MERC_GetWeaponAnimIndex(pUnit);
      if (nWeaponClass == -1) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x533);
        exit(-1);
      }

      pSeqTable = pFixedSeqTable + nWeaponClass;
    } else if (eUnitType == eD2UnitType::UNIT_MONSTER) {
      if (!pUnit) {
        nWeaponClass = -1;
      } else {
        nWeaponClass = pUnit->nClassId;
      }

      pMonStatsTxt = DATATBLS::MonsterTbls::TXT_MonStats_GetLine(nWeaponClass);
      if (pMonStatsTxt) {
        pSeqTable = DATATBLS::MonsterTbls::GetMonsterSequenceTableByIndex(nSequenceId);
      }
    }

    return pSeqTable;
}

// 2022.01.09 - dzik
// 1.14d mac: 0014b05a
D2MonSeqTxt * __stdcall MERC_GetSequenceTxt(D2UnitStrc * pUnit) {
    D2MonSeqMonsterTbls* pSeqTable = GetMonsterSequenceTable(pUnit);
    if (!pSeqTable) {
      return nullptr;
    }

    return pSeqTable->pMonSeqTxt;
}

// 2022.01.09 - dzik
// 1.14d mac: 0014b17b
int32_t __stdcall GetCounter1(D2UnitStrc * pUnit) {
    D2MonSeqMonsterTbls* pSeqTable = GetMonsterSequenceTable(pUnit);
    if (!pSeqTable) {
      return 0;
    }

    return pSeqTable->nCounter1 << 8;
}

// 2022.01.09 - dzik
// 1.14d mac: 0014b19c
int32_t __stdcall GetCounter2(D2UnitStrc * pUnit) {
    D2MonSeqMonsterTbls* pSeqTable = GetMonsterSequenceTable(pUnit);
    if (!pSeqTable) {
      return 0;
    }

    return pSeqTable->nCounter2;
}

// 2022.01.09 - dzik
// 1.14d mac: 0014b1ba
void __stdcall ANIM_GetSequenceFrameInfo(D2MonSeqTxt * pSeqData, int32_t nStartFrame, int32_t nEndFrame, uint32_t * pnMode, uint32_t * pnFrame, uint32_t * pnDirection, uint32_t * pnEvent) {
    if (!pSeqData) {
      *pnMode = 0;
      *pnFrame = 0;
      *pnDirection = 0;
      *pnEvent = 0;
      return;
    }

    D2MonSeqTxt* pTargetSeq = &pSeqData[nStartFrame >> 8];
    *pnMode = pTargetSeq->mode;
    *pnFrame = pTargetSeq->frame;
    *pnDirection = pTargetSeq->dir;

    if (nStartFrame == nEndFrame) {
      *pnEvent = pTargetSeq->event;
      return;
    }

    *pnEvent = 0;
    int32_t nTargetIdx = nStartFrame >> 8;
    int32_t nIdx = (nEndFrame >> 8) + 1;
    D2MonSeqTxt* pSeq = &pSeqData[nIdx];
    for (; nIdx <= nTargetIdx; ++nIdx, ++pSeq) {
      if (pSeq->event) {
        *pnEvent = pSeq->event;
      }
    }
}

// 2022.01.09 - dzik
// 1.14d mac: 0014b258
void __stdcall ANIM_GetEventFrame(D2MonSeqTxt * pSeqData, int32_t nFrameIdx, int32_t * pnEvent) {
    if (!pSeqData) {
      *pnEvent = 0;
      return;
    }

    *pnEvent = pSeqData[nFrameIdx >> 8].event;
}

// 2022.01.09 - dzik
// 1.14d mac: 0017be2f
uint16_t * __fastcall GetMercTypeString(uint32_t nIndex) {
    // Static local variables (originally global data)
    static int16_t aMercTypeLocaleStringIds[9] = {
    0x0,
    0xd2b,
    0xd2c,
    0x2b52,
    0x2b50,
    0x2b51,
    0xd31,
    0xd30,
    0xd2f
}; D2_STATIC_GUARD(aMercTypeLocaleStringIds, "D2Common::Merc::GetMercTypeString::aMercTypeLocaleStringIds");

    if ((int)nIndex >= 0 && nIndex < 9 && aMercTypeLocaleStringIds[nIndex]) {
      uint16_t* pszMercType;
      pszMercType = D2Lang::StrTable::strtable::GetLocaleString(aMercTypeLocaleStringIds[nIndex]);
      return pszMercType;
    }

    return nullptr;
}

// 2022.01.09 - dzik
// 1.14d mac: 0017be64
int32_t __fastcall GetMercAct(BOOL bIsExpansion, int32_t nClassId, uint16_t nMercNameId) {
    D2HirelingTxt* pHirelingTxt = DATATBLS::MonsterTbls::GetHirelingEntryByClassId(bIsExpansion, nClassId, nullptr);
    if (pHirelingTxt) {
      return pHirelingTxt->act - 1;
    }

    pHirelingTxt = DATATBLS::MonsterTbls::GetHirelingEntryByNameId(bIsExpansion, nMercNameId, nullptr);
    if (pHirelingTxt) {
      return pHirelingTxt->act - 1;
    }

    return 0;
}

// 2022.01.09 - dzik
// 1.14d mac: 0017be1a
int32_t __stdcall GetBaseExperience(int32_t nLevel, int32_t nExpPerLevel) {
    return (nLevel + 1) * nLevel * nLevel * nExpPerLevel;
}

// 2022.01.09 - dzik
// 1.14d mac: 0017beb6
uint32_t __stdcall GetReviveCost(D2UnitStrc * pUnit) {
    int nLevel = Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_level, 0);
    uint32_t nCost = nLevel * nLevel / 2 * 0xf;
    if (nCost <= 50000) {
      return nCost;
    }

    nCost = 50000;
    return nCost;
}

// Randomly selects a mercenary (hireling) from the appropriate act/difficulty table and computes all rolled stats (level, HP, STR, DEX, damage, defense, XP, cost, resists) into pHireData. Uses nMercSeed to initialize the RNG. Level is buyer's level ±5 clamped to 2. All per-level deltas are scaled from the selected HirelingTxt row. Returns TRUE on success, FALSE if no valid hireling entry exists.
// 1.14d mac: 0017bbcd
BOOL __fastcall RollMercStats(int32_t nVersion, D2UnitStrc * pUnit, int32_t nMercSeed, int32_t nAct, int32_t nDifficulty, D2HirelingHireData * pHireData) {
    D2HirelingTxt* pHirelingList[16];
    D2SeedStrc tSeed;

    Seed::SEED_InitDefault(&tSeed);
    Seed::InitSeed_Param_666(&tSeed, nMercSeed);

    int32_t nEntries = 0;
    pHirelingList[0] = nullptr;
    for (D2HirelingTxt* pEntry = DATATBLS::MonsterTbls::GetHirelingDataTable(nVersion, nAct, nDifficulty, nullptr); pEntry; pEntry = DATATBLS::MonsterTbls::GetHirelingDataTable(nVersion, nAct, nDifficulty, pEntry)) {
      pHirelingList[nEntries] = pEntry;
      ++nEntries;
    }

    if (!nEntries) {
      return 0;
    }

    D2HirelingTxt* pHirelingTxt = pHirelingList[Seed::RANDOM_RandomNumberSelector(&tSeed, nEntries)];
    pHireData->nId = pHirelingTxt->id;

    int32_t nBaseLevel = Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_level, 0) - 5;
    int32_t nLevel = nBaseLevel + D2_SeedRoll(&tSeed) % 5;
    if (nLevel < 2) {
      nLevel = 2;
    }

    int32_t nLevelUps = nLevel - pHirelingTxt->level;
    nLevel = pHirelingTxt->level + nLevelUps;
    pHireData->nLevel = nLevel;

    pHireData->nHp = pHirelingTxt->hp + nLevelUps * pHirelingTxt->hpPerlvl;
    pHireData->nHp = pHireData->nHp > 40 ? pHireData->nHp : 40;

    pHireData->nStrength = pHirelingTxt->str + (nLevelUps * pHirelingTxt->strPerlvl >> 3);
    pHireData->nStrength = pHireData->nStrength > 10 ? pHireData->nStrength : 10;

    pHireData->nDexterity = pHirelingTxt->dex + (nLevelUps * pHirelingTxt->dexPerlvl >> 3);
    pHireData->nDexterity = pHireData->nDexterity > 10 ? pHireData->nDexterity : 10;

    pHireData->nCost = pHirelingTxt->gold * (15 * nLevelUps + 100) / 100;
    pHireData->nCost = pHirelingTxt->gold > pHireData->nCost ? pHirelingTxt->gold : pHireData->nCost;

    pHireData->nExperience = (nLevel + 1) * pHirelingTxt->expPerLvl * nLevel * nLevel;
    pHireData->nExperience = pHireData->nExperience > 0 ? pHireData->nExperience : 0;

    pHireData->nDefense = pHirelingTxt->defense + nLevelUps * pHirelingTxt->defPerlvl;
    pHireData->nDefense = pHireData->nDefense > 0 ? pHireData->nDefense : 0;

    pHireData->nMinDamage = pHirelingTxt->dmgMin + (nLevelUps * pHirelingTxt->dmgPerlvl >> 3);
    pHireData->nMinDamage = pHireData->nMinDamage > 0 ? pHireData->nMinDamage : 0;

    pHireData->nMaxDamage = pHirelingTxt->dmgMax + (nLevelUps * pHirelingTxt->dmgPerlvl >> 3);
    pHireData->nMaxDamage = pHireData->nMaxDamage > 1 ? pHireData->nMaxDamage : 1;

    pHireData->nShare = pHirelingTxt->share;
    pHireData->nShare = pHireData->nShare > 0 ? pHireData->nShare : 0;

    pHireData->nResists = pHirelingTxt->resist;
    pHireData->nResists = pHireData->nResists > 0 ? pHireData->nResists : 0;

    pHireData->nHireDescription = pHirelingTxt->hiredesc;
    pHireData->field13_0x34 = 1;
    pHireData->field14_0x38 = 0;
    return 1;
}

} // namespace D2Common::Merc

// =============================================================================
// Co-located global data definitions
// =============================================================================

namespace D2Common::Merc {

// Initialized data

D2MonSeqTxt D2MonSeqTxt_ARRAY_007466dc[7] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_007466dc, "D2Common::Merc::D2MonSeqTxt_ARRAY_007466dc");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00746820[21] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x3
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x3
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x3
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00746820, "D2Common::Merc::D2MonSeqTxt_ARRAY_00746820");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00746948[8] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00746948, "D2Common::Merc::D2MonSeqTxt_ARRAY_00746948");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00746a20[16] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00746a20, "D2Common::Merc::D2MonSeqTxt_ARRAY_00746a20");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00746b28[16] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x3,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x3,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x3,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x3,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x3,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x3,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x3,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x3,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x3
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00746b28, "D2Common::Merc::D2MonSeqTxt_ARRAY_00746b28");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00746c30[6] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00746c30, "D2Common::Merc::D2MonSeqTxt_ARRAY_00746c30");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00746d00[16] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00746d00, "D2Common::Merc::D2MonSeqTxt_ARRAY_00746d00");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00746e08[33] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x2
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x3
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x4
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x5
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x6
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x7
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x8
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x9
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xa
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xb
    },
    {
        /* .sequence = */ 0x100,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xc
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xd
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xe
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xf
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x10
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x11
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x12
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x13
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00746e08, "D2Common::Merc::D2MonSeqTxt_ARRAY_00746e08");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00746f78[45] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x2
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x2
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x2
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x3
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x3
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x4
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x4
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x5
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x6
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x7
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x8
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x9
    },
    {
        /* .sequence = */ 0x100,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xa
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xb
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xc
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xd
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xe
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0xf
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x10
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x7,
        /* .event = */ 0x11
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00746f78, "D2Common::Merc::D2MonSeqTxt_ARRAY_00746f78");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747130[32] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x10,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x11,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747130, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747130");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747298[8] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747298, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747298");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747370[17] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747370, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747370");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747480[20] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747480, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747480");

D2MonSeqTxt D2MonSeqTxt_ARRAY_007475a0[16] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_007475a0, "D2Common::Merc::D2MonSeqTxt_ARRAY_007475a0");

D2MonSeqTxt D2MonSeqTxt_ARRAY_007476a8[104] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {},
    {
        /* .sequence = */ 0xd,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x10d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x20d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x30d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x40d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x50d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x60d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x70d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x80d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x90d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xa0d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xb0d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xc0d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xd0d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xe0d,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x607,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x707,
        /* .mode = */ 0x0,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x807,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x907,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xa07,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xb07,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xc07,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xd07,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xe07,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0xf07,
        /* .mode = */ 0x0,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x10,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x11,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x12,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x10,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x7,
        /* .frame = */ 0x11,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_007476a8, "D2Common::Merc::D2MonSeqTxt_ARRAY_007476a8");

D2MonSeqTxt D2MonSeqTxt_ARRAY_007479c0[12] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xb,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xb,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xb,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xb,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xb,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xb,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xf,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_007479c0, "D2Common::Merc::D2MonSeqTxt_ARRAY_007479c0");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747ab0[28] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x8,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0x10,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747ab0, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747ab0");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747c00[20] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x10,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x11,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x12,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {},
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747c00, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747c00");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747d20[20] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747d20, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747d20");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747e40[16] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747e40, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747e40");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00747f48[17] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00747f48, "D2Common::Merc::D2MonSeqTxt_ARRAY_00747f48");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00748058[24] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xc,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00748058, "D2Common::Merc::D2MonSeqTxt_ARRAY_00748058");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00748190[16] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xd,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    }
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00748190, "D2Common::Merc::D2MonSeqTxt_ARRAY_00748190");

D2MonSeqTxt D2MonSeqTxt_ARRAY_00748298[20] = {
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x0,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x1,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x2,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x3,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x4,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x5,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x6,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x7,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x8,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x9,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xa,
        /* .dir = */ 0x0,
        /* .event = */ 0x1
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xb,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xc,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xd,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xe,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0xf,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {
        /* .sequence = */ 0x0,
        /* .mode = */ 0xa,
        /* .frame = */ 0x10,
        /* .dir = */ 0x0,
        /* .event = */ 0x0
    },
    {}
}; D2_GLOBAL_GUARD(D2MonSeqTxt_ARRAY_00748298, "D2Common::Merc::D2MonSeqTxt_ARRAY_00748298");

} // namespace D2Common::Merc
