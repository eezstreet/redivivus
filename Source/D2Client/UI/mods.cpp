#include "Source/D2Client/UI/SkillDesc.h"
#include "Source/D2Client/Game/Game.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/UI/SpellSel.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Client/Unit/PlrSkills.h"
#include "Source/D2Common/D2CharStatsTxt.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Game/D2Game.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Win/D2Win.h"
#include "Source/globals/globals.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/UI/Help.data.h"
#include "Source/D2Client/UI/SkillDesc.data.h"
#include "Source/D2Common/DataTbls/DataTbls.inline.h"
#include "Source/D2Common/Items/Items.inline.h"
#include "Source/D2Common/Units/Units.inline.h"

static eD2States gaeSetBonusStates[6] = { eD2States::STATE_itemset1, eD2States::STATE_itemset2, eD2States::STATE_itemset3, eD2States::STATE_itemset4, eD2States::STATE_itemset5, eD2States::STATE_itemset6 }; D2_STATIC_GUARD(gaeSetBonusStates, "gaeSetBonusStates");
static int gnPopCountBitTable[64] = {
    0x0,
    0x1,
    0x1,
    0x2,
    0x1,
    0x2,
    0x2,
    0x3,
    0x1,
    0x2,
    0x2,
    0x3,
    0x2,
    0x3,
    0x3,
    0x4,
    0x1,
    0x2,
    0x2,
    0x3,
    0x2,
    0x3,
    0x3,
    0x4,
    0x2,
    0x3,
    0x3,
    0x4,
    0x3,
    0x4,
    0x4,
    0x5,
    0x1,
    0x2,
    0x2,
    0x3,
    0x2,
    0x3,
    0x3,
    0x4,
    0x2,
    0x3,
    0x3,
    0x4,
    0x3,
    0x4,
    0x4,
    0x5,
    0x2,
    0x3,
    0x3,
    0x4,
    0x3,
    0x4,
    0x4,
    0x5,
    0x3,
    0x4,
    0x4,
    0x5,
    0x4,
    0x5,
    0x5,
    0x6
}; D2_STATIC_GUARD(gnPopCountBitTable, "gnPopCountBitTable");
static D2SkillChargeDescStrc gaSkillChargeDescTable[6] = {
    {
        /* .nFileIndex = */ 0x0,
        /* .nDescFunc = */ 0x1,
        /* .wDescStrPos = */ 0xdaa,
        /* .wDescStrNeg = */ 0xdaa,
        /* .nDescVal = */ 0x2
    },
    {
        /* .nFileIndex = */ 0x1,
        /* .nDescFunc = */ 0x1,
        /* .wDescStrPos = */ 0xdac,
        /* .wDescStrNeg = */ 0xdac,
        /* .nDescVal = */ 0x2
    },
    {
        /* .nFileIndex = */ 0x2,
        /* .nDescFunc = */ 0x1,
        /* .wDescStrPos = */ 0xdab,
        /* .wDescStrNeg = */ 0xdab,
        /* .nDescVal = */ 0x2
    },
    {
        /* .nFileIndex = */ 0x3,
        /* .nDescFunc = */ 0x1,
        /* .wDescStrPos = */ 0xdad,
        /* .wDescStrNeg = */ 0xdad,
        /* .nDescVal = */ 0x2
    },
    {
        /* .nFileIndex = */ 0x9,
        /* .nDescFunc = */ 0x1,
        /* .wDescStrPos = */ 0xdae,
        /* .wDescStrNeg = */ 0xdae,
        /* .nDescVal = */ 0x2
    },
    {
        /* .nFileIndex = */ 0x7,
        /* .nDescFunc = */ 0x1,
        /* .wDescStrPos = */ 0xdaf,
        /* .wDescStrNeg = */ 0xdaf,
        /* .nDescVal = */ 0x2
    }
}; D2_STATIC_GUARD(gaSkillChargeDescTable, "gaSkillChargeDescTable");

namespace D2Client::UI::SkillDesc {

D2MonTypeTxt * __fastcall GetMonTypeLine(int32_t nMonType) {
    if (nMonType >= 0 && nMonType < D2Common::ITEMS::Items::sgptDataTable->nTxtMonPropSize) {
      return D2Common::ITEMS::Items::sgptDataTable->pTxtMonType + nMonType;
    }

    return D2Common::ITEMS::Items::sgptDataTable->pTxtMonType;
}

// NOTE: Register params: pUnit (ECX): D2UnitStrc *, pwszOutputBuffer (EDX): short *
// 1.14d mac: 000c1e4c
void __fastcall DamageToUndeadText(D2UnitStrc * pUnit, short * pwszOutputBuffer, int32_t nMaxBufferSize) {
    int nInitCount;
    uint16_t* pInitDst;
    uint16_t wszTooltipLine[128];
    char szPercentBuffer[12];
    uint16_t wszPercentValue[10];
    for (nInitCount = 0; nInitCount < 0x80; nInitCount++) {
      wszTooltipLine[nInitCount] = L'\0';
    }

    uint16_t* wszPlus = D2Lang::StrTable::strtable::GetLocaleString(0xfa2);
    uint16_t* wszMinus = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
    uint16_t* wszText2 = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
    uint16_t* wszText2_00 = D2Lang::StrTable::strtable::GetLocaleString(0xfa1);
    wszPercentValue[0] = L'\0';
    wszPercentValue[1] = 0;
    wszPercentValue[2] = 0;
    wszPercentValue[3] = 0;
    wszPercentValue[4] = 0;
    wszPercentValue[5] = 0;
    wszPercentValue[6] = 0;
    wszPercentValue[7] = 0;
    wszPercentValue[8] = 0;
    wszPercentValue[9] = 0;
    Storm::Source::SSTR::SStrPrintf(szPercentBuffer, 10, "%i", 0x32);
    D2Lang::UTF8_ConvertToWideChar(wszPercentValue, szPercentBuffer, 9);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszPlus);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszPercentValue);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszText2_00);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszText2);
    wszPlus = D2Lang::StrTable::strtable::GetLocaleString(0xde2);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszPlus);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszMinus);
    D2Lang::Unicode::UNISYS::AppendToBuffer((uint16_t*)pwszOutputBuffer, wszTooltipLine);
}

