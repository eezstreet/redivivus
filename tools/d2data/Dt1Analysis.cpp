// The analysis behind d2_unused_dt1 and d2_dt1_sheets.
//
// How the game picks tiles, and what this follows:
//   - A level has a level type (Levels.txt LevelType). LvlTypes.txt lists up to 32 DT1 files
//     for each type. A preset map (LvlPrest.txt row) loads the files whose bit is set in its
//     Dt1Mask, so a file nobody's mask selects is never read.
//   - A map (DS1) asks for tiles by orientation, main index and sub index. Every tile in the
//     loaded files with that key can be picked (by rarity), so the key is the unit of use.
//   - Outdoor levels (DrlgType 3) place tiles from code, and some files are named in code
//     (the town floors, blank.dt1 ...). The DS1 check is not conclusive for those files, so
//     they are flagged instead of getting a verdict on their tiles.
// Tiles of orientation 3 and 4 (wall corners) count as used when a DS1 uses a wall with the
// same index, because the room builder adds corners itself. Tiles of orientation 8 to 11
// (presets and exits) count as used when a DS1 uses any sub index of the same main index.

#include "Dt1Analysis.h"

#include <stdlib.h>
#include <string.h>

static char* gapszTypeFile[DT1_MAX_TYPES][DT1_FILES_PER_TYPE];
static char gaszTypeName[DT1_MAX_TYPES][64];
static int gabTypeKnown[DT1_MAX_TYPES];
static int gabTypeUsedByLevel[DT1_MAX_TYPES];
static int gabTypeOutdoor[DT1_MAX_TYPES];
static int ganLevelType[DT1_MAX_TYPES];
static int gabLevelKnown[DT1_MAX_TYPES];

static D2ToolStrListStrc gsMissing; // "path  source" lines for files named but not found

static void DT1_NoteMissing(const char* szPath, const char* szSource) {
    char szLine[D2TOOL_MAX_PATH + 100];
    snprintf(szLine, sizeof(szLine), "%s  %s", szPath, szSource);
    D2TOOL_StrListAddUnique(&gsMissing, szLine);
}

static int DT1_FindFile(const D2ToolStrListStrc* pFiles, const char* szPath) {
    return D2TOOL_StrListFind(pFiles, szPath);
}

static void DT1_LoadTypes(const D2ToolVfsStrc* pVfs, const D2ToolStrListStrc* pFiles, D2Dt1InfoStrc* pInfo) {
    D2ToolTxtStrc sTxt;
    if (!D2TOOL_TxtLoad(pVfs, "lvltypes", &sTxt)) {
        fprintf(stderr, "warning: lvltypes.txt not found\n");
        return;
    }
    int nId = D2TOOL_TxtCol(&sTxt, "Id");
    int nName = D2TOOL_TxtCol(&sTxt, "Name");
    int anFile[DT1_FILES_PER_TYPE];
    for (int k = 0; k < DT1_FILES_PER_TYPE; k++) {
        char szHeader[16];
        snprintf(szHeader, sizeof(szHeader), "File%d", k + 1);
        anFile[k] = D2TOOL_TxtCol(&sTxt, szHeader);
    }
    for (int nRow = 1; nRow < sTxt.nRows; nRow++) {
        int nType = D2TOOL_TxtInt(&sTxt, nRow, nId);
        if (nType <= 0 || nType >= DT1_MAX_TYPES) {
            continue;
        }
        gabTypeKnown[nType] = 1;
        snprintf(gaszTypeName[nType], sizeof(gaszTypeName[nType]), "%s", D2TOOL_TxtCell(&sTxt, nRow, nName));
        for (int k = 0; k < DT1_FILES_PER_TYPE; k++) {
            char szPath[D2TOOL_MAX_PATH];
            if (anFile[k] < 0 || !D2TOOL_TilePathFromCell(D2TOOL_TxtCell(&sTxt, nRow, anFile[k]), szPath, sizeof(szPath))) {
                continue;
            }
            size_t nLen = strlen(szPath) + 1;
            gapszTypeFile[nType][k] = (char*)malloc(nLen);
            memcpy(gapszTypeFile[nType][k], szPath, nLen);
            int nFile = DT1_FindFile(pFiles, szPath);
            if (nFile >= 0) {
                pInfo[nFile].bInTypes = 1;
            } else {
                char szSource[160];
                snprintf(szSource, sizeof(szSource), "lvltypes.txt type %d (%s) File%d", nType, gaszTypeName[nType], k + 1);
                DT1_NoteMissing(szPath, szSource);
            }
        }
    }
    D2TOOL_TxtFree(&sTxt);
}

