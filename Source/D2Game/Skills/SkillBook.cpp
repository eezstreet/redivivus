#include "Source/D2Common/Skills/Core/SkillXpCore.h"
#include "Source/D2Game/Skills/SkillsServer.h"
#include "Source/D2Client/D2ClientStrc.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/Composit/Composit.h"
#include "Source/D2Common/Collision.h"
#include "Source/D2Common/D2CharStatsTxt.h"
#include "Source/D2Common/D2DynamicPathStrc.h"
#include "Source/D2Common/D2InventoryStrc.h"
#include "Source/D2Common/D2RoomExStrc.h"
#include "Source/D2Common/D2RoomStrc.h"
#include "Source/D2Common/D2SkillArgStrc.h"
#include "Source/D2Common/D2SkillStrc.h"
#include "Source/D2Common/D2StatListExStrc.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/DataTbls/AnimTbls.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/DataTbls/ItemStats.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/DataTbls/MissileTbls.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/Dungeon/Dungeon.h"
#include "Source/D2Common/Drlg/D2DrlgActStrc.h"
#include "Source/D2Common/Drlg/D2DrlgDeleteStrc.h"
#include "Source/D2Common/Drlg/Drlg.h"
#include "Source/D2Common/Drlg/Preset.h"
#include "Source/D2Common/Inventory/Inventory.h"
#include "Source/D2Common/Items/ItemMods.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Monsters/MONSTERS.h"
#include "Source/D2Common/Path/DynamicPath.h"
#include "Source/D2Common/Seed.h"
#include "Source/D2Common/Stats/StatsEx.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/D2Common/Unit.h"
#include "Source/D2Common/Units/Units.h"
#include "Source/D2Common/Units/UnitFinds.h"
#include "Source/D2Game/Ai/AiGeneral.h"
#include "Source/D2Game/Ai/D2AiGeneralStrc.h"
#include "Source/D2Game/D2DamageStrc.h"
#include "Source/D2Common/D2ParsedTreasureClassStrc.h"
#include "Source/D2Game/D2StateExArgStrc.h"
#include "Source/D2Game/Game/Clients.h"
#include "Source/D2Game/Game/Event.h"
#include "Source/D2Game/Game/SCmd.h"
#include "Source/D2Game/Game/Server.h"
#include "Source/D2Game/Game/Targets.h"
#include "Source/D2Game/Items/ItemMode.h"
#include "Source/D2Game/Items/Items/Drop.h"
#include "Source/D2Game/Missiles/Missiles.h"
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Game/Monster/Create.h"
#include "Source/D2Game/Monster/Monster.h"
#include "Source/D2Game/Monster/MonsterMode.h"
#include "Source/D2Game/Monster/Monsters.h"
#include "Source/D2Game/Player/Player.h"
#include "Source/D2Game/Player/PlayerModes.h"
#include "Source/D2Game/Player/PlayerPets.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Skills/SkillAss.h"
#include "Source/D2Game/Skills/SkillDruid.h"
#include "Source/D2Game/Skills/SkillEMonst.h"
#include "Source/D2Game/Skills/SkillNec.h"
#include "Source/D2Game/Skills/SkillPal.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/Unit/SUnitDmg.h"
#include "Source/D2Game/Unit/SUnitEvent.h"
#include "Source/D2Game/Unit/SUnitInactive.h"
#include "Source/D2Game/Unit/SUnitMsg.h"
#include "Source/Fog/Fog.h"
#include "Source/Fog/Memory.h"
#include "Source/Fog/Memory.h"
#include "Source/Fog/Save.h"
#include "Source/Fog/Src/ErrorManager.h"
#include "Source/globals/globals.h"
#include "Source/D2CMP/D2CMP.h"
#include "Source/D2CMP/Src/Codec.h"
#include "Source/D2CMP/Src/LRUCache.h"
#include "Source/D2CMP/Src/Tilecmp.h"
#include "Source/D2Client/Unit/Missile.h"
#include "Source/D2Client/Unit/Monster.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Client/Unit/PlrSkills.h"
#include "Source/D2Common/Composit/Composit.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Common/DataTbls/ItemTbls.h"
#include "Source/D2Common/DataTbls/MonsterTbls.h"
#include "Source/D2Common/Dungeon/Dungeon.h"
#include "Source/D2Common/Drlg/D2DrlgLevelDataList.h"
#include "Source/D2Common/Drlg/Drlg.h"
#include "Source/D2Common/Drlg/OutSiege.h"
#include "Source/D2Common/Inventory/Inventory.h"
#include "Source/D2Common/Items/ItemMods.h"
#include "Source/D2Common/Items/Items.h"
#include "Source/D2Common/Logging/ProfCore.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/D2Common/Unit.h"
#include "Source/D2Game/Game/Arena.h"
#include "Source/D2Game/Game/Task.h"
#include "Source/D2Game/Monster/Ai/AI.h"
#include "Source/D2Game/Monster/Ai/Baal.h"
#include "Source/D2Game/Monster/MonsterMode.h"
#include "Source/D2Game/Objects/Objects.h"
#include "Source/D2Game/Player/PlayerMsg.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Skills/Items.h"
#include "Source/D2Game/Skills/SkillAss.h"
#include "Source/D2Game/Unit/SUnitDmg.h"
#include "Source/D2Game/Unit/sunitproxy.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/D2Lang/D2LangRoot.h"
#include "Source/D2Lang/StrTable/strtable.h"
#include "Source/D2Win/D2Win.globals.h"
#include "Source/Fog/D2QServerStrc.h"
#include "Source/Fog/Fog.globals.h"
#include "Source/Fog/Memory.h"
#include "Source/Fog/Save.h"
#include "Source/Fog/Source/SFile.h"
#include "Source/Fog/Source/SSComp.h"
#include "Source/Fog/Src/LogManager.h"
#include "Source/Storm/Storm.h"
#include "Source/Storm/3rdparty/zlib/deflate.h"
#include "Source/Storm/H/stpl.h"
#include "Source/Storm/Source/SCMD.h"
#include "Source/Storm/Source/SComp.h"
#include "Source/Storm/Source/SErr.h"
#include "Source/Storm/Source/SFile.h"
#include "Source/Storm/Source/SMem.h"
#include "Source/Storm/StormRoot.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/UI/Automap.h"
#include "Source/D2Client/Unit/Missile.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Client/Unit/PlrSkills.h"
#include "Source/D2Common/D2UnitDataItemStrc.h"
#include "Source/D2Common/DataTbls/DataTbls.inline.h"
#include "Source/D2Common/DataTbls/MissileTbls.inline.h"
#include "Source/D2Common/DataTbls/MonsterTbls.inline.h"
#include "Source/D2Common/Seed.inline.h"
#include "Source/D2Common/Skills/Skills.inline.h"
#include "Source/D2Common/Units/Units.inline.h"
#include "Source/D2Common/Units/Units.twin.inline.h"
#include "Source/D2Game/Skills/SkillsServer.inline.h"
#include "Source/D2Game/Skills/SkillAma.h"
#include "Source/D2Game/Skills/SkillBar.h"
#include "Source/D2Game/Skills/SkillItem.h"
#include "Source/D2Game/Skills/SkillMonst.h"
#include "Source/D2Game/Skills/SkillSor.h"
#include "Source/D2Game/Skills/SkillsServer.data.h"
#include "Source/Fog/Src/Safesock.h"
#include "Source/D2Headers/d2_pool.h"
#include "Source/D2Game/Skills/SkillBook.h"
#include "Source/D2Common/Skills/SkillExperience.h"
#include "Source/D2Game/Player/PlayerPets.h"

namespace D2Game::SKILLS::SkillBook {

// The function numbers of hardptfunc1-3 and respecfunc1-3. Function N of a column uses parameter slot N of the skill.
#define D2_SKILLPOINTFUNC_NONE 0
#define D2_SKILLPOINTFUNC_BASESTAT 1 // adds aurastatN (any stat, statpts too) worth aurastatcalcN (lvl = the level or rank)
#define D2_SKILLPOINTFUNC_SKILLLEVEL 2 // adds sumskcalcN levels to the skill sumskillN

static D2SkillsTxt * GetBookSkillTxt(eD2Skills eSkill) {
    D2SkillsTxt* pSkillsTxt = D2Common::Skills::TXT_Skills_GetLineInline(eSkill);
    if (!pSkillsTxt || pSkillsTxt->nKind != 1) {
      return nullptr;
    }

    return pSkillsTxt;
}

// Tells the owner's client the experience of a skill.
static void SendSkillXp(D2UnitStrc * pUnit, D2SkillStrc * pSkill) {
    D2ClientStrc* pClient = UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\SKILLS\\SkillBook.cpp", __LINE__);
    if (pClient && pSkill && pSkill->pRecord) {
      GAME::SCmd::NET_D2GS_SERVER_Send_0x2E_SkillXp(pClient, (int32_t)pSkill->pRecord->skill, pSkill->nExperience);
    }
}

// Sets a skill to an absolute level and tells the client.
static void SetLearnedLevel(D2UnitStrc * pUnit, eD2Skills eSkill, int32_t nLevel) {
    SkillsServer::SetSkill(pUnit, eSkill, nLevel, 1);
    GAME::SCmd::NET_D2GS_SERVER_Send_0x21_SETSKILLLEVEL(UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\SKILLS\\SkillBook.cpp", __LINE__), pUnit, eSkill, nLevel, 0);
    eD2States eState = static_cast<eD2States>(D2Common::Skills::TXT_Skills_GetPassiveState(eSkill));
    if (eState != eD2States::STATE_none) {
      D2Common::DATATBLS::ItemStats::SetState(pUnit, eState, nLevel > 0 ? 1 : 0);
    }

    D2Common::Skills::SKILLS_UpdatePassiveSkillStats(pUnit, eSkill);
}

// Tells the player why a book was not read, as a game message in the chat.
static void SendNotRead(D2UnitStrc * pUnit, const char * szReason) {
    D2ClientStrc* pClient = UNIT::SUnit::SUNIT_GetClient(pUnit, ".\\SKILLS\\SkillBook.cpp", __LINE__);
    if (!pClient) {
      return;
    }

    D2GSPacketSrv0x26 sPacket;
    memset(&sPacket, 0, sizeof(sPacket));
    sPacket.nPacketId = 0x26;
    sPacket.nMessageType = 1;
    sPacket.nMsgSubType = 2;
    snprintf(sPacket.szMessage, sizeof(sPacket.szMessage), "%s", szReason);
    GAME::SCmd::NET_D2GS_SERVER_Send_0x26_CHATSTART(pClient, &sPacket);
}

BOOL __fastcall LearnFromBook(::SGAMEDATA * pGame, D2UnitStrc * pUnit, int32_t nSpellSkill) {
    if (!pGame || !pUnit || pUnit->eUnitType != eD2UnitType::UNIT_PLAYER) {
      return 0;
    }

    if (nSpellSkill < 0) {
      return 0;
    }

    const eD2Skills eSkill = static_cast<eD2Skills>(nSpellSkill);
    D2SkillsTxt* pSkillsTxt = GetBookSkillTxt(eSkill);
    const int32_t nClass = (int32_t)pUnit->nClassId;
    if (!pSkillsTxt) {
      SendNotRead(pUnit, "This book teaches a skill that is not a book skill (kind 1 in Skills.txt).");
      return 0;
    }

    if (nClass < 0 || nClass >= 7 || pSkillsTxt->nLearnLevel[nClass] <= 0) {
      SendNotRead(pUnit, "Your class cannot learn the skill of this book.");
      return 0;
    }

    if (D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pUnit, eD2UnitStat::UNITSTAT_level, 0) < (int32_t)pSkillsTxt->reqlevel) {
      SendNotRead(pUnit, "You are not high enough level to read this book.");
      return 0;
    }

    if (!D2Common::Skills::SKILLS_MeetsSkillPrereqs(pUnit, eSkill)) {
      SendNotRead(pUnit, "You do not have the skills this book requires.");
      return 0;
    }

    D2SkillStrc* pSkill = D2Common::Skills::GetSkillByIdAndOwner(pUnit, eSkill, -1);
    if (pSkill && pSkill->nLevel > 0) {
      AddExperience(pGame, pUnit, eSkill, pSkillsTxt->nXpPerBook, 0);
      return 1;
    }

    const int32_t nStartLevel = SkillXp_GetStartLevel(pSkillsTxt->nLearnLevel[nClass], pSkillsTxt->maxlvl);

    SetLearnedLevel(pUnit, eSkill, nStartLevel);
    pSkill = D2Common::Skills::GetSkillByIdAndOwner(pUnit, eSkill, -1);
    if (pSkill) {
      pSkill->nExperience = (int32_t)D2Common::SkillExperience::GetExperienceForLevel(pSkillsTxt->nXpCurve, nStartLevel);
      SendSkillXp(pUnit, pSkill);
    }

    return 1;
}

// A skill the player has learned himself: not a skill of an item (charges, oskills), not a skill only a bonus from gear gives.
static BOOL IsLearnedBookSkill(D2SkillStrc * pSkill) {
    return pSkill && pSkill->pRecord && pSkill->pRecord->nKind == 1 && !pSkill->bItemSkill && pSkill->nOwnerGUID == -1 && pSkill->nLevel > 0;
}

#define D2_SKILLXP_MAX_SKILLS 128
#define D2_SKILLXP_HIT_WINDOW 250 // a use that waits for a hit expires after 10 seconds

void __fastcall AddExperience(::SGAMEDATA * pGame, D2UnitStrc * pUnit, eD2Skills eSkill, int32_t nExperience, BOOL bDrain) {
    D2SkillsTxt* pSkillsTxt = GetBookSkillTxt(eSkill);
    D2SkillStrc* pSkill = pSkillsTxt ? D2Common::Skills::GetSkillByIdAndOwner(pUnit, eSkill, -1) : nullptr;
    if (!IsLearnedBookSkill(pSkill) || nExperience <= 0) {
      return;
    }

    const int32_t nMaxLevel = pSkillsTxt->maxlvl > 0 ? (int32_t)pSkillsTxt->maxlvl : D2Common::SkillExperience::GetMaxLevel();
    const int32_t nCap = (int32_t)D2Common::SkillExperience::GetExperienceForLevel(pSkillsTxt->nXpCurve, nMaxLevel);
    pSkill->nExperience += nExperience;
    if (pSkill->nExperience > nCap) {
      pSkill->nExperience = nCap;
    }

    pSkill->nLastXpFrame = pGame->dwGameFrame;
    const int32_t nNewLevel = D2Common::SkillExperience::GetLevelFromExperience(pSkillsTxt->nXpCurve, (uint32_t)pSkill->nExperience, nMaxLevel);
    if (nNewLevel > pSkill->nLevel) {
      SetLearnedLevel(pUnit, eSkill, nNewLevel);
    }

    SendSkillXp(pUnit, pSkill);

    if (!bDrain || pSkillsTxt->nXpDrain <= 0 || !pUnit->pSkillsList) {
      return;
    }

    // The drain: xpdrain percent of the xp gained for every learned skill, taken from the skills that are not among the
    // D2_SKILLXP_SAFE_SKILLS latest to gain xp, the lowest level first. A skill never falls below the xp of its current level.
    D2SkillStrc* apLearned[D2_SKILLXP_MAX_SKILLS];
    int32_t nLearned = 0;
    for (D2SkillStrc* pOther = D2Common::Skills::GetFirstSkill(pUnit->pSkillsList); pOther && nLearned < D2_SKILLXP_MAX_SKILLS; pOther = D2Common::Skills::GetNext(pOther)) {
      if (IsLearnedBookSkill(pOther)) {
        apLearned[nLearned++] = pOther;
      }
    }

    D2SkillXpEntryStrc aEntries[D2_SKILLXP_MAX_SKILLS];
    for (int32_t i = 0; i < nLearned; i++) {
      aEntries[i].nLevel = apLearned[i]->nLevel;
      aEntries[i].nExperience = apLearned[i]->nExperience;
      aEntries[i].nFloor = (int32_t)D2Common::SkillExperience::GetExperienceForLevel(apLearned[i]->pRecord->nXpCurve, apLearned[i]->nLevel);
      aEntries[i].nLastFrame = apLearned[i]->nLastXpFrame;
      aEntries[i].nDrained = 0;
      aEntries[i].pUser = apLearned[i];
    }

    SkillXp_Drain(aEntries, nLearned, D2_SKILLXP_SAFE_SKILLS, SkillXp_GetDrainAmount(nExperience, pSkillsTxt->nXpDrain, nLearned));
    for (int32_t i = 0; i < nLearned; i++) {
      if (aEntries[i].nDrained > 0) {
        D2SkillStrc* pVictim = (D2SkillStrc*)aEntries[i].pUser;
        pVictim->nExperience = aEntries[i].nExperience;
        SendSkillXp(pUnit, pVictim);
      }
    }
}

// 1 when the enemy is within the skill's xprange levels of the player.
static BOOL IsFittingEnemy(D2UnitStrc * pPlayer, D2UnitStrc * pVictim, D2SkillsTxt * pSkillsTxt) {
    if (!pVictim || pVictim->eUnitType != eD2UnitType::UNIT_MONSTER) {
      return 0;
    }

    return SkillXp_InLevelWindow(D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pPlayer, eD2UnitStat::UNITSTAT_level, 0), D2Common::Stats::StatsEx::STATSEX_GetCurrentStat(pVictim, eD2UnitStat::UNITSTAT_level, 0), pSkillsTxt->nXpRange);
}

// 1 when the aura or buff of the skill is on the player.
static BOOL IsSkillStateOn(D2UnitStrc * pPlayer, D2SkillsTxt * pSkillsTxt) {
    if (pSkillsTxt->aurastate > 0 && D2Common::DATATBLS::ItemStats::UNIT_GetUnitState(pPlayer, static_cast<eD2States>((int)pSkillsTxt->aurastate))) {
      return 1;
    }

    return pSkillsTxt->state[0] > 0 && D2Common::DATATBLS::ItemStats::UNIT_GetUnitState(pPlayer, static_cast<eD2States>((int)pSkillsTxt->state[0]));
}

static int32_t gnMissileHitDepth = 0;

void __fastcall OnSkillUsed(::SGAMEDATA * pGame, D2UnitStrc * pUnit, D2SkillStrc * pSkill) {
    if (!pUnit || pUnit->eUnitType != eD2UnitType::UNIT_PLAYER || !IsLearnedBookSkill(pSkill) || pSkill->pRecord->nXpPerCast <= 0) {
      return;
    }

    const eD2Skills eSkill = static_cast<eD2Skills>((int32_t)pSkill->pRecord->skill);
    if (pSkill->pRecord->nXpMode == D2_SKILLXPMODE_USE) {
      AddExperience(pGame, pUnit, eSkill, pSkill->pRecord->nXpPerCast, 1);
    } else if (pSkill->pRecord->nXpMode == D2_SKILLXPMODE_HIT) {
      // Only the latest use waits for an enemy.
      if (pUnit->pSkillsList) {
        for (D2SkillStrc* pOther = D2Common::Skills::GetFirstSkill(pUnit->pSkillsList); pOther; pOther = D2Common::Skills::GetNext(pOther)) {
          pOther->nXpPendingFrame = 0;
        }
      }

      pSkill->nXpPendingFrame = pGame->dwGameFrame > 0 ? pGame->dwGameFrame : 1;
    }
}

void __fastcall NoteEffect(::SGAMEDATA * pGame, D2UnitStrc * pCaster, eD2Skills eSkill, D2UnitStrc * pVictim) {
    if (!pCaster || pCaster->eUnitType != eD2UnitType::UNIT_PLAYER || !pVictim || pVictim == pCaster) {
      return;
    }

    D2SkillStrc* pSkill = D2Common::Skills::GetSkillByIdAndOwner(pCaster, eSkill, -1);
    if (!IsLearnedBookSkill(pSkill) || pSkill->pRecord->nXpMode != D2_SKILLXPMODE_HIT || pSkill->nXpPendingFrame <= 0) {
      return;
    }

    if ((int32_t)pGame->dwGameFrame - pSkill->nXpPendingFrame > D2_SKILLXP_HIT_WINDOW) {
      pSkill->nXpPendingFrame = 0;
      return;
    }

    // once per use: the missile, its sub-missiles and the next enemies it reaches all find the use already paid
    if (IsFittingEnemy(pCaster, pVictim, pSkill->pRecord)) {
      pSkill->nXpPendingFrame = 0;
      AddExperience(pGame, pCaster, eSkill, pSkill->pRecord->nXpPerCast, 1);
    }
}

void __fastcall OnPlayerFrame(::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    // 25 frames are a second; each player pays on a frame of its own so the work is not all done on one frame
    if (!pUnit || !pUnit->pSkillsList || (uint32_t)(pGame->dwGameFrame + pUnit->nUnitGUID) % 25 != 0) {
      return;
    }

    D2RoomStrc* pRoom = D2Common::Units::UNITS_GetRoom(pUnit);
    if (!pRoom || D2Common::DUNGEON::Dungeon::DRLGROOM_IsRoomInTown(pRoom)) {
      return;
    }

    eD2Skills aPaid[D2_SKILLXP_MAX_SKILLS];
    int32_t nPaid = 0;
    for (D2SkillStrc* pSkill = D2Common::Skills::GetFirstSkill(pUnit->pSkillsList); pSkill && nPaid < D2_SKILLXP_MAX_SKILLS; pSkill = D2Common::Skills::GetNext(pSkill)) {
      if (IsLearnedBookSkill(pSkill) && pSkill->pRecord->nXpMode == D2_SKILLXPMODE_ACTIVE && pSkill->pRecord->nXpPerSecond > 0 && IsSkillStateOn(pUnit, pSkill->pRecord)) {
        aPaid[nPaid++] = static_cast<eD2Skills>((int32_t)pSkill->pRecord->skill);
      }
    }

    for (int32_t i = 0; i < nPaid; i++) {
      D2SkillsTxt* pSkillsTxt = D2Common::Skills::TXT_Skills_GetLineInline(aPaid[i]);
      if (pSkillsTxt) {
        AddExperience(pGame, pUnit, aPaid[i], pSkillsTxt->nXpPerSecond, 1);
      }
    }
}

void __fastcall BeginMissileHit(::SGAMEDATA * pGame, D2UnitStrc * pOwner, eD2Skills eSkill, D2UnitStrc * pTarget) {
    gnMissileHitDepth++;
    NoteEffect(pGame, pOwner, eSkill, pTarget);
}

void __fastcall EndMissileHit() {
    if (gnMissileHitDepth > 0) {
      gnMissileHitDepth--;
    }
}

void __fastcall OnEnemyHit(::SGAMEDATA * pGame, D2UnitStrc * pAttacker, D2UnitStrc * pVictim) {
    if (!pAttacker || !pVictim || pVictim->eUnitType != eD2UnitType::UNIT_MONSTER) {
      return;
    }

    if (pAttacker->eUnitType == eD2UnitType::UNIT_MONSTER) {
      // a minion of a player: xpmode 5 for the skills that summon its type
      D2UnitStrc* pOwner = UNIT::SUnit::GetOwnerUnit(pGame, pAttacker);
      if (!pOwner || pOwner->eUnitType != eD2UnitType::UNIT_PLAYER || pOwner == pAttacker) {
        return;
      }

      const int32_t nPetType = PLAYER::PlayerPets::GetOwnersPetType(pOwner, pAttacker->nUnitGUID);
      D2PetTypeTxt* pPetTypeTxt = nPetType > 0 ? PLAYER::PlayerPets::GetPetTypeTxtById(nPetType) : nullptr;
      if (!pPetTypeTxt) {
        return;
      }

      for (int32_t i = 0; i < pPetTypeTxt->nSkillIndexCounter && i < 16; i++) {
        D2SkillStrc* pSkill = D2Common::Skills::GetSkillByIdAndOwner(pOwner, static_cast<eD2Skills>((int32_t)pPetTypeTxt->nSkillId[i]), -1);
        if (IsLearnedBookSkill(pSkill) && pSkill->pRecord->nXpMode == D2_SKILLXPMODE_MINIONHIT && pSkill->pRecord->nXpPerCast > 0 && IsFittingEnemy(pOwner, pVictim, pSkill->pRecord)) {
          AddExperience(pGame, pOwner, static_cast<eD2Skills>((int32_t)pSkill->pRecord->skill), pSkill->pRecord->nXpPerCast, 1);
        }
      }

      return;
    }

    if (pAttacker->eUnitType != eD2UnitType::UNIT_PLAYER || !pAttacker->pSkillsList) {
      return;
    }

    // a direct hit (a melee attack, a skill that damages without a missile) belongs to the skill the player is using
    if (!gnMissileHitDepth) {
      D2SkillStrc* pCurrent = D2Common::Units::GetCurrentSkill(pAttacker);
      if (pCurrent && pCurrent->pRecord) {
        NoteEffect(pGame, pAttacker, static_cast<eD2Skills>((int32_t)pCurrent->pRecord->skill), pVictim);
      }
    }

    // xpmode 4: the hits made while the aura or buff is on. Collected first, as a level up changes the list.
    eD2Skills aPaid[D2_SKILLXP_MAX_SKILLS];
    int32_t nPaid = 0;
    for (D2SkillStrc* pSkill = D2Common::Skills::GetFirstSkill(pAttacker->pSkillsList); pSkill && nPaid < D2_SKILLXP_MAX_SKILLS; pSkill = D2Common::Skills::GetNext(pSkill)) {
      if (IsLearnedBookSkill(pSkill) && pSkill->pRecord->nXpMode == D2_SKILLXPMODE_HITWHILE && pSkill->pRecord->nXpPerCast > 0 && IsSkillStateOn(pAttacker, pSkill->pRecord) && IsFittingEnemy(pAttacker, pVictim, pSkill->pRecord)) {
        aPaid[nPaid++] = static_cast<eD2Skills>((int32_t)pSkill->pRecord->skill);
      }
    }

    for (int32_t i = 0; i < nPaid; i++) {
      D2SkillsTxt* pSkillsTxt = D2Common::Skills::TXT_Skills_GetLineInline(aPaid[i]);
      if (pSkillsTxt) {
        AddExperience(pGame, pAttacker, aPaid[i], pSkillsTxt->nXpPerCast, 1);
      }
    }
}

void __fastcall RunPointFuncs(::SGAMEDATA * pGame, D2UnitStrc * pUnit, eD2Skills eSkill, BOOL bRespec, int32_t nOldLevel, int32_t nNewLevel) {
    D2SkillsTxt* pSkillsTxt = D2Common::Skills::TXT_Skills_GetLineInline(eSkill);
    if (!pUnit || !pSkillsTxt) {
      return;
    }

    const char* aFuncs = bRespec ? pSkillsTxt->nRespecFunc : pSkillsTxt->nHardPtFunc;
    for (int32_t nSlot = 0; nSlot < 3; nSlot++) {
      if (aFuncs[nSlot] == D2_SKILLPOINTFUNC_BASESTAT) {
        const int32_t nStat = pSkillsTxt->aurastat[nSlot];
        const int32_t nCalc = pSkillsTxt->aurastatcalc[nSlot];
        const int32_t nDelta = D2Common::Skills::D2GetSkillCalc(pUnit, nCalc, eSkill, nNewLevel) - D2Common::Skills::D2GetSkillCalc(pUnit, nCalc, eSkill, nOldLevel);
        if (nStat >= 0 && nDelta != 0) {
          D2Common::Stats::StatsEx::STATLIST_AddUnitStat(pUnit, static_cast<eD2UnitStat>(nStat), nDelta, 0);
        }
      } else if (aFuncs[nSlot] == D2_SKILLPOINTFUNC_SKILLLEVEL) {
        const eD2Skills eTarget = static_cast<eD2Skills>(pSkillsTxt->sumskill[nSlot]);
        const int32_t nCalc = pSkillsTxt->sumskcalc[nSlot];
        const int32_t nDelta = D2Common::Skills::D2GetSkillCalc(pUnit, nCalc, eSkill, nNewLevel) - D2Common::Skills::D2GetSkillCalc(pUnit, nCalc, eSkill, nOldLevel);
        if ((int32_t)eTarget >= 0 && nDelta != 0) {
          D2SkillStrc* pTarget = D2Common::Skills::GetSkillByIdAndOwner(pUnit, eTarget, -1);
          int32_t nLevel = (pTarget ? pTarget->nLevel : 0) + nDelta;
          SetLearnedLevel(pUnit, eTarget, nLevel > 0 ? nLevel : 0);
        }
      }
    }
}

} // namespace D2Game::SKILLS::SkillBook