static void __stdcall SKILLDESC_BuildStatListDesc(D2UnitStrc * pUnit, D2StatListExStrc * pStatList, int * pnStatValues) {
    // Static local variables (originally global data)
    static int gnSkillStatListDescCount = 0x8f; D2_STATIC_GUARD(gnSkillStatListDescCount, "D2Client::UI::SkillDesc::SKILLDESC_BuildStatListDesc::gnSkillStatListDescCount");
    static eD2UnitStat gnSkillDescLayoutA[572] = {
    (eD2UnitStat)-1,
    eD2UnitStat::UNITSTAT_vitality,
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_req_percent,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(231476684),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_replenish_durability,
    eD2UnitStat::UNITSTAT_maxstamina,
    static_cast<eD2UnitStat>(1392071417),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_replenish_quantity,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(1392202491),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_maxdurability_percent,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(229838259),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_extra_stack,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(1391940343),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_throwable,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(234294775),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_lightradius,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(231345610),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_find_magic_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(723069721),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_magicbonus,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(723069721),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_find_gold_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(723004184),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_goldbonus,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(723004184),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_damagetomana,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(232328665),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_thorns_perlevel,
    eD2UnitStat::UNITSTAT_maxmana,
    static_cast<eD2UnitStat>(228986278),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_attackertakeslightdamage,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(231607758),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_attackertakesdamage,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(228986278),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_healafterdemonkill,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(236129811),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_manaafterkill,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(234622460),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_reanimate,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(723331869),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_poisonlengthresist,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(232132054),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_halffreezeduration,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(232656350),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_cannotbefrozen,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(235933200),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_magic_damage_reduction,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(230559166),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_normal_damage_reduction,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(230624703),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_absorbcold_percent,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(235081219),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_absorblight_percent,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(234819071),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_absorbfire_percent,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(234687997),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_absorbmagic_percent,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(234950145),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_absorb_ltng_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(658384702),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_absorblight,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(234884608),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_absorb_cold_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(235146756),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_absorbcold,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(235146756),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_absorb_fire_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(234753534),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_absorbfire,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(234753534),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_absorbmagic,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(235015682),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_resist_pois_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(228461982),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_poisonresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(228461982),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_resist_ltng_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(228330908),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_lightresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(228330908),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_resist_cold_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(228265371),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_coldresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(228265371),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_resist_fire_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(228199834),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_fireresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(228199834),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_magicresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(228396445),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_damageresist,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(230624703),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_maxpoisonresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(235867663),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_maxlightresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(235736589),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_maxcoldresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(235671052),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_maxfireresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(235605515),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_maxmagicresist,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(235802126),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_regenstamina_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(232263128),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_staminarecoverybonus,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(232263128),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_staminadrainpct,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(656680740),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_stamina_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(234497809),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_maxstamina,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(234497809),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_manarecoverybonus,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(232984035),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_mana_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(227872149),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_maxmana_percent,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(229772722),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_maxmana,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(227872149),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_hpregen,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(230755766),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_hp_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(228920741),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_maxhp_percent,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(229707185),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_maxhp,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228920741),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_energy_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(227806612),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(227806612),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_vitality_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(227741075),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_vitality,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(227741075),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_dexterity_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(227675538),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(227675538),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_strength_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(227610001),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(227610001),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_armorclass_vs_missile,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(235998737),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_armorclass_vs_hth,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(236064274),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_armorclass,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228134297),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_armor_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(228134297),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_armorpercent_perlevel,
    eD2UnitStat::UNITSTAT_mana,
    static_cast<eD2UnitStat>(230690240),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_armor_percent,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(230690240),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_damagetargetac,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(232787424),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_knockback,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(229182889),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_slow,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(723266332),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_freeze,
    eD2UnitStat::UNITSTAT_level,
    static_cast<eD2UnitStat>(231738832),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_howl,
    eD2UnitStat::UNITSTAT_newskills,
    static_cast<eD2UnitStat>(723135258),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_stupidity,
    eD2UnitStat::UNITSTAT_level,
    static_cast<eD2UnitStat>(723397406),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_item_preventheal,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(232590813),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_openwounds_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(234425849),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_openwounds,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(231804369),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_deadlystrike_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(235343367),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_deadlystrike,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(235343367),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_crushingblow_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(231804369),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_crushingblow,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(234425849),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_lifedrainmindam,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(230952388),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_manadrainmindam,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(230886851),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_pois_damagemax_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(233049572),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_poisonmaxdam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(233049572),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_poisonmindam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(233115109),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_poisonlength,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(233115109),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_cold_damagemax_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(228789667),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_coldmaxdam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228789667),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_coldmindam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228855204),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_ltng_damagemax_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(228658593),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_lightmaxdam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228658593),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_lightmindam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228724130),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_fire_damagemax_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(228527519),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_firemaxdam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228527519),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_firemindam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228593056),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_magicmindam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(237112866),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_magicmaxdam,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(237112866),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_tohit_undead_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(233246183),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_undead_tohit,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(233246183),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_damage_undead_perlevel,
    eD2UnitStat::UNITSTAT_mana,
    static_cast<eD2UnitStat>(232918498),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_undeaddamage_percent,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(232918498),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_tohit_demon_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(233180646),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_demon_tohit,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(233180646),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_damage_demon_perlevel,
    eD2UnitStat::UNITSTAT_mana,
    static_cast<eD2UnitStat>(232852961),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_demondamage_percent,
    eD2UnitStat::UNITSTAT_statpts,
    static_cast<eD2UnitStat>(232852961),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_tohit_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(228068760),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_tohit,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228068760),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_tohitpercent_perlevel,
    eD2UnitStat::UNITSTAT_maxhp,
    static_cast<eD2UnitStat>(723200795),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_tohit_percent,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(723200795),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_fractionaltargetac,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(235212293),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_ignoretargetac,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(232459739),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_kick_damage_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(234556923),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_kickdamage,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(234556923),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_normaldamage,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(234360312),
    eD2UnitStat::UNITSTAT_dexterity,
    eD2UnitStat::UNITSTAT_secondary_maxdamage,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(227937686),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_secondary_mindamage,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228003223),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_maxdamage_perlevel,
    eD2UnitStat::UNITSTAT_hitpoints,
    static_cast<eD2UnitStat>(227937686),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_maxdamage,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(227937686),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_mindamage,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(228003223),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_maxdamage_percent_perlevel,
    eD2UnitStat::UNITSTAT_mana,
    static_cast<eD2UnitStat>(229903796),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_maxdamage_percent,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(229903796),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_mindamage_percent,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(229969333),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_magicarrow,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(236457496),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_pierce,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(236391959),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_item_explosivearrow,
    eD2UnitStat::UNITSTAT_vitality,
    static_cast<eD2UnitStat>(236523033),
    eD2UnitStat::UNITSTAT_strength,
    eD2UnitStat::UNITSTAT_toblock,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(231411147),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_fasterblockrate,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(234163701),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_fastergethitrate,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(233573868),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_fastercastrate,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(233967090),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_fasterattackrate,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(233377257),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_fastermovevelocity,
    eD2UnitStat::UNITSTAT_dexterity,
    static_cast<eD2UnitStat>(233770479),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_elemskill,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(231542221),
    eD2UnitStat::UNITSTAT_energy,
    eD2UnitStat::UNITSTAT_item_allskills,
    eD2UnitStat::UNITSTAT_energy,
    static_cast<eD2UnitStat>(231673295),
    eD2UnitStat::UNITSTAT_energy
}; D2_STATIC_GUARD(gnSkillDescLayoutA, "D2Client::UI::SkillDesc::SKILLDESC_BuildStatListDesc::gnSkillDescLayoutA");

    int iVar1;
    int i;
    eD2UnitStat* pLayoutEntry;
    memset(pnStatValues, 0, 0xa8);
    i = 0;
    if (gnSkillStatListDescCount > 0) {
      eD2UnitStat eUnitStat;
      pLayoutEntry = gnSkillDescLayoutA;
      do {
        eUnitStat = *pLayoutEntry;
        if (eUnitStat != eD2UnitStat::UNITSTAT_None && true) {
          switch (eUnitStat) {
            case eD2UnitStat::UNITSTAT_firemindam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x18] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_firemaxdam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x19] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_lightmindam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x12] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_lightmaxdam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x13] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_magicmindam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x24] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_magicmaxdam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x25] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_coldmindam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0xc] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_coldmaxdam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0xd] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_poisonmindam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x1e] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_poisonmaxdam:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x1f] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_poisonlength:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[0x20] = iVar1;
            iVar1 = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_poison_count, 0);
            pnStatValues[0x21] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_mindamage:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            *pnStatValues = iVar1;
            if (!iVar1) {
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eD2UnitStat::UNITSTAT_secondary_mindamage, 0);
              *pnStatValues = iVar1;
            }

            break;
            case eD2UnitStat::UNITSTAT_maxdamage:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[1] = iVar1;
            if (!iVar1) {
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eD2UnitStat::UNITSTAT_secondary_maxdamage, 0);
              pnStatValues[1] = iVar1;
            }

            break;
            case eD2UnitStat::UNITSTAT_item_mindamage_percent:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[6] = iVar1;
            break;
            case eD2UnitStat::UNITSTAT_item_maxdamage_percent:
              iVar1 = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eUnitStat, 0);
            pnStatValues[7] = iVar1;
            break;
          }
        }

        pLayoutEntry += 4;
        i++;
      } while (i < gnSkillStatListDescCount);
    }
    if (*pnStatValues > 0 && pnStatValues[1] > 0) {
      pnStatValues[4] = 1;
    }
    if (pnStatValues[6] > 0 && pnStatValues[7] > 0) {
      pnStatValues[10] = 1;
    }
    if (pnStatValues[0xc] > 0 && pnStatValues[0xd] > 0) {
      pnStatValues[0x10] = 1;
    }
    if (pnStatValues[0x12] > 0 && pnStatValues[0x13] > 0) {
      pnStatValues[0x16] = 1;
    }
    if (pnStatValues[0x18] > 0 && pnStatValues[0x19] > 0) {
      pnStatValues[0x1c] = 1;
    }
    if (pnStatValues[0x1e] > 0 && pnStatValues[0x1f] > 0) {
      pnStatValues[0x22] = 1;
    }
    if (!(pnStatValues[0x24] > 0 && pnStatValues[0x25] > 0)) {
      return;
    }

    pnStatValues[0x28] = 1;
}

// 1.14d mac: 000c519b
static int32_t __stdcall SKILLDESC_CalcStatGroupValue(int32_t nStatValue, D2ItemStatCostTxt * pItemStatCostTxt, D2UnitStrc * pUnit, eD2UnitStat eStat) {
    if (pItemStatCostTxt->op >= 2 && pItemStatCostTxt->op <= 5) {
      eD2UnitStat eBaseStat = (eD2UnitStat)pItemStatCostTxt->opBase;
      D2ItemStatCostTxt* pBaseStatTxt = (int)eBaseStat >= 0 && (int)eBaseStat < D2Common::ITEMS::Items::sgptDataTable->nTxtItemStatCostSize ? D2Common::ITEMS::Items::sgptDataTable->pTxtItemStatCost + eBaseStat : nullptr;
      if (!pBaseStatTxt) {
        return 0;
      }

      nStatValue = (D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(UNIT::Player::GetPlayerUnit_UI(), eBaseStat, 0) >> D2_SHIFT_COUNT(pBaseStatTxt->valshift)) * nStatValue >> D2_SHIFT_COUNT(pItemStatCostTxt->opParam);
    }

    nStatValue >>= D2_SHIFT_COUNT(pItemStatCostTxt->valshift);
    if (eStat == eD2UnitStat::UNITSTAT_item_undeaddamage_percent && pUnit && pUnit->eUnitType == eD2UnitType::UNIT_ITEM && D2Common::ITEMS::Items::ITEMS_IsA(pUnit, eD2ItemTypes::ITEMTYPE_Blunt)) {
      nStatValue += 0x32;
    }

    return nStatValue;
}

BOOL __stdcall SKILLDESC_CalcStatGroupMinMax(D2UnitStrc * pUnit, D2StatListExStrc * pStatList, eD2UnitStat eUnitStat, int32_t nGroupValue, D2ItemStatCostTxt * pItemStatCostTxt, BOOL * pbIsFirstInGroup) {
    if (!pItemStatCostTxt->dgrp) {
      return 0;
    }

    for (int32_t nStatId = D2Common::ITEMS::Items::sgptDataTable->nTxtItemStatCostSize - 1; nStatId >= 0; --nStatId) {
      D2ItemStatCostTxt* pStatCostEntry = D2Common::ITEMS::Items::TXT_ItemStatCost_GetLineInline((eD2UnitStat)nStatId);
      if (!pStatCostEntry) {
        return 0;
      }

      if (pItemStatCostTxt->dgrp == pStatCostEntry->dgrp) {
        *pbIsFirstInGroup = nStatId == eUnitStat;
        const int32_t nStatValue = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, static_cast<eD2UnitStat>(nStatId), 0);
        if (nGroupValue != SKILLDESC_CalcStatGroupValue(nStatValue, pStatCostEntry, pUnit, static_cast<eD2UnitStat>(nStatId))) {
          return 0;
        }
      }
    }

    return 1;
}

