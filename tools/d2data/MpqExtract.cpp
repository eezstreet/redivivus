// d2_mpq_extract: copies files out of the game's archives into a folder, for the art tools.
//
//   d2_mpq_extract --out <dir> [--mpq-dir <dir>] [--data-dir <dir>|none] <what>...
//
// <what> is a game path prefix ("data\global\monsters\fa\") or, with a leading '=', one exact
// file ("=data\global\palette\act1\pal.dat"). A prefix is matched against the (listfile) of every
// archive; each file is read through the usual file view, so the newest archive wins and the
// loose data folder (when given) overrides the archives. patch_d2.mpq has no (listfile), so
// files that live only there have to be named exactly with '='.
// The files land under <dir> with the game path in lower case and '/' as the separator.

#include "D2Tool.h"
#include "Png.h"

#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int EXTRACT_ArgIsOption(const char* szArg) {
    return !strcmp(szArg, "--out") || !strcmp(szArg, "--mpq-dir") || !strcmp(szArg, "--data-dir");
}

static int EXTRACT_WriteFile(const D2ToolVfsStrc* pVfs, const char* szName, const char* szOutDir) {
    char szPath[D2TOOL_MAX_PATH];
    char szOut[D2TOOL_MAX_PATH * 2];
    snprintf(szPath, sizeof(szPath), "%s", szName);
    D2TOOL_NormalizePath(szPath);
    uint32_t dwSize = 0;
    unsigned char* pbData = D2TOOL_VfsRead(pVfs, szPath, &dwSize);
    if (!pbData) {
        return 0;
    }
    snprintf(szOut, sizeof(szOut), "%s/%s", szOutDir, szPath);
    for (char* p = szOut + strlen(szOutDir) + 1; *p; p++) {
        if (*p == '\\') {
            *p = '/';
        }
    }
    D2TOOL_MakeDirs(szOut);
    FILE* pFile = fopen(szOut, "wb");
    int nOk = 0;
    if (pFile) {
        nOk = fwrite(pbData, 1, dwSize, pFile) == dwSize;
        fclose(pFile);
    }
    free(pbData);
    return nOk;
}

int main(int argc, char** argv) {
    const char* szOutDir = D2TOOL_ArgValue(argc, argv, "--out");
    if (!szOutDir) {
        printf("usage: d2_mpq_extract --out <dir> [--mpq-dir <dir>] [--data-dir <dir>|none] <prefix|=file>...\n");
        return 1;
    }
    const char* szMpqDir = D2TOOL_ArgValue(argc, argv, "--mpq-dir");
    const char* szDataDir = D2TOOL_ArgValue(argc, argv, "--data-dir");
    char szExeDir[D2TOOL_MAX_PATH];
    if (!szMpqDir) {
        // default: the folder of this exe, where the build puts the archives next to d2.exe
        snprintf(szExeDir, sizeof(szExeDir), "%s", argv[0]);
        char* pSlash = strrchr(szExeDir, '\\');
        char* pFwd = strrchr(szExeDir, '/');
        if (pFwd > pSlash) {
            pSlash = pFwd;
        }
        if (pSlash) {
            *pSlash = 0;
        } else {
            snprintf(szExeDir, sizeof(szExeDir), ".");
        }
        szMpqDir = szExeDir;
    }
    if (!szDataDir || !strcmp(szDataDir, "none")) {
        szDataDir = NULL;
    }
    D2ToolVfsStrc sVfs;
    if (!D2TOOL_VfsOpen(&sVfs, szMpqDir, szDataDir)) {
        fprintf(stderr, "error: no archive (d2data.mpq ...) found in '%s'\n", szMpqDir);
        return 1;
    }

    D2ToolStrListStrc sNames = {0, 0, 0};
    int nCopied = 0;
    for (int i = 1; i < argc; i++) {
        if (EXTRACT_ArgIsOption(argv[i])) {
            i++;
            continue;
        }
        if (argv[i][0] == '=') {
            nCopied += EXTRACT_WriteFile(&sVfs, argv[i] + 1, szOutDir);
            continue;
        }
        char szPrefix[D2TOOL_MAX_PATH];
        snprintf(szPrefix, sizeof(szPrefix), "%s", argv[i]);
        D2TOOL_NormalizePath(szPrefix);
        size_t nPrefix = strlen(szPrefix);
        for (int a = 0; a < sVfs.nNumMpq; a++) {
            uint32_t dwSize = 0;
            unsigned char* pbList = D2MPQ_Read(sVfs.apMpq[a], "(listfile)", &dwSize);
            if (!pbList) {
                continue;
            }
            char* pLine = (char*)pbList;
            while (*pLine) {
                char* pEnd = pLine;
                while (*pEnd && *pEnd != '\r' && *pEnd != '\n') {
                    pEnd++;
                }
                char cSaved = *pEnd;
                *pEnd = 0;
                char szName[D2TOOL_MAX_PATH];
                snprintf(szName, sizeof(szName), "%s", pLine);
                D2TOOL_NormalizePath(szName);
                if (!strncmp(szName, szPrefix, nPrefix)) {
                    D2TOOL_StrListAddUnique(&sNames, szName);
                }
                *pEnd = cSaved;
                pLine = pEnd;
                while (*pLine == '\r' || *pLine == '\n') {
                    pLine++;
                }
            }
            free(pbList);
        }
    }
    for (int i = 0; i < sNames.nNumItem; i++) {
        nCopied += EXTRACT_WriteFile(&sVfs, sNames.apszItem[i], szOutDir);
    }
    D2TOOL_StrListFree(&sNames);
    D2TOOL_VfsClose(&sVfs);
    printf("%d files extracted to %s\n", nCopied, szOutDir);
    return 0;
}
