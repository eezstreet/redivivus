#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Common)
#error "D2Common header included by a module that may not use D2Common (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Common) && !defined(D2_LOADS_D2Common)
#error "internal D2Common header included from another module; include D2Common's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2PoolManagerStrc;
struct D2WaypointStrc;
struct D2WaypointsTxt;
struct D2TxtLinkStrc;
enum class eAct : uint8_t;
enum class eD2LevelId : uint32_t;

namespace D2Common::Waypoints {

// Function declarations
struct D2TxtLinkStrc * * __stdcall GetWaypointsLink();
void __fastcall TXT_AllocTxt_waypoints(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_FreeTxt_Waypoints();
int32_t __stdcall GetWaypointCount();
struct D2WaypointsTxt * __stdcall GetWaypointLine(int32_t nWaypointId);
int32_t __stdcall FindFirstWaypointOfLevel(eD2LevelId eLevel);
int32_t __stdcall FindWaypointIdByObject(int32_t nObjectClass, eD2LevelId eLevel);
eAct __stdcall GetWaypointAct(int32_t nWaypointId);
BOOL __stdcall FindLevelIdByWaypointId(uint16_t nWaypointId, eD2LevelId * pLevelId);
BOOL __stdcall FindWaypointIdByLevelId(eD2LevelId eLevel, int16_t * pWaypointId);
uint32_t __stdcall CheckWaypoint(struct D2WaypointStrc * pWaypoint, uint16_t nWaypointId);
void __stdcall EnableWaypoint(struct D2WaypointStrc * pWaypoint, uint16_t nWaypointId);
// @sourcefile .\WayPoint\Waypoint.cpp
struct D2WaypointStrc * __stdcall Alloc(struct D2PoolManagerStrc * pMemory);
// @sourcefile .\WayPoint\Waypoint.cpp
void __stdcall Free(struct D2PoolManagerStrc * pMemory, struct D2WaypointStrc * pWaypoint);
void __stdcall CopyWaypointBits(struct D2WaypointStrc * pWaypoint, uint8_t * nWaypointBits);
void __stdcall CopyWaypoint(struct D2WaypointStrc * pWaypoint, struct D2WaypointStrc * pEntry);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
#endif // D2_MODULE_D2Common

} // namespace D2Common::Waypoints