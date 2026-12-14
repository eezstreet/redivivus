// d2_dt1_sheets: draws the DT1 tile files the analysis of d2_unused_dt1 finds wanting.
//
//   unused_files\...   one picture per DT1 file that nothing loads (no LvlTypes.txt row, or a
//                      row no level's Dt1Mask selects). Files named only in code are left out.
//   unused_tiles\...   one picture per loaded file that has tiles no map asks for, with a red
//                      box round each of those tiles. Files whose check is only a hint
//                      (outdoor level types, files also named in code) are left out.
//
// Every tile of the file is drawn, in order of orientation, main index and sub index, with
// those three numbers under it. A new row starts at each orientation. Tiles are drawn with
// the palette of the file's act.
//
//   d2_dt1_sheets [--out <dir>] [--mpq-dir <dir>] [--data-dir <dir>|none] [--src <dir>]...

#include "Dt1Analysis.h"

#include "Png.h"

#include <stdlib.h>
#include <string.h>

#define SHEET_WIDTH 1600  // a row wraps before it passes this
#define SHEET_PAD 5
#define SHEET_LABEL_H 5
#define SHEET_CANVAS 1024 // scratch for one tile; its origin is the middle

static const unsigned char gabBackground[3] = {28, 28, 32};
static const unsigned char gabRed[3] = {255, 32, 32};
static const unsigned char gabLabel[3] = {200, 200, 200};

struct D2SheetTileStrc {
    int nOrient;
    int nMain;
    int nSub;
    int nIndex; // in the file
    int nW;
    int nH;
    unsigned char* pbPix; // nW * nH palette indices, 0 transparent
    int bUnused;
    int nCellX;
    int nCellY;
    int nCellW;
    int nCellH;
};

// ---------------------------------------------------------------------------
// DT1 tile pictures
// ---------------------------------------------------------------------------
static unsigned char gabCanvas[SHEET_CANVAS * SHEET_CANVAS];
static int gnMinX, gnMinY, gnMaxX, gnMaxY;

static void SHEET_Put(int nX, int nY, unsigned char bPix) {
    int nCx = SHEET_CANVAS / 2 + nX;
    int nCy = SHEET_CANVAS / 2 + nY;
    if (!bPix || nCx < 0 || nCy < 0 || nCx >= SHEET_CANVAS || nCy >= SHEET_CANVAS) {
        return;
    }
    gabCanvas[nCy * SHEET_CANVAS + nCx] = bPix;
    if (nCx < gnMinX) gnMinX = nCx;
    if (nCy < gnMinY) gnMinY = nCy;
    if (nCx > gnMaxX) gnMaxX = nCx;
    if (nCy > gnMaxY) gnMaxY = nCy;
}

// An isometric block is 15 rows of a diamond: 4, 8 ... 32 ... 8, 4 pixels, centred.
static void SHEET_DrawIsoBlock(const unsigned char* pBlock, int nX, int nY) {
    static const int anJump[15] = {14, 12, 10, 8, 6, 4, 2, 0, 2, 4, 6, 8, 10, 12, 14};
    static const int anCount[15] = {4, 8, 12, 16, 20, 24, 28, 32, 28, 24, 20, 16, 12, 8, 4};
    for (int nRow = 0; nRow < 15; nRow++) {
        for (int i = 0; i < anCount[nRow]; i++) {
            SHEET_Put(nX + anJump[nRow] + i, nY + nRow, *pBlock++);
        }
    }
}

// An RLE block: pairs of (skip, run) then the run's pixels; a pair of zeros ends the row.
static void SHEET_DrawRleBlock(const unsigned char* pBlock, int nLen, int nX, int nY) {
    int nPx = 0;
    int nPy = 0;
    int i = 0;
    while (i + 2 <= nLen) {
        int nSkip = pBlock[i++];
        int nRun = pBlock[i++];
        if (!nSkip && !nRun) {
            nPx = 0;
            nPy++;
            continue;
        }
        nPx += nSkip;
        for (; nRun > 0 && i < nLen; nRun--) {
            SHEET_Put(nX + nPx, nY + nPy, pBlock[i++]);
            nPx++;
        }
    }
}

static int SHEET_ReadInt(const unsigned char* p, int nBytes, int bSigned) {
    int nValue = 0;
    for (int i = nBytes - 1; i >= 0; i--) {
        nValue = (nValue << 8) | p[i];
    }
    if (bSigned && nBytes == 2) {
        nValue = (short)nValue;
    }
    return nValue;
}

// Draws tile nTile of the file into pOut (the picture is cropped to its pixels).
static void SHEET_DecodeTile(const unsigned char* pData, uint32_t dwSize, int nTileList, int nTile, D2SheetTileStrc* pOut) {
    const unsigned char* pHeader = pData + nTileList + (size_t)nTile * 96;
    int nBlockPtr = SHEET_ReadInt(pHeader + 72, 4, 0);
    int nNumBlock = SHEET_ReadInt(pHeader + 80, 4, 0);
    memset(gabCanvas, 0, sizeof(gabCanvas));
    gnMinX = gnMinY = SHEET_CANVAS;
    gnMaxX = gnMaxY = -1;
    if (nBlockPtr >= 0 && nNumBlock > 0 && nNumBlock < 1000) {
        for (int b = 0; b < nNumBlock; b++) {
            int64_t nHeadPos = (int64_t)nBlockPtr + (int64_t)b * 20;
            if (nHeadPos + 20 > dwSize) {
                break;
            }
            const unsigned char* pBlockHead = pData + nHeadPos;
            int nX = SHEET_ReadInt(pBlockHead, 2, 1);
            int nY = SHEET_ReadInt(pBlockHead + 2, 2, 1);
            int nFormat = SHEET_ReadInt(pBlockHead + 8, 2, 0);
            int nLen = SHEET_ReadInt(pBlockHead + 10, 4, 0);
            int nOffset = SHEET_ReadInt(pBlockHead + 16, 4, 0);
            int64_t nDataPos = (int64_t)nBlockPtr + nOffset;
            if (nLen < 0 || nOffset < 0 || nDataPos + nLen > dwSize) {
                continue;
            }
            if (nFormat == 1) { // 0x1001 and the like are RLE blocks of walls and roofs
                if (nLen >= 256) {
                    SHEET_DrawIsoBlock(pData + nDataPos, nX, nY);
                }
            } else {
                SHEET_DrawRleBlock(pData + nDataPos, nLen, nX, nY);
            }
        }
    }
    if (gnMaxX < 0) {
        pOut->nW = pOut->nH = 0;
        pOut->pbPix = NULL;
        return;
    }
    pOut->nW = gnMaxX - gnMinX + 1;
    pOut->nH = gnMaxY - gnMinY + 1;
    pOut->pbPix = (unsigned char*)malloc((size_t)pOut->nW * pOut->nH);
    for (int nY = 0; nY < pOut->nH; nY++) {
        memcpy(pOut->pbPix + (size_t)nY * pOut->nW, gabCanvas + (size_t)(gnMinY + nY) * SHEET_CANVAS + gnMinX, pOut->nW);
    }
}

// The palette (256 BGR triples) of the act a tile file belongs to.
static void SHEET_LoadPalette(const D2ToolVfsStrc* pVfs, const char* szPath, unsigned char* pbPal) {
    const char* szAct = "act1";
    const char* szRel = strstr(szPath, "tiles\\");
    szRel = szRel ? szRel + 6 : szPath;
    if (!strncmp(szRel, "act2", 4)) szAct = "act2";
    else if (!strncmp(szRel, "act3", 4)) szAct = "act3";
    else if (!strncmp(szRel, "act4", 4)) szAct = "act4";
    else if (!strncmp(szRel, "expansion", 9)) szAct = "act5";
    char szPal[D2TOOL_MAX_PATH];
    snprintf(szPal, sizeof(szPal), "data\\global\\palette\\%s\\pal.dat", szAct);
    uint32_t dwSize = 0;
    unsigned char* pData = D2TOOL_VfsRead(pVfs, szPal, &dwSize);
    if (pData && dwSize >= 768) {
        memcpy(pbPal, pData, 768);
    } else {
        for (int i = 0; i < 256; i++) {
            pbPal[i * 3] = pbPal[i * 3 + 1] = pbPal[i * 3 + 2] = (unsigned char)i;
        }
    }
    free(pData);
}

// The label is "orientation main sub", with a wider gap between the numbers.
static int SHEET_LabelWidth(const D2SheetTileStrc* pTile) {
    return D2TOOL_ImgNumberWidth(pTile->nOrient) + D2TOOL_ImgNumberWidth(pTile->nMain) + D2TOOL_ImgNumberWidth(pTile->nSub) + 8;
}

static int SHEET_Compare(const void* pA, const void* pB) {
    const D2SheetTileStrc* pTileA = (const D2SheetTileStrc*)pA;
    const D2SheetTileStrc* pTileB = (const D2SheetTileStrc*)pB;
    if (pTileA->nOrient != pTileB->nOrient) return pTileA->nOrient - pTileB->nOrient;
    if (pTileA->nMain != pTileB->nMain) return pTileA->nMain - pTileB->nMain;
    if (pTileA->nSub != pTileB->nSub) return pTileA->nSub - pTileB->nSub;
    return pTileA->nIndex - pTileB->nIndex;
}

// Lays the tiles out in cells and writes the picture. The tiles' pixels stay with the caller.
static int SHEET_Compose(D2SheetTileStrc* pTile, int nTiles, const unsigned char* abPal, const char* szOut) {
    // layout: rows of cells, a new row at each orientation or when one would pass the width
    int nX = 0;
    int nY = 0;
    int nRowH = 0;
    int nSheetW = 0;
    for (int i = 0; i < nTiles; i++) {
        D2SheetTileStrc* pT = &pTile[i];
        int nPicW = pT->nW > 24 ? pT->nW : 24;
        int nPicH = pT->nH > 12 ? pT->nH : 12;
        int nLabelW = SHEET_LabelWidth(pT);
        pT->nCellW = (nPicW > nLabelW ? nPicW : nLabelW) + SHEET_PAD * 2;
        pT->nCellH = nPicH + 3 + SHEET_LABEL_H + SHEET_PAD * 2;
        if (i > 0 && (pT->nOrient != pTile[i - 1].nOrient || nX + pT->nCellW > SHEET_WIDTH)) {
            nY += nRowH;
            nX = 0;
            nRowH = 0;
        }
        pT->nCellX = nX;
        pT->nCellY = nY;
        nX += pT->nCellW;
        if (pT->nCellH > nRowH) nRowH = pT->nCellH;
        if (nX > nSheetW) nSheetW = nX;
    }
    D2ToolImgStrc sImg;
    D2TOOL_ImgInit(&sImg, nSheetW, nY + nRowH, gabBackground);

    for (int i = 0; i < nTiles; i++) {
        D2SheetTileStrc* pT = &pTile[i];
        int nPicW = pT->nCellW - SHEET_PAD * 2;
        int nPicH = pT->nCellH - 3 - SHEET_LABEL_H - SHEET_PAD * 2;
        int nLeft = pT->nCellX + SHEET_PAD + (nPicW - pT->nW) / 2;
        int nTop = pT->nCellY + SHEET_PAD + (nPicH - pT->nH) / 2;
        for (int nPy = 0; nPy < pT->nH; nPy++) {
            for (int nPx = 0; nPx < pT->nW; nPx++) {
                int nIdx = pT->pbPix[(size_t)nPy * pT->nW + nPx];
                if (nIdx) {
                    unsigned char abRgb[3] = {abPal[nIdx * 3 + 2], abPal[nIdx * 3 + 1], abPal[nIdx * 3]};
                    D2TOOL_ImgPixel(&sImg, nLeft + nPx, nTop + nPy, abRgb);
                }
            }
        }
        int nLabelX = pT->nCellX + (pT->nCellW - SHEET_LabelWidth(pT)) / 2;
        int nLabelY = pT->nCellY + SHEET_PAD + nPicH + 3;
        nLabelX = D2TOOL_ImgDrawNumber(&sImg, nLabelX, nLabelY, pT->nOrient, gabLabel) + 4;
        nLabelX = D2TOOL_ImgDrawNumber(&sImg, nLabelX, nLabelY, pT->nMain, gabLabel) + 4;
        D2TOOL_ImgDrawNumber(&sImg, nLabelX, nLabelY, pT->nSub, gabLabel);
        if (pT->bUnused) {
            for (int nT = 0; nT < 2; nT++) {
                for (int nPx = pT->nCellX + 1 + nT; nPx < pT->nCellX + pT->nCellW - 1 - nT; nPx++) {
                    D2TOOL_ImgPixel(&sImg, nPx, pT->nCellY + 1 + nT, gabRed);
                    D2TOOL_ImgPixel(&sImg, nPx, pT->nCellY + pT->nCellH - 2 - nT, gabRed);
                }
                for (int nPy = pT->nCellY + 1 + nT; nPy < pT->nCellY + pT->nCellH - 1 - nT; nPy++) {
                    D2TOOL_ImgPixel(&sImg, pT->nCellX + 1 + nT, nPy, gabRed);
                    D2TOOL_ImgPixel(&sImg, pT->nCellX + pT->nCellW - 2 - nT, nPy, gabRed);
                }
            }
        }
    }

    D2TOOL_MakeDirs(szOut);
    int bOk = D2TOOL_PngWrite(szOut, &sImg);
    D2TOOL_ImgFree(&sImg);
    return bOk;
}

// ---------------------------------------------------------------------------
// The older 4.1 DT1 files (found in the beta-era leftovers; the game cannot load them)
//   header     u32 4, u32 1, ...; u32 at 0x10 is the offset of the subtile flags
//   blocks     [u32 length][RLE bytes][ee ee ee], one after another, 32 pixels wide, with the
//              same RLE as the 7.6 wall blocks. Their order is the block index.
//   flags      [u32 count][count * 25 bytes][ee ee ee]
//   tiles      right after the flags: 44 bytes (11 dwords, the last one the number of blocks)
//              then that many {i32 x, i32 y, u32 block} placements; tile after tile.
// A file whose tile records carry no placements (the court files) still gives its blocks.
// ---------------------------------------------------------------------------
#define SHEET_LEGACY_MAX_BLOCK 8192

// 1 when the bytes at nPos are a well formed block; *pnLen is its length
static int SHEET_LegacyBlockAt(const unsigned char* pData, uint32_t dwSize, uint32_t nPos, int* pnLen) {
    if ((uint64_t)nPos + 7 > dwSize) {
        return 0;
    }
    int nLen = SHEET_ReadInt(pData + nPos, 4, 0);
    if (nLen < 2 || nLen > SHEET_LEGACY_MAX_BLOCK || (uint64_t)nPos + 4 + nLen + 3 > dwSize) {
        return 0;
    }
    const unsigned char* pEnd = pData + nPos + 4 + nLen;
    if (pEnd[0] != 0xee || pEnd[1] != 0xee || pEnd[2] != 0xee) {
        return 0;
    }
    // the RLE must stay inside 32 columns and inside its length
    const unsigned char* pBlock = pData + nPos + 4;
    int nX = 0;
    int nPixels = 0;
    for (int i = 0; i + 2 <= nLen;) {
        int nSkip = pBlock[i++];
        int nRun = pBlock[i++];
        if (!nSkip && !nRun) {
            nX = 0;
            continue;
        }
        nX += nSkip + nRun;
        if (nX > 32 || i + nRun > nLen) {
            return 0;
        }
        i += nRun;
        nPixels += nRun;
    }
    if (!nPixels) {
        return 0;
    }
    *pnLen = nLen;
    return 1;
}

// Draws the block at nPos (known to be good) into pOut, cropped.
static void SHEET_LegacyDrawBlock(const unsigned char* pData, uint32_t nPos, int nLen, int nOffX, int nOffY, D2SheetTileStrc* pOut) {
    SHEET_DrawRleBlock(pData + nPos + 4, nLen, nOffX, nOffY);
    (void)pOut;
}

static void SHEET_CropCanvas(D2SheetTileStrc* pOut) {
    if (gnMaxX < 0) {
        pOut->nW = pOut->nH = 0;
        pOut->pbPix = NULL;
        return;
    }
    pOut->nW = gnMaxX - gnMinX + 1;
    pOut->nH = gnMaxY - gnMinY + 1;
    pOut->pbPix = (unsigned char*)malloc((size_t)pOut->nW * pOut->nH);
    for (int nY = 0; nY < pOut->nH; nY++) {
        memcpy(pOut->pbPix + (size_t)nY * pOut->nW, gabCanvas + (size_t)(gnMinY + nY) * SHEET_CANVAS + gnMinX, pOut->nW);
    }
}

static void SHEET_ClearCanvas() {
    memset(gabCanvas, 0, sizeof(gabCanvas));
    gnMinX = gnMinY = SHEET_CANVAS;
    gnMaxX = gnMaxY = -1;
}

// ---------------------------------------------------------------------------
// Tile assembly for the 4.1 files that keep a block table (header dword 2 points to
// [1, ?, count, block offsets...], dword 5 is the tile count, dword 6.. the tile headers).
//   A tile is a grid 5 blocks wide, filled from the bottom row up and left to right. Its header
//   (44 bytes, dword 1 is the width, dword 8 a shape number, dword 9 the number of positions)
//   says how many positions it has, but not which blocks they hold. The file stores a block
//   only the first time it is used, in order of use, so a position takes the next stored block
//   or one already seen.
//   Floors are exact: positions 10 and 14 (the two top corners) are the empty block, the others
//   take the next stored blocks.
//   The other tiles are a GUESS. Each position takes the next stored block or one of the two
//   blank blocks, whichever makes the edges meet best (blocks are compared by what is
//   transparent, background or picture along the shared edge), and every stored block must be
//   used once. Sharing of non-blank blocks between tiles is not modelled.
// ---------------------------------------------------------------------------
#define SHEET_ASM_COLS 5
#define SHEET_ASM_MAXPOS 128
#define SHEET_ASM_INF 0x3fffffff
#define SHEET_RULE_PENALTY 60

// classes of the 32 x 32 pixels of a block: 0 nothing drawn, 1 background colour, 2 picture
static void SHEET_BlockClasses(const unsigned char* pData, uint32_t nPos, int nLen, int nBg, unsigned char* pbOut, unsigned* pnHist) {
    memset(pbOut, 0, 32 * 32);
    const unsigned char* pBlock = pData + nPos + 4;
    int nPx = 0;
    int nPy = 0;
    int i = 0;
    while (i + 2 <= nLen) {
        int nSkip = pBlock[i++];
        int nRun = pBlock[i++];
        if (!nSkip && !nRun) {
            nPx = 0;
            nPy++;
            continue;
        }
        nPx += nSkip;
        for (; nRun > 0 && i < nLen; nRun--) {
            int nPix = pBlock[i++];
            if (pnHist) {
                pnHist[nPix]++;
            }
            if (nPy < 32 && nPx < 32) {
                pbOut[nPy * 32 + nPx] = (unsigned char)(nPix == nBg ? 1 : 2);
            }
            nPx++;
        }
    }
}

static int SHEET_EdgeDiff(const unsigned char* pbA, int nStrideA, const unsigned char* pbB, int nStrideB) {
    int nDiff = 0;
    for (int i = 0; i < 32; i++) {
        nDiff += pbA[i * nStrideA] != pbB[i * nStrideB];
    }
    return nDiff;
}

// Draws one tile of nCols x nRows blocks, pnGrid[0] being the bottom left.
static void SHEET_DrawAssembled(const unsigned char* pData, const uint32_t* pdwBlockPos, const int* pnBlockLen, const int* pnGrid, int nNum, D2SheetTileStrc* pOut) {
    SHEET_ClearCanvas();
    int nRows = (nNum + SHEET_ASM_COLS - 1) / SHEET_ASM_COLS;
    for (int p = 0; p < nNum; p++) {
        int nCol = p % SHEET_ASM_COLS;
        int nRow = p / SHEET_ASM_COLS;
        int nBlock = pnGrid[p];
        SHEET_LegacyDrawBlock(pData, pdwBlockPos[nBlock], pnBlockLen[nBlock], nCol * 32, (nRows - 1 - nRow) * 32, NULL);
    }
    SHEET_CropCanvas(pOut);
}

// The 15 positions of a floor tile: two of them (nPair picks which) are the empty block, the others
// take the next stored blocks. When the empty block itself has not been stored yet, the first of the two
// is where it is stored. Returns how many stored blocks the tile uses, -1 when the choice is impossible.
static int SHEET_RuleFill(int nStart, int nPair, int nEmpty, int* pnOut) {
    int nA = 0;
    int nB = 1;
    for (int i = 0; i < nPair; i++) {
        if (++nB == 15) {
            nA++;
            nB = nA + 1;
        }
    }
    int nCounter = nStart;
    for (int p = 0; p < 15; p++) {
        if (p == nA || p == nB) {
            if (nCounter == nEmpty) {
                pnOut[p] = nCounter++;
            } else if (nEmpty < nCounter) {
                pnOut[p] = nEmpty;
            } else {
                return -1; // the empty block has not been stored yet
            }
        } else {
            pnOut[p] = nCounter++;
        }
    }
    return nCounter - nStart;
}

// pnTilePtr: offsets of the nTiles tile headers. Returns the number of tiles drawn.
static int SHEET_AssembleLegacy(const unsigned char* pData, uint32_t dwSize, const uint32_t* pdwBlockPos, const int* pnBlockLen, int nBlocks, const uint32_t* pdwTilePtr, int nTiles, const unsigned char* abPal, const char* szOut) {
    // every tile must fit the grid, or the stored blocks cannot add up
    for (int t = 0; t < nTiles; t++) {
        int nNum = SHEET_ReadInt(pData + pdwTilePtr[t] + 36, 4, 0);
        if (nNum <= 0 || nNum % SHEET_ASM_COLS || nNum > SHEET_ASM_MAXPOS) {
            printf("    tile assembly skipped: tile %d has %d positions, not a multiple of %d\n", t, nNum, SHEET_ASM_COLS);
            return 0;
        }
    }
    // block classes and the edges that are compared
    unsigned* pnHist = (unsigned*)calloc(256, sizeof(unsigned));
    unsigned char* pbCls = (unsigned char*)malloc((size_t)nBlocks * 1024);
    for (int i = 0; i < nBlocks; i++) {
        SHEET_BlockClasses(pData, pdwBlockPos[i], pnBlockLen[i], -1, pbCls + (size_t)i * 1024, pnHist);
    }
    int nBg = 1;
    for (int i = 1; i < 256; i++) {
        if (pnHist[i] > pnHist[nBg]) nBg = i;
    }
    free(pnHist);
    int nBlankA = -1; // all background
    int nBlankB = -1; // nothing drawn
    for (int i = 0; i < nBlocks; i++) {
        SHEET_BlockClasses(pData, pdwBlockPos[i], pnBlockLen[i], nBg, pbCls + (size_t)i * 1024, NULL);
        int n1 = 0, n2 = 0;
        for (int k = 0; k < 1024; k++) {
            unsigned char b = pbCls[(size_t)i * 1024 + k];
            n1 += b == 1;
            n2 += b == 2;
        }
        if (nBlankA < 0 && n1 == 1024) nBlankA = i;
        if (nBlankB < 0 && n1 == 0 && n2 == 0) nBlankB = i;
    }

    int nFloorBlank = nBlankA >= 0 ? nBlankA : nBlankB; // the empty block floors share
    // floors that follow the rule: orientation 3, 128 wide, 15 positions
    int* pnTileNum = (int*)malloc(sizeof(int) * nTiles);
    int* pbRule = (int*)calloc(nTiles, sizeof(int));
    int nFloors = 0;
    int nPositions = 0;
    for (int t = 0; t < nTiles; t++) {
        const unsigned char* pHead = pData + pdwTilePtr[t];
        pnTileNum[t] = SHEET_ReadInt(pHead + 36, 4, 0);
        nPositions += pnTileNum[t];
        if (nFloorBlank >= 0 && SHEET_ReadInt(pHead, 4, 0) == 3 && SHEET_ReadInt(pHead + 4, 4, 0) == 128 && pnTileNum[t] == 15) {
            pbRule[t] = 1;
            nFloors++;
        }
    }
    int nWalls = nTiles - nFloors;
    int nCounter = 0;

    int nStates = nBlocks + 1;
    int* pnCost = (int*)malloc(sizeof(int) * nStates);
    int* pnNext = (int*)malloc(sizeof(int) * nStates);
    int* pnGridCur = (int*)malloc(sizeof(int) * nStates * SHEET_ASM_MAXPOS);
    int* pnGridNext = (int*)malloc(sizeof(int) * nStates * SHEET_ASM_MAXPOS);
    unsigned char* pbChoice = (unsigned char*)malloc((size_t)(nPositions ? nPositions : 1) * nStates);
    int* pnTileStart = (int*)calloc(nTiles, sizeof(int));
    for (int s = 0; s < nStates; s++) {
        pnCost[s] = SHEET_ASM_INF;
    }
    pnCost[nCounter] = 0;
    int nPos = 0;
    int nBlank[2] = {nFloorBlank, nBlankB};
    // the ordinary floor has its empty block in the two top corners, positions 10 and 14; any other
    // choice has to fit much better
    int nDefaultPair = 0;
    for (int a = 0, b = 1, i = 0; ; i++) {
        if (a == 10 && b == 14) {
            nDefaultPair = i;
            break;
        }
        if (++b == 15) {
            a++;
            b = a + 1;
        }
    }
    int* pnRulePrev = (int*)malloc(sizeof(int) * nTiles * nStates);
    unsigned char* pbRulePair = (unsigned char*)calloc((size_t)nTiles * nStates, 1);
    for (int t = 0; t < nTiles; t++) {
        pnTileStart[t] = nPos;
        if (pbRule[t]) {
            // a floor: try every choice of the two empty positions from every state
            for (int s = 0; s < nStates; s++) {
                pnNext[s] = SHEET_ASM_INF;
            }
            for (int s = 0; s < nStates; s++) {
                if (pnCost[s] >= SHEET_ASM_INF) {
                    continue;
                }
                for (int nPair = 0; nPair < 105; nPair++) {
                    int anGrid[15];
                    int nUsed = SHEET_RuleFill(s, nPair, nFloorBlank, anGrid);
                    if (nUsed < 0 || s + nUsed >= nStates) {
                        continue;
                    }
                    int nSeam = 0;
                    for (int p = 0; p < 15; p++) {
                        int nCol = p % SHEET_ASM_COLS;
                        if (nCol > 0) {
                            nSeam += SHEET_EdgeDiff(pbCls + (size_t)anGrid[p - 1] * 1024 + 31, 32, pbCls + (size_t)anGrid[p] * 1024, 32);
                        }
                        if (p >= SHEET_ASM_COLS) {
                            nSeam += SHEET_EdgeDiff(pbCls + (size_t)anGrid[p - SHEET_ASM_COLS] * 1024, 1, pbCls + (size_t)anGrid[p] * 1024 + 31 * 32, 1);
                        }
                    }
                    nSeam += nPair == nDefaultPair ? 0 : SHEET_RULE_PENALTY;
                    int nTo = s + nUsed;
                    if (pnCost[s] + nSeam < pnNext[nTo]) {
                        pnNext[nTo] = pnCost[s] + nSeam;
                        pnRulePrev[t * nStates + nTo] = s;
                        pbRulePair[(size_t)t * nStates + nTo] = (unsigned char)nPair;
                    }
                }
            }
            int* pnSwapCost = pnCost;
            pnCost = pnNext;
            pnNext = pnSwapCost;
            nPos += pnTileNum[t];
            continue;
        }
        for (int p = 0; p < pnTileNum[t]; p++, nPos++) {
            int nCol = p % SHEET_ASM_COLS;
            int nRow = p / SHEET_ASM_COLS;
            for (int s = 0; s < nStates; s++) {
                pnNext[s] = SHEET_ASM_INF;
            }
            memset(pbChoice + (size_t)nPos * nStates, 255, nStates);
            for (int s = 0; s < nStates; s++) {
                if (pnCost[s] >= SHEET_ASM_INF) {
                    continue;
                }
                const int* pnG = pnGridCur + (size_t)s * SHEET_ASM_MAXPOS;
                int nLeft = nCol > 0 ? pnG[p - 1] : -1;
                int nBelow = nRow > 0 ? pnG[p - SHEET_ASM_COLS] : -1;
                for (int k = 0; k < 3; k++) {
                    int nCand;
                    int nTo;
                    if (k == 0) {
                        if (s >= nBlocks) continue;
                        nCand = s;
                        nTo = s + 1;
                    } else {
                        nCand = nBlank[k - 1];
                        nTo = s;
                        if (nCand < 0 || nCand >= s) continue;
                    }
                    const unsigned char* pbC = pbCls + (size_t)nCand * 1024;
                    int nSeam = 0;
                    if (nLeft >= 0) {
                        nSeam += SHEET_EdgeDiff(pbCls + (size_t)nLeft * 1024 + 31, 32, pbC, 32);
                    }
                    if (nBelow >= 0) {
                        nSeam += SHEET_EdgeDiff(pbCls + (size_t)nBelow * 1024, 1, pbC + 31 * 32, 1);
                    }
                    int nTotal = pnCost[s] + nSeam;
                    if (nTotal < pnNext[nTo]) {
                        pnNext[nTo] = nTotal;
                        pbChoice[(size_t)nPos * nStates + nTo] = (unsigned char)k;
                        int* pnDst = pnGridNext + (size_t)nTo * SHEET_ASM_MAXPOS;
                        memcpy(pnDst, pnG, sizeof(int) * p);
                        pnDst[p] = nCand;
                    }
                }
            }
            int* pnSwap = pnCost;
            pnCost = pnNext;
            pnNext = pnSwap;
            pnSwap = pnGridCur;
            pnGridCur = pnGridNext;
            pnGridNext = pnSwap;
        }
    }
    // the end state: every stored block used, else the furthest one reached
    int nEnd = -1;
    for (int s = nStates - 1; s >= 0; s--) {
        if (pnCost[s] < SHEET_ASM_INF) {
            nEnd = s;
            break;
        }
    }
    int nBest = nEnd >= 0 ? pnCost[nEnd] : 0;
    // walk back
    int* pnVal = (int*)malloc(sizeof(int) * (nPositions ? nPositions : 1));
    int nCnt = nEnd;
    for (int t = nTiles - 1; t >= 0 && nCnt >= 0; t--) {
        int nStart = pnTileStart[t];
        if (pbRule[t]) {
            int nPrev = pnRulePrev[t * nStates + nCnt];
            SHEET_RuleFill(nPrev, pbRulePair[(size_t)t * nStates + nCnt], nFloorBlank, pnVal + nStart);
            nCnt = nPrev;
            continue;
        }
        for (int q = nStart + pnTileNum[t] - 1; q >= nStart; q--) {
            int k = pbChoice[(size_t)q * nStates + nCnt];
            if (k == 255) {
                nCnt = -1;
                break;
            }
            if (k == 0) {
                pnVal[q] = nCnt - 1;
                nCnt--;
            } else {
                pnVal[q] = nBlank[k - 1];
            }
        }
    }
    int bOk = nCnt >= 0 || nPositions == 0;
    printf("    tile assembly: %d floor tiles exact, %d other tiles guessed, %d of %d stored blocks used, seam cost %d\n", nFloors, nWalls, nEnd, nBlocks, nBest);

    // pictures: the exact floors, and the guessed tiles
    D2SheetTileStrc* pFloor = (D2SheetTileStrc*)calloc(nFloors ? nFloors : 1, sizeof(D2SheetTileStrc));
    D2SheetTileStrc* pGuess = (D2SheetTileStrc*)calloc(nWalls ? nWalls : 1, sizeof(D2SheetTileStrc));
    int nGuess = 0;
    int nFloorDrawn = 0;
    for (int t = 0; t < nTiles; t++) {
        const unsigned char* pHead = pData + pdwTilePtr[t];
        D2SheetTileStrc* pT;
        if (!bOk) {
            continue;
        }
        if (pbRule[t]) {
            pT = &pFloor[nFloorDrawn++];
        } else {
            pT = &pGuess[nGuess++];
        }
        SHEET_DrawAssembled(pData, pdwBlockPos, pnBlockLen, pnVal + pnTileStart[t], pnTileNum[t], pT);
        pT->nOrient = SHEET_ReadInt(pHead, 4, 0);
        pT->nMain = SHEET_ReadInt(pHead + 32, 4, 0);
        pT->nSub = SHEET_ReadInt(pHead + 16, 4, 0);
        pT->nIndex = t;
    }
    int nDrawn = 0;
    char szFloor[D2TOOL_MAX_PATH * 2];
    char szGuess[D2TOOL_MAX_PATH * 2];
    snprintf(szFloor, sizeof(szFloor), "%s", szOut);
    snprintf(szGuess, sizeof(szGuess), "%s", szOut);
    size_t nOutLen = strlen(szOut);
    if (nOutLen > 4) {
        strcpy(szFloor + nOutLen - 4, ".floors.png");
        strcpy(szGuess + nOutLen - 4, ".guess.png");
    }
    if (nFloorDrawn) {
        SHEET_Compose(pFloor, nFloorDrawn, abPal, szFloor);
        nDrawn += nFloorDrawn;
    }
    if (nGuess) {
        // keep file order: the guesses are in tile order already
        SHEET_Compose(pGuess, nGuess, abPal, szGuess);
        nDrawn += nGuess;
    }
    for (int i = 0; i < nFloorDrawn; i++) free(pFloor[i].pbPix);
    for (int i = 0; i < nGuess; i++) free(pGuess[i].pbPix);
    free(pFloor);
    free(pGuess);
    free(pnVal);
    free(pnTileStart);
    free(pbChoice);
    free(pnGridNext);
    free(pnGridCur);
    free(pnNext);
    free(pnCost);
    free(pbRulePair);
    free(pnRulePrev);
    free(pbRule);
    free(pnTileNum);
    free(pbCls);
    return nDrawn;
}

// Draws the blocks of a 4.1 file and the tiles that list their blocks. szOut is the path of
// the tile picture; the blocks go to the same name with ".blocks.png".
static void SHEET_DrawLegacy(const D2ToolVfsStrc* pVfs, const char* szPath, const unsigned char* pData, uint32_t dwSize, const char* szOut) {
    // the blocks: walk the file, taking each well formed block
    int nMaxBlock = 4096;
    uint32_t* pdwBlockPos = (uint32_t*)malloc(sizeof(uint32_t) * nMaxBlock);
    int* pnBlockLen = (int*)malloc(sizeof(int) * nMaxBlock);
    int nBlocks = 0;
    // a file with a block table lists the offsets of its blocks exactly
    int nTableTiles = dwSize >= 28 ? SHEET_ReadInt(pData + 20, 4, 0) : 0;
    int nTable = dwSize >= 28 ? SHEET_ReadInt(pData + 8, 4, 0) : 0;
    int bTable = 0;
    if (nTableTiles > 0 && nTableTiles < 4096 && nTable >= 24 + 4 * nTableTiles && (uint32_t)nTable + 12 <= dwSize) {
        int nCount = SHEET_ReadInt(pData + nTable + 8, 4, 0);
        // the older layout puts the placements after each tile header, so its last dword is not 0
        uint32_t dwTile0 = (uint32_t)SHEET_ReadInt(pData + 24, 4, 0);
        int bNoPlacements = (uint64_t)dwTile0 + 44 <= dwSize && SHEET_ReadInt(pData + dwTile0 + 40, 4, 0) == 0;
        if (bNoPlacements && nCount > 0 && nCount < 100000 && (int64_t)nTable + 12 + (int64_t)nCount * 4 <= dwSize) {
            bTable = 1;
            if (nCount > nMaxBlock) {
                nMaxBlock = nCount;
                pdwBlockPos = (uint32_t*)realloc(pdwBlockPos, sizeof(uint32_t) * nMaxBlock);
                pnBlockLen = (int*)realloc(pnBlockLen, sizeof(int) * nMaxBlock);
            }
            for (int i = 0; i < nCount; i++) {
                uint32_t dwPtr = (uint32_t)SHEET_ReadInt(pData + nTable + 12 + i * 4, 4, 0);
                int nLen = dwPtr + 4 <= dwSize ? SHEET_ReadInt(pData + dwPtr, 4, 0) : -1;
                if (nLen < 2 || nLen > SHEET_LEGACY_MAX_BLOCK || (uint64_t)dwPtr + 4 + nLen > dwSize) {
                    bTable = 0;
                    break;
                }
                pdwBlockPos[i] = dwPtr;
                pnBlockLen[i] = nLen;
                nBlocks = i + 1;
            }
            if (!bTable) {
                nBlocks = 0;
            }
        }
    }
    uint32_t nPos = 16;
    while (!bTable && nPos + 7 < dwSize) {
        int nLen;
        if (SHEET_LegacyBlockAt(pData, dwSize, nPos, &nLen)) {
            if (nBlocks == nMaxBlock) {
                nMaxBlock *= 2;
                pdwBlockPos = (uint32_t*)realloc(pdwBlockPos, sizeof(uint32_t) * nMaxBlock);
                pnBlockLen = (int*)realloc(pnBlockLen, sizeof(int) * nMaxBlock);
            }
            pdwBlockPos[nBlocks] = nPos;
            pnBlockLen[nBlocks] = nLen;
            nBlocks++;
            nPos += 4 + nLen + 3;
        } else {
            nPos++;
        }
    }

    unsigned char abPal[768];
    SHEET_LoadPalette(pVfs, szPath, abPal);
    char szBlocksOut[D2TOOL_MAX_PATH * 2];
    snprintf(szBlocksOut, sizeof(szBlocksOut), "%s", szOut);
    size_t nOutLen = strlen(szBlocksOut);
    if (nOutLen > 4) {
        strcpy(szBlocksOut + nOutLen - 4, ".blocks.png");
    }

    // the contact sheet of blocks: a new row every 32 blocks, the label is "row index 0"
    D2SheetTileStrc* pBlock = (D2SheetTileStrc*)calloc(nBlocks ? nBlocks : 1, sizeof(D2SheetTileStrc));
    for (int i = 0; i < nBlocks; i++) {
        SHEET_ClearCanvas();
        SHEET_LegacyDrawBlock(pData, pdwBlockPos[i], pnBlockLen[i], 0, 0, &pBlock[i]);
        SHEET_CropCanvas(&pBlock[i]);
        pBlock[i].nOrient = i / 32;
        pBlock[i].nMain = i;
        pBlock[i].nIndex = i;
    }
    int nWroteBlocks = nBlocks ? SHEET_Compose(pBlock, nBlocks, abPal, szBlocksOut) : 0;

    // the tiles of a file with a block table
    if (bTable) {
        uint32_t* pdwTilePtr = (uint32_t*)malloc(sizeof(uint32_t) * nTableTiles);
        int bGood = 1;
        for (int t = 0; t < nTableTiles; t++) {
            pdwTilePtr[t] = 0;
            if (24 + t * 4 + 4 <= (int)dwSize) {
                pdwTilePtr[t] = (uint32_t)SHEET_ReadInt(pData + 24 + t * 4, 4, 0);
            }
            if ((uint64_t)pdwTilePtr[t] + 44 > dwSize) {
                bGood = 0;
                break;
            }
        }
        if (bGood) {
            SHEET_AssembleLegacy(pData, dwSize, pdwBlockPos, pnBlockLen, nBlocks, pdwTilePtr, nTableTiles, abPal, szOut);
        }
        free(pdwTilePtr);
    }

    // the tiles, when the records carry placements
    int nTilesDrawn = 0;
    int nTilesSeen = 0;
    int nFlagsPos = dwSize >= 20 ? SHEET_ReadInt(pData + 16, 4, 0) : 0;
    if (!bTable && nFlagsPos > 0 && (uint32_t)nFlagsPos + 4 < dwSize) {
        int nFlagSets = SHEET_ReadInt(pData + nFlagsPos, 4, 0);
        int64_t nTilePos = (int64_t)nFlagsPos + 4 + (int64_t)nFlagSets * 25 + 3;
        int nMaxTile = 256;
        D2SheetTileStrc* pTile = (D2SheetTileStrc*)calloc(nMaxTile, sizeof(D2SheetTileStrc));
        while (nFlagSets >= 0 && nFlagSets < 100000 && nTilePos + 44 <= dwSize) {
            const unsigned char* pHeader = pData + nTilePos;
            int nPlace = SHEET_ReadInt(pHeader + 40, 4, 0);
            if (nPlace < 0 || nPlace > 500 || nTilePos + 44 + (int64_t)nPlace * 12 > dwSize) {
                break;
            }
            nTilesSeen++;
            if (nPlace) {
                if (nTilesDrawn == nMaxTile) {
                    nMaxTile *= 2;
                    pTile = (D2SheetTileStrc*)realloc(pTile, sizeof(D2SheetTileStrc) * nMaxTile);
                    memset(pTile + nTilesDrawn, 0, sizeof(D2SheetTileStrc) * (nMaxTile - nTilesDrawn));
                }
                SHEET_ClearCanvas();
                for (int k = 0; k < nPlace; k++) {
                    const unsigned char* pPlace = pHeader + 44 + k * 12;
                    int nBlock = SHEET_ReadInt(pPlace + 8, 4, 0);
                    if (nBlock >= 0 && nBlock < nBlocks) {
                        SHEET_LegacyDrawBlock(pData, pdwBlockPos[nBlock], pnBlockLen[nBlock], SHEET_ReadInt(pPlace, 4, 0), SHEET_ReadInt(pPlace + 4, 4, 0), NULL);
                    }
                }
                D2SheetTileStrc* pT = &pTile[nTilesDrawn];
                SHEET_CropCanvas(pT);
                pT->nOrient = SHEET_ReadInt(pHeader, 4, 0);
                pT->nMain = SHEET_ReadInt(pHeader + 20, 4, 0);
                pT->nSub = SHEET_ReadInt(pHeader + 24, 4, 0);
                pT->nIndex = nTilesDrawn;
                nTilesDrawn++;
            }
            nTilePos += 44 + (int64_t)nPlace * 12;
        }
        if (nTilesDrawn) {
            qsort(pTile, nTilesDrawn, sizeof(D2SheetTileStrc), SHEET_Compare);
            SHEET_Compose(pTile, nTilesDrawn, abPal, szOut);
        }
        for (int i = 0; i < nTilesDrawn; i++) {
            free(pTile[i].pbPix);
        }
        free(pTile);
    }
    printf("  4.1 file %s: %d blocks%s, %d tile records, %d with block placements%s\n", szPath, nBlocks, nWroteBlocks ? " (block sheet written)" : "", nTilesSeen, nTilesDrawn, nTilesDrawn ? " (tile sheet written)" : "");

    for (int i = 0; i < nBlocks; i++) {
        free(pBlock[i].pbPix);
    }
    free(pBlock);
    free(pdwBlockPos);
    free(pnBlockLen);
}


// Draws one file: 1 when done, 0 on a failure, -1 when the file is not a 7.6 DT1. bBox puts a red box round each tile that no map uses.
static int SHEET_DrawFile(const D2ToolVfsStrc* pVfs, const D2Dt1InfoStrc* pInfo, int bBox, const char* szOut) {
    uint32_t dwSize = 0;
    unsigned char* pData = D2TOOL_VfsRead(pVfs, pInfo->szPath, &dwSize);
    if (!pData) {
        fprintf(stderr, "%s: could not read the file\n", pInfo->szPath);
        return 0;
    }
    D2ToolDt1Strc sDt1;
    if (!D2TOOL_Dt1Parse(pData, dwSize, &sDt1)) {
        fprintf(stderr, "%s: skipped: not the 7.6 DT1 format (%u bytes, header %d.%d)\n", pInfo->szPath, (unsigned)dwSize, dwSize >= 8 ? SHEET_ReadInt(pData, 4, 0) : -1, dwSize >= 8 ? SHEET_ReadInt(pData + 4, 4, 0) : -1);
        // keep the bytes next to where the picture would be, for a closer look
        char szRaw[D2TOOL_MAX_PATH * 2];
        snprintf(szRaw, sizeof(szRaw), "%s", szOut);
        size_t nRawLen = strlen(szRaw);
        if (nRawLen > 4) {
            strcpy(szRaw + nRawLen - 4, ".dt1");
            D2TOOL_MakeDirs(szRaw);
            FILE* pRaw = fopen(szRaw, "wb");
            if (pRaw) {
                fwrite(pData, 1, dwSize, pRaw);
                fclose(pRaw);
            }
        }
        if (dwSize >= 8 && SHEET_ReadInt(pData, 4, 0) == 4 && SHEET_ReadInt(pData + 4, 4, 0) == 1) {
            SHEET_DrawLegacy(pVfs, pInfo->szPath, pData, dwSize, szOut);
        }
        free(pData);
        return -1;
    }
    int nTileList = SHEET_ReadInt(pData + 272, 4, 0);
    unsigned char abPal[768];
    SHEET_LoadPalette(pVfs, pInfo->szPath, abPal);

    int nTiles = sDt1.nNumTile;
    D2SheetTileStrc* pTile = (D2SheetTileStrc*)calloc(nTiles ? nTiles : 1, sizeof(D2SheetTileStrc));
    for (int i = 0; i < nTiles; i++) {
        pTile[i].nOrient = sDt1.pTile[i].nOrient;
        pTile[i].nMain = sDt1.pTile[i].nMain;
        pTile[i].nSub = sDt1.pTile[i].nSub;
        pTile[i].nIndex = i;
        pTile[i].bUnused = bBox && pInfo->pbUsed && !pInfo->pbUsed[i];
        SHEET_DecodeTile(pData, dwSize, nTileList, i, &pTile[i]);
    }
    qsort(pTile, nTiles, sizeof(D2SheetTileStrc), SHEET_Compare);

    int bOk = SHEET_Compose(pTile, nTiles, abPal, szOut);
    for (int i = 0; i < nTiles; i++) {
        free(pTile[i].pbPix);
    }
    free(pTile);
    D2TOOL_Dt1Free(&sDt1);
    free(pData);
    return bOk;
}

// "<out>\\<kind>\\act1\\court\\court.png" for data\global\tiles\act1\court\court.dt1
static void SHEET_OutPath(const char* szOutDir, const char* szKind, const char* szPath, char* szOut, int nOut) {
    const char* szRel = strstr(szPath, "tiles\\");
    szRel = szRel ? szRel + 6 : szPath;
    snprintf(szOut, nOut, "%s\\%s\\%s", szOutDir, szKind, szRel);
    size_t nLen = strlen(szOut);
    if (nLen > 4 && !strcmp(szOut + nLen - 4, ".dt1")) {
        strcpy(szOut + nLen - 4, ".png");
    }
}

int main(int argc, char** argv) {
    if (D2TOOL_ArgFlag(argc, argv, "-h") || D2TOOL_ArgFlag(argc, argv, "--help")) {
        printf("d2_dt1_sheets: draws the unused DT1 files, and the loaded ones with their unused tiles boxed in red.\n");
        printf("  --out <dir>   where the pictures go (default: dt1_sheets)\n");
        D2TOOL_PrintCommonUsage();
        return 0;
    }
    const char* szOutDir = D2TOOL_ArgValue(argc, argv, "--out");
    if (!szOutDir) {
        szOutDir = "dt1_sheets";
    }

    D2ToolVfsStrc sVfs;
    D2ToolCodeRefsStrc sCode;
    memset(&sCode, 0, sizeof(sCode));
    if (!D2TOOL_OpenFromArgs(argc, argv, &sVfs, &sCode)) {
        return 2;
    }
    D2Dt1AnalysisStrc sAnalysis;
    DT1A_Analyze(&sVfs, &sCode, &sAnalysis);

    int nFilesDrawn = 0;
    int nTilesDrawn = 0;
    int nFailed = 0;
    int nSkipped = 0;
    for (int i = 0; i < sAnalysis.sFiles.nNumItem; i++) {
        D2Dt1InfoStrc* pInfo = &sAnalysis.pInfo[i];
        int nVerdict = sAnalysis.pnVerdict[i];
        const char* szKind = NULL;
        int bBox = 0;
        if (nVerdict == DT1_VERDICT_UNUSED || nVerdict == DT1_VERDICT_UNLOADED) {
            szKind = "unused_files";
        } else if (nVerdict == DT1_VERDICT_LOADED && !pInfo->bParseFailed && DT1A_IsConclusive(pInfo)) {
            int nUnused = 0;
            for (int t = 0; t < pInfo->sDt1.nNumTile; t++) {
                nUnused += pInfo->pbUsed[t] ? 0 : 1;
            }
            if (nUnused) {
                szKind = "unused_tiles";
                bBox = 1;
                nTilesDrawn += nUnused;
            }
        }
        if (!szKind) {
            continue;
        }
        char szOut[D2TOOL_MAX_PATH * 2];
        SHEET_OutPath(szOutDir, szKind, pInfo->szPath, szOut, sizeof(szOut));
        int nResult = SHEET_DrawFile(&sVfs, pInfo, bBox, szOut);
        if (nResult > 0) {
            nFilesDrawn++;
            printf("%s\n", szOut);
        } else if (nResult < 0) {
            nSkipped++;
        } else {
            nFailed++;
            fprintf(stderr, "could not draw %s\n", pInfo->szPath);
        }
    }
    printf("\n%d pictures in %s (%d tiles boxed in red), %d skipped%s\n", nFilesDrawn, szOutDir, nTilesDrawn, nSkipped, nFailed ? ", some failed" : "");

    DT1A_Free(&sAnalysis);
    D2TOOL_CodeRefsFree(&sCode);
    D2TOOL_VfsClose(&sVfs);
    return nFailed ? 1 : 0;
}
