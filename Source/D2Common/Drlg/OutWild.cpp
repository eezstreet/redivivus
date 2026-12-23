#include "Source/D2Common/Drlg/OutWild.h"
#include "Source/D2Common/Drlg/D2DrlgLevelStrc.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/Drlg/Drlg.h"
#include "Source/D2Common/Drlg/DrlgGrid.h"
#include "Source/D2Common/Drlg/OutPlace.h"
#include "Source/D2Common/Drlg/Outdoors.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/Drlg/OutDesr.data.h"

#ifndef D2_DEFINED_D2TombCanyonPresetStrc
#define D2_DEFINED_D2TombCanyonPresetStrc
struct D2TombCanyonPresetStrc {
    /* 0x00 */ int nPresetId;
    /* 0x04 */ int nVariant;
    /* 0x08 */ int nX;
    /* 0x0C */ int nY;
};
#endif // D2_DEFINED_D2TombCanyonPresetStrc
#ifndef D2_DEFINED_D2TombCanyonPresetRegionStrc
#define D2_DEFINED_D2TombCanyonPresetRegionStrc
D2_PACKED_BEGIN struct __attribute__((packed)) D2TombCanyonPresetRegionStrc {
    /* 0x00 */ D2TombCanyonPresetStrc aTombEntries[9]; // PlaceTombEntriesInCanyon walks exactly 9 of these
    /* 0x90 */ int aPresetVariants[24]; // 12 rows of 2; DRLGOUTROOM_GetPresetVariantFromGridCell folds the base to 0x6f2680
}; D2_PACKED_END
#endif // D2_DEFINED_D2TombCanyonPresetRegionStrc

namespace D2Common::Drlg::OutWild {

// Checks whether the entire grid column at nX is empty (no flags set), returns TRUE if empty.
// 1.14d mac: 0015de10
static BOOL DRLGOUTROOM_IsGridColumnEmpty(D2DrlgLevelStrc * pLevel, int nX) {
    int nY;
    D2DrlgLevelDataWildernessLevel* pLevelData = pLevel->pDrlgLevelData.pDrlgLevelOutdoorsData;
    for (nY = 0; nY < pLevelData->nGridCoordsHeight; nY++) {
      uint32_t nGridFlags;
      nGridFlags = DrlgGrid::GetGridFlags(&pLevelData->sGridOutdoor, nX, nY);
      if (nGridFlags & 2) {
        return 0;
      }

      nGridFlags = DrlgGrid::GetGridFlags(&pLevelData->sGridOutdoor, nX + 1, nY);
      if (nGridFlags & 2) {
        return 0;
      }
    }

    return 1;
}

// Returns a preset variant index from a grid cell's flags and preset type. For type 0, checks bit 0x100 to choose variant 0 or 3. For type 7 with flags matching 0x30000, returns variant 3. Otherwise indexes into the variant lookup table at data_006f2680, choosing between two columns based on the bAlternate stack arg.
static int __stdcall DRLGOUTROOM_GetPresetVariantFromGridCell(uint32_t nGridFlags, int nPresetType, int bReturnPresetId) {
    if (nPresetType) {
      if (nPresetType == 7 && (nGridFlags & 0xf0000) == 0x30000) {
        return 3;
      }
      if (bReturnPresetId) {
        return (&gaTombCanyonPresetOffsets.aTombEntries[7].nPresetId)[nPresetType * 2];
      }

      return (&gaTombCanyonPresetOffsets.aTombEntries[7].nVariant)[nPresetType * 2];
    }

    return nGridFlags & 0x100 ? 0 : 3;
}

// Finds and places a river crossing preset pair in an outdoor wilderness level. Uses the level seed to pick a random starting row among usable grid rows (excluding top/bottom edge), then iterates rows looking for two horizontally adjacent cells whose grid flags both have bits 0x30000 set (river tile markers). On match, spawns preset 0x1c at both X positions; the second spawn variant depends on whether the road flag (dwFlags&4) is set.
static void __stdcall DRLGOUTROOM_PlaceRiverCrossingPreset(D2DrlgLevelStrc * pDrlgLevelStrc, int nCrossingX) {
    D2DrlgLevelDataWildernessLevel* pWildData = pDrlgLevelStrc->pDrlgLevelData.pDrlgLevelOutdoorsData;
    uint32_t dwBridge = pWildData->dwFlags & 4;
    int nRowRange = pWildData->nGridCoordsHeight - 2;
    int nRand = D2_SeedRollLimited(&pDrlgLevelStrc->sSeed, nRowRange);
    for (int nRow = 0; nRow < nRowRange; ++nRow) {
      int nY = (nRand + nRow) % nRowRange + 1;
      if (dwBridge) {
        if (!Outdoors::DRLGOUTDOOR_IsGridCellEmpty(pDrlgLevelStrc, nCrossingX - 1, nY)) {
          continue;
        }
      } else {
        if (!Outdoors::DRLGOUTDOOR_IsGridCellEmpty(pDrlgLevelStrc, nCrossingX - 1, nY)) {
          continue;
        }
        if (!Outdoors::DRLGOUTDOOR_IsGridCellEmpty(pDrlgLevelStrc, nCrossingX + 2, nY)) {
          continue;
        }
      }

      if ((DrlgGrid::GetGridFlags(&pWildData->sGridOutdoor, nCrossingX, nY) & 0xf0000) == 0x30000 && (DrlgGrid::GetGridFlags(&pWildData->sGridOutdoor, nCrossingX + 1, nY) & 0xf0000) == 0x30000) {
        Outdoors::SpawnOutdoorLevelPresetEx(pDrlgLevelStrc, nCrossingX, nY, 28, 1, 0);
        Outdoors::SpawnOutdoorLevelPresetEx(pDrlgLevelStrc, nCrossingX + 1, nY, 28, dwBridge ? 3 : 2, 0);
        return;
      }
    }
}

// Spawns border column presets (0x1A and 0x1B) for two adjacent columns. Iterates all Y rows, determining the preset orientation from grid flags using lookup tables. If the level has road flags (0x14), also places a road transition preset. Called by FillBorderCornersAndPresets and SpawnTownTransitionsAndCaves.
// 1.14d mac: 0015de75
void __stdcall DRLGOUTROOM_SpawnVerticalBorderPresets(D2DrlgLevelStrc * pLevel, int32_t nColumn) {
    int nVariant;
    int nX;
    D2DrlgLevelDataWildernessLevel* pWildData = pLevel->pDrlgLevelData.pDrlgLevelOutdoorsData;
    int nY = 0;
    if (pWildData->nGridCoordsHeight > 0) {
      uint32_t nGridFlags;
      nX = nColumn + 1;
      do {
        nGridFlags = DrlgGrid::GetGridFlags(&pWildData->sGridOutdoor, nColumn, nY);
        nVariant = DrlgGrid::GetGridFlags(&pWildData->sGridPreset, nColumn, nY);
        if (nVariant) {
          if (nVariant == 7 && (nGridFlags & 0xf0000) == 0x30000) {
            nVariant = 3;
          } else {
            nVariant = (&gaTombCanyonPresetOffsets.aTombEntries[7].nPresetId)[nVariant * 2];
          }
        } else {
          nVariant = nGridFlags & 0x100 ? 0 : 3;
        }

        Outdoors::SpawnOutdoorLevelPresetEx(pLevel, nColumn, nY, 0x1a, nVariant, 0);
        nGridFlags = DrlgGrid::GetGridFlags(&pWildData->sGridOutdoor, nX, nY);
        nVariant = DrlgGrid::GetGridFlags(&pWildData->sGridPreset, nX, nY);
        if (nVariant) {
          if (nVariant == 7 && (nGridFlags & 0xf0000) == 0x30000) {
            nVariant = 3;
          } else {
            nVariant = (&gaTombCanyonPresetOffsets.aTombEntries[7].nVariant)[nVariant * 2];
          }
        } else {
          nVariant = nGridFlags & 0x100 ? 0 : 3;
        }

        Outdoors::SpawnOutdoorLevelPresetEx(pLevel, nX, nY, 0x1b, nVariant, 0);
        nY++;
      } while (nY < pWildData->nGridCoordsHeight);
    }
    if (!(pWildData->dwFlags & 0x14)) {
      return;
    }

    DRLGOUTROOM_PlaceRiverCrossingPreset(pLevel, nColumn);
}

static inline BOOL DRLGOUTROOM_IsBorderCornerInline(D2DrlgVertexStrc * pVertex, D2DrlgVertexStrc * pPrevious) {
    D2DrlgVertexStrc* pNext = pVertex->pNext;
    if (pVertex->nPosX < pNext->nPosX && pPrevious->nPosY > pVertex->nPosY && !(pVertex->dwFlags & 1) && !(pPrevious->dwFlags & 1)) {
      return TRUE;
    }
    if (pVertex->nPosY > pNext->nPosY && pPrevious->nPosX > pVertex->nPosX && !(pVertex->dwFlags & 1) && !(pPrevious->dwFlags & 1)) {
      return TRUE;
    }

    return FALSE;
}

static inline BOOL DRLGOUTROOM_IsJunctionVertexInline(D2DrlgVertexStrc * pVertex) {
    D2DrlgVertexStrc* pNext = pVertex->pNext;
    if (pVertex->nPosX < pVertex->pNext->nPosX && pNext->nPosY < pNext->pNext->nPosY && !(pVertex->dwFlags & 1) && !(pNext->dwFlags & 1)) {
      return TRUE;
    }
    if (pVertex->nPosY > pVertex->pNext->nPosY && pNext->nPosX < pNext->pNext->nPosX && !(pVertex->dwFlags & 1) && !(pNext->dwFlags & 1)) {
      return TRUE;
    }

    return FALSE;
}

static inline BOOL DRLGOUTROOM_IsBorderRunEndInline(D2DrlgVertexStrc * pVertex) {
    D2DrlgVertexStrc* pNext = pVertex->pNext;
    if (pVertex->nPosY < pNext->nPosY) {
      return TRUE;
    }
    if (pVertex->nPosX > pNext->nPosX) {
      return TRUE;
    }
    if (pVertex->dwFlags & 1) {
      return TRUE;
    }
    if (pNext->dwFlags & 1) {
      return TRUE;
    }

    return FALSE;
}

// Marks contiguous border spans where rooms meet at corners.
static void DRLGOUTROOM_MarkBorderJunctions(D2DrlgLevelStrc * pLevel) {
    D2DrlgLevelDataWildernessLevel* pWildData = pLevel->pDrlgLevelData.pDrlgLevelOutdoorsData;
    D2DrlgVertexStrc* pVertex = pWildData->pVertices;
    D2DrlgVertexStrc* pPrevious = pVertex;
    BOOL bComplete = FALSE;
    while (pPrevious->pNext != pVertex) {
      pPrevious = pPrevious->pNext;
    }

    do {
      if (DRLGOUTROOM_IsBorderCornerInline(pVertex, pPrevious)) {
        D2DrlgVertexStrc* pFirst = pVertex;
        D2DrlgVertexStrc* pJunction = nullptr;
        do {
          if (pVertex == pWildData->pVertices) {
            bComplete = TRUE;
          }
          if (DRLGOUTROOM_IsBorderRunEndInline(pVertex)) {
            break;
          }
          if (DRLGOUTROOM_IsJunctionVertexInline(pVertex)) {
            pJunction = pVertex;
          }

          pVertex = pVertex->pNext;
        } while (pVertex != pFirst);

        if (pJunction) {
          D2DrlgVertexStrc* pMark = pFirst;
          for (; pMark != pJunction; pMark = pMark->pNext) {
            pMark->nDirection = 1;
          }

          pMark->nDirection = 1;
          pWildData->dwFlags |= 0x20;
        }
      }

      pPrevious = pVertex;
      pVertex = pVertex->pNext;
    } while (!bComplete && pVertex != pWildData->pVertices);
}

// Spawns a corner fill preset at grid coordinates (nX, nY) to fill gaps in outdoor room layouts.
// 1.14d mac: 0015e159
static BOOL __stdcall DRLGOUTROOM_SpawnCornerFillPreset(D2DrlgLevelStrc * pLevel, int nX, int nY) {
    D2DrlgLevelDataWildernessLevel* pWildData = pLevel->pDrlgLevelData.pDrlgLevelOutdoorsData;
    switch (DrlgGrid::GetGridFlags(&pWildData->sGridPreset, nX, nY)) {
      case 0x10:
        Outdoors::SpawnOutdoorLevelPresetEx(pLevel, nX, nY, 0x19, -1, 0);
        break;
      case 0x11:
        Outdoors::SpawnOutdoorLevelPresetEx(pLevel, nX, nY, 0x18, -1, 0);
        break;
      default:
        return 0;
    }

    pWildData->dwFlags |= 0x40;
    return 1;
}

// Redivivus: rolls the Chance (0..100) of a lvloutdoorfill.txt row against the level seed.
static BOOL DRLGOUTROOM_RollOutdoorFill(D2DrlgLevelStrc * pLevel, D2LvlOutdoorFillTxt * pFill) {
    if (pFill->nChance <= 0) {
      return FALSE;
    }
    if (pFill->nChance >= 100) {
      return TRUE;
    }

    return (int32_t)D2_SeedRollLimited(&pLevel->sSeed, 100) < pFill->nChance;
}

// Redivivus: the first lvloutdoorfill.txt row of a level that gates its cave entrance, or nullptr when the level has none (the cave is then always placed).
static D2LvlOutdoorFillTxt * DRLGOUTROOM_FindCaveEntranceFill(D2DrlgLevelStrc * pLevel) {
    const int32_t nCount = D2Common::DATATBLS::LvlTbls::TXT_LvlOutdoorFill_GetCount();
    for (int32_t i = 0; i < nCount; ++i) {
      D2LvlOutdoorFillTxt* pFill = D2Common::DATATBLS::LvlTbls::TXT_LvlOutdoorFill_GetLine(i);
      if (pFill->nLevelId == (int32_t)pLevel->eD2LevelId && pFill->nKind == D2_OUTDOORFILL_KIND_CAVE) {
        return pFill;
      }
    }

    return nullptr;
}

// Redivivus: places the lvloutdoorfill.txt rows of one kind for the level, in file order (replaces the per-level switch of the original game).
static void DRLGOUTROOM_SpawnOutdoorFills(D2DrlgLevelStrc * pLevel, int32_t nKind) {
    const int32_t nCount = D2Common::DATATBLS::LvlTbls::TXT_LvlOutdoorFill_GetCount();
    for (int32_t i = 0; i < nCount; ++i) {
      D2LvlOutdoorFillTxt* pFill = D2Common::DATATBLS::LvlTbls::TXT_LvlOutdoorFill_GetLine(i);
      if (pFill->nLevelId != (int32_t)pLevel->eD2LevelId) {
        continue;
      }

      // A cave entrance row that names its own placement is placed here like any other preset.
      const BOOL bTableCave = nKind == D2_OUTDOORFILL_KIND_PRESET && pFill->nKind == D2_OUTDOORFILL_KIND_CAVE && pFill->nPlace >= 0 && pFill->nPreset >= 0;
      if (pFill->nKind != nKind && !bTableCave) {
        continue;
      }
      if (!DRLGOUTROOM_RollOutdoorFill(pLevel, pFill)) {
        continue;
      }

      if (nKind == D2_OUTDOORFILL_KIND_WAYPOINT) {
        Outdoors::SpawnAct12Waypoint(pLevel);
      } else if (nKind == D2_OUTDOORFILL_KIND_PRESET) {
        if (pFill->nPlace == D2_OUTDOORFILL_PLACE_FIXED) {
          Outdoors::SpawnOutdoorLevelPresetEx(pLevel, pFill->nGridX, pFill->nGridY, pFill->nPreset, pFill->nFile, 0);
        } else if (pFill->nPlace == D2_OUTDOORFILL_PLACE_ROADSIDE) {
          Outdoors::SpawnRandomOutdoorDS1(pLevel, pFill->nPreset, pFill->nFile);
        } else {
          Outdoors::SpawnOutdoorLevelPreset(pLevel, pFill->nPreset, pFill->nFile, 0, 0xf);
        }
      }
    }
}

// Outdoor DRLG finalization for a wilderness level (skips eD2LevelId 0x27). Driven by the level data's dwFlags: optionally spawns vertical border presets along the second-to-last grid column (if that column is empty); seed-randomly iterates the grid in row- or column-major order placing corner-fill presets (SpawnCornerFillPreset), halting via Fog ErrorManager if the grid loop completes without success; and finally (flags &0x1c, not &0x40) picks a seed-random edge position and spawns one outdoor level preset (SpawnOutdoorLevelPresetEx), then sets the 0x40 done-flag. Consumes pLevel->sSeed for randomness.
void __stdcall DRLGOUTROOM_FillBorderCornersAndPresets(D2DrlgLevelStrc * pLevel) {
    if (pLevel->eD2LevelId == 0x27) {
      return;
    }

    int nX;
    int nY;
    D2DrlgLevelDataWildernessLevel* pWildData = pLevel->pDrlgLevelData.pDrlgLevelOutdoorsData;
    if (pWildData->dwFlags & 0xc) {
      nX = pWildData->nGridCoordsWidth - 2;
      if (DRLGOUTROOM_IsGridColumnEmpty(pLevel, nX)) {
        DRLGOUTROOM_SpawnVerticalBorderPresets(pLevel, nX);
      }
    }

    if ((pWildData->dwFlags & 0x20) && !(pWildData->dwFlags & 0x40)) {
      BOOL bSpawned = 0;
      if (D2_SeedRoll(&pLevel->sSeed) & 1) {
        for (nX = 0; nX < pWildData->nGridCoordsHeight; ++nX) {
          if (bSpawned) {
            break;
          }
          for (nY = 0; nY < pWildData->nGridCoordsWidth; ++nY) {
            if (bSpawned) {
              break;
            }
            bSpawned = DRLGOUTROOM_SpawnCornerFillPreset(pLevel, nX, nY);
          }
        }
      } else {
        for (nY = 0; nY < pWildData->nGridCoordsHeight; ++nY) {
          if (bSpawned) {
            break;
          }
          for (nX = 0; nX < pWildData->nGridCoordsWidth; ++nX) {
            if (bSpawned) {
              break;
            }
            bSpawned = DRLGOUTROOM_SpawnCornerFillPreset(pLevel, nX, nY);
          }
        }
      }

      if (!bSpawned) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x194);
        exit(-1);
      }
    }

    if ((pWildData->dwFlags & 0x1c) && !(pWildData->dwFlags & 0x40)) {
      int nCornerX = pWildData->nGridCoordsWidth - ((pWildData->dwFlags & 0x10) ? 4 : 5);
      int nCornerY = pWildData->nGridCoordsHeight - 4;
      const int nRand = D2_SeedRoll(&pLevel->sSeed) & 3;
      if (nRand % 2) {
        nCornerX = 3;
      }
      if (nRand / 2) {
        nCornerY = 3;
      }
      D2LvlOutdoorFillTxt* pCaveFill = DRLGOUTROOM_FindCaveEntranceFill(pLevel);
      if (!pCaveFill || (pCaveFill->nPlace < 0 && DRLGOUTROOM_RollOutdoorFill(pLevel, pCaveFill))) {
        int32_t nCavePreset = pLevel->eD2LevelId == 2 ? 0x34 : 0x33;
        if (pCaveFill && pCaveFill->nPreset >= 0) {
          nCavePreset = pCaveFill->nPreset;
        }
        Outdoors::SpawnOutdoorLevelPresetEx(pLevel, nCornerX, nCornerY, nCavePreset, -1, 0);
      }
      pWildData->dwFlags |= 0x40;
    }
}

// Spawns outdoor level border presets (town transitions, caves, vertical dividers) for pLevel based on wilderness flags. Handles the central column divider (dwFlags bit 4), the four cardinal border exits (bits 7-10), and the mandatory town wayback preset (0x33/preset 15). Aborts with an unrecoverable error if the wayback preset fails to place. Skips level 0x27 (Harrogath interior).
static void SpawnTownTransitionsAndCaves(D2DrlgLevelStrc * pLevel) {
    int nMidColumn;
    if (pLevel->eD2LevelId == 0x27) {
      return;
    }

    D2DrlgLevelDataWildernessLevel* pWildData2 = pLevel->pDrlgLevelData.pDrlgLevelOutdoorsData;
    if (pWildData2->dwFlags & 0x10) {
      BOOL bColumnEmpty;
      nMidColumn = pWildData2->nGridCoordsWidth / 2 - 1;
      bColumnEmpty = DRLGOUTROOM_IsGridColumnEmpty(pLevel, nMidColumn);
      if (bColumnEmpty) {
        DRLGOUTROOM_SpawnVerticalBorderPresets(pLevel, nMidColumn);
      }
    }
    if (pWildData2->dwFlags & 0x80) {
      Outdoors::SpawnOutdoorLevelPresetEx(pLevel, 0, 0, 3, 1, 0);
    }
    if (pWildData2->dwFlags & 0x100) {
      Outdoors::SpawnOutdoorLevelPresetEx(pLevel, pWildData2->nGridCoordsWidth - 7, 0, 3, 2, 0);
    }
    if (pWildData2->dwFlags & 0x200) {
      Outdoors::SpawnOutdoorLevelPresetEx(pLevel, 0, 1, 2, 1, 0);
    }
    if (pWildData2->dwFlags & 0x400) {
      Outdoors::SpawnOutdoorLevelPresetEx(pLevel, 0, pWildData2->nGridCoordsHeight - 6, 2, 1, 0);
    }
    if (pWildData2->dwFlags & 0x40) {
      return;
    }

    D2LvlOutdoorFillTxt* pCaveFill = DRLGOUTROOM_FindCaveEntranceFill(pLevel);
    if (pCaveFill && (pCaveFill->nPlace >= 0 || !DRLGOUTROOM_RollOutdoorFill(pLevel, pCaveFill))) {
      pWildData2->dwFlags |= 0x40;
      return;
    }

    int32_t nCavePreset = pLevel->eD2LevelId == 2 ? 0x34 : 0x33;
    if (pCaveFill && pCaveFill->nPreset >= 0) {
      nCavePreset = pCaveFill->nPreset;
    }
    if (pLevel->eD2LevelId == 2) {
      D2DrlgCoordStrc* pCoords = (D2DrlgCoordStrc*)&GetLevelAndAlloc(pLevel->pDrlg, 1)->sCoordinatesAndSize;
      nMidColumn = Outdoors::SpawnPresetFarAway(pLevel, pCoords, nCavePreset, -1, 1, 0xf);
    } else {
      nMidColumn = Outdoors::SpawnOutdoorLevelPreset(pLevel, nCavePreset, -1, 1, 0xf);
    }
    if (!nMidColumn) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x1e5);
      exit(-1);
    }

    pWildData2->dwFlags |= 0x40;
}

// The fills of an Act 1 outdoor level (cottages, camps, corrals, cairn, tower, ...) come from lvloutdoorfill.txt.
static void DRLGOUTROOM_SpawnAct1LevelPresets(D2DrlgLevelStrc * pLevel) {
    DRLGOUTROOM_SpawnOutdoorFills(pLevel, D2_OUTDOORFILL_KIND_PRESET);
}

// 1.14d mac: 0015d2a2
void __fastcall InitAct1OutdoorLevel(D2DrlgLevelStrc * pLevel) {
    int eLevelId = pLevel->eD2LevelId;
    if (eLevelId != 2 && eLevelId != 3 && eLevelId != 0x11) {
      DRLGOUTROOM_MarkBorderJunctions(pLevel);
    }

    OutPlace::SetOutGridLinkFlags(pLevel);
    OutPlace::PlaceAct1245OutdoorBorders(pLevel);
    if (pLevel->eD2LevelId >= 2 && pLevel->eD2LevelId <= 7) {
      Outdoors::AddAct124SecondaryBorder(pLevel, 0, 4);
      DRLGOUTROOM_FillBorderCornersAndPresets(pLevel);
      Outdoors::AddAct124SecondaryBorder(pLevel, 1, 4);
      Outdoors::AddAct124SecondaryBorder(pLevel, 2, 4);
      SpawnTownTransitionsAndCaves(pLevel);
      Outdoors::AddAct124SecondaryBorder(pLevel, 3, 4);
      DRLGOUTROOM_LinkOutdoorRoomExits(pLevel);
    }
    if (pLevel->eD2LevelId == 0x27) {
      Outdoors::AddAct124SecondaryBorder(pLevel, 0, 4);
      Outdoors::AddAct124SecondaryBorder(pLevel, 1, 4);
      Outdoors::AddAct124SecondaryBorder(pLevel, 2, 4);
      Outdoors::AddAct124SecondaryBorder(pLevel, 3, 4);
    }
    DRLGOUTROOM_SpawnOutdoorFills(pLevel, D2_OUTDOORFILL_KIND_WAYPOINT);
    if (pLevel->eD2LevelId >= 2 && pLevel->eD2LevelId <= 7) {
      Outdoors::SpawnAct12Shrines(pLevel, 5);
    }

    DRLGOUTROOM_SpawnAct1LevelPresets(pLevel);
}

static void * keep_0067fcd0 = (0 ? (DRLGOUTROOM_GetPresetVariantFromGridCell(*(uint32_t *)0, *(int *)0, *(int *)0), (void *)0) : (void *)0);
static void * keep_0067ffb0 = (0 ? (DRLGOUTROOM_IsBorderCornerInline(*(D2DrlgVertexStrc * *)0, *(D2DrlgVertexStrc * *)0), (void *)0) : (void *)0);
static void * keep_0067fff0 = (0 ? (DRLGOUTROOM_IsJunctionVertexInline(*(D2DrlgVertexStrc * *)0), (void *)0) : (void *)0);
static void * keep_00680040 = (0 ? (DRLGOUTROOM_IsBorderRunEndInline(*(D2DrlgVertexStrc * *)0), (void *)0) : (void *)0);

} // namespace D2Common::Drlg::OutWild