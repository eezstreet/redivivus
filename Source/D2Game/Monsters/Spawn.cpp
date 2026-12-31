#include "Source/D2Game/Monsters/Spawn.h"
#include "Source/D2Client/Game/Game/SGAMEDATA.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Game/Game/Targets.h"
#include "Source/D2Game/Monster/Create.h"
#include "Source/D2Game/Monster/MonsterRegion.h"
#include "Source/D2Game/Monster/Monsters.h"
#include "Source/D2Game/Quests/QUESTS.h"
#include "Source/D2Game/Skills/SkillItem.h"
#include "Source/D2Game/Unit/SUnit.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/DataTbls/MonsterTbls.inline.h"
#include "Source/D2Common/DataTbls/MonsterTbls.twin.inline.h"
#include "Source/D2Common/Units/Units.inline.h"

namespace D2Game::Monsters::Spawn {

// 1.14d mac: 001de31e
static void __stdcall GetRoomCorners(D2RoomStrc * pRoom, int * pnRight, int * pnLeft, int * pnTop, int * pnBottom, D2RoomCoordListStrc * pCoordList) {
    D2DrlgRoomCoordsStrc pDrlgRoomCoords;
    if (!pCoordList) {
      D2Common::DUNGEON::Dungeon::DRLGROOM_GetRoomCoordinates(pRoom, &pDrlgRoomCoords);
      *pnLeft = pDrlgRoomCoords.dwXStart + 1;
      *pnTop = pDrlgRoomCoords.dwYStart + 1;
      *pnRight = pDrlgRoomCoords.dwXSize - 1;
      *pnBottom = pDrlgRoomCoords.dwYSize - 1;
      return;
    }

    /* RECT * lprcSrc for CopyRect */ /* LPRECT lprcDst for CopyRect */ CopyRect(&pDrlgRoomCoords.sTileRect, &pCoordList->pRect);
    D2Common::Drlg::Transform::CoordsRoomToWorld((int32_t*)&pDrlgRoomCoords.sTileRect.left, (int32_t*)&pDrlgRoomCoords.sTileRect.top);
    D2Common::Drlg::Transform::CoordsRoomToWorld((int32_t*)&pDrlgRoomCoords.sTileRect.right, (int32_t*)&pDrlgRoomCoords.sTileRect.bottom);
    *pnLeft = pDrlgRoomCoords.sTileRect.left + 1;
    *pnTop = pDrlgRoomCoords.sTileRect.top + 1;
    *pnRight = pDrlgRoomCoords.sTileRect.right - *pnLeft;
    *pnBottom = pDrlgRoomCoords.sTileRect.bottom - *pnTop;
}

// Returns TRUE if world coordinates (nX, nY) are within the WarpDist radius of any warp entry point or the act spawn location for the room's level. Used to prevent monster spawns too close to level transitions. Reads warp coordinates and WarpDist from Levels.txt.
static BOOL __stdcall CheckWarpSpawnCoords(D2RoomStrc * pRoom, ::SGAMEDATA * pGame, int32_t nX, int32_t nY) {
    if (!pRoom) {
      return 0;
    }

    eD2LevelId eLevel = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    if (eLevel == eD2LevelId::LEVEL_None) {
      return 0;
    }

    D2DrlgLevelWarpCoordinatesStrc* pWarpCoords = D2Common::DUNGEON::Dungeon::GetWarpCoordinatesFromRoom(pRoom);
    if (!pWarpCoords) {
      return 0;
    }

    int nWarpDistSq = D2Common::DATATBLS::LvlTbls::TXT_Levels_GetLine(eLevel)->WarpDist;
    for (int i = 0; i < pWarpCoords->nEntriesCount; i++) {
      int nDX = nX - pWarpCoords->anX[i];
      int nDY = nY - pWarpCoords->anY[i];
      if (nDY * nDY + nDX * nDX < nWarpDistSq) {
        return 1;
      }
    }

    int nActSpawnX;
    int nActSpawnY;
    D2Common::DUNGEON::Dungeon::FindActSpawnLocation(pGame->pAct[static_cast<uint32_t>(D2Common::Drlg::GetActNoFromLevelNumber(eLevel))], eLevel, 0xb, &nActSpawnX, &nActSpawnY);
    if (nActSpawnX > 0 && nActSpawnY > 0) {
      D2Common::Drlg::Transform::CoordsRoomToWorld(&nActSpawnX, &nActSpawnY);
      int nDX = nX - nActSpawnX;
      int nDY = nY - nActSpawnY;
      if (nDY * nDY + nDX * nDX < nWarpDistSq) {
        return 1;
      }
    }

    return 0;
}

// Tries up to 20 times (nTryCount &lt; 20) to find a valid spawn position for a monster in pRoom. Each attempt draws a random (nX, nY) from the room's seed within the room bounding box. If nParam!=0 it additionally validates the position via CheckWarpSpawnCoords. On success calls SpawnMonster at that location (optionally using pCoordList for grid-index matching), writes the position to *pX/*pY, and returns TRUE. Returns FALSE after 20 failed attempts.
// 1.14d mac: 001de05c
BOOL __fastcall SPAWN_FindRandomPositionForMonster(::SGAMEDATA * pGame, D2RoomStrc * pRoom, D2RoomCoordListStrc * pCoordList, uint32_t nClassId, int * pX, int * pY, int32_t bCheckWarpDistance) {
    int32_t nGridIdx;
    D2UnitStrc* pSpawnedUnit;
    uint32_t nRand;
    D2SeedStrc* pRoomSeed;
    int nRoomHeight;
    int nRoomLeft;
    int nRoomWidth;
    int nTryCount;
    uint32_t nRoomTop;
    int nX;
    int nY;
    ::SGAMEDATA* pGameLocal = pGame;
    D2RoomStrc* pRoomWork = pRoom;
    GetRoomCorners(pRoom, &nRoomWidth, &nRoomLeft, &nRoomHeight, (int*)&nRoomTop, pCoordList);
    uint32_t bUseCoordList = 0;
    int nCoordListIdx = 0;
    if (pCoordList) {
      nCoordListIdx = pCoordList->nIndex;
      bUseCoordList = 1;
    }

    if (pRoomWork) {
      pRoomSeed = &pRoomWork->sSeed;
    } else {
      pRoomSeed = 0;
    }

    for (nTryCount = 0; nTryCount < 0x14; nTryCount++) {
      BOOL bWarpCheckOk;
      nRand = D2_SeedRollLimited(pRoomSeed, nRoomWidth);
      nX = nRand + nRoomLeft;
      nRand = D2_SeedRollLimited(pRoomSeed, nRoomTop);
      nY = nRand + nRoomHeight;
      if (!bCheckWarpDistance || (bWarpCheckOk = CheckWarpSpawnCoords(pRoomWork, pGameLocal, nX, nY) , !bWarpCheckOk)) {
        if (bUseCoordList) {
          nGridIdx = D2Common::DUNGEON::Dungeon::GetGridIndex(pRoomWork, nX, nY);
          if (nGridIdx != nCoordListIdx) {
            continue;
          }

          pSpawnedUnit = Monster::Create::SpawnMonsterInRoomCoordList(pGameLocal, pRoomWork, pCoordList, nX, nY, nClassId, eD2MonsterAnimMode::Neutral, -1, 1);
        } else {
          pSpawnedUnit = Monster::Create::SpawnMonsterAtRoomPos(pGameLocal, pRoomWork, nX, nY, nClassId, eD2MonsterAnimMode::Neutral, -1, 1);
        }
        if (pSpawnedUnit) {
          *pX = nX;
          *pY = nY;
          return 1;
        }
      }
    }

    return 0;
}

// Spawns a group/pack of monsters at a random valid position within a room. Computes the room's spawnable corner bounds (GetRoomCorners), then uses the room's seed RNG to pick a random base (X,Y) inside those bounds. For each member in the group (count = *pnParam, with per-member offsets read from the pnParam offset list at +3/+4) it calls SpawnMonster with the given class id (Neutral alignment); when a coord-list is supplied it confirms each offset maps to the same grid cell. On any spawn failure it retries with a new random base up to 20 times. On success writes the chosen base position to *pOffsetX/*pOffsetY and returns 1; returns 0 if all retries fail.
BOOL __stdcall SPAWN_SpawnMonsterGroupAtRandom(::SGAMEDATA * pGame, D2RoomStrc * pRoom, D2RoomCoordListStrc * pCoordList, int32_t nClassId, int * pnGroupLayout, int32_t * pOffsetX, int32_t * pOffsetY) {
    int nRoomWidth;
    int nRoomLeft;
    int nRoomTop;
    int nRoomHeight;
    GetRoomCorners(pRoom, &nRoomWidth, &nRoomLeft, &nRoomTop, &nRoomHeight, pCoordList);

    BOOL bUseCoordList = FALSE;
    int nCoordListIdx = 0;
    if (pCoordList) {
      nCoordListIdx = pCoordList->nIndex;
      bUseCoordList = TRUE;
    }

    D2SeedStrc* pRoomSeed = pRoom ? &pRoom->sSeed : nullptr;
    // The layout is the member count and two more words, then an (x, y, unused) offset per member.
    int nGroupSize = pnGroupLayout[0];
    pnGroupLayout += 3;
    for (int nTry = 0; nTry < 20; nTry++) {
      int nBaseX = D2_SeedRollLimited(pRoomSeed, nRoomWidth) + nRoomLeft;
      int nBaseY = D2_SeedRollLimited(pRoomSeed, nRoomHeight) + nRoomTop;
      int* pOffset = pnGroupLayout;
      BOOL bPlaced = TRUE;
      for (int i = 0; i < nGroupSize; i++) {
        D2UnitStrc* pMonster;
        if (bUseCoordList) {
          if (D2Common::DUNGEON::Dungeon::GetGridIndex(pRoom, pOffset[0] + nBaseX, pOffset[1]) != nCoordListIdx) {
            bPlaced = FALSE;
            break;
          }

          pMonster = Monster::Create::SpawnMonsterInRoomCoordList(pGame, pRoom, pCoordList, pOffset[0] + nBaseX, pOffset[1] + nBaseY, nClassId, eD2MonsterAnimMode::Neutral, -1, 1);
        } else {
          pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, pOffset[0] + nBaseX, pOffset[1] + nBaseY, nClassId, eD2MonsterAnimMode::Neutral, -1, 1);
        }

        if (!pMonster) {
          bPlaced = FALSE;
          break;
        }

        pOffset += 3;
      }

      if (bPlaced) {
        *pOffsetX = nBaseX;
        *pOffsetY = nBaseY;
        return 1;
      }
    }

    return 0;
}

// Spawns a monster of nClassId at a random valid position in pRoom/pCoordList, then spawns a random number of minions around it (count drawn from [bParam1-1, bParam2-1]). Also places an object (0x232) near the boss if it has the ObjCol flag and ValidateClassId returns 0x210. Returns the spawned boss unit, or NULL if no position found or params are invalid.
static D2UnitStrc * __stdcall SPAWN_SpawnMonsterWithMinions(::SGAMEDATA * pGame, D2RoomStrc * pRoom, D2RoomCoordListStrc * pCoordList, uint8_t byGroupSizeMin, uint8_t byGroupSizeMax, uint32_t nClassId) {
    BOOL bFoundPos;
    int32_t bHasObjColFlag;
    uint32_t nMinionCount;
    int nMinionIdx;
    int32_t nFoundX;
    int32_t nFoundY;
    bool bActive;
    int32_t nObjClassId;
    if (byGroupSizeMin && byGroupSizeMax && byGroupSizeMax >= byGroupSizeMin) {
      D2UnitStrc* pUnit;
      bFoundPos = SPAWN_FindRandomPositionForMonster(pGame, pRoom, pCoordList, nClassId, &nFoundX, &nFoundY, 1);
      if (!bFoundPos) {
        return nullptr;
      }

      pUnit = Monster::Create::SpawnMonsterInRoomCoordList(pGame, pRoom, pCoordList, nFoundX, nFoundY, nClassId, eD2MonsterAnimMode::Neutral, -1, 0);
      if (!pUnit) {
        return nullptr;
      }

      byGroupSizeMin--;
      byGroupSizeMax--;
      bFoundPos = D2Common::DATATBLS::MonsterTbls::TXT_MonStats_MonStats2_GetFlagsByBitOffset(nClassId, objCol);
      if (bFoundPos) {
        bHasObjColFlag = D2Common::DATATBLS::MonsterTbls::ValidateClassId(nClassId);
        if (bHasObjColFlag == 0x210) {
          nMinionCount = 0;
          nObjClassId = 0;
          bActive = true;
          UNIT::SUnit::CreateUnit(eD2UnitType::UNIT_OBJECT, OBJKEY(INVISIBLE_ANCIENT), D2Common::Units::GetXPosFromDynamicPathUnit(pUnit), D2Common::Units::GetYPosFromDynamicPathUnit(pUnit), pGame, pRoom, bActive, nObjClassId, nMinionCount);
        }
      }

      nMinionCount = D2Common::Seed::RANDOM_RandomNumberSelector(&pUnit->sSeed, byGroupSizeMax - byGroupSizeMin + 1);
      for (nMinionIdx = nMinionCount + byGroupSizeMin; nMinionIdx > 0; nMinionIdx--) {
        Monster::Create::SpawnMonsterAtCoordList(pGame, pCoordList, pUnit, nClassId, eD2MonsterAnimMode::Neutral, 3, 0);
      }

      return pUnit;
    }

    return nullptr;
}

static D2UnitStrc * __stdcall MONSTER_SpawnMonsterGroup(::SGAMEDATA * pGame, D2RoomStrc * pRoom, int32_t nClassId, int32_t nX, int32_t nY) {
    D2MonStatsTxt* pMonStatLine;
    D2UnitStrc* pUnit;
    uint32_t nMinionCount;
    int32_t nMinionIdx;
    if (nClassId < 0 || nClassId >= D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize) {
      pMonStatLine = 0;
    } else {
      pMonStatLine = D2Common::ITEMS::Items::sgptDataTable->pTxtMonStats + nClassId;
    }

    uint8_t byMinGrp = pMonStatLine->MinGrp;
    uint8_t byMaxGrp = pMonStatLine->MaxGrp;
    if (byMinGrp && byMaxGrp && byMaxGrp >= byMinGrp) {
      D2RoomCoordListStrc* pCoordList;
      pCoordList = D2Common::DUNGEON::Dungeon::DRLGROOM_GetCoordListFromSubtilePos(pRoom, nX, nY);
      if (!pCoordList) {
        return nullptr;
      }

      pUnit = Monster::Create::SpawnMonsterInRoomCoordList(pGame, pRoom, pCoordList, nX, nY, nClassId, eD2MonsterAnimMode::Neutral, -1, 0);
      if (!pUnit) {
        return nullptr;
      }

      byMinGrp -= 1;
      nMinionCount = D2Common::Seed::RANDOM_RandomNumberSelector(&pUnit->sSeed, (uint32_t)(uint8_t)(byMaxGrp - 1) - (uint32_t)(uint8_t)byMinGrp + 1);
      for (nMinionIdx = nMinionCount + (uint8_t)byMinGrp; nMinionIdx > 0; nMinionIdx--) {
        Monster::Create::SpawnMonsterAtCoordList(pGame, pCoordList, pUnit, nClassId, eD2MonsterAnimMode::Neutral, 3, 0);
      }

      return pUnit;
    }

    return nullptr;
}

static BOOL __stdcall SPAWN_SpawnMonsterFormation(::SGAMEDATA * pGame, D2RoomStrc * pRoom, int32_t nClassId, int * pGroupOffsetTable) {
    BOOL _bSuccess;
    bool bSuccess;
    int32_t nOffsetX;
    int32_t nOffsetY;
    _bSuccess = SPAWN_SpawnMonsterGroupAtRandom(pGame, pRoom, nullptr, nClassId, pGroupOffsetTable, &nOffsetX, &nOffsetY);
    if (!_bSuccess) {
      return 0;
    }

    _bSuccess = Monster::Create::SpawnMonsterAtUnitOffset(pGame, pRoom, nOffsetX, nOffsetY, nullptr, nClassId, eD2MonsterAnimMode::Neutral, pGroupOffsetTable, 0);
    return _bSuccess;
}

// 1.14d mac: 001df0a4
static void __stdcall MONSTER_SetMinionsForBoss(D2RoomCoordListStrc * pRoomCoordList, int32_t nMinionClassId, ::SGAMEDATA * pGame, D2UnitStrc * pUnit) {
    uint32_t _bIsBossType;
    bool bIsBossType;
    _bIsBossType = CheckMonsterType(pUnit, 4);
    if (!_bIsBossType) {
      return;
    }

    uint32_t seedNext = D2_SeedRoll(&pUnit->sSeed);
    int32_t nMinionCount = seedNext % 3 + 1;
    if (nMinionCount <= 0) {
      return;
    }

    int32_t nLeft = nMinionCount;
    do {
      D2UnitStrc* pMinion;
      pMinion = Monster::Create::SpawnMonsterAtCoordList(pGame, pRoomCoordList, pUnit, nMinionClassId, eD2MonsterAnimMode::Neutral, 4, 0);
      if (pMinion) {
        MONSTER_AddUniqueModifier(pGame, pMinion, '\x10');
      }

      nLeft--;
    } while (nLeft);
}

static uint32_t __stdcall MONSTER_SpawnUniquePackInRoom(D2RoomStrc * pRoom, ::SGAMEDATA * pGame, D2RoomCoordListStrc * pCoordList, uint32_t nClassId) {
    D2UnitStrc* pUnit = SpawnUniquePack(pGame, pRoom, pCoordList, nClassId, 1, 0, 0, 1);
    if (!pUnit) {
      return 0;
    }

    MONSTER_SetMinionsForBoss(pCoordList, nClassId, pGame, pUnit);
    return 1;
}

// Resolves the effective monster class ID for spawning in a given level, handling variant substitution. For Fallen (baseId=0x13) and Zombie (baseId=0x3a), remaps to level-appropriate variants based on eLevelId (BlackMarsh, TamoeHighland, PitLevel1/2). Returns the original nClassId unchanged if no substitution applies or if out of MonStats bounds.
static int32_t MONSTER_ValidateSpawnForLevel(int32_t nClassId, eD2LevelId eLevelId) {
    D2MonStatsTxt* pMonStatsTxt = nClassId >= 0 && nClassId < D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize ? D2Common::ITEMS::Items::sgptDataTable->pTxtMonStats + nClassId : nullptr;
    int32_t nBaseId = !pMonStatsTxt ? nClassId : pMonStatsTxt->BaseId;
    if (nBaseId < 0) {
      return nClassId;
    }

    int32_t nMonStatsSize = D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize;
    if (nBaseId >= nMonStatsSize) {
      return nClassId;
    }
    // redivivus: the per-level replacements (Fallen and Fallen Shamans in the Black Marsh, Tamoe Highland and Pits) come from the MonReplace columns of Levels.txt
    int32_t nReplaceId = D2Common::DATATBLS::LvlTbls::TXT_LvlMonReplace_Find(static_cast<int32_t>(eLevelId), nBaseId);
    if (nReplaceId >= 0) {
      return nReplaceId < nMonStatsSize ? nReplaceId : -1;
    }

    return nClassId;
}

// dummy_ClampIndex: the index check ahead of dummy's switch, an inline function with two returns as the original inlined it.
static inline int dummy_ClampIndex(int nIndex) {
    if (nIndex < 0 || nIndex >= D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize) {
        return -1;
    }
    return nIndex;
}

static BOOL SPAWN_CanRetrySpawn(int32_t nClassId) {
    switch (dummy_ClampIndex(nClassId)) {
      case 0xe5:

      case 0x11c:

      case 0x11d:

      case 0x11e:

      case 0x11f:

      case 0x120:

      case 0x188:

      case 0x189:
        return 0;
    }

    return 1;
}

// Spawns a monster at (nX, nY) and, for monsters with the objCol flag set, also creates a paired collision object (object class 0x23b or 0x23c depending on class). Handles the special case of class 0x1b2 (Rescue quest monster): offsets X by -1 and forces Dead mode if the RescueOnMountArreat quest is incomplete. Skips critter-type monsters entirely. Returns the spawned D2UnitStrc or NULL on failure.
static D2UnitStrc * __stdcall SPAWN_SpawnMonsterWithCollisionObj(::SGAMEDATA * pGame, D2RoomStrc * pRoom, int32_t nX, int32_t nY, eD2MonsterAnimMode eAnimMode, int32_t nClassId) {
    uint32_t _bRescueQuestDone;
    BOOL _bObjColFlag;
    bool bRescueQuestDone;
    bool bObjColFlag;
    D2MonStatsTxt* pMonStats = nClassId >= 0 && nClassId < D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize ? D2Common::ITEMS::Items::sgptDataTable->pTxtMonStats + nClassId : nullptr;
    if (!pMonStats) {
      return nullptr;
    }
    if (nClassId == eD2MonsterClassId::MonsterUnitPrisondoor) {
      nX--;
      _bRescueQuestDone = 0;
      if (!_bRescueQuestDone) {
        eAnimMode = eD2MonsterAnimMode::Dead;
      }
    }

    _bObjColFlag = D2Common::DATATBLS::MonsterTbls::TXT_MonStats_MonStats2_GetFlagsByBitOffset(nClassId, critter);
    if (_bObjColFlag) {
      return nullptr;
    }

    int16_t nSpawnFlags = 0;
    if (pMonStats->aFlagBytes[2] & (uint8_t)Fog::BitBuffer::gadwBitMasks[2]) {
      nSpawnFlags = 8;
    }

    D2UnitStrc* pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, nClassId, eAnimMode, -1, nSpawnFlags);
    if (!pMonster) {
      _bObjColFlag = SPAWN_CanRetrySpawn(nClassId);
      if (!_bObjColFlag) {
        return nullptr;
      }

      pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, nClassId, eAnimMode, 4, nSpawnFlags);
      if (!pMonster) {
        return nullptr;
      }
    }

    _bObjColFlag = D2Common::DATATBLS::MonsterTbls::TXT_MonStats_MonStats2_GetFlagsByBitOffset(nClassId, objCol);
    if (!_bObjColFlag) {
      return pMonster;
    }
    if (nClassId < D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize && nClassId == eD2MonsterClassId::MonsterUnitBarricadedoor1) {
      _bRescueQuestDone = 0;
      UNIT::SUnit::CreateUnit(eD2UnitType::UNIT_OBJECT, OBJKEY(FIREPLACE_GUY), D2Common::Units::GetXPosFromDynamicPathUnit(pMonster), D2Common::Units::GetYPosFromDynamicPathUnit(pMonster), pGame, pRoom, true, 0, _bRescueQuestDone);
      return pMonster;
    }

    int32_t nValidatedClassId = D2Common::DATATBLS::MonsterTbls::ValidateClassId(nClassId);
    if (nValidatedClassId == eD2MonsterClassId::MonsterUnitBarricadedoor2) {
      _bRescueQuestDone = 0;
      UNIT::SUnit::CreateUnit(eD2UnitType::UNIT_OBJECT, OBJKEY(DOOR_BLOCKER), D2Common::Units::GetXPosFromDynamicPathUnit(pMonster), D2Common::Units::GetYPosFromDynamicPathUnit(pMonster), pGame, pRoom, true, 0, _bRescueQuestDone);
    }

    return pMonster;
}

// High-level monster-spawn dispatcher resolving a presets/level "monster code" (nMonCode) into one or more actual monster spawns. If nMonCode indexes past MonStats it is treated as a unique-monster or super-unique index (SPAWN_UniqueMonster). For a plain monster id it applies quest/difficulty class overrides (e.g. Bloody Foothills siege/Nihlathak cases, classIds 0x1F2/0x205/0x1C5/0x211) then spawns via SPAWN_SpawnMonsterWithCollisionObj. For special preset codes it switches: code 2 = roll+spawn a random unique pack for the room's monster region; 3 = champion boss with minions; 4/5/8 = fixed classIds; 10/0xB = swamp/sewer critter by area+difficulty; 0x18/0x1A = act-boss minion groups (normal only); 0x11..0x20 = scripted named/boss spawns (with resurrect/event handling for classIds 0x1B6 etc, setting UNITFLAG_ISRESURRECT). Returns the spawned D2UnitStrc* (or null for group/pack codes and on failure).
// 1.14d mac: 001de3b6
// SPAWN_SanitizeClassId: a monstats class id, or -1 when it is out of range; inlined into its callers.
static inline int SPAWN_SanitizeClassId(int nClassId) {
    if (nClassId < 0 || nClassId >= D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize) {
      return -1;
    }

    return nClassId;
}

D2UnitStrc * __fastcall SpawnMonster(::SGAMEDATA * pGame, D2RoomStrc * pRoom, int32_t nMonCode, int32_t nX, int32_t nY, int32_t nAnimMode) {
    if (nMonCode < 0) {
      return nullptr;
    }

    D2UnitStrc* pMonster = nullptr;
    BOOL bMonStatsId = TRUE;
    if (nMonCode >= D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize) {
      nMonCode -= D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize;
      int nSuperUniques = D2Common::DATATBLS::MonsterTbls::MONSTERTBLS_GetSuperUniquesTxtCount();
      if (nMonCode >= nSuperUniques) {
        nMonCode -= nSuperUniques;
        bMonStatsId = FALSE;
      } else {
        return SPAWN_UniqueMonster(pGame, pRoom, nX, nY, nMonCode);
      }
    }

    eD2LevelId eLevelId = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    if (bMonStatsId == TRUE) {
      switch (static_cast<eD2MonsterClassId>(SPAWN_SanitizeClassId(nMonCode))) {
        case eD2MonsterClassId::MonsterUnitCatapultE:
          if (0 && D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom) == eD2LevelId::LEVEL_BloodyFoothills) {
            nMonCode = SPAWN_SanitizeClassId(0x1f3);
          }
          break;
        case eD2MonsterClassId::MonsterUnitCatapultspotter2:
          if (0 && D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom) == eD2LevelId::LEVEL_BloodyFoothills) {
            nMonCode = SPAWN_SanitizeClassId(0x206);
          }
          break;
      }

      return SPAWN_SpawnMonsterWithCollisionObj(pGame, pRoom, nX, nY, static_cast<eD2MonsterAnimMode>(nAnimMode), nMonCode);
    }

    switch (nMonCode) {
      case 10:
      case 11:
        {
          int16_t nSpawnFlags = 0;
          if (nMonCode == 10) {
            nSpawnFlags = 4;
          }

          int nDifficultySteps = 0;
          switch (eLevelId) {
            case eD2LevelId::LEVEL_SpiderForest:
            case eD2LevelId::LEVEL_GreatMarsh:
            case eD2LevelId::LEVEL_FlayerJungle:
              nDifficultySteps = 1;
              break;
            case eD2LevelId::LEVEL_A3SewersLevel1:
            case eD2LevelId::LEVEL_A3SewersLevel2:
              nDifficultySteps = 2;
              break;
            case eD2LevelId::LEVEL_SwampyPitLevel1:
            case eD2LevelId::LEVEL_SwampyPitLevel2:
            case eD2LevelId::LEVEL_FlayerDungeonLevel1:
            case eD2LevelId::LEVEL_FlayerDungeonLevel2:
            case eD2LevelId::LEVEL_SwampyPitLevel3:
            case eD2LevelId::LEVEL_FlayerDungeonLevel3:
              nDifficultySteps = 0;
              break;
          }

          int nClassId = D2Common::Monsters::MONSTERS::MONSTER_GetMonsterClassByDifficulty(SPAWN_SanitizeClassId(0x105), nDifficultySteps);
          pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, nClassId, static_cast<eD2MonsterAnimMode>(nAnimMode), -1, nSpawnFlags);
          break;
        }
      case 5:
        pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, SPAWN_SanitizeClassId(0x10b), static_cast<eD2MonsterAnimMode>(nAnimMode), -1, 0);
        break;
      case 2:
        {
          D2MonStatsTxt* pMonStatsTxt;
          D2MonsterRegionStrc* pMonsterRegion = Monster::MonsterRegion::ReturnMonsterRegionEntryForLevel(pGame->pMonsterRegion, D2Common::DUNGEON::Dungeon::GetLevelIdFromPopulatedRoom(pRoom));
          int nClassId = SKILLS::SkillItem::MONREGION_RollRandomMonsterType(pGame, pMonsterRegion, pRoom, &pMonStatsTxt, 0, 1);
          if (!pMonStatsTxt) {
            return nullptr;
          }

          SpawnUniquePack(pGame, pRoom, nullptr, nClassId, 0, 0, 0, 1);
          break;
        }
      case 3:
        {
          D2MonStatsTxt* pMonStatsTxt;
          D2MonsterRegionStrc* pMonsterRegion = Monster::MonsterRegion::ReturnMonsterRegionEntryForLevel(pGame->pMonsterRegion, D2Common::DUNGEON::Dungeon::GetLevelIdFromPopulatedRoom(pRoom));
          nMonCode = SKILLS::SkillItem::MONREGION_RollRandomMonsterType(pGame, pMonsterRegion, pRoom, &pMonStatsTxt, 0, 1);
          if (!pMonStatsTxt) {
            return nullptr;
          }

          pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, nMonCode, static_cast<eD2MonsterAnimMode>(nAnimMode), -1, 0);
          if (!pMonster) {
            break;
          }

          MONSTER_AddUniqueModifier(pGame, pMonster, 0x10);
          MONSTER_SetMinionsForBoss(nullptr, nMonCode, pGame, pMonster);
          break;
        }
      case 4:
        pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, 0x10a, static_cast<eD2MonsterAnimMode>(nAnimMode), -1, 0);
        break;
      case 8:
        pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, 0x11c, static_cast<eD2MonsterAnimMode>(nAnimMode), -1, 8);
        break;
      case 0x11:
      case 0x12:
      case 0x16:
      case 0x17:
      case 0x19:
      case 0x1b:
      case 0x1c:
      case 0x1d:
      case 0x1e:
      case 0x1f:
      case 0x20:
        {
          int nMode = nAnimMode;
          int nClassId = 0;
          switch (nMonCode) {
            case 0x11:
              nClassId = 0x13;
              break;
            case 0x12:
              nClassId = 0x3a;
              break;
            case 0x16:
              nClassId = 0x8d;
              break;
            case 0x17:
              nClassId = 0x116;
              break;
            case 0x1d:
              nClassId = 0x1c5;
              nMode = 12;
              break;
            case 0x1e:
              nClassId = eLevelId == eD2LevelId::LEVEL_BloodyFoothills ? 0x211 : 0x1ec;
              nMode = 12;
              break;
            case 0x1f:
              nClassId = 0x20a;
              nMode = 12;
              break;
            case 0x20:
              nClassId = 0x1b6;
              nMode = 12;
              break;
            case 0x19:
            case 0x1b:
            case 0x1c:
              return nullptr;
          }

          nClassId = MONSTER_ValidateSpawnForLevel(D2Common::Monsters::MONSTERS::GetMonsterBaseId(pRoom, D2Common::DATATBLS::MonsterTbls::CheckMonStatId(nClassId)), eLevelId);
          int16_t nSpawnFlags = 0;
          D2MonStatsTxt* pMonStatsTxt = D2Common::DATATBLS::MonsterTbls::TXT_MonStats_GetLine(nClassId);
          if (pMonStatsTxt->aFlagBytes[2] & Fog::BitBuffer::gadwBitMasks[2]) {
            nSpawnFlags = 8;
          }

          pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, nClassId, static_cast<eD2MonsterAnimMode>(nMode), -1, nSpawnFlags);
          if (!pMonster) {
            pMonster = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, nClassId, static_cast<eD2MonsterAnimMode>(nMode), 4, nSpawnFlags);
            if (!pMonster) {
              break;
            }
          }

          if (D2Common::DATATBLS::MonsterTbls::ValidateClassId(nClassId) == eD2MonsterClassId::MonsterUnitProwlingDead) {
            int nEventFrame = D2Common::Seed::UNIT_GetModuloFromSeed(&pMonster->sSeed, 50) + pGame->dwGameFrame + 250;
            GAME::Event::SetEvent(pGame, pMonster, 7, nEventFrame, 0, 0);
          }

          if (pMonster && nMode == 12) {
            pMonster->eUnitFlags |= eD2UnitFlags::UNITFLAG_ISRESURRECT;
          }
          break;
        }
      case 0x18:
      case 0x1a:
        {
          if (pGame->nDifficulty > 0) {
            return nullptr;
          }

          int nClassId = 0;
          switch (nMonCode) {
            case 0x18:
              nClassId = eLevelId == eD2LevelId::LEVEL_BloodyFoothills ? 0x211 : 0x1ec;
              break;
            case 0x1a:
              nClassId = 0x1c5;
              break;
          }

          nClassId = D2Common::Monsters::MONSTERS::GetMonsterBaseId(pRoom, D2Common::DATATBLS::MonsterTbls::CheckMonStatId(nClassId));
          MONSTER_SpawnMonsterGroup(pGame, pRoom, nClassId, nX, nY);
          break;
        }
    }

    return pMonster;
}

static BOOL MONSTER_CanSpawnInRoom(D2RoomStrc * pRoom, ::SGAMEDATA * pGame) {
    eD2LevelId eLevelId = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    D2MonsterRegionStrc* pMonsterRegion = Monster::MonsterRegion::ReturnMonsterRegionEntryForLevel(pGame->pMonsterRegion, eLevelId);
    if (!pMonsterRegion) {
      return 0;
    }

    pMonsterRegion->nRoomsCount++;
    eLevelId = D2Common::DUNGEON::Dungeon::GetLevelIdFromPopulatedRoom(pRoom);
    if (eLevelId == eD2LevelId::LEVEL_None) {
      return 0;
    }
    if (pMonsterRegion->nLevelRoomsCount < 0) {
      int32_t nLevelRoomCount;
      nLevelRoomCount = D2Common::DUNGEON::Dungeon::GetNumberOfPopulatedRoomsInLevel(pGame->pAct[pMonsterRegion->nAct], eLevelId);
      pMonsterRegion->nLevelRoomsCount = nLevelRoomCount;
    }
    if (!pMonsterRegion->nMonsterDensity) {
      return 0;
    }
    if (!pMonsterRegion->nLevelRoomsCount) {
      return 0;
    }

    eLevelId = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    return 1;
}

BOOL __fastcall CheckIfBaseIsFallenOrScarabAndSet(int32_t nMonstatId) {
    const int32_t nBaseId = D2Common::DATATBLS::MonsterTbls::ValidateClassIdInline(D2Common::DATATBLS::MonsterTbls::TXT_MonStats_GetBaseIdInline(nMonstatId));
    return nBaseId == eD2MonsterClassId::MonsterUnitFallen || nBaseId == eD2MonsterClassId::MonsterUnitDungSoldier;
}

// redivivus: TRUE when the time of day of the act pRoom's level is in is night (period 2).
static BOOL MONSTER_IsNightInRoom(::SGAMEDATA * pGame, D2RoomStrc * pRoom) {
    const eD2LevelId eLevel = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    const int32_t nAct = static_cast<int32_t>(D2Common::Drlg::GetActNoFromLevelNumber(eLevel));
    if (nAct < 0 || nAct >= 5 || !pGame->pAct[nAct]) {
      return FALSE;
    }

    return D2Common::Environment::DRLGENV_GetPeriodOfDayFromAct(pGame->pAct[nAct], nullptr) == 2;
}

static int32_t MONSTER_GetPoolBaseId(int32_t nClassId) {
    if (nClassId < 0 || nClassId >= D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize) {
      return nClassId;
    }

    return D2Common::ITEMS::Items::sgptDataTable->pTxtMonStats[nClassId].BaseId;
}

// redivivus: the NocMon (bNight) or DiuMon pool of a level for the difficulty of the game: the normal columns on Normal, nNocMon / nDiuMon on Nightmare and Hell.
static const short * MONSTER_GetPhasePool(::SGAMEDATA * pGame, D2LevelsTxt * pLevelsTxt, BOOL bNight, int32_t * pnCount) {
    if (pGame->nDifficulty > 0) {
      *pnCount = bNight ? pLevelsTxt->nValidNNocMonCount : pLevelsTxt->nValidNDiuMonCount;
      return bNight ? pLevelsTxt->nNocMon : pLevelsTxt->nDiuMon;
    }

    *pnCount = bNight ? pLevelsTxt->nValidNocMonCount : pLevelsTxt->nValidDiuMonCount;
    return bNight ? pLevelsTxt->NocMon : pLevelsTxt->DiuMon;
}

BOOL __fastcall MONSTER_IsWrongPhaseMonster(::SGAMEDATA * pGame, D2RoomStrc * pRoom, int32_t nClassId) {
    if (!pRoom) {
      return FALSE;
    }

    D2LevelsTxt* pLevelsTxt = D2Common::DATATBLS::LvlTbls::TXT_Levels_GetLine(D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom));
    if (!pLevelsTxt) {
      return FALSE;
    }

    // The pool that is asleep right now.
    const BOOL bNight = MONSTER_IsNightInRoom(pGame, pRoom);
    int32_t nCount = 0;
    const short* pPool = MONSTER_GetPhasePool(pGame, pLevelsTxt, !bNight, &nCount);
    const int32_t nBaseId = MONSTER_GetPoolBaseId(nClassId);
    for (int32_t i = 0; i < nCount; i++) {
      if (MONSTER_GetPoolBaseId(pPool[i]) == nBaseId) {
        return TRUE;
      }
    }

    return FALSE;
}

int32_t __fastcall MONSTER_GetRespawnFrames(D2RoomStrc * pRoom) {
    D2LevelsTxt* pLevelsTxt = pRoom ? D2Common::DATATBLS::LvlTbls::TXT_Levels_GetLine(D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom)) : nullptr;
    if (!pLevelsTxt || pLevelsTxt->RespawnTime <= 0) {
      return 0;
    }

    return pLevelsTxt->RespawnTime * 25;
}

// redivivus: rolls a monster from the pool of the current time of day (NocMon by night, DiuMon by day) against the always awake types of the region, weighted by Rarity. Returns the class id and its MonStats line, or -1 if the roll went to the region's own types.
static int32_t MONSTER_RollPhaseClassId(::SGAMEDATA * pGame, D2RoomStrc * pRoom, D2MonsterRegionStrc * pMonsterRegion, D2MonStatsTxt * * ppMonStatLine) {
    D2LevelsTxt* pLevelsTxt = D2Common::DATATBLS::LvlTbls::TXT_Levels_GetLine(D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom));
    if (!pLevelsTxt) {
      return -1;
    }

    const BOOL bNight = MONSTER_IsNightInRoom(pGame, pRoom);
    int32_t nCount = 0;
    const short* pPool = MONSTER_GetPhasePool(pGame, pLevelsTxt, bNight, &nCount);
    const int32_t nMonStatsCount = D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize;
    int32_t nPhaseRarity = 0;
    for (int32_t i = 0; i < nCount; i++) {
      const int32_t nPoolId = pPool[i];
      if (nPoolId >= 0 && nPoolId < nMonStatsCount) {
        const int32_t nRarity = D2Common::ITEMS::Items::sgptDataTable->pTxtMonStats[nPoolId].Rarity;
        nPhaseRarity += nRarity > 0 ? nRarity : 1;
      }
    }

    if (nPhaseRarity <= 0) {
      return -1;
    }

    const int32_t nRegionRarity = pMonsterRegion->nCounter > 0 ? pMonsterRegion->nTotalRarity : 0;
    int32_t nRoll = (int32_t)(D2_SeedRoll(&pGame->pGameSeed) % (uint32_t)(nRegionRarity + nPhaseRarity));
    if (nRoll < nRegionRarity) {
      return -1;
    }

    nRoll -= nRegionRarity;
    for (int32_t i = 0; i < nCount; i++) {
      const int32_t nPoolId = pPool[i];
      if (nPoolId < 0 || nPoolId >= nMonStatsCount) {
        continue;
      }

      const int32_t nRarity = D2Common::ITEMS::Items::sgptDataTable->pTxtMonStats[nPoolId].Rarity;
      const int32_t nWeight = nRarity > 0 ? nRarity : 1;
      if (nRoll < nWeight) {
        const int32_t nClassId = D2Common::Monsters::MONSTERS::GetMonsterBaseId(pRoom, D2Common::DATATBLS::MonsterTbls::CheckMonStatId(nPoolId));
        if (nClassId < 0 || nClassId >= nMonStatsCount) {
          return -1;
        }

        *ppMonStatLine = D2Common::ITEMS::Items::sgptDataTable->pTxtMonStats + nClassId;
        return nClassId;
      }

      nRoll -= nWeight;
    }

    return -1;
}

// Server-side: populates a freshly-loaded room with monsters per the level's MonsterRegion density. Clamps the region monster density to 10000, then walks the room's coord-list nodes; for each spawnable rect it computes density slots ((w/3)*(h/3)) and rolls the game seed per slot against density. On a hit it rolls a random monster type (MONREGION_RollRandomMonsterType) and spawns either a unique pack (SpawnUniquePack + boss minions), a formation (SPAWN_SpawnMonsterFormation), or a normal group with minions (SPAWN_SpawnMonsterWithMinions, group size from MonStats MinGrp/MaxGrp, gated by sparsePopulate roll). Increments the region's nRoomsWithMonsters if anything spawned. Mutates pGame->pGameSeed.
// 1.14d mac: 001df152
static void MONSTER_SpawnRoomMonstersRolled(::SGAMEDATA * pGame, D2RoomStrc * pRoom) {
    if (!MONSTER_CanSpawnInRoom(pRoom, pGame)) {
      return;
    }

    D2RoomCoordListStrc* pCoordList = D2Common::DUNGEON::Dungeon::GetCoordList(pRoom);
    if (!pCoordList) {
      return;
    }

    D2MonsterRegionStrc* pMonsterRegion = Monster::MonsterRegion::ReturnMonsterRegionEntryForLevel(pGame->pMonsterRegion, D2Common::DUNGEON::Dungeon::GetLevelIdFromPopulatedRoom(pRoom));
    pMonsterRegion->nMonsterDensity = pMonsterRegion->nMonsterDensity > 10000 ? 10000 : pMonsterRegion->nMonsterDensity;

    BOOL bDidSpawn = FALSE;
    while (pCoordList) {
      if (pCoordList->nIndex && !pCoordList->bNode) {
        RECT sRoomRect;
        CopyRect(&sRoomRect, &pCoordList->pRect);
        if (sRoomRect.left || sRoomRect.right) {
          D2Common::Drlg::Transform::CoordsRoomToWorld((int32_t*)&sRoomRect.left, (int32_t*)&sRoomRect.top);
          D2Common::Drlg::Transform::CoordsRoomToWorld((int32_t*)&sRoomRect.right, (int32_t*)&sRoomRect.bottom);
          for (int nSlots = (sRoomRect.right - sRoomRect.left) / 3 * ((sRoomRect.bottom - sRoomRect.top) / 3); nSlots > 0; nSlots--) {
            if ((int)(D2_SeedRoll(&pGame->pGameSeed) % 100000) <= pMonsterRegion->nMonsterDensity) {
              D2MonStatsTxt* pMonStatLine = nullptr;
              int nClassId = MONSTER_RollPhaseClassId(pGame, pRoom, pMonsterRegion, &pMonStatLine);
              if (nClassId < 0) {
                nClassId = SKILLS::SkillItem::MONREGION_RollRandomMonsterType(pGame, pMonsterRegion, pRoom, &pMonStatLine, 0x14, 0);
              }
              if (!pMonStatLine) {
                return;
              }

              int nSpawnType = SKILLS::SkillItem::MONSTERREGION_CheckSpawnDensity(pMonsterRegion, pRoom);
              if (nSpawnType == 1) {
                nSpawnType = 2;
              }

              BOOL bSpawned = FALSE;
              switch (nSpawnType) {
                case 0: {
                  const int nUniqueClassId = SKILLS::SkillItem::MONREGION_RollRandomMonsterType(pGame, pMonsterRegion, pRoom, &pMonStatLine, 0, 1);
                  D2UnitStrc* pBoss = SpawnUniquePack(pGame, pRoom, pCoordList, nUniqueClassId, 1, 0, 0, 1);
                  if (pBoss) {
                    MONSTER_SetMinionsForBoss(pCoordList, nUniqueClassId, pGame, pBoss);
                    bSpawned = TRUE;
                  }
                  break;
                }
                case 1:
                  bSpawned = SPAWN_SpawnMonsterFormation(pGame, pRoom, nClassId, SKILLS::SkillItem::RollRoomSeed(pRoom));
                  break;
                default: {
                  uint8_t nMinGrp = 1;
                  uint8_t nMaxGrp = 1;
                  if (!CheckIfBaseIsFallenOrScarabAndSet(nClassId)) {
                    nMinGrp = pMonStatLine->MinGrp;
                    nMaxGrp = pMonStatLine->MaxGrp;
                  }
                  if (!pMonStatLine->sparsePopulate || (int)(D2_SeedRoll(&pGame->pGameSeed) % 100) <= pMonStatLine->sparsePopulate) {
                    if (SPAWN_SpawnMonsterWithMinions(pGame, pRoom, pCoordList, nMinGrp, nMaxGrp, nClassId)) {
                      bSpawned = TRUE;
                    }
                  }
                  break;
                }
              }

              if (bSpawned) {
                bDidSpawn = TRUE;
              }
            }
          }
        }
      }

      pCoordList = pCoordList->pNext;
    }

    if (bDidSpawn) {
      pMonsterRegion->nRoomsWithMonsters++;
    }
}

// Initializes a wandering monster in pRoom for the given level. Looks up act-specific wandering monster params (gaActWanderingMonsterParams), picks a random class ID from the act's pool using the room seed, finds a valid position, spawns the monster as Neutral, registers it in the game target table (slot 8), and increments pMonsterRegion->nMonsterCounter. No-ops if act >= 5 or the monster count param is 0.
static void __stdcall MONSTER_InitWanderingMonsterRegion(D2MonsterRegionStrc * pMonsterRegion, ::SGAMEDATA * pGame, D2LevelsTxt * pLevelsTxt, D2RoomStrc * pRoom) {
    // Static local variables (originally global data)
    static int gaWanderingMonsterClassIds[1] = { 0x10e }; D2_STATIC_GUARD(gaWanderingMonsterClassIds, "D2Game::Monsters::Spawn::MONSTER_InitWanderingMonsterRegion::gaWanderingMonsterClassIds");
    static int8_t gaActWanderingMonsterParams[5][2] = {
    { '\x00', '\x01' },
    { '\x00', '\x00' },
    { '\x00', '\x00' },
    { '\x00', '\x00' },
    { '\x00', '\x00' }
}; D2_STATIC_GUARD(gaActWanderingMonsterParams, "D2Game::Monsters::Spawn::MONSTER_InitWanderingMonsterRegion::gaActWanderingMonsterParams");

    D2SeedStrc* pSeed;
    int32_t nX;
    int32_t nY;
    uint8_t byAct = pLevelsTxt->Act;
    if (byAct >= 5) {
      return;
    }

    uint32_t nPoolSize = (uint8_t)gaActWanderingMonsterParams[byAct][1];  // steer-ok: the original reads the pool size before the pool start
    uint32_t nPoolStart = (uint8_t)gaActWanderingMonsterParams[byAct][0];
    if (!nPoolSize) {
      return;
    }
    if (pRoom) {
      pSeed = &pRoom->sSeed;
    } else {
      pSeed = 0;
    }

    uint32_t nWanderingClassId = gaWanderingMonsterClassIds[D2Common::Seed::UNIT_GetModuloFromSeed(pSeed, nPoolSize) + nPoolStart];
    BOOL bFoundPos = SPAWN_FindRandomPositionForMonster(pGame, pRoom, nullptr, nWanderingClassId, &nX, &nY, 0);
    if (!bFoundPos) {
      return;
    }

    D2UnitStrc* pUnit = Monster::Create::SpawnMonsterAtRoomPos(pGame, pRoom, nX, nY, nWanderingClassId, eD2MonsterAnimMode::Neutral, -1, 0);
    if (!pUnit) {
      return;
    }

    GAME::Targets::AddNodeToTable(pGame, pUnit, nullptr, 8);
    pMonsterRegion->nMonsterCounter++;
}

static void __stdcall MONSTER_InitWanderingForLevel(::SGAMEDATA * pGame, eD2LevelId eLevel, D2RoomStrc * pRoom, D2LevelsTxt * pLevelsTxt) {
    D2SeedStrc* pRoomSeed = pRoom ? &pRoom->sSeed : 0;
    uint32_t seedRolled = D2_SeedRoll(pRoomSeed);
    if ((int)(seedRolled % 100) >= 3) {
      return;
    }

    D2MonsterRegionStrc* pMonsterRegion = Monster::MonsterRegion::ReturnMonsterRegionEntryForLevel(pGame->pMonsterRegion, eLevel);
    if (pMonsterRegion->nMonsterCounter >= 3) {
      return;
    }

    MONSTER_InitWanderingMonsterRegion(pMonsterRegion, pGame, pLevelsTxt, pRoom);
}

// 1.14d mac: 001df94d
void __fastcall MONSTER_TrySpawnWanderingMonster(::SGAMEDATA * pGame, D2RoomStrc * pRoom) {
    if ((D2_SeedRoll(pRoom ? &pRoom->sSeed : nullptr) & 0x7fff) || pRoom->nClientsCount) {
      return;
    }

    eD2LevelId eLevel = D2Common::DUNGEON::Dungeon::DRLGROOM_GetLevelIdFromRoom(pRoom);
    D2LevelsTxt* pLevelsTxt = D2Common::DATATBLS::LvlTbls::TXT_Levels_GetLine(eLevel);
    if (pLevelsTxt->MonWndr && pLevelsTxt->MonDen) {
      MONSTER_InitWanderingForLevel(pGame, eLevel, pRoom, pLevelsTxt);
    }
}

void __fastcall MONSTER_SpawnRoomMonsters(::SGAMEDATA * pGame, D2RoomStrc * pRoom) {
    Monster::Create::MONSTER_SetRolledSpawn(1);
    MONSTER_SpawnRoomMonstersRolled(pGame, pRoom);
    Monster::Create::MONSTER_SetRolledSpawn(0);
}

// redivivus: the number of monsters the density of pRoom's level asks the room to hold: the density roll per 3 x 3 slot of each spawnable rect, times the average group size of the region's types.
static int32_t MONSTER_GetExpectedRoomMonsters(D2RoomStrc * pRoom, D2MonsterRegionStrc * pMonsterRegion) {
    D2RoomCoordListStrc* pCoordList = D2Common::DUNGEON::Dungeon::GetCoordList(pRoom);
    int32_t nSlots = 0;
    for (; pCoordList; pCoordList = pCoordList->pNext) {
      if (pCoordList->nIndex && !pCoordList->bNode) {
        RECT sRoomRect;
        CopyRect(&sRoomRect, &pCoordList->pRect);
        if (sRoomRect.left || sRoomRect.right) {
          D2Common::Drlg::Transform::CoordsRoomToWorld((int32_t*)&sRoomRect.left, (int32_t*)&sRoomRect.top);
          D2Common::Drlg::Transform::CoordsRoomToWorld((int32_t*)&sRoomRect.right, (int32_t*)&sRoomRect.bottom);
          nSlots += (sRoomRect.right - sRoomRect.left) / 3 * ((sRoomRect.bottom - sRoomRect.top) / 3);
        }
      }
    }

    int32_t nGroupSize = 0;
    int32_t nTypes = 0;
    for (int32_t i = 0; i < pMonsterRegion->nCounter && i < 13; i++) {
      const int32_t nClassId = pMonsterRegion->pMonData[i].nClassId;
      if (nClassId >= 0 && nClassId < D2Common::ITEMS::Items::sgptDataTable->nTxtMonStatsSize) {
        const D2MonStatsTxt* pMonStatsTxt = D2Common::ITEMS::Items::sgptDataTable->pTxtMonStats + nClassId;
        nGroupSize += (pMonStatsTxt->MinGrp + pMonStatsTxt->MaxGrp + 1) / 2;
        nTypes++;
      }
    }

    nGroupSize = nTypes ? nGroupSize / nTypes : 1;
    const int32_t nDensity = pMonsterRegion->nMonsterDensity > 10000 ? 10000 : pMonsterRegion->nMonsterDensity;
    const int32_t nExpected = nSlots * nDensity / 100000 * (nGroupSize > 1 ? nGroupSize : 1);
    return nExpected > 0 ? nExpected : (nSlots > 0 && nDensity > 0 ? 1 : 0);
}

static BOOL MONSTER_IsRoomWatched(D2RoomStrc * pRoom) {
    if (pRoom->nClientsCount) {
      return TRUE;
    }

    for (uint32_t i = 0; i < pRoom->nRoomListCount; i++) {
      if (pRoom->ppRoomList[i]->nClientsCount) {
        return TRUE;
      }
    }

    return FALSE;
}

static void MONSTER_TrickleRespawnRoom(::SGAMEDATA * pGame, D2RoomStrc * pRoom) {
    const int32_t nRespawnFrames = MONSTER_GetRespawnFrames(pRoom);
    if (!nRespawnFrames || !(pRoom->eFlags & 1) || MONSTER_IsRoomWatched(pRoom)) {
      return;
    }

    // One check per 100 frames: the chance that a missing group comes back in this check is 100 / RespawnTime frames.
    if (nRespawnFrames > 100 && D2_SeedRoll(&pGame->pGameSeed) % (uint32_t)nRespawnFrames >= 100) {
      return;
    }

    D2MonsterRegionStrc* pMonsterRegion = Monster::MonsterRegion::ReturnMonsterRegionEntryForLevel(pGame->pMonsterRegion, D2Common::DUNGEON::Dungeon::GetLevelIdFromPopulatedRoom(pRoom));
    if (!pMonsterRegion || !pMonsterRegion->nMonsterDensity) {
      return;
    }

    const int32_t nExpected = MONSTER_GetExpectedRoomMonsters(pRoom, pMonsterRegion);
    int32_t nAlive = 0;
    for (D2UnitStrc* pUnit = pRoom->pUnitList; pUnit; pUnit = pUnit->pRoomNext) {
      if (pUnit->eUnitType == eD2UnitType::UNIT_MONSTER && (pUnit->eUnitFlagsEx & eD2UnitFlagsEx::UNITFLAGEX_ROLLEDSPAWN) && !UNIT::SUnit::CheckForModeZeroDeath(pUnit)) {
        nAlive++;
      }
    }

    if (nAlive >= nExpected) {
      return;
    }

    // A random spawnable rect of the room.
    int32_t nRects = 0;
    D2RoomCoordListStrc* pCoordList = D2Common::DUNGEON::Dungeon::GetCoordList(pRoom);
    for (D2RoomCoordListStrc* pIter = pCoordList; pIter; pIter = pIter->pNext) {
      if (pIter->nIndex && !pIter->bNode && (pIter->pRect.left || pIter->pRect.right)) {
        nRects++;
      }
    }

    if (!nRects) {
      return;
    }

    int32_t nPick = (int32_t)(D2_SeedRoll(&pGame->pGameSeed) % (uint32_t)nRects);
    for (; pCoordList; pCoordList = pCoordList->pNext) {
      if (pCoordList->nIndex && !pCoordList->bNode && (pCoordList->pRect.left || pCoordList->pRect.right) && nPick-- == 0) {
        break;
      }
    }

    if (!pCoordList) {
      return;
    }

    D2MonStatsTxt* pMonStatLine = nullptr;
    int32_t nClassId = MONSTER_RollPhaseClassId(pGame, pRoom, pMonsterRegion, &pMonStatLine);
    if (nClassId < 0) {
      nClassId = SKILLS::SkillItem::MONREGION_RollRandomMonsterType(pGame, pMonsterRegion, pRoom, &pMonStatLine, 0x14, 0);
    }
    if (!pMonStatLine) {
      return;
    }

    uint8_t nMinGrp = 1;
    uint8_t nMaxGrp = 1;
    if (!CheckIfBaseIsFallenOrScarabAndSet(nClassId)) {
      nMinGrp = pMonStatLine->MinGrp;
      nMaxGrp = pMonStatLine->MaxGrp;
    }

    Monster::Create::MONSTER_SetRolledSpawn(1);
    SPAWN_SpawnMonsterWithMinions(pGame, pRoom, pCoordList, nMinGrp, nMaxGrp, nClassId);
    Monster::Create::MONSTER_SetRolledSpawn(0);
}

void __fastcall MONSTER_TrickleRespawn(::SGAMEDATA * pGame) {
    for (int32_t nAct = 0; nAct < 5; nAct++) {
      if (!pGame->pAct[nAct]) {
        continue;
      }

      for (D2RoomStrc* pRoom = D2Common::DUNGEON::Dungeon::DRLGROOM_GetRoomFromAct(pGame->pAct[nAct]); pRoom; pRoom = pRoom->pDrlgRoomNext) {
        MONSTER_TrickleRespawnRoom(pGame, pRoom);
      }
    }
}

static void * keep_0054e260 = (0 ? (MONSTER_SpawnUniquePackInRoom(*(D2RoomStrc * *)0, *(::SGAMEDATA * *)0, *(D2RoomCoordListStrc * *)0, *(uint32_t *)0), (void *)0) : (void *)0);

} // namespace D2Game::Monsters::Spawn
