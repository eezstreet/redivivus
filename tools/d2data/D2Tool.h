#ifndef D2TOOL_D2TOOL_H
#define D2TOOL_D2TOOL_H

// What the data tools share: growable lists, the file view over the loose data folder plus
// the MPQ archives, excel (.txt) tables, the scan of the C++ sources for file names, and
// the DS1 and DT1 readers. Plain C style on purpose, like the game's own sources.

#include "MpqReader.h"

#include <stdint.h>
#include <stdio.h>

#define D2TOOL_MAX_PATH 520
#define D2TOOL_MAX_MPQ 16
#define D2TOOL_TILES_DIR "data\\global\\tiles\\"

// ---------------------------------------------------------------------------
// A list of copied strings.
// ---------------------------------------------------------------------------
struct D2ToolStrListStrc {
    char** apszItem;
    int nNumItem;
    int nCapItem;
};

void D2TOOL_StrListAdd(D2ToolStrListStrc* pList, const char* szText);
// exact compare; -1 when absent
int D2TOOL_StrListFind(const D2ToolStrListStrc* pList, const char* szText);
// adds only when absent; returns the index of the item either way
int D2TOOL_StrListAddUnique(D2ToolStrListStrc* pList, const char* szText);
void D2TOOL_StrListFree(D2ToolStrListStrc* pList);
// a sort by text, for stable reports
void D2TOOL_StrListSort(D2ToolStrListStrc* pList);

// Lower case and '\' as the separator, in place.
void D2TOOL_NormalizePath(char* szPath);
// 1 when szText ends with szTail (both already normalized).
int D2TOOL_EndsWith(const char* szText, const char* szTail);
// 1 when the normalized file name szRef (an exact name, a trailing part of a name, or a
// pattern with '*') names the normalized path szPath.
int D2TOOL_RefMatchesPath(const char* szPath, const char* szRef);

// ---------------------------------------------------------------------------
// Files: the loose data folder first, then the archives, newest archive first.
// ---------------------------------------------------------------------------
struct D2ToolVfsStrc {
    char szDataDir[D2TOOL_MAX_PATH]; // the folder that holds "global"; empty when there is none
    D2MpqStrc* apMpq[D2TOOL_MAX_MPQ];
    int nNumMpq;
};

// szMpqDir holds d2data.mpq and the others; szDataDir is the loose override folder or NULL.
// Returns the number of archives opened.
int D2TOOL_VfsOpen(D2ToolVfsStrc* pVfs, const char* szMpqDir, const char* szDataDir);
void D2TOOL_VfsClose(D2ToolVfsStrc* pVfs);
// szPath is a game path such as "data\\global\\excel\\levels.txt". NULL when missing.
unsigned char* D2TOOL_VfsRead(const D2ToolVfsStrc* pVfs, const char* szPath, uint32_t* pdwSize);
// Where the file would come from: "loose" or an archive's name; NULL when missing.
const char* D2TOOL_VfsWhere(const D2ToolVfsStrc* pVfs, const char* szPath);
// Every file under data\global\tiles with the extension (".ds1" or ".dt1"), normalized.
void D2TOOL_VfsListTiles(const D2ToolVfsStrc* pVfs, const char* szExt, D2ToolStrListStrc* pOut);

// ---------------------------------------------------------------------------
// Excel tables.
// ---------------------------------------------------------------------------
struct D2ToolTxtStrc {
    char* pBuf;
    char** apCell;
    int nRows; // includes the header row
    int nCols;
};

// szName is the table name without folder or extension, e.g. "lvlprest".
int D2TOOL_TxtLoad(const D2ToolVfsStrc* pVfs, const char* szName, D2ToolTxtStrc* pTxt);
void D2TOOL_TxtFree(D2ToolTxtStrc* pTxt);
// Column by header name, not case sensitive, spaces ignored ("File 1" is "File1"); -1 if absent.
int D2TOOL_TxtCol(const D2ToolTxtStrc* pTxt, const char* szHeader);
// "" outside the table. Row 0 is the header row.
const char* D2TOOL_TxtCell(const D2ToolTxtStrc* pTxt, int nRow, int nCol);
int D2TOOL_TxtInt(const D2ToolTxtStrc* pTxt, int nRow, int nCol);
// A file column value ("Act1/Town/Floor.dt1", or "0"/"" for none) as the full normalized
// game path under data\global\tiles. Returns 0 when the cell names no file.
int D2TOOL_TilePathFromCell(const char* szCell, char* szOut, int nOut);

// ---------------------------------------------------------------------------
// File names written in the C++ sources.
// ---------------------------------------------------------------------------
struct D2ToolCodeRefStrc {
    char szRef[D2TOOL_MAX_PATH];   // normalized; the part after "tiles\" when there is one
    char szWhere[D2TOOL_MAX_PATH]; // first place it was written: file:line
    int bDs1;
};

struct D2ToolCodeRefsStrc {
    D2ToolCodeRefStrc* pRef;
    int nNumRef;
    int nCapRef;
};

// Reads every .c/.cpp/.h/.inl under szDir and collects the string literals that name a .ds1
// or .dt1 (comments are skipped). Call it once per source folder.
void D2TOOL_ScanCode(const char* szDir, D2ToolCodeRefsStrc* pRefs);
void D2TOOL_CodeRefsFree(D2ToolCodeRefsStrc* pRefs);
// The first code reference that names szPath (a normalized game path); NULL when none.
const D2ToolCodeRefStrc* D2TOOL_CodeRefFind(const D2ToolCodeRefsStrc* pRefs, const char* szPath);

// ---------------------------------------------------------------------------
// DS1 and DT1.
// ---------------------------------------------------------------------------
// A tile is named by its orientation (0 floor, 1-4 walls, 13 shadow, 15 roof ...), the main
// index (6 bits) and the sub index (8 bits).
#define D2TOOL_KEY_ORIENT_COUNT 32
#define D2TOOL_KEY_COUNT (D2TOOL_KEY_ORIENT_COUNT * 64 * 256)
#define D2TOOL_KEY(nOrient, nMain, nSub) ((((nOrient) & 31) << 14) | (((nMain) & 63) << 8) | ((nSub) & 255))

// A set of tile keys, one byte per key.
struct D2ToolKeySetStrc {
    unsigned char* pbKey; // D2TOOL_KEY_COUNT bytes
    int bAll;             // every key counts (a file the reader could not take apart)
};

void D2TOOL_KeySetInit(D2ToolKeySetStrc* pSet);
void D2TOOL_KeySetFree(D2ToolKeySetStrc* pSet);
int D2TOOL_KeySetHas(const D2ToolKeySetStrc* pSet, int nKey);
void D2TOOL_KeySetMerge(D2ToolKeySetStrc* pDst, const D2ToolKeySetStrc* pSrc);

// Collects the tile keys a DS1 asks for into pSet. Returns 0 when the file cannot be read
// or understood; pSet->bAll is set then so that nothing is wrongly called unused.
int D2TOOL_Ds1CollectKeys(const unsigned char* pData, uint32_t dwSize, D2ToolKeySetStrc* pSet);

struct D2ToolDt1TileStrc {
    int nOrient;
    int nMain;
    int nSub;
};

struct D2ToolDt1Strc {
    D2ToolDt1TileStrc* pTile;
    int nNumTile;
};

// 0 when the data is not a DT1 this reader understands.
int D2TOOL_Dt1Parse(const unsigned char* pData, uint32_t dwSize, D2ToolDt1Strc* pDt1);
void D2TOOL_Dt1Free(D2ToolDt1Strc* pDt1);

// ---------------------------------------------------------------------------
// Small helpers for the mains.
// ---------------------------------------------------------------------------
// "--name value" lookup in argv; NULL when absent.
const char* D2TOOL_ArgValue(int argc, char** argv, const char* szName);
int D2TOOL_ArgFlag(int argc, char** argv, const char* szName);
// Fills the common options: --mpq-dir, --data-dir, --src (repeatable) and the build defaults.
// Returns 0 (and prints why) when no archive could be opened.
int D2TOOL_OpenFromArgs(int argc, char** argv, D2ToolVfsStrc* pVfs, D2ToolCodeRefsStrc* pRefs);
void D2TOOL_PrintCommonUsage();

#endif
