// d2_unused_dt1: lists the DT1 tile files that nothing loads, and the tiles inside the loaded
// ones that no map asks for.
//
// How the game picks tiles, and what this tool follows:
//   - A level has a level type (Levels.txt LevelType). LvlTypes.txt lists up to 32 DT1 files
//     for each type. A preset map (LvlPrest.txt row) loads the files whose bit is set in its
//     Dt1Mask, so a file nobody's mask selects is never read.
//   - A map (DS1) asks for tiles by orientation, main index and sub index. Every tile in the
//     loaded files with that key can be picked (by rarity), so the key is the unit of use.
//   - Outdoor levels (DrlgType 3) place tiles from code, and some files are named in code
//     (the town floors, blank.dt1 ...). The DS1 check is not conclusive for those files, so
//     they are listed with a note instead of a verdict on their tiles.
// Tiles of orientation 3 and 4 (wall corners) count as used when a DS1 uses a wall with the
// same index, because the room builder adds corners itself. Tiles of orientation 8 to 11
// (presets and exits) count as used when a DS1 uses any sub index of the same main index.
//
//   d2_unused_dt1 [--mpq-dir <dir>] [--data-dir <dir>|none] [--src <dir>]... [-v]


#include "Dt1Analysis.h"

#include <stdlib.h>
#include <string.h>

static void DT1_PrintTiles(const D2Dt1InfoStrc* pInfo) {
    // one line per key, with the number of tiles that share it
    int nTiles = pInfo->sDt1.nNumTile;
    unsigned char* pbDone = (unsigned char*)calloc(nTiles ? nTiles : 1, 1);
    for (int i = 0; i < nTiles; i++) {
        if (pInfo->pbUsed[i] || pbDone[i]) {
            continue;
        }
        const D2ToolDt1TileStrc* pTile = &pInfo->sDt1.pTile[i];
        int nSame = 0;
        for (int j = i; j < nTiles; j++) {
            if (!pInfo->pbUsed[j] && !pbDone[j] && pInfo->sDt1.pTile[j].nOrient == pTile->nOrient && pInfo->sDt1.pTile[j].nMain == pTile->nMain && pInfo->sDt1.pTile[j].nSub == pTile->nSub) {
                pbDone[j] = 1;
                nSame++;
            }
        }
        printf("      orientation %d  main %d  sub %d%s\n", pTile->nOrient, pTile->nMain, pTile->nSub, nSame > 1 ? "  (x variants)" : "");
    }
    free(pbDone);
}

int main(int argc, char** argv) {
    if (D2TOOL_ArgFlag(argc, argv, "-h") || D2TOOL_ArgFlag(argc, argv, "--help")) {
        printf("d2_unused_dt1: lists DT1 files nothing loads, and tiles no map uses.\n");
        D2TOOL_PrintCommonUsage();
        return 0;
    }
    int bVerbose = D2TOOL_ArgFlag(argc, argv, "-v");

    D2ToolVfsStrc sVfs;
    D2ToolCodeRefsStrc sCode;
    memset(&sCode, 0, sizeof(sCode));
    if (!D2TOOL_OpenFromArgs(argc, argv, &sVfs, &sCode)) {
        return 2;
    }

    D2Dt1AnalysisStrc sAnalysis;
    DT1A_Analyze(&sVfs, &sCode, &sAnalysis);
    D2ToolStrListStrc sFiles = sAnalysis.sFiles;
    D2Dt1InfoStrc* pInfo = sAnalysis.pInfo;
    int* pnVerdict = sAnalysis.pnVerdict;
    int* anCount = sAnalysis.anCount;

    printf("DT1 files: %d  (unused: %d, listed but never loaded: %d, only named in code: %d, loaded: %d)\n", sFiles.nNumItem, anCount[0], anCount[1], anCount[2], anCount[3]);
    printf("Tiles in loaded files with a conclusive check: %d, of them unused by every map: %d\n\n", sAnalysis.nTilesTotal, sAnalysis.nTilesUnused);

    static const char* aszTitle[3] = {
        "UNUSED FILES (no LvlTypes.txt row, no code)",
        "LISTED BUT NEVER LOADED (a LvlTypes.txt row names it, but no level of that type has the bit in a Dt1Mask)",
        "NAMED ONLY IN CODE (the engine may load it; its tiles are not checked)"};
    for (int nVerdict = 0; nVerdict < 3; nVerdict++) {
        printf("== %s: %d\n", aszTitle[nVerdict], anCount[nVerdict]);
        for (int i = 0; i < sFiles.nNumItem; i++) {
            if (pnVerdict[i] != nVerdict) {
                continue;
            }
            const char* szWhere = D2TOOL_VfsWhere(&sVfs, sFiles.apszItem[i]);
            printf("  %s  [%s]", sFiles.apszItem[i], szWhere ? szWhere : "?");
            if (pInfo[i].pCode) {
                printf("  %s", pInfo[i].pCode->szWhere);
            }
            printf("\n");
        }
        printf("\n");
    }

    printf("== UNUSED TILES in loaded files\n");
    int nInconclusive = 0;
    for (int i = 0; i < sFiles.nNumItem; i++) {
        D2Dt1InfoStrc* pFile = &pInfo[i];
        if (pnVerdict[i] != 3) {
            continue;
        }
        if (pFile->bParseFailed) {
            printf("  %s  (could not read the file)\n", pFile->szPath);
            continue;
        }
        int nUnused = 0;
        for (int t = 0; t < pFile->sDt1.nNumTile; t++) {
            nUnused += pFile->pbUsed[t] ? 0 : 1;
        }
        const char* szNote = "";
        if (pFile->bAllUsed) {
            szNote = "  (a map that could not be read loads it: not checked)";
        } else if (pFile->bProcedural) {
            szNote = "  (outdoor level type: code places its tiles, so this is a hint only)";
        } else if (pFile->pCode) {
            szNote = "  (also named in code, so this is a hint only)";
        }
        int bConclusive = !szNote[0];
        if (!nUnused && !bVerbose) {
            continue;
        }
        if (!bConclusive) {
            nInconclusive++;
        }
        printf("  %s  tiles %d, unused %d%s\n", pFile->szPath, pFile->sDt1.nNumTile, nUnused, szNote);
        if (nUnused && (bConclusive || bVerbose)) {
            DT1_PrintTiles(pFile);
        }
    }
    printf("\n");
    if (nInconclusive && !bVerbose) {
        printf("(%d files with a hint only are shown without tile lists; -v lists them)\n\n", nInconclusive);
    }


    if (sAnalysis.sMissing.nNumItem) {
        D2TOOL_StrListSort(&sAnalysis.sMissing);
        printf("== MISSING (named in a table, found nowhere): %d\n", sAnalysis.sMissing.nNumItem);
        for (int i = 0; i < sAnalysis.sMissing.nNumItem; i++) {
            printf("  %s\n", sAnalysis.sMissing.apszItem[i]);
        }
        printf("\n");
    }

    DT1A_Free(&sAnalysis);
    D2TOOL_CodeRefsFree(&sCode);
    D2TOOL_VfsClose(&sVfs);
    return 0;
}