// The stack parameter slots are reused for locale-string pointers later in the body (address-taken), so some reads cast them.
static BOOL __stdcall ItemStatCost_DescFunc_DGrpFunc(D2UnitStrc * pUnit, D2StatListExStrc * pStatList, int32_t nStatId, int32_t nStatParam, int32_t nStatValue, uint16_t * wszOutputBuffer) {
    // Static local variables (originally global data)
    static uint16_t gaMonsterBoss_Flags_Lo[4] = { 0x52f3, 0x52f5, 0x52f2, 0x52f4 }; D2_STATIC_GUARD(gaMonsterBoss_Flags_Lo, "D2Client::UI::SkillDesc::ItemStatCost_DescFunc_DGrpFunc::gaMonsterBoss_Flags_Lo");

    uint16_t wStrId;
    int32_t nRepairCostFinal;
    D2MonTypeTxt* pMonTypeLine;
    D2MonStatsTxt* pMonStatsLine;
    uint16_t* wszLocaleText;
    uint32_t nClassFromSkill;
    D2CharStatsTxt* pCharStatsLine;
    D2UnitStrc* pPlayerUnit_lcl;
    int iVar1;
    uint16_t* wszSecondaryStr;
    uint32_t nCharClassIndex;
    uint32_t uVar2;
    uint16_t wszFormatBuffer[256];
    int nRepairCostAlt;
    int nRepairCostBase;
    char szValueBuffer[12];
    uint16_t wszValueFormatted[10];
    int32_t nUnit;
    D2SkillsTxt* pSkillsTxt;
    uint16_t* pStatParam;
    D2CharStatsTxt* pCharStatsTxt;
    uint16_t* pRepairCostFinal;
    uint16_t* pRepairCostFinal2;
    uint16_t* pRepairCostFinal3;
    *wszOutputBuffer = L'\0';
    if (nStatId < 0 || nStatId >= D2Common::ITEMS::Items::sgptDataTable->nTxtItemStatCostSize) {
      return 0;
    }

    D2ItemStatCostTxt* pStatCostLine;
    pStatCostLine = D2Common::ITEMS::Items::sgptDataTable->pTxtItemStatCost + nStatId;
    if (!pStatCostLine) {
      return 0;
    }

    int32_t nGroupValue;
    nGroupValue = SKILLDESC_CalcStatGroupValue(nStatValue, pStatCostLine, pUnit, static_cast<eD2UnitStat>(nStatId));
    nStatValue = 1;
    BOOL nGroupMatchResult;
    nGroupMatchResult = SKILLDESC_CalcStatGroupMinMax(pUnit, pStatList, static_cast<eD2UnitStat>(nStatId), nGroupValue, pStatCostLine, &nStatValue);
    if (nGroupMatchResult && !nStatValue) {
      return 0;
    }

    uint32_t byDescFunc;
    byDescFunc = pStatCostLine->descfunc;
    uint32_t nDescriptionValue;
    nDescriptionValue = (uint32_t)(uint8_t)pStatCostLine->descval;
    uint32_t nSecondaryStringId;
    nSecondaryStringId = (uint32_t)pStatCostLine->descstr2;
    if (nGroupMatchResult) {
      byDescFunc = pStatCostLine->dgrpfunc;
      nDescriptionValue = (uint32_t)(uint8_t)pStatCostLine->dgrpval;
      nSecondaryStringId = (uint32_t)(uint16_t)pStatCostLine->dgrpstr2;
      if (nGroupValue >= 0) {
        wStrId = pStatCostLine->dgrpstrpos;
      } else {
        wStrId = pStatCostLine->dgrpstrneg;
      }
    } else {
      if (nGroupValue >= 0) {
        wStrId = pStatCostLine->descstrpos;
      } else {
        wStrId = pStatCostLine->descstrneg;
      }
    }

    uint16_t* pStatId;
    pStatId = (uint16_t*)D2Lang::StrTable::strtable::GetLocaleString(wStrId);
    Storm::Source::SSTR::SStrPrintf(szValueBuffer, 10, "%i", nGroupValue);
    wszValueFormatted[0] = L'\0';
    wszValueFormatted[1] = L'\0';
    wszValueFormatted[2] = L'\0';
    wszValueFormatted[3] = L'\0';
    wszValueFormatted[4] = L'\0';
    wszValueFormatted[5] = L'\0';
    wszValueFormatted[6] = L'\0';
    wszValueFormatted[7] = L'\0';
    wszValueFormatted[8] = L'\0';
    wszValueFormatted[9] = L'\0';
    D2Lang::UTF8_ConvertToWideChar(wszValueFormatted, szValueBuffer, 9);
    uint16_t* pStatList2;
    pStatList2 = (uint16_t*)D2Lang::StrTable::strtable::GetLocaleString(0xfa1);
    uint16_t* pStatValue;
    pStatValue = (uint16_t*)D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
    uint16_t* wszLocaleStr;
    wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0xfa2);
    switch (byDescFunc) {
      case 1:

      case 6:

      case 0xc:
        Fog::File::CONTAINER_InitializeBuffer(wszFormatBuffer, 2, 0x100, D2Lang::Unicode::UNISYS::STRING_ZeroOneWCHAR);
      wszFormatBuffer[0] = L'\0';
      if (nGroupValue <= 0) {
        no_plus_sign:
        wszFormatBuffer[0] = L'\0';
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszFormatBuffer, wszValueFormatted);
      } else if (byDescFunc != 0xc || nGroupValue > 1) {
        goto prefix_plus_sign;
      }

      goto layout_by_descval;
      case 2:

      case 7:
        goto percent_by_descval;
      case 4:

      case 8:
        if (nDescriptionValue == 1) {
          signed_percent_then_text:
          if (nGroupValue < 0) {
            *wszOutputBuffer = L'\0';
          } else {
            D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszLocaleStr);
          }
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatList2);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
          wszSecondaryStr = pStatId;
        } else {
          if (nDescriptionValue != 2) {
            goto text_only;
          }

          D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
          if (nGroupValue >= 0) {
            D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
          }

          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
          wszSecondaryStr = pStatList2;
        }
      break;
      case 0x14:

      case 0x15:
        nGroupValue = -nGroupValue;
      Storm::Source::SSTR::SStrPrintf(szValueBuffer, 10, "%i", nGroupValue);
      D2Lang::UTF8_ConvertToWideChar(wszValueFormatted, szValueBuffer, 9);
      if (nDescriptionValue == 1) {
        goto signed_percent_then_text;
      }
      if (nDescriptionValue != 2) {
        goto text_only;
      }

      D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
      if (nGroupValue >= 0) {
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
      }

      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
      wszSecondaryStr = pStatList2;
      break;
      case 3:

      case 9:
        if (nDescriptionValue != 1) {
          if (nDescriptionValue == 2) {
            D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
            D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
            wszSecondaryStr = wszValueFormatted;
            break;
          }

          goto text_only;
        }
      wszLocaleStr = wszValueFormatted;
      goto value_then_text;
      case 5:

      case 10:
        Storm::Source::SSTR::SStrPrintf(szValueBuffer, 10, "%i", nGroupValue * 100 / 128);
      D2Lang::UTF8_ConvertToWideChar(wszValueFormatted, szValueBuffer, 9);
      percent_by_descval:
      if (nDescriptionValue == 1) {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszValueFormatted);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatList2);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        wszSecondaryStr = pStatId;
      } else {
        if (nDescriptionValue != 2) {
          text_only:
          D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
          goto append_descstr2;
        }

        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
        wszSecondaryStr = pStatList2;
      }
      break;
      case 0xb:
        if (nGroupValue <= 0) {
          wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0x52f9);
          D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x80, wszOutputBuffer, wszLocaleStr, 0x19);
        } else {
          iVar1 = (int)(0x9c4 / nGroupValue);
          if (iVar1 <= 0x1e) {
            wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0x52f9);
            D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x80, wszOutputBuffer, wszLocaleStr, 1);
          } else {
            wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0x52fa);
            D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x80, wszOutputBuffer, wszLocaleStr, 1, (iVar1 + 0xc) / 0x19);
          }
        }
      goto append_descstr2;
      case 0xd:
        Fog::File::CONTAINER_InitializeBuffer(wszFormatBuffer, 2, 0x100, D2Lang::Unicode::UNISYS::STRING_ZeroOneWCHAR);
      wszFormatBuffer[0] = L'\0';
      if (nGroupValue > 0) {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszFormatBuffer, wszLocaleStr);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszFormatBuffer, wszValueFormatted);
      } else {
        if (nGroupValue >= 0) {
          return 0;
        }

        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszFormatBuffer, wszValueFormatted);
      }

      pCharStatsLine = D2Common::DATATBLS::DataTbls::INV_GetCharStatsTxtLine(nStatParam);
      if (!pCharStatsLine) {
        return 0;
      }

      wszSecondaryStr = D2Lang::StrTable::strtable::GetLocaleString(pCharStatsLine->StrAllSkills);
      if (nDescriptionValue == 1) {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszFormatBuffer);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
      } else {
        if (nDescriptionValue != 2) {
          goto append_descstr2;
        }

        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszSecondaryStr);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        wszSecondaryStr = wszFormatBuffer;
      }

      break;
      case 0xe:
        nCharClassIndex = nStatParam & 7;
      pCharStatsTxt = D2Common::DATATBLS::DataTbls::INV_GetCharStatsTxtLine(nStatParam >> 3);
      if (!pCharStatsTxt) {
        return 0;
      }
      if (nCharClassIndex > 2) {
        return 0;
      }

      D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszOutputBuffer, D2Lang::StrTable::strtable::GetLocaleString(*(uint16_t*)(pCharStatsTxt->basewclass + (nCharClassIndex * 2 + 8))), nGroupValue);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
      wszSecondaryStr = D2Lang::StrTable::strtable::GetLocaleString(pCharStatsTxt->StrClassOnly);
      break;
      case 0xf:
        iVar1 = nStatParam >> D2_SHIFT_COUNT(D2Common::ITEMS::Items::sgptDataTable->nChargedSkillLevelBits);
      nStatParam = D2Common::ITEMS::Items::sgptDataTable->dwChargedSkillLevelMask & nStatParam;
      if (iVar1 <= 0) {
        return 0;
      }
      if (iVar1 >= D2Common::ITEMS::Items::sgptDataTable->nTxtSkillsCount) {
        return 0;
      }

      wStrId = SKILLDESC_GetStatNameString(iVar1, 0);
      wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(wStrId);
      /* The 0 fills the argument slot UNICODE_FormatWideString consumes for the %% in
                         the descstr: the formatter advances one argument per conversion, %% included.
                         1.14d pushes seven dwords here (ADD ESP,0x1c). */ uVar2 = 0;
      nRepairCostFinal = nStatParam;
      D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszOutputBuffer, D2Lang::StrTable::strtable::GetLocaleString(pStatCostLine->descstrpos), nGroupValue, uVar2, nRepairCostFinal, wszLocaleStr);
      goto append_descstr2;
      case 0x10:
        wStrId = SKILLDESC_GetStatNameString(nStatParam, 0);
      wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(wStrId);
      if (!wszLocaleStr) {
        return 0;
      }

      D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszOutputBuffer, pStatId, nGroupValue, wszLocaleStr);
      goto append_descstr2;
      case 0x11:

      case 0x12:
        Fog::File::CONTAINER_InitializeBuffer(wszFormatBuffer, 2, 0x100, D2Lang::Unicode::UNISYS::STRING_ZeroOneWCHAR);
      wszFormatBuffer[0] = L'\0';
      nStatParam = 0;
      nUnit = 0x0;
      if (GAME::Game::sgpDrlgAct) {
        nStatParam = D2Common::Environment::DRLGENV_GetPeriodOfDayFromAct(GAME::Game::sgpDrlgAct, (int32_t*)&nUnit);
      }

      nRepairCostFinal = D2Common::ITEMS::ItemMods::ITEMMODS_GetByTimeAdjustment(nGroupValue, nStatParam, nUnit, (uint32_t*)&nStatParam, &nRepairCostBase, &nRepairCostAlt);
      if (!GAME::Game::sgpDrlgAct) {
        nRepairCostFinal = nRepairCostBase;
      }

      nStatParam = nStatParam <= 0 ? 0 : nStatParam;
      if (nStatParam >= 3) {
        nStatParam = 3;
      }

      wszLocaleText = D2Lang::StrTable::strtable::GetLocaleString(gaMonsterBoss_Flags_Lo[nStatParam]);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleText);
      wszLocaleText = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleText);
      Storm::Source::SSTR::SStrPrintf(szValueBuffer, 10, "%i", nRepairCostFinal);
      D2Lang::UTF8_ConvertToWideChar(wszValueFormatted, szValueBuffer, 9);
      if (nRepairCostFinal >= 0) {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszFormatBuffer, wszLocaleStr);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszFormatBuffer, wszValueFormatted);
      } else {
        if (nGroupValue < 0) {
          D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszFormatBuffer, wszValueFormatted);
        }
      }
      if (byDescFunc == 0x12) {
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszFormatBuffer, pStatList2);
      }
      if (nDescriptionValue == 1) {
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszFormatBuffer);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        wszSecondaryStr = pStatId;
      } else {
        if (nDescriptionValue != 2) {
          goto append_descstr2;
        }

        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatId);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        wszSecondaryStr = wszFormatBuffer;
      }

      break;
      case 0x13:
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszOutputBuffer, pStatId, nGroupValue);
      goto append_descstr2;
      case 0x16:
        if (nDescriptionValue == 1) {
          if (nGroupValue >= 0) {
            D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszLocaleStr);
          } else {
            *wszOutputBuffer = L'\0';
          }

          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatList2);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatId);
        } else if (nDescriptionValue == 2) {
          D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
          if (nGroupValue >= 0) {
            D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
          }

          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatList2);
        } else {
          D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
        }
      pMonTypeLine = GetMonTypeLine(nStatParam);
      if (!pMonTypeLine) {
        goto append_descstr2;
      }

      wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9d);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
      wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
      wszSecondaryStr = D2Lang::StrTable::strtable::GetLocaleString(pMonTypeLine->strplur);
      break;
      case 0x17:
        pMonStatsLine = D2Common::DATATBLS::MonsterTbls::TXT_MonStats_GetLine(nStatParam);
      if (!pMonStatsLine) {
        return 0;
      }
      if (nDescriptionValue == 1) {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszValueFormatted);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatList2);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatId);
      } else if (nDescriptionValue == 2) {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatList2);
      } else {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
      }

      wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
      wszSecondaryStr = D2Lang::StrTable::strtable::GetLocaleString(pMonStatsLine->NameStr);
      break;
      case 0x18:
        nCharClassIndex = D2Common::ITEMS::Items::sgptDataTable->dwChargedSkillLevelMask & nStatParam;
      wStrId = SKILLDESC_GetStatNameString(nStatParam >> D2_SHIFT_COUNT(D2Common::ITEMS::Items::sgptDataTable->nChargedSkillLevelBits), 0);
      pStatParam = (uint16_t*)D2Lang::StrTable::strtable::GetLocaleString(wStrId);
      if (!pStatParam) {
        goto append_descstr2;
      }

      Fog::File::CONTAINER_InitializeBuffer(wszFormatBuffer, 2, 0x100, D2Lang::Unicode::UNISYS::STRING_ZeroOneWCHAR);
      wszFormatBuffer[0] = L'\0';
      wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0x5301);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
      Storm::Source::SSTR::SStrPrintf(szValueBuffer, 10, "%i", nCharClassIndex);
      D2Lang::UTF8_ConvertToWideChar(wszValueFormatted, szValueBuffer, 9);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
      pRepairCostFinal3 = pStatValue;
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatParam);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pRepairCostFinal3);
      D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x80, wszFormatBuffer, pStatId, nGroupValue & 0xff, nGroupValue >> 8);
      wszSecondaryStr = wszFormatBuffer;
      break;
      case 0x19:

      case 0x1a:
        Fog::File::CONTAINER_InitializeBuffer(wszFormatBuffer, 2, 0x100, D2Lang::Unicode::UNISYS::STRING_ZeroOneWCHAR);
      if (-nGroupValue <= 0) {
        goto no_plus_sign;
      }

      prefix_plus_sign:
      wszFormatBuffer[0] = L'\0';
      D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszFormatBuffer, wszLocaleStr);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszFormatBuffer, wszValueFormatted);
      layout_by_descval:
      if (nDescriptionValue == 1) {
        wszLocaleStr = wszFormatBuffer;
        value_then_text:
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszLocaleStr);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        wszSecondaryStr = pStatId;
      } else {
        if (nDescriptionValue != 2) {
          goto append_descstr2;
        }

        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, pStatId);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        wszSecondaryStr = wszFormatBuffer;
      }
      break;
      case 0x1b:
        pUnit = (D2UnitStrc*)D2Lang::StrTable::strtable::GetLocaleString(0xfa3);
      if (!pUnit || !nGroupValue) {
        goto append_descstr2;
      }

      wStrId = SKILLDESC_GetStatNameString(nStatParam, 0);
      wszLocaleText = D2Lang::StrTable::strtable::GetLocaleString(wStrId);
      if (!wszLocaleText) {
        goto append_descstr2;
      }
      if (nGroupValue > 0) {
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
      } else {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszValueFormatted);
      }

      pRepairCostFinal2 = pStatValue;
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, (uint16_t*)pUnit);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pRepairCostFinal2);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleText);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pRepairCostFinal2);
      nStatId = 7;
      nClassFromSkill = D2Common::Skills::SKILLS_GetCharClassFromSkillId_Validated(nStatParam, &nStatId);
      if (!nClassFromSkill || (uint32_t)nStatId > 6 || (pCharStatsLine = D2Common::DATATBLS::DataTbls::INV_GetCharStatsTxtLine(nStatId) , !pCharStatsLine)) {
        goto append_descstr2;
      }

      wszSecondaryStr = D2Lang::StrTable::strtable::GetLocaleString(pCharStatsLine->StrClassOnly);
      break;
      case 0x1c:
        if (!nGroupValue || (pSkillsTxt = D2Common::Skills::TXT_Skills_GetLine(static_cast<eD2Skills>(nStatParam)) , !pSkillsTxt)) {
          goto append_descstr2;
        }
      if (!pUnit || (pPlayerUnit_lcl = pUnit , pUnit->eUnitType != eD2UnitType::UNIT_PLAYER)) {
        pPlayerUnit_lcl = UNIT::Player::GetPlayerUnit_UI();
      }
      if (!pPlayerUnit_lcl) {
        iVar1 = -1;
      } else {
        iVar1 = pPlayerUnit_lcl->nClassId;
      }
      if (pSkillsTxt->charclass == iVar1 && nGroupValue > 3) {
        nGroupValue = 3;
      }

      pStatId = (uint16_t*)D2Lang::StrTable::strtable::GetLocaleString(0xfa3);
      if (!pStatId) {
        goto append_descstr2;
      }

      wStrId = SKILLDESC_GetStatNameString(nStatParam, 0);
      wszSecondaryStr = D2Lang::StrTable::strtable::GetLocaleString(wStrId);
      if (!wszSecondaryStr) {
        goto append_descstr2;
      }

      Storm::Source::SSTR::SStrPrintf(szValueBuffer, 10, "%i", nGroupValue);
      D2Lang::UTF8_ConvertToWideChar(wszValueFormatted, szValueBuffer, 9);
      if (nGroupValue > 0) {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszLocaleStr);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszValueFormatted);
      } else {
        D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszOutputBuffer, wszValueFormatted);
      }

      pRepairCostFinal = pStatValue;
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatId);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pRepairCostFinal);
      break;
      default:
        return 0;
    }

    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszSecondaryStr);
    append_descstr2:
    if (5 < byDescFunc && (byDescFunc < 0xb || byDescFunc == 0x15)) {
      wStrId = (uint16_t)nSecondaryStringId;
      if (wStrId != 0x1506) {
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
        wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(wStrId);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
        return 1;
      }

      wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b53);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, pStatValue);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
    }
    return 1;
}