static void DT1_LoadLevels(const D2ToolVfsStrc* pVfs) {
    D2ToolTxtStrc sTxt;
    if (!D2TOOL_TxtLoad(pVfs, "levels", &sTxt)) {
        fprintf(stderr, "warning: levels.txt not found\n");
        return;
    }
    int nId = D2TOOL_TxtCol(&sTxt, "Id");
    int nType = D2TOOL_TxtCol(&sTxt, "LevelType");
    int nDrlg = D2TOOL_TxtCol(&sTxt, "DrlgType");
    for (int nRow = 1; nRow < sTxt.nRows; nRow++) {
        int nLevel = D2TOOL_TxtInt(&sTxt, nRow, nId);
        if (nLevel <= 0 || nLevel >= DT1_MAX_TYPES) {
            continue;
        }
        int nLevelType = D2TOOL_TxtInt(&sTxt, nRow, nType);
        gabLevelKnown[nLevel] = 1;
        ganLevelType[nLevel] = nLevelType;
        if (nLevelType > 0 && nLevelType < DT1_MAX_TYPES) {
            gabTypeUsedByLevel[nLevelType] = 1;
            if (D2TOOL_TxtInt(&sTxt, nRow, nDrlg) == 3) {
                gabTypeOutdoor[nLevelType] = 1;
            }
        }
    }
    D2TOOL_TxtFree(&sTxt);
}

static void DT1_Parse(const D2ToolVfsStrc* pVfs, D2Dt1InfoStrc* pInfo) {
    if (pInfo->bParsed) {
        return;
    }
    pInfo->bParsed = 1;
    uint32_t dwSize = 0;
    unsigned char* pData = D2TOOL_VfsRead(pVfs, pInfo->szPath, &dwSize);
    if (!pData || !D2TOOL_Dt1Parse(pData, dwSize, &pInfo->sDt1)) {
        pInfo->bParseFailed = 1;
    } else {
        pInfo->pbUsed = (unsigned char*)calloc(pInfo->sDt1.nNumTile ? pInfo->sDt1.nNumTile : 1, 1);
    }
    free(pData);
}

// Marks every tile of the file that the key set asks for.
static void DT1_MarkTiles(const D2ToolVfsStrc* pVfs, D2Dt1InfoStrc* pInfo, const D2ToolKeySetStrc* pKeys) {
    DT1_Parse(pVfs, pInfo);
    if (pInfo->bParseFailed) {
        return;
    }
    if (pKeys->bAll) {
        pInfo->bAllUsed = 1;
        return;
    }
    for (int i = 0; i < pInfo->sDt1.nNumTile; i++) {
        const D2ToolDt1TileStrc* pTile = &pInfo->sDt1.pTile[i];
        if (pTile->nOrient < 0 || pTile->nOrient >= D2TOOL_KEY_ORIENT_COUNT || pTile->nMain < 0 || pTile->nMain > 63 || pTile->nSub < 0 || pTile->nSub > 255) {
            pInfo->pbUsed[i] = 1; // a key the maps cannot even name
            continue;
        }
        if (D2TOOL_KeySetHas(pKeys, D2TOOL_KEY(pTile->nOrient, pTile->nMain, pTile->nSub))) {
            pInfo->pbUsed[i] = 1;
        } else if (pTile->nOrient >= 8 && pTile->nOrient <= 11) {
            // preset and exit tiles: the room builder chooses the sub index itself (LvlWarp.txt),
            // so a map using any sub index of this orientation and main index keeps them all
            for (int nSub = 0; nSub < 256; nSub++) {
                if (D2TOOL_KeySetHas(pKeys, D2TOOL_KEY(pTile->nOrient, pTile->nMain, nSub))) {
                    pInfo->pbUsed[i] = 1;
                    break;
                }
            }
        }
    }
}

// Tiles the engine picks without any map asking.
static void DT1_MarkEngineTiles(D2Dt1InfoStrc* pInfo) {
    for (int i = 0; i < pInfo->sDt1.nNumTile; i++) {
        const D2ToolDt1TileStrc* pTile = &pInfo->sDt1.pTile[i];
        // the blank floor, and the fallback tile of type 10 (see DRLG_FindHTile)
        if ((pTile->nOrient == 0 && pTile->nMain == 30 && (pTile->nSub == 0 || pTile->nSub == 1)) || (pTile->nOrient == 10 && pTile->nMain == 0 && pTile->nSub == 0)) {
            pInfo->pbUsed[i] = 1;
        }
    }
}

static void DT1_ReadDs1Keys(const D2ToolVfsStrc* pVfs, const char* szPath, D2ToolKeySetStrc* pKeys, const char* szSource) {
    uint32_t dwSize = 0;
    unsigned char* pData = D2TOOL_VfsRead(pVfs, szPath, &dwSize);
    if (!pData) {
        DT1_NoteMissing(szPath, szSource);
        return;
    }
    D2TOOL_Ds1CollectKeys(pData, dwSize, pKeys);
    free(pData);
}

// Walks the LvlPrest rows: loads the DT1 files each Dt1Mask selects and marks the tiles the
// row's DS1 files use in them.
static void DT1_WalkLvlPrest(const D2ToolVfsStrc* pVfs, const D2ToolStrListStrc* pFiles, D2Dt1InfoStrc* pInfo) {
    D2ToolTxtStrc sTxt;
    if (!D2TOOL_TxtLoad(pVfs, "lvlprest", &sTxt)) {
        fprintf(stderr, "warning: lvlprest.txt not found\n");
        return;
    }
    int nDef = D2TOOL_TxtCol(&sTxt, "Def");
    int nLevel = D2TOOL_TxtCol(&sTxt, "LevelId");
    int nMask = D2TOOL_TxtCol(&sTxt, "Dt1Mask");
    int anFile[6];
    for (int k = 0; k < 6; k++) {
        char szHeader[16];
        snprintf(szHeader, sizeof(szHeader), "File%d", k + 1);
        anFile[k] = D2TOOL_TxtCol(&sTxt, szHeader);
    }

    D2ToolKeySetStrc sKeys;
    D2TOOL_KeySetInit(&sKeys);
    for (int nRow = 1; nRow < sTxt.nRows; nRow++) {
        int nLevelId = D2TOOL_TxtInt(&sTxt, nRow, nLevel);
        if (nLevelId <= 0 || nLevelId >= DT1_MAX_TYPES || !gabLevelKnown[nLevelId]) {
            continue;
        }
        int nType = ganLevelType[nLevelId];
        if (nType <= 0 || nType >= DT1_MAX_TYPES) {
            continue;
        }
        unsigned int dwMask = (unsigned int)D2TOOL_TxtInt(&sTxt, nRow, nMask);

        // the files this row loads
        int anLoaded[DT1_FILES_PER_TYPE];
        int nLoaded = 0;
        for (int nBit = 0; nBit < DT1_FILES_PER_TYPE; nBit++) {
            if (!(dwMask & (1u << nBit)) || !gapszTypeFile[nType][nBit]) {
                continue;
            }
            int nFile = DT1_FindFile(pFiles, gapszTypeFile[nType][nBit]);
            if (nFile >= 0) {
                pInfo[nFile].bMaskLoaded = 1;
                anLoaded[nLoaded++] = nFile;
            }
        }
        if (!nLoaded) {
            continue;
        }

        // the tiles its maps ask for (every listed file counts: the game may pick any of them)
        memset(sKeys.pbKey, 0, D2TOOL_KEY_COUNT);
        sKeys.bAll = 0;
        char szSource[160];
        snprintf(szSource, sizeof(szSource), "lvlprest.txt row %d (Def %d)", nRow, D2TOOL_TxtInt(&sTxt, nRow, nDef));
        for (int k = 0; k < 6; k++) {
            char szPath[D2TOOL_MAX_PATH];
            if (anFile[k] >= 0 && D2TOOL_TilePathFromCell(D2TOOL_TxtCell(&sTxt, nRow, anFile[k]), szPath, sizeof(szPath))) {
                DT1_ReadDs1Keys(pVfs, szPath, &sKeys, szSource);
            }
        }
        for (int i = 0; i < nLoaded; i++) {
            DT1_MarkTiles(pVfs, &pInfo[anLoaded[i]], &sKeys);
        }
    }
    D2TOOL_KeySetFree(&sKeys);
    D2TOOL_TxtFree(&sTxt);
}

// Outdoor levels: the whole type counts as loaded, and LvlSub.txt's border maps add tiles.
static void DT1_WalkOutdoors(const D2ToolVfsStrc* pVfs, const D2ToolStrListStrc* pFiles, D2Dt1InfoStrc* pInfo) {
    D2ToolKeySetStrc sKeys;
    D2TOOL_KeySetInit(&sKeys);
    D2ToolTxtStrc sSub;
    if (D2TOOL_TxtLoad(pVfs, "lvlsub", &sSub)) {
        int nFile = D2TOOL_TxtCol(&sSub, "File");
        for (int nRow = 1; nRow < sSub.nRows; nRow++) {
            char szPath[D2TOOL_MAX_PATH];
            if (nFile >= 0 && D2TOOL_TilePathFromCell(D2TOOL_TxtCell(&sSub, nRow, nFile), szPath, sizeof(szPath))) {
                char szSource[160];
                snprintf(szSource, sizeof(szSource), "lvlsub.txt row %d", nRow);
                DT1_ReadDs1Keys(pVfs, szPath, &sKeys, szSource);
            }
        }
        D2TOOL_TxtFree(&sSub);
    }
    for (int nType = 1; nType < DT1_MAX_TYPES; nType++) {
        if (!gabTypeOutdoor[nType]) {
            continue;
        }
        for (int nBit = 0; nBit < DT1_FILES_PER_TYPE; nBit++) {
            if (!gapszTypeFile[nType][nBit]) {
                continue;
            }
            int nFile = DT1_FindFile(pFiles, gapszTypeFile[nType][nBit]);
            if (nFile >= 0) {
                pInfo[nFile].bProcedural = 1;
                DT1_MarkTiles(pVfs, &pInfo[nFile], &sKeys);
            }
        }
    }
    D2TOOL_KeySetFree(&sKeys);
}

int DT1A_IsConclusive(const D2Dt1InfoStrc* pInfo) {
    return !pInfo->bAllUsed && !pInfo->bProcedural && !pInfo->pCode;
}

void DT1A_Analyze(const D2ToolVfsStrc* pVfs, const D2ToolCodeRefsStrc* pCode, D2Dt1AnalysisStrc* pAnalysis) {
    memset(pAnalysis, 0, sizeof(*pAnalysis));
    D2TOOL_VfsListTiles(pVfs, ".dt1", &pAnalysis->sFiles);
    D2ToolStrListStrc* pFiles = &pAnalysis->sFiles;
    D2Dt1InfoStrc* pInfo = (D2Dt1InfoStrc*)calloc(pFiles->nNumItem ? pFiles->nNumItem : 1, sizeof(D2Dt1InfoStrc));
    for (int i = 0; i < pFiles->nNumItem; i++) {
        pInfo[i].szPath = pFiles->apszItem[i];
        pInfo[i].pCode = D2TOOL_CodeRefFind(pCode, pFiles->apszItem[i]);
    }
    pAnalysis->pInfo = pInfo;

    DT1_LoadLevels(pVfs);
    DT1_LoadTypes(pVfs, pFiles, pInfo);
    DT1_WalkLvlPrest(pVfs, pFiles, pInfo);
    DT1_WalkOutdoors(pVfs, pFiles, pInfo);

    pAnalysis->pnVerdict = (int*)calloc(pFiles->nNumItem ? pFiles->nNumItem : 1, sizeof(int));
    for (int i = 0; i < pFiles->nNumItem; i++) {
        D2Dt1InfoStrc* pFile = &pInfo[i];
        int bLoaded = pFile->bMaskLoaded || pFile->bProcedural;
        int nVerdict;
        if (bLoaded) {
            nVerdict = DT1_VERDICT_LOADED;
        } else if (pFile->pCode) {
            nVerdict = DT1_VERDICT_CODE;
        } else if (pFile->bInTypes) {
            nVerdict = DT1_VERDICT_UNLOADED;
        } else {
            nVerdict = DT1_VERDICT_UNUSED;
        }
        pAnalysis->pnVerdict[i] = nVerdict;
        pAnalysis->anCount[nVerdict]++;
        if (nVerdict == DT1_VERDICT_LOADED) {
            DT1_Parse(pVfs, pFile);
            if (!pFile->bParseFailed) {
                DT1_MarkEngineTiles(pFile);
                if (DT1A_IsConclusive(pFile)) {
                    pAnalysis->nTilesTotal += pFile->sDt1.nNumTile;
                    for (int t = 0; t < pFile->sDt1.nNumTile; t++) {
                        pAnalysis->nTilesUnused += pFile->pbUsed[t] ? 0 : 1;
                    }
                }
            }
        }
    }
    pAnalysis->sMissing = gsMissing;
    memset(&gsMissing, 0, sizeof(gsMissing));
}

void DT1A_Free(D2Dt1AnalysisStrc* pAnalysis) {
    for (int i = 0; i < pAnalysis->sFiles.nNumItem; i++) {
        D2TOOL_Dt1Free(&pAnalysis->pInfo[i].sDt1);
        free(pAnalysis->pInfo[i].pbUsed);
    }
    free(pAnalysis->pInfo);
    free(pAnalysis->pnVerdict);
    D2TOOL_StrListFree(&pAnalysis->sFiles);
    D2TOOL_StrListFree(&pAnalysis->sMissing);
    memset(pAnalysis, 0, sizeof(*pAnalysis));
}
