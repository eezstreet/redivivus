// The game's file layer over Storm: loose-file and MPQ access (D2FILE_*), and the archive loader
// (ARCHIVE_*). Formerly the D2Hell module. Hand-written home; the bodies are the recovered ones.

#include "Source/Fog/Src/ArchiveFile.h"
#include "Source/Fog/Src/Fault.h"
#include "Source/Fog/Src/MiscUtil.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"

#ifndef D2_ALLOC_AT
#define D2_ALLOC_AT(size, szFile, nLine) Fog::Memory::AllocClientMemory((size), (szFile), (nLine), 0)
#endif

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif

#ifndef D2_NEW_AT
#define D2_NEW_AT(T, szFile, nLine) ((T*)D2_ALLOC_AT(sizeof(T), (szFile), (nLine)))
#endif

static_assert(sizeof(void*) != 4 || sizeof(::D2FogArchiveStrc) == 0x108, "D2_NEW_AT(D2FogArchiveStrc): the 32-bit layout must be the 0x108 bytes 1.14d allocates");

using namespace Fog::Src::Fault;
using namespace Fog::Src::MiscUtil;

namespace Fog::Src::ArchiveFile {

// 1.14d mac: 002b6584
BOOL __fastcall CheckIfFileExists(D2PoolManagerStrc * pMemory, char * szFilename, D2MPQFileStrc * * ppFile, BOOL bDontLogError) {
    BOOL bFileExists;
    int32_t hFileHandle = Fog::Source::SFile::ARCHIVE_OpenD2FileWrap(szFilename, ppFile);
    if (hFileHandle) {
      bFileExists = 1;
    } else {
      DWORD dwOpenResult;
      dwOpenResult = GetLastError();
      if (!bDontLogError || dwOpenResult != 2) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile("Error opening file: %s", szFilename);
      }

      bFileExists = 0;
    }

    return bFileExists;
}

// Closes an open Storm file (ERRORMANAGER_FCloseFile) and halts on line 0x49 if pFile is null. ECX pMemory is unused; callers pass their pool or 0.
// Provenance: 1.14d asm 00516e84..00516ea6.
// 1.14d mac: 002b65dc
void __fastcall D2FILE_CloseFile(D2PoolManagerStrc * pMemory, D2MPQFileStrc * pFile) {
    if (!pFile) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x49);
      exit(-1);
    }

    Fog::Source::SFile::ERRORMANAGER_FCloseFile(pFile);
}

// Gets a file size from a Storm handle. Returns the size in EAX via its GuardStack tail; D2FILE_AllocAndLoadD2File reads it with MOV ESI,EAX at 005170a0 and uses it as the allocation size. Typed void, that caller allocated from an unassigned register and malloc failed.
// 1.14d mac: 002b661f
DWORD __fastcall D2FILE_GetFileSize(D2PoolManagerStrc * pMemory, D2MPQFileStrc * pFile, LPDWORD pFileSizeOut) {
    DWORD dwFileSizeResult;
    char szArchivePath[260];
    if (!pFile) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x59);
      exit(-1);
    } else {
      dwFileSizeResult = Fog::Source::SFile::ERRORMANAGER_FGetFileSize(pFile, pFileSizeOut);
      if (!dwFileSizeResult) {
        Storm::Source::SFile::SFileGetFileName(pFile, szArchivePath, 0x104);
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x5f);
        exit(-1);
      }

      return dwFileSizeResult;
    }
}

// 1.14d mac: 002b66d5
DWORD __fastcall D2FILE_SeekFile(D2PoolManagerStrc * pMemory, D2MPQFileStrc * pFile, int32_t nDistanceToMove, int * pnNewPos, DWORD dwMoveMethod) {
    char szArchivePath[260];
    if (!pFile) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x70);
      exit(-1);
    }

    DWORD nNewPos = Fog::Source::SFile::SFILE_SetFilePointerThunk(pFile, nDistanceToMove, pnNewPos, dwMoveMethod);
    if (nNewPos != -1) {
      return nNewPos;
    }

    Storm::Source::SFile::SFileGetFileName(pFile, szArchivePath, 0x104);
    Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x79);
    exit(-1);
}

// Reads nBytesToRead from an open MPQ file into pBuffer and halts if the handle is null or the read is short. ESI is callee-saved scratch (00516f98 PUSH ESI, 00516f99 MOV ESI,EDX), not an argument. Each halt pushes its __LINE__ (0x87 at 00516fa5, 0x8f at 00516fef, 0x92 at 00517000) and enters the shared tail D2FILE_ReadFile_HaltTail at 00516faa.
// 1.14d mac: 002b678f
void __fastcall D2FILE_ReadFile(D2PoolManagerStrc * pMemory, D2MPQFileStrc * pFile, void * pBuffer, uint32_t nBytesToRead) {
    uint32_t nBytesRead;
    char szArchivePath[260];
    if (!pFile) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x87);
      exit(-1);
    }

    int bReadOk = Fog::Source::SFile::ERRORMANAGER_FReadFile(pFile, pBuffer, nBytesToRead, &nBytesRead, (LPOVERLAPPED)0x0, nullptr, 0);
    if (!bReadOk) {
      Storm::Source::SFile::SFileGetFileName(pFile, szArchivePath, 0x104);
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x8f);
      exit(-1);
    }
    if (nBytesToRead != nBytesRead) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x92);
      exit(-1);
    }
}

// @sourcefile .\SRC\Archive.cpp
// 1.14d mac: 002b6888
void * __fastcall D2FILE_AllocAndLoadD2File(D2PoolManagerStrc * pMemory, char * szFilename, uint32_t * pSize, char * szFile, int32_t nLine) {
    D2MPQFileStrc* pFile;
    DWORD dwFileSizeHigh;
    if (!CheckIfFileExists(pMemory, szFilename, &pFile, 0)) {
      return nullptr;
    }

    DWORD dwFileSize = D2FILE_GetFileSize(pMemory, pFile, &dwFileSizeHigh);
    void* pBuffer = D2_ALLOC_AT(dwFileSize + 800, ".\\SRC\\Archive.cpp", 0xcf);
    if (!pBuffer) {
      return nullptr;
    }

    D2FILE_ReadFile(pMemory, pFile, pBuffer, dwFileSize);
    D2FILE_CloseFile(pMemory, pFile);
    if (pSize) {
      *pSize = dwFileSize;
    }

    return pBuffer;
}

#if defined(_WIN32) || !D2_MAC_CARBON
static int __stdcall FindMPQOnCd(char * pszMpqName, int * pnPriority, D2ArchiveStrc * * ppArchive, LPSTR szText) {
    char* pcNextBackslash;
    DWORD dwDriveStringsLen;
    UINT nDriveType;
    BOOL bVolumeInfoOk;
    char szDriveStrings[260];
    LPCSTR szCurrentDrive;
    /* DWORD nSize for GetModuleFileNameA */ /* LPSTR lpFilename for GetModuleFileNameA */ /* HMODULE hModule for GetModuleFileNameA */ GetModuleFileNameA((HMODULE)0x0, szText, 0x104);
    szText[0x103] = '\0';
    char cCurrentChar;
    cCurrentChar = *szText;
    char* pcLastComponent;
    pcLastComponent = szText;
    while (cCurrentChar != '\0') {
      pcNextBackslash = Storm::Source::SSTR::SStrChr(pcLastComponent + 1, '\\');
      if (!pcNextBackslash) {
        break;
      }

      pcLastComponent = Storm::Source::SSTR::SStrChr(pcLastComponent + 1, '\\');
      cCurrentChar = *pcLastComponent;
    }

    *pcLastComponent = '\0';
    Storm::Source::SSTR::SStrPack(szText, "\\", 0x7fffffff);
    Storm::Source::SSTR::SStrPack(szText, pszMpqName, 0x7fffffff);
    int bOpenArchiveCdOk;
    bOpenArchiveCdOk = Storm::Source::SFile::SFileOpenArchive(szText, pnPriority, 2, ppArchive);
    if (bOpenArchiveCdOk) {
      archive_opened:
      bOpenArchiveCdOk = 1;
    } else {
      /* LPSTR lpBuffer for GetLogicalDriveStringsA */ /* DWORD nBufferLength for GetLogicalDriveStringsA */ dwDriveStringsLen = GetLogicalDriveStringsA(0x104, szDriveStrings);
      if (dwDriveStringsLen && dwDriveStringsLen < 0x105) {
        cCurrentChar = *pszMpqName;
        while (cCurrentChar == '\\') {
          pszMpqName++;
          cCurrentChar = *pszMpqName;
        }

        szCurrentDrive = szDriveStrings;
        while (true) {
          pcLastComponent = (char*)szCurrentDrive;
          if (szDriveStrings[0] == '\0') {
            break;
          }

          pcLastComponent = pcLastComponent + strlen(pcLastComponent) + 1;
          /* LPCSTR lpRootPathName for GetDriveTypeA */ nDriveType = GetDriveTypeA(szCurrentDrive);
          /* DWORD nFileSystemNameSize for GetVolumeInformationA */ /* LPSTR lpFileSystemNameBuffer for GetVolumeInformationA */ /* LPDWORD lpFileSystemFlags for GetVolumeInformationA */ /* LPDWORD lpMaximumComponentLength for GetVolumeInformationA */ /* LPDWORD lpVolumeSerialNumber for GetVolumeInformationA */ /* DWORD nVolumeNameSize for GetVolumeInformationA */ /* LPSTR lpVolumeNameBuffer for GetVolumeInformationA */ /* LPCSTR lpRootPathName for GetVolumeInformationA */ if (nDriveType == 5) {
            bVolumeInfoOk = GetVolumeInformationA(szCurrentDrive, (LPSTR)0x0, 0, (LPDWORD)0x0, (LPDWORD)0x0, (LPDWORD)0x0, (LPSTR)0x0, 0);
            if (bVolumeInfoOk) {
              Storm::Source::SSTR::SStrCopy(szText, (char*)szCurrentDrive, 0x7fffffff);
              Storm::Source::SSTR::SStrPack(szText, pszMpqName, 0x7fffffff);
              bOpenArchiveCdOk = Storm::Source::SFile::SFileOpenArchive(szText, pnPriority, 2, ppArchive);
              if (bOpenArchiveCdOk) {
                goto archive_opened;
              }
            }
          }

          szCurrentDrive = pcLastComponent;
          szDriveStrings[0] = *pcLastComponent;
        }
      }

      bOpenArchiveCdOk = 0;
    }

    return bOpenArchiveCdOk;
}
#endif

#if defined(_WIN32) || !D2_MAC_CARBON
static D2ArchiveStrc * __stdcall FindMpqFromDiskOrCd(char * pszMpqName, int * pnPriority, D2ArchiveStrc * pArchive, LPSTR szText) {
    uint32_t nFlags = 2;
    if (pArchive) { // on entry the slot is the "also search the CD" flag
      nFlags = 3;
    }

    Storm::Source::SSTR::SStrCopy(szText, pszMpqName, 0x7fffffff);
    int bOpenedFromCd = Storm::Source::SFile::SFileOpenArchive(szText, pnPriority, nFlags, &pArchive);
    if (bOpenedFromCd) {
      return pArchive;
    }

    DWORD nModuleFileNameLen = GetModuleFileNameA((HMODULE)0x0, szText, 0x104);
    if (!nModuleFileNameLen) {
      *szText = '\0';
    }

    char* pszLastBackslash = strrchr(szText, 0x5c);
    if (pszLastBackslash) {
      pszLastBackslash[1] = '\0';
    }

    Storm::Source::SSTR::SStrPack(szText, pszMpqName, 0x7fffffff);
    bOpenedFromCd = Storm::Source::SFile::SFileOpenArchive(szText, pnPriority, nFlags, &pArchive);
    if (bOpenedFromCd) {
      return pArchive;
    }

    {
      bOpenedFromCd = FindMPQOnCd(pszMpqName, pnPriority, &pArchive, szText);
      pArchive = bOpenedFromCd ? pArchive : nullptr;
    }
    return pArchive;
}
#endif

#if defined(_WIN32) || !D2_MAC_CARBON
// @sourcefile .\SRC\Archive.cpp
D2FogArchiveStrc * __fastcall ARCHIVE_LoadMPQ(char * szMpqFileName, int32_t nZero, ::fpRequiredUserAction nfpRequiredUserAction, int32_t nTimeTBC) {
    BOOL BVar1;
    D2FogArchiveStrc* pFogArchive = D2_NEW_AT(D2FogArchiveStrc, ".\\SRC\\Archive.cpp", 0x20a);
    pFogArchive->hArchive = 0;
    while (true) {
      D2ArchiveStrc* pArchive;
      pArchive = FindMpqFromDiskOrCd(szMpqFileName, (int*)(intptr_t)nTimeTBC, (D2ArchiveStrc*)(intptr_t)nZero, pFogArchive->szArchivePath);
      pFogArchive->hArchive = pArchive;
      if (pArchive) {
        return pFogArchive;
      }
      if (!nfpRequiredUserAction) {
        break;
      }

      BVar1 = (*nfpRequiredUserAction)();
      if (!BVar1) {
        break;
      }

      /* DWORD dwMilliseconds for Sleep */ Sleep(100);
      if (!pFogArchive->hArchive) {
        continue;
      }

      return pFogArchive;
    }

    D2_FREE_AT(pFogArchive, ".\\SRC\\Archive.cpp", 0x21a);
    return nullptr;
}
#endif

// Redivivus: -mod. The folder a mod's archives and loose files come from; not in 1.14d.
#define D2_MOD_ARCHIVE_MAX 64
#define D2_MOD_ARCHIVE_PRIORITY 9000 // above patch_d2.mpq's 5000, the highest stock archive

static char gszModDir[260] = "";
static D2FogArchiveStrc * gpModArchives[D2_MOD_ARCHIVE_MAX];
static int32_t gnModArchives = 0;

// Redivivus: -mod <folder>: the game folder's subfolder of that name, or a full path. The folder is kept
// without a trailing backslash. An empty name clears the mod. Returns 0, and no mod, when the folder is
// not there.
BOOL __fastcall ARCHIVE_SetModDir(const char * szMod) {
    char szDir[260];
    gszModDir[0] = '\0';
    Storm::Source::SFile::SFileSetModPath("");
    if (!szMod || !*szMod) {
      return 1;
    }

    if (*szMod == '\\' || *szMod == '/' || szMod[1] == ':') {
      Storm::Source::SSTR::SStrCopy(szDir, (char*)szMod, 0x104);
    } else {
      // Where the executable is, as FindMpqFromDiskOrCd looks for the stock archives.
      GetModuleFileNameA((HMODULE)0x0, szDir, 0x104);
      szDir[0x103] = '\0';
      char* pcLastComponent = strrchr(szDir, 0x5c);
      if (pcLastComponent) {
        pcLastComponent[1] = '\0';
      } else {
        szDir[0] = '\0';
      }
      Storm::Source::SSTR::SStrPack(szDir, (char*)szMod, 0x104);
    }

    for (char* pcChar = szDir; *pcChar; pcChar++) {
      if (*pcChar == '/') {
        *pcChar = '\\';
      }
    }
    uint32_t nLen = Storm::Source::SSTR::SStrLen(szDir);
    while (nLen > 1 && szDir[nLen - 1] == '\\') {
      szDir[--nLen] = '\0';
    }

    DWORD dwAttribs = GetFileAttributesA(szDir);
    if (dwAttribs == INVALID_FILE_ATTRIBUTES || !(dwAttribs & FILE_ATTRIBUTE_DIRECTORY)) {
      Fog::Src::LogManager::LOGFILE_WriteStringToFile("-mod: '%s' is not a folder; ignored", szDir);
      return 0;
    }

    Storm::Source::SSTR::SStrCopy(gszModDir, szDir, 0x104);
    Storm::Source::SFile::SFileSetModPath(gszModDir);
    Fog::Src::LogManager::LOGFILE_WriteStringToFile("-mod: %s", gszModDir);
    return 1;
}

// Redivivus: the last component of the -mod folder, which names the mod's save folder; "" without a mod.
const char * __fastcall ARCHIVE_GetModName() {
    const char* pcLastComponent = strrchr(gszModDir, 0x5c);
    return pcLastComponent ? pcLastComponent + 1 : gszModDir;
}

// Redivivus: opens the *.mpq files of the -mod folder in name order, each above the one before, and
// above every stock archive. Called after the stock archives are open. Does nothing without a mod.
void __fastcall ARCHIVE_LoadModArchives() {
    static char szNames[D2_MOD_ARCHIVE_MAX][260];
    char szPath[260];
    _WIN32_FIND_DATAA findData;
    int32_t nNames = 0;
    if (!gszModDir[0]) {
      return;
    }

    ARCHIVE_FreeModArchives();
    Storm::Source::SSTR::SStrPrintf(szPath, sizeof(szPath), "%s\\*.mpq", gszModDir);
    HANDLE hFindFile = FindFirstFileA(szPath, &findData);
    if (hFindFile != (HANDLE)-1) {
      do {
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || nNames >= D2_MOD_ARCHIVE_MAX) {
          continue;
        }

        // Insertion sort: the order must not depend on the file system's.
        int32_t nSlot = nNames;
        while (nSlot > 0 && Storm::Source::SSTR::SStrCmpI(szNames[nSlot - 1], findData.cFileName, 0x104) > 0) {
          Storm::Source::SSTR::SStrCopy(szNames[nSlot], szNames[nSlot - 1], 0x104);
          nSlot--;
        }
        Storm::Source::SSTR::SStrCopy(szNames[nSlot], findData.cFileName, 0x104);
        nNames++;
      } while (FindNextFileA(hFindFile, &findData));
      FindClose(hFindFile);
    }

    for (int32_t i = 0; i < nNames; i++) {
      Storm::Source::SSTR::SStrPrintf(szPath, sizeof(szPath), "%s\\%s", gszModDir, szNames[i]);
      D2FogArchiveStrc* pFogArchive = ARCHIVE_LoadMPQ(szPath, 0, nullptr, D2_MOD_ARCHIVE_PRIORITY + gnModArchives);
      Fog::Src::LogManager::LOGFILE_WriteStringToFile("-mod archive %s: %s", szPath, pFogArchive ? "open" : "failed to open");
      if (pFogArchive) {
        gpModArchives[gnModArchives++] = pFogArchive;
      }
    }
}

void __fastcall ARCHIVE_FreeModArchives() {
    while (gnModArchives > 0) {
      ARCHIVE_FreeMpqFile(gpModArchives[--gnModArchives]);
      gpModArchives[gnModArchives] = nullptr;
    }
}

// @sourcefile .\SRC\Archive.cpp
// 1.14d mac: 002b6e68
void __fastcall ARCHIVE_FreeMpqFile(D2FogArchiveStrc * pFogArchive) {
    if (pFogArchive->hArchive) {
      Storm::Source::SFile::SFileCloseArchive(pFogArchive->hArchive);
    }

    pFogArchive->hArchive = 0;
    D2_FREE_AT(pFogArchive, ".\\SRC\\Archive.cpp", 0x25c);
}

} // namespace Fog::Src::ArchiveFile
// The Mac-only walk over the mounted volumes that the archive code runs before it opens the game
// archives. The binary's file-map puts it in Bnclient/D2Hell/SRC/Archive.cpp, between
// D2FILE_AllocAndLoadD2File and ARCHIVE_LoadMPQ.
#if !defined(_WIN32) && D2_MAC_CARBON

#include <Carbon/Carbon.h>

// 1.14d mac: 00035351
bool STORM_IsCDVolume(short nVRefNum);
// 1.14d mac: 000346a3
short UnmountVolume(ConstStr255Param szVolumeName, short nVRefNum);

// 1.14d mac: 002b692a
// Walks the mounted volumes by index and unmounts each one the CD check accepts, stopping
// when an unmount fails or there are no more volumes. Always returns 1.
int ARCHIVE_UnmountCdVolumes(void) {
    HParamBlockRec tParam;
    Str255 szVolumeName;
    tParam.volumeParam.ioVolIndex = 1;
    tParam.volumeParam.ioVRefNum = 0;
    tParam.volumeParam.ioNamePtr = szVolumeName;
    short nVolIndex = PBHGetVInfoSync(&tParam);
    if (nVolIndex == 0) {
        nVolIndex = 2;
        do {
            if (STORM_IsCDVolume(tParam.volumeParam.ioVRefNum)) {
                if (UnmountVolume(0, tParam.volumeParam.ioVRefNum) != 0) {
                    break;
                }
            }
            tParam.volumeParam.ioVRefNum = 0;
            tParam.volumeParam.ioNamePtr = szVolumeName;
            tParam.volumeParam.ioVolIndex = nVolIndex;
            short nResult = PBHGetVInfoSync(&tParam);
            nVolIndex = nVolIndex + 1;
            if (nResult != 0) {
                break;
            }
        } while (true);
    }
    return 1;
}


#define D2HELL_MAC_ARCHIVE_FILE "/Users/bclemetson/dev/diablo2/Diablo2/Source/DiabloAll/../D2Hell/SRC/Archive.cpp"

// 1.14d mac: 002b69ff
// The Mac build opens the archive from the working directory, the executable's directory
// (twice, the second time with a forward-slash-stripped copy of the path) and then from every
// mounted volume the CD check accepts, where Windows walks the logical drives. The Mac
// allocations carry the Mac build's __FILE__ of SRC/Archive.cpp, which this unit cannot produce.
D2FogArchiveStrc* Fog::Src::ArchiveFile::ARCHIVE_LoadMPQ(char* szMpqFileName, int32_t nZero, ::fpRequiredUserAction nfpRequiredUserAction, int32_t nTimeTBC) {
    D2FogArchiveStrc* pFogArchive = D2_NEW_AT(D2FogArchiveStrc, D2HELL_MAC_ARCHIVE_FILE, 0x20a);
    pFogArchive->hArchive = 0;
    uint32_t nFlags = (nZero != 0) | 2;
    char* szPath = pFogArchive->szArchivePath;
    do {
        D2ArchiveStrc* pArchive;
        Storm::Source::SSTR::SStrCopy(szPath, szMpqFileName, 0x7fffffff);
        int bOpened = Storm::Source::SFile::SFileOpenArchive(szPath, (int*)(intptr_t)nTimeTBC, nFlags, &pArchive);
        if (!bOpened) {
            if (!GetModuleFileName(0, szPath, MAX_PATH)) {
                *szPath = '\0';
            }
            char* pszLastBackslash = strrchr(szPath, 0x5c);
            if (pszLastBackslash) {
                pszLastBackslash[1] = '\0';
            }
            Storm::Source::SSTR::SStrPack(szPath, szMpqFileName, 0x7fffffff);
            bOpened = Storm::Source::SFile::SFileOpenArchive(szPath, (int*)(intptr_t)nTimeTBC, nFlags, &pArchive);
            if (!bOpened) {
                GetModuleFileName(0, szPath, MAX_PATH);
                pFogArchive->szArchivePath[MAX_PATH - 1] = '\0';
                char* pszEnd = szPath;
                while (*pszEnd) {
                    if (!Storm::Source::SSTR::SStrChr(pszEnd + 1, '\\')) {
                        break;
                    }
                    pszEnd = Storm::Source::SSTR::SStrChr(pszEnd + 1, '\\');
                }
                *pszEnd = '\0';
                Storm::Source::SSTR::SStrPack(szPath, "\\", 0x7fffffff);
                Storm::Source::SSTR::SStrPack(szPath, szMpqFileName, 0x7fffffff);
                bool bNotFound = false;
                bOpened = Storm::Source::SFile::SFileOpenArchive(szPath, (int*)(intptr_t)nTimeTBC, 2, &pArchive);
                if (!bOpened) {
                    HParamBlockRec tParam;
                    Str255 szVolumeName;
                    tParam.volumeParam.ioVolIndex = 1;
                    tParam.volumeParam.ioVRefNum = 0;
                    tParam.volumeParam.ioNamePtr = szVolumeName;
                    short nResult = PBHGetVInfoSync(&tParam);
                    short nVolIndex = 2;
                    while (nResult == 0) {
                        if ((EqualString(szVolumeName, (ConstStr255Param)"\pDiablo II Play Disc", 0, 0) ||
                             EqualString(szVolumeName, (ConstStr255Param)"\pDiablo II Cinematics", 0, 0) ||
                             EqualString(szVolumeName, (ConstStr255Param)"\pLord of Destruction", 0, 0)) &&
                            STORM_IsCDVolume(tParam.volumeParam.ioVRefNum)) {
                            unsigned char szMpqName[256];
                            size_t nLen = strlen(szMpqFileName);
                            memcpy(szMpqName + 1, szMpqFileName, nLen + 1);
                            szMpqName[0] = (unsigned char)nLen;
                            PATH_MakeMacPathToken(szPath, szMpqName, tParam.volumeParam.ioVRefNum, 2, 0x3f3f3f3f, 0x3f3f3f3f);
                            if (Storm::Source::SFile::SFileOpenArchive(szPath, (int*)(intptr_t)nTimeTBC, 2, &pArchive)) {
                                goto opened;
                            }
                        }
                        tParam.volumeParam.ioVRefNum = 0;
                        tParam.volumeParam.ioNamePtr = szVolumeName;
                        tParam.volumeParam.ioVolIndex = nVolIndex;
                        nResult = PBHGetVInfoSync(&tParam);
                        nVolIndex = nVolIndex + 1;
                    }
                    bNotFound = true;
                }
opened:
                if (bNotFound) {
                    pArchive = 0;
                }
            }
        }
        pFogArchive->hArchive = pArchive;
        if (pArchive) {
            return pFogArchive;
        }
        if (!nfpRequiredUserAction || !(*nfpRequiredUserAction)()) {
            D2_FREE_AT(pFogArchive, D2HELL_MAC_ARCHIVE_FILE, 0x21a);
            return 0;
        }
        Sleep(100);
    } while (!pFogArchive->hArchive);
    return pFogArchive;
}

#endif
