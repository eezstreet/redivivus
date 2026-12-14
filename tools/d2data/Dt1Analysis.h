#ifndef D2TOOL_DT1ANALYSIS_H
#define D2TOOL_DT1ANALYSIS_H

// Which DT1 files, and which tiles inside them, the game never asks for. Shared by
// d2_unused_dt1 (the report) and d2_dt1_sheets (the pictures).

#include "D2Tool.h"

#define DT1_MAX_TYPES 256
#define DT1_FILES_PER_TYPE 32

struct D2Dt1InfoStrc {
    const char* szPath; // points into the list of files
    D2ToolDt1Strc sDt1;
    unsigned char* pbUsed; // per tile
    int bParsed;
    int bParseFailed;
    int bInTypes;     // named in some LvlTypes.txt row
    int bMaskLoaded;  // selected by the Dt1Mask of a map
    int bProcedural;  // belongs to an outdoor level type, whose tiles code places
    int bAllUsed;     // a map the reader could not take apart loads this file
    const D2ToolCodeRefStrc* pCode;
};

// the verdict per file
#define DT1_VERDICT_UNUSED 0   // no LvlTypes row and no code names it
#define DT1_VERDICT_UNLOADED 1 // a LvlTypes row names it, no level's Dt1Mask selects it
#define DT1_VERDICT_CODE 2     // named only in code
#define DT1_VERDICT_LOADED 3

struct D2Dt1AnalysisStrc {
    D2ToolStrListStrc sFiles;
    D2Dt1InfoStrc* pInfo; // per file
    int* pnVerdict;       // per file
    int anCount[4];
    int nTilesTotal;  // tiles of loaded files with a conclusive check
    int nTilesUnused; // of them, unused by every map
    D2ToolStrListStrc sMissing;
};

void DT1A_Analyze(const D2ToolVfsStrc* pVfs, const D2ToolCodeRefsStrc* pCode, D2Dt1AnalysisStrc* pAnalysis);
void DT1A_Free(D2Dt1AnalysisStrc* pAnalysis);
// 1 when the tile check of a loaded file is conclusive (no outdoor type, no code name, every map read)
int DT1A_IsConclusive(const D2Dt1InfoStrc* pInfo);

#endif
