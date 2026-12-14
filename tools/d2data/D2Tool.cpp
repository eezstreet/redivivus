#include "D2Tool.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <strings.h>
#define _strnicmp strncasecmp
#include <dirent.h>
#include <sys/stat.h>
#endif

#ifndef D2TOOL_DEFAULT_MPQ_DIR
#define D2TOOL_DEFAULT_MPQ_DIR "."
#endif
#ifndef D2TOOL_DEFAULT_DATA_DIR
#define D2TOOL_DEFAULT_DATA_DIR "data"
#endif
#ifndef D2TOOL_ROOT
#define D2TOOL_ROOT "."
#endif

// ---------------------------------------------------------------------------
// Strings
// ---------------------------------------------------------------------------
static char* TOOL_StrDup(const char* szText) {
    size_t nLen = strlen(szText);
    char* szCopy = (char*)malloc(nLen + 1);
    memcpy(szCopy, szText, nLen + 1);
    return szCopy;
}

void D2TOOL_StrListAdd(D2ToolStrListStrc* pList, const char* szText) {
    if (pList->nNumItem == pList->nCapItem) {
        pList->nCapItem = pList->nCapItem ? pList->nCapItem * 2 : 64;
        pList->apszItem = (char**)realloc(pList->apszItem, pList->nCapItem * sizeof(char*));
    }
    pList->apszItem[pList->nNumItem++] = TOOL_StrDup(szText);
}

int D2TOOL_StrListFind(const D2ToolStrListStrc* pList, const char* szText) {
    for (int i = 0; i < pList->nNumItem; i++) {
        if (!strcmp(pList->apszItem[i], szText)) {
            return i;
        }
    }
    return -1;
}

int D2TOOL_StrListAddUnique(D2ToolStrListStrc* pList, const char* szText) {
    int nIndex = D2TOOL_StrListFind(pList, szText);
    if (nIndex >= 0) {
        return nIndex;
    }
    D2TOOL_StrListAdd(pList, szText);
    return pList->nNumItem - 1;
}

void D2TOOL_StrListFree(D2ToolStrListStrc* pList) {
    for (int i = 0; i < pList->nNumItem; i++) {
        free(pList->apszItem[i]);
    }
    free(pList->apszItem);
    memset(pList, 0, sizeof(*pList));
}

static int TOOL_CompareStr(const void* pA, const void* pB) {
    return strcmp(*(char* const*)pA, *(char* const*)pB);
}

void D2TOOL_StrListSort(D2ToolStrListStrc* pList) {
    if (pList->nNumItem > 1) {
        qsort(pList->apszItem, pList->nNumItem, sizeof(char*), TOOL_CompareStr);
    }
}

void D2TOOL_NormalizePath(char* szPath) {
    for (; *szPath; szPath++) {
        if (*szPath == '/') {
            *szPath = '\\';
        } else {
            *szPath = (char)tolower((unsigned char)*szPath);
        }
    }
}

int D2TOOL_EndsWith(const char* szText, const char* szTail) {
    size_t nText = strlen(szText);
    size_t nTail = strlen(szTail);
    return nText >= nTail && !strcmp(szText + nText - nTail, szTail);
}

static int TOOL_Glob(const char* szText, const char* szPattern) {
    for (; *szPattern; szPattern++) {
        if (*szPattern == '*') {
            while (szPattern[1] == '*') {
                szPattern++;
            }
            for (const char* p = szText;; p++) {
                if (TOOL_Glob(p, szPattern + 1)) {
                    return 1;
                }
                if (!*p) {
                    return 0;
                }
            }
        }
        if (*szText != *szPattern) {
            return 0;
        }
        szText++;
    }
    return *szText == 0;
}

int D2TOOL_RefMatchesPath(const char* szPath, const char* szRef) {
    // the reference may be the whole path, or the part after "tiles\", or just its tail
    const char* szCandidate = szPath;
    for (;;) {
        if (TOOL_Glob(szCandidate, szRef)) {
            return 1;
        }
        const char* szSlash = strchr(szCandidate, '\\');
        if (!szSlash) {
            return 0;
        }
        szCandidate = szSlash + 1;
    }
}

// ---------------------------------------------------------------------------
// Folder walking
// ---------------------------------------------------------------------------
typedef void (*fpTOOL_VisitFile)(const char* szFullPath, void* pCtx);

static void TOOL_WalkDir(const char* szDir, fpTOOL_VisitFile fpVisit, void* pCtx) {
    char szPath[D2TOOL_MAX_PATH];
#ifdef _WIN32
    WIN32_FIND_DATAA sFind;
    snprintf(szPath, sizeof(szPath), "%s\\*", szDir);
    HANDLE hFind = FindFirstFileA(szPath, &sFind);
    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }
    do {
        if (!strcmp(sFind.cFileName, ".") || !strcmp(sFind.cFileName, "..")) {
            continue;
        }
        snprintf(szPath, sizeof(szPath), "%s\\%s", szDir, sFind.cFileName);
        if (sFind.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            TOOL_WalkDir(szPath, fpVisit, pCtx);
        } else {
            fpVisit(szPath, pCtx);
        }
    } while (FindNextFileA(hFind, &sFind));
    FindClose(hFind);
#else
    DIR* pDir = opendir(szDir);
    if (!pDir) {
        return;
    }
    struct dirent* pEntry;
    while ((pEntry = readdir(pDir)) != NULL) {
        if (!strcmp(pEntry->d_name, ".") || !strcmp(pEntry->d_name, "..")) {
            continue;
        }
        snprintf(szPath, sizeof(szPath), "%s/%s", szDir, pEntry->d_name);
        struct stat sStat;
        if (stat(szPath, &sStat)) {
            continue;
        }
        if (S_ISDIR(sStat.st_mode)) {
            TOOL_WalkDir(szPath, fpVisit, pCtx);
        } else {
            fpVisit(szPath, pCtx);
        }
    }
    closedir(pDir);
#endif
}

static unsigned char* TOOL_ReadWholeFile(const char* szPath, uint32_t* pdwSize) {
    FILE* pFile = fopen(szPath, "rb");
    if (!pFile) {
        return NULL;
    }
    fseek(pFile, 0, SEEK_END);
    long nSize = ftell(pFile);
    fseek(pFile, 0, SEEK_SET);
    unsigned char* pData = (unsigned char*)malloc((size_t)nSize + 1);
    if (!pData || (nSize > 0 && fread(pData, 1, (size_t)nSize, pFile) != (size_t)nSize)) {
        free(pData);
        fclose(pFile);
        return NULL;
    }
    pData[nSize] = 0;
    fclose(pFile);
    if (pdwSize) {
        *pdwSize = (uint32_t)nSize;
    }
    return pData;
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------
// Archives in the order the game mounts them, last one wins.
static const char* gszMpqLoad[] = {"d2data", "d2char", "d2sfx", "d2music", "d2speech", "d2video", "d2exp", "d2xvideo", "d2xtalk", "d2xmusic", "patch_d2"};

int D2TOOL_VfsOpen(D2ToolVfsStrc* pVfs, const char* szMpqDir, const char* szDataDir) {
    memset(pVfs, 0, sizeof(*pVfs));
    if (szDataDir && *szDataDir) {
        strncpy(pVfs->szDataDir, szDataDir, sizeof(pVfs->szDataDir) - 1);
        size_t nLen = strlen(pVfs->szDataDir);
        while (nLen && (pVfs->szDataDir[nLen - 1] == '\\' || pVfs->szDataDir[nLen - 1] == '/')) {
            pVfs->szDataDir[--nLen] = 0;
        }
    }
    // newest first, so that a lookup stops at the archive that wins
    int nCount = (int)(sizeof(gszMpqLoad) / sizeof(gszMpqLoad[0]));
    for (int i = nCount - 1; i >= 0 && pVfs->nNumMpq < D2TOOL_MAX_MPQ; i--) {
        char szPath[D2TOOL_MAX_PATH];
        snprintf(szPath, sizeof(szPath), "%s/%s.mpq", szMpqDir, gszMpqLoad[i]);
        D2MpqStrc* pMpq = D2MPQ_Open(szPath);
        if (pMpq) {
            pVfs->apMpq[pVfs->nNumMpq++] = pMpq;
        }
    }
    return pVfs->nNumMpq;
}

void D2TOOL_VfsClose(D2ToolVfsStrc* pVfs) {
    for (int i = 0; i < pVfs->nNumMpq; i++) {
        D2MPQ_Close(pVfs->apMpq[i]);
    }
    pVfs->nNumMpq = 0;
}

static int TOOL_LoosePath(const D2ToolVfsStrc* pVfs, const char* szPath, char* szOut, int nOut) {
    if (!pVfs->szDataDir[0]) {
        return 0;
    }
    const char* szRel = szPath;
    if (!_strnicmp(szRel, "data\\", 5) || !_strnicmp(szRel, "data/", 5)) {
        szRel += 5;
    }
    snprintf(szOut, nOut, "%s/%s", pVfs->szDataDir, szRel);
#ifndef _WIN32
    for (char* p = szOut; *p; p++) {
        if (*p == '\\') {
            *p = '/';
        }
    }
#endif
    return 1;
}

unsigned char* D2TOOL_VfsRead(const D2ToolVfsStrc* pVfs, const char* szPath, uint32_t* pdwSize) {
    char szLoose[D2TOOL_MAX_PATH];
    if (TOOL_LoosePath(pVfs, szPath, szLoose, sizeof(szLoose))) {
        unsigned char* pData = TOOL_ReadWholeFile(szLoose, pdwSize);
        if (pData) {
            return pData;
        }
    }
    for (int i = 0; i < pVfs->nNumMpq; i++) {
        if (D2MPQ_Has(pVfs->apMpq[i], szPath)) {
            return D2MPQ_Read(pVfs->apMpq[i], szPath, pdwSize);
        }
    }
    return NULL;
}

const char* D2TOOL_VfsWhere(const D2ToolVfsStrc* pVfs, const char* szPath) {
    char szLoose[D2TOOL_MAX_PATH];
    if (TOOL_LoosePath(pVfs, szPath, szLoose, sizeof(szLoose))) {
        FILE* pFile = fopen(szLoose, "rb");
        if (pFile) {
            fclose(pFile);
            return "loose";
        }
    }
    for (int i = 0; i < pVfs->nNumMpq; i++) {
        if (D2MPQ_Has(pVfs->apMpq[i], szPath)) {
            const char* szName = D2MPQ_GetPath(pVfs->apMpq[i]);
            const char* szSlash = strrchr(szName, '/');
            const char* szBack = strrchr(szName, '\\');
            if (szBack > szSlash) {
                szSlash = szBack;
            }
            return szSlash ? szSlash + 1 : szName;
        }
    }
    return NULL;
}

struct D2ToolListCtxStrc {
    const char* szDataDir;
    const char* szExt;
    D2ToolStrListStrc* pOut;
};

static void TOOL_VisitLooseTile(const char* szFullPath, void* pCtx) {
    D2ToolListCtxStrc* pList = (D2ToolListCtxStrc*)pCtx;
    char szName[D2TOOL_MAX_PATH];
    snprintf(szName, sizeof(szName), "data\\%s", szFullPath + strlen(pList->szDataDir) + 1);
    D2TOOL_NormalizePath(szName);
    if (D2TOOL_EndsWith(szName, pList->szExt)) {
        D2TOOL_StrListAddUnique(pList->pOut, szName);
    }
}

void D2TOOL_VfsListTiles(const D2ToolVfsStrc* pVfs, const char* szExt, D2ToolStrListStrc* pOut) {
    // the archives list their contents in (listfile)
    for (int i = 0; i < pVfs->nNumMpq; i++) {
        uint32_t dwSize = 0;
        unsigned char* pList = D2MPQ_Read(pVfs->apMpq[i], "(listfile)", &dwSize);
        if (!pList) {
            fprintf(stderr, "warning: %s has no (listfile); its files cannot be enumerated\n", D2MPQ_GetPath(pVfs->apMpq[i]));
            continue;
        }
        char* pLine = (char*)pList;
        char* pEnd = (char*)pList + dwSize;
        while (pLine < pEnd) {
            char* pNext = pLine;
            while (pNext < pEnd && *pNext != '\r' && *pNext != '\n' && *pNext != ';') {
                pNext++;
            }
            char cSaved = pNext < pEnd ? *pNext : 0;
            if (pNext < pEnd) {
                *pNext = 0;
            }
            char szName[D2TOOL_MAX_PATH];
            strncpy(szName, pLine, sizeof(szName) - 1);
            szName[sizeof(szName) - 1] = 0;
            D2TOOL_NormalizePath(szName);
            if (!strncmp(szName, D2TOOL_TILES_DIR, strlen(D2TOOL_TILES_DIR)) && D2TOOL_EndsWith(szName, szExt)) {
                D2TOOL_StrListAddUnique(pOut, szName);
            }
            (void)cSaved;
            pLine = pNext + 1;
        }
        free(pList);
    }
    if (pVfs->szDataDir[0]) {
        char szTiles[D2TOOL_MAX_PATH];
        snprintf(szTiles, sizeof(szTiles), "%s/global/tiles", pVfs->szDataDir);
        D2ToolListCtxStrc sCtx = {pVfs->szDataDir, szExt, pOut};
        TOOL_WalkDir(szTiles, TOOL_VisitLooseTile, &sCtx);
    }
    D2TOOL_StrListSort(pOut);
}

// ---------------------------------------------------------------------------
// Excel tables
// ---------------------------------------------------------------------------
int D2TOOL_TxtLoad(const D2ToolVfsStrc* pVfs, const char* szName, D2ToolTxtStrc* pTxt) {
    memset(pTxt, 0, sizeof(*pTxt));
    char szPath[D2TOOL_MAX_PATH];
    snprintf(szPath, sizeof(szPath), "data\\global\\excel\\%s.txt", szName);
    uint32_t dwSize = 0;
    unsigned char* pData = D2TOOL_VfsRead(pVfs, szPath, &dwSize);
    if (!pData) {
        return 0;
    }
    pTxt->pBuf = (char*)pData;
    char* pEnd = pTxt->pBuf + dwSize;

    // pass 1: rows and the widest row
    int nRows = 0;
    int nCols = 0;
    int nRowCols = 1;
    int bRowHasText = 0;
    for (char* p = pTxt->pBuf; p < pEnd; p++) {
        if (*p == '\t') {
            nRowCols++;
            bRowHasText = 1;
        } else if (*p == '\n') {
            if (bRowHasText) {
                nRows++;
                if (nRowCols > nCols) {
                    nCols = nRowCols;
                }
            }
            nRowCols = 1;
            bRowHasText = 0;
        } else if (*p != '\r') {
            bRowHasText = 1;
        }
    }
    if (bRowHasText) {
        nRows++;
        if (nRowCols > nCols) {
            nCols = nRowCols;
        }
    }
    if (!nRows) {
        return 0;
    }
    pTxt->nRows = nRows;
    pTxt->nCols = nCols;
    pTxt->apCell = (char**)calloc((size_t)nRows * nCols, sizeof(char*));

    // pass 2: split in place
    int nRow = 0;
    int nCol = 0;
    char* pCell = pTxt->pBuf;
    for (char* p = pTxt->pBuf;; p++) {
        int bEnd = p >= pEnd;
        char c = bEnd ? '\n' : *p;
        if (c != '\t' && c != '\n') {
            continue;
        }
        if (!bEnd) {
            *p = 0;
        }
        char* pTrim = p;
        while (pTrim > pCell && pTrim[-1] == '\r') {
            *--pTrim = 0;
        }
        if (nRow < nRows && nCol < nCols) {
            pTxt->apCell[(size_t)nRow * nCols + nCol] = pCell;
        }
        nCol++;
        pCell = p + 1;
        if (c == '\n') {
            // a blank line is overwritten by the next one
            if (nRow < nRows && (nCol > 1 || *pTxt->apCell[(size_t)nRow * nCols])) {
                nRow++;
            }
            nCol = 0;
        }
        if (bEnd) {
            break;
        }
    }
    return 1;
}

void D2TOOL_TxtFree(D2ToolTxtStrc* pTxt) {
    free(pTxt->pBuf);
    free(pTxt->apCell);
    memset(pTxt, 0, sizeof(*pTxt));
}

static int TOOL_HeaderEquals(const char* szA, const char* szB) {
    for (;;) {
        while (*szA == ' ') {
            szA++;
        }
        while (*szB == ' ') {
            szB++;
        }
        if (tolower((unsigned char)*szA) != tolower((unsigned char)*szB)) {
            return 0;
        }
        if (!*szA) {
            return 1;
        }
        szA++;
        szB++;
    }
}

int D2TOOL_TxtCol(const D2ToolTxtStrc* pTxt, const char* szHeader) {
    for (int nCol = 0; nCol < pTxt->nCols; nCol++) {
        if (TOOL_HeaderEquals(D2TOOL_TxtCell(pTxt, 0, nCol), szHeader)) {
            return nCol;
        }
    }
    return -1;
}

const char* D2TOOL_TxtCell(const D2ToolTxtStrc* pTxt, int nRow, int nCol) {
    if (nRow < 0 || nRow >= pTxt->nRows || nCol < 0 || nCol >= pTxt->nCols) {
        return "";
    }
    const char* szCell = pTxt->apCell[(size_t)nRow * pTxt->nCols + nCol];
    return szCell ? szCell : "";
}

int D2TOOL_TxtInt(const D2ToolTxtStrc* pTxt, int nRow, int nCol) {
    return atoi(D2TOOL_TxtCell(pTxt, nRow, nCol));
}

int D2TOOL_TilePathFromCell(const char* szCell, char* szOut, int nOut) {
    if (!szCell || !*szCell || !strcmp(szCell, "0")) {
        return 0;
    }
    if (!_strnicmp(szCell, "data\\", 5) || !_strnicmp(szCell, "data/", 5)) {
        snprintf(szOut, nOut, "%s", szCell);
    } else {
        snprintf(szOut, nOut, "%s%s", D2TOOL_TILES_DIR, szCell);
    }
    D2TOOL_NormalizePath(szOut);
    return 1;
}

// ---------------------------------------------------------------------------
// The sources
// ---------------------------------------------------------------------------
static void TOOL_AddCodeRef(D2ToolCodeRefsStrc* pRefs, const char* szLiteral, const char* szFile, int nLine) {
    char szRef[D2TOOL_MAX_PATH];
    strncpy(szRef, szLiteral, sizeof(szRef) - 1);
    szRef[sizeof(szRef) - 1] = 0;
    D2TOOL_NormalizePath(szRef);
    int bDs1 = D2TOOL_EndsWith(szRef, ".ds1");
    if (!bDs1 && !D2TOOL_EndsWith(szRef, ".dt1")) {
        return;
    }
    // both the printf form and the data path mean the part after the tiles folder
    const char* szTiles = strstr(szRef, "tiles\\");
    const char* szRel = szTiles ? szTiles + 6 : szRef;
    // a printf conversion stands for any text
    char szPattern[D2TOOL_MAX_PATH];
    int nOut = 0;
    for (const char* p = szRel; *p && nOut < (int)sizeof(szPattern) - 2; p++) {
        if (*p == '%') {
            p++;
            while (*p && !isalpha((unsigned char)*p)) {
                p++;
            }
            szPattern[nOut++] = '*';
            if (!*p) {
                break;
            }
        } else {
            szPattern[nOut++] = *p;
        }
    }
    szPattern[nOut] = 0;
    if (!szPattern[0]) {
        return;
    }
    for (int i = 0; i < pRefs->nNumRef; i++) {
        if (!strcmp(pRefs->pRef[i].szRef, szPattern)) {
            return;
        }
    }
    if (pRefs->nNumRef == pRefs->nCapRef) {
        pRefs->nCapRef = pRefs->nCapRef ? pRefs->nCapRef * 2 : 64;
        pRefs->pRef = (D2ToolCodeRefStrc*)realloc(pRefs->pRef, pRefs->nCapRef * sizeof(D2ToolCodeRefStrc));
    }
    D2ToolCodeRefStrc* pRef = &pRefs->pRef[pRefs->nNumRef++];
    strncpy(pRef->szRef, szPattern, sizeof(pRef->szRef) - 1);
    pRef->szRef[sizeof(pRef->szRef) - 1] = 0;
    snprintf(pRef->szWhere, sizeof(pRef->szWhere), "%s:%d", szFile, nLine);
    pRef->bDs1 = bDs1;
}

static void TOOL_ScanBuffer(const char* pText, long nSize, const char* szFile, D2ToolCodeRefsStrc* pRefs) {
    int nLine = 1;
    long i = 0;
    while (i < nSize) {
        char c = pText[i];
        if (c == '\n') {
            nLine++;
            i++;
        } else if (c == '/' && i + 1 < nSize && pText[i + 1] == '/') {
            while (i < nSize && pText[i] != '\n') {
                i++;
            }
        } else if (c == '/' && i + 1 < nSize && pText[i + 1] == '*') {
            i += 2;
            while (i + 1 < nSize && !(pText[i] == '*' && pText[i + 1] == '/')) {
                if (pText[i] == '\n') {
                    nLine++;
                }
                i++;
            }
            i += 2;
        } else if (c == '\'') {
            i++;
            while (i < nSize && pText[i] != '\'' && pText[i] != '\n') {
                if (pText[i] == '\\') {
                    i++;
                }
                i++;
            }
            i++;
        } else if (c == '"') {
            char szLiteral[D2TOOL_MAX_PATH];
            int nLen = 0;
            int nStartLine = nLine;
            i++;
            while (i < nSize && pText[i] != '"' && pText[i] != '\n') {
                char ch = pText[i];
                if (ch == '\\' && i + 1 < nSize) {
                    ch = pText[i + 1];
                    i += 2;
                } else {
                    i++;
                }
                if (nLen < (int)sizeof(szLiteral) - 1) {
                    szLiteral[nLen++] = ch;
                }
            }
            szLiteral[nLen] = 0;
            i++;
            if (nLen >= 4) {
                TOOL_AddCodeRef(pRefs, szLiteral, szFile, nStartLine);
            }
        } else {
            i++;
        }
    }
}

struct D2ToolScanCtxStrc {
    const char* szRoot;
    D2ToolCodeRefsStrc* pRefs;
};

static void TOOL_VisitSource(const char* szFullPath, void* pCtx) {
    D2ToolScanCtxStrc* pScan = (D2ToolScanCtxStrc*)pCtx;
    if (!D2TOOL_EndsWith(szFullPath, ".cpp") && !D2TOOL_EndsWith(szFullPath, ".h") && !D2TOOL_EndsWith(szFullPath, ".c") && !D2TOOL_EndsWith(szFullPath, ".inl")) {
        return;
    }
    uint32_t dwSize = 0;
    unsigned char* pData = TOOL_ReadWholeFile(szFullPath, &dwSize);
    if (!pData) {
        return;
    }
    const char* szShort = szFullPath;
    size_t nRoot = strlen(pScan->szRoot);
    if (!strncmp(szFullPath, pScan->szRoot, nRoot)) {
        szShort = szFullPath + nRoot;
        while (*szShort == '/' || *szShort == '\\') {
            szShort++;
        }
    }
    TOOL_ScanBuffer((const char*)pData, (long)dwSize, szShort, pScan->pRefs);
    free(pData);
}

void D2TOOL_ScanCode(const char* szDir, D2ToolCodeRefsStrc* pRefs) {
    D2ToolScanCtxStrc sCtx = {D2TOOL_ROOT, pRefs};
    TOOL_WalkDir(szDir, TOOL_VisitSource, &sCtx);
}

void D2TOOL_CodeRefsFree(D2ToolCodeRefsStrc* pRefs) {
    free(pRefs->pRef);
    memset(pRefs, 0, sizeof(*pRefs));
}

const D2ToolCodeRefStrc* D2TOOL_CodeRefFind(const D2ToolCodeRefsStrc* pRefs, const char* szPath) {
    for (int i = 0; i < pRefs->nNumRef; i++) {
        if (D2TOOL_RefMatchesPath(szPath, pRefs->pRef[i].szRef)) {
            return &pRefs->pRef[i];
        }
    }
    return NULL;
}

// ---------------------------------------------------------------------------
// Tile key sets
// ---------------------------------------------------------------------------
void D2TOOL_KeySetInit(D2ToolKeySetStrc* pSet) {
    pSet->pbKey = (unsigned char*)calloc(D2TOOL_KEY_COUNT, 1);
    pSet->bAll = 0;
}

void D2TOOL_KeySetFree(D2ToolKeySetStrc* pSet) {
    free(pSet->pbKey);
    pSet->pbKey = NULL;
}

int D2TOOL_KeySetHas(const D2ToolKeySetStrc* pSet, int nKey) {
    return pSet->bAll || pSet->pbKey[nKey];
}

void D2TOOL_KeySetMerge(D2ToolKeySetStrc* pDst, const D2ToolKeySetStrc* pSrc) {
    if (pSrc->bAll) {
        pDst->bAll = 1;
    }
    for (int i = 0; i < D2TOOL_KEY_COUNT; i++) {
        pDst->pbKey[i] |= pSrc->pbKey[i];
    }
}

// ---------------------------------------------------------------------------
// DS1
// ---------------------------------------------------------------------------
struct D2ToolCursorStrc {
    const unsigned char* pCur;
    const unsigned char* pEnd;
};

static int TOOL_ReadInt(D2ToolCursorStrc* pCursor, int32_t* pnValue) {
    if (pCursor->pEnd - pCursor->pCur < 4) {
        return 0;
    }
    memcpy(pnValue, pCursor->pCur, 4);
    pCursor->pCur += 4;
    return 1;
}

static int TOOL_SkipBytes(D2ToolCursorStrc* pCursor, int64_t nBytes) {
    if (nBytes < 0 || pCursor->pEnd - pCursor->pCur < nBytes) {
        return 0;
    }
    pCursor->pCur += nBytes;
    return 1;
}

// The cells of one layer, left in place.
static const unsigned char* TOOL_TakeLayer(D2ToolCursorStrc* pCursor, int64_t nCells) {
    const unsigned char* pLayer = pCursor->pCur;
    return TOOL_SkipBytes(pCursor, nCells * 4) ? pLayer : NULL;
}

static uint32_t TOOL_Cell(const unsigned char* pLayer, int64_t nIndex) {
    uint32_t dwCell;
    memcpy(&dwCell, pLayer + nIndex * 4, 4);
    return dwCell;
}

static void TOOL_SetKey(D2ToolKeySetStrc* pSet, int nOrient, uint32_t dwCell) {
    pSet->pbKey[D2TOOL_KEY(nOrient, (int)((dwCell >> 20) & 0x3F), (int)((dwCell >> 8) & 0xFF))] = 1;
}

int D2TOOL_Ds1CollectKeys(const unsigned char* pData, uint32_t dwSize, D2ToolKeySetStrc* pSet) {
    // the layout follows ParsePresetsOfDrlgFile in Source/D2Common/Drlg/Preset.cpp
    D2ToolCursorStrc sCursor = {pData, pData + dwSize};
    int32_t nVersion, nWidth, nHeight, nValue;
    if (!TOOL_ReadInt(&sCursor, &nVersion) || !TOOL_ReadInt(&sCursor, &nWidth) || !TOOL_ReadInt(&sCursor, &nHeight)) {
        pSet->bAll = 1;
        return 0;
    }
    if (nVersion < 1 || nVersion > 30 || nWidth < 0 || nHeight < 0 || nWidth > 4096 || nHeight > 4096) {
        pSet->bAll = 1;
        return 0;
    }
    if (nVersion >= 8 && !TOOL_ReadInt(&sCursor, &nValue)) {
        pSet->bAll = 1;
        return 0;
    }
    if (nVersion >= 10 && !TOOL_ReadInt(&sCursor, &nValue)) {
        pSet->bAll = 1;
        return 0;
    }
    if (nVersion >= 3) {
        int32_t nFiles;
        if (!TOOL_ReadInt(&sCursor, &nFiles) || nFiles < 0 || nFiles > 1000) {
            pSet->bAll = 1;
            return 0;
        }
        for (int i = 0; i < nFiles; i++) {
            while (sCursor.pCur < sCursor.pEnd && *sCursor.pCur) {
                sCursor.pCur++;
            }
            if (sCursor.pCur >= sCursor.pEnd) {
                pSet->bAll = 1;
                return 0;
            }
            sCursor.pCur++;
        }
    }
    int64_t nCells = (int64_t)(nWidth + 1) * (nHeight + 1);
    if (nVersion >= 9 && nVersion <= 13 && !TOOL_SkipBytes(&sCursor, 8)) {
        pSet->bAll = 1;
        return 0;
    }

    const unsigned char* apWall[8];
    const unsigned char* apOrient[8];
    const unsigned char* apFloor[8];
    int nWalls = 1;
    int nFloors = 1;
    int bOk = 1;
    if (nVersion >= 4) {
        int32_t nNumWalls, nNumFloors = 1;
        if (!TOOL_ReadInt(&sCursor, &nNumWalls) || (nVersion >= 16 && !TOOL_ReadInt(&sCursor, &nNumFloors)) || nNumWalls < 0 || nNumWalls > 8 || nNumFloors < 0 || nNumFloors > 8) {
            pSet->bAll = 1;
            return 0;
        }
        nWalls = nNumWalls;
        nFloors = nNumFloors;
        for (int i = 0; i < nWalls && bOk; i++) {
            apWall[i] = TOOL_TakeLayer(&sCursor, nCells);
            apOrient[i] = TOOL_TakeLayer(&sCursor, nCells);
            bOk = apWall[i] && apOrient[i];
        }
        for (int i = 0; i < nFloors && bOk; i++) {
            apFloor[i] = TOOL_TakeLayer(&sCursor, nCells);
            bOk = apFloor[i] != NULL;
        }
    } else {
        // old files: wall, floor, orientation, then a group-tag layer
        apWall[0] = TOOL_TakeLayer(&sCursor, nCells);
        apFloor[0] = TOOL_TakeLayer(&sCursor, nCells);
        apOrient[0] = TOOL_TakeLayer(&sCursor, nCells);
        bOk = apWall[0] && apFloor[0] && apOrient[0] && TOOL_TakeLayer(&sCursor, nCells);
    }
    const unsigned char* pShadow = bOk ? TOOL_TakeLayer(&sCursor, nCells) : NULL;
    if (!bOk || !pShadow) {
        pSet->bAll = 1;
        return 0;
    }
    if (nVersion < 7) {
        // the game maps old orientation numbers; this reader does not, so keep every tile
        pSet->bAll = 1;
    }

    for (int nLayer = 0; nLayer < nWalls; nLayer++) {
        for (int64_t c = 0; c < nCells; c++) {
            uint32_t dwWall = TOOL_Cell(apWall[nLayer], c);
            if (!dwWall) {
                continue;
            }
            int nOrient = (int)(TOOL_Cell(apOrient[nLayer], c) & 31);
            TOOL_SetKey(pSet, nOrient, dwWall);
            if (nOrient >= 1 && nOrient <= 4) {
                // the corner pieces (3 and 4) are also picked by the room builder for walls 1 and 2
                TOOL_SetKey(pSet, 3, dwWall);
                TOOL_SetKey(pSet, 4, dwWall);
            }
        }
    }
    for (int nLayer = 0; nLayer < nFloors; nLayer++) {
        for (int64_t c = 0; c < nCells; c++) {
            TOOL_SetKey(pSet, 0, TOOL_Cell(apFloor[nLayer], c));
        }
    }
    for (int64_t c = 0; c < nCells; c++) {
        TOOL_SetKey(pSet, 13, TOOL_Cell(pShadow, c));
    }
    return 1;
}

// ---------------------------------------------------------------------------
// DT1
// ---------------------------------------------------------------------------
int D2TOOL_Dt1Parse(const unsigned char* pData, uint32_t dwSize, D2ToolDt1Strc* pDt1) {
    // header: version 7.6, 260 zero bytes, tile count, offset of the tile headers (96 bytes each)
    memset(pDt1, 0, sizeof(*pDt1));
    if (dwSize < 276) {
        return 0;
    }
    int32_t nVersion1, nVersion2, nTiles, nOffset;
    memcpy(&nVersion1, pData, 4);
    memcpy(&nVersion2, pData + 4, 4);
    memcpy(&nTiles, pData + 268, 4);
    memcpy(&nOffset, pData + 272, 4);
    if (nVersion1 != 7 || nVersion2 != 6 || nTiles < 0 || nTiles > 100000 || nOffset < 0 || (int64_t)nOffset + (int64_t)nTiles * 96 > dwSize) {
        return 0;
    }
    pDt1->pTile = (D2ToolDt1TileStrc*)calloc(nTiles ? nTiles : 1, sizeof(D2ToolDt1TileStrc));
    pDt1->nNumTile = nTiles;
    for (int i = 0; i < nTiles; i++) {
        const unsigned char* pHeader = pData + nOffset + (size_t)i * 96;
        int32_t nOrient, nMain, nSub;
        memcpy(&nOrient, pHeader + 20, 4);
        memcpy(&nMain, pHeader + 24, 4);
        memcpy(&nSub, pHeader + 28, 4);
        pDt1->pTile[i].nOrient = nOrient;
        pDt1->pTile[i].nMain = nMain;
        pDt1->pTile[i].nSub = nSub;
    }
    return 1;
}

void D2TOOL_Dt1Free(D2ToolDt1Strc* pDt1) {
    free(pDt1->pTile);
    memset(pDt1, 0, sizeof(*pDt1));
}

// ---------------------------------------------------------------------------
// Arguments
// ---------------------------------------------------------------------------
const char* D2TOOL_ArgValue(int argc, char** argv, const char* szName) {
    for (int i = 1; i + 1 < argc; i++) {
        if (!strcmp(argv[i], szName)) {
            return argv[i + 1];
        }
    }
    return NULL;
}

int D2TOOL_ArgFlag(int argc, char** argv, const char* szName) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], szName)) {
            return 1;
        }
    }
    return 0;
}

int D2TOOL_OpenFromArgs(int argc, char** argv, D2ToolVfsStrc* pVfs, D2ToolCodeRefsStrc* pRefs) {
    const char* szMpqDir = D2TOOL_ArgValue(argc, argv, "--mpq-dir");
    if (!szMpqDir) {
        szMpqDir = D2TOOL_DEFAULT_MPQ_DIR;
    }
    const char* szDataDir = D2TOOL_ArgValue(argc, argv, "--data-dir");
    if (!szDataDir) {
        szDataDir = D2TOOL_DEFAULT_DATA_DIR;
    }
    if (!strcmp(szDataDir, "none")) {
        szDataDir = NULL;
    }
    if (!D2TOOL_VfsOpen(pVfs, szMpqDir, szDataDir)) {
        fprintf(stderr, "error: no archive (d2data.mpq ...) found in '%s'; give the folder with --mpq-dir\n", szMpqDir);
        return 0;
    }
    fprintf(stderr, "archives: %d in %s\nloose data: %s\n", pVfs->nNumMpq, szMpqDir, szDataDir ? szDataDir : "(none)");

    int nSources = 0;
    for (int i = 1; i + 1 < argc; i++) {
        if (!strcmp(argv[i], "--src")) {
            D2TOOL_ScanCode(argv[i + 1], pRefs);
            nSources++;
        }
    }
    if (!nSources) {
        char szDir[D2TOOL_MAX_PATH];
        snprintf(szDir, sizeof(szDir), "%s/Source", D2TOOL_ROOT);
        D2TOOL_ScanCode(szDir, pRefs);
        snprintf(szDir, sizeof(szDir), "%s/Redivivus", D2TOOL_ROOT);
        D2TOOL_ScanCode(szDir, pRefs);
    }
    fprintf(stderr, "code references to .ds1/.dt1 files: %d\n", pRefs->nNumRef);
    return 1;
}

void D2TOOL_PrintCommonUsage() {
    printf("  --mpq-dir <folder>   folder with d2data.mpq and the other archives (default: next to d2.exe)\n");
    printf("  --data-dir <folder>  loose data folder that overrides the archives, or 'none' (default: the repo's data/)\n");
    printf("  --src <folder>       C++ source folder to search for file names; repeatable (default: Source and Redivivus)\n");
    printf("  -v                   list every file with the reason, not only the unused ones\n");
}