static int32_t __stdcall Unreferenced_004e5a10(int32_t nIndex) {
    if ((uint32_t)nIndex >= 0x40) {
      return 0;
    }

    return gnPopCountBitTable[nIndex];
}

static int __stdcall SKILLDESC_BuildStatDescription(eD2UnitStat eUnitStat, uint16_t * wszOutputBuffer, int * apnStatValues) {
    uint16_t* wszFmtTemplate;
    uint16_t* wszSpaceSepStr;
    uint16_t* wszPlus;
    uint16_t wszTooltipLine[256];
    uint16_t wszTempValue[10];
    char szValueBuffer[12];
    int pMaxDamage;
    int pSecondStatValue;
    int pStatDescResult = 0;
    memset(wszTooltipLine, 0, 0x200);
    switch (eUnitStat) {
      case eD2UnitStat::UNITSTAT_firemaxdam:
        return apnStatValues[0x1c];
      case eD2UnitStat::UNITSTAT_coldmaxdam:
        return apnStatValues[0x10];
      case eD2UnitStat::UNITSTAT_lightmaxdam:
        return apnStatValues[0x16];
      case eD2UnitStat::UNITSTAT_magicmaxdam:
        return apnStatValues[0x28];
      case eD2UnitStat::UNITSTAT_poisonmaxdam:

      case eD2UnitStat::UNITSTAT_poisonlength:
        return apnStatValues[0x22];
      case eD2UnitStat::UNITSTAT_item_maxdamage_percent:
        return apnStatValues[10];
      case eD2UnitStat::UNITSTAT_firemindam:
        if (!apnStatValues[0x1c]) {
          return 0;
        }
      pStatDescResult = apnStatValues[0x18];
      pSecondStatValue = apnStatValues[0x19];
      if (!(pStatDescResult < pSecondStatValue)) {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe1c);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate);
      } else {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe1d);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate, pStatDescResult, pSecondStatValue);
      }

      break;
      case eD2UnitStat::UNITSTAT_coldmindam:
        if (!apnStatValues[0x10]) {
          return 0;
        }
      pStatDescResult = apnStatValues[0xc];
      pSecondStatValue = apnStatValues[0xd];
      if (!(pStatDescResult < pSecondStatValue)) {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe1e);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate);
      } else {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe1f);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate, pStatDescResult, pSecondStatValue);
      }

      break;
      case eD2UnitStat::UNITSTAT_lightmindam:
        if (!apnStatValues[0x16]) {
          return 0;
        }
      pStatDescResult = apnStatValues[0x12];
      pSecondStatValue = apnStatValues[0x13];
      if (!(pStatDescResult < pSecondStatValue)) {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe20);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate);
      } else {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe21);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate, pStatDescResult, pSecondStatValue);
      }

      break;
      case eD2UnitStat::UNITSTAT_magicmindam:
        if (!apnStatValues[0x28]) {
          return 0;
        }
      pStatDescResult = apnStatValues[0x24];
      pSecondStatValue = apnStatValues[0x25];
      if (!(pStatDescResult < pSecondStatValue)) {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe22);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate);
      } else {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe23);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate, pStatDescResult, pSecondStatValue);
      }

      break;
      case eD2UnitStat::UNITSTAT_poisonmindam:
        if (!apnStatValues[0x22]) {
          return 0;
        }
      if (apnStatValues[0x21] <= 0) {
        apnStatValues[0x21] = 1;
      }

      pSecondStatValue = apnStatValues[0x20] / apnStatValues[0x21];
      apnStatValues[0x20] = pSecondStatValue;
      pStatDescResult = pSecondStatValue / 0x19;
      pMaxDamage = apnStatValues[0x1f] * pSecondStatValue + 0x80 >> 8;
      pSecondStatValue = apnStatValues[0x1e] * pSecondStatValue + 0x80 >> 8;
      apnStatValues[0x1e] = pSecondStatValue;
      apnStatValues[0x1f] = pMaxDamage;
      if (!(pSecondStatValue < pMaxDamage)) {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe24);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate);
      } else {
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xe25);
        D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, wszFmtTemplate, pSecondStatValue, pMaxDamage, pStatDescResult);
      }

      break;
      case eD2UnitStat::UNITSTAT_secondary_maxdamage:
        if (apnStatValues[5]) {
          return 1;
        }
      return apnStatValues[4];
      case eD2UnitStat::UNITSTAT_mindamage:

      case eD2UnitStat::UNITSTAT_maxdamage:

      case eD2UnitStat::UNITSTAT_secondary_mindamage:
        if (!apnStatValues[5]) {
          if (!apnStatValues[4]) {
            return 0;
          }

          pStatDescResult = *apnStatValues;
          pSecondStatValue = apnStatValues[1];
          if (pStatDescResult >= pSecondStatValue) {
            apnStatValues[5] = 0;
            apnStatValues[4] = 0;
            return 0;
          }

          apnStatValues[5] = 1;
          D2Lang::Unicode::UNISYS::UNICODE_FormatWideString(0x100, wszTooltipLine, D2Lang::StrTable::strtable::GetLocaleString(0xe27), pStatDescResult, pSecondStatValue);
        }
      break;
      case eD2UnitStat::UNITSTAT_item_mindamage_percent:
        wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0xfa1);
      wszSpaceSepStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
      wszPlus = D2Lang::StrTable::strtable::GetLocaleString(0xfa2);
      Fog::File::CONTAINER_InitializeBuffer(wszTempValue, 2, 10, D2Lang::Unicode::UNISYS::STRING_ZeroOneWCHAR);
      Storm::Source::SSTR::SStrPrintf(szValueBuffer, 10, "%i", apnStatValues[6]);
      D2Lang::UTF8_ConvertToWideChar(wszTempValue, szValueBuffer, 9);
      if (!apnStatValues[10]) {
        return 0;
      }

      D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszTooltipLine, wszPlus);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszTempValue);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszFmtTemplate);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszSpaceSepStr);
      wszFmtTemplate = D2Lang::StrTable::strtable::GetLocaleString(0x2727);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszFmtTemplate);
      break;
      default:
        return pStatDescResult;
    }

    pStatDescResult = 1;
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszTooltipLine);
    return pStatDescResult;
}

static void __stdcall SKILLDESC_BuildChargeSkillDesc(D2UnitStrc * pUnit, uint16_t * wszOutputBuffer, D2SkillChargeDescStrc * pnStatData) {
    // Static local variables (originally global data)
    static uint32_t gnSkillChargeDescCount = 0x6; D2_STATIC_GUARD(gnSkillChargeDescCount, "D2Client::UI::SkillDesc::SKILLDESC_BuildChargeSkillDesc::gnSkillChargeDescCount");

    int nStatValue;
    uint16_t wDescStrId;
    int nInitCount;
    uint16_t* pInitDst;
    uint16_t wszTooltipLine[128];
    uint16_t wszValueFormatted[128];
    uint16_t wszValueStr[10];
    uint32_t nChargeSkillIndex;
    uint16_t* wszSkillName;
    int nFileIndex;
    for (nInitCount = 0; nInitCount < 0x80; nInitCount++) {
      wszTooltipLine[nInitCount] = L'\0';
    }

    for (nInitCount = 0; nInitCount < 0x80; nInitCount++) {
      wszValueFormatted[nInitCount] = L'\0';
    }

    uint16_t* wszNewline = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
    uint16_t* wszText2 = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
    uint16_t* wszPlus = D2Lang::StrTable::strtable::GetLocaleString(0xfa2);
    nInitCount = D2Common::ITEMS::Items::ITEM_GetItemData_nFileIndex(pUnit);
    for (nChargeSkillIndex = 0; nChargeSkillIndex < gnSkillChargeDescCount; nChargeSkillIndex++) {
      char szValueBuffer[12];
      if (pnStatData[nChargeSkillIndex].nFileIndex == nInitCount) {
        wszTooltipLine[0] = L'\0';
        wszValueFormatted[0] = L'\0';
        nStatValue = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_value, 0);
        nFileIndex = pnStatData[nChargeSkillIndex].nFileIndex;
        if (nFileIndex == 8 || nFileIndex == 9) {
          nStatValue >>= 8;
        }
        if (nFileIndex == 6 || nFileIndex == 7) {
          nStatValue >>= 8;
        }
        if (nFileIndex == 10 || nFileIndex == 0xb) {
          nStatValue >>= 8;
        }

        wszSkillName = 0;
        if (nStatValue > 0) {
          wDescStrId = pnStatData[nChargeSkillIndex].wDescStrPos;
          wszSkillName = D2Lang::StrTable::strtable::GetLocaleString(wDescStrId);
        } else {
          if (nStatValue < 0) {
            wDescStrId = pnStatData[nChargeSkillIndex].wDescStrNeg;
            wszSkillName = D2Lang::StrTable::strtable::GetLocaleString(wDescStrId);
          }
        }
        if (nStatValue) {
          wszValueStr[0] = L'\0';
          wszValueStr[1] = 0;
          wszValueStr[2] = 0;
          wszValueStr[3] = 0;
          wszValueStr[4] = 0;
          wszValueStr[5] = 0;
          wszValueStr[6] = 0;
          wszValueStr[7] = 0;
          wszValueStr[8] = 0;
          wszValueStr[9] = 0;
          Storm::Source::SSTR::SStrPrintf(szValueBuffer, 10, "%i", nStatValue);
          D2Lang::UTF8_ConvertToWideChar(wszValueStr, szValueBuffer, 9);
          switch (pnStatData[nChargeSkillIndex].nDescFunc) {
            default:
              {
                Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x141);
                exit(-1);
              }
            case 1:
              {
                if (nStatValue > 0) {
                  D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszValueFormatted, wszPlus);
                  D2Lang::Unicode::UNISYS::AppendToBuffer(wszValueFormatted, wszValueStr);
                } else {
                  D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszValueFormatted, wszValueStr);
                }
                if (((int*)((char*)&gaSkillChargeDescTable + 12))[nChargeSkillIndex * 4] != 2) {
                  Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x13d);
                  exit(-1);
                }

                D2Lang::Unicode::UNISYS::STRING_CopyWideString(wszTooltipLine, wszSkillName);
                D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszText2);
                D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszValueFormatted);
                D2Lang::Unicode::UNISYS::AppendToBuffer(wszTooltipLine, wszNewline);
                D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszTooltipLine);
                break;
              }
          }
        }
      }
    }
}

