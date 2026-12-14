// d2_unused_automap: finds the automap cels nothing draws, and draws them on one big PNG.
//
// The automap picture files hold one cel (DC6 frame) per piece of map:
//   MaxiMap.dc6   the floor, wall and object pieces of every level, and the unit markers
//   Act2Map.dc6, Act4Map.dc6, ExTnMap.dc6   the town mosaics that AUTOMAP_RevealTownCallback lays out
// (MaxiMapS and the other "S" files are the same cels at the small mini map size.)
//
// A MaxiMap cel counts as used when
//   - an AutoMap.txt row lists it as Cel1 to Cel4 (the engine picks one of a row's cels),
//   - Objects.txt names it in AutoMap, or MonStats2.txt in AutomapCel (units that show up).
// The town mosaics are laid out by code: Act2Map draws cels 0-39 except the ones the code
// skips, Act4Map 0-3 and ExTnMap 0-5.
// A row of AutoMap.txt counts whether or not a level uses it; the report does not follow
// LevelName to the levels.
//
//   d2_unused_automap [--out <file.png>] [--scale <n>] [--mpq-dir <dir>] [--data-dir <dir>|none]

#include "D2Tool.h"
#include "Png.h"

#include <stdlib.h>
#include <string.h>

#define AM_SECTIONS 4
#define AM_WIDTH 1600
#define AM_PAD 4

struct D2AmDc6Strc {
    const char* szFile; // under data\global\ui\automap
    const char* szNote;
    unsigned char* pbData;
    uint32_t dwSize;
    int nFrames;
    unsigned char* pbUsed; // per frame
};

struct D2AmCellStrc {
    int nSection;
    int nCel;
    int nW;
    int nH;
    unsigned char* pbPix; // palette indices, 0 transparent
    int nX;
    int nY;
    int nCellW;
    int nCellH;
};

static D2AmDc6Strc gaDc6[AM_SECTIONS] = {
    {"maximap", "MaxiMap", NULL, 0, 0, NULL},
    {"act2map", "Act2Map (Lut Gholein mosaic)", NULL, 0, 0, NULL},
    {"act4map", "Act4Map (Pandemonium Fortress mosaic)", NULL, 0, 0, NULL},
    {"extnmap", "ExTnMap (Harrogath mosaic)", NULL, 0, 0, NULL}};

// the background tint of each file's cels
static const unsigned char gaabTint[AM_SECTIONS][3] = {{40, 40, 46}, {40, 58, 44}, {40, 48, 72}, {68, 44, 72}};
static const unsigned char gabBackground[3] = {18, 18, 22};
static const unsigned char gabLabel[3] = {210, 210, 210};

static D2ToolStrListStrc gsMissing; // references to cels a file does not have

static int AM_ReadInt(const unsigned char* p) {
    return (int)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

static void AM_LoadDc6(const D2ToolVfsStrc* pVfs, D2AmDc6Strc* pDc6) {
    char szPath[D2TOOL_MAX_PATH];
    snprintf(szPath, sizeof(szPath), "data\\global\\ui\\automap\\%s.dc6", pDc6->szFile);
    pDc6->pbData = D2TOOL_VfsRead(pVfs, szPath, &pDc6->dwSize);
    if (!pDc6->pbData || pDc6->dwSize < 24 || AM_ReadInt(pDc6->pbData) != 6) {
        fprintf(stderr, "warning: %s not found or not a DC6\n", szPath);
        free(pDc6->pbData);
        pDc6->pbData = NULL;
        return;
    }
    int nDirections = AM_ReadInt(pDc6->pbData + 16);
    int nPerDir = AM_ReadInt(pDc6->pbData + 20);
    int64_t nFrames = (int64_t)nDirections * nPerDir;
    if (nDirections < 1 || nPerDir < 1 || nFrames > 100000 || 24 + nFrames * 4 > pDc6->dwSize) {
        fprintf(stderr, "warning: %s has a bad frame count\n", szPath);
        free(pDc6->pbData);
        pDc6->pbData = NULL;
        return;
    }
    pDc6->nFrames = (int)nFrames;
    pDc6->pbUsed = (unsigned char*)calloc(pDc6->nFrames, 1);
}

static void AM_Mark(int nSection, int nCel, const char* szSource) {
    D2AmDc6Strc* pDc6 = &gaDc6[nSection];
    if (nCel < 0 || !pDc6->pbData) {
        return;
    }
    if (nCel >= pDc6->nFrames) {
        char szLine[200];
        snprintf(szLine, sizeof(szLine), "%s cel %d  %s", pDc6->szFile, nCel, szSource);
        D2TOOL_StrListAddUnique(&gsMissing, szLine);
        return;
    }
    pDc6->pbUsed[nCel] = 1;
}

// AutoMap.txt Cel1-4, Objects.txt AutoMap, MonStats2.txt AutomapCel
static void AM_CollectMaxiMap(const D2ToolVfsStrc* pVfs) {
    D2ToolTxtStrc sTxt;
    if (D2TOOL_TxtLoad(pVfs, "automap", &sTxt)) {
        int anCel[4];
        for (int k = 0; k < 4; k++) {
            char szHeader[8];
            snprintf(szHeader, sizeof(szHeader), "Cel%d", k + 1);
            anCel[k] = D2TOOL_TxtCol(&sTxt, szHeader);
        }
        for (int nRow = 1; nRow < sTxt.nRows; nRow++) {
            char szSource[100];
            snprintf(szSource, sizeof(szSource), "automap.txt row %d (%s)", nRow, D2TOOL_TxtCell(&sTxt, nRow, 0));
            for (int k = 0; k < 4; k++) {
                const char* szCell = anCel[k] >= 0 ? D2TOOL_TxtCell(&sTxt, nRow, anCel[k]) : "";
                if (szCell[0]) {
                    AM_Mark(0, D2TOOL_TxtInt(&sTxt, nRow, anCel[k]), szSource);
                }
            }
        }
        D2TOOL_TxtFree(&sTxt);
    } else {
        fprintf(stderr, "warning: automap.txt not found\n");
    }
    static const char* aszUnitTable[2] = {"objects", "monstats2"};
    static const char* aszUnitColumn[2] = {"AutoMap", "AutomapCel"};
    for (int nTable = 0; nTable < 2; nTable++) {
        if (!D2TOOL_TxtLoad(pVfs, aszUnitTable[nTable], &sTxt)) {
            fprintf(stderr, "warning: %s.txt not found\n", aszUnitTable[nTable]);
            continue;
        }
        int nCol = D2TOOL_TxtCol(&sTxt, aszUnitColumn[nTable]);
        for (int nRow = 1; nRow < sTxt.nRows && nCol >= 0; nRow++) {
            int nCel = D2TOOL_TxtInt(&sTxt, nRow, nCol);
            if (nCel > 0) { // 0 means no marker
                char szSource[100];
                snprintf(szSource, sizeof(szSource), "%s.txt row %d", aszUnitTable[nTable], nRow);
                AM_Mark(0, nCel, szSource);
            }
        }
        D2TOOL_TxtFree(&sTxt);
    }
}

// What AUTOMAP_RevealTownCallback lays out
static void AM_CollectTowns() {
    static const int anSkip[11] = {0, 0xa, 0xf, 0x10, 0x13, 0x14, 0x19, 0x1e, 0x23, 0x24, 0x27};
    for (int nCel = 0; nCel < 40; nCel++) {
        int bSkip = 0;
        for (int i = 0; i < 11; i++) {
            bSkip |= anSkip[i] == nCel;
        }
        if (!bSkip) {
            AM_Mark(1, nCel, "town mosaic (code)");
        }
    }
    for (int nCel = 0; nCel < 4; nCel++) {
        AM_Mark(2, nCel, "town mosaic (code)");
    }
    for (int nCel = 0; nCel < 6; nCel++) {
        AM_Mark(3, nCel, "town mosaic (code)");
    }
}

// Decodes one DC6 frame: RLE rows from the bottom up; 0x80 ends a row, a byte with the top bit
// set skips that many pixels, any other byte is a run of pixels that follow it.
static int AM_DecodeFrame(const D2AmDc6Strc* pDc6, int nFrame, D2AmCellStrc* pCell) {
    const unsigned char* pData = pDc6->pbData;
    uint32_t dwPtr = (uint32_t)AM_ReadInt(pData + 24 + 4 * nFrame);
    if ((uint64_t)dwPtr + 32 > pDc6->dwSize) {
        return 0;
    }
    int nW = AM_ReadInt(pData + dwPtr + 4);
    int nH = AM_ReadInt(pData + dwPtr + 8);
    int nLen = AM_ReadInt(pData + dwPtr + 28);
    if (nW < 1 || nH < 1 || nW > 4096 || nH > 4096 || nLen < 0 || (uint64_t)dwPtr + 32 + nLen > pDc6->dwSize) {
        return 0;
    }
    pCell->nW = nW;
    pCell->nH = nH;
    pCell->pbPix = (unsigned char*)calloc((size_t)nW * nH, 1);
    const unsigned char* pByte = pData + dwPtr + 32;
    int nX = 0;
    int nY = nH - 1;
    for (int i = 0; i < nLen && nY >= 0;) {
        unsigned char bValue = pByte[i++];
        if (bValue == 0x80) {
            nX = 0;
            nY--;
        } else if (bValue & 0x80) {
            nX += bValue & 0x7f;
        } else {
            for (int k = 0; k < bValue && i < nLen; k++) {
                if (nX < nW) {
                    pCell->pbPix[(size_t)nY * nW + nX] = pByte[i];
                }
                nX++;
                i++;
            }
        }
    }
    return 1;
}

// "20-39, 45" for a list of cels
static void AM_PrintRanges(const unsigned char* pbUsed, int nFrames, int bWantUsed) {
    int nCount = 0;
    for (int i = 0; i < nFrames;) {
        if ((pbUsed[i] != 0) != bWantUsed) {
            i++;
            continue;
        }
        int nEnd = i;
        while (nEnd + 1 < nFrames && (pbUsed[nEnd + 1] != 0) == bWantUsed) {
            nEnd++;
        }
        printf("%s%d", nCount ? ", " : "    ", i);
        if (nEnd > i) {
            printf("-%d", nEnd);
        }
        nCount++;
        i = nEnd + 1;
    }
    printf("\n");
}

int main(int argc, char** argv) {
    if (D2TOOL_ArgFlag(argc, argv, "-h") || D2TOOL_ArgFlag(argc, argv, "--help")) {
        printf("d2_unused_automap: finds automap cels nothing draws and draws them on one PNG.\n");
        printf("  --out <file.png>  the picture (default: unused_automap.png)\n");
        printf("  --scale <n>       zoom of the cels (default: 2)\n");
        D2TOOL_PrintCommonUsage();
        return 0;
    }
    const char* szOut = D2TOOL_ArgValue(argc, argv, "--out");
    if (!szOut) {
        szOut = "unused_automap.png";
    }
    const char* szScale = D2TOOL_ArgValue(argc, argv, "--scale");
    int nScale = szScale ? atoi(szScale) : 2;
    if (nScale < 1 || nScale > 8) {
        nScale = 2;
    }

    D2ToolVfsStrc sVfs;
    D2ToolCodeRefsStrc sCode;
    memset(&sCode, 0, sizeof(sCode));
    if (!D2TOOL_OpenFromArgs(argc, argv, &sVfs, &sCode)) {
        return 2;
    }
    for (int i = 0; i < AM_SECTIONS; i++) {
        AM_LoadDc6(&sVfs, &gaDc6[i]);
    }
    AM_CollectMaxiMap(&sVfs);
    AM_CollectTowns();

    unsigned char abPal[768];
    {
        uint32_t dwSize = 0;
        unsigned char* pPal = D2TOOL_VfsRead(&sVfs, "data\\global\\palette\\act1\\pal.dat", &dwSize);
        if (pPal && dwSize >= 768) {
            memcpy(abPal, pPal, 768);
        } else {
            for (int i = 0; i < 256; i++) {
                abPal[i * 3] = abPal[i * 3 + 1] = abPal[i * 3 + 2] = (unsigned char)i;
            }
        }
        free(pPal);
    }

    // the unused cels of every file
    int nCells = 0;
    int nMaxCells = 0;
    for (int i = 0; i < AM_SECTIONS; i++) {
        nMaxCells += gaDc6[i].nFrames;
    }
    D2AmCellStrc* pCell = (D2AmCellStrc*)calloc(nMaxCells ? nMaxCells : 1, sizeof(D2AmCellStrc));
    for (int nSection = 0; nSection < AM_SECTIONS; nSection++) {
        D2AmDc6Strc* pDc6 = &gaDc6[nSection];
        if (!pDc6->pbData) {
            continue;
        }
        int nUnused = 0;
        for (int nFrame = 0; nFrame < pDc6->nFrames; nFrame++) {
            nUnused += pDc6->pbUsed[nFrame] ? 0 : 1;
        }
        printf("%s: %d cels, %d used, %d unused\n", pDc6->szNote, pDc6->nFrames, pDc6->nFrames - nUnused, nUnused);
        if (nUnused) {
            printf("  unused cels:\n");
            AM_PrintRanges(pDc6->pbUsed, pDc6->nFrames, 0);
        }
        for (int nFrame = 0; nFrame < pDc6->nFrames; nFrame++) {
            if (pDc6->pbUsed[nFrame]) {
                continue;
            }
            D2AmCellStrc* pC = &pCell[nCells];
            pC->nSection = nSection;
            pC->nCel = nFrame;
            if (AM_DecodeFrame(pDc6, nFrame, pC)) {
                nCells++;
            }
        }
    }
    printf("\n");

    // layout: rows of cells; each file starts a new row
    int nX = 0;
    int nY = 0;
    int nRowH = 0;
    int nSheetW = 0;
    for (int i = 0; i < nCells; i++) {
        D2AmCellStrc* pC = &pCell[i];
        int nLabelW = D2TOOL_ImgNumberWidth(pC->nCel);
        pC->nCellW = (pC->nW * nScale > nLabelW ? pC->nW * nScale : nLabelW) + AM_PAD * 2;
        pC->nCellH = pC->nH * nScale + 3 + 5 + AM_PAD * 2;
        if (i > 0 && (pC->nSection != pCell[i - 1].nSection || nX + pC->nCellW > AM_WIDTH)) {
            nY += nRowH + (pC->nSection != pCell[i - 1].nSection ? 12 : 0);
            nX = 0;
            nRowH = 0;
        }
        pC->nX = nX;
        pC->nY = nY;
        nX += pC->nCellW + 2;
        if (pC->nCellH > nRowH) nRowH = pC->nCellH;
        if (nX > nSheetW) nSheetW = nX;
    }
    D2ToolImgStrc sImg;
    D2TOOL_ImgInit(&sImg, nSheetW, nY + nRowH, gabBackground);
    for (int i = 0; i < nCells; i++) {
        D2AmCellStrc* pC = &pCell[i];
        const unsigned char* pbTint = gaabTint[pC->nSection];
        for (int nPy = 0; nPy < pC->nCellH - 3 - 5 - AM_PAD; nPy++) {
            for (int nPx = 0; nPx < pC->nCellW; nPx++) {
                D2TOOL_ImgPixel(&sImg, pC->nX + nPx, pC->nY + nPy, pbTint);
            }
        }
        int nLeft = pC->nX + (pC->nCellW - pC->nW * nScale) / 2;
        int nTop = pC->nY + AM_PAD;
        for (int nPy = 0; nPy < pC->nH; nPy++) {
            for (int nPx = 0; nPx < pC->nW; nPx++) {
                int nIdx = pC->pbPix[(size_t)nPy * pC->nW + nPx];
                if (!nIdx) {
                    continue;
                }
                unsigned char abRgb[3] = {abPal[nIdx * 3 + 2], abPal[nIdx * 3 + 1], abPal[nIdx * 3]};
                for (int nSy = 0; nSy < nScale; nSy++) {
                    for (int nSx = 0; nSx < nScale; nSx++) {
                        D2TOOL_ImgPixel(&sImg, nLeft + nPx * nScale + nSx, nTop + nPy * nScale + nSy, abRgb);
                    }
                }
            }
        }
        int nLabelX = pC->nX + (pC->nCellW - D2TOOL_ImgNumberWidth(pC->nCel)) / 2;
        D2TOOL_ImgDrawNumber(&sImg, nLabelX, pC->nY + AM_PAD + pC->nH * nScale + 3, pC->nCel, gabLabel);
    }
    int bOk = nCells ? D2TOOL_PngWrite(szOut, &sImg) : 0;
    if (bOk) {
        printf("%d unused cels drawn in %s (%d x %d, zoom %d; tint: MaxiMap gray, Act2Map green, Act4Map blue, ExTnMap purple)\n", nCells, szOut, sImg.nW, sImg.nH, nScale);
    } else if (nCells) {
        fprintf(stderr, "could not write %s\n", szOut);
    } else {
        printf("no unused cels\n");
    }

    if (gsMissing.nNumItem) {
        D2TOOL_StrListSort(&gsMissing);
        printf("\n== MISSING (named in a table or code, but the file has no such cel): %d\n", gsMissing.nNumItem);
        for (int i = 0; i < gsMissing.nNumItem; i++) {
            printf("  %s\n", gsMissing.apszItem[i]);
        }
    }

    for (int i = 0; i < nCells; i++) {
        free(pCell[i].pbPix);
    }
    free(pCell);
    D2TOOL_ImgFree(&sImg);
    for (int i = 0; i < AM_SECTIONS; i++) {
        free(gaDc6[i].pbData);
        free(gaDc6[i].pbUsed);
    }
    D2TOOL_StrListFree(&gsMissing);
    D2TOOL_CodeRefsFree(&sCode);
    D2TOOL_VfsClose(&sVfs);
    return bOk || !nCells ? 0 : 1;
}
