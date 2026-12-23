#include "Source/D2Common/DataTbls/LvlTbls.h"
#include "Source/D2CMP/D2CMP.h"
#include "Source/D2Common/DataTbls/DataTbls.h"
#include "Source/D2Common/Drlg/D2DrlgFileStrc.h"
#include "Source/D2Common/Drlg/Drlg.h"
#include "Source/D2Common/Drlg/DrlgRoom.h"
#include "Source/D2Common/Drlg/Preset.h"
#include "Source/D2Common/Seed.h"
#include "Source/D2Common/Skills/Skills.h"
#include "Source/D2Lang/D2Lang.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Common/D2Common.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/DataTbls/LvlTbls.data.h"
#include "Source/D2Headers/D2Arch.h"
#include "Source/D2Common/Seed.inline.h"
#include "Source/D2Headers/d2_pool.h"

// lvlsub.bin records are the 32-bit 0x198-byte layout (ten sub-themes); pDrlgFile and the grids are runtime-only.
#if D2_ARCH_X86
static_assert(sizeof(D2LvlSubTxt) == D2_LVLSUB_RECORD_SIZE, "D2LvlSubTxt: lvlsub.bin is loaded in place, so the record must be the bytes on disk");
#elif D2_ARCH_X64 || D2_ARCH_ARM64
static_assert(offsetof(D2LvlSubTxt, pDrlgFile) == 0x50, "D2LvlSubTxt: the data fields before pDrlgFile keep their on-disk offsets");
#endif

#ifndef D2_ALLOC_AT
#define D2_ALLOC_AT(size, szFile, nLine) Fog::Memory::AllocClientMemory((size), (szFile), (nLine), 0)
#endif

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif
static_assert(sizeof(void*) != 4 || sizeof(D2AutoMapLvlTbls) == 0x20, "D2AutoMapLvlTbls is 0x20 bytes on x86");

static char gaAutomapTileNames[20][8] = {
    { 'f', 'l', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 'l', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 'r', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 't', 'l', 'r', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 't', 'l', 'l', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 't', 'r', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 'b', 'l', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 'b', 'r', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 'l', 'd', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 'r', 'd', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 'l', 'e', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'w', 'r', 'e', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'c', 'o', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 's', 'h', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 't', 'r', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'r', 'f', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'l', 'd', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'r', 'd', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'f', 'd', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' },
    { 'f', 'i', '\x00', '\x00', '\x00', '\x00', '\x00', '\x00' }
}; D2_STATIC_GUARD(gaAutomapTileNames, "gaAutomapTileNames");
static D2SeedStrc * psDataTableSeed = (D2SeedStrc *)&D2Common::DATATBLS::LvlTbls::gsAutoMapSeed; D2_STATIC_GUARD(psDataTableSeed, "psDataTableSeed");
namespace D2Common::DATATBLS::LvlTbls {
D2SeedStrc gsAutoMapSeed = D2SeedStrc(); D2_GLOBAL_GUARD(gsAutoMapSeed, "D2Common::DATATBLS::LvlTbls::gsAutoMapSeed");
} // namespace D2Common::DATATBLS::LvlTbls
static D2AutomapRelatedTxt gpaAutoMapRelated[36] = {}; D2_STATIC_GUARD(gpaAutoMapRelated, "gpaAutoMapRelated");
static eD2LevelId * gpPortalLevelArray = 0; D2_STATIC_GUARD(gpPortalLevelArray, "gpPortalLevelArray");
static unsigned int nPortalLevelCount = {}; D2_STATIC_GUARD(nPortalLevelCount, "nPortalLevelCount");
namespace D2Common::DATATBLS::LvlTbls {
int nTxtLvlTypesSize = 0; D2_GLOBAL_GUARD(nTxtLvlTypesSize, "D2Common::DATATBLS::LvlTbls::nTxtLvlTypesSize");
D2LvlWarpTxt * pTxtLvlWarp = 0; D2_GLOBAL_GUARD(pTxtLvlWarp, "D2Common::DATATBLS::LvlTbls::pTxtLvlWarp");
int nTxtLvlWarpSize = 0; D2_GLOBAL_GUARD(nTxtLvlWarpSize, "D2Common::DATATBLS::LvlTbls::nTxtLvlWarpSize");
D2LvlMazeTxt * sgpTxtLvlMaze = 0; D2_GLOBAL_GUARD(sgpTxtLvlMaze, "D2Common::DATATBLS::LvlTbls::sgpTxtLvlMaze");
int nTxtLvlMazeSize = 0; D2_GLOBAL_GUARD(nTxtLvlMazeSize, "D2Common::DATATBLS::LvlTbls::nTxtLvlMazeSize");
static D2LvlLightTxt * sgpTxtLvlLight = 0; D2_STATIC_GUARD(sgpTxtLvlLight, "sgpTxtLvlLight");
static int nTxtLvlLightSize = 0; D2_STATIC_GUARD(nTxtLvlLightSize, "nTxtLvlLightSize");
static int32_t * sgpTxtLvlTown = 0; D2_STATIC_GUARD(sgpTxtLvlTown, "sgpTxtLvlTown");
static int nTxtLvlTownSize = 0; D2_STATIC_GUARD(nTxtLvlTownSize, "nTxtLvlTownSize");
static D2LvlEnvTxt * sgpTxtLvlEnv = 0; D2_STATIC_GUARD(sgpTxtLvlEnv, "sgpTxtLvlEnv");
static int nTxtLvlEnvSize = 0; D2_STATIC_GUARD(nTxtLvlEnvSize, "nTxtLvlEnvSize");
static D2LvlEnvTxt * gapLvlEnvByLevelId[0x400] = {}; D2_STATIC_GUARD(gapLvlEnvByLevelId, "gapLvlEnvByLevelId");
static D2LvlOutdoorFillTxt * sgpTxtLvlOutdoorFill = 0; D2_STATIC_GUARD(sgpTxtLvlOutdoorFill, "sgpTxtLvlOutdoorFill");
static int nTxtLvlOutdoorFillSize = 0; D2_STATIC_GUARD(nTxtLvlOutdoorFillSize, "nTxtLvlOutdoorFillSize");
D2LvlSubTxt * sgpTxtLvlSub = 0; D2_GLOBAL_GUARD(sgpTxtLvlSub, "D2Common::DATATBLS::LvlTbls::sgpTxtLvlSub");
int nTxtLvlSubSize = 0; D2_GLOBAL_GUARD(nTxtLvlSubSize, "D2Common::DATATBLS::LvlTbls::nTxtLvlSubSize");
} // namespace D2Common::DATATBLS::LvlTbls
int * gpnLvlSubTypeToIndex = 0; D2_GLOBAL_GUARD(gpnLvlSubTypeToIndex, "gpnLvlSubTypeToIndex");
static D2LvlTypeTileLibrariesStrc * gpLvlTypeTileLibraries = 0; D2_STATIC_GUARD(gpLvlTypeTileLibraries, "gpLvlTypeTileLibraries");
static D2DrlgFileStrc * * pTxtLvlTbls = 0; D2_STATIC_GUARD(pTxtLvlTbls, "pTxtLvlTbls");
static D2DrlgFileStrc * * gpaDrlgLvlSubPresetFiles = 0; D2_STATIC_GUARD(gpaDrlgLvlSubPresetFiles, "gpaDrlgLvlSubPresetFiles");
static D2AutoMapLvlTbls * pAutoMapLvlTbls = 0; D2_STATIC_GUARD(pAutoMapLvlTbls, "pAutoMapLvlTbls");

namespace D2Common::DATATBLS::LvlTbls {

// Builds the 142-column field-descriptor table for Levels.txt (palette/act/teleport flags, monster levels and densities per difficulty, object groups/probabilities, the mon/nmon/umon/cmon spawn lists and their counts, themes, sound env, waypoint, and the LevelName/LevelWarp/EntryFile strings) and compiles it into sgtDataTable.pTxtLevels via CompileTxt (row stride 0x220). Halts via Fog ErrorManager if more than 0x3ff levels. Post-compile per level row: converts LevelName/LevelWarp keys to wide strings via the string table, and counts the populated entries in the mon/nmon/umon lists (terminated by a negative id, max 0x19), storing the three counts in bytes preceding the mon array. __fastcall, pMemory = data-table pool. Called once at data-table load.
// 1.14d mac: 00144de6
void __fastcall TXT_AllocTxt_levels(D2PoolManagerStrc * pMemory) {
    uint16_t* pWVar2;
    int nMonCount;
    short int* pMonEntry;
    int iLevelIdx;
    size_t nWideCharBufLen;
    D2BinFieldInputStrc levels[135] = {
      {"Id", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0, 0},
      {"Pal", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 2, 0},
      {"Act", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 3, 0},
      {"Teleport", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 4, 0},
      {"WarpDist", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"MonLvl1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x10, 0},
      {"MonLvl2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x12, 0},
      {"MonLvl3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x14, 0},
      {"MonLvl1Ex", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x16, 0},
      {"MonLvl2Ex", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x18, 0},
      {"MonLvl3Ex", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0x1a, 0},
      {"MonDen", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"MonDen(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"MonDen(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"MonUMin", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x28, 0},
      {"MonUMax", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2b, 0},
      {"MonUMin(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x29, 0},
      {"MonUMax(N)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2c, 0},
      {"MonUMin(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2a, 0},
      {"MonUMax(H)", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2d, 0},
      {"MonWndr", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2e, 0},
      {"MonSpcWalk", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x2f, 0},
      {"ObjGrp0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe5, 0},
      {"ObjGrp1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe6, 0},
      {"ObjGrp2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe7, 0},
      {"ObjGrp3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe8, 0},
      {"ObjGrp4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe9, 0},
      {"ObjGrp5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xea, 0},
      {"ObjGrp6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xeb, 0},
      {"ObjGrp7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xec, 0},
      {"ObjPrb0", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xed, 0},
      {"ObjPrb1", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xee, 0},
      {"ObjPrb2", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xef, 0},
      {"ObjPrb3", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf0, 0},
      {"ObjPrb4", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf1, 0},
      {"ObjPrb5", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf2, 0},
      {"ObjPrb6", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf3, 0},
      {"ObjPrb7", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xf4, 0},
      {"Quest", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x30, 0},
      {"NumMon", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x32, 0},
      {"mon1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x36, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x38, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3a, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3c, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x3e, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon6", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x40, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon7", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x42, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon8", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x44, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon9", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x46, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon10", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x48, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon11", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x4a, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon12", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x4c, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon13", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x4e, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon14", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x50, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon15", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x52, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon16", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x54, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon17", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x56, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon18", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x58, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon19", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x5a, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon20", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x5c, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon21", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x5e, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon22", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x60, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon23", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x62, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon24", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 100, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"mon25", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x66, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"rangedspawn", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x31, 0},
      {"nmon1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x68, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x6a, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x6c, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x6e, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x70, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon6", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x72, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon7", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x74, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon8", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x76, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon9", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x78, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon10", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x7a, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon11", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x7c, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon12", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x7e, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon13", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x80, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon14", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x82, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon15", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x84, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon16", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x86, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon17", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x88, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon18", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x8a, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon19", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x8c, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon20", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x8e, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon21", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x90, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon22", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x92, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon23", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x94, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon24", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x96, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"nmon25", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x98, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x9a, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x9c, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0x9e, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xa0, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon5", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xa2, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon6", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xa4, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon7", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xa6, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon8", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xa8, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon9", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xaa, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon10", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xac, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon11", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xae, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon12", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb0, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon13", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb2, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon14", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb4, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon15", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb6, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon16", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xb8, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon17", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xba, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon18", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xbc, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon19", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xbe, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon20", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc0, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon21", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc2, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon22", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc4, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon23", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xc6, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon24", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 200, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"umon25", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xca, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"cmon1", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xcc, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"cmon2", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xce, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"cmon3", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xd0, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"cmon4", eD2BinFieldInputType::FIELDTYPE_NAME_SHORT, 0, 0xd2, &MonsterTbls::sgtDataTable.pTxtMonStatsLink},
      {"cpct1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xd4, 0},
      {"cpct2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xd6, 0},
      {"cpct3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xd8, 0},
      {"cpct4", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xda, 0},
      {"camt1", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xdc, 0},
      {"camt2", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xdc, 0},
      {"camt3", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xdc, 0},
      {"camt4", eD2BinFieldInputType::FIELDTYPE_SHORT, 0, 0xdc, 0},
      {"Themes", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x210, 0},
      {"SoundEnv", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x21c, 0},
      {"Waypoint", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0xe4, 0},
      {"LevelName", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x27, 0xf5, 0},
      {"LevelWarp", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x27, 0x11d, 0},
      {"EntryFile", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x27, 0x145, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtLevels = (D2LevelsTxt*)DataTbls::CompileTxt(pMemory, "levels", levels, &MonsterTbls::sgtDataTable.nTxtLevelsSize, 0x220);
    if (MonsterTbls::sgtDataTable.nTxtLevelsSize >= 0x400) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 199);
      exit(-1);
    }

    int i = 0;
    if (MonsterTbls::sgtDataTable.nTxtLevelsSize <= 0) {
      return;
    }

    do {
      D2LevelsTxt* pDVar1;
      pDVar1 = MonsterTbls::sgtDataTable.pTxtLevels;
      /* Convert string to widestring */ pWVar2 = (uint16_t*)&MonsterTbls::sgtDataTable.pTxtLevels[i].wszLevelName[0];
      memset(pWVar2, 0, sizeof(MonsterTbls::sgtDataTable.pTxtLevels[i].wszLevelName));
      memset((void*)&pDVar1[i].wszLevelWarp[0], 0, sizeof(pDVar1[i].wszLevelWarp));
      D2Lang::Unicode::UNISYS::WSTRING_PutWideCharIntoBuffer(pWVar2, D2Lang::StrTable::strtable::STRTABLE_GetStringByKey((uint8_t*)&pDVar1[i].LevelName[0]), 0x28);
      nWideCharBufLen = 0x28;
      pDVar1[i].wszLevelName[39] = 0;
      D2Lang::Unicode::UNISYS::WSTRING_PutWideCharIntoBuffer((uint16_t*)&pDVar1[i].wszLevelWarp[0], D2Lang::StrTable::strtable::STRTABLE_GetStringByKey((uint8_t*)&pDVar1[i].LevelWarp[0]), nWideCharBufLen);
      pDVar1[i].wszLevelWarp[39] = 0;
      iLevelIdx = 0;
      /* Count mon, nmon, umon entries */ if (MonsterTbls::sgtDataTable.nTxtLevelsSize > 0) {
        do {
          nMonCount = 0;
          pMonEntry = pDVar1[i].mon;
          do {
            if (*pMonEntry < 0) {
              break;
            }

            nMonCount++;
            pMonEntry++;
          } while (nMonCount < 0x19);

          pDVar1[i].nValidMonCount = (char)nMonCount;
          nMonCount = 0;
          pMonEntry = pDVar1[i].nmon;
          do {
            if (*pMonEntry < 0) {
              break;
            }

            nMonCount++;
            pMonEntry++;
          } while (nMonCount < 0x19);

          pDVar1[i].nValinNMonCount = (char)nMonCount;
          nMonCount = 0;
          pMonEntry = pDVar1[i].umon;
          do {
            if (*pMonEntry < 0) {
              break;
            }

            nMonCount++;
            pMonEntry++;
          } while (nMonCount < 0x19);

          pDVar1[i].nValidUMonCount = (char)nMonCount;
          iLevelIdx++;
        } while (iLevelIdx < MonsterTbls::sgtDataTable.nTxtLevelsSize);
      }

      i++;
    } while (i < MonsterTbls::sgtDataTable.nTxtLevelsSize);
}

// 1.14d mac: 0014502d
D2LevelsTxt * __stdcall TXT_Levels_GetLine(eD2LevelId eLevel) {
    if ((int)eLevel > 0 && (int)eLevel < ITEMS::Items::sgptDataTable->nTxtLevelsSize) {
      return ITEMS::Items::sgptDataTable->pTxtLevels + eLevel;
    }

    return nullptr;
}

// 1.14d mac: 0014505d
uint8_t __stdcall LEVEL_CanHaveRain(eD2LevelId eLevel) {
    if ((int)eLevel > 0 && (int)eLevel < ITEMS::Items::sgptDataTable->nTxtLevelsSize) {
      return ITEMS::Items::sgptDataTable->pTxtLevels[static_cast<uint32_t>(eLevel)].Rain;
    }

    return '\0';
}

// 1.14d mac: 00145094
uint8_t __stdcall LVLTBLS_GetNoPer(uint32_t nLevelId) {
    if ((int)nLevelId > 0 && (int)nLevelId < ITEMS::Items::sgptDataTable->nTxtLevelsSize) {
      return ITEMS::Items::sgptDataTable->pTxtLevels[nLevelId].NoPer;
    }

    return 0;
}

// 1.14d mac: 001450cb
uint8_t __stdcall LEVEL_CanHaveMud(eD2LevelId eLevel) {
    if ((int)eLevel > 0 && (int)eLevel < ITEMS::Items::sgptDataTable->nTxtLevelsSize) {
      return ITEMS::Items::sgptDataTable->pTxtLevels[static_cast<uint32_t>(eLevel)].Mud;
    }

    return '\0';
}

// 1.14d mac: 00145102
void __stdcall LVLTBLS_FreeLevelsTxt() {
    if (ITEMS::Items::sgptDataTable->pTxtLevels) {
      DataTbls::UnloadBin(ITEMS::Items::sgptDataTable->pTxtLevels);
      ITEMS::Items::sgptDataTable->nTxtLevelsSize = 0;
      return;
    }

    ITEMS::Items::sgptDataTable->nTxtLevelsSize = 0;
}

// 1.14d mac: 00145139
int32_t __stdcall TXT_Levels_GetMonLvlForDifficulty(eD2LevelId eLevel, eD2Difficulty nDifficulty, BOOL bIsExpansion) {
    if (!(nDifficulty < static_cast<uint8_t>(static_cast<uint32_t>(eD2Difficulty::DIFFICULTY_HELL) | static_cast<uint32_t>(eD2Difficulty::DIFFICULTY_NIGHTMARE)))) {
      return 1;
    }
    D2LevelsTxt* pLevelsTxt = (int)eLevel > 0 && (int)eLevel < ITEMS::Items::sgptDataTable->nTxtLevelsSize ? ITEMS::Items::sgptDataTable->pTxtLevels + eLevel : nullptr;
    if (!pLevelsTxt) {
      return 1;
    }
    if (bIsExpansion) {
      return (int)pLevelsTxt->MonLvlEx[static_cast<uint32_t>(nDifficulty)];
    }

    return (int)pLevelsTxt->MonLvl[static_cast<uint32_t>(nDifficulty)];
}

// Scans the LevelDefs table for levels with the Portal flag set, counts them, allocates a server array (gpPortalLevelArray) of that size, and fills it with the level indices. Used at startup to build the list of portal-accessible levels. Halts if write index exceeds the counted portal level count.
// @sourcefile .\DATATBLS\LvlTbls.cpp
static void LVLTBLS_BuildPortalLevelArray(D2LevelDefsTxt * pTxtLevelDefs) {
    nPortalLevelCount = 0;
    for (int i = 0; i < ITEMS::Items::sgptDataTable->nTxtLevelsSize; i++) {
      if (pTxtLevelDefs[i].Portal) {
        nPortalLevelCount++;
      }
    }

    if (nPortalLevelCount) {
      gpPortalLevelArray = (eD2LevelId*)D2_ALLOC_POOL_AT(nullptr, nPortalLevelCount * sizeof(eD2LevelId), ".\\DATATBLS\\LvlTbls.cpp", 0x16c);
      memset(gpPortalLevelArray, 0, nPortalLevelCount * sizeof(eD2LevelId));
    }

    int nPortalIndex = 0;
    for (int i = 0; i < ITEMS::Items::sgptDataTable->nTxtLevelsSize; i++) {
      if (pTxtLevelDefs[i].Portal) {
        if (nPortalIndex >= (int)nPortalLevelCount) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x177);
          exit(-1);
        }

        gpPortalLevelArray[nPortalIndex] = (eD2LevelId)i;
        nPortalIndex++;
      }
    }
}

// 1.14d mac: 0014518c
eD2LevelId * __fastcall GetPortalLevelArrayFromPortalFlags(uint32_t * pnPortalLevelCount) {
    *pnPortalLevelCount = nPortalLevelCount;
    return gpPortalLevelArray;
}

// Loads and compiles the leveldefs.txt data table. Builds a stack array of D2BinFieldInputStrc field descriptors mapping each leveldefs column (QuestFlag, Layer, SizeX/Y per difficulty, Offset, Depend, DrlgType, LevelType, SubType/Theme/Waypoint/Shrine, Vis0-7, Warp0-7, light RGB/Intensity, Portal, Position, SaveMonsters, LOSDraw) to its struct offset and field type, then calls CompileTxt to parse the file into sgtDataTable.pTxtLevelDefs. Finally calls LVLTBLS_BuildPortalLevelArray to derive the portal-level lookup. Allocates from the supplied D2PoolManagerStrc; one-time table init at startup.
// 1.14d mac: 001451a8
void __fastcall TXT_AllocTxt_leveldefs(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc leveldefs[38] = {
      {"QuestFlag", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"QuestFlagEx", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"Layer", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"SizeX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"SizeY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"SizeX(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"SizeY(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"SizeX(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"SizeY(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"OffsetX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"OffsetY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"Depend", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"DrlgType", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"LevelType", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"SubType", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"SubTheme", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"SubWaypoint", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"SubShrine", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"Vis0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"Vis1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"Vis2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"Vis3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x54, 0},
      {"Vis4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x58, 0},
      {"Vis5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"Vis6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"Vis7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 100, 0},
      {"Warp0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"Warp1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"Warp2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"Warp3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0},
      {"Warp4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x78, 0},
      {"Warp5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x7c, 0},
      {"Warp6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x80, 0},
      {"Warp7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x84, 0},
      {"Portal", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x8c, 0},
      {"Position", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x90, 0},
      {"SaveMonsters", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x94, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtLevelDefs = (D2LevelDefsTxt*)DataTbls::CompileTxt(pMemory, "leveldefs", leveldefs, nullptr, 0x9c);
    LVLTBLS_BuildPortalLevelArray(MonsterTbls::sgtDataTable.pTxtLevelDefs);
}

// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 00145371
void __stdcall LVLTBLS_FreeLevelDefsTxt() {
    if (MonsterTbls::sgtDataTable.pTxtLevelDefs) {
      DataTbls::UnloadBin(MonsterTbls::sgtDataTable.pTxtLevelDefs);
    }
    if (!gpPortalLevelArray) {
      return;
    }

    D2_FREE_POOL_AT(nullptr, gpPortalLevelArray, ".\\DATATBLS\\LvlTbls.cpp", 0x1d9);
}

// 1.14d mac: 001453d0
D2LevelDefsTxt * __fastcall TXT_LevelDefs_GetLine(eD2LevelId eLevel) {
    if ((int)eLevel >= 0 && (int)eLevel < ITEMS::Items::sgptDataTable->nTxtLevelsSize) {
      return MonsterTbls::sgtDataTable.pTxtLevelDefs + eLevel;
    }

    return nullptr;
}

// Converts all forward slashes '/' in a level path string to backslashes '\\' in-place, then prepends the data directory prefix via wsprintfA. Used to normalize DS1/DT1 file paths loaded from level text tables to Windows path format.
// 1.14d mac: 001454d9
static void __fastcall LVLTBLS_FixPathSlashes(char * szPathPrefix, char * szText) {
    int i;
    char szFormatBuf[60];
    char* pcScan;
    int nStrLen;
    nStrLen = (int)strlen(szText);
    int pcSrc = (int)nStrLen;
    if (nStrLen != 0) {
      i = 0;
      if (pcSrc > 0) {
        do {
          if (szText[i] == '/') {
            szText[i] = '\\';
          }

          i++;
        } while (i < pcSrc);
      }
    }
    if (pcSrc > 1) {
      /* LPCSTR param_2 for wsprintfA */ /* LPSTR param_1 for wsprintfA */ wsprintfA(szFormatBuf, "%s\\%s", szPathPrefix, szText);
      strcpy(szText, szFormatBuf);
    }
}

// Loads and compiles lvltypes.txt into the global pTxtLvlTypes / nTxtLvlTypesSize table. Builds a D2BinFieldInputStrc schema describing the row layout: 32 "File N" ASCII path fields (0x3b bytes each), plus Act (char) and Expansion (int), terminated by an END field; row stride 0x788. Calls CompileTxt to parse the txt via pMemory pool, then post-processes every row converting forward to back slashes in all 32 file-path strings via LVLTBLS_FixPathSlashes. Part of D2Common data-table init.
// 1.14d mac: 00145408
void __fastcall TXT_AllocTxt_lvltypes(D2PoolManagerStrc * pMemory) {
    int nRowIdx;
    int nFileIdx;
    D2BinFieldInputStrc lvltypes[35] = {
      {"File 1", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0, 0},
      {"File 2", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x3c, 0},
      {"File 3", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x78, 0},
      {"File 4", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0xb4, 0},
      {"File 5", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0xf0, 0},
      {"File 6", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 300, 0},
      {"File 7", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x168, 0},
      {"File 8", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x1a4, 0},
      {"File 9", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x1e0, 0},
      {"File 10", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x21c, 0},
      {"File 11", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 600, 0},
      {"File 12", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x294, 0},
      {"File 13", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x2d0, 0},
      {"File 14", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x30c, 0},
      {"File 15", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x348, 0},
      {"File 16", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 900, 0},
      {"File 17", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x3c0, 0},
      {"File 18", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x3fc, 0},
      {"File 19", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x438, 0},
      {"File 20", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x474, 0},
      {"File 21", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x4b0, 0},
      {"File 22", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x4ec, 0},
      {"File 23", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x528, 0},
      {"File 24", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x564, 0},
      {"File 25", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x5a0, 0},
      {"File 26", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x5dc, 0},
      {"File 27", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x618, 0},
      {"File 28", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x654, 0},
      {"File 29", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x690, 0},
      {"File 30", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x6cc, 0},
      {"File 31", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x708, 0},
      {"File 32", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x744, 0},
      {"Act", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x780, 0},
      {"Expansion", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x784, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    pTxtLvlTypes = (D2LvlTypesTxt*)DataTbls::CompileTxt(pMemory, "lvltypes", lvltypes, &nTxtLvlTypesSize, 0x788);
    D2LvlTypesTxt* pCurrentRow = pTxtLvlTypes;
    for (nRowIdx = 0; nRowIdx < nTxtLvlTypesSize; nRowIdx++) {
      D2LvlTypesTxt* pFileEntry;
      nFileIdx = 0x20;
      pFileEntry = pCurrentRow;
      do {
        LVLTBLS_FixPathSlashes("DATA\\GLOBAL\\TILES", (char*)pFileEntry);
        pFileEntry = (D2LvlTypesTxt*)(pFileEntry->File + 1);
        nFileIdx--;
      } while (nFileIdx);

      pCurrentRow++;
    }
}

// 1.14d mac: 0014555a
void __stdcall DATATBLS_UnloadLevelTypesTxt() {
    DataTbls::UnloadBin(pTxtLvlTypes);
}

D2LvlTypesTxt * __stdcall TXT_LvlTypes_GetLine(int32_t nLvlTypeId) {
    if (!pTxtLvlTypes) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x251);
      exit(-1);
    }

    return pTxtLvlTypes + nLvlTypeId;
}

// 1.14d mac: 001455c8
BOOL __stdcall TXT_LvlTypes_CheckIfTypeIsAssignedToAct(int32_t nLvlTypeId, char nAct) {
    if (!pTxtLvlTypes) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x251);
      exit(-1);
    }
    D2LvlTypesTxt* pRecord = &pTxtLvlTypes[nLvlTypeId];
    if (pRecord && pRecord->Act == (uint8_t)nAct) {
      return 1;
    }

    return 0;
}

// 1.14d mac: 001455f6
void __stdcall LVLTBLS_GetLvlTypeFilename(int32_t nLvlType, int32_t nFileIndex, uint8_t * szFilename) {
    if (!pTxtLvlTypes) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x251);
      exit(-1);
    }

    D2LvlTypesTxt* pLvlTypeTxt = &pTxtLvlTypes[nLvlType];
    *szFilename = 0;
    if (pLvlTypeTxt && nFileIndex < 0x20) {
      strcpy((char*)szFilename, pLvlTypeTxt->File[nFileIndex]);
    }
}

// Loads and compiles the lvlprest.txt data table (preset-area level definitions) via CompileTxt, populating the field schema (Def, LevelId, Populate, sizes, AutoMap, Expansion flag, File1-File6 ASCII paths, Dt1Mask, etc.) into sgtDataTable.pTxtLvlPrest. When nParam!=0 also allocates pTxtLvlTbls (6 DRLG-file pointers per row) and, for each row visible in the current game mode (expansion rows skipped in classic), normalizes file path slashes and allocates a D2DrlgFileStrc for each non-empty File path. Side effects: sets global table pointers and size.
// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 0014562f
void __fastcall TXT_AllocTxt_lvlprest(D2PoolManagerStrc * pMemory, int32_t bLoadDrlgFiles) {
    uint32_t nFileIdx;
    D2BinFieldInputStrc lvlprest[24] = {
      {"Def", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"LevelId", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"Populate", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"Logicals", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"Outdoors", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"Animate", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"KillEdge", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"FillBlanks", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"SizeX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"SizeY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"AutoMap", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"Scan", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"Pops", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"PopPad", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"Files", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"File1", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x44, 0},
      {"File2", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x80, 0},
      {"File3", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0xbc, 0},
      {"File4", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0xf8, 0},
      {"File5", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x134, 0},
      {"File6", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x170, 0},
      {"Dt1Mask", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1ac, 0},
      {"Expansion", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    MonsterTbls::sgtDataTable.pTxtLvlPrest = (D2LvlPrestTxt*)DataTbls::CompileTxt(pMemory, "lvlprest", lvlprest, &MonsterTbls::sgtDataTable.nTxtLvlPrestSize, 0x1b0);
    if (bLoadDrlgFiles) {
      size_t nAllocSize;
      nAllocSize = ITEMS::Items::sgptDataTable->nTxtLvlPrestSize * 0x18;
      pTxtLvlTbls = (D2DrlgFileStrc**)D2_ALLOC_AT(nAllocSize, ".\\DATATBLS\\LvlTbls.cpp", 0x2a7);
      memset(pTxtLvlTbls, 0, nAllocSize);
    }

    D2LvlPrestTxt* pLvlPrestTxt = MonsterTbls::sgtDataTable.pTxtLvlPrest;
    BOOL bIsExpansion = Fog::D2CheckExpansionGame();
    int nRowCount = 0;
    if (ITEMS::Items::sgptDataTable->nTxtLvlPrestSize <= 0) {
      return;
    }

    do {
      D2LvlPrestTxt* pRow = &pLvlPrestTxt[nRowCount];
      if (bIsExpansion || !pRow->Expansion) {
        for (nFileIdx = 0; nFileIdx < (int)_countof(pRow->File); nFileIdx++) {
          LVLTBLS_FixPathSlashes("DATA\\GLOBAL\\TILES", pRow->File[nFileIdx]);
          if (bLoadDrlgFiles && strlen(pRow->File[nFileIdx]) > 1) {
            Drlg::Preset::AllocDrlgFile(&pTxtLvlTbls[nRowCount * 6 + nFileIdx], nullptr, pRow->File[nFileIdx]);
          }
        }
      }

      nRowCount++;
    } while (nRowCount < ITEMS::Items::sgptDataTable->nTxtLvlPrestSize);
}

// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 0014580a
void __stdcall TXT_LvlTbls_Free() {
    int i;
    if (pTxtLvlTbls) {
      D2DrlgFileStrc** pMemoryToFree;
      pMemoryToFree = pTxtLvlTbls;
      for (i = 0; i < ITEMS::Items::sgptDataTable->nTxtLvlPrestSize * 6; i++) {
        if (pMemoryToFree[i]) {
          Drlg::Preset::DRLGPRESET_ReleaseDrlgFile(pMemoryToFree + i);
          pMemoryToFree = pTxtLvlTbls;
        }
      }

      D2_FREE_AT(pMemoryToFree, ".\\DATATBLS\\LvlTbls.cpp", 0x2d2);
      pTxtLvlTbls = 0;
    }
    if (!MonsterTbls::sgtDataTable.pTxtLvlPrest) {
      return;
    }

    DataTbls::UnloadBin(MonsterTbls::sgtDataTable.pTxtLvlPrest);
}

D2LvlPrestTxt * __stdcall TXT_LvlPrest_GetLine(int32_t nLvlPrestId) {
    if (nLvlPrestId >= 0 && nLvlPrestId < ITEMS::Items::sgptDataTable->nTxtLvlPrestSize) {
      return MonsterTbls::sgtDataTable.pTxtLvlPrest + nLvlPrestId;
    }

    return nullptr;
}

// 1.14d mac: 001458eb
D2LvlPrestTxt * __fastcall TXT_LvlPrest_FindLineByLevelId(eD2LevelId eLevel) {
    int i = 0;
    if (ITEMS::Items::sgptDataTable->nTxtLvlPrestSize > 0) {
      eD2LevelId* pLevelIdField = &MonsterTbls::sgtDataTable.pTxtLvlPrest->LevelId;
      do {
        if (*pLevelIdField == eLevel) {
          return MonsterTbls::sgtDataTable.pTxtLvlPrest + i;
        }

        i++;
        pLevelIdField += 0x6c;
      } while (i < ITEMS::Items::sgptDataTable->nTxtLvlPrestSize);
    }

    return nullptr;
}

// Parses and compiles the lvlwarp.txt data table into the global pTxtLvlWarp array. Defines 12 fields (Id, SelectX/Y, SelectDX/DY, ExitWalkX/Y, OffsetX/Y, LitVersion, Tiles, Direction) with their struct offsets, then calls CompileTxt to allocate and populate the binary record array from the text file.
// 1.14d mac: 00145938
void __fastcall TXT_AllocTxt_lvlwarp(D2PoolManagerStrc * pMemory) {
    int nTxtLvlWarpSize_lcl;
    D2BinFieldInputStrc lvlwarp[13] = {
      {"Id", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"SelectX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"SelectY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"SelectDX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"SelectDY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"ExitWalkX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"ExitWalkY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"OffsetX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"OffsetY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"LitVersion", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"Tiles", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"Direction", eD2BinFieldInputType::FIELDTYPE_ASCII, 1, 0x2c, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    pTxtLvlWarp = (D2LvlWarpTxt*)DataTbls::CompileTxt(pMemory, "lvlwarp", lvlwarp, &nTxtLvlWarpSize_lcl, 0x30);
    nTxtLvlWarpSize = nTxtLvlWarpSize_lcl;
}

// 1.14d mac: 001459c9
void __stdcall TXT_LvlWarp_Free() {
    DataTbls::UnloadBin(pTxtLvlWarp);
}

D2LvlWarpTxt * __fastcall TXT_LvlWarp_Setup(int32_t nWarpId, uint8_t nDirection) {
    int nWarpIdx;
    uint8_t byDirection;
    if (!pTxtLvlWarp) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x32b);
      exit(-1);
    } else {
      {
        D2LvlWarpTxt* pWarp;
        nWarpIdx = 0;
        pWarp = pTxtLvlWarp;
        if (nTxtLvlWarpSize > 0) {
          do {
            if (pWarp->Id == nWarpId && (nDirection == 0x62 || (byDirection = (uint8_t)pWarp->Direction , byDirection == 0x62) || byDirection == nDirection)) {
              return pWarp;
            }

            nWarpIdx++;
            pWarp++;
          } while (nWarpIdx < nTxtLvlWarpSize);
        }

        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x33a);
        exit(-1);
      }
    }
}

// Compiles lvlmaze.txt into the global sgpTxtLvlMaze table. Defines 7 integer fields (Level, Rooms, Rooms(N), Rooms(H), SizeX, SizeY, Merge) plus an END sentinel, then calls CompileTxt to parse and store the maze generation parameters for each level.
// 1.14d mac: 00145a9d
void __fastcall TXT_AllocTxt_lvlmaze(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc lvlmaze[8] = {
      {"Level", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"Rooms", eD2BinFieldInputType::FIELDTYPE_INT, 0, 4, 0},
      {"Rooms(N)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 8, 0},
      {"Rooms(H)", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0xc, 0},
      {"SizeX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"SizeY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"Merge", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtLvlMaze = (D2LvlMazeTxt*)DataTbls::CompileTxt(pMemory, "lvlmaze", lvlmaze, &nTxtLvlMazeSize, 0x1c);
}

// Compiles lvllight.txt, the per-DS1 light region table (redivivus addition, no original counterpart).
void __fastcall TXT_AllocTxt_lvllight(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc lvllight[12] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0, 0},
      {"File", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 0x20, 0},
      {"X1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x5c, 0},
      {"Y1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x60, 0},
      {"X2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x64, 0},
      {"Y2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x68, 0},
      {"Outdoor", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x6c, 0},
      {"Intensity", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x70, 0},
      {"Red", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x74, 0},
      {"Green", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x78, 0},
      {"Blue", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x7c, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtLvlLight = (D2LvlLightTxt*)DataTbls::CompileTxt(pMemory, "lvllight", lvllight, &nTxtLvlLightSize, 0x80);
}

void __stdcall TXT_FreeTxt_LvlLight() {
    DataTbls::UnloadBin(sgpTxtLvlLight);
    sgpTxtLvlLight = 0;
    nTxtLvlLightSize = 0;
}

// Compiles lvltown.txt, extra level ids that behave as towns (redivivus addition, no original counterpart).
void __fastcall TXT_AllocTxt_lvltown(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc lvltown[2] = {
      {"LevelId", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtLvlTown = (int32_t*)DataTbls::CompileTxt(pMemory, "lvltown", lvltown, &nTxtLvlTownSize, sizeof(int32_t));
}

void __stdcall TXT_FreeTxt_LvlTown() {
    DataTbls::UnloadBin(sgpTxtLvlTown);
    sgpTxtLvlTown = 0;
    nTxtLvlTownSize = 0;
}

BOOL __fastcall LVLTBLS_IsExtraTownLevel(int32_t nLevelId) {
    for (int32_t i = 0; i < nTxtLvlTownSize; i++) {
      if (sgpTxtLvlTown[i] == nLevelId) {
        return 1;
      }
    }

    return 0;
}

// Compiles lvlenv.txt (redivivus addition): the per-level environment and the ground fog. Levels.txt no longer carries the weather, lighting and
// drawing columns; this copies them into the level records the rest of the game reads (D2LevelsTxt, D2LevelDefsTxt), so those readers do not change.
// Runs after levels and leveldefs are compiled.
void __fastcall TXT_AllocTxt_lvlenv(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc lvlenv[22] = {
      {"Id", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x00, 0},
      {"Rain", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x04, 0},
      {"Mud", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x08, 0},
      {"NoPer", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x0c, 0},
      {"IsInside", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x10, 0},
      {"DrawEdges", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14, 0},
      {"LOSDraw", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18, 0},
      {"FloorFilter", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"BlankScreen", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"Intensity", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"Red", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"Green", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"Blue", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"FogDensity", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"FogRed", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"FogGreen", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"FogBlue", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"FogSpeed", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"FogScale", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"FogHeight", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"FogDayCycle", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x50, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtLvlEnv = (D2LvlEnvTxt*)DataTbls::CompileTxt(pMemory, "lvlenv", lvlenv, &nTxtLvlEnvSize, sizeof(D2LvlEnvTxt));
    memset(gapLvlEnvByLevelId, 0, sizeof(gapLvlEnvByLevelId));
    for (int32_t i = 0; i < nTxtLvlEnvSize; i++) {
      D2LvlEnvTxt* pRow = &sgpTxtLvlEnv[i];
      const int32_t nLevelId = pRow->nLevelId;
      if (nLevelId < 0 || nLevelId >= MonsterTbls::sgtDataTable.nTxtLevelsSize || nLevelId >= 0x400) {
        continue;
      }

      gapLvlEnvByLevelId[nLevelId] = pRow;
      D2LevelsTxt* pLevel = &MonsterTbls::sgtDataTable.pTxtLevels[nLevelId];
      pLevel->Rain = (char)pRow->nRain;
      pLevel->Mud = (char)pRow->nMud;
      pLevel->NoPer = (char)pRow->nNoPer;
      pLevel->IsInside = (char)pRow->nIsInside;
      pLevel->DrawEdges = (char)pRow->nDrawEdges;
      pLevel->FloorFilter = pRow->nFloorFilter;
      pLevel->BlankScreen = pRow->nBlankScreen;
      D2LevelDefsTxt* pDefs = &MonsterTbls::sgtDataTable.pTxtLevelDefs[nLevelId];
      pDefs->ColorInfo.Intensity = (char)pRow->nIntensity;
      pDefs->ColorInfo.Red = (char)pRow->nRed;
      pDefs->ColorInfo.Green = (char)pRow->nGreen;
      pDefs->ColorInfo.Blue = (char)pRow->nBlue;
      pDefs->LOSDraw = pRow->nLOSDraw;
    }
}

void __stdcall TXT_FreeTxt_LvlEnv() {
    memset(gapLvlEnvByLevelId, 0, sizeof(gapLvlEnvByLevelId));
    DataTbls::UnloadBin(sgpTxtLvlEnv);
    sgpTxtLvlEnv = 0;
    nTxtLvlEnvSize = 0;
}

// The lvlenv.txt row of a level, or nullptr when it has none.
D2LvlEnvTxt * __fastcall TXT_LvlEnv_GetLine(int32_t nLevelId) {
    if (nLevelId < 0 || nLevelId >= 0x400) {
      return nullptr;
    }

    return gapLvlEnvByLevelId[nLevelId];
}

// Compiles lvloutdoorfill.txt (redivivus addition): the fills the outdoor generator places in each level. Chance is clamped to 0..100.
void __fastcall TXT_AllocTxt_lvloutdoorfill(D2PoolManagerStrc * pMemory) {
    D2BinFieldInputStrc lvloutdoorfill[10] = {
      {"Name", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x1f, 0x00, 0},
      {"Level", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"Kind", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"Preset", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"Place", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x2c, 0},
      {"Chance", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x30, 0},
      {"GridX", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x34, 0},
      {"GridY", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x38, 0},
      {"File", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x3c, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    sgpTxtLvlOutdoorFill = (D2LvlOutdoorFillTxt*)DataTbls::CompileTxt(pMemory, "lvloutdoorfill", lvloutdoorfill, &nTxtLvlOutdoorFillSize, sizeof(D2LvlOutdoorFillTxt));
    for (int32_t i = 0; i < nTxtLvlOutdoorFillSize; i++) {
      D2LvlOutdoorFillTxt* pRow = &sgpTxtLvlOutdoorFill[i];
      if (pRow->nChance < 0) {
        pRow->nChance = 0;
      } else if (pRow->nChance > 100) {
        pRow->nChance = 100;
      }
    }
}

void __stdcall TXT_FreeTxt_LvlOutdoorFill() {
    DataTbls::UnloadBin(sgpTxtLvlOutdoorFill);
    sgpTxtLvlOutdoorFill = 0;
    nTxtLvlOutdoorFillSize = 0;
}

int32_t __fastcall TXT_LvlOutdoorFill_GetCount() {
    return nTxtLvlOutdoorFillSize;
}

D2LvlOutdoorFillTxt * __fastcall TXT_LvlOutdoorFill_GetLine(int32_t nIndex) {
    if (nIndex < 0 || nIndex >= nTxtLvlOutdoorFillSize) {
      return nullptr;
    }

    return &sgpTxtLvlOutdoorFill[nIndex];
}

int32_t __fastcall LVLTBLS_GetLvlLightCount() {
    return nTxtLvlLightSize;
}

D2LvlLightTxt * __fastcall LVLTBLS_GetLvlLightLine(int32_t nIndex) {
    if (!sgpTxtLvlLight || nIndex < 0 || nIndex >= nTxtLvlLightSize) {
      return nullptr;
    }

    return sgpTxtLvlLight + nIndex;
}

// 1.14d mac: 00145b22
void __stdcall TXT_FreeTxt_LvlMaze() {
    DataTbls::UnloadBin(sgpTxtLvlMaze);
}

D2LvlMazeTxt * __fastcall TXT_LvlMaze_FindLineByLevelId(int32_t nLevelId) {
    if (!sgpTxtLvlMaze) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x363);
      exit(-1);
    }

    for (int i = 0; i < nTxtLvlMazeSize; i++) {
      if (sgpTxtLvlMaze[i].Level == nLevelId) {
        return &sgpTxtLvlMaze[i];
      }
    }

    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x36c);
    exit(-1);
}

// Loads and compiles the lvlsub.txt data table into sgpTxtLvlSub via CompileTxt, defining the column layout (Type, File, CheckAll, BordType, GridSize, Dt1Mask, and Prob/Trials/Max for sub-themes 0-9, plus Expansion). Builds gpnLvlSubTypeToIndex, a Type->first-row-index lookup sized to the max Type id. When DRLG preset files are needed (nParam or bGametypeIsOBNetHost set), allocates gpaDrlgLvlSubPresetFiles and preloads each row's preset .ds1 file via AllocDrlgFile (fixing path slashes, skipping expansion-only rows in classic), halting on load failure. Called once during data-table init; no return value.
// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 00145bc6
void __fastcall TXT_AllocTxt_lvlsub(D2PoolManagerStrc * pMemory, int32_t nParam, BOOL bGametypeIsOBNetHost) {
    D2BinFieldInputStrc lvlsub[38] = {
      {"Type", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0, 0},
      {"File", eD2BinFieldInputType::FIELDTYPE_ASCII, 0x3b, 4, 0},
      {"CheckAll", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x40, 0},
      {"BordType", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x44, 0},
      {"GridSize", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x4c, 0},
      {"Dt1Mask", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x48, 0},
      {"Prob0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x11c, 0},
      {"Trials0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x144, 0},
      {"Max0", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x16c, 0},
      {"Prob1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x120, 0},
      {"Trials1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x148, 0},
      {"Max1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x170, 0},
      {"Prob2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x124, 0},
      {"Trials2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x14c, 0},
      {"Max2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x174, 0},
      {"Prob3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x128, 0},
      {"Trials3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x150, 0},
      {"Max3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x178, 0},
      {"Prob4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x12c, 0},
      {"Trials4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x154, 0},
      {"Max4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x17c, 0},
      {"Prob5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x130, 0},
      {"Trials5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x158, 0},
      {"Max5", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x180, 0},
      {"Prob6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x134, 0},
      {"Trials6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x15c, 0},
      {"Max6", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x184, 0},
      {"Prob7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x138, 0},
      {"Trials7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x160, 0},
      {"Max7", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x188, 0},
      {"Prob8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x13c, 0},
      {"Trials8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x164, 0},
      {"Max8", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x18c, 0},
      {"Prob9", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x140, 0},
      {"Trials9", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x168, 0},
      {"Max9", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x190, 0},
      {"Expansion", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x194, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    int nMaxType = 0;
    D2LvlSubTxt* pTxtRows = (D2LvlSubTxt*)DataTbls::CompileTxt(pMemory, "lvlsub", lvlsub, &nTxtLvlSubSize, D2_LVLSUB_RECORD_SIZE);
#if D2_ARCH_X64 || D2_ARCH_ARM64
    {
      static const DataTbls::D2BinRecordSpanStrc aLvlSubSpans[] = {
        {0, 0, 0x50},
        {0x11c, offsetof(D2LvlSubTxt, Prob), D2_LVLSUB_RECORD_SIZE - 0x11c}
      };
      pTxtRows = (D2LvlSubTxt*)DataTbls::WidenBinTable(pTxtRows, nTxtLvlSubSize, D2_LVLSUB_RECORD_SIZE, sizeof(D2LvlSubTxt), aLvlSubSpans, 2);
    }
#endif
    sgpTxtLvlSub = pTxtRows;
    for (int i = 0; i < nTxtLvlSubSize; i++) {
      if (pTxtRows[i].Type > nMaxType) {
        nMaxType = pTxtRows[i].Type;
      }
    }

    if (nMaxType) {
      size_t nAllocSize = (nMaxType + 1) * sizeof(int);
      gpnLvlSubTypeToIndex = (int*)D2_ALLOC_POOL_AT(nullptr, nAllocSize, ".\\DATATBLS\\LvlTbls.cpp", 0x3a6);
      memset(gpnLvlSubTypeToIndex, 0, nAllocSize);
      int nLastType = 0;
      D2LvlSubTxt* pLvlSubTxt = sgpTxtLvlSub;
      for (int i = 0; i < nTxtLvlSubSize; i++) {
        if (pLvlSubTxt[i].Type != nLastType) {
          nLastType = pLvlSubTxt[i].Type;
          gpnLvlSubTypeToIndex[nLastType] = i;
        }
      }
    }

    if (nParam || bGametypeIsOBNetHost) {
      gpaDrlgLvlSubPresetFiles = (D2DrlgFileStrc**)D2_ALLOC_AT(nTxtLvlSubSize * sizeof(D2DrlgFileStrc*), ".\\DATATBLS\\LvlTbls.cpp", 0x3b6);
      memset(gpaDrlgLvlSubPresetFiles, 0, nTxtLvlSubSize * sizeof(D2DrlgFileStrc*));
    }

    D2LvlSubTxt* pLvlSubTxt = sgpTxtLvlSub;
    BOOL bIsExpansion = Fog::D2CheckExpansionGame();
    for (int i = 0; i < nTxtLvlSubSize; i++, pLvlSubTxt++) {
      LVLTBLS_FixPathSlashes("DATA\\GLOBAL\\TILES", pLvlSubTxt->File);
      if ((bIsExpansion || !pLvlSubTxt->Expansion) && (nParam || bGametypeIsOBNetHost)) {
        Drlg::Preset::AllocDrlgFile(&gpaDrlgLvlSubPresetFiles[i], nullptr, pLvlSubTxt->File);
        if (!gpaDrlgLvlSubPresetFiles[i]->nSubstGroups) {
          Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x3c8);
          exit(-1);
        }
      }
    }
}

// Frees all resources associated with the LvlSub (level sub-preset) table. Releases each preset DS1 file handle in gpaDrlgLvlSubPresetFiles, frees the file array, calls DRLGMAZE_FreeRoomPresetData on each sgpTxtLvlSub entry, unloads the compiled bin, and frees the gpnLvlSubTypeToIndex lookup array. Nulls all pointers on completion.
// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 00145e52
void __stdcall TXT_FreeTxt_LvlSub() {
    int i;
    if (gpaDrlgLvlSubPresetFiles) {
      D2DrlgFileStrc** pMemoryToFree;
      pMemoryToFree = gpaDrlgLvlSubPresetFiles;
      for (i = 0; i < nTxtLvlSubSize; i++) {
        if (pMemoryToFree[i]) {
          Drlg::Preset::DRLGPRESET_ReleaseDrlgFile(pMemoryToFree + i);
          pMemoryToFree = gpaDrlgLvlSubPresetFiles;
        }
      }

      D2_FREE_AT(pMemoryToFree, ".\\DATATBLS\\LvlTbls.cpp", 0x3d8);
      gpaDrlgLvlSubPresetFiles = 0;
    }
    if (sgpTxtLvlSub) {
      i = 0;
      if (nTxtLvlSubSize > 0) {
        do {
          Drlg::DRLGTILESUB_FreeDrlgFile(&sgpTxtLvlSub[i]);
          i++;
        } while (i < nTxtLvlSubSize);
      }

      DataTbls::UnloadBin(sgpTxtLvlSub);
      sgpTxtLvlSub = 0;
    }
    if (!gpnLvlSubTypeToIndex) {
      return;
    }

    D2_FREE_POOL_AT(nullptr, gpnLvlSubTypeToIndex, ".\\DATATBLS\\LvlTbls.cpp", 1000);
    gpnLvlSubTypeToIndex = 0;
}

// 1.14d mac: 00145f5a
D2LvlSubTxt * __fastcall TXT_LvlSub_GetLineFromSubType(int32_t nSubType) {
    if (nSubType < 0) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x3f1);
      exit(-1);
    } else if (!sgpTxtLvlSub) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x3f2);
      exit(-1);
    } else {
      if (!gpnLvlSubTypeToIndex) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x3f3);
        exit(-1);
      }

      return sgpTxtLvlSub + gpnLvlSubTypeToIndex[nSubType];
    }
}

// Allocates and populates the pExpansionLvlTbls array (one D2ExpansionLvlTblsTxt per LvlTypes row, 0x1000 bytes each). For each LvlTypes row iterates up to 32 File[] entries (stride 60 bytes); skips entries whose filename starts with "0" and skips expansion-only tiles in classic mode. Calls TILEPROJECT_AllocSlot for each valid tile file.
// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 00145ffc
void __fastcall LVLTBLS_LoadLvlTypeTileLibraries(D2PoolManagerStrc * pMemory) {
    if (!pTxtLvlTypes) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x410);
      exit(-1);
    }

    size_t nAllocSize = nTxtLvlTypesSize << 0xc;
    gpLvlTypeTileLibraries = (D2LvlTypeTileLibrariesStrc*)D2_ALLOC_POOL_AT(nullptr, nAllocSize, ".\\DATATBLS\\LvlTbls.cpp", 0x413);
    memset(gpLvlTypeTileLibraries, 0, nAllocSize);
    D2LvlTypeTileLibrariesStrc* pExpLvlTblsRow = gpLvlTypeTileLibraries;
    BOOL bIsExpansion = Fog::D2CheckExpansionGame();
    for (int i = 0; i < nTxtLvlTypesSize; i++) {
      for (int k = 0; k < 0x20; k++) {
        if (!strcmp(pTxtLvlTypes[i].File[k], "0")) {
          break;
        }
        if (bIsExpansion || !pTxtLvlTypes[i].Expansion) {
          D2CMP::DUNGEON::Dungeon::TILEPROJECT_AllocSlot((uint8_t*)pExpLvlTblsRow, pTxtLvlTypes[i].File[k]);
        }
      }

      pExpLvlTblsRow++;
    }
}

// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 00146136
void __stdcall LVLTBLS_FreeLvlTypeTileLibraries() {
    if (!gpLvlTypeTileLibraries) {
      return;
    }

    D2_FREE_POOL_AT(nullptr, gpLvlTypeTileLibraries, ".\\DATATBLS\\LvlTbls.cpp", 0x43a);
}

// Looks up the automap level ID for a given level name string by linearly scanning a hardcoded name table (stride 0x10, ending before 0x6E7F8F). Returns the zero-based index of the matching entry, or 0 if the input starts with '0'. Halts with an internal error if the table end is exceeded.
static int32_t LVLTBLS_GetAutomapLevelId(char * szLevelName) {
    // Static local variables (originally global data)
    static char gaAutomapLevelNames[36][16] = {
    {
        'N',
        'o',
        'n',
        'e',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'T',
        'o',
        'w',
        'n',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'W',
        'i',
        'l',
        'd',
        'e',
        'r',
        'n',
        'e',
        's',
        's',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'C',
        'a',
        'v',
        'e',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'C',
        'r',
        'y',
        'p',
        't',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'M',
        'o',
        'n',
        'e',
        's',
        't',
        'a',
        'r',
        'y',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'C',
        'o',
        'u',
        'r',
        't',
        'y',
        'a',
        'r',
        'd',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'B',
        'a',
        'r',
        'r',
        'a',
        'c',
        'k',
        's',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'J',
        'a',
        'i',
        'l',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'C',
        'a',
        't',
        'h',
        'e',
        'd',
        'r',
        'a',
        'l',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'C',
        'a',
        't',
        'a',
        'c',
        'o',
        'm',
        'b',
        's',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '1',
        ' ',
        'T',
        'r',
        'i',
        's',
        't',
        'r',
        'a',
        'm',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '2',
        ' ',
        'T',
        'o',
        'w',
        'n',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '2',
        ' ',
        'S',
        'e',
        'w',
        'e',
        'r',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '2',
        ' ',
        'H',
        'a',
        'r',
        'e',
        'm',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '2',
        ' ',
        'B',
        'a',
        's',
        'e',
        'm',
        'e',
        'n',
        't',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '2',
        ' ',
        'D',
        'e',
        's',
        'e',
        'r',
        't',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '2',
        ' ',
        'T',
        'o',
        'm',
        'b',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '2',
        ' ',
        'L',
        'a',
        'i',
        'r',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '2',
        ' ',
        'A',
        'r',
        'c',
        'a',
        'n',
        'e',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '3',
        ' ',
        'T',
        'o',
        'w',
        'n',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '3',
        ' ',
        'J',
        'u',
        'n',
        'g',
        'l',
        'e',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '3',
        ' ',
        'K',
        'u',
        'r',
        'a',
        's',
        't',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '3',
        ' ',
        'S',
        'p',
        'i',
        'd',
        'e',
        'r',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '3',
        ' ',
        'D',
        'u',
        'n',
        'g',
        'e',
        'o',
        'n',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '3',
        ' ',
        'S',
        'e',
        'w',
        'e',
        'r',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '4',
        ' ',
        'T',
        'o',
        'w',
        'n',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '4',
        ' ',
        'M',
        'e',
        's',
        'a',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '4',
        ' ',
        'L',
        'a',
        'v',
        'a',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '5',
        ' ',
        'T',
        'o',
        'w',
        'n',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '5',
        ' ',
        'S',
        'i',
        'e',
        'g',
        'e',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '5',
        ' ',
        'B',
        'a',
        'r',
        'r',
        'i',
        'c',
        'a',
        'd',
        'e',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '5',
        ' ',
        'T',
        'e',
        'm',
        'p',
        'l',
        'e',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '5',
        ' ',
        'I',
        'c',
        'e',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '5',
        ' ',
        'B',
        'a',
        'a',
        'l',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    },
    {
        '5',
        ' ',
        'L',
        'a',
        'v',
        'a',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00',
        '\x00'
    }
}; D2_STATIC_GUARD(gaAutomapLevelNames, "D2Common::DATATBLS::LvlTbls::LVLTBLS_GetAutomapLevelId::gaAutomapLevelNames");

    if (szLevelName[0] != '0') {
      for (int nLevelId = 0; nLevelId < 36; nLevelId++) {
        if (!strcmp(szLevelName, gaAutomapLevelNames[nLevelId])) {
          return nLevelId;
        }
      }

      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x4a5);
      exit(-1);
    }

    return 0;
}

// Linear search through a hardcoded table of tile-name strings (e.g. "fl") to resolve an automap tile name to its integer tile ID. Returns 0 if the name starts with '0' or matches the first entry; halts with an internal error if the table end is overrun. In: szTileName (EDI). Out: matching tile ID or 0.
static int32_t LVLTBLS_GetAutomapTileId(char * szTileName) {
    if (szTileName[0] != '0') {
      for (int nTileId = 0; nTileId < 20; nTileId++) {
        if (!strcmp(szTileName, gaAutomapTileNames[nTileId])) {
          return nTileId;
        }
      }

      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x4d0);
      exit(-1);
    }

    return 0;
}

// Loads and compiles automap.txt into the runtime AutoMap level tables. Initializes the data-table seed, declares the column schema (LevelName, TileName, Style, Start/EndSequence, Cel1-4), and compiles it via CompileTxt. Allocates a 32-byte-per-row AutoMapLvlTbls array, then per row resolves the automap level id and tile id, copies style/sequence and cel fields, and counts the valid (non -1) cels (halts if a row has zero cels). Then resets the gpaAutoMapRelated index table to -1 and builds, per level type, the start index + count of contiguous same-type rows. Side effects: allocates server memory, fills global automap tables; unrecoverable-halt on bad rows. Server-side D2Common DataTbls (LvlTbls).
// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 0014617b
void __fastcall TXT_AllocTxt_automap(D2PoolManagerStrc * pMemory) {
    // Static local variables (originally global data)
    static int nTxtAutoMapSize; D2_STATIC_GUARD_BSS(nTxtAutoMapSize, "D2Common::DATATBLS::LvlTbls::TXT_AllocTxt_automap::nTxtAutoMapSize");

    int nTxtAutomapSize;
    Seed::SEED_InitDefault(psDataTableSeed);
    Seed::InitSeed_Param_666(psDataTableSeed, 0);
    D2BinFieldInputStrc automap[10] = {
      {"LevelName", eD2BinFieldInputType::FIELDTYPE_ASCII, 0xf, 0, 0},
      {"TileName", eD2BinFieldInputType::FIELDTYPE_ASCII, 7, 0x10, 0},
      {"Style", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x18, 0},
      {"StartSequence", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x19, 0},
      {"EndSequence", eD2BinFieldInputType::FIELDTYPE_CHAR, 0, 0x1a, 0},
      {"Cel1", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x1c, 0},
      {"Cel2", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x20, 0},
      {"Cel3", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x24, 0},
      {"Cel4", eD2BinFieldInputType::FIELDTYPE_INT, 0, 0x28, 0},
      {"end", eD2BinFieldInputType::FIELDTYPE_END, 0, 0, 0}
    };
    D2AutomapTxt* pTxtAutomap = (D2AutomapTxt*)DataTbls::CompileTxt(pMemory, "automap", automap, &nTxtAutomapSize, 0x2c);
    D2AutoMapLvlTbls* pAutoMapLvlTbls_lcl = (D2AutoMapLvlTbls*)D2_ALLOC_POOL_AT(nullptr, nTxtAutomapSize * sizeof(D2AutoMapLvlTbls), ".\\DATATBLS\\LvlTbls.cpp", 0x4f7);
    memset(pAutoMapLvlTbls_lcl, 0, nTxtAutomapSize * sizeof(D2AutoMapLvlTbls));
    for (int nTxtRow = 0; nTxtRow < nTxtAutomapSize; nTxtRow++) {
      D2AutomapTxt* pTxtRow = &pTxtAutomap[nTxtRow];
      D2AutoMapLvlTbls* pLvlRow = &pAutoMapLvlTbls_lcl[nTxtRow];
      pLvlRow->nLevelType = LVLTBLS_GetAutomapLevelId(pTxtRow->LevelName);
      pLvlRow->nOrientation = LVLTBLS_GetAutomapTileId(pTxtRow->TileName);
      pLvlRow->nStyle = pTxtRow->Style;
      pLvlRow->nStartSequence = pTxtRow->StartSequence;
      pLvlRow->nEndSequence = pTxtRow->EndSequence;
      pLvlRow->nCellNo[0] = pTxtRow->Cell[0];
      pLvlRow->nCellNo[1] = pTxtRow->Cell[1];
      pLvlRow->nCellNo[2] = pTxtRow->Cell[2];
      pLvlRow->nCellNo[3] = pTxtRow->Cell[3];
      pLvlRow->nSize = 0;
      for (int nCel = 0; nCel < (int)_countof(pLvlRow->nCellNo); nCel++) {
        if (pLvlRow->nCellNo[nCel] == -1) {
          break;
        }

        pLvlRow->nSize++;
      }

      if (!pLvlRow->nSize) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), (int32_t)0x50d);
        exit(-1);
      }
    }

    DataTbls::UnloadBin(pTxtAutomap);
    pAutoMapLvlTbls = pAutoMapLvlTbls_lcl;
    nTxtAutoMapSize = nTxtAutomapSize;
    for (int nType = 0; nType < (int)_countof(gpaAutoMapRelated); nType++) {
      gpaAutoMapRelated[nType].nIndex = -1;
      gpaAutoMapRelated[nType].nCount = -1;
    }

    int nAutoMapRow = 0;
    while (nAutoMapRow < nTxtAutomapSize) {
      int nLevelType = pAutoMapLvlTbls_lcl[nAutoMapRow].nLevelType;
      gpaAutoMapRelated[nLevelType].nIndex = nAutoMapRow;
      while (nAutoMapRow + 1 < nTxtAutomapSize && nLevelType == pAutoMapLvlTbls_lcl[nAutoMapRow + 1].nLevelType) {
        nAutoMapRow++;
      }

      nAutoMapRow++;
      gpaAutoMapRelated[nLevelType].nCount = nAutoMapRow;
    }

    if (!(nAutoMapRow <= nTxtAutomapSize)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x528);
      exit(-1);
    }

    return;
}

// 1.14d mac: 00146543
int32_t __fastcall GetRandomCellNo(int32_t nLevelType, int32_t nOrientation, int32_t nIndex, int32_t nSubIndex) {
    if (!nLevelType) {
      return -1;
    }

    int nFirst = gpaAutoMapRelated[nLevelType].nIndex;
    int nCount = gpaAutoMapRelated[nLevelType].nCount;
    if (nFirst == -1) {
      return -1;
    }
    if (nCount == -1) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x53b);
      exit(-1);
    }

    for (int i = nFirst; i < nCount; i++) {
      if (pAutoMapLvlTbls[i].nLevelType == nLevelType && pAutoMapLvlTbls[i].nOrientation == nOrientation
        && (pAutoMapLvlTbls[i].nStyle == 0xff || pAutoMapLvlTbls[i].nStyle == nIndex)
        && (pAutoMapLvlTbls[i].nStartSequence == 0xff || (pAutoMapLvlTbls[i].nStartSequence <= nSubIndex && pAutoMapLvlTbls[i].nEndSequence >= nSubIndex))) {
        D2AutoMapLvlTbls* pEntries = pAutoMapLvlTbls;
        return pEntries[i].nCellNo[Seed::RANDOM_RandomNumberSelector(psDataTableSeed, pAutoMapLvlTbls[i].nSize)];
      }
    }

    return -1;
}

// @sourcefile .\DATATBLS\LvlTbls.cpp
// 1.14d mac: 0014664e
void __stdcall FreeAutoMapLvlTbls() {
    if (pAutoMapLvlTbls) {
      D2_FREE_POOL_AT(nullptr, pAutoMapLvlTbls, ".\\DATATBLS\\LvlTbls.cpp", 0x551);
    }

    pAutoMapLvlTbls = 0;
}

} // namespace D2Common::DATATBLS::LvlTbls

// =============================================================================
// Co-located global data definitions
// =============================================================================

namespace D2Common::DATATBLS::LvlTbls {

// Initialized scalars

D2LvlTypesTxt * pTxtLvlTypes = 0; D2_GLOBAL_GUARD(pTxtLvlTypes, "D2Common::DATATBLS::LvlTbls::pTxtLvlTypes");

} // namespace D2Common::DATATBLS::LvlTbls
