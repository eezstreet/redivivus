#include "Source/D2Common/Waypoints.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/DataTbls/ObjectTbls.h"
#include "Source/D2Common/Drlg/Drlg.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/d2_pool.h"

// Redivivus: the waypoints of the game are the rows of Waypoints.txt. A waypoint is a row, not a level: one level can hold several
// waypoints, and each act has five tabs of them. The row number is the bit of the waypoint in the saved waypoint mask.
static D2WaypointsTxt * sgpTxtWaypoints = 0;
static int nTxtWaypointsSize = 0;
static D2TxtLinkStrc * sgpTxtWaypointsLink = 0;

namespace D2Common::Waypoints {

// The name link of the table. Objects.txt (Waypoint) names its rows through it.
D2TxtLinkStrc * * __stdcall GetWaypointsLink() {
    return &sgpTxtWaypointsLink;
}

// Compiles Waypoints.txt. Must run before Objects.txt, which links to it by name.
void __fastcall TXT_AllocTxt_waypoints(D2PoolManagerStrc * pMemory) {
    //@file waypoints | Waypoints.txt | This file lists the waypoints of the game. Each row is one waypoint, and the order of the rows is the order of the waypoints in the waypoint menu. A waypoint menu shows only the waypoints of the act the player is in. There are five tabs per act, with up to nine waypoints on each. The row number of a waypoint is also its bit in the waypoint mask of a character (at most 256 rows), so removing or moving a row changes what existing characters have found. The first row is always found. A waypoint object is tied to its row by the Waypoint column of Objects.txt; an object that has none belongs to the first row of the level it stands in.
    D2BinFieldInputStrc aWaypoints[5] = {
      {"Id", eD2BinFieldInputType::FIELDTYPE_NAME_I_WORD, 0, 0x00, &sgpTxtWaypointsLink}, //@ A name for the waypoint. Objects.txt names it in its Waypoint column. It must be different for every row, and at most 31 characters.
      {"Level", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x04, 0}, //@ The level the waypoint is in. The act of the waypoint is the act of the level. | ref levels.Id
      {"Tab", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x08, 0}, //@ The tab of the waypoint menu the waypoint is listed on, from 0 to 4.
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3f, 0x0c, 0}, //@ The string table key of the name that is shown in the waypoint menu. Empty = the name of the level.
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtWaypointsLink = Fog::Src::Excel::STRUCT_CreateTxtLinkStrc(".\\WayPoint\\Waypoint.cpp", 0x20);
    sgpTxtWaypoints = (D2WaypointsTxt*)D2Common::DATATBLS::DataTbls::CompileTxt(pMemory, "waypoints", aWaypoints, &nTxtWaypointsSize, sizeof(D2WaypointsTxt));
    if (nTxtWaypointsSize > D2_MAX_WAYPOINTS) {
      nTxtWaypointsSize = D2_MAX_WAYPOINTS;
    }

    for (int32_t i = 0; i < nTxtWaypointsSize; i++) {
      D2WaypointsTxt* pRow = &sgpTxtWaypoints[i];
      if (pRow->nTab < 0) {
        pRow->nTab = 0;
      } else if (pRow->nTab >= D2_WAYPOINT_TABS) {
        pRow->nTab = D2_WAYPOINT_TABS - 1;
      }
    }
}

void __stdcall TXT_FreeTxt_Waypoints() {
    if (sgpTxtWaypoints) {
      D2Common::DATATBLS::DataTbls::UnloadBin(sgpTxtWaypoints);
    }

    if (sgpTxtWaypointsLink) {
      Fog::Src::Excel::STRUCT_FreeTxtLink(sgpTxtWaypointsLink);
    }

    sgpTxtWaypoints = 0;
    sgpTxtWaypointsLink = 0;
    nTxtWaypointsSize = 0;
}

int32_t __stdcall GetWaypointCount() {
    return nTxtWaypointsSize;
}

D2WaypointsTxt * __stdcall GetWaypointLine(int32_t nWaypointId) {
    if (nWaypointId < 0 || nWaypointId >= nTxtWaypointsSize) {
      return nullptr;
    }

    return &sgpTxtWaypoints[nWaypointId];
}

// The waypoint of a level, the first row of the level, or -1.
int32_t __stdcall FindFirstWaypointOfLevel(eD2LevelId eLevel) {
    for (int32_t i = 0; i < nTxtWaypointsSize; i++) {
      if (sgpTxtWaypoints[i].nLevel == static_cast<int32_t>(eLevel)) {
        return i;
      }
    }

    return -1;
}

BOOL __stdcall FindLevelIdByWaypointId(uint16_t nWaypointId, eD2LevelId * pLevelId) {
    *pLevelId = eD2LevelId::LEVEL_None;
    if (nWaypointId < nTxtWaypointsSize) {
      *pLevelId = static_cast<eD2LevelId>(sgpTxtWaypoints[nWaypointId].nLevel);
      return 1;
    }

    return 0;
}

BOOL __stdcall FindWaypointIdByLevelId(eD2LevelId eLevel, int16_t * pWaypointId) {
    *pWaypointId = 0xff;
    const int32_t nWaypointId = FindFirstWaypointOfLevel(eLevel);
    if (nWaypointId >= 0) {
      *pWaypointId = static_cast<int16_t>(nWaypointId);
      return 1;
    }

    return 0;
}

// Which waypoint a waypoint object is: the row its class names in Objects.txt, otherwise the first waypoint of the level it stands in. -1 for none.
int32_t __stdcall FindWaypointIdByObject(int32_t nObjectClass, eD2LevelId eLevel) {
    if (nObjectClass >= 0 && nObjectClass < DATATBLS::ObjectTbls::OBJECTTBLS_GetObjectCount()) {
      const uint16_t nLinked = DATATBLS::ObjectTbls::TXT_Objects_GetLine(nObjectClass)->Waypoint;
      if (nLinked != 0xffff && nLinked < nTxtWaypointsSize) {
        return nLinked;
      }
    }

    return FindFirstWaypointOfLevel(eLevel);
}

// The act a waypoint is in.
eAct __stdcall GetWaypointAct(int32_t nWaypointId) {
    if (nWaypointId < 0 || nWaypointId >= nTxtWaypointsSize) {
      return eAct::ACT_I;
    }

    return Drlg::GetActNoFromLevelNumber(static_cast<eD2LevelId>(sgpTxtWaypoints[nWaypointId].nLevel));
}

uint32_t __stdcall CheckWaypoint(D2WaypointStrc * pWaypoint, uint16_t nWaypointId) {
    if (!pWaypoint) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xdd);
      exit(-1);
    }

    if (nWaypointId >= D2_MAX_WAYPOINTS) {
      return 0;
    }

    return (uint32_t)(pWaypoint->aWaypointBits[nWaypointId >> 3] & (1 << (nWaypointId & 7)));
}

void __stdcall EnableWaypoint(D2WaypointStrc * pWaypoint, uint16_t nWaypointId) {
    if (!pWaypoint) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0xed);
      exit(-1);
    }

    if (nWaypointId >= D2_MAX_WAYPOINTS) {
      return;
    }

    pWaypoint->aWaypointBits[nWaypointId >> 3] |= (uint8_t)(1 << (nWaypointId & 7));
}

// @sourcefile .\WayPoint\Waypoint.cpp
// 1.14d mac: 00193ca7 D2Common::Waypoints::Alloc
D2WaypointStrc * __stdcall Alloc(D2PoolManagerStrc * pMemory) {
    D2WaypointStrc* pWaypoint = D2_NEW_POOL_AT(pMemory, D2WaypointStrc, ".\\WayPoint\\Waypoint.cpp", 0xfc);
    memset(pWaypoint, 0, sizeof(*pWaypoint));
    pWaypoint->nSignature = 0x102;
    /* Always have access to 1st waypoint */ pWaypoint->aWaypointBits[0] |= 1;
    return pWaypoint;
}

// @sourcefile .\WayPoint\Waypoint.cpp
// 1.14d mac: 00193d04 D2Common::Waypoints::Free
void __stdcall Free(D2PoolManagerStrc * pMemory, D2WaypointStrc * pWaypoint) {
    D2_FREE_POOL_AT(pMemory, pWaypoint, ".\\WayPoint\\Waypoint.cpp", 0x121);
}

// 1.14d mac: 00193da2
void __stdcall CopyWaypointBits(D2WaypointStrc * pWaypoint, uint8_t * nWaypointBits) {
    memcpy(pWaypoint, nWaypointBits, sizeof(*pWaypoint));
    const uint16_t nSignature = pWaypoint->nSignature;
    if (nSignature != 0x102) {
      if (nSignature && nSignature != 0x101) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x113);
        exit(-1);
      }

      pWaypoint->nSignature = 0x102;
      memset(pWaypoint, 0, sizeof(*pWaypoint));
      pWaypoint->nSignature = 0x102;
    }

    /* Sets 1st Waypoint always available */ pWaypoint->aWaypointBits[0] |= 1;
}

// 1.14d mac: 00193de8
void __stdcall CopyWaypoint(D2WaypointStrc * pWaypoint, D2WaypointStrc * pEntry) {
    pWaypoint->nSignature = 0x102;
    *pEntry = *pWaypoint;
}

} // namespace D2Common::Waypoints
