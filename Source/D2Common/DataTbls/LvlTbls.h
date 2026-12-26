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
struct D2LevelDefsTxt;
struct D2LevelsTxt;
struct D2LvlMazeTxt;
struct D2LvlPrestTxt;
struct D2LvlSubTxt;
struct D2LvlWarpTxt;
struct D2PoolManagerStrc;
enum class eD2LevelId : uint32_t;
enum class eD2Difficulty : uint8_t;

// Data types
#include "Source/D2Common/D2Common.h"
#ifndef D2_DEFINED_D2AutomapRelatedTxt
#define D2_DEFINED_D2AutomapRelatedTxt
struct D2AutomapRelatedTxt {
    operator uint64_t() const { return *reinterpret_cast<const uint64_t*>(this); }

    /* 0x00 */ int nIndex;
    /* 0x04 */ int nCount;
};

#endif // D2_DEFINED_D2AutomapRelatedTxt
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
D2_PACKED_BEGIN struct __attribute__((packed)) D2AutomapTxt {
    /* 0x00 */ char LevelName[16];
    /* 0x10 */ char TileName[8];
    /* 0x18 */ uint8_t Style;
    /* 0x19 */ uint8_t StartSequence;
    /* 0x1A */ uint8_t EndSequence;
    /* 0x1B */ uint8_t field_0x1b;
    /* 0x1C */ int Cell[4];
}; D2_PACKED_END

#endif // D2_MODULE_D2Common
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
struct D2LvlTblsTxt {
    /* 0x00 */ uint8_t field_0x0;
    /* 0x01 */ uint8_t field_0x1;
    /* 0x02 */ uint8_t field_0x2;
    /* 0x03 */ uint8_t field_0x3;
    /* 0x04 */ uint8_t field_0x4;
    /* 0x05 */ uint8_t field_0x5;
    /* 0x06 */ uint8_t field_0x6;
    /* 0x07 */ uint8_t field_0x7;
    /* 0x08 */ uint8_t field_0x8;
    /* 0x09 */ uint8_t field_0x9;
    /* 0x0A */ uint8_t field_0xa;
    /* 0x0B */ uint8_t field_0xb;
    /* 0x0C */ uint8_t field_0xc;
    /* 0x0D */ uint8_t field_0xd;
    /* 0x0E */ uint8_t field_0xe;
    /* 0x0F */ uint8_t field_0xf;
    /* 0x10 */ uint8_t field_0x10;
    /* 0x11 */ uint8_t field_0x11;
    /* 0x12 */ uint8_t field_0x12;
    /* 0x13 */ uint8_t field_0x13;
    /* 0x14 */ uint8_t field_0x14;
    /* 0x15 */ uint8_t field_0x15;
    /* 0x16 */ uint8_t field_0x16;
    /* 0x17 */ uint8_t field_0x17;
};

#endif // D2_MODULE_D2Common
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
// =============================================================================
// Global data (co-located with struct definitions)
// =============================================================================

namespace D2Common::DATATBLS::LvlTbls {

extern struct D2LvlTypesTxt * pTxtLvlTypes;

} // namespace D2Common::DATATBLS::LvlTbls

namespace D2Common::DATATBLS::LvlTbls {

// Function declarations
struct D2LevelsTxt * __stdcall TXT_Levels_GetLine(eD2LevelId eLevel);
uint8_t __stdcall LEVEL_CanHaveRain(eD2LevelId eLevel);
uint8_t __stdcall LVLTBLS_GetNoPer(uint32_t nLevelId);
uint8_t __stdcall LEVEL_CanHaveMud(eD2LevelId eLevel);
int32_t __stdcall TXT_Levels_GetMonLvlForDifficulty(eD2LevelId eLevel, eD2Difficulty nDifficulty, BOOL bIsExpansion);
struct D2LevelDefsTxt * __fastcall TXT_LevelDefs_GetLine(eD2LevelId eLevel);
BOOL __stdcall TXT_LvlTypes_CheckIfTypeIsAssignedToAct(int32_t nLvlTypeId, char nAct);
void __stdcall LVLTBLS_GetLvlTypeFilename(int32_t nLvlType, int32_t nFileIndex, uint8_t * szFilename);
int32_t __fastcall GetRandomCellNo(int32_t nLevelType, int32_t nOrientation, int32_t nIndex, int32_t nSubIndex);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
// Builds the 141-column field-descriptor table for Levels.txt (palette/act/teleport flags, monster levels and densities per difficulty, object groups/probabilities, the mon/nmon/umon/cmon spawn lists and their counts, themes, sound env, waypoint, and the LevelName/LevelWarp/EntryFile strings) and compiles it into sgtDataTable.pTxtLevels via CompileTxt (row stride 0x220). Halts via Fog ErrorManager if more than 0x3ff levels. Post-compile per level row: converts LevelName/LevelWarp keys to wide strings via the string table, and counts the populated entries in the mon/nmon/umon lists (terminated by a negative id, max 0x19), storing the three counts in bytes preceding the mon array. __fastcall, pMemory = data-table pool. Called once at data-table load.
void __fastcall TXT_AllocTxt_levels(struct D2PoolManagerStrc * pMemory);
void __stdcall LVLTBLS_FreeLevelsTxt();
eD2LevelId * __fastcall GetPortalLevelArrayFromPortalFlags(uint32_t * pnPortalLevelCount);
// Loads and compiles the leveldefs.txt data table. Builds a stack array of D2BinFieldInputStrc field descriptors mapping each leveldefs column (QuestFlag, Layer, SizeX/Y per difficulty, Offset, Depend, DrlgType, LevelType, SubType/Theme/Waypoint/Shrine, Vis0-7, Warp0-7, light RGB/Intensity, Portal, Position, SaveMonsters, LOSDraw) to its struct offset and field type, then calls CompileTxt to parse the file into sgtDataTable.pTxtLevelDefs. Finally calls LVLTBLS_BuildPortalLevelArray to derive the portal-level lookup. Allocates from the supplied D2PoolManagerStrc; one-time table init at startup.
void __fastcall TXT_AllocTxt_leveldefs(struct D2PoolManagerStrc * pMemory);
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __stdcall LVLTBLS_FreeLevelDefsTxt();
// Loads and compiles lvltypes.txt into the global pTxtLvlTypes / nTxtLvlTypesSize table. Builds a D2BinFieldInputStrc schema describing the row layout: 32 "File N" ASCII path fields (0x3b bytes each), plus Act (char) and Expansion (int), terminated by an END field; row stride 0x788. Calls CompileTxt to parse the txt via pMemory pool, then post-processes every row converting forward to back slashes in all 32 file-path strings via LVLTBLS_FixPathSlashes. Part of D2Common data-table init.
void __fastcall TXT_AllocTxt_lvltypes(struct D2PoolManagerStrc * pMemory);
void __stdcall DATATBLS_UnloadLevelTypesTxt();
struct D2LvlTypesTxt * __stdcall TXT_LvlTypes_GetLine(int32_t nLvlTypeId);
// Loads and compiles the lvlprest.txt data table (preset-area level definitions) via CompileTxt, populating the field schema (Def, LevelId, Populate, sizes, AutoMap, Expansion flag, File1-File6 ASCII paths, Dt1Mask, etc.) into sgtDataTable.pTxtLvlPrest. When nParam!=0 also allocates pTxtLvlTbls (6 DRLG-file pointers per row) and, for each row visible in the current game mode (expansion rows skipped in classic), normalizes file path slashes and allocates a D2DrlgFileStrc for each non-empty File path. Side effects: sets global table pointers and size.
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __fastcall TXT_AllocTxt_lvlprest(struct D2PoolManagerStrc * pMemory, int32_t bLoadDrlgFiles);
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __stdcall TXT_LvlTbls_Free();
struct D2LvlPrestTxt * __stdcall TXT_LvlPrest_GetLine(int32_t nLvlPrestId);
struct D2LvlPrestTxt * __fastcall TXT_LvlPrest_FindLineByLevelId(eD2LevelId eLevel);
// Parses and compiles the lvlwarp.txt data table into the global pTxtLvlWarp array. Defines 12 fields (Id, SelectX/Y, SelectDX/DY, ExitWalkX/Y, OffsetX/Y, LitVersion, Tiles, Direction) with their struct offsets, then calls CompileTxt to allocate and populate the binary record array from the text file.
void __fastcall TXT_AllocTxt_lvlwarp(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_LvlWarp_Free();
struct D2LvlWarpTxt * __fastcall TXT_LvlWarp_Setup(int32_t nWarpId, uint8_t nDirection);
// Compiles lvllight.txt (redivivus addition): per-DS1 rectangles that override the level's ambient light.
void __fastcall TXT_AllocTxt_lvllight(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_FreeTxt_LvlLight();
// Compiles lvltown.txt (redivivus addition): level ids treated as towns in addition to the five vanilla ones.
void __fastcall TXT_AllocTxt_lvltown(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_FreeTxt_LvlTown();
BOOL __fastcall LVLTBLS_IsExtraTownLevel(int32_t nLevelId);
int32_t __fastcall LVLTBLS_GetLvlLightCount();
struct D2LvlLightTxt * __fastcall LVLTBLS_GetLvlLightLine(int32_t nIndex);
// Compiles lvlenv.txt (redivivus addition): per-level weather, lighting, drawing flags and ground fog. Must run after levels and leveldefs.
void __fastcall TXT_AllocTxt_lvlenv(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_FreeTxt_LvlEnv();
// Compiles lvloutdoorfill.txt (redivivus addition): the fills the outdoor generator places per level. Must run after lvlprest.
void __fastcall TXT_AllocTxt_lvloutdoorfill(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_FreeTxt_LvlOutdoorFill();
struct D2LvlEnvTxt * __fastcall TXT_LvlEnv_GetLine(int32_t nLevelId);
// Compiles lvlmaze.txt into the global sgpTxtLvlMaze table. Defines 7 integer fields (Level, Rooms, Rooms(N), Rooms(H), SizeX, SizeY, Merge) plus an END sentinel, then calls CompileTxt to parse and store the maze generation parameters for each level.
void __fastcall TXT_AllocTxt_lvlmaze(struct D2PoolManagerStrc * pMemory);
void __stdcall TXT_FreeTxt_LvlMaze();
struct D2LvlMazeTxt * __fastcall TXT_LvlMaze_FindLineByLevelId(int32_t nLevelId);
// Loads and compiles the lvlsub.txt data table into sgpTxtLvlSub via CompileTxt, defining the column layout (Type, File, CheckAll, BordType, GridSize, Dt1Mask, and Prob/Trials/Max for sub-types 0-4, plus Expansion). Builds gpnLvlSubTypeToIndex, a Type->first-row-index lookup sized to the max Type id. When DRLG preset files are needed (nParam or bGametypeIsOBNetHost set), allocates gpaDrlgLvlSubPresetFiles and preloads each row's preset .ds1 file via AllocDrlgFile (fixing path slashes, skipping expansion-only rows in classic), halting on load failure. Called once during data-table init; no return value.
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __fastcall TXT_AllocTxt_lvlsub(struct D2PoolManagerStrc * pMemory, int32_t nParam, BOOL bGametypeIsOBNetHost);
// Frees all resources associated with the LvlSub (level sub-preset) table. Releases each preset DS1 file handle in gpaDrlgLvlSubPresetFiles, frees the file array, calls DRLGMAZE_FreeRoomPresetData on each sgpTxtLvlSub entry, unloads the compiled bin, and frees the gpnLvlSubTypeToIndex lookup array. Nulls all pointers on completion.
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __stdcall TXT_FreeTxt_LvlSub();
struct D2LvlSubTxt * __fastcall TXT_LvlSub_GetLineFromSubType(int32_t nSubType);
// Allocates and populates the pExpansionLvlTbls array (one D2ExpansionLvlTblsTxt per LvlTypes row, 0x1000 bytes each). For each LvlTypes row iterates up to 32 File[] entries (stride 60 bytes); skips entries whose filename starts with "0" and skips expansion-only tiles in classic mode. Calls TILEPROJECT_AllocSlot for each valid tile file.
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __fastcall LVLTBLS_LoadLvlTypeTileLibraries(struct D2PoolManagerStrc * pMemory);
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __stdcall LVLTBLS_FreeLvlTypeTileLibraries();
// Loads and compiles automap.txt into the runtime AutoMap level tables. Initializes the data-table seed, declares the column schema (LevelName, TileName, Style, Start/EndSequence, Cel1-4), and compiles it via CompileTxt. Allocates a 32-byte-per-row AutoMapLvlTbls array, then per row resolves the automap level id and tile id, copies style/sequence and cel fields, and counts the valid (non -1) cels (halts if a row has zero cels). Then resets the gpaAutoMapRelated index table to -1 and builds, per level type, the start index + count of contiguous same-type rows. Side effects: allocates server memory, fills global automap tables; unrecoverable-halt on bad rows. Server-side D2Common DataTbls (LvlTbls).
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __fastcall TXT_AllocTxt_automap(struct D2PoolManagerStrc * pMemory);
// @sourcefile .\DATATBLS\LvlTbls.cpp
void __stdcall FreeAutoMapLvlTbls();
#endif // D2_MODULE_D2Common
// 4 internal functions (defined in .cpp)

} // namespace D2Common::DATATBLS::LvlTbls