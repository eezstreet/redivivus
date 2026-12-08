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
struct D2DrlgGridStrc;
struct D2DrlgLevelStrc;
#ifndef RECON_FPTD_fnIsPresetFree
#define RECON_FPTD_fnIsPresetFree
typedef BOOL (__fastcall *fnIsPresetFree)(struct D2DrlgLevelStrc * pLevel, int32_t nX, int32_t nY);
#endif
#ifndef RECON_FPTD_fpDrlgOutdoorGetBorderPreset
#define RECON_FPTD_fpDrlgOutdoorGetBorderPreset
typedef int32_t (__fastcall *fpDrlgOutdoorGetBorderPreset)(struct D2DrlgLevelStrc * pDrlgLevel, int32_t nBorderType, int32_t nPresetIndex);
#endif
#ifndef RECON_FPTD_fpDrlgOutdoorGridCellOp
#define RECON_FPTD_fpDrlgOutdoorGridCellOp
typedef void (__fastcall *fpDrlgOutdoorGridCellOp)(struct D2DrlgLevelStrc * pDrlgLevel, int32_t nX, int32_t nY);
#endif
#ifndef RECON_FPTD_fpDrlgOutdoorSpawnPreset
#define RECON_FPTD_fpDrlgOutdoorSpawnPreset
typedef void (__fastcall *fpDrlgOutdoorSpawnPreset)(struct D2DrlgLevelStrc * pDrlgLevel, int nX, int nY, int nPresetId, int nFileIndex, int bFlag);
#endif
#ifndef RECON_FPTD_fpDrlgOutdoorTestPreset
#define RECON_FPTD_fpDrlgOutdoorTestPreset
typedef BOOL (__fastcall *fpDrlgOutdoorTestPreset)(struct D2DrlgLevelStrc * pLevel, int32_t nX, int32_t nY, int32_t nLevelPrestId, int32_t nOffset, char nFlags);
#endif
#ifndef RECON_FPTD_fpDrlgOutdoorValidateBorderCell
#define RECON_FPTD_fpDrlgOutdoorValidateBorderCell
typedef BOOL (__fastcall *fpDrlgOutdoorValidateBorderCell)(struct D2DrlgLevelStrc * pLevel, int32_t nX, int32_t nY, int32_t nExpectedPreset, int32_t nUnused, uint32_t nGridFlags);
#endif

// Data types
#include "Source/D2Common/D2Common.h"