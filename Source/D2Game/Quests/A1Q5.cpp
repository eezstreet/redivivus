#include "Source/D2Game/Quests/A1Q5.h"
#include "Source/D2Game/Quests/Engine/QuestAdapter.h"
#include "Source/D2Game/Quests/Engine/QuestHost.h"
#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Game/Monster/Create.h"
#include "Source/D2Game/Skills/SkillsServer.h"
#include "Source/D2Game/Unit/Party.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Game/D2Game.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Game/Quests/QUESTS.inline.h"
#include "Source/D2Headers/d2_pool.h"

static_assert(sizeof(void*) != 4 || sizeof(::D2QuestDataA1Q5Strc) == 0x120, "D2_NEW_AT(D2QuestDataA1Q5Strc): the 32-bit layout must be the 0x120 bytes 1.14d allocates");

#ifndef RECON_FPTD_fpExecuteOnUnitFunction
#define RECON_FPTD_fpExecuteOnUnitFunction
typedef BOOL (__fastcall *fpExecuteOnUnitFunction)(::SGAMEDATA * pGame, D2UnitStrc * pUnit, void * pArg);
#endif

namespace D2Game::Quests::QUESTS::A1Q5 {

// A1Q5 The Forgotten Tower: the quest is the registry quest a1.forgotten_tower (Defs/QuestDefs.cpp). What is left is what
// only the game can do: the Tower Tome, and the Countess's death effect and chests.

// A1Q5 at 0x5954f0 | "The Forgotten Tower" — Countess death visual/loot effect spawner.
// Guarded by quest-data flags (+0x118 set, +0x119 not yet fired) and a tracked-chest count (+0x88).
// Walks the list of tracked chest object GUIDs (+0x68): for the first valid chest, spawns the death
// "actor" monster (type 0x146, Dead anim mode) in a good nearby room at the recorded kill position
// (falls back to the chest's own coords). Marks the effect as fired (+0x119=1), then for each chest
// launches a SKILL_Attack missile aimed at the chest and toggles its room portal flag — this drives
// the gold/treasure-burst visual from the Countess's chests. No quest-state changes here (pure FX).
// 1.14d mac: 0021e35e
void __stdcall Q05_SpawnCountessDeathEffect(D2QuestDataStrc * pQuestData, D2QuestDataA1Q5Strc * pA1Q5Data) {
    D2UnitStrc* pChestUnit;
    D2RoomStrc* pNearbyRoom;
    int nFallbackPosY;
    uint32_t nPosY;
    uint32_t nPosX;
    LONG nY;
    POINT sCountessKillPos;
    eD2UnitType eUnitType;
    if (!(pA1Q5Data->bRewardDistributed && !pA1Q5Data->bDeathEffectPlayed)) {
      return;
    }

    int i;
    i = 0;
    if (pA1Q5Data->nCountessChestCount <= 0) {
      return;
    }

    int32_t* pnChestGUIDList;
    pnChestGUIDList = pA1Q5Data->nCountessChestGUID_0;
    D2UnitStrc* pCountessDeathActor;
    pCountessDeathActor = 0;
    do {
      pChestUnit = UNIT::SUnit::FindUnitFromTable(pQuestData->pGame, eD2UnitType::UNIT_OBJECT, *pnChestGUIDList);
      if (pChestUnit) {
        sCountessKillPos.x = pA1Q5Data->ptCountessDeath.x;
        nY = pA1Q5Data->ptCountessDeath.y;
        sCountessKillPos.y = nY;
        if (!pCountessDeathActor) {
          pNearbyRoom = D2Common::Collision::DRLGROOM_FindBetterNearbyRoom(D2Common::Units::UNITS_GetRoom(pChestUnit), sCountessKillPos.x, nY);
          if (!pNearbyRoom || (pCountessDeathActor = Monster::Create::SpawnMonsterAtRoomPos(pQuestData->pGame, pNearbyRoom, sCountessKillPos.x, sCountessKillPos.y, 0x146, eD2MonsterAnimMode::Dead, -1, 8) , !pCountessDeathActor)) {
            D2Common::Units::GetCoords(pChestUnit, &sCountessKillPos);
            sCountessKillPos.x += 5;
            nFallbackPosY = sCountessKillPos.y + 5;
            sCountessKillPos.y = nFallbackPosY;
            pNearbyRoom = D2Common::Collision::DRLGROOM_FindBetterNearbyRoom(D2Common::Units::UNITS_GetRoom(pChestUnit), sCountessKillPos.x, nFallbackPosY);
            pCountessDeathActor = Monster::Create::SpawnMonsterAtRoomPos(pQuestData->pGame, pNearbyRoom, sCountessKillPos.x, sCountessKillPos.y, 0x146, eD2MonsterAnimMode::Dead, -1, 8);
            if (!pCountessDeathActor) {
              goto next_chest;
            }
          }
        }

        pA1Q5Data->bDeathEffectPlayed = true;
        eUnitType = pChestUnit->eUnitType;
        if (eUnitType == eD2UnitType::UNIT_OBJECT || (int)eUnitType > 3 && (int)eUnitType <= 5) {
          nPosY = pChestUnit->pPath.pStaticPath->nPosY;
        } else if (pChestUnit->pPath.pDynamicPath) {
          nPosY = D2Common::PATH::DynamicPath::GetYPos(pChestUnit->pPath.pDynamicPath);
        } else {
          nPosY = 0;
        }

        eUnitType = pChestUnit->eUnitType;
        if (eUnitType == eD2UnitType::UNIT_OBJECT || (int)eUnitType > 3 && (int)eUnitType <= 5) {
          nPosX = pChestUnit->pPath.pStaticPath->nPosX;
        } else if (pChestUnit->pPath.pDynamicPath) {
          nPosX = D2Common::PATH::DynamicPath::GetXPos(pChestUnit->pPath.pDynamicPath);
        } else {
          nPosX = 0;
        }

        pChestUnit = SKILLS::SkillsServer::SKILLS_CreateMissileAtTarget(pQuestData->pGame, pCountessDeathActor, eD2Skills::SKILL_Attack, 1, eMissilesId::MISSILE_Towerchestspawner, nPosX, nPosY);
        if (pChestUnit) {
          D2Common::Units::Missile::SetTargetX(pChestUnit, *pnChestGUIDList);
          D2Common::Units::Missile::SetTargetY(pChestUnit, 0);
          pNearbyRoom = D2Common::Units::UNITS_GetRoom(pChestUnit);
          D2Common::DUNGEON::Dungeon::ToggleHasPortalFlagRoom(pNearbyRoom, 0);
        }
      }

      next_chest:
      pnChestGUIDList++;
      i++;
    } while (i < (int)(uint32_t)pA1Q5Data->nCountessChestCount);
}

// A1Q5 at 0x5956c0 | "The Forgotten Tower" — death-effect trigger (timer-driven thunk).
// Called from the monster-id timer path. Invokes Q05_SpawnCountessDeathEffect with the quest data, then
// if the reward has been distributed (bRewardDistributed) but the death animation hasn't yet played
// (bDeathEffectPlayed==false), schedules event 7 on the unit ~10 frames out to play the final
// death/treasure animation. No quest-record state changes; gates purely on A1Q5-specific flags.
// 1.14d mac: 0021e2f8
void __fastcall Q05_TriggerCountessDeathEffect(D2QuestDataStrc * pQuestData, D2UnitStrc * pUnit) {
    Q05_SpawnCountessDeathEffect(pQuestData, pQuestData->pQuestSpecificData.pA1Q5);
    if (!(pQuestData->pQuestSpecificData.pA1Q5->bRewardDistributed && !pQuestData->pQuestSpecificData.pA1Q5->bDeathEffectPlayed)) {
      return;
    }

    GAME::Event::SetEvent(pQuestData->pGame, pUnit, 7, pQuestData->pGame->dwGameFrame + 10, 0, 0);
}

// The Tower Tome: shows its text, which is the start of the quest.
// 1.14d mac: 0021debb
BOOL __fastcall OBJOP_A1Q5_ReadTowerTome(D2ObjectOperateFnArg * pOperation) {
    ::SGAMEDATA* pGame;
    D2UnitStrc* pUnit = pOperation->sArg.pVictim;
    if (!pUnit || pUnit->eAnimMode.ePlayerMode == eD2MonsterAnimMode::Death) {
      D2ObjectsTxt* pObjectsTxt;
      D2Common::Units::ChangeAnimMode(pUnit, 1);
      pObjectsTxt = D2Common::DATATBLS::ObjectTbls::TXT_Objects_GetLine(pOperation->nObjectClassId);
      pGame = pOperation->sArg.pGame;
      GAME::Event::SetEvent(pGame, pOperation->sArg.pVictim, 1, (pObjectsTxt->FrameCnt[1] >> 8) + pGame->dwGameFrame, 0, 0);
    }

    D2QuestDataStrc* pQuestData = GetQuestDataByQuestNoInternal(pOperation->sArg.pGame, eD2QuestsInternal::QUESTINT_ForgottenTower);
    if (pQuestData && pQuestData->bIsNotIntroduction != '\0') {
      QUEST_SendNpcInfoPacket(pOperation->pAttacker, pOperation->sArg.pVictim, 0x7f);
      Host::QUESTHOST_OnCustom(pOperation->sArg.pGame, pOperation->pAttacker, QCUSTOM_TOWER_TOME_READ, 0);
    }

    return 0;
}

// The Countess dies: where she fell, and the effect of her chests. The quest itself is finished by the registry.
// 1.14d mac: 0021ee76
void __fastcall Q05_Callback08_MonsterKilled(D2QuestDataStrc * pQuestData, D2QuestArgStrc * pQuestArgs) {
    D2QuestDataA1Q5Strc* pA1Q5Data = pQuestData->pQuestSpecificData.pA1Q5;
    D2Common::Units::GetCoords(pQuestArgs->pTarget, &pA1Q5Data->ptCountessDeath);
    if (pQuestData->bIsNotIntroduction != '\0') {
      pQuestData->sStateFunctions.fpQuestStateHandler[8] = (QUESTCALLBACKFN)0x0;
      pA1Q5Data->bQuestCompleted = true;
      pA1Q5Data->bRewardDistributed = true;
    }

    Q05_SpawnCountessDeathEffect(pQuestData, pA1Q5Data);
    if (pA1Q5Data->bDeathEffectPlayed) {
      return;
    }

    GAME::Event::SetEvent(pQuestData->pGame, pQuestArgs->pTarget, 7, pQuestData->pGame->dwGameFrame + 10, 0, 0);
}

// 1.14d mac: 0021e6ca
void __fastcall Q05_InitData(D2QuestDataStrc * pQuestData) {
    static D2QuestAdapterStrc sAdapter = { "a1.forgotten_tower", 5 /* QUEST_ForgottenTower */, 4, -1, -1, nullptr, -1, { { nullptr, -1 } } };
    ::SGAMEDATA* pGame = pQuestData->pGame;
    Adapter::QUESTADAPTER_Init(pQuestData, &sAdapter);
    pQuestData->sStateFunctions.fpQuestStateHandler[8] = Q05_Callback08_MonsterKilled;
    D2QuestDataA1Q5Strc* pQuestSpecificData = D2_NEW_POOL_AT(pGame->pMemoryPool, D2QuestDataA1Q5Strc, "d:\\diablo2\\Diablo2\\Source\\D2Game/Quests/a1q5.cpp", 0x40f);
    pQuestData->pQuestSpecificData.pA1Q5 = pQuestSpecificData;
    memset(pQuestSpecificData, 0, sizeof(*pQuestSpecificData));
    QUESTGUID_SetPlayerCountToZero(&pQuestSpecificData->sQuestGUID);
}

// A1Q6 (Sisters to the Slaughter) object init-fn 04. Marks the quest object (Andariel-related) as updatable while the Forgotten Tower quest is still in its intro phase (!bIsNotIntroduction). Halts if quest data missing. No quest-state transitions.
// 1.14d mac: 0021f244
void __fastcall Objects_InitFn04_TowerTome(D2ObjectInitFnArg * pInitArg) {
    D2QuestDataStrc* pQuestData = GetQuestDataByQuestNoInternal(pInitArg->pGame, eD2QuestsInternal::QUESTINT_ForgottenTower);
    if (pQuestData) {
      if (pQuestData->bIsNotIntroduction != '\0') {
        return;
      }

      D2Common::Units::ChangeAnimMode(pInitArg->pObject, 3);
      return;
    }

    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x423);
    exit(-1);
}

} // namespace D2Game::Quests::QUESTS::A1Q5