// 1.14d mac: 000c28e9
void __fastcall SKILLDESC_BuildStatBuffDesc(D2UnitStrc * pUnit, uint16_t * wszOutputBuffer, int32_t nMaxBufferSize, int32_t bIncludeUndeadDamage, eD2States eState, eD2States eState2, uint32_t eStatListFlags, int32_t bAppendNewline) {
    D2PoolManagerStrc* pMemory;
    D2UnitStrc* pCarriedItem;
    uint32_t bIsBlunt;
    int32_t nResult;
    int pStatDescResult;
    BOOL BVar1;
    D2ItemsTxt* pItemsTxtLine;
    uint16_t* wszLocaleStr;
    int nStatBonusCount;
    eD2UnitType eUnitType;
    int32_t nStatId;
    uint16_t* pInitDst;
    int aStatBonusEntries[1022];
    uint16_t wszTempBuffer[128];
    int anStatValues[42];
    uint16_t wszDescLine[128];
    D2StatListStrc* pStatListLocal;
    eD2UnitStat eUnitStat;
    uint16_t wStatLayer;
    for (nStatBonusCount = 0; nStatBonusCount < 0x80; nStatBonusCount++) {
      wszDescLine[nStatBonusCount] = L'\0';
    }

    for (nStatBonusCount = 0; nStatBonusCount < 0x80; nStatBonusCount++) {
      wszTempBuffer[nStatBonusCount] = L'\0';
    }

    eD2ItemTypes eItemType;
    eItemType = D2Common::ITEMS::Items::ITEM_GetItemData_wType(pUnit);
    if (eItemType == eD2ItemTypes::ITEMTYPE_Elixir) {
      SKILLDESC_BuildChargeSkillDesc(pUnit, wszOutputBuffer, gaSkillChargeDescTable);
      return;
    }

    D2StatListExStrc* pStatListEx;
    pStatListEx = D2Common::Stats::StatsEx::GetStatList(pUnit, eState, eStatListFlags);
    if (!pStatListEx) {
      return;
    }
    if (!pUnit) {
      nStatBonusCount = -1;
      eUnitType = eD2UnitType::UNIT_COUNT;
      pMemory = 0;
    } else {
      nStatBonusCount = pUnit->nUnitGUID;
      eUnitType = pUnit->eUnitType;
      pMemory = pUnit->pMemory;
    }

    D2StatListExStrc* pStatListNew;
    pStatListNew = (D2StatListExStrc*)D2Common::Stats::StatsEx::AllocStatList(pMemory, 0, 0, eUnitType, nStatBonusCount);
    D2Common::Stats::StatsEx::STATLIST_MergeBaseStats(pStatListNew, pStatListEx);
    if (eState2 != eD2States::STATE_none) {
      pStatListEx = D2Common::Stats::StatsEx::GetStatList(pUnit, eState2, eStatListFlags);
      if (pStatListEx) {
        D2Common::Stats::StatsEx::STATLIST_MergeBaseStats(pStatListNew, pStatListEx);
      }
    }
    if (pUnit && pUnit->eUnitType == eD2UnitType::UNIT_ITEM && pUnit->pInventory) {
      D2UnitStrc* pInvItem;
      pInvItem = D2Common::INVENTORY::Inventory::INVENTORY_GetFirstItem(pUnit->pInventory);
      while (true) {
        if (!pInvItem) {
          break;
        }

        pCarriedItem = D2Common::INVENTORY::Inventory::GetCarriedItem(pInvItem);
        if (!pCarriedItem) {
          break;
        }

        pInvItem = D2Common::INVENTORY::Inventory::INVENTORY_GetNextItem(pInvItem);
        pStatListEx = D2Common::Stats::StatsEx::GetStatList(pCarriedItem, eState, eStatListFlags);
        if (pStatListEx) {
          D2Common::Stats::StatsEx::STATLIST_MergeBaseStats(pStatListNew, pStatListEx);
        }
      }
    }

    uint16_t* wszNewline;
    wszNewline = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
    uint16_t* wszText2;
    wszText2 = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
    uint16_t* wszSpace;
    wszSpace = D2Lang::StrTable::strtable::GetLocaleString(0xf0c);
    if (bIncludeUndeadDamage) {
      bIsBlunt = D2Common::ITEMS::Items::ITEMS_IsA(pUnit, eD2ItemTypes::ITEMTYPE_Blunt);
      if (bIsBlunt) {
        nResult = D2Common::Stats::StatsEx::STATLIST_UnitGetStatValueUnchecked(pUnit, eD2UnitStat::UNITSTAT_item_undeaddamage_percent, 0);
        if (!nResult) {
          DamageToUndeadText(pUnit, (short*)wszTempBuffer, 0x80);
          D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszTempBuffer);
        }
      }
    }

    SKILLDESC_BuildStatListDesc(pUnit, pStatListNew, anStatValues);
    bool bHasLine;
    bHasLine = false;
    eState2 = eD2States::STATE_none;
    D2DataTableTxtStrc* pDataTable;
    pDataTable = D2Common::ITEMS::Items::sgptDataTable;
    if (D2Common::ITEMS::Items::sgptDataTable->nItemStatCostDescPrioritySize > 0) {
      do {
        nStatId = (int32_t)pDataTable->pItemStatCostDescPriority[static_cast<uint32_t>(eState2)];
        if (nStatId >= 0 && nStatId < pDataTable->nTxtItemStatCostSize) {
          nResult = D2Common::Stats::StatsEx::STATSEX_CopyStatPairsFromStatList(pStatListNew, nStatId, (D2StatStrc*)aStatBonusEntries, 0x1ff);
          eState = eD2States::STATE_none;
          pDataTable = D2Common::ITEMS::Items::sgptDataTable;
          if (nResult > 0) {
            do {
              nStatBonusCount = aStatBonusEntries[eState * 2 + 1];
              wStatLayer = *(uint16_t*)(aStatBonusEntries + eState * 2);
              if (nStatBonusCount) {
                pStatDescResult = SKILLDESC_BuildStatDescription(static_cast<eD2UnitStat>(nStatId), wszOutputBuffer, anStatValues);
                if (!pStatDescResult) {
                  BVar1 = ItemStatCost_DescFunc_DGrpFunc(pUnit, pStatListNew, nStatId, (uint32_t)wStatLayer, nStatBonusCount, wszDescLine);
                  if (BVar1) {
                    switch (nStatId) {
                      case 0x17:
                        {
                          eUnitStat = eD2UnitStat::UNITSTAT_mindamage;
                          skip_if_base_damage:
                          nStatBonusCount = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatListNew, eUnitStat, 0);
                          if (nStatBonusCount) {
                            goto next_stat_entry;
                          }

                          break;
                        }
                      case 0x18:
                        {
                          eUnitStat = eD2UnitStat::UNITSTAT_maxdamage;
                          goto skip_if_base_damage;
                        }
                    }

                    if (bAppendNewline) {
                      D2Lang::Unicode::UNISYS::AppendToBuffer(wszDescLine, wszNewline);
                    }
                    if (bHasLine && !bAppendNewline) {
                      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszSpace);
                      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszText2);
                    }

                    bHasLine = true;
                    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszDescLine);
                  }
                }
              }

              next_stat_entry:
              eState += eD2States::STATE_freeze;
              pDataTable = D2Common::ITEMS::Items::sgptDataTable;
            } while ((int)eState < nResult);
          }
        }

        eState2 += eD2States::STATE_freeze;
      } while ((int)eState2 < pDataTable->nItemStatCostDescPrioritySize);
    }
    if (pUnit && pUnit->eUnitType == eD2UnitType::UNIT_ITEM) {
      pItemsTxtLine = D2Common::DATATBLS::ItemTbls::TXT_Items_GetLine(pUnit->nClassId);
      if (pItemsTxtLine->bNoDurability == '\0' && pItemsTxtLine->bDurability != '\0') {
        nStatBonusCount = D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_item_indesctructible, 0);
        if (nStatBonusCount <= 0) {
          nResult = D2Common::Stats::StatsEx::STATLIST_GetMaxDurabilityFromUnit(pUnit);
          if (!nResult) {
            wszLocaleStr = D2Lang::StrTable::strtable::GetLocaleString(0x52f8);
            if (bHasLine && !bAppendNewline) {
              D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszSpace);
              D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszText2);
            }

            D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszLocaleStr);
            if (bAppendNewline) {
              D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszNewline);
            }
          }
        }
      }
    }

    D2Common::Stats::StatsEx::FreeStatList((D2StatListStrc*)pStatListNew);
}

// 1.14d mac: 000c210d
void __fastcall SKILLDESC_AppendStatBuffText(D2UnitStrc * pUnit, uint16_t * wszOutputBuffer, int32_t nMaxBufferSize, int32_t bAppendNewline, uint16_t * wszPrefixText) {
    uint16_t wszStatBuffer[1024];
    for (size_t i = 0; i < _countof(wszStatBuffer); ++i) {
      wszStatBuffer[i] = 0;
    }

    wszStatBuffer[0] = 0;
    SKILLDESC_BuildStatBuffDesc(pUnit, wszStatBuffer, _countof(wszStatBuffer), 1, eD2States::STATE_none, eD2States::STATE_runeword, 0x40, bAppendNewline);
    if (!wszPrefixText) {
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszStatBuffer);
      return;
    }

    const int32_t nStatBufferLen = D2Lang::Unicode::UNISYS::STRING_GetWideStringLength(wszStatBuffer);
    if (!nStatBufferLen) {
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszStatBuffer);
      return;
    }

    int32_t nLineBreak = nStatBufferLen - 2;
    while (nLineBreak > 0) {
      if (wszStatBuffer[nLineBreak] == L'\n') {
        break;
      }
      --nLineBreak;
    }

    if (nLineBreak <= 0) {
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszPrefixText);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszStatBuffer);
      return;
    }

    uint16_t* wszNewline = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
    uint16_t* wszComma = D2Lang::StrTable::strtable::GetLocaleString(0xf0c);
    wszStatBuffer[nLineBreak] = 0;
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszStatBuffer);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszNewline);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszPrefixText);
    if (wszStatBuffer[nStatBufferLen - 1] == L'\n') {
      wszStatBuffer[nStatBufferLen - 1] = 0;
    }
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, &wszStatBuffer[nLineBreak + 1]);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszComma);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszOutputBuffer, wszNewline);
}

// 1.14d mac: 000c4f44
void __fastcall SKILLDESC_AppendItemBuffText(D2UnitStrc * pUnit, D2UnitStrc * pItem, uint16_t * wszOutputBuffer, int32_t nMaxBufferSize) {
    uint32_t nEquippedSetMask;
    int32_t iVar1;
    int nSetStateIndex;
    if (!(pItem && pItem->eUnitType == eD2UnitType::UNIT_ITEM)) {
      return;
    }

    int nItemQuality = D2Common::ITEMS::Items::GetItemQuality(pItem);
    if (nItemQuality != 5) {
      return;
    }

    D2SetItemsTxt* pSetItemsTxt = D2Common::ITEMS::Items::GetSetItemsLine(pItem);
    if (!pSetItemsTxt) {
      return;
    }

    switch (pSetItemsTxt->addFunc) {
      case 1:
        {
          nEquippedSetMask = D2Common::ITEMS::Items::ITEMS_GetEquippedSetItemsMask(pUnit, pItem, 0);
          iVar1 = D2Common::ITEMS::Items::ITEM_GetTxtSetItems_setIndex(pItem);
          nItemQuality = 0;
          do {
            nSetStateIndex = nItemQuality * 4;
            if (nItemQuality != iVar1) {
              if (nItemQuality > iVar1) {
                nSetStateIndex += -4;
              }
              if (nEquippedSetMask & 1 << D2_SHIFT_COUNT(nItemQuality)) {
                SKILLDESC_BuildStatBuffDesc(pItem, wszOutputBuffer, nMaxBufferSize, 0, *(eD2States*)((char*)gaeSetBonusStates + nSetStateIndex), eD2States::STATE_none, 0, 1);
              }
            }

            nItemQuality++;
          } while (nItemQuality < 6);

          break;
        }
      case 2:
        {
          nEquippedSetMask = D2Common::ITEMS::Items::ITEMS_GetEquippedSetItemsMask(pUnit, pItem, 1);
          if (nEquippedSetMask >= 0x40) {
            nItemQuality = 0;
          } else {
            nItemQuality = gnPopCountBitTable[nEquippedSetMask];
          }

          nSetStateIndex = 0;
          if (nItemQuality - 1 > 0) {
            do {
              SKILLDESC_BuildStatBuffDesc(pItem, wszOutputBuffer, nMaxBufferSize, 0, gaeSetBonusStates[nSetStateIndex], eD2States::STATE_none, 0, 1);
              nSetStateIndex++;
            } while (nSetStateIndex < nItemQuality - 1);

            return;
          }

          break;
        }
    }
}

// 1.14d mac: 000c50a9
void __fastcall SKILLDESC_AppendSetBonusTextByStateValue(D2UnitStrc * pUnit, D2UnitStrc * pUnit2, uint16_t * wszOutputBuffer, int32_t nMaxBufferSize) {
    int nSetValue;
    int nFileIndex = D2Common::ITEMS::Items::GetItemQuality(pUnit2);
    if (nFileIndex != 5) {
      return;
    }

    nFileIndex = D2Common::ITEMS::Items::ITEM_GetItemData_nFileIndex(pUnit2);
    D2SetItemsTxt* pSetItemsTxt = nFileIndex >= 0 && nFileIndex < D2Common::ITEMS::Items::sgptDataTable->nTxtSetItemsSize ? D2Common::ITEMS::Items::sgptDataTable->pTxtSetItems + nFileIndex : nullptr;
    if (!pSetItemsTxt) {
      return;
    }

    int i = 0;
    while (true) {
      D2StatListExStrc* pStatList;
      pStatList = D2Common::Stats::StatsEx::GetStatsByState(pUnit, gaeSetBonusStates[i]);
      if (pStatList) {
        nSetValue = D2Common::Stats::StatsEx::STATLIST_GetBaseStatValue(pStatList, eD2UnitStat::UNITSTAT_value, 0);
        if (pSetItemsTxt->set == nSetValue) {
          break;
        }
      }

      i++;
      if (i >= 6) {
        return;
      }
    }

    SKILLDESC_BuildStatBuffDesc(pUnit, wszOutputBuffer, nMaxBufferSize, 0, gaeSetBonusStates[i], eD2States::STATE_none, 0, 1);
}

// 1.14d mac: 000c2002
void __fastcall SKILLDESC_FormatMagicPrefixDesc(D2UnitStrc * pUnit, D2GemsTxt * pD2MagicAffixTxt, uint32_t nMagicAffixId, uint16_t * wszText1, int32_t nMaxBufferSize, uint16_t * wszText2) {
    D2Common::ITEMS::ItemMods::ApplyRuneAndGemStats(5, nullptr, pUnit, (D2MagicAffixTxt*)pD2MagicAffixTxt, nMagicAffixId, 0);
    uint16_t wszStatDescBuf[1024];
    uint32_t* pStatDescWords = (uint32_t*)wszStatDescBuf;
    for (int i = 0; i < 0x200; i++) {
      pStatDescWords[i] = 0;
    }

    wszStatDescBuf[0] = L'\0';
    SKILLDESC_AppendStatBuffText(pUnit, wszStatDescBuf, nMaxBufferSize, 1, wszText2);
    D2Lang::Unicode::UNISYS::AppendToBuffer(wszText1, wszStatDescBuf);

    D2StatListExStrc* pStatList = D2Common::Stats::StatsEx::GetStatListByStateOrFlagsIfNotExists(pUnit, eD2States::STATE_none, 0x40);
    if (pStatList) {
      D2Common::Stats::StatsEx::STATLIST_RemoveAndRecalc(pUnit, pStatList);
      D2Common::Stats::StatsEx::FreeStatList(&pStatList->sStatList);
    }

    uint16_t* pLastChar = &wszText1[D2Lang::Unicode::UNISYS::STRING_GetWideStringLength(wszText1) - 1];
    if (*pLastChar == L'\n') {
      wszText1[D2Lang::Unicode::UNISYS::STRING_GetWideStringLength(wszText1) - 1] = L'\0';
    }
}

// 1.14d mac: 000c229b
void __fastcall SKILLDESC_FormatMagicSuffixDesc(D2UnitStrc * pUnit, D2GemsTxt * pD2MagicAffixTxt, uint32_t nMagicAffixId, uint16_t * wszText1, int32_t nMaxBufferSize, uint16_t * wszText2) {
    D2Common::ITEMS::ItemMods::ApplyRuneAndGemStats(2, nullptr, pUnit, (D2MagicAffixTxt*)pD2MagicAffixTxt, nMagicAffixId, 0);
    SKILLDESC_AppendStatBuffText(pUnit, wszText1, nMaxBufferSize, 0, wszText2);

    D2StatListExStrc* pStatList = D2Common::Stats::StatsEx::GetStatListByStateOrFlagsIfNotExists(pUnit, eD2States::STATE_none, 0x40);
    if (pStatList) {
      D2Common::Stats::StatsEx::STATLIST_RemoveAndRecalc(pUnit, pStatList);
      D2Common::Stats::StatsEx::FreeStatList(&pStatList->sStatList);
    }

    uint16_t* pLastChar = &wszText1[D2Lang::Unicode::UNISYS::STRING_GetWideStringLength(wszText1) - 1];
    if (*pLastChar == L'\n') {
      wszText1[D2Lang::Unicode::UNISYS::STRING_GetWideStringLength(wszText1) - 1] = L'\0';
    }
}

// 1.14d mac: 000c234c
void __fastcall SKILLDESC_BuildMagicAffixDesc(D2UnitStrc * pUnit, uint16_t * wszText, int32_t nMaxBufferSize) {
    D2GemsTxt* pGemsTxtLine;
    int nClearCount;
    uint16_t* wszLocalStr;
    uint16_t wszAffixLine[256];
    for (nClearCount = 0; nClearCount < 0x100; nClearCount++) {
      wszAffixLine[nClearCount] = L'\0';
    }

    uint32_t bIsSocketFiller = D2Common::ITEMS::Items::ITEMS_IsA(pUnit, eD2ItemTypes::ITEMTYPE_SocketFiller);
    if (!bIsSocketFiller) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x21a);
      exit(-1);
    } else {
      D2ItemsTxt* pItemsTxtLine;
      if (!pUnit) {
        bIsSocketFiller = -1;
      } else {
        bIsSocketFiller = pUnit->nClassId;
      }

      pItemsTxtLine = D2Common::DATATBLS::ItemTbls::TXT_Items_GetLine(bIsSocketFiller);
      if (!pItemsTxtLine) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x21c);
        exit(-1);
      }

      *wszText = L'\0';
      bIsSocketFiller = D2Common::ITEMS::Items::ITEMS_IsA(pUnit, eD2ItemTypes::ITEMTYPE_Gem);
      if (bIsSocketFiller) {
        pGemsTxtLine = D2Common::DATATBLS::ItemTbls::TXT_Gems_GetLine(pItemsTxtLine->dwGemOffset);
        if (!pGemsTxtLine) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x223);
          exit(-1);
        }

        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
        wszAffixLine[0] = L'\0';
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b42);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        SKILLDESC_FormatMagicSuffixDesc(pUnit, pGemsTxtLine, 2, wszText, nMaxBufferSize, wszAffixLine);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
        wszAffixLine[0] = L'\0';
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b41);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        SKILLDESC_FormatMagicSuffixDesc(pUnit, pGemsTxtLine, 1, wszText, nMaxBufferSize, wszAffixLine);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
        wszAffixLine[0] = L'\0';
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b44);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        SKILLDESC_FormatMagicSuffixDesc(pUnit, pGemsTxtLine, 1, wszText, nMaxBufferSize, wszAffixLine);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
        wszAffixLine[0] = L'\0';
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b43);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        SKILLDESC_FormatMagicSuffixDesc(pUnit, pGemsTxtLine, 0, wszText, nMaxBufferSize, wszAffixLine);
      } else {
        bIsSocketFiller = D2Common::ITEMS::Items::ITEMS_IsA(pUnit, eD2ItemTypes::ITEMTYPE_Rune);
        if (!bIsSocketFiller) {
          return;
        }

        pGemsTxtLine = D2Common::DATATBLS::ItemTbls::TXT_Gems_GetLine(pItemsTxtLine->dwGemOffset);
        if (!pGemsTxtLine) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x245);
          exit(-1);
        }

        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
        wszAffixLine[0] = L'\0';
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b42);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        SKILLDESC_FormatMagicPrefixDesc(pUnit, pGemsTxtLine, 2, wszText, nMaxBufferSize, wszAffixLine);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
        wszAffixLine[0] = L'\0';
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b41);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        SKILLDESC_FormatMagicPrefixDesc(pUnit, pGemsTxtLine, 1, wszText, nMaxBufferSize, wszAffixLine);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
        wszAffixLine[0] = L'\0';
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b44);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        SKILLDESC_FormatMagicPrefixDesc(pUnit, pGemsTxtLine, 1, wszText, nMaxBufferSize, wszAffixLine);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
        wszAffixLine[0] = L'\0';
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0x2b43);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9b);
        D2Lang::Unicode::UNISYS::AppendToBuffer(wszAffixLine, wszLocalStr);
        SKILLDESC_FormatMagicPrefixDesc(pUnit, pGemsTxtLine, 0, wszText, nMaxBufferSize, wszAffixLine);
      }

      wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
      wszLocalStr = D2Lang::StrTable::strtable::GetLocaleString(0xf9e);
      D2Lang::Unicode::UNISYS::AppendToBuffer(wszText, wszLocalStr);
      return;
    }
}

} // namespace D2Client::UI::SkillDesc

namespace D2Client::UI::SkillDesc {

static void * keep_004e5a10 = (0 ? (Unreferenced_004e5a10(*(int32_t *)0), (void *)0) : (void *)0);

} // namespace D2Client::UI::SkillDesc
