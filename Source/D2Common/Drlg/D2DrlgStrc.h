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
#include "Source/D2Common/D2RoomExStrc.h"

// Forward declarations
struct D2DrlgActStrc;
struct D2DrlgActWarpsInfoStrc;
struct D2DrlgLevelStrc;
struct D2PoolManagerStrc;
struct D2RoomStrc;
struct D2TileLibraryHashStrc;
struct SGAMEDATA;
enum class eD2LevelId : uint32_t;
#ifndef RECON_FPTD_fAutoMap
#define RECON_FPTD_fAutoMap
typedef void (__stdcall *fAutoMap)(struct D2RoomStrc * pDrlgRoomEx);
#endif
#ifndef RECON_FPTD_fTownAutoMap
#define RECON_FPTD_fTownAutoMap
typedef void (__stdcall *fTownAutoMap)(eD2LevelId eD2LevelId, int FileIndex, int nCenterX, int nCenterY);
#endif

// Data types
#include "Source/D2Common/D2Common.h"