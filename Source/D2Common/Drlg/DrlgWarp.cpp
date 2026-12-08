#include "Source/D2Common/Drlg/DrlgWarp.h"
#include "Source/D2Common/Drlg/D2DrlgLevelStrc.h"
#include "Source/D2Common/Drlg/DrlgRoom.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Common/DataTbls/LvlTbls.h"
#include "Source/D2Common/Drlg/D2DrlgActWarpsInfoStrc.h"
#include "Source/D2Common/Drlg/D2DrlgCoordsStrc.h"
#include "Source/D2Common/Drlg/D2DrlgOrthStrc.h"
#include "Source/D2Common/Drlg/D2DrlgStrc.h"
#include "Source/D2Common/Drlg/D2DrlgTileDataStrc.h"
#include "Source/D2Common/Drlg/Drlg.h"
#include "Source/D2Common/Drlg/DrlgLogic.h"
#include "Source/D2Common/Drlg/OutPlace.h"
#include "Source/D2Common/Drlg/OutRoom.h"
#include "Source/D2Common/Drlg/Preset.h"
#include "Source/D2Common/Drlg/RoomTile.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/Fog/Fog.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


#ifndef D2_ALLOC_POOL_AT
#define D2_ALLOC_POOL_AT(pPool, size, szFile, nLine) Fog::Memory::AllocServerMemory((pPool), (size), (szFile), (nLine), 0)
#endif

#ifndef D2_NEW_POOL_AT
#define D2_NEW_POOL_AT(pPool, T, szFile, nLine) ((T*)D2_ALLOC_POOL_AT((pPool), sizeof(T), (szFile), (nLine)))
#endif

#ifndef D2_FREE_POOL_AT
#define D2_FREE_POOL_AT(pPool, p, szFile, nLine) Fog::Memory::FreeServerMemory((pPool), (p), (szFile), (nLine), 0)
#endif

#ifndef D2_REALLOC_POOL_AT
#define D2_REALLOC_POOL_AT(pPool, p, size, szFile, nLine) Fog::Memory::ReAllocServerMemory((pPool), (p), (size), (szFile), (nLine), 0)
#endif


namespace D2Common::Drlg::DrlgRoom {

// Returns warp-id array for a level. Prefer pDrlg->pWarpsInfo override list; otherwise use LevelDefs.txt Warp[]. Halts if warps list exists but lacks terminator.
// 1.14d mac: 00151356
int * __fastcall DRLGACTMISC_GetWarpsIdIfExists(D2DrlgStrc * pDrlg, eD2LevelId eLevel) {
    D2LevelDefsTxt* pLevelDefs;
    D2DrlgActWarpsInfoStrc* pWarpsInfo = pDrlg->pWarpsInfo;
    while (true) {
      if (!pWarpsInfo) {
        pLevelDefs = DATATBLS::LvlTbls::TXT_LevelDefs_GetLine(eLevel);
        return pLevelDefs->Warp;
      }
      if (pWarpsInfo->nLevelId == LEVEL_None) {
        break;
      }
      if (eLevel == pWarpsInfo->nLevelId) {
        return pWarpsInfo->nWarpId;
      }

      pWarpsInfo = pWarpsInfo->pNext;
    }

    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x1a2);
    exit(-1);
}

// The warp-id array of the level.
inline int * __fastcall DRLGLEVEL_GetWarpsIdInline(D2DrlgLevelStrc * pLevel) {
    return DRLGACTMISC_GetWarpsIdIfExists(pLevel->pDrlg, static_cast<eD2LevelId>(pLevel->eD2LevelId));
}

} // namespace D2Common::Drlg::DrlgRoom

namespace D2Common::Drlg::DrlgWarp {

// Gets the warp destination level ID from the vis/warp array at the given warp index for a level.
int __fastcall DRLGWARP_GetWarpDestinationFromArray(D2DrlgLevelStrc * pLevel, uint8_t nWarpIndex) {
    int* pWarpIdArray = DrlgRoom::DRLGLEVEL_GetWarpsIdInline(pLevel);
    return pWarpIdArray[nWarpIndex];
}

} // namespace D2Common::Drlg::DrlgWarp

namespace D2Common::Drlg::DrlgRoom {

// Fetches warp-id array for level and calls TXT_LvlWarp_Setup(warpId, nDirection). Return value appears to be warpId (decompiler shows uninitialized temp).
D2LvlWarpTxt * __fastcall DRLGLEVEL_GetWarpsIdIfExistsAndSetup(D2DrlgLevelStrc * pLevel, uint8_t nIdIndex, uint8_t nDirection)
{
    int* pWarpIdArray = DRLGLEVEL_GetWarpsIdInline(pLevel);
    int nWarpId = pWarpIdArray[nIdIndex];
    return DATATBLS::LvlTbls::TXT_LvlWarp_Setup(nWarpId, nDirection);
}

// Returns the D2LvlWarpTxt record of the warp node whose Id matches the warp unit's class id, or NULL if the node is disabled.
D2LvlWarpTxt * __fastcall DRLGROOM_GetLvlWarpTxtForWarpUnit(D2RoomExStrc * pRoomEx, D2UnitStrc * pUnit) {
    uint32_t nClassId;
    D2DrlgRoomExRoomTileNodeStrc* pTileGrid = pRoomEx->pRoomTileNodes;
    if (!pUnit) {
      nClassId = -1;
    } else {
      nClassId = pUnit->nClassId;
    }

    while (pTileGrid) {
      if (pTileGrid->pLvlWarpTxt->Id == (uint8_t)nClassId) {
        if (!pTileGrid->bEnabled) {
          return nullptr;
        }

        return pTileGrid->pLvlWarpTxt;
      }

      pTileGrid = pTileGrid->pRoomTileNext;
    }

    return nullptr;
}

// Finds the Nth occurrence of a level ID in the vis array. Used to resolve which vis slot corresponds to a specific warp when multiple warps connect to the same level.
static D2_INLINE int DRLGWARP_FindNthVisEntryForLevel(D2DrlgStrc * pDrlg, eD2LevelId eLevelIdVis, eD2LevelId eLevelId, int nOccurrenceIndex) {
    int* pVisArray = DRLGWARP_GetVisArrayFromLevelId(pDrlg, eLevelIdVis);
    int nMatchCount = 0;
    for (uint8_t nVisIndex = 0; nVisIndex < 8; nVisIndex++) {
      if (pVisArray[nVisIndex] == eLevelId) {
        if (nMatchCount == nOccurrenceIndex) {
          return nVisIndex;
        }

        nMatchCount++;
      }
    }

    return -1;
}

static inline D2RoomExStrc * DRLGLEVEL_FindRoomExWithWarpSlotInline(D2DrlgLevelStrc * pLevel, int nVisSlot) {
    int nWarpFlag = 1 << (nVisSlot + 4);
    for (D2RoomExStrc* pRoomEx = pLevel->pRoomExFirst; pRoomEx; pRoomEx = pRoomEx->pRoomExNext) {
      if (pRoomEx->eRoomExFlags & nWarpFlag) {
        return pRoomEx;
      }
    }

    return nullptr;
}

} // namespace D2Common::Drlg::DrlgRoom

namespace D2Common::Drlg::DrlgWarp {

} // namespace D2Common::Drlg::DrlgWarp

namespace D2Common::Drlg::DrlgRoom {

static void * keep_0066af10 = (0 ? (DRLGLEVEL_GetWarpsIdInline(*(D2DrlgLevelStrc * *)0), (void *)0) : (void *)0);
static void * keep_0066afb0 = (0 ? (DRLGWARP_FindNthVisEntryForLevel(*(D2DrlgStrc * *)0, *(eD2LevelId *)0, *(eD2LevelId *)0, *(int *)0), (void *)0) : (void *)0);
static void * keep_0066aff0 = (0 ? (DRLGLEVEL_FindRoomExWithWarpSlotInline(*(D2DrlgLevelStrc * *)0, *(int *)0), (void *)0) : (void *)0);

} // namespace D2Common::Drlg::DrlgRoom
