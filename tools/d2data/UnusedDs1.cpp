// d2_unused_ds1: lists the DS1 map files that nothing uses.
//
// A DS1 is in use when LvlPrest.txt (File1-File6) or LvlSub.txt (File) names it, or when a
// string literal in the C++ sources names it. The files come from the archives and the loose
// data folder; the tables are read the same way, so an edited data/global/excel/LvlPrest.txt
// wins over the one in the archive, as in the game.
//
//   d2_unused_ds1 [--mpq-dir <dir>] [--data-dir <dir>|none] [--src <dir>]... [-v]

#include "D2Tool.h"

#include <stdlib.h>
#include <string.h>

struct D2Ds1RefStrc {
    char szPath[D2TOOL_MAX_PATH];
    char szSource[200];
    int bBeyondCount; // listed past the row's Files count, so the game does not pick it
};

struct D2Ds1RefsStrc {
    D2Ds1RefStrc* pRef;
    int nNumRef;
    int nCapRef;
};

static void DS1_AddRef(D2Ds1RefsStrc* pRefs, const char* szPath, const char* szSource, int bBeyondCount) {
    if (pRefs->nNumRef == pRefs->nCapRef) {
        pRefs->nCapRef = pRefs->nCapRef ? pRefs->nCapRef * 2 : 256;
        pRefs->pRef = (D2Ds1RefStrc*)realloc(pRefs->pRef, pRefs->nCapRef * sizeof(D2Ds1RefStrc));
    }
    D2Ds1RefStrc* pRef = &pRefs->pRef[pRefs->nNumRef++];
    snprintf(pRef->szPath, sizeof(pRef->szPath), "%s", szPath);
    snprintf(pRef->szSource, sizeof(pRef->szSource), "%s", szSource);
    pRef->bBeyondCount = bBeyondCount;
}

static void DS1_LoadLvlPrest(const D2ToolVfsStrc* pVfs, D2Ds1RefsStrc* pRefs) {
    D2ToolTxtStrc sTxt;
    if (!D2TOOL_TxtLoad(pVfs, "lvlprest", &sTxt)) {
        fprintf(stderr, "warning: lvlprest.txt not found\n");
        return;
    }
    int nDef = D2TOOL_TxtCol(&sTxt, "Def");
    int nName = D2TOOL_TxtCol(&sTxt, "Name");
    int nFiles = D2TOOL_TxtCol(&sTxt, "Files");
    int anFile[6];
    for (int k = 0; k < 6; k++) {
        char szHeader[16];
        snprintf(szHeader, sizeof(szHeader), "File%d", k + 1);
        anFile[k] = D2TOOL_TxtCol(&sTxt, szHeader);
    }
    for (int nRow = 1; nRow < sTxt.nRows; nRow++) {
        // the game picks one of the first Files entries; a row with 0 uses File1
        int nCount = D2TOOL_TxtInt(&sTxt, nRow, nFiles);
        if (nCount < 1) {
            nCount = 1;
        }
        for (int k = 0; k < 6; k++) {
            char szPath[D2TOOL_MAX_PATH];
            if (anFile[k] < 0 || !D2TOOL_TilePathFromCell(D2TOOL_TxtCell(&sTxt, nRow, anFile[k]), szPath, sizeof(szPath))) {
                continue;
            }
            char szSource[200];
            snprintf(szSource, sizeof(szSource), "lvlprest.txt row %d (Def %d, %s) File%d", nRow, D2TOOL_TxtInt(&sTxt, nRow, nDef), D2TOOL_TxtCell(&sTxt, nRow, nName), k + 1);
            DS1_AddRef(pRefs, szPath, szSource, k + 1 > nCount);
        }
    }
    D2TOOL_TxtFree(&sTxt);
}

static void DS1_LoadLvlSub(const D2ToolVfsStrc* pVfs, D2Ds1RefsStrc* pRefs) {
    D2ToolTxtStrc sTxt;
    if (!D2TOOL_TxtLoad(pVfs, "lvlsub", &sTxt)) {
        fprintf(stderr, "warning: lvlsub.txt not found\n");
        return;
    }
    int nName = D2TOOL_TxtCol(&sTxt, "Name");
    int nFile = D2TOOL_TxtCol(&sTxt, "File");
    for (int nRow = 1; nRow < sTxt.nRows; nRow++) {
        char szPath[D2TOOL_MAX_PATH];
        if (nFile < 0 || !D2TOOL_TilePathFromCell(D2TOOL_TxtCell(&sTxt, nRow, nFile), szPath, sizeof(szPath))) {
            continue;
        }
        char szSource[200];
        snprintf(szSource, sizeof(szSource), "lvlsub.txt row %d (%s)", nRow, D2TOOL_TxtCell(&sTxt, nRow, nName));
        DS1_AddRef(pRefs, szPath, szSource, 0);
    }
    D2TOOL_TxtFree(&sTxt);
}

// 0 = no row names it, 1 = only past a Files count, 2 = a row names it
static int DS1_TableUse(const D2Ds1RefsStrc* pRefs, const char* szPath, const D2Ds1RefStrc** ppFirst) {
    int nUse = 0;
    *ppFirst = NULL;
    for (int i = 0; i < pRefs->nNumRef; i++) {
        if (strcmp(pRefs->pRef[i].szPath, szPath)) {
            continue;
        }
        if (!*ppFirst || (nUse == 1 && !pRefs->pRef[i].bBeyondCount)) {
            *ppFirst = &pRefs->pRef[i];
        }
        int nThis = pRefs->pRef[i].bBeyondCount ? 1 : 2;
        if (nThis > nUse) {
            nUse = nThis;
        }
    }
    return nUse;
}

int main(int argc, char** argv) {
    if (D2TOOL_ArgFlag(argc, argv, "-h") || D2TOOL_ArgFlag(argc, argv, "--help")) {
        printf("d2_unused_ds1: lists DS1 files that no table or code names.\n");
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

    D2ToolStrListStrc sFiles;
    memset(&sFiles, 0, sizeof(sFiles));
    D2TOOL_VfsListTiles(&sVfs, ".ds1", &sFiles);

    D2Ds1RefsStrc sRefs;
    memset(&sRefs, 0, sizeof(sRefs));
    DS1_LoadLvlPrest(&sVfs, &sRefs);
    DS1_LoadLvlSub(&sVfs, &sRefs);

    // the verdict per file: 0 used by a table, 1 used only by code, 2 listed past its Files count, 3 unused
    int* pnVerdict = (int*)calloc(sFiles.nNumItem ? sFiles.nNumItem : 1, sizeof(int));
    int anCount[4] = {0, 0, 0, 0};
    for (int i = 0; i < sFiles.nNumItem; i++) {
        const D2Ds1RefStrc* pRef;
        int nTable = DS1_TableUse(&sRefs, sFiles.apszItem[i], &pRef);
        const D2ToolCodeRefStrc* pCode = D2TOOL_CodeRefFind(&sCode, sFiles.apszItem[i]);
        if (nTable == 2) {
            pnVerdict[i] = 0;
        } else if (pCode) {
            pnVerdict[i] = 1;
        } else if (nTable == 1) {
            pnVerdict[i] = 2;
        } else {
            pnVerdict[i] = 3;
        }
        anCount[pnVerdict[i]]++;
    }

    printf("DS1 files: %d  (used by a table: %d, only named in code: %d, only listed past a Files count: %d, unused: %d)\n\n", sFiles.nNumItem, anCount[0], anCount[1], anCount[2], anCount[3]);

    static const char* aszTitle[4] = {
        "USED by lvlprest.txt / lvlsub.txt",
        "NAMED ONLY IN CODE (no table row; check the code before removing)",
        "LISTED PAST THE FILES COUNT (a lvlprest.txt row names it, but the random pick never reaches it; code can still choose it by index, as for bridges and borders)",
        "UNUSED (no table row, no code)"};
    static const int anOrder[4] = {3, 2, 1, 0};
    for (int nPass = 0; nPass < 4; nPass++) {
        int nVerdict = anOrder[nPass];
        if (nVerdict == 0 && !bVerbose) {
            continue;
        }
        printf("== %s: %d\n", aszTitle[nVerdict], anCount[nVerdict]);
        for (int i = 0; i < sFiles.nNumItem; i++) {
            if (pnVerdict[i] != nVerdict) {
                continue;
            }
            const char* szWhere = D2TOOL_VfsWhere(&sVfs, sFiles.apszItem[i]);
            const D2Ds1RefStrc* pRef;
            DS1_TableUse(&sRefs, sFiles.apszItem[i], &pRef);
            const D2ToolCodeRefStrc* pCode = D2TOOL_CodeRefFind(&sCode, sFiles.apszItem[i]);
            printf("  %s  [%s]", sFiles.apszItem[i], szWhere ? szWhere : "?");
            if (pRef) {
                printf("  %s", pRef->szSource);
            } else if (pCode) {
                printf("  %s", pCode->szWhere);
            }
            printf("\n");
        }
        printf("\n");
    }

    // a name in a table that no archive or folder has: the game halts when it picks it
    int nMissing = 0;
    for (int i = 0; i < sRefs.nNumRef; i++) {
        const char* szPath = sRefs.pRef[i].szPath;
        if (D2TOOL_StrListFind(&sFiles, szPath) >= 0 || D2TOOL_VfsWhere(&sVfs, szPath)) {
            continue;
        }
        if (!nMissing) {
            printf("== MISSING (named in a table, found nowhere)\n");
        }
        printf("  %s  %s%s\n", szPath, sRefs.pRef[i].szSource, sRefs.pRef[i].bBeyondCount ? "  (past its Files count)" : "");
        nMissing++;
    }
    if (nMissing) {
        printf("\n");
    }

    free(pnVerdict);
    free(sRefs.pRef);
    D2TOOL_StrListFree(&sFiles);
    D2TOOL_CodeRefsFree(&sCode);
    D2TOOL_VfsClose(&sVfs);
    return 0;
}
