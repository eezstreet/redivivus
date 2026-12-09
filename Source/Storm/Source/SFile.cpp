#include "Source/D2Sound/DSoundInterfaces.h"
#include "Source/Storm/Source/SFile.h"
#include "Source/D2Sound/Src/D2SoundSmp.h"
#include "Source/Storm/3rdparty/PKWARE/explode.h"
#include "Source/Storm/D2ArchiveStrc.h"
#include "Source/Storm/D2MPQFileStrc.h"
#include "Source/Storm/H/stpl.h"
#include "Source/Storm/Source/SComp.h"
#include "Source/Storm/Source/SErr.h"
#include "Source/Storm/Source/SMem.h"
#include "Source/Storm/Source/SSTR.h"
#include "Source/Storm/Source/SSignature.h"
#include "Source/Storm/Source/SSystem.h"
#include "Source/Storm/StormRoot.h"
#include "Source/Storm/Storm.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/D2MinMax.h"
#include "Source/Storm/Source/SFile.data.h"
#include "Source/Storm/Source/SList.inline.h"
static_assert(sizeof(void*) != 4 || sizeof(D2StormCryptApiStrc) == 0x24, "SMemAlloc(sizeof(D2StormCryptApiStrc)): the 32-bit layout must be the 0x24 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(D2MPQFileStrc) == 0x158, "SMemAlloc(sizeof(D2MPQFileStrc)): the 32-bit layout must be the 0x158 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(D2ArchiveStrc) == 0x25c, "SMemAlloc(sizeof(D2ArchiveStrc)): the 32-bit layout must be the 0x25c bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(D2StormAsyncOpStrc) == 0x44, "SMemAlloc(sizeof(D2StormAsyncOpStrc)): the 32-bit layout must be the 0x44 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(TDcmpStruct) == 0x3134, "SMemAlloc(sizeof(TDcmpStruct)): the 32-bit layout must be the 0x3134 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(StormEventRecStrc) == 0xc, "SMemAlloc(sizeof(StormEventRecStrc)): the 32-bit layout must be the 0xc bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(D2StormAudioStreamRec) == 0x50, "SMemAlloc(sizeof(D2StormAudioStreamRec)): the 32-bit layout must be the 0x50 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(D2MPQBlockEntryStrc) == 0x2c, "the in-memory block table entry: the 0x10-byte disk entry plus its (attributes)");
static_assert(sizeof(void*) != 4 || offsetof(D2MPQBlockEntryStrc, ftFileTime) == 0x10, "the disk part of a block table entry is 0x10 bytes");
static_assert(sizeof(void*) != 4 || sizeof(D2MPQHashEntryStrc) == 0x10, "hash table entries are 0x10 bytes");
static_assert(sizeof(void*) != 4 || sizeof(D2MPQHeaderStrc) == 0x20, "the MPQ header is 0x20 bytes");
static_assert(sizeof(void*) != 4 || offsetof(D2MPQFileStrc, szFilePath) == 0x10c, "D2MPQFileStrc layout");

#ifndef RECON_FPTD_pfnPkwareRead
#define RECON_FPTD_pfnPkwareRead
typedef uint32_t (*pfnPkwareRead)(void * pBuf, uint32_t * pnSize, void * pParam);
#endif
#ifndef RECON_FPTD_pfnPkwareWrite
#define RECON_FPTD_pfnPkwareWrite
typedef void (*pfnPkwareWrite)(void * pBuf, uint32_t * pnSize, void * pParam);
#endif
#ifndef RECON_FPTD_pfnSFileOpenCallback
#define RECON_FPTD_pfnSFileOpenCallback
typedef void (__stdcall *pfnSFileOpenCallback)(char * szFileName, void * pUserParam);
#endif
#ifndef RECON_FPTD_pfnSFileReadError
#define RECON_FPTD_pfnSFileReadError
typedef int (__stdcall *pfnSFileReadError)(void * pnBytesRead, uint32_t dwLastError, int32_t nRetryCount);
#endif
#ifndef RECON_FPTD_pfnCryptAcquireContextA
#define RECON_FPTD_pfnCryptAcquireContextA
typedef BOOL (__stdcall *pfnCryptAcquireContextA)(ULONG_PTR * phProv, LPCSTR szContainer, LPCSTR szProvider, uint32_t dwProvType, uint32_t dwFlags);
#endif
#ifndef RECON_FPTD_pfnCryptCreateHash
#define RECON_FPTD_pfnCryptCreateHash
typedef BOOL (__stdcall *pfnCryptCreateHash)(ULONG_PTR hProv, uint32_t nAlgId, ULONG_PTR hKey, uint32_t dwFlags, ULONG_PTR * phHash);
#endif
#ifndef RECON_FPTD_pfnCryptDestroyHash
#define RECON_FPTD_pfnCryptDestroyHash
typedef BOOL (__stdcall *pfnCryptDestroyHash)(ULONG_PTR hHash);
#endif
#ifndef RECON_FPTD_pfnCryptDestroyKey
#define RECON_FPTD_pfnCryptDestroyKey
typedef BOOL (__stdcall *pfnCryptDestroyKey)(ULONG_PTR hKey);
#endif
#ifndef RECON_FPTD_pfnCryptHashData
#define RECON_FPTD_pfnCryptHashData
typedef BOOL (__stdcall *pfnCryptHashData)(ULONG_PTR hHash, void * pbData, uint32_t dwDataLen, uint32_t dwFlags);
#endif
#ifndef RECON_FPTD_pfnCryptImportKey
#define RECON_FPTD_pfnCryptImportKey
typedef BOOL (__stdcall *pfnCryptImportKey)(ULONG_PTR hProv, void * pbData, uint32_t dwDataLen, ULONG_PTR hPubKey, uint32_t dwFlags, ULONG_PTR * phKey);
#endif
#ifndef RECON_FPTD_pfnCryptReleaseContext
#define RECON_FPTD_pfnCryptReleaseContext
typedef BOOL (__stdcall *pfnCryptReleaseContext)(ULONG_PTR hProv, uint32_t dwFlags);
#endif
#ifndef RECON_FPTD_pfnCryptSignHashA
#define RECON_FPTD_pfnCryptSignHashA
typedef BOOL (__stdcall *pfnCryptSignHashA)(ULONG_PTR hHash, uint32_t dwKeySpec, LPCSTR szDescription, uint32_t dwFlags, void * pbSignature, uint32_t * pdwSigLen);
#endif
#ifndef RECON_FPTD_pfnCryptVerifySignatureA
#define RECON_FPTD_pfnCryptVerifySignatureA
typedef BOOL (__stdcall *pfnCryptVerifySignatureA)(ULONG_PTR hHash, void * pbSignature, uint32_t dwSigLen, ULONG_PTR hPubKey, LPCSTR szDescription, uint32_t dwFlags);
#endif
#ifndef RECON_FPTD_pfnEHHandlerRoutine
#define RECON_FPTD_pfnEHHandlerRoutine
typedef _EXCEPTION_DISPOSITION (*pfnEHHandlerRoutine)(EHExceptionRecord * pExceptionRecord, EHRegistrationNode * pRegistrationNode, _CONTEXT * pContext, void * pDispatcherContext);
#endif

static IDirectSound * g_pDirectSound = 0; D2_STATIC_GUARD(g_pDirectSound, "g_pDirectSound");
static uint32_t gbAsyncIOWorkerShutdown = 0; D2_STATIC_GUARD(gbAsyncIOWorkerShutdown, "gbAsyncIOWorkerShutdown");
static char szSFileModPath[260] = {};  // Redivivus: -mod folder
static char szSFileBasePath[260] = {}; D2_STATIC_GUARD(szSFileBasePath, "szSFileBasePath");
static D2StormAsyncOpStrc * gpCurrentAsyncIORequest = 0; D2_STATIC_GUARD(gpCurrentAsyncIORequest, "gpCurrentAsyncIORequest");
static pfnSFileReadError pfnSFileReadErrorHandler = (pfnSFileReadError)0; D2_STATIC_GUARD(pfnSFileReadErrorHandler, "pfnSFileReadErrorHandler");
static HANDLE ghAsyncIOThread = 0; D2_STATIC_GUARD(ghAsyncIOThread, "ghAsyncIOThread");
static uint32_t gnSFileWaveStreamBufferSize = 0; D2_STATIC_GUARD(gnSFileWaveStreamBufferSize, "gnSFileWaveStreamBufferSize");
static void * gpSFileExplodeWorkBuffer = 0; D2_STATIC_GUARD(gpSFileExplodeWorkBuffer, "gpSFileExplodeWorkBuffer");
static uint32_t lpThreadId_00779040 = 0; D2_STATIC_GUARD(lpThreadId_00779040, "lpThreadId_00779040");
static uint32_t gbSFileAsyncIOShutdown = 0; D2_STATIC_GUARD(gbSFileAsyncIOShutdown, "gbSFileAsyncIOShutdown");
static uint32_t * g_pStormMpqCryptTable = 0; D2_STATIC_GUARD(g_pStormMpqCryptTable, "g_pStormMpqCryptTable");
static uint32_t gnSFileAsyncBudgetBytesPerSec = 0; D2_STATIC_GUARD(gnSFileAsyncBudgetBytesPerSec, "gnSFileAsyncBudgetBytesPerSec");
static void * ghAsyncIOCompletionPort = 0; D2_STATIC_GUARD(ghAsyncIOCompletionPort, "ghAsyncIOCompletionPort");
static HANDLE ghAsyncIOEvent = 0; D2_STATIC_GUARD(ghAsyncIOEvent, "ghAsyncIOEvent");
static uint32_t gnSFileDirectAccessFlags = 0; D2_STATIC_GUARD(gnSFileDirectAccessFlags, "gnSFileDirectAccessFlags");
uint16_t gnSFileSearchLocale = 0; D2_GLOBAL_GUARD(gnSFileSearchLocale, "gnSFileSearchLocale");
static uint8_t gnSFileSearchHashOffset = 0; D2_STATIC_GUARD(gnSFileSearchHashOffset, "gnSFileSearchHashOffset");
static pfnSFileOpenCallback fpSFileOpenCallback = (pfnSFileOpenCallback)0; D2_STATIC_GUARD(fpSFileOpenCallback, "fpSFileOpenCallback");
static void * gpSFileOpenCallbackParam = 0; D2_STATIC_GUARD(gpSFileOpenCallbackParam, "gpSFileOpenCallbackParam");
static _RTL_CRITICAL_SECTION lpCriticalSection_00779068 = {}; D2_STATIC_GUARD(lpCriticalSection_00779068, "lpCriticalSection_00779068");
static _RTL_CRITICAL_SECTION lpCriticalSection_00779080 = {}; D2_STATIC_GUARD(lpCriticalSection_00779080, "lpCriticalSection_00779080");
uint32_t gnSSystemOption3 = 0; D2_GLOBAL_GUARD(gnSSystemOption3, "gnSSystemOption3");
uint32_t gnSSystemOption1 = 0; D2_GLOBAL_GUARD(gnSSystemOption1, "gnSSystemOption1");
uint32_t gnSSystemWaveBufferSize = 0; D2_GLOBAL_GUARD(gnSSystemWaveBufferSize, "gnSSystemWaveBufferSize");
uint32_t gnSSystemAsyncReadSize = 0; D2_GLOBAL_GUARD(gnSSystemAsyncReadSize, "gnSSystemAsyncReadSize");
uint32_t gbCompressionDebugOutput = 0; D2_GLOBAL_GUARD(gbCompressionDebugOutput, "gbCompressionDebugOutput");

namespace Storm::Source::SFile {

// Reads data from an internal buffer with bounds checking. Calculates available bytes (param3[4] - param3[1]), clamps to requested size (*param2), memcpy's from buffer (param3[0] + param3[1]), and advances read position (param3[1] += size). Returns actual bytes read.
// @blizzard DecompressLzw_BufferRead (SFILE.CPP)
uint32_t SFILE_DecompressLzw_BufferRead(void * pDstBuf, uint32_t * pnBytesRequested, D2LzwBufferStateStrc * pReadState) {
    uint32_t nAvail = pReadState->nSrcSize - pReadState->nSrcPos;
    uint32_t nReadLen = *pnBytesRequested < nAvail ? *pnBytesRequested : nAvail;
    SMem::SMemCopy(pDstBuf, pReadState->pSrc + pReadState->nSrcPos, nReadLen);
    pReadState->nSrcPos += nReadLen;
    return nReadLen;
}

// Writes data to an internal buffer by memcpy'ing *param2 bytes from param1 to the buffer's current write position (param3+8)[param3+0xc], then advances write position by *param2 bytes. No bounds checking performed.
// @blizzard DecompressLzw_BufferWrite (SFILE.CPP)
void SFILE_DecompressLzw_BufferWrite(void * pSrc, uint32_t * pnBytes, D2LzwBufferStateStrc * pBufState) {
    SMem::SMemCopy(pBufState->pDst + pBufState->nDstPos, pSrc, *pnBytes);
    pBufState->nDstPos += *pnBytes;
}

// @sourcefile .\SOURCE\SFILE.CPP
// @oracle-checked NOT a contradiction, and no rename. The previous pass flagged this as the clearest
// unexamined case of an SFile function making a claim the 337-name Storm export list does not contain.
// Checked: it is an INTERNAL helper, not an export. Body is a lock-protected wrapper that lazily
// allocates a 0x3134-byte PKWARE work buffer (SMemAlloc from this file, .\\SOURCE\\SFILE.CPP:0x2c9) and
// calls PKWARE_explode (006b01b0) with SFILE_ReadFromBuffer / SFILE_WriteToBuffer as the stream
// callbacks. The name is descriptively correct and the @sourcefile stamp already places it in SFILE.CPP,
// so SFile owning its own explode wrapper alongside SComp's is the real structure, not an error.
// @blizzard DecompressLzw (SFILE.CPP)
int32_t __stdcall SFILE_DecompressLzw(uint8_t * pDstData, uint8_t * pSrcData, int32_t nSrcSize) {
    D2LzwBufferStateStrc sBufState;
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779080);
    if (!gpSFileExplodeWorkBuffer) {
      gpSFileExplodeWorkBuffer = SMem::SMemAlloc(sizeof(TDcmpStruct), ".\\SOURCE\\SFILE.CPP", 0x2c9, 0);
    }

    sBufState.pSrc = pSrcData;
    sBufState.pDst = pDstData;
    sBufState.nSrcPos = 0;
    sBufState.nDstPos = 0;
    sBufState.nSrcSize = nSrcSize;
    _3rdparty::PKWARE::explode::explode((pfnPkwareRead)SFILE_DecompressLzw_BufferRead, (pfnPkwareWrite)SFILE_DecompressLzw_BufferWrite, (TDcmpStruct*)gpSFileExplodeWorkBuffer, &sBufState);
    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779080);
    return 1;
}

// @blizzard Decrypt (SFILE.CPP)
// 1.14d mac: 00014d7d
static void SFILE_Decrypt(uint32_t * pData, uint32_t nByteLen, uint32_t nSeed) {
    uint32_t nKey = 0xeeeeeeee;
    uint32_t nCount = nByteLen >> 2;
    while (nCount--) {
      nKey += g_pStormMpqCryptTable[0x400 + (nSeed & 0xff)];
      nKey += (*pData++ ^= nKey + nSeed) + (nKey << 5) + 3;
      nSeed = (nSeed >> 0xb) | ((nSeed << 0x15) ^ 0xffe00000) + 0x11111111;
    }
}

// @blizzard Hash (SFILE.CPP)
static uint32_t __stdcall SFILE_Hash(int32_t nHashKind, char * szText) {
    uint32_t nHash = 0x7fed7fed;
    int nSeed = -0x11111112;
    while (szText && *szText != '\0') {
      uint32_t nUpper = toupper(*szText++);
      nHash = nHash + nSeed ^ g_pStormMpqCryptTable[nHashKind * 0x100 + (uint32_t)(uint8_t)nUpper];
      nSeed = nSeed * 0x21 + (uint32_t)(uint8_t)nUpper + 3 + nHash;
    }

    return nHash;
}

// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard InitializeHashSource (SFILE.CPP)
static void SFILE_InitializeHashSource(uint32_t nSeed) {
    if (!g_pStormMpqCryptTable) {
      g_pStormMpqCryptTable = (uint32_t*)SMem::SMemAlloc(0x500 * sizeof(uint32_t), ".\\SOURCE\\SFILE.CPP", 0x340, 0);
    }

    uint32_t* pCryptTable = g_pStormMpqCryptTable;
    for (uint32_t i = 0; i < 0x100; i++) {
      {
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nHi = nSeed & 0xffff;
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nValue = nHi << 0x10;
        nValue |= nSeed & 0xffff;
        uint32_t* pCryptEntry = &pCryptTable[i];
        *pCryptEntry = nValue;
      }
      {
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nHi = nSeed & 0xffff;
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nValue = nHi << 0x10;
        nValue |= nSeed & 0xffff;
        uint32_t* pCryptEntry = &pCryptTable[i + 0x100];
        *pCryptEntry = nValue;
      }
      {
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nHi = nSeed & 0xffff;
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nValue = nHi << 0x10;
        nValue |= nSeed & 0xffff;
        uint32_t* pCryptEntry = &pCryptTable[i + 0x200];
        *pCryptEntry = nValue;
      }
      {
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nHi = nSeed & 0xffff;
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nValue = nHi << 0x10;
        nValue |= nSeed & 0xffff;
        uint32_t* pCryptEntry = &pCryptTable[i + 0x300];
        *pCryptEntry = nValue;
      }
      {
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nHi = nSeed & 0xffff;
        nSeed = (nSeed * 0x7d + 3) % 0x2aaaab;
        uint32_t nValue = nHi << 0x10;
        nValue |= nSeed & 0xffff;
        uint32_t* pCryptEntry = &pCryptTable[i + 0x400];
        *pCryptEntry = nValue;
      }
    }
}

// @blizzard ReadFileChecked (SFILE.CPP)
// 1.14d mac: 00014c64
static int __stdcall SFILE_ReadFileChecked(int32_t nFileOffset, int32_t * pnFilePos, HANDLE hFile, void * pOutputBuf, uint32_t nBytesToRead, LPDWORD pdwBytesRead, char * pszFileName) {
    int nRetryCount = 0;
    while (true) {
      if (nFileOffset != -1) {
        SetFilePointer(hFile, nFileOffset, nullptr, 0);
      }

      BOOL bReadSuccess = ReadFile(hFile, pOutputBuf, nBytesToRead, pdwBytesRead, nullptr);
      *pnFilePos = *pdwBytesRead + nFileOffset;
      if (bReadSuccess) {
        if (*pdwBytesRead == nBytesToRead) {
          return 1;
        }

        SErr::SErrSetLastError(0x26);
        return 0;
      }

      DWORD dwLastError = GetLastError();
      switch (gnSFileReadErrorMode) {
        case 0:
          return 0;
        case 1:
          if (!pfnSFileReadErrorHandler) {
            return 0;
          }
          if (!(*pfnSFileReadErrorHandler)(pszFileName, dwLastError, nRetryCount++)) {
            return 0;
          }
          break;
        case 2:
          SErr::SErrDisplayError(dwLastError, pszFileName, -4, nullptr, 0, 1);
          break;
      }
    }
}

// 1.14d mac: 00014ffd
static int __stdcall SFILE_SyncReadFile(void * pOutputBuf, uint32_t nBytesToRead, uint32_t * pnBytesRead, int32_t nFileOffset, D2MPQFileStrc * pFileHandle) {
    DWORD nBytesRead = 0;
    SFILE_ReadFileChecked(nFileOffset, (int32_t*)&pOutputBuf, pFileHandle->hFile, pOutputBuf, nBytesToRead, &nBytesRead, pFileHandle->szFileName);
    if (pnBytesRead) {
      *pnBytesRead = nBytesRead;
    }

    return (uint32_t)(nBytesRead == nBytesToRead);
}

static D2MPQBlockEntryStrc * SFILE_GetBlockTableEntry(D2ArchiveStrc * pArchive, int32_t nHashIndex) {
    return pArchive->pBlockTable + pArchive->pHashTable[nHashIndex].dwBlockIndex;
}

// @blizzard SearchHashTable (SFILE.CPP)
static uint32_t __stdcall SFILE_SearchHashTable(D2ArchiveStrc * pArchive, int16_t nLocale, char cPlatform, char * szFileName) {
    const uint32_t nHashIndex = SFILE_Hash(0, szFileName);
    const uint32_t nHashA = SFILE_Hash(1, szFileName);
    const uint32_t nHashB = SFILE_Hash(2, szFileName);
    const uint32_t nTableSize = pArchive->pMpqHeader->dwHashTableSize;
    uint32_t nSlot = (nTableSize - 1) & nHashIndex;
    const uint32_t nStartSlot = nSlot;
    uint32_t nBestSlot = -1;
    while (pArchive->pHashTable[nSlot].dwBlockIndex != -1) {
      D2MPQHashEntryStrc* pHashSlot = &pArchive->pHashTable[nSlot];
      if (pHashSlot->dwHashA == nHashA && pHashSlot->dwHashB == nHashB && pHashSlot->dwBlockIndex != -2) {
        if (pHashSlot->wLocale == (uint16_t)nLocale && (char)pHashSlot->wPlatform == cPlatform) {
          return nSlot;
        }
        if ((!pHashSlot->wLocale || pHashSlot->wLocale == (uint16_t)nLocale) && (!(char)pHashSlot->wPlatform || (char)pHashSlot->wPlatform == cPlatform)) {
          nBestSlot = nSlot;
        }
      }

      nSlot = (nSlot + 1) & (nTableSize - 1);
      if (nSlot == nStartSlot) {
        break;
      }
    }

    return nBestSlot;
}

void __thiscall SFILE_ShiftSectorTable(D2MPQBlockEntryStrc * pSectorTable, uint32_t nSectorCount) {
    int nSectorsLeft;
    uint8_t* pSrc = pSectorTable->abMD5 + ((int)(nSectorCount << 4) - 0x2c);
    D2MPQBlockEntryStrc* pDst = pSectorTable + (nSectorCount - 1);
    if (nSectorCount > 1) {
      uint8_t* pDstExtra;
      pDstExtra = pDst->abMD5 + 8;
      nSectorsLeft = nSectorCount - 1;
      do {
        memmove(pDst, pSrc, offsetof(D2MPQBlockEntryStrc, ftFileTime));
        pSrc -= offsetof(D2MPQBlockEntryStrc, ftFileTime);
        ((D2MPQBlockEntryStrc*)(pDstExtra - offsetof(D2MPQBlockEntryStrc, abMD5[8])))->ftFileTime.dwHighDateTime = 0;
        ((D2MPQBlockEntryStrc*)(pDstExtra - offsetof(D2MPQBlockEntryStrc, abMD5[8])))->ftFileTime.dwLowDateTime = 0;
        ((D2MPQBlockEntryStrc*)(pDstExtra - offsetof(D2MPQBlockEntryStrc, abMD5[8])))->dwCRC32 = 0;
        // abMD5 cleared as four dword stores
        ((uint32_t*)pDstExtra)[-2] = 0;
        ((uint32_t*)pDstExtra)[-1] = 0;
        ((uint32_t*)pDstExtra)[0] = 0;
        ((uint32_t*)pDstExtra)[1] = 0;
        pDst--;
        pDstExtra -= sizeof(D2MPQBlockEntryStrc);
        nSectorsLeft--;
      } while (nSectorsLeft);
    }
    if (!nSectorCount) {
      return;
    }

    pDst->ftFileTime.dwHighDateTime = 0;
    pDst->ftFileTime.dwLowDateTime = 0;
    pDst->dwCRC32 = 0;
    memset(pDst->abMD5, 0, sizeof(pDst->abMD5));
}

// Takes one reference on an MPQ file record (EAX); nothing in 1.14d calls it.
static void SFILE_AddRefFileRecord(D2MPQFileStrc * pFile) {
    if (pFile) {
      pFile->nRefCount++;
    }
}

// Takes one reference on an audio-stream record (EAX); nothing in 1.14d calls it.
static void SFILE_AddRefAudioStream(D2StormAudioStreamRec * pAudioStream) {
    if (pAudioStream) {
      pAudioStream->nRefCount++;
    }
}

static int32_t SFILE_GetStreamPosition(D2StormAudioStreamRec * pStream) {
    // Frame slots -12..-4 are ONE object: &nPosHigh is passed out and the callee reaches the rest by byte offset.
    // Separate locals let the compiler reorder them, so the run is one struct.
    struct __frame0_t {
      uint32_t nPosHigh;
      DWORD nPosition;
    };
    static_assert(sizeof(void*) != 4 || sizeof(__frame0_t) == 8, "frame group __frame0_t must reproduce the Ghidra frame layout");
    __frame0_t __frame0;
    __frame0.nPosition = 0;
    __frame0.nPosHigh = 0;
    HRESULT nBufOffset = pStream->pStream->GetCurrentPosition(&__frame0.nPosition, (DWORD*)&__frame0.nPosHigh);
    if (nBufOffset < 0) {
      return -1;
    }

    int nPendingBytes = pStream->nBytePos % pStream->nBufferSize - __frame0.nPosition;
    if (nPendingBytes <= 0) {
      nPendingBytes += pStream->nBufferSize;
    }

    uint32_t nValidBytes = pStream->nBytePos - nPendingBytes;
    if (nValidBytes >= pStream->nDataChunkSize) {
      nValidBytes = pStream->nDataChunkSize;
    }

    pStream->nCurrentPos = nValidBytes;
    return __frame0.nPosition;
}

static void SFILE_HandleAsyncReadError(D2StormAsyncOpStrc * pAsyncOp) {
    uint32_t nCopyBytes;
    uint32_t nBytesRead;
    D2StormAudioStreamRec* pParentStream;
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779068);
    void** ppLockedBuffer = &pAsyncOp->pChunkWritePtr;
    HRESULT nResult = pAsyncOp->pStream->Lock(pAsyncOp->nStreamPos, gnSFileWaveStreamBufferSize, ppLockedBuffer, (DWORD*)&nBytesRead, nullptr, nullptr, 0);
    if (nResult >= 0 && nBytesRead == gnSFileWaveStreamBufferSize) {
      IDirectSoundBuffer* This;
      nCopyBytes = nBytesRead;
      if (pAsyncOp->nChunkBytesRead < nBytesRead) {
        nCopyBytes = pAsyncOp->nChunkBytesRead;
      }

      SMem::SMemCopy(*ppLockedBuffer, ghAsyncIOCompletionPort, nCopyBytes);
      if (nCopyBytes < nBytesRead) {
        SMem::SMemFill((void*)((char*)*ppLockedBuffer + nCopyBytes), nBytesRead - nCopyBytes, pAsyncOp->pParentStream->bIs16Bit);
      }

      pAsyncOp->pStream->Unlock(*ppLockedBuffer, nBytesRead, nullptr, 0);
      pAsyncOp->pParentStream->nBytePos = nBytesRead - pAsyncOp->pParentStream->nDataChunkOffset + pAsyncOp->nFilePos;
      pParentStream = pAsyncOp->pParentStream;
      if (pParentStream->nBytePos > pParentStream->nDataChunkSize) {
        pParentStream->nBytesPastEnd = pParentStream->nBytePos - pParentStream->nDataChunkSize;
      }

      pParentStream = pAsyncOp->pParentStream;
      if (pParentStream->nStreamType == 1) {
        nCopyBytes = 0x10000;
        if (pParentStream->nDataChunkSize <= 0x10000) {
          nCopyBytes = pParentStream->nDataChunkSize;
        }
        if (nCopyBytes >= pParentStream->nBufferSize) {
          nCopyBytes = pParentStream->nBufferSize;
        }
        if (pAsyncOp->nBytesToRead - pParentStream->nDataChunkOffset + pAsyncOp->nFilePos >= nCopyBytes) {
          This = pAsyncOp->pParentStream->pStream;
          This->Play(0, 0, 1);
          pAsyncOp->pParentStream->nStreamType = 2;
        }
      }
    }

    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
}

// @blizzard BuildDefaultBasePath (SFILE.CPP)
// 1.14d mac: 00013a6f
void __stdcall SFILE_BuildDefaultBasePath() {
    DWORD nSize = 0x104;
    char* pLastSlash = szSFileBasePath;
    /* HMODULE hModule for GetModuleFileNameA */ GetModuleFileNameA(GetModuleHandleA((LPCSTR)0x0), pLastSlash, nSize);
    pLastSlash = SSTR::SStrChrR(szSFileBasePath, '\\');
    if (pLastSlash) {
      *pLastSlash = '\0';
    }

    SSTR::SStrPack(szSFileBasePath, "\\", 0x104);
}

// @blizzard CheckArchiveHandle (SFILE.CPP)
static int __stdcall SFILE_CheckArchiveHandle(D2ArchiveStrc * pArchive, D2ArchiveStrc * * ppArchive) {
    *ppArchive = pArchive;
    return 1;
}

static uint32_t SFILE_CheckFileExists(LPCSTR szText) {
    DWORD dwFileAttributes = (DWORD)GetFileAttributesA(szText) >> 4;
    return ~dwFileAttributes & 1;
}

// @blizzard CheckFileHandle (SFILE.CPP)
static int __stdcall SFILE_CheckFileHandle(D2MPQFileStrc * pMPQFile, D2MPQFileStrc * * ppMPQFile) {
    *ppMPQFile = pMPQFile;
    return 1;
}

// @blizzard CheckForCdRom (SFILE.CPP)
BOOL __stdcall SFILE_CheckForCdRom(char * szText) {
    LPDWORD dwSectorsPerCluster;
    DWORD dwTotalClusters;
    DWORD dwFreeClusters;
    DWORD dwBytesPerSector;
    char szRootPath[4];
    char szFsName[260];
    uint16_t nFoldedChecksum;
    SSTR::SStrCopy(szRootPath, szText, 4);
    UINT nDriveType = GetDriveTypeA(szRootPath);
    DWORD dwFsFlags = 0;
    SMem::SMemZero(szFsName, sizeof(szFsName));
    BOOL bApiOk = GetVolumeInformationA(szRootPath, (LPSTR)0x0, 0, (LPDWORD)0x0, (LPDWORD)0x0, &dwFsFlags, szFsName, sizeof(szFsName));
    if (!bApiOk) {
      return 0;
    }

    uint32_t nChecksum;
    /* LPDWORD lpTotalNumberOfClusters for GetDiskFreeSpaceA */ /* LPDWORD lpNumberOfFreeClusters for GetDiskFreeSpaceA */ /* LPDWORD lpBytesPerSector for GetDiskFreeSpaceA */ /* LPDWORD lpSectorsPerCluster for GetDiskFreeSpaceA */ /* LPCSTR lpRootPathName for GetDiskFreeSpaceA */ dwSectorsPerCluster = (LPDWORD)0x0;
    dwBytesPerSector = 0;
    dwFreeClusters = 0;
    dwTotalClusters = 0;
    bApiOk = GetDiskFreeSpaceA(szRootPath, (LPDWORD)&dwSectorsPerCluster, &dwBytesPerSector, &dwFreeClusters, &dwTotalClusters);
    if (!bApiOk) {
      return 0;
    }

    {
      nChecksum = dwFsFlags & 4 ^ *(uint32_t*)(char*)&szFsName ^ dwFreeClusters ^ dwBytesPerSector ^ nDriveType;
      nFoldedChecksum = (uint16_t)(nChecksum >> 0x10) ^ (uint16_t)nChecksum;
      if (nFoldedChecksum == 0x1f00 || nFoldedChecksum == 0x805) {
        return 1;
      }
    }
    return 0;
}

// @blizzard ConvertRelativePathName (SFILE.CPP)
static void __stdcall SFILE_ConvertRelativePathName(int32_t bStripDir, char * szFileName, char * szOutPath) {
    char* pLastSlash;
    char szTmpPath[260];
    if (szSFileBasePath[0] == '\0') {
      SFILE_BuildDefaultBasePath();
    }
    if (bStripDir) {
      pLastSlash = SSTR::SStrChrR(szFileName, '\\');
      if (pLastSlash) {
        szFileName = pLastSlash + 1;
      }
    }

    /* LPCSTR param_2 for wsprintfA */ /* LPSTR param_1 for wsprintfA */ wsprintfA(szTmpPath, "%s%s", szSFileBasePath, szFileName);
    _fullpath(szOutPath, szTmpPath, 0x104);
}

// Redivivus: the -mod folder's loose copy of szFileName, if it has one. Looked up the way the base path is:
// flag 2 by the bare file name, flag 1 by the name as given.
static uint32_t __stdcall SFILE_CheckModFileExistsOnDisk(uint32_t dwSearchFlags, char * szFileName, char * szOutPath) {
    uint32_t dwFileAttributes = 0;
    char szTmpPath[260];
    if (szSFileModPath[0] && (dwSearchFlags & 3) && *szFileName != '\\' && !strstr(szFileName, ":\\") && !strstr(szFileName, "\\\\")) {
      if (dwSearchFlags & 2) {
        char* pLastSlash = SSTR::SStrChrR(szFileName, '\\');
        wsprintfA(szTmpPath, "%s%s", szSFileModPath, pLastSlash ? pLastSlash + 1 : szFileName);
        _fullpath(szOutPath, szTmpPath, 0x104);
        dwFileAttributes = SFILE_CheckFileExists(szOutPath);
        if (dwFileAttributes) {
          return dwFileAttributes;
        }
      }
      if (dwSearchFlags & 1) {
        wsprintfA(szTmpPath, "%s%s", szSFileModPath, szFileName);
        _fullpath(szOutPath, szTmpPath, 0x104);
        return SFILE_CheckFileExists(szOutPath);
      }
    }
    return dwFileAttributes;
}

static uint32_t __stdcall SFILE_CheckFileExistsOnDisk(uint32_t dwSearchFlags, char * szFileName, char * szOutPath) {
    uint32_t dwFileAttributes = 0;
    if (dwSearchFlags & 3) {
      dwFileAttributes = SFILE_CheckModFileExistsOnDisk(dwSearchFlags, szFileName, szOutPath);
      if (dwFileAttributes) {
        return dwFileAttributes;
      }
      if (dwSearchFlags & 2) {
        SFILE_ConvertRelativePathName(1, szFileName, szOutPath);
        dwFileAttributes = SFILE_CheckFileExists(szOutPath);
        if (dwFileAttributes) {
          return dwFileAttributes;
        }
      }
      if (dwSearchFlags & 1) {
        if (*szFileName != '\\' && !strstr(szFileName, ":\\") && !strstr(szFileName, "\\\\")) {
          SFILE_ConvertRelativePathName(0, szFileName, szOutPath);
          return SFILE_CheckFileExists(szOutPath);
        }
        SSTR::SStrCopy(szOutPath, szFileName, MAX_PATH);
        return SFILE_CheckFileExists(szOutPath);
      }
    }
    return dwFileAttributes;
}

void __stdcall SFILE_Initialize() {
    if (g_pStormMpqCryptTable) {
      return;
    }

    SFILE_InitializeHashSource(0x100001);
}

// @sourcefile .\SOURCE\SFILE.CPP
// Verifies an archive's RSA signature (default key gaSFileSignatureRsaModulus/0x100, gaSFileSignatureRsaExponent/4 when both key pointers are null). Writes 1 or 5 to *pdwAuthResult (5 = verified) and returns result==5. The pArchive, nModulusLen and nExponentLen slots are reused for the verify context, the saved file position and the read count.
// Provenance: 1.14d asm 00415bb0..00415d40.
// Strong-signature worker of SFileAuthenticateArchive.
// Name from the PowerPC 1.13c Storm traceback table (exported SFileAuthenticateArchiveEx @1001e440).
// 1.14d mac: 0001204e
uint32_t __stdcall SFileAuthenticateArchiveEx(D2ArchiveStrc * pArchive, uint32_t * pdwAuthResult, void * pModulusBytes, uint32_t nModulusLen, void * pExponentBytes, uint32_t nExponentLen) {
    // Static local variables (originally global data)
    static uint8_t gaSFileSignatureRsaModulus[256] = {
    0x77,
    0x64,
    0xf8,
    0x57,
    0x1d,
    0xfb,
    0xb0,
    0x9,
    0xc4,
    0xe6,
    0x28,
    0x91,
    0x34,
    0xe3,
    0x55,
    0x61,
    0x15,
    0x8a,
    0xe9,
    0x7,
    0xfc,
    0xaa,
    0x60,
    0xb3,
    0x82,
    0xb7,
    0xe2,
    0xa4,
    0x40,
    0x15,
    0x1,
    0x3f,
    0xc2,
    0x36,
    0xa8,
    0x9d,
    0x95,
    0xd0,
    0x54,
    0x69,
    0xaa,
    0xf5,
    0xed,
    0x5c,
    0x7f,
    0x21,
    0xc5,
    0x55,
    0x95,
    0x56,
    0x5b,
    0x2f,
    0xc6,
    0xdd,
    0x2c,
    0xbd,
    0x74,
    0xa3,
    0x5a,
    0xd,
    0x70,
    0x98,
    0x9a,
    0x1,
    0x36,
    0x51,
    0x78,
    0x71,
    0x9b,
    0x8e,
    0xcb,
    0xb8,
    0x84,
    0x67,
    0x30,
    0xf4,
    0x43,
    0xb3,
    0xa3,
    0x50,
    0xa3,
    0xba,
    0xa4,
    0xf7,
    0xb1,
    0x94,
    0xe5,
    0x5b,
    0x95,
    0x8b,
    0x1a,
    0xe4,
    0x4,
    0x1d,
    0xfb,
    0xcf,
    0xe,
    0xe6,
    0x97,
    0x4c,
    0xdc,
    0xe4,
    0x28,
    0x7f,
    0xb8,
    0x58,
    0x4a,
    0x45,
    0x1b,
    0xc8,
    0x8c,
    0xd0,
    0xfd,
    0x2e,
    0x77,
    0xc4,
    0x30,
    0xd8,
    0x3d,
    0xd2,
    0xd5,
    0xfa,
    0xba,
    0x9d,
    0x1e,
    0x2,
    0xf6,
    0x7b,
    0xbe,
    0x8,
    0x95,
    0xcb,
    0xb0,
    0x53,
    0x3e,
    0x1c,
    0x41,
    0x45,
    0xfc,
    0x27,
    0x6f,
    0x63,
    0x6a,
    0x73,
    0x91,
    0xa9,
    0x42,
    0x0,
    0x12,
    0x93,
    0xf8,
    0x5b,
    0x83,
    0xed,
    0x52,
    0x77,
    0x4e,
    0x38,
    0x8,
    0x16,
    0x23,
    0x10,
    0x85,
    0x4c,
    0xb,
    0xa9,
    0x8c,
    0x9c,
    0x40,
    0x4c,
    0xaf,
    0x6e,
    0xa7,
    0x89,
    0x2,
    0xc5,
    0x6,
    0x96,
    0x99,
    0x41,
    0xd4,
    0x31,
    0x3,
    0x4a,
    0xa9,
    0x2b,
    0x17,
    0x52,
    0xdd,
    0x5c,
    0x4e,
    0x5f,
    0x16,
    0xc3,
    0x81,
    0xf,
    0x2e,
    0xe2,
    0x17,
    0x45,
    0x2b,
    0x7b,
    0x65,
    0x7a,
    0xa3,
    0x18,
    0x87,
    0xc2,
    0xb2,
    0xf5,
    0xcd,
    0x9c,
    0xba,
    0xcb,
    0xde,
    0x7,
    0x6f,
    0x7c,
    0x8b,
    0x3,
    0x68,
    0xe6,
    0x3c,
    0x5a,
    0x2c,
    0xae,
    0xdc,
    0xc3,
    0xc8,
    0x38,
    0x35,
    0x82,
    0xda,
    0x4d,
    0x4,
    0xce,
    0x9c,
    0x68,
    0x47,
    0x7d,
    0xb4,
    0x1d,
    0x98,
    0x42,
    0x8c,
    0xf8,
    0x27,
    0x7e,
    0xc8,
    0x87,
    0xf6,
    0x24,
    0xce,
    0x7e,
    0x6,
    0xb1
}; D2_STATIC_GUARD(gaSFileSignatureRsaModulus, "Storm::Source::SFile::SFileAuthenticateArchiveEx::gaSFileSignatureRsaModulus");
    static uint8_t gaSFileSignatureRsaExponent[4] = { 0x1, 0x0, 0x1, 0x0 }; D2_STATIC_GUARD(gaSFileSignatureRsaExponent, "Storm::Source::SFile::SFileAuthenticateArchiveEx::gaSFileSignatureRsaExponent");

    uint32_t iVar3;
    BOOL bReadOk;
    uint32_t nChunkSize;
    uint32_t nRemaining;
    D2ArchiveStrc* pArchiveOut;
    if (!pModulusBytes && !pExponentBytes) {
      pModulusBytes = gaSFileSignatureRsaModulus;
      nModulusLen = 0x100;
      pExponentBytes = gaSFileSignatureRsaExponent;
      nExponentLen = 4;
    }
    uint32_t nAuthResultDiscarded;
    if (!pdwAuthResult) {
      pdwAuthResult = &nAuthResultDiscarded;
    }

    *pdwAuthResult = 0;
    int nCallResult;
    nCallResult = SFILE_CheckArchiveHandle(pArchive, &pArchiveOut);
    if (!nCallResult) {
      return 0;
    }

    D2SsigContextStrc* pSsigContext;
    pSsigContext = 0;
    SSignature::SSignatureVerifyStream_Begin(&pSsigContext, nModulusLen, nExponentLen);
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779068);
    uint8_t* pReadBuffer;
    pReadBuffer = (uint8_t*)SMem::SMemAlloc(0x10000, ".\\SOURCE\\SFILE.CPP", 0xb33, 0);
    D2ArchiveStrc* pDVar1;
    pDVar1 = pArchiveOut;
    /* DWORD dwMoveMethod for SetFilePointer */ /* PLONG lpDistanceToMoveHigh for SetFilePointer */ /* LONG lDistanceToMove for SetFilePointer */ /* HANDLE hFile for SetFilePointer */ nModulusLen = SetFilePointer(pArchiveOut->hFile, 0, (PLONG)0x0, 1);
    /* DWORD dwMoveMethod for SetFilePointer */ /* PLONG lpDistanceToMoveHigh for SetFilePointer */ /* LONG lDistanceToMove for SetFilePointer */ /* HANDLE hFile for SetFilePointer */ if (nModulusLen != -1) {
      DWORD dwSeekResult;
      dwSeekResult = SetFilePointer(pDVar1->hFile, pDVar1->nArchiveOffset, (PLONG)0x0, 0);
      if (dwSeekResult != -1) {
        nRemaining = SSignature::SSignatureVerifyStream_GetSignatureLength(pSsigContext) + pDVar1->pMpqHeader->dwArchiveSize;
        while (nRemaining) {
          nChunkSize = nRemaining > 0x10000 ? 0x10000 : nRemaining;

          /* LPOVERLAPPED lpOverlapped for ReadFile */ /* LPDWORD lpNumberOfBytesRead for ReadFile */ /* DWORD nNumberOfBytesToRead for ReadFile */ nExponentLen = 0;
          /* LPVOID lpBuffer for ReadFile */ /* HANDLE hFile for ReadFile */ nRemaining -= nChunkSize;
          bReadOk = ReadFile(pArchiveOut->hFile, pReadBuffer, nChunkSize, (LPDWORD)&nExponentLen, (LPOVERLAPPED)0x0);
          if (!bReadOk || nExponentLen != nChunkSize) {
            goto cleanup;
          }

          SSignature::SSignatureVerifyStream_ProvideData(pSsigContext, pReadBuffer, nChunkSize);
          pDVar1 = pArchiveOut;
        }

        /* DWORD dwMoveMethod for SetFilePointer */ /* PLONG lpDistanceToMoveHigh for SetFilePointer */ /* LONG lDistanceToMove for SetFilePointer */ /* HANDLE hFile for SetFilePointer */ SetFilePointer(pDVar1->hFile, nModulusLen, (PLONG)0x0, 0);
      }
    }

    cleanup:
    SMem::SMemFree(pReadBuffer, ".\\SOURCE\\SFILE.CPP", 0xb59, 0);
    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
    nCallResult = SSignature::SSignatureVerifyStream_Finish(pSsigContext, pModulusBytes, pExponentBytes);
    iVar3 = 1 + (nCallResult ? 4 : 0);
    *pdwAuthResult = iVar3;
    return (uint32_t)(iVar3 == 5);
}

// Installs the process-wide IDirectSound device used by the Storm DDA (Direct Digital Audio) streaming service: rejects NULL with SetLastError(0x57) and otherwise stores it in g_pDirectSound. Counterpart of SFileDdaDestroy, which clears the same global.
BOOL __stdcall SFileDdaInitialize(IDirectSound * lpDS) {
    D2_CHECKS_BEGIN;
    D2_CHECK(lpDS);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    g_pDirectSound = lpDS;
    return 1;
}

// @oracle PPC Mac Storm 1.10b export table: SFileEnableDirectAccess
// @oracle-basis Two independent facts. (1) The global it writes is read only inside Storm SFile: by
// SFILE_BuildDefaultOpenFlags, which turns its low bits into the open-flag word every SFileLoadFile call uses,
// and by SFileDdaBeginEx. Nothing in D2GFX or any other graphics code touches it, so the old
// D2GFX_ name was a straight misattribution. (2) Its single caller SFILE_InitializeFileSystem is the
// Storm bootstrap and issues four consecutive SFile API calls: SFileSetBasePath(".\\"), this function
// with a plain BOOL, SFileSetIoErrorMode(0, NULL), and the seek-optimization switch. Three of the four
// were already bound; the two unassigned SFile Enable* names on the 337 list are exactly the two
// remaining slots, and this one takes the BOOL while the other takes the tuning value.
// @wasnamed D2GFX_SetUseDirect2
// Enables direct (non-archive) file access. The stored value is consumed by
// SFILE_BuildDefaultOpenFlags as a bit field, so callers may pass more than 0/1.
// 1.14d mac: 000136bd
int32_t __stdcall SFileEnableDirectAccess(BOOL D2Ini_bUseDirect) {
    gnSFileDirectAccessFlags = D2Ini_bUseDirect;
    return 1;
}

// @oracle PPC Mac Storm 1.10b export table: SFileEnableSeekOptimization
// @oracle-basis The global is read at exactly one site, in SFILE_CheckRequests, as a pure boolean
// gate: when it is zero the scheduler takes the first eligible request in queue order; when it is
// non-zero it instead computes each request's seek distance from the current file position and picks
// the nearest, wrapping distant requests by +0x8000000 so they sort last. Selecting the request with
// the shortest seek IS seek optimization. This also settles the previous pass's open question: the
// value is never a duration and never a budget, so SFileSetAsyncBudget was the wrong fit for it -
// that name belongs to 004164a0.
// @wasnamed SFILE_SetAsyncThrottle
// Enables seek-distance-ordered selection in the async request scheduler.
// 1.14d mac: 000136d6
void __stdcall SFileEnableSeekOptimization(BOOL bEnable) {
    gbSFileSeekOptimization = bEnable;
}

// @oracle-basis PARTIAL - the old name is disproved, the new one is descriptive and deliberately makes
// no Storm API claim. Established: this validates a FILE handle (SFILE_ValidateFileHandle), not an
// archive handle, and bounded-copies the file record's name at +8. So SFILE_GetArchiveInfo was wrong on
// both halves and has been removed.
// @oracle-open Which of this and SFILE_CopyFileRecordNameOrAlias (004162a0) is the exported
// SFileGetFileName cannot be settled from the bodies alone: both validate a file handle and both
// bounded-copy a name; the only difference is that the other one prefers the alternate name at +0x10c
// when that field is set. The 337-name list contains exactly one file-name getter, so one of the two is
// internal. Do not guess.
// @wasnamed SFILE_GetArchiveInfo
// Copies an open file's record name (+8) into the caller's buffer, bounded by size.
// @renamed-from SFILE_CopyFileRecordName (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC export vector SFileGetFileName -> 1001bd80, 140B: NullAppFatal, SErrSetLastError, EnterCriticalSection, SStrCopy, LeaveCriticalSection. D2's own PPC binary imports SFileGetFileName by name, so D2 source calls this API; in 1.14d the only file-name getter D2 code calls is this one (D2FILE_GetFileSize, D2FILE_SeekFile, D2FILE_ReadFile). The rival 004162a0 has zero callers and stays descriptively named as the internal alias-aware variant.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
// 1.14d mac: 00013adb
int __stdcall SFileGetFileName(D2MPQFileStrc * pFile, char * szText, int32_t nBufferSize) {
    char* szTextSlot;
    D2_CHECKS_BEGIN;
    D2_CHECK_BLANK(szText, *szText = '\0');
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    EnterCriticalSection(&lpCriticalSection_00779068);
    int bIsValidHandle = SFILE_CheckFileHandle(pFile, (D2MPQFileStrc**)&szTextSlot);
    if (!bIsValidHandle) {
      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
      return 0;
    }

    SSTR::SStrCopy(szText, szTextSlot + 8, nBufferSize);
    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
    return 1;
}

// @blizzard SFileGetFileSize (SFILE.CPP)
// 1.14d mac: 00013b40
DWORD __stdcall SFileGetFileSize(D2MPQFileStrc * pMPQFile, LPDWORD pdwFileSizeHigh) {
    DWORD dwFileSize;
    D2MPQFileStrc * pFileSlot;
    if (pdwFileSizeHigh) {
      *pdwFileSizeHigh = 0;
    }

    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779068);
    int bIsValidHandle = SFILE_CheckFileHandle(pMPQFile, &pFileSlot);
    if (!bIsValidHandle) {
      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
      return -1;
    }
    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ if ((intptr_t)pFileSlot->hFile != -1) {
      LeaveCriticalSection(&lpCriticalSection_00779068);
      /* LPDWORD lpFileSizeHigh for GetFileSize */ /* HANDLE hFile for GetFileSize */ dwFileSize = GetFileSize(pFileSlot->hFile, pdwFileSizeHigh);
      return dwFileSize;
    }

    dwFileSize = pFileSlot->pBlockEntry->dwFileSize;
    LeaveCriticalSection(&lpCriticalSection_00779068);
    return dwFileSize;
}

// @oracle PPC Mac Storm 1.10b export table: SFileSetAsyncBudget
// @oracle-basis CONTRADICTION with the old name. The global is read at exactly one site, at the top of
// SFILE_AsyncIOWorkerThread's loop:
//     delay = 0; if (g != 0) delay = (gnSFileDataChunkSize * 1000) / g;
// and the worker then refuses to start the next read until (now - lastReadTick) >= delay. That is
// milliseconds-per-chunk = chunk_bytes * 1000 / bytes_per_second, so the value is a bytes-per-second
// rate budget. It is a divisor in a byte-rate computation; nothing anywhere near it sets a thread
// priority. Corroborates the previous pass's SFileSetDataChunkSize binding, which supplies the
// numerator of the same expression.
// @wasnamed SFILE_SetAsyncPriority
// Sets the async I/O byte budget in bytes per second; the worker thread paces reads to it.
void __stdcall SFileSetAsyncBudget(uint32_t nBudgetBytesPerSec) {
    gnSFileAsyncBudgetBytesPerSec = nBudgetBytesPerSec;
}

// Redivivus: the folder -mod names; loose files in it are found before the base path's. An empty string
// clears it. Takes no lock: it runs while the command line is read, before Storm's critical section exists.
int32_t __stdcall SFileSetModPath(const char * szText) {
    if (!szText || !*szText) {
      szSFileModPath[0] = '\0';
    } else {
      BOOL bHasBackslash = szText[SSTR::SStrLen((char*)szText) - 1] == '\\';
      if (SSTR::SStrLen((char*)szText) + !bHasBackslash + 1 > 0x104) {
        SErr::SErrSetLastError(0xa1);
        return 0;
      }

      SSTR::SStrCopy(szSFileModPath, (char*)szText, 0x104);
      if (!bHasBackslash) {
        SSTR::SStrPack(szSFileModPath, "\\", 0x104);
      }
    }

    return 1;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileSetBasePath"
// @wasnamed SFILE_SetMaxFileHandles
// @basis behaviour-confirmed, and a hard contradiction of the old name. The single parameter is a PATH STRING, not a handle count: it is length-checked against MAX_PATH (0x104, SetLastError(0xa1) = ERROR_BAD_PATHNAME on overflow), copied into the global base-path buffer lpFilename_00778f28, and a trailing backslash is appended if absent. An empty string clears the base path. Nothing in the body touches a handle table. Counterpart of SFileGetBasePath (004160a0).
// 1.14d mac: 00015471
int32_t __stdcall SFileSetBasePath(char * szText) {
    D2_CHECKS_BEGIN;
    D2_CHECK(szText);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (!*szText) {
      szSFileBasePath[0] = '\0';
    } else {
      BOOL bHasBackslash = szText[SSTR::SStrLen(szText) - 1] == '\\';
      if (SSTR::SStrLen(szText) + !bHasBackslash + 1 > 0x104) {
        SErr::SErrSetLastError(0xa1);
        return 0;
      }

      EnterCriticalSection(&lpCriticalSection_00779068);
      SSTR::SStrCopy(szSFileBasePath, szText, 0x104);
      if (!bHasBackslash) {
        SSTR::SStrPack(szSFileBasePath, "\\", 0x104);
      }

      LeaveCriticalSection(&lpCriticalSection_00779068);
    }

    return 1;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileSetDataChunkSize"
// @wasnamed SFILE_GetMaxFileHandles
// @basis behaviour-confirmed, and a hard contradiction of the old name in BOTH halves. It is a setter, not a getter - it writes its argument into the global. And the value is a chunk size, not a handle count: the argument is rejected unless it is a power of two ((n-1) & n == 0), and downstream the global is used as the read granularity in SFILE_ReadFile (nChunkCount = <global>) and as a byte-rate numerator in SFILE_AsyncIOWorkerThread (<global> * 1000 / gnSFileAsyncIOPriority). A maximum-file-handle count would need neither a power-of-two constraint nor a role in the read loop. NOTE: the global itself is still named gnSFileMaxFileHandles and inherits the same error; it should read gnSFileDataChunkSize.
// 1.14d mac: 0001553b
void __stdcall SFileSetDataChunkSize(uint32_t nChunkSize) {
    D2_CHECKS_BEGIN;
    D2_CHECK(!(nChunkSize - 1 & nChunkSize));
    D2_CHECKS_END_VOID(SErr::SErrSetLastError(0x57));
    gnSFileDataChunkSize = nChunkSize;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileSetFilePointer". There is no "SFileSeekFile" on the 337-name list.
// @wasnamed SFILE_SeekFile
// @basis behaviour-confirmed. Win32 SetFilePointer semantics exactly: (hFile, LONG lDistanceToMove, PLONG lpDistanceToMoveHigh, DWORD dwMoveMethod), returning the new position or 0xFFFFFFFF on failure, and rejecting a non-zero high dword with 0x57. Method 0/1/2 = FILE_BEGIN/FILE_CURRENT/FILE_END, applied to the MPQ file record's logical position field, and delegated straight to the Win32 SetFilePointer when the record wraps a plain OS handle (field 0x44 != -1). Also invalidates the record's cached sector on every move.
// 1.14d mac: 000129bc
DWORD __stdcall SFileSetFilePointer(D2MPQFileStrc * pMPQFile, int32_t nDistanceToMove, int * pnDistanceToMoveHigh, DWORD dwMoveMethod) {
    if (pnDistanceToMoveHigh && *pnDistanceToMoveHigh) {
      SErr::SErrSetLastError(0x57);
      return -1;
    }

    EnterCriticalSection(&lpCriticalSection_00779068);
    D2MPQFileStrc * pFileSlot;
    if (!SFILE_CheckFileHandle(pMPQFile, &pFileSlot)) {
      LeaveCriticalSection(&lpCriticalSection_00779068);
      return -1;
    }
    if ((intptr_t)pFileSlot->hFile != -1) {
      LeaveCriticalSection(&lpCriticalSection_00779068);
      return SetFilePointer(pFileSlot->hFile, nDistanceToMove, nullptr, dwMoveMethod);
    }

    switch (dwMoveMethod) {
      case 0: /* FILE_BEGIN */
        pFileSlot->nFilePos = nDistanceToMove;
        break;
      case 1: /* FILE_CURRENT */
        if (nDistanceToMove < 0 && pFileSlot->nFilePos < (uint32_t)-nDistanceToMove) {
          pFileSlot->nFilePos = 0;
        } else {
          pFileSlot->nFilePos += nDistanceToMove;
        }
        break;
      case 2: /* FILE_END */
        if (nDistanceToMove < 0 && pFileSlot->pBlockEntry->dwFileSize < (uint32_t)-nDistanceToMove) {
          pFileSlot->nFilePos = 0;
        } else {
          pFileSlot->nFilePos = pFileSlot->pBlockEntry->dwFileSize + nDistanceToMove;
        }
        break;
    }

    pFileSlot->nBytesRead = 0;
    pFileSlot->nBufferSize = 0;
    DWORD dwResult = pFileSlot->nFilePos;
    LeaveCriticalSection(&lpCriticalSection_00779068);
    return dwResult;
}

// 1.14d mac: 0001556a
BOOL __stdcall SFileSetIoErrorMode(int32_t nErrorMode, pfnSFileReadError pfnErrorHandler) {
    gnSFileReadErrorMode = nErrorMode;
    pfnSFileReadErrorHandler = pfnErrorHandler;
    return 1;
}

// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard SFileUnloadFile (Storm 1.10b PPC)
// 1.14d mac: 0001558c
int32_t __stdcall SFileUnloadFile(void * pFile) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pFile);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    SMem::SMemFree(pFile, ".\\SOURCE\\SFILE.CPP", 0x1407, 0);
    return 1;
}

// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard InternalReadAligned (SFILE.CPP)
uint32_t __stdcall SFILE_InternalReadAligned(D2MPQFileStrc * pMPQFile, uint32_t nFileOffset, uint32_t * pDstBuf, uint32_t nReadLen) {
    D2_CHECKS_BEGIN;
    D2_CHECK(!((pMPQFile->pArchive->nSectorSize - 1) & nFileOffset));
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);

    if (!nReadLen) {
      return 0;
    }
    if ((pMPQFile->pBlockEntry->dwFlags & 0xff00) && !pMPQFile->bSectorsLoaded) {
      DWORD nTableRead = 0;
      if (!SFILE_ReadFileChecked(pMPQFile->pBlockEntry->dwFilePos, (int32_t*)&pMPQFile->pArchive->nFilePos, pMPQFile->pArchive->hFile, pMPQFile->pSectorTable, pMPQFile->nSectorCount * 4 + 4, &nTableRead, pMPQFile->pArchive->szArchivePath)) {
        return 0;
      }
      if (pMPQFile->pBlockEntry->dwFlags & 0x10000) {
        SFILE_Decrypt(pMPQFile->pSectorTable, nTableRead, pMPQFile->nDecryptKey - 1);
      }
      for (uint32_t nSector = 0; nSector < pMPQFile->nSectorCount; ++nSector) {
        if (pMPQFile->pSectorTable[nSector] > pMPQFile->pSectorTable[nSector + 1]) {
          return 0;
        }
      }
      pMPQFile->bSectorsLoaded = TRUE;
    }

    uint32_t nPackedOffset = nFileOffset;
    uint32_t nPackedSize = nReadLen;
    if (pMPQFile->pBlockEntry->dwFlags & 0xff00) {
      nPackedOffset = pMPQFile->pSectorTable[nFileOffset / pMPQFile->pArchive->nSectorSize];
      nPackedSize = pMPQFile->pSectorTable[(nFileOffset + nReadLen) / pMPQFile->pArchive->nSectorSize] - nPackedOffset;
    }
    uint8_t* pPacked = (uint8_t*)pDstBuf;
    if (pMPQFile->pBlockEntry->dwFlags & 0xff00) {
      pPacked = (uint8_t*)SMem::SMemAlloc(nPackedSize + 4, ".\\SOURCE\\SFILE.CPP", 0x382, 0);
    }
    DWORD nBytesRead = 0;
    SFILE_ReadFileChecked(pMPQFile->pBlockEntry->dwFilePos + nPackedOffset, (int32_t*)&pMPQFile->pArchive->nFilePos, pMPQFile->pArchive->hFile, pPacked, nPackedSize, &nBytesRead, pMPQFile->pArchive->szArchivePath);

    uint32_t nResult = nReadLen;
    if (nBytesRead < nPackedSize) {
      if (pMPQFile->pBlockEntry->dwFlags & 0xff00) {
        uint32_t nSectorSize = pMPQFile->pArchive->nSectorSize;
        nResult = 0;
        for (uint32_t nSector = nFileOffset / nSectorSize + 1; nSector <= pMPQFile->nSectorCount; ++nSector) {
          if (nBytesRead < pMPQFile->pSectorTable[nSector] - nPackedOffset) {
            break;
          }
          nResult += nSectorSize;
        }
      } else {
        nResult = nBytesRead;
      }
    }

    if (pMPQFile->pBlockEntry->dwFlags & 0x10000) {
      uint32_t nSectorSize = pMPQFile->pArchive->nSectorSize;
      uint32_t nSector = nFileOffset / nSectorSize;
      uint32_t nSectorsLeft = (nSectorSize + nResult - 1) / nSectorSize;
      uint32_t nPosition = 0;
      while (nSector < pMPQFile->nSectorCount && nSectorsLeft--) {
        uint32_t nSectorBytes;
        if (pMPQFile->pBlockEntry->dwFlags & 0xff00) {
          nSectorBytes = pMPQFile->pSectorTable[nSector + 1] - pMPQFile->pSectorTable[nSector];
        } else {
          nSectorBytes = D2_MIN(pMPQFile->pArchive->nSectorSize, nResult - nPosition);
          if (nSector == pMPQFile->nSectorCount - 1 && (pMPQFile->pBlockEntry->dwFileSize & (pMPQFile->pArchive->nSectorSize - 1))) {
            nSectorBytes = D2_MIN(nSectorBytes, pMPQFile->pBlockEntry->dwFileSize & (pMPQFile->pArchive->nSectorSize - 1));
          }
        }
        SFILE_Decrypt((uint32_t*)(pPacked + nPosition), nSectorBytes & ~3u, pMPQFile->nDecryptKey + nSector);
        ++nSector;
        nPosition += nSectorBytes;
      }
    }

    if (pMPQFile->pBlockEntry->dwFlags & 0xff00) {
      uint32_t nSectorSize = pMPQFile->pArchive->nSectorSize;
      uint32_t nDstOffset = 0;
      uint32_t nSrcOffset = 0;
      uint32_t nSector = nFileOffset / nSectorSize;
      uint32_t nSectorsLeft = (nSectorSize + nResult - 1) / nSectorSize;
      for (; nSector < pMPQFile->nSectorCount && nSectorsLeft--; ++nSector) {
        uint32_t nSrcSize = pMPQFile->pSectorTable[nSector + 1] - pMPQFile->pSectorTable[nSector];
        uint32_t nDstSize;
        if (nSector == pMPQFile->nSectorCount - 1) {
          if (!pMPQFile->pBlockEntry->dwFileSize || (pMPQFile->pBlockEntry->dwFileSize & (pMPQFile->pArchive->nSectorSize - 1))) {
            nDstSize = pMPQFile->pBlockEntry->dwFileSize & (pMPQFile->pArchive->nSectorSize - 1);
          } else {
            nDstSize = pMPQFile->pArchive->nSectorSize;
          }
        } else {
          nDstSize = pMPQFile->pArchive->nSectorSize;
        }
        if (nDstSize > nSrcSize) {
          switch (pMPQFile->pBlockEntry->dwFlags & 0xff00) {
            case 0x100:
              SFILE_DecompressLzw((uint8_t*)pDstBuf + nDstOffset, pPacked + nSrcOffset, nSrcSize);
              break;
            case 0x200: {
              uint32_t nOutSize = nDstSize;
              if (pMPQFile->bChecksumEnabled && pMPQFile->nChecksumState != 1 && (pPacked[nSrcOffset] & 0xc0)) {
                pMPQFile->nChecksumState = 1;
              }
              if (!SComp::SCompDecompress((uint32_t*)((uint8_t*)pDstBuf + nDstOffset), &nOutSize, (uint32_t*)(pPacked + nSrcOffset), nSrcSize, pMPQFile->pArchive->szArchivePath)) {
                SErr::SErrDisplayError(0x85100083, pMPQFile->pArchive->szArchivePath, -4, nullptr, 0, 1);
              }
              break;
            }
          }
        } else if (pPacked != (uint8_t*)pDstBuf) {
          SMem::SMemCopy((uint8_t*)pDstBuf + nDstOffset, pPacked + nSrcOffset, nDstSize);
        }
        nDstOffset += nDstSize;
        nSrcOffset += nSrcSize;
      }
    }

    if (pPacked != (uint8_t*)pDstBuf) {
      SMem::SMemFree(pPacked, ".\\SOURCE\\SFILE.CPP", 0x3ef, 0);
    }
    return nResult;
}

// Reads the sector-aligned run that starts at byte offset nAlignedOffset (417040 passes nFileOffset & ~(nSectorSize-1))
// into the archive's shared sector buffer, reusing the cached result when (pMPQFile, nAlignedOffset) matches the last call;
// the run is clipped to the file size at [pHashEntry+8] unless [pHashEntry+0xc] has bits 0xff00 set. Inputs are EDX and ESI only;
// ECX is scratch (first written at 00416fcd).
// @blizzard InternalReadAlignedSector (SFILE.CPP)
static uint32_t SFILE_InternalReadAlignedSector(uint32_t nAlignedOffset, D2MPQFileStrc * pMPQFile) {
    D2ArchiveStrc* pArchive = pMPQFile->pArchive;
    if (pArchive->pLastReadFile == pMPQFile && pArchive->nLastReadOffset == nAlignedOffset) {
      return pArchive->nLastReadResult;
    }

    uint32_t nBytesToRead = pArchive->nSectorSize;
    uint32_t nFileSize = pMPQFile->pBlockEntry->dwFileSize;
    if (nBytesToRead + nAlignedOffset > nFileSize && !(pMPQFile->pBlockEntry->dwFlags & 0xff00)) {
      nBytesToRead = nFileSize - nAlignedOffset;
    }

    pMPQFile->pArchive->pLastReadFile = pMPQFile;
    pMPQFile->pArchive->nLastReadOffset = nAlignedOffset;
    nBytesToRead = SFILE_InternalReadAligned(pMPQFile, nAlignedOffset, (uint32_t*)pMPQFile->pArchive->pSectorBuffer, nBytesToRead);
    pMPQFile->pArchive->nLastReadResult = nBytesToRead;
    return pMPQFile->pArchive->nLastReadResult;
}

// @blizzard InternalReadUnaligned (SFILE.CPP)
static uint32_t __stdcall SFILE_InternalReadUnaligned(D2MPQFileStrc * pMPQFile, uint8_t * pOutputBuf, uint32_t nBytesToRead, uint32_t nFileOffset) {
    uint32_t nFileSize = pMPQFile->pBlockEntry->dwFileSize;
    if (nFileSize <= nFileOffset) {
      return 0;
    }
    nBytesToRead = D2_MIN(nBytesToRead, nFileSize - nFileOffset);
    if (pMPQFile->bChecksumEnabled && !nFileOffset) {
      CrcBuffer(nullptr, 0, &pMPQFile->dwComputedCRC, 1);
      pMPQFile->nExpectedFileSize = 0;
      pMPQFile->nChecksumState = 2;
    }

    uint32_t nHeadBytes = 0;
    if (nFileOffset & (pMPQFile->pArchive->nSectorSize - 1)) {
      if (pMPQFile->bChecksumEnabled && pMPQFile->nChecksumState != 1 && pMPQFile->nExpectedFileSize != nFileOffset) {
        pMPQFile->nChecksumState = 1;
      }
      uint32_t nSectorRead = SFILE_InternalReadAlignedSector(~(pMPQFile->pArchive->nSectorSize - 1) & nFileOffset, pMPQFile);
      uint32_t nHeadCopy = D2_MIN(nBytesToRead, pMPQFile->pArchive->nSectorSize - ((pMPQFile->pArchive->nSectorSize - 1) & nFileOffset));
      SMem::SMemCopy(pOutputBuf, (uint8_t*)pMPQFile->pArchive->pSectorBuffer + ((pMPQFile->pArchive->nSectorSize - 1) & nFileOffset), nHeadCopy);
      if (pMPQFile->bChecksumEnabled && pMPQFile->nChecksumState == 2) {
        CrcBuffer(pOutputBuf, nHeadCopy, &pMPQFile->dwComputedCRC, 2);
        pMPQFile->nExpectedFileSize += nHeadCopy;
      }
      pOutputBuf += nHeadCopy;
      nBytesToRead -= nHeadCopy;
      if (nSectorRead != pMPQFile->pArchive->nSectorSize || !nBytesToRead) {
        uint32_t nSkip = (pMPQFile->pArchive->nSectorSize - 1) & nFileOffset;
        if (nSectorRead < nSkip) {
          return 0;
        }
        return nHeadCopy < nSectorRead - nSkip ? nHeadCopy : nSectorRead - nSkip;
      }
      nHeadBytes = nHeadCopy;
      nFileOffset += nHeadCopy;
    }

    uint32_t nMiddleRead = 0;
    if (nBytesToRead) {
      if (pMPQFile->bChecksumEnabled && pMPQFile->nChecksumState != 1 && pMPQFile->nExpectedFileSize != nFileOffset) {
        pMPQFile->nChecksumState = 1;
      }
      uint32_t nAlignedBytes = ~(pMPQFile->pArchive->nSectorSize - 1) & nBytesToRead;
      nMiddleRead = SFILE_InternalReadAligned(pMPQFile, nFileOffset, (uint32_t*)pOutputBuf, nAlignedBytes);
      if (pMPQFile->bChecksumEnabled && pMPQFile->nChecksumState == 2) {
        CrcBuffer(pOutputBuf, nMiddleRead, &pMPQFile->dwComputedCRC, 2);
        pMPQFile->nExpectedFileSize += nMiddleRead;
      }
      pOutputBuf += nAlignedBytes;
      nBytesToRead -= nAlignedBytes;
      nFileOffset += nAlignedBytes;
      if (nAlignedBytes != nMiddleRead || !nBytesToRead) {
        return nMiddleRead + nHeadBytes;
      }
    }

    uint32_t nTailRead = 0;
    if (nBytesToRead) {
      if (pMPQFile->bChecksumEnabled && pMPQFile->nChecksumState != 1 && pMPQFile->nExpectedFileSize != nFileOffset) {
        pMPQFile->nChecksumState = 1;
      }
      nTailRead = SFILE_InternalReadAlignedSector(nFileOffset, pMPQFile);
      SMem::SMemCopy(pOutputBuf, pMPQFile->pArchive->pSectorBuffer, nBytesToRead);
      if (nBytesToRead < nTailRead) {
        nTailRead = nBytesToRead;
      }
      if (pMPQFile->bChecksumEnabled && pMPQFile->nChecksumState == 2) {
        CrcBuffer(pOutputBuf, nTailRead, &pMPQFile->dwComputedCRC, 2);
        pMPQFile->nExpectedFileSize += nTailRead;
      }
    }
    return nMiddleRead + nTailRead + nHeadBytes;
}

#ifndef D2_DEFINED_D2SFileSignatureKeyStrc
#define D2_DEFINED_D2SFileSignatureKeyStrc
// One public key an archive's "(signature)" file may select by index.
struct D2SFileSignatureKeyStrc {
    /* 0x00 */ char * szKeyResourceName; // resource name of the public key blob passed to FindResourceA ("BLIZZARDKEY")
    /* 0x04 */ uint32_t dwAuthResult; // value written to *pdwAuthResult when the signature verifies with this key (5)
};

#endif // D2_DEFINED_D2SFileSignatureKeyStrc

// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard SFileAuthenticateArchive (SFILE.CPP)
int __stdcall SFileAuthenticateArchive(D2ArchiveStrc * pArchive, uint32_t * pdwAuthResult) {
    // The resource names of the public keys an archive's "(signature)" file may name, and the result each reports.
    static const D2SFileSignatureKeyStrc gaSFileSignatureKeys[] = {
      { "BLIZZARDKEY", 5 },
    };
    if (SFileAuthenticateArchiveEx(pArchive, pdwAuthResult, nullptr, 0, nullptr, 0)) {
      return 1;
    }
    if (pdwAuthResult) {
      *pdwAuthResult = 0;
    }

    D2ArchiveStrc* pArchiveRec;
    if (!SFILE_CheckArchiveHandle(pArchive, &pArchiveRec)) {
      return 0;
    }

    int bVerified = 0;
    if (SFILE_SearchHashTable(pArchiveRec, 0, '\0', "(signature)") == -1) {
      if (pdwAuthResult) {
        *pdwAuthResult = 1;
      }

      SErr::SErrSetLastError(0x4dc);
      return 0;
    }

    D2StormCryptApiStrc* pCryptFuncs = nullptr;
    ULONG_PTR hHash = 0;
    ULONG_PTR hKey = 0;
    HANDLE hFileMapping = nullptr;
    ULONG_PTR hProv = 0;
    uint8_t* pMappedView = nullptr;
    HMODULE hAdvapi32 = LoadLibraryA("advapi32.dll");
    if (hAdvapi32) {
      pCryptFuncs = (D2StormCryptApiStrc*)SMem::SMemAlloc(sizeof(D2StormCryptApiStrc), ".\\SOURCE\\SFILE.CPP", 0xa74, 0);
      if ((pCryptFuncs->pfnAcquireContext = (pfnCryptAcquireContextA)GetProcAddress(hAdvapi32, "CryptAcquireContextA")) != nullptr
          && (pCryptFuncs->pfnCreateHash = (pfnCryptCreateHash)GetProcAddress(hAdvapi32, "CryptCreateHash")) != nullptr
          && (pCryptFuncs->pfnDestroyHash = (pfnCryptDestroyHash)GetProcAddress(hAdvapi32, "CryptDestroyHash")) != nullptr
          && (pCryptFuncs->pfnDestroyKey = (pfnCryptDestroyKey)GetProcAddress(hAdvapi32, "CryptDestroyKey")) != nullptr
          && (pCryptFuncs->pfnHashData = (pfnCryptHashData)GetProcAddress(hAdvapi32, "CryptHashData")) != nullptr
          && (pCryptFuncs->pfnImportKey = (pfnCryptImportKey)GetProcAddress(hAdvapi32, "CryptImportKey")) != nullptr
          && (pCryptFuncs->pfnReleaseContext = (pfnCryptReleaseContext)GetProcAddress(hAdvapi32, "CryptReleaseContext")) != nullptr
          && (pCryptFuncs->pfnSignHash = (pfnCryptSignHashA)GetProcAddress(hAdvapi32, "CryptSignHashA")) != nullptr
          && (pCryptFuncs->pfnVerifySignature = (pfnCryptVerifySignatureA)GetProcAddress(hAdvapi32, "CryptVerifySignatureA")) != nullptr
          && (pCryptFuncs->pfnAcquireContext(&hProv, "Blizzard_Storm", "Microsoft Base Cryptographic Provider v1.0", 1, 0)
              || pCryptFuncs->pfnAcquireContext(&hProv, "Blizzard_Storm", "Microsoft Base Cryptographic Provider v1.0", 1, 8))) {
        hFileMapping = CreateFileMappingA(pArchiveRec->hFile, nullptr, PAGE_READONLY | SEC_COMMIT, 0, 0, nullptr);
        if (hFileMapping) {
          pMappedView = (uint8_t*)MapViewOfFile(hFileMapping, FILE_MAP_READ, 0, 0, 0);
          if (pMappedView) {
            int32_t nHashIndex = SFILE_SearchHashTable(pArchiveRec, 0, '\0', "(signature)");
            if (nHashIndex != -1) {
              D2MPQBlockEntryStrc* pBlockEntry = SFILE_GetBlockTableEntry(pArchiveRec, nHashIndex);
              if ((pBlockEntry->dwFlags & 0x1ff00) || pBlockEntry->dwFileSize <= 8 || !pBlockEntry->dwFilePos) {
                if (pdwAuthResult) {
                  *pdwAuthResult = 2;
                }
              } else {
                uint32_t nKeyIndex = *(uint32_t*)(pMappedView + pBlockEntry->dwFilePos);
                if (nKeyIndex >= _countof(gaSFileSignatureKeys)) {
                  if (pdwAuthResult) {
                    *pdwAuthResult = 3;
                  }
                } else {
                  HRSRC hResInfo = FindResourceA(SSystem::StormGetInstance(), gaSFileSignatureKeys[nKeyIndex].szKeyResourceName, "#256");
                  HGLOBAL hResData = LoadResource(SSystem::StormGetInstance(), hResInfo);
                  void* pKeyBlob = LockResource(hResData);
                  if (pKeyBlob) {
                    pCryptFuncs->pfnImportKey(hProv, pKeyBlob, SizeofResource(SSystem::StormGetInstance(), hResInfo), 0, 0, &hKey);
                  }

                  FreeResource(hResData);
                  if (hKey
                      && pCryptFuncs->pfnCreateHash(hProv, CALG_MD5, 0, 0, &hHash)
                      && pCryptFuncs->pfnHashData(hHash, pMappedView + pArchiveRec->nArchiveOffset, pBlockEntry->dwFilePos - pArchiveRec->nArchiveOffset, 0)) {
                    // The signature itself is hashed as zeroes.
                    void* pZeroes = SMem::SMemAlloc(pBlockEntry->dwFileSize, ".\\SOURCE\\SFILE.CPP", 0xaca, 8);
                    BOOL bHashed = pCryptFuncs->pfnHashData(hHash, pZeroes, pBlockEntry->dwFileSize, 0);
                    SMem::SMemFree(pZeroes, ".\\SOURCE\\SFILE.CPP", 0xacf, 0);
                    if (bHashed
                        && (pBlockEntry->dwFilePos + pBlockEntry->dwFileSize >= pArchiveRec->pMpqHeader->dwArchiveSize + pArchiveRec->nArchiveOffset
                            || pCryptFuncs->pfnHashData(hHash, pMappedView + pBlockEntry->dwFilePos + pBlockEntry->dwFileSize, pArchiveRec->pMpqHeader->dwArchiveSize - pBlockEntry->dwFilePos - pBlockEntry->dwFileSize + pArchiveRec->nArchiveOffset, 0))) {
                      if (pCryptFuncs->pfnVerifySignature(hHash, pMappedView + pBlockEntry->dwFilePos + 8, pBlockEntry->dwFileSize - 8, hKey, nullptr, 0)) {
                        bVerified = 1;
                        if (pdwAuthResult) {
                          *pdwAuthResult = gaSFileSignatureKeys[nKeyIndex].dwAuthResult;
                        }
                      } else if (pdwAuthResult) {
                        *pdwAuthResult = 2;
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
    if (hHash) {
      pCryptFuncs->pfnDestroyHash(hHash);
    }
    if (hKey) {
      pCryptFuncs->pfnDestroyKey(hKey);
    }
    if (pMappedView) {
      UnmapViewOfFile(pMappedView);
    }
    if (hFileMapping) {
      CloseHandle(hFileMapping);
    }
    if (hProv) {
      pCryptFuncs->pfnReleaseContext(hProv, 0);
      pCryptFuncs->pfnAcquireContext(&hProv, "Blizzard_Storm", "Microsoft Base Cryptographic Provider v1.0", 1, CRYPT_DELETEKEYSET);
    }
    if (pCryptFuncs) {
      SMem::SMemFree(pCryptFuncs, ".\\SOURCE\\SFILE.CPP", 0xaf8, 0);
    }
    if (hAdvapi32) {
      FreeLibrary(hAdvapi32);
    }
    if (!bVerified) {
      SErr::SErrSetLastError(0x4dc);
    }

    return bVerified;
}

void __thiscall SFILE_InsertFileRecordIntoList2(StormLinkedListStrc * ppListContainer, int * * pNode, int32_t nInsertMode, int * * ppListHead) {
    StormLinkStrc* ppSlot = (StormLinkStrc*)pNode;
    if (!pNode) {
      ppSlot = &ppListContainer->head;
    }

    StormLinkStrc* pEntry = ppSlot->pPrevLink;
    if (pEntry) {
      StormLinkStrc** pLink;
      pLink = (StormLinkStrc**)D2_StormNextLink(ppSlot, -1);
      *pLink = pEntry;
      ppSlot->pPrevLink->pNext = ppSlot->pNext;
      ppSlot->pPrevLink = 0;
      ppSlot->pNext = 0;
    }
    if (!ppListHead) {
      ppListHead = (int**)&ppListContainer->head;
    }

    switch (nInsertMode) {
      case 1:
        {
          ppSlot->pPrevLink = (StormLinkStrc*)ppListHead;
          ppSlot->pNext = ((StormLinkStrc*)ppListHead)->pNext;
          *(StormLinkStrc**)D2_StormNextLink((StormLinkStrc*)ppListHead, ppListContainer->nLinkOffset) = (StormLinkStrc*)ppSlot;
          ((StormLinkStrc*)ppListHead)->pNext = (intptr_t)pNode;
          return;
        }
      default:
        {
          pEntry = ((StormLinkStrc*)ppListHead)->pPrevLink;
          ppSlot->pPrevLink = pEntry;
          ppSlot->pNext = pEntry->pNext;
          pEntry->pNext = (intptr_t)pNode;
          ((StormLinkStrc*)ppListHead)->pPrevLink = ppSlot;
          return;
        }
    }
}

void __thiscall SFILE_InsertFileRecordIntoList4(int * * ppListContainer, int * * pNode, int32_t nInsertMode, int * * ppListHead) {
    StormLinkStrc* ppSlot = (StormLinkStrc*)pNode;
    if (!pNode) {
      ppSlot = (StormLinkStrc*)(ppListContainer + 1);
    }

    StormLinkStrc* pEntry = ppSlot->pPrevLink;
    if (pEntry) {
      StormLinkStrc** pLink;
      pLink = (StormLinkStrc**)D2_StormNextLink(ppSlot, -1);
      *pLink = pEntry;
      ppSlot->pPrevLink->pNext = ppSlot->pNext;
      ppSlot->pPrevLink = 0;
      ppSlot->pNext = 0;
    }
    if (!ppListHead) {
      ppListHead = ppListContainer + 1;
    }

    switch (nInsertMode) {
      case 1:
        {
          ppSlot->pPrevLink = (StormLinkStrc*)ppListHead;
          ppSlot->pNext = ((StormLinkStrc*)ppListHead)->pNext;
          *(StormLinkStrc**)D2_StormNextLink((StormLinkStrc*)ppListHead, (intptr_t)*ppListContainer) = (StormLinkStrc*)ppSlot;
          ((StormLinkStrc*)ppListHead)->pNext = (intptr_t)pNode;
          return;
        }
      default:
        {
          pEntry = ((StormLinkStrc*)ppListHead)->pPrevLink;
          ppSlot->pPrevLink = pEntry;
          ppSlot->pNext = pEntry->pNext;
          pEntry->pNext = (intptr_t)pNode;
          ((StormLinkStrc*)ppListHead)->pPrevLink = ppSlot;
          return;
        }
    }
}

static int __stdcall SFILE_GetFileBlockEntry(D2ArchiveStrc * pArchive, char * szFileName, uint32_t dwSearchFlags, D2ArchiveStrc * * ppArchiveOut, D2MPQBlockEntryStrc * * ppBlockEntryOut, char * szDiskPathOut) {
    if (ppArchiveOut) {
      *ppArchiveOut = nullptr;
    }
    if (ppBlockEntryOut) {
      *ppBlockEntryOut = nullptr;
    }

    int nResult = 0;
    D2ArchiveStrc* pOnlyArchive = nullptr;
    if (!pArchive || SFILE_CheckArchiveHandle(pArchive, &pOnlyArchive)) {
      D2ArchiveStrc* pCurArchive = (D2ArchiveStrc*)STORMLIST_GetHead(&gMpqArchiveList);
      for (;;) {
        if ((!pOnlyArchive || pCurArchive == pOnlyArchive) && (!pCurArchive || pCurArchive->nPriority <= 0)) {
          D2ArchiveStrc* pSearchArchive = pCurArchive;
          if (pCurArchive && pCurArchive->pBaseArchive) {
            pSearchArchive = pCurArchive->pBaseArchive;
          }

          char* szLookupName = szFileName;
          char szPrefixedName[MAX_PATH];
          if (pCurArchive && pCurArchive->szInternalPrefix[0]) {
            char* pEnd = szPrefixedName + SSTR::SStrCopy(szPrefixedName, pCurArchive->szInternalPrefix, MAX_PATH);
            pEnd += SSTR::SStrCopy(pEnd, "\\", MAX_PATH);
            SSTR::SStrCopy(pEnd, szFileName, MAX_PATH);
            szLookupName = szPrefixedName;
          }

          char szDiskPath[MAX_PATH];
          if ((dwSearchFlags & 3) && (!pSearchArchive || !pSearchArchive->nFlags)
              && SFILE_CheckFileExistsOnDisk(dwSearchFlags, szLookupName, szDiskPath)) {
            if (szDiskPathOut) {
              SSTR::SStrCopy(szDiskPathOut, szDiskPath, MAX_PATH);
            }
            nResult = 2;
            break;
          }

          if (pCurArchive) {
            int nHashIndex = SFILE_SearchHashTable(pSearchArchive, gnSFileSearchLocale, gnSFileSearchHashOffset, szLookupName);
            if (nHashIndex != -1) {
              nResult = 1;
              D2MPQBlockEntryStrc* pBlockEntry = SFILE_GetBlockTableEntry(pSearchArchive, nHashIndex);
              BOOL bValid = (pBlockEntry->dwFlags & 0x80000000) && (!(dwSearchFlags & 4) || !(pBlockEntry->dwFlags & 0x1ff00));
              if (!bValid) {
                nResult = 0;
                SErr::SErrSetLastError(0x3ee);
              } else {
                if (ppArchiveOut) {
                  *ppArchiveOut = pSearchArchive;
                }
                if (ppBlockEntryOut) {
                  *ppBlockEntryOut = pBlockEntry;
                }
              }
              break;
            }
          }
        }
        if (!pCurArchive || (pCurArchive = (intptr_t)pCurArchive->pNext > 0 ? pCurArchive->pNext : nullptr) == nullptr) {
          SErr::SErrSetLastError(2);
          break;
        }
      }
    }
    return nResult;
}

// TSList<T>::Head(): the first node, or NULL when the next link is the terminator.
static inline void* STORMLIST_Head(const StormLinkedListStrc* pList) {
    return pList->head.pNext > 0 ? (void*)pList->head.pNext : nullptr;
}

// 1.14d mac: 000132d6
BOOL __stdcall SFileDdaGetPos(D2MPQFileStrc * pFile, uint32_t * pdwCurrentPos, uint32_t * pdwEndPos) {
    BOOL nResult = 0;
    uint32_t nPosition = 0;
    uint32_t nSize = 0;
    EnterCriticalSection(&lpCriticalSection_00779068);
    if (SFILE_CheckFileHandle(pFile, &pFile)) {
      D2StormAudioStreamRec* pStream;
      for (pStream = (D2StormAudioStreamRec*)STORMLIST_Head(&gSFileStreamRecordList); pStream; pStream = (intptr_t)pStream->pNext > 0 ? pStream->pNext : nullptr) {
        if (pStream->pMpqFile == pFile) {
          break;
        }
      }

      if (!pStream) {
        SErr::SErrSetLastError(0x85100072);
      } else {
        nSize = pStream->nDataChunkSize;
        int nStreamType = pStream->nStreamType;
        if (nStreamType == 4) {
          SErr::SErrSetLastError(0x85100072);
        } else {
          nResult = 1;
          if (nStreamType && nStreamType != 1) {
            SFILE_GetStreamPosition(pStream);
            nPosition = pStream->nCurrentPos;
          }
        }
      }
    }

    if (pdwCurrentPos) {
      *pdwCurrentPos = nPosition;
    }
    if (pdwEndPos) {
      *pdwEndPos = nSize;
    }

    LeaveCriticalSection(&lpCriticalSection_00779068);
    return nResult;
}

} // namespace Storm::Source::SFile

template<> __attribute__((noinline)) inline void TSList<ARCHIVEREC, TSGetLink<ARCHIVEREC>>::UnlinkAll() {
    TSLink<::ARCHIVEREC>** ppPrevSlot;
    TSLink<::ARCHIVEREC>* pNode;
    while (true) {
      TSLink<::ARCHIVEREC>* pNextNode;
      pNode = (intptr_t)(TSLink<::ARCHIVEREC>*)this->m_terminator.m_next > 0 ? (TSLink<::ARCHIVEREC>*)this->m_terminator.m_next : 0;
      if (!pNode) {
        break;
      }

      pNextNode = pNode->m_prevlink;
      if (pNextNode) {
        ppPrevSlot = (TSLink<::ARCHIVEREC>**)D2_StormNextLink(pNode, -1);
        *ppPrevSlot = pNextNode;
        pNode->m_prevlink->m_next = pNode->m_next;
        pNode->m_prevlink = 0;
        pNode->m_next = 0;
      }
    }
}

struct REQUEST;

// TSList<REQUEST>::UnlinkAll on the async request queue. T from the 1997 SFILE.CPP list
// LIST(REQUEST) s_cdreqlist and the 1.14d delete tag .?AUREQUEST@@.
template<> __attribute__((noinline)) inline void TSList<REQUEST, TSGetLink<REQUEST>>::UnlinkAll() {
    TSLink<::REQUEST>** ppPrevSlot;
    TSLink<::REQUEST>* pNode;
    while (true) {
      TSLink<::REQUEST>* pNextNode;
      pNode = (intptr_t)(TSLink<::REQUEST>*)this->m_terminator.m_next > 0 ? (TSLink<::REQUEST>*)this->m_terminator.m_next : 0;
      if (!pNode) {
        break;
      }

      pNextNode = pNode->m_prevlink;
      if (pNextNode) {
        ppPrevSlot = (TSLink<::REQUEST>**)D2_StormNextLink(pNode, -1);
        *ppPrevSlot = pNextNode;
        pNode->m_prevlink->m_next = pNode->m_next;
        pNode->m_prevlink = 0;
        pNode->m_next = 0;
      }
    }
}

template<> __attribute__((noinline)) inline void TSList<FILEREC, TSGetLink<FILEREC>>::UnlinkAll() {
    TSLink<::FILEREC>** ppPrevSlot;
    TSLink<::FILEREC>* pNode;
    while (true) {
      TSLink<::FILEREC>* pNextNode;
      pNode = (intptr_t)(TSLink<::FILEREC>*)this->m_terminator.m_next > 0 ? (TSLink<::FILEREC>*)this->m_terminator.m_next : 0;
      if (!pNode) {
        break;
      }

      pNextNode = pNode->m_prevlink;
      if (pNextNode) {
        ppPrevSlot = (TSLink<::FILEREC>**)D2_StormNextLink(pNode, -1);
        *ppPrevSlot = pNextNode;
        pNode->m_prevlink->m_next = pNode->m_next;
        pNode->m_prevlink = 0;
        pNode->m_next = 0;
      }
    }
}

namespace Storm::Source::SFile {

} // namespace Storm::Source::SFile

template<> __attribute__((noinline)) inline void TSList<EVENTREC, TSGetLink<EVENTREC>>::UnlinkAll() {
    TSLink<::EVENTREC>** ppPrevSlot;
    TSLink<::EVENTREC>* pNode;
    while (true) {
      TSLink<::EVENTREC>* pNextNode;
      pNode = (intptr_t)(TSLink<::EVENTREC>*)this->m_terminator.m_next > 0 ? (TSLink<::EVENTREC>*)this->m_terminator.m_next : 0;
      if (!pNode) {
        break;
      }

      pNextNode = pNode->m_prevlink;
      if (pNextNode) {
        ppPrevSlot = (TSLink<::EVENTREC>**)D2_StormNextLink(pNode, -1);
        *ppPrevSlot = pNextNode;
        pNode->m_prevlink->m_next = pNode->m_next;
        pNode->m_prevlink = 0;
        pNode->m_next = 0;
      }
    }
}

struct AUDIOSTREAM;

// TSList<AUDIOSTREAM>::UnlinkAll on the audio stream list. T from the 1997 SFILE.CPP list
// LIST(AUDIOSTREAM) s_streamlist and the 1.14d delete tag .?AUAUDIOSTREAM@@.
template<> __attribute__((noinline)) inline void TSList<AUDIOSTREAM, TSGetLink<AUDIOSTREAM>>::UnlinkAll() {
    TSLink<::AUDIOSTREAM>** ppPrevSlot;
    TSLink<::AUDIOSTREAM>* pNode;
    while (true) {
      TSLink<::AUDIOSTREAM>* pNextNode;
      pNode = (intptr_t)(TSLink<::AUDIOSTREAM>*)this->m_terminator.m_next > 0 ? (TSLink<::AUDIOSTREAM>*)this->m_terminator.m_next : 0;
      if (!pNode) {
        break;
      }

      pNextNode = pNode->m_prevlink;
      if (pNextNode) {
        ppPrevSlot = (TSLink<::AUDIOSTREAM>**)D2_StormNextLink(pNode, -1);
        *ppPrevSlot = pNextNode;
        pNode->m_prevlink->m_next = pNode->m_next;
        pNode->m_prevlink = 0;
        pNode->m_next = 0;
      }
    }
}

namespace Storm::Source::SFile {

// @sourcefile .\SOURCE\SFILE.CPP
// 1.14d mac: 00017278
void __fastcall SFILE_FreeArchiveRecord(D2ArchiveStrc * pArchive) {
    if (!pArchive || !pArchive->pBaseArchive) {
      if (pArchive->hFile != (HANDLE)-1 && !pArchive->bDontCloseHandle) {
        /* HANDLE hObject for CloseHandle */ CloseHandle(pArchive->hFile);
      }
      if (pArchive->pSectorBuffer) {
        SMem::SMemFree(pArchive->pSectorBuffer, ".\\SOURCE\\SFILE.CPP", 0x260, 0);
      }
      if (pArchive->pMpqHeader) {
        SMem::SMemFree(pArchive->pMpqHeader, ".\\SOURCE\\SFILE.CPP", 0x261, 0);
      }
      if (pArchive->pBlockTable) {
        SMem::SMemFree(pArchive->pBlockTable, ".\\SOURCE\\SFILE.CPP", 0x269, 0);
      }
      if (pArchive->pHashTable) {
        SMem::SMemFree(pArchive->pHashTable, ".\\SOURCE\\SFILE.CPP", 0x26a, 0);
      }
    }

    D2ArchiveStrc* pNextNode = pArchive->pPrevLink;
    if (!pNextNode) {
      return;
    }

    D2ArchiveStrc** ppPrevSlot = (D2ArchiveStrc**)D2_StormNextLink(pArchive, -1);

    *ppPrevSlot = pNextNode;
    pArchive->pPrevLink->pNext = pArchive->pNext;
    pArchive->pPrevLink = 0;
    pArchive->pNext = 0;
}

// TSLink<T>::Next and TSList<T>::IsEmpty (Storm.h): the link field holds a node only when positive.
static inline StormLinkStrc * StormLinkNext(const StormLinkStrc * pLink) {
    return (intptr_t)pLink->pNext > 0 ? (StormLinkStrc*)pLink->pNext : nullptr;
}

static inline BOOL StormListIsEmpty(const StormLinkedListStrc * pList) {
    return !StormLinkNext(&pList->head);
}

uint32_t __stdcall SFILE_BuildDefaultOpenFlags() {
    uint32_t dwFlags = 0;
    if (gnSFileDirectAccessFlags & 1) {
      dwFlags = 1;
    }
    if (gnSFileDirectAccessFlags & 2) {
      dwFlags |= 2;
    }
    if (StormListIsEmpty(&gMpqArchiveList) && !gnSFileDirectAccessFlags) {
      dwFlags |= 1;
    }

    return dwFlags;
}

} // namespace Storm::Source::SFile

// TSLinkedNode<T> with its TSLink: a record's link into its list, unlinked by its destructor.
// AUDIOSTREAM and REQUEST derive from it (SFILE.CPP's NODEDECL), so it is destroyed after their
// own destructors' bodies and VC8 gives those the C++ EH frames the original has; their unwind
// funclets call this destructor out of line.
template<class T>
struct TSLinkedNode {
    StormLinkStrc* m_prevlink; // the previous element's link, or the list's own terminator link
    intptr_t m_next; // the next element, or ~&terminator at the end

    static void operator delete(void* p) {
      Storm::Source::SMem::SMemFree(p, "delete", -1, 0);
    }

    ~TSLinkedNode() {
      StormLinkStrc* pPrev = m_prevlink;
      if (pPrev) {
        *(StormLinkStrc**)D2_StormNextLink(this, -1) = pPrev;
        m_prevlink->pNext = m_next;
        m_prevlink = 0;
        m_next = 0;
      }
    }
};

// AUDIOSTREAM: same layout as D2StormAudioStreamRec, which the rest of Storm uses.
struct AUDIOSTREAM : TSLinkedNode<AUDIOSTREAM> {
    D2MPQFileStrc* pMpqFile;
    uint32_t nWritePos;
    uint32_t dwAvgBytesPerSec;
    uint32_t nNoCleanupFlag;
    int nStreamType;
    uint32_t nBytesPastEnd;
    uint32_t nDataChunkOffset;
    uint32_t nDataChunkSize;
    uint32_t nInitialPos;
    uint32_t nCurrentPos;
    uint32_t nBytePos;
    int lVolume;
    int lPan;
    IDirectSoundBuffer* pStream;
    uint32_t nBufferSize;
    uint32_t bAllocatedStream;
    uint8_t bIs16Bit;
    uint8_t field_0x49[3];
    uint32_t nRefCount;

    ~AUDIOSTREAM();
};
static_assert(sizeof(void*) != 4 || sizeof(AUDIOSTREAM) == sizeof(D2StormAudioStreamRec), "AUDIOSTREAM is D2StormAudioStreamRec");

// REQUEST: same layout as D2StormAsyncOpStrc.
#if !defined(_WIN32) || defined(_WIN64)
// The request is the queue's D2StormAsyncOpStrc seen as itself, and that record is packed
// (Storm.h): on a 64-bit target the pointer after nStreamPos (+0x2c) sits at +0x4c there, where a
// natural layout puts it at +0x50. Packed to 4 here on every 64-bit target, Windows included, so both name the same bytes.
#pragma pack(push, 4)
#endif
struct REQUEST : TSLinkedNode<REQUEST> {
    HANDLE hCompletionEvent;
    D2MPQFileStrc* pFile;
    int nFilePos;
    uint32_t nSeekFilePos;
    int dwDueTick;
    int bUrgent;
    void* pChunkWritePtr;
    void* pReadBufferBase;
    IDirectSoundBuffer* pStream;
    uint32_t nStreamPos;
    AUDIOSTREAM* pParentStream;
    int nBytesToRead;
    uint32_t bAutoFree;
    uint32_t nChunkBytesRead;
    D2StormAsyncCompletionStrc* pCompletion;

    ~REQUEST();
};
#if !defined(_WIN32) || defined(_WIN64)
#pragma pack(pop)
#endif
static_assert(sizeof(void*) != 4 || sizeof(REQUEST) == sizeof(D2StormAsyncOpStrc), "REQUEST is D2StormAsyncOpStrc");
#if !defined(_WIN32) || defined(_WIN64)
static_assert(sizeof(REQUEST) == sizeof(D2StormAsyncOpStrc) &&
              offsetof(REQUEST, pParentStream) == offsetof(D2StormAsyncOpStrc, pParentStream) &&
              offsetof(REQUEST, pCompletion) == offsetof(D2StormAsyncOpStrc, pCompletion),
              "REQUEST is D2StormAsyncOpStrc");
#endif

namespace Storm::Source::SFile {

D2MPQFileStrc * __thiscall SFILE_AllocFileRecord(int * * ppArchive, int32_t nInsertMode, int32_t nExtraSize, uint32_t nFlags) {
    // Static local variables (originally global data)
    static char sRTTI_FILEREC_AllocTag[16] = {
    '.',
    '?',
    'A',
    'U',
    'F',
    'I',
    'L',
    'E',
    'R',
    'E',
    'C',
    '@',
    '@',
    '\x00',
    '\x00',
    '\x00'
}; D2_STATIC_GUARD(sRTTI_FILEREC_AllocTag, "Storm::Source::SFile::SFILE_AllocFileRecord::sRTTI_FILEREC_AllocTag");

    D2MPQFileStrc* ppFileRecordNew = (D2MPQFileStrc*)SMem::SMemAlloc(nExtraSize + (uint32_t)sizeof(D2MPQFileStrc), sRTTI_FILEREC_AllocTag, -2, nFlags | 8);
    D2MPQFileStrc* ppFileRecord;
    if (ppFileRecordNew) {
      ppFileRecordNew->pPrevLink = 0;
      ppFileRecordNew->pNext = 0;
      ppFileRecordNew->szFilePath = 0;
      ppFileRecordNew->hFile = (HANDLE)-1;
      ppFileRecordNew->pArchive = 0;
      ppFileRecordNew->pSectorTable = 0;
      ppFileRecordNew->pReadBuffer = 0;
      ppFileRecord = ppFileRecordNew;
    } else {
      ppFileRecord = 0;
    }
    if (nInsertMode) {
      SFILE_InsertFileRecordIntoList2((StormLinkedListStrc*)ppArchive, (int**)ppFileRecord, nInsertMode, nullptr);
    }

    return ppFileRecord;
}

// @sourcefile .\SOURCE\SFILE.CPP
// 1.14d mac: 0001737c
void __fastcall SFILE_FreeFileRecord(D2MPQFileStrc * pMPQFile) {
    D2MPQFileStrc** ppPrevSlot;
    if (pMPQFile->hFile != (HANDLE)-1) {
      /* HANDLE hObject for CloseHandle */ CloseHandle(pMPQFile->hFile);
    }
    if (pMPQFile->pArchive) {
      pMPQFile->pArchive->pLastReadFile = 0;
    }
    if (pMPQFile->pSectorTable) {
      SMem::SMemFree(pMPQFile->pSectorTable, ".\\SOURCE\\SFILE.CPP", 0x14b, 0);
    }
    if (pMPQFile->pReadBuffer) {
      SMem::SMemFree(pMPQFile->pReadBuffer, ".\\SOURCE\\SFILE.CPP", 0x14c, 0);
    }

    D2ArchiveStrc* pArchive = pMPQFile->pArchive;
    if (pArchive) {
      int* piVar1;
      piVar1 = &pArchive->nRefCount;
      (*piVar1)--;
      if (!*piVar1) {
        SFILE_FreeArchiveRecord(pArchive);
        SMem::SMemFree(pArchive, "delete", -1, 0);
      }
    }
    if (pMPQFile->szFilePath) {
      SMem::SMemFree(pMPQFile->szFilePath, ".\\SOURCE\\SFILE.CPP", 0x14e, 0);
    }

    D2MPQFileStrc* pNextNode = pMPQFile->pPrevLink;
    if (!pNextNode) {
      return;
    }

    ppPrevSlot = (D2MPQFileStrc**)D2_StormNextLink(pMPQFile, -1);
    *ppPrevSlot = pNextNode;
    pMPQFile->pPrevLink->pNext = pMPQFile->pNext;
    pMPQFile->pPrevLink = 0;
    pMPQFile->pNext = 0;
}

// Opens szDiskPath, the loose disk file SFILE_GetFileBlockEntry found in place of an archive entry. With
// dwFlags & 4 the caller gets the raw handle, otherwise a file record that wraps it. Returns 2 (opened
// from disk) or 0. SFileOpenFileEx expands it inline: the original has no out-of-line copy.
static D2_FORCEINLINE int SFILE_OpenDiskFile(char* szFileName, uint32_t dwFlags, void** phFile, char* szDiskPath) {
    HANDLE hFile = CreateFileA(szDiskPath, 0x80000000, 1, nullptr, 3, 0x8000000, nullptr);
    if (hFile != INVALID_HANDLE_VALUE) {
      if (dwFlags & 4) {
        *phFile = hFile;
      } else {
        D2MPQFileStrc* pFile = SFILE_AllocFileRecord((int**)&gSFileOpenFileList, 1, 0, 0);
        SSTR::SStrCopy(pFile->szFileName, szFileName, MAX_PATH);
        pFile->szFilePath = SSTR::SStrDup(szDiskPath);
        pFile->hFile = hFile;
        pFile->nRefCount = 1;
        pFile->bChecksumEnabled = FALSE;
        *phFile = pFile;
      }
      return 2;
    }
    return 0;
}

// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard SFileOpenFileEx (SFILE.CPP)
// 1.14d mac: 00013dd3
int __stdcall SFileOpenFileEx(D2ArchiveStrc * pArchive, char * szFileName, uint32_t dwFlags, void * * phFile) {
    // Static local variables (originally global data)
    static uint32_t gbSFileStreamCallbackPending; D2_STATIC_GUARD_BSS(gbSFileStreamCallbackPending, "Storm::Source::SFile::SFileOpenFileEx::gbSFileStreamCallbackPending");

    D2_CHECKS_BEGIN;
    if (!phFile) {
      d2Checks_ = 0;
    } else {
      *phFile = 0;
    }
    D2_CHECK(szFileName);
    D2_CHECKS_ASSUME_(szFileName);
    D2_CHECK(*szFileName != '\0');
    D2_CHECKS_ASSUME_(*szFileName != '\0');
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);

    EnterCriticalSection(&lpCriticalSection_00779068);
    SFILE_Initialize();

    D2MPQBlockEntryStrc* pBlockEntry;
    D2ArchiveStrc* pArchiveFound;
    char szDiskPath[MAX_PATH];
    int nResult = 0;
    int nFound = SFILE_GetFileBlockEntry(pArchive, szFileName, dwFlags, &pArchiveFound, &pBlockEntry, szDiskPath);
    if (nFound) {
      if (nFound == 2) {
        nResult = SFILE_OpenDiskFile(szFileName, dwFlags, phFile, szDiskPath);
      } else if (dwFlags & 4) {
        HANDLE hFile = CreateFileA(pArchiveFound->szArchivePath, 0x80000000, 1, nullptr, 3, 0x8000000, nullptr);
        nResult = hFile != INVALID_HANDLE_VALUE;
        *phFile = hFile;
        if (nResult) {
          SetFilePointer(hFile, pBlockEntry->dwFilePos, nullptr, FILE_BEGIN);
        } else {
          SErr::SErrSetLastError(2);
        }
      } else {
        char* szBaseName = szFileName;
        char* pSeparator = SSTR::SStrChrR(szBaseName, ':');
        if (pSeparator) {
          szBaseName = pSeparator + 1;
        }
        pSeparator = SSTR::SStrChrR(szBaseName, '\\');
        if (pSeparator) {
          szBaseName = pSeparator + 1;
        }

        uint32_t nDecryptKey = SFILE_Hash(3, szBaseName);
        D2MPQBlockEntryStrc* pFileBlock = pBlockEntry;
        uint32_t dwBlockFlags = pFileBlock->dwFlags;
        D2ArchiveStrc* pFileArchive = pArchiveFound;
        if (dwBlockFlags & 0x20000) {
          nDecryptKey = (pFileBlock->dwFilePos - pFileArchive->nArchiveOffset + nDecryptKey) ^ pFileBlock->dwFileSize;
        }

        uint32_t nSectorCount = (pFileBlock->dwFileSize + pFileArchive->nSectorSize - 1) / pFileArchive->nSectorSize;
        uint32_t* pSectorTable = nullptr;
        if (dwBlockFlags & 0xff00) {
          pSectorTable = (uint32_t*)SMem::SMemAlloc((nSectorCount + 1) * sizeof(uint32_t), ".\\SOURCE\\SFILE.CPP", 0x1231, 0);
        }

        D2MPQFileStrc* pFile = SFILE_AllocFileRecord((int**)&gSFileOpenFileList, 1, 0, 0);
        SSTR::SStrCopy(pFile->szFileName, szFileName, MAX_PATH);
        pFile->hFile = INVALID_HANDLE_VALUE;
        pFile->pArchive = pFileArchive;
        pFile->pBlockEntry = pFileBlock;
        pFile->nDecryptKey = nDecryptKey;
        pFile->nSectorCount = nSectorCount;
        pFile->pSectorTable = pSectorTable;
        pFile->pReadBuffer = SMem::SMemAlloc(0x1000, ".\\SOURCE\\SFILE.CPP", 0x123c, 0);
        pFile->nRefCount = 1;
        pFile->bChecksumEnabled = pFileBlock->dwCRC32 ? gbSFileStreamCallbackPending : 0;
        pFile->nChecksumState = 1;
        ++pFileArchive->nRefCount;
        *phFile = pFile;
        nResult = 1;
      }
    }

    LeaveCriticalSection(&lpCriticalSection_00779068);
    if (nResult && fpSFileOpenCallback) {
      fpSFileOpenCallback(szFileName, gpSFileOpenCallbackParam);
    }

    return nResult;
}

// 1.14d mac: 00017546
StormEventRecStrc * __thiscall SFILE_RemoveAsyncRequestFromQueue(void * pListContext, StormEventRecStrc * pNode) {
    StormEventRecStrc* pLinkRec = pNode ? pNode : (StormEventRecStrc*)&((StormLinkedListStrc*)pListContext)->head;

    StormEventRecStrc* pNextRec = (StormEventRecStrc*)(pLinkRec->link.pNext <= 0 ? 0 : pLinkRec->link.pNext);
    StormLinkStrc* pPrev = pNode->link.pPrevLink;
    if (pPrev) {
      StormLinkStrc** pPrevSlot;
      pPrevSlot = (StormLinkStrc**)D2_StormNextLink(pNode, -1);
      *pPrevSlot = pPrev;
      pNode->link.pPrevLink->pNext = pNode->link.pNext;
      pNode->link.pPrevLink = 0;
      pNode->link.pNext = 0;
    }

    SMem::SMemFree(pNode, sRTTI_EVENTREC_AllocTag, -2, 0);
    return pNextRec;
}

D2MPQFileStrc * * __thiscall SFILE_AllocFileRecord4(int * * ppArchive, int32_t nInsertMode, int32_t nExtraSize, uint32_t nFlags) {
    D2MPQFileStrc** pFileRecordNew = (D2MPQFileStrc**)SMem::SMemAlloc(nExtraSize + (uint32_t)sizeof(D2StormAudioStreamRec), sRTTI_AUDIOSTREAM_AllocTag, -2, nFlags | 8);
    D2MPQFileStrc** pFileRecord;
    if (pFileRecordNew) {
      *pFileRecordNew = 0;
      pFileRecordNew[1] = 0;
      pFileRecord = pFileRecordNew;
    } else {
      pFileRecord = 0;
    }
    if (nInsertMode) {
      SFILE_InsertFileRecordIntoList4(ppArchive, (int**)pFileRecord, nInsertMode, nullptr);
    }

    return pFileRecord;
}

// Drops one reference on an MPQ file record (ESI); at zero frees it. Nothing in 1.14d calls it.
static void SFILE_ReleaseFileRecord(D2MPQFileStrc * pFile) {
    if (pFile && !--pFile->nRefCount) {
      SFILE_FreeFileRecord(pFile);
      SMem::SMemFree(pFile, "delete", -1, 0);
    }
}

// @blizzard IssueRequest (SFILE.CPP)
static D2StormAsyncOpStrc * __stdcall SFILE_IssueRequest(D2MPQFileStrc * pMPQFile, uint32_t nFileOffset, void * pChunkWritePtr, void * pReadBufferBase, IDirectSoundBuffer * pStream, uint32_t pUserCtx2, D2StormAudioStreamRec * pParentStream, uint32_t nChunkSize, int32_t nTimeoutMs, uint32_t bUrgent, HANDLE hCompletionEvent, uint32_t bQueueImmediately, int32_t bIsLastChunk, D2StormAsyncCompletionStrc * pCompletion) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pChunkWritePtr || pStream);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), nullptr);
    D2StormAsyncOpStrc* pRequest;

    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779068);
    D2StormAsyncOpStrc* pNewNode = (D2StormAsyncOpStrc*)SMem::SMemAlloc(sizeof(D2StormAsyncOpStrc), sRTTI_REQUEST_AllocTag, -2, 8);
    if (pNewNode) {
      pNewNode->pPrevLink = 0;
      pNewNode->pNext = 0;
      pRequest = pNewNode;
    } else {
      pRequest = 0;
      pNewNode = (D2StormAsyncOpStrc*)&gSFileAsyncReqQueue.head;
    }

    D2StormAsyncOpStrc* pNextNode = (D2StormAsyncOpStrc*)pNewNode->pPrevLink;
    if (pNextNode) {
      D2StormAsyncOpStrc** pPrevSlot;
      pPrevSlot = (D2StormAsyncOpStrc**)D2_StormNextLink(pNewNode, -1);
      *pPrevSlot = pNextNode;
      pNewNode->pPrevLink->pNext = (intptr_t)pNewNode->pNext;
      pNewNode->pPrevLink = 0;
      pNewNode->pNext = 0;
    }

    StormLinkStrc* pTail = gSFileAsyncReqQueue.head.pPrevLink;
    pNewNode->pPrevLink = pTail;
    pNewNode->pNext = (D2StormAsyncOpStrc*)pTail->pNext;
    pTail->pNext = (intptr_t)pRequest;
    gSFileAsyncReqQueue.head.pPrevLink = (StormLinkStrc*)pNewNode;
    pRequest->hCompletionEvent = hCompletionEvent;
    pRequest->pFile = pMPQFile;
    pRequest->nFilePos = nFileOffset;
    if (pMPQFile->hFile == (HANDLE)-1) {
      nFileOffset = (nFileOffset >> 1) + pMPQFile->pBlockEntry->dwFilePos;
    }

    pRequest->nSeekFilePos = nFileOffset;
    DWORD dwTickNow = GetTickCount();
    pRequest->dwDueTick = dwTickNow + nTimeoutMs;
    pRequest->bUrgent = bUrgent;
    pRequest->pChunkWritePtr = pChunkWritePtr;
    pRequest->pReadBufferBase = pReadBufferBase;
    pRequest->pStream = pStream;
    pRequest->nStreamPos = pUserCtx2;
    pRequest->pParentStream = pParentStream;
    pRequest->nBytesToRead = nChunkSize;
    pRequest->bAutoFree = bQueueImmediately;
    pRequest->pCompletion = pCompletion;
    pMPQFile->nRefCount++;
    if (pParentStream) {
      pParentStream->nRefCount++;
    }

    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
    if (bIsLastChunk) {
      /* HANDLE hEvent for SetEvent */ SetEvent(ghAsyncIOEvent);
    }

    return pRequest;
}

// @blizzard SFileCloseFile (SFILE.CPP)
// 1.14d mac: 00012401
int __stdcall SFileCloseFile(D2MPQFileStrc * pMPQFile) {
    uint32_t* pRefCount;
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779068);
    int nValid = SFILE_CheckFileHandle(pMPQFile, &pMPQFile);
    D2MPQFileStrc* pObject = pMPQFile;
    if (!nValid) {
      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
      return 0;
    }

    D2MPQFileStrc* pNode = pMPQFile;
    if (!pMPQFile) {
      pNode = (D2MPQFileStrc*)&gSFileOpenFileList.head;
    }

    D2MPQFileStrc* pNext = pNode->pPrevLink;
    if (pNext) {
      D2MPQFileStrc** pPrevSlot;
      pPrevSlot = (D2MPQFileStrc**)D2_StormNextLink(pNode, -1);
      *pPrevSlot = pNext;
      pNode->pPrevLink->pNext = pNode->pNext;
      pNode->pPrevLink = 0;
      pNode->pNext = 0;
    }
    if (pMPQFile) {
      pRefCount = &pMPQFile->nRefCount;
      (*pRefCount)--;
      if (!*pRefCount) {
        SFILE_FreeFileRecord(pMPQFile);
        SMem::SMemFree(pObject, "delete", -1, 0);
      }
    }

    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
    return 1;
}

// @blizzard SFileOpenFile (SFILE.CPP)
// 1.14d mac: 00014de3
int32_t __stdcall SFileOpenFile(char * szFilename, D2MPQFileStrc * * ppFile) {
    int nResult = SFileOpenFileEx(nullptr, szFilename, SFILE_BuildDefaultOpenFlags(), (void**)ppFile);
    return nResult;
}

} // namespace Storm::Source::SFile

// Destroys an audio-stream record: releases its MPQ file (refcount +0x144) and the DirectSound buffer if owned; its TSLinkedNode base then unlinks it from the stream list.
// Provenance: 004199ca..00419a34 field accesses on the 0x50-byte stream record.
// Name from the PowerPC 1.13c Storm traceback table (AUDIOSTREAM::~AUDIOSTREAM @1001d280).
AUDIOSTREAM::~AUDIOSTREAM() {
    D2MPQFileStrc* pFile = pMpqFile;
    if (pFile && !--pFile->nRefCount) {
      Storm::Source::SFile::SFILE_FreeFileRecord(pFile);
      Storm::Source::SMem::SMemFree(pFile, "delete", -1, 0);
    }
    if (pStream && bAllocatedStream) {
      pStream->Release();
    }
}

namespace Storm::Source::SFile {

// @blizzard SFileCloseArchive (SFILE.CPP)
int __stdcall SFileCloseArchive(D2ArchiveStrc * pArchive) {
    EnterCriticalSection(&lpCriticalSection_00779068);
    D2ArchiveStrc* pObject;
    if (!SFILE_CheckArchiveHandle(pArchive, &pObject)) {
      LeaveCriticalSection(&lpCriticalSection_00779068);
      return 0;
    }
    if (pArchive) {
      if (pArchive->bDontCloseHandle) {
        D2MPQFileStrc* pFile;
        if (SFILE_CheckFileHandle(pObject->bDontCloseHandle, &pFile)) {
          SFileCloseFile(pObject->bDontCloseHandle);
        }
      } else if (pArchive->pBaseArchive) {
        D2ArchiveStrc* pBaseArchive = pObject->pBaseArchive;
        if (pBaseArchive && !--pBaseArchive->nRefCount) {
          SFILE_FreeArchiveRecord(pBaseArchive);
          SMem::SMemFree(pBaseArchive, "delete", -1, 0);
        }
      }
    }

    D2ArchiveStrc* pNode = pObject;
    if (!pObject) {
      pNode = (D2ArchiveStrc*)&gMpqArchiveList.head;
    }

    D2ArchiveStrc* pPrevLink = pNode->pPrevLink;
    if (pPrevLink) {
      D2ArchiveStrc** pRefCount;
      pRefCount = (D2ArchiveStrc**)D2_StormNextLink(pNode, -1);
      *pRefCount = pPrevLink;
      pNode->pPrevLink->pNext = pNode->pNext;
      pNode->pPrevLink = 0;
      pNode->pNext = 0;
    }
    if (pObject && !--pObject->nRefCount) {
      SFILE_FreeArchiveRecord(pObject);
      SMem::SMemFree(pObject, "delete", -1, 0);
    }

    LeaveCriticalSection(&lpCriticalSection_00779068);
    return 1;
}

// Drops one reference (nRefCount +0x4c) on pAudioStream (ESI); at zero runs SFILE_DestroyAudioStream and SMemFree.
// No call, jump or stored pointer reaches it in 1.14d (rel32 and pointer-byte scans of the image are empty); body ends at the RET 0x419bf0 before INT3 padding.
static void __stdcall SFILE_ReleaseAudioStream(D2StormAudioStreamRec * pAudioStream) {
    if (!pAudioStream) {
      return;
    }

    uint32_t* pnRefCount = &pAudioStream->nRefCount;
    (*pnRefCount)--;
    if (*pnRefCount) {
      return;
    }

    ((AUDIOSTREAM*)pAudioStream)->~AUDIOSTREAM();
    SMem::SMemFree(pAudioStream, "delete", -1, 0);
}

// CD-thread pass that issues refill requests for playing audio streams from their buffer position.
// Name from the PowerPC 1.13c Storm traceback table (static CheckAudioStreams @1001fdd0).
void __stdcall SFILE_CheckAudioStreams() {
    if (gbSFileAsyncIOShutdown) {
      return;
    }

    D2StormAudioStreamRec* pRequest;
    D2StormAudioStreamRec* iterate_delete;
    // ITERATELIST: the macro's second loop variable iterate_delete is never set here.
    for (pRequest = (D2StormAudioStreamRec*)STORMLIST_Head(&gSFileStreamRecordList), iterate_delete = nullptr; (intptr_t)pRequest > 0; iterate_delete ? (pRequest = nullptr, iterate_delete = nullptr, pRequest) : pRequest = pRequest->pNext) {
      if (pRequest->nStreamType == 3 || (pRequest->nStreamType == 2 && pRequest->pMpqFile->nFilePos >= pRequest->nDataChunkSize + pRequest->nDataChunkOffset)) {
        if (pRequest->nNoCleanupFlag) {
          pRequest->pMpqFile->nFilePos = pRequest->nDataChunkOffset;
          pRequest->nBytePos = 0;
          pRequest->nBytesPastEnd = 0;
        } else {
          int32_t nStreamPos = SFILE_GetStreamPosition(pRequest);
          if (nStreamPos == -1) {
            continue;
          }
          if (pRequest->nCurrentPos >= pRequest->nDataChunkSize) {
            pRequest->pStream->Stop();
            pRequest->nStreamType = 4;
            continue;
          }

          if ((uint32_t)(nStreamPos - pRequest->nWritePos) % pRequest->nBufferSize >= gnSFileWaveStreamBufferSize) {
            uint32_t nBytesToLock = gnSFileWaveStreamBufferSize < (pRequest->nBufferSize - pRequest->nWritePos) ? gnSFileWaveStreamBufferSize : (pRequest->nBufferSize - pRequest->nWritePos);
            DWORD nLockedBytes = nBytesToLock;
            void* pChunkBuffer = nullptr;
            if (pRequest->pStream->Lock(pRequest->nWritePos, nBytesToLock, &pChunkBuffer, &nLockedBytes, nullptr, nullptr, 0) >= 0) {
              SMem::SMemFill(pChunkBuffer, nLockedBytes, pRequest->bIs16Bit);
              pRequest->pStream->Unlock(pChunkBuffer, nLockedBytes, nullptr, 0);
              pRequest->nBytePos += nLockedBytes;
              pRequest->nBytesPastEnd += nLockedBytes;
              pRequest->nWritePos += nLockedBytes;
              if ((uint32_t)pRequest->nWritePos >= pRequest->nBufferSize) {
                pRequest->nWritePos -= pRequest->nBufferSize;
              }
            }
          }

          pRequest->nStreamType = 3;
        }
      }

      if (pRequest->nStreamType == 2) {
        int32_t nStreamPos = SFILE_GetStreamPosition(pRequest);
        if (nStreamPos != -1 && (uint32_t)(nStreamPos - pRequest->nWritePos) % pRequest->nBufferSize >= gnSFileWaveStreamBufferSize) {
          uint32_t nChunkSize = pRequest->nBufferSize - pRequest->nWritePos;
          if (gnSFileWaveStreamBufferSize < nChunkSize) {
            nChunkSize = gnSFileWaveStreamBufferSize;
          }

          D2MPQFileStrc* pFileCtx = pRequest->pMpqFile;
          uint32_t nReadOffset = pFileCtx->nFilePos;
          uint32_t nAlignRemainder = pRequest->nDataChunkSize + pRequest->nDataChunkOffset - nReadOffset;
          if (nChunkSize >= nAlignRemainder) {
            nChunkSize = nAlignRemainder;
          }
          if (gnSSystemAsyncReadSize) {
            nAlignRemainder = (pFileCtx->pArchive->nSectorSize - 1) & (nReadOffset + nChunkSize);
            if (nAlignRemainder && nAlignRemainder < nChunkSize) {
              nChunkSize -= nAlignRemainder;
            }
          }

          SFILE_IssueRequest(pFileCtx, nReadOffset, nullptr, nullptr, pRequest->pStream, pRequest->nWritePos, pRequest, nChunkSize, 0, 0, (HANDLE)0x0, 1, 0, nullptr);
          pRequest->pMpqFile->nFilePos += nChunkSize;
          pRequest->nWritePos += gnSFileWaveStreamBufferSize;
          if ((uint32_t)pRequest->nWritePos >= pRequest->nBufferSize) {
            pRequest->nWritePos -= pRequest->nBufferSize;
          }
        }
      } else if (!pRequest->nStreamType) {
        uint32_t nWritten = 0;
        uint32_t nBytesToRead = (pRequest->nBufferSize < pRequest->nDataChunkSize - pRequest->nInitialPos) ? pRequest->nBufferSize : (pRequest->nDataChunkSize - pRequest->nInitialPos);

        pRequest->pMpqFile->nFilePos = pRequest->nDataChunkOffset + pRequest->nInitialPos;
        uint32_t nRequestOrdinal = 0;
        if (gnSSystemAsyncReadSize) {
          nWritten = gnSFileWaveStreamBufferSize < nBytesToRead ? gnSFileWaveStreamBufferSize : nBytesToRead;
          D2MPQFileStrc* pFileCtx = pRequest->pMpqFile;
          uint32_t nMisalign = (pFileCtx->pArchive->nSectorSize - 1) & (pFileCtx->nFilePos + nWritten);
          if (nMisalign && nMisalign < nWritten) {
            nWritten -= nMisalign;
          }

          SFILE_IssueRequest(pFileCtx, pFileCtx->nFilePos, nullptr, nullptr, pRequest->pStream, 0, pRequest, nWritten, 0, 0, (HANDLE)0x0, 1, 0, nullptr);
          pRequest->pMpqFile->nFilePos += nWritten;
          nRequestOrdinal = 1;
        }

        while (nWritten < nBytesToRead) {
          uint32_t nThisChunk = gnSFileWaveStreamBufferSize < (nBytesToRead - nWritten) ? gnSFileWaveStreamBufferSize : (nBytesToRead - nWritten);
          SFILE_IssueRequest(pRequest->pMpqFile, pRequest->pMpqFile->nFilePos, nullptr, nullptr, pRequest->pStream, nWritten, pRequest, nThisChunk, nRequestOrdinal, 0, (HANDLE)0x0, 1, 0, nullptr);
          nRequestOrdinal++;
          pRequest->pMpqFile->nFilePos += nThisChunk;
          nWritten += gnSFileWaveStreamBufferSize;
        }

        pRequest->nStreamType = 1;
        pRequest->nWritePos = nWritten % pRequest->nBufferSize;
      }
    }
}

// Shuts down async I/O subsystem by setting gbSFileAsyncIOShutdown shutdown flag, waiting for gpCurrentAsyncIORequest to finish (10ms polling, timeout when worker thread dies), then iterating gSFileStreamRecordList.pNext linked list to unlink, decrement refcount, and free all pending async file requests. Frees file record data when refcount hits zero.
// 1.14d mac: 000131d7
BOOL __stdcall SFileDdaDestroy() {
    EnterCriticalSection(&lpCriticalSection_00779068);
    gbSFileAsyncIOShutdown = 1;
    LeaveCriticalSection(&lpCriticalSection_00779068);
    while (ghAsyncIOThread && (gpCurrentAsyncIORequest || STORMLIST_GetHead(&gSFileAsyncReqQueue))) {
      if (WaitForSingleObject(ghAsyncIOThread, 10) != WAIT_TIMEOUT) {
        break;
      }
    }

    EnterCriticalSection(&lpCriticalSection_00779068);
    AUDIOSTREAM* pStream = (AUDIOSTREAM*)gSFileStreamRecordList.head.pNext;
    if ((intptr_t)pStream > 0) {
      do {
        AUDIOSTREAM* pNext = pStream->m_next <= 0 ? nullptr : (AUDIOSTREAM*)pStream->m_next;
        STORMLIST_UnlinkNode(&gSFileStreamRecordList, pStream);
        if (!--pStream->nRefCount) {
          delete pStream;
        }
        pStream = pNext;
      } while (pStream);
    }

    g_pDirectSound = nullptr;
    gbSFileAsyncIOShutdown = 0;
    LeaveCriticalSection(&lpCriticalSection_00779068);
    return 1;
}

} // namespace Storm::Source::SFile

// The async request's destructor: drops its references to its file record (+0xc) and parent audio stream (+0x30), freeing either at zero; its TSLinkedNode base then unlinks it from its list. Provenance: 1.14d asm 0041a04a/0041a077.
REQUEST::~REQUEST() {
    D2MPQFileStrc* pRequestFile = pFile;
    if (pRequestFile && !--pRequestFile->nRefCount) {
      Storm::Source::SFile::SFILE_FreeFileRecord(pRequestFile);
      Storm::Source::SMem::SMemFree(pRequestFile, "delete", -1, 0);
    }

    AUDIOSTREAM* pStream = pParentStream;
    if (pStream && !--pStream->nRefCount) {
      pStream->~AUDIOSTREAM();
      Storm::Source::SMem::SMemFree(pStream, "delete", -1, 0);
    }
}

namespace Storm::Source::SFile {

// TSList<EVENTREC>::NewNode on the completion-event list, as SFILE_CancelRequest expands it:
// allocates a zeroed record and links it by nLinkType (the out-of-line copy is SFILE_AllocFileRecord2).
static inline StormEventRecStrc * SFILE_NewEventRecInline(uint32_t nLinkType, uint32_t nExtraBytes, uint32_t dwFlags) {
    StormEventRecStrc* pMemory = (StormEventRecStrc*)SMem::SMemAlloc(sizeof(StormEventRecStrc) + nExtraBytes, sRTTI_EVENTREC_AllocTag, -2, dwFlags | 8);
    StormEventRecStrc* pEvent;
    if (pMemory) {
      pMemory->link.pPrevLink = nullptr;
      pMemory->link.pNext = 0;
      pEvent = pMemory;
    } else {
      pEvent = nullptr;
    }
    if (nLinkType) {
      STORMLIST_LinkNode(&gSFileAudioStreamList, pEvent, nLinkType, nullptr);
    }
    return pEvent;
}

// Cancels a pending async file request. The PPC second parameter is IDirectSoundBuffer*; the Windows typing is unchanged.
// Name from the PowerPC 1.13c Storm traceback table (static CancelRequest @10020440).
// 1.14d mac: 0001228d
int __stdcall SFILE_CancelRequest(void * hFileHandle, D2MPQFileStrc * pMPQFile) {
    if (!hFileHandle && !pMPQFile) {
      return 0;
    }

    EnterCriticalSection(&lpCriticalSection_00779068);
    int nCancelled = 0;
    REQUEST* pRequest = gSFileAsyncReqQueue.head.pNext <= 0 ? nullptr : (REQUEST*)gSFileAsyncReqQueue.head.pNext;
    while ((intptr_t)pRequest > 0) {
      if ((hFileHandle && pRequest->pReadBufferBase == hFileHandle) || (pMPQFile && (D2MPQFileStrc*)pRequest->pStream == pMPQFile)) {
        nCancelled = 1;
        if (pRequest->hCompletionEvent) {
          StormEventRecStrc* pEvent = SFILE_NewEventRecInline(STORMLIST_LINK_BEFORE, 0, 0);
          pEvent->hEvent = pRequest->hCompletionEvent;
        }
        REQUEST* pNext = pRequest->m_next <= 0 ? nullptr : (REQUEST*)pRequest->m_next;
        pRequest->~REQUEST();
        SMem::SMemFree(pRequest, sRTTI_REQUEST_AllocTag, -2, 0);
        pRequest = pNext;
      } else {
        pRequest = (REQUEST*)STORMLIST_GetLink(&gSFileAsyncReqQueue, pRequest)->pNext;
      }
    }

    LeaveCriticalSection(&lpCriticalSection_00779068);
    return nCancelled;
}

void __stdcall SFILE_CheckRequests(D2ArchiveStrc * nFileHandle, uint32_t nCurrentFilePos, D2StormAsyncOpStrc * * ppReadyRequest, D2StormAsyncOpStrc * * ppTimeoutRequest, int32_t * ppMinTimeout) {
    int32_t nTimeRemaining;
    uint32_t nReadAhead;
    D2ArchiveStrc* nFileCtx;
    *ppReadyRequest = 0;
    *ppTimeoutRequest = 0;
    *ppMinTimeout = 0x7fffffff;
    uint32_t nBestSeek = -1;
    DWORD dwTickNow = GetTickCount();
    D2StormAsyncOpStrc* pRequest = (D2StormAsyncOpStrc*)(gSFileAsyncReqQueue.head.pNext <= 0 ? 0 : gSFileAsyncReqQueue.head.pNext);
    do {
      intptr_t nPrevItem;
      uint32_t nSeekDistance;
      if ((intptr_t)pRequest <= 0) {
        return;
      }
      if (!pRequest->pReadBufferBase || (nPrevItem = pRequest->pPrevLink->pPrevLink->pNext , nPrevItem <= 0) || pRequest->pReadBufferBase != ((D2StormAsyncOpStrc*)nPrevItem)->pReadBufferBase) {
        nSeekDistance = 0;
        if (!gbSFileSeekOptimization || pRequest->pParentStream) {
          *ppReadyRequest = pRequest;
          nBestSeek = nSeekDistance;
        } else {
          nFileCtx = pRequest->pFile->pArchive;
          nReadAhead = 0;
          if (nFileCtx && nCurrentFilePos > nFileCtx->nSectorSize) {
            nReadAhead = nCurrentFilePos - nFileCtx->nSectorSize;
          }
          if (nFileCtx == nFileHandle) {
            nSeekDistance = pRequest->nSeekFilePos;
            if (nSeekDistance < nReadAhead) {
              nSeekDistance += 0x8000000;
            } else {
              nSeekDistance -= nReadAhead;
            }
          } else {
            nSeekDistance = -2;
          }
          if (nSeekDistance <= nBestSeek) {
            *ppReadyRequest = pRequest;
            nBestSeek = nSeekDistance;
          }
        }

        nTimeRemaining = pRequest->dwDueTick - dwTickNow;
        if (pRequest->bUrgent && nTimeRemaining >= 1000) {
          nTimeRemaining = 1000;
        }
        if (nTimeRemaining < *ppMinTimeout) {
          *ppMinTimeout = nTimeRemaining;
          *ppTimeoutRequest = pRequest;
        }
      }

      pRequest = pRequest->pNext;
    } while (true);
}

// Async I/O worker thread (lpStartAddress for CreateThread). Main loop: process cancelled requests, select next request (priority vs normal queue), read file via SFILE_ReadFileBytes/SFILE_SyncReadFile, invoke completion callbacks, signal hCompletionEvent, and free request when done. Throttles based on gnSFileDataChunkSize/gnSFileAsyncBudgetBytesPerSec. Exits when gbAsyncIOWorkerShutdown shutdown flag is set. Updates gpCurrentAsyncIORequest during execution.
// @blizzard CdThreadProc (SFILE.CPP)
// 1.14d mac: 00015e0c
DWORD __stdcall SFILE_CdThreadProc(void * lpThreadParam) {
    D2ArchiveStrc* pLastArchive = nullptr;
    uint32_t nLastSeekPos = 0;
    DWORD dwLastTick = GetTickCount();
    while (!gbAsyncIOWorkerShutdown) {
      DWORD dwNow = GetTickCount();
      uint32_t nThrottleDelay = 0;
      if (gnSFileAsyncBudgetBytesPerSec) {
        nThrottleDelay = gnSFileDataChunkSize * 1000 / gnSFileAsyncBudgetBytesPerSec;
      }

      EnterCriticalSection(&lpCriticalSection_00779068);
      for (StormEventRecStrc* pEvent = gSFileAudioStreamList.head.pNext <= 0 ? nullptr : (StormEventRecStrc*)gSFileAudioStreamList.head.pNext; (intptr_t)pEvent > 0; ) {
        SetEvent(pEvent->hEvent);
        pEvent = SFILE_RemoveAsyncRequestFromQueue(&gSFileAudioStreamList, pEvent);
      }

      SFILE_CheckAudioStreams();
      D2StormAsyncOpStrc* pNormalRequest;
      int32_t nWaitTime;
      D2StormAsyncOpStrc* pPriorityRequest;
      SFILE_CheckRequests(pLastArchive, nLastSeekPos, &pPriorityRequest, &pNormalRequest, &nWaitTime);
      D2StormAsyncOpStrc* pRequest = pNormalRequest;
      if (!pRequest || nWaitTime > 1000) {
        D2StormAsyncOpStrc* pReady = pPriorityRequest;
        if (!pReady || dwNow - dwLastTick < nThrottleDelay) {
          LeaveCriticalSection(&lpCriticalSection_00779068);
          WaitForSingleObject(ghAsyncIOEvent, pReady ? nThrottleDelay - dwNow + dwLastTick : 250);
          continue;
        }
        pRequest = pReady;
      }

      gpCurrentAsyncIORequest = pRequest;
      dwLastTick = dwNow;
      pLastArchive = pRequest->pFile->pArchive;
      nLastSeekPos = pRequest->nSeekFilePos;
      STORMLINK_Unlink((StormLinkStrc*)pRequest);
      LeaveCriticalSection(&lpCriticalSection_00779068);
      uint8_t* pReadBuffer = (uint8_t*)gpCurrentAsyncIORequest->pChunkWritePtr;
      if (gpCurrentAsyncIORequest->pStream) {
        pReadBuffer = (uint8_t*)ghAsyncIOCompletionPort;
      }
      if (pReadBuffer) {
        if (gpCurrentAsyncIORequest->pFile->hFile == INVALID_HANDLE_VALUE) {
          gpCurrentAsyncIORequest->nChunkBytesRead = SFILE_InternalReadUnaligned(gpCurrentAsyncIORequest->pFile, pReadBuffer, gpCurrentAsyncIORequest->nBytesToRead, gpCurrentAsyncIORequest->nFilePos);
          D2MPQFileStrc* pFile = gpCurrentAsyncIORequest->pFile;
          if (pFile->bChecksumEnabled && pFile->nChecksumState == 2 && pFile->nExpectedFileSize == pFile->pBlockEntry->dwFileSize) {
            CrcBuffer(nullptr, 0, &pFile->dwComputedCRC, 4);
            gpCurrentAsyncIORequest->pFile->nChecksumState = 4;
          }
        } else {
          SFILE_SyncReadFile(pReadBuffer, gpCurrentAsyncIORequest->nBytesToRead, &gpCurrentAsyncIORequest->nChunkBytesRead, gpCurrentAsyncIORequest->nFilePos, gpCurrentAsyncIORequest->pFile);
        }
      } else {
        gpCurrentAsyncIORequest->nChunkBytesRead = 0;
      }
      if (gpCurrentAsyncIORequest->pStream) {
        if (gpCurrentAsyncIORequest->nChunkBytesRead) {
          SFILE_HandleAsyncReadError(gpCurrentAsyncIORequest);
        } else if (gpCurrentAsyncIORequest->nBytesToRead) {
          gpCurrentAsyncIORequest->pStream->Stop();
          if (gpCurrentAsyncIORequest->pParentStream) {
            gpCurrentAsyncIORequest->pParentStream->nStreamType = 4;
          }
        }
      }
      if (gpCurrentAsyncIORequest->pCompletion && gpCurrentAsyncIORequest->pCompletion->pfnComplete) {
        if (gpCurrentAsyncIORequest->pFile->bChecksumEnabled && gpCurrentAsyncIORequest->pFile->nChecksumState == 4 && gpCurrentAsyncIORequest->pFile->dwComputedCRC != gpCurrentAsyncIORequest->pFile->pBlockEntry->dwCRC32) {
          SErr::SErrDisplayError(0x85100083, gpCurrentAsyncIORequest->pFile->szFileName, -4, nullptr, 0, 1);
        }
        gpCurrentAsyncIORequest->pCompletion->pfnComplete(gpCurrentAsyncIORequest->pReadBufferBase, (uint32_t)((intptr_t)gpCurrentAsyncIORequest->pChunkWritePtr + gpCurrentAsyncIORequest->nChunkBytesRead - (intptr_t)gpCurrentAsyncIORequest->pReadBufferBase), gpCurrentAsyncIORequest->pCompletion);
      }

      HANDLE hEvent = gpCurrentAsyncIORequest->hCompletionEvent;
      EnterCriticalSection(&lpCriticalSection_00779068);
      if (gpCurrentAsyncIORequest->bAutoFree) {
        delete (REQUEST*)gpCurrentAsyncIORequest;
      }
      gpCurrentAsyncIORequest = nullptr;
      LeaveCriticalSection(&lpCriticalSection_00779068);
      if (hEvent) {
        SetEvent(hEvent);
      }
    }

    gbAsyncIOWorkerShutdown = 0;
    return 0;
}

// @blizzard CreateCdThread (SFILE.CPP)
// 1.14d mac: 00013132
void __stdcall SFILE_CreateCdThread() {
    if (ghAsyncIOThread) {
      return;
    }

    /* LPCSTR lpName for CreateEventA */ /* BOOL bInitialState for CreateEventA */ /* BOOL bManualReset for CreateEventA */ /* LPSECURITY_ATTRIBUTES lpEventAttributes for CreateEventA */ ghAsyncIOEvent = CreateEventA((LPSECURITY_ATTRIBUTES)0x0, 0, 0, (LPCSTR)0x0);
    /* LPDWORD lpThreadId for CreateThread */ /* DWORD dwCreationFlags for CreateThread */ /* LPVOID lpParameter for CreateThread */ /* LPTHREAD_START_ROUTINE lpStartAddress for CreateThread */ /* SIZE_T dwStackSize for CreateThread */ /* LPSECURITY_ATTRIBUTES lpThreadAttributes for CreateThread */ ghAsyncIOThread = CreateThread((LPSECURITY_ATTRIBUTES)0x0, 0, (LPTHREAD_START_ROUTINE)SFILE_CdThreadProc, (LPVOID)0x0, 0, (LPDWORD)&lpThreadId_00779040);
    /* int nPriority for SetThreadPriority */ /* HANDLE hThread for SetThreadPriority */ SetThreadPriority(ghAsyncIOThread, 1);
}

// Under the SFile lock, sets the urgent flag (+0x1c) of every queued Storm read request whose buffer base (+0x24, SFILE_IssueRequest) is pReadBuffer. No-op if pReadBuffer is NULL. SFILE_CheckRequests caps an urgent request's deadline at 1000 ms (0041a51a).
static void SFILE_SetRequestUrgentByBuffer(void * pReadBuffer, BOOL bUrgent) {
    D2StormAsyncOpStrc* pAsyncRequest;
    if (!pReadBuffer) {
      return;
    }

    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779068);
    D2StormAsyncOpStrc* iterate_delete;
    // ITERATELIST: the macro's second loop variable iterate_delete is never set here.
    for (pAsyncRequest = (D2StormAsyncOpStrc*)STORMLIST_Head(&gSFileAsyncReqQueue), iterate_delete = nullptr; (intptr_t)pAsyncRequest > 0; iterate_delete ? (pAsyncRequest = nullptr, iterate_delete = nullptr, pAsyncRequest) : pAsyncRequest = pAsyncRequest->pNext) {
      if (pAsyncRequest->pReadBufferBase == pReadBuffer) {
        pAsyncRequest->bUrgent = bUrgent;
      }
    }

    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
}

// Cancels async request without returning status. Validates handle (sets 0x57 if zero), then calls SFILE_CancelAsyncRequest(param1, 0). Called by ASYNCDATA_Free to silently cancel pending I/O during cleanup.
// 1.14d mac: 00012264
void __stdcall SFILE_CancelAsyncRequestNoReturn(void * nAsyncHandle) {
    D2_CHECKS_BEGIN;
    D2_CHECK(nAsyncHandle);
    D2_CHECKS_END_VOID(SErr::SErrSetLastError(0x57));
    SFILE_CancelRequest(nAsyncHandle, nullptr);
}

// Cancels all async I/O requests for a file handle. Validates handle, iterates gSFileStreamRecordList.pNext list, cancels any matching requests (including gpCurrentAsyncIORequest if active), unlinks from queue, decrements refcount, and frees when refcount hits zero. Clears file handle's async flag (offset 0x134). Returns 1 on success, 0 if handle invalid.
// 1.14d mac: 000128ed
BOOL __stdcall SFileDdaEnd(D2MPQFileStrc * hFile) {
    D2StormAudioStreamRec* pNextRequest;
    D2StormAudioStreamRec* pCurrentRequest;
    uint32_t* pRefCount;
    D2StormAudioStreamRec* pUnlinkNext;
    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779068);
    int bValidHandle = SFILE_CheckFileHandle(hFile, &hFile);
    if (!bValidHandle) {
      /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
      return 0;
    }

    D2StormAudioStreamRec** pPrevLink;
    pCurrentRequest = (D2StormAudioStreamRec*)gSFileStreamRecordList.head.pNext;
    if (gSFileStreamRecordList.head.pNext > 0) {
      do {
        pNextRequest = (intptr_t)pCurrentRequest->pNext <= 0 ? nullptr : pCurrentRequest->pNext;
        if (pCurrentRequest->pMpqFile == hFile) {
          if (gpCurrentAsyncIORequest && gpCurrentAsyncIORequest->pStream && gpCurrentAsyncIORequest->pStream == pCurrentRequest->pStream) {
            gpCurrentAsyncIORequest->pStream = 0;
          }

          SFILE_CancelRequest(nullptr, (D2MPQFileStrc*)pCurrentRequest->pStream);
          pUnlinkNext = pCurrentRequest->pPrevLink;
          if (pUnlinkNext) {
            pPrevLink = (D2StormAudioStreamRec**)D2_StormNextLink(pCurrentRequest, -1);
            *pPrevLink = pUnlinkNext;
            pCurrentRequest->pPrevLink->pNext = pCurrentRequest->pNext;
            pCurrentRequest->pPrevLink = 0;
            pCurrentRequest->pNext = 0;
          }

          pRefCount = &pCurrentRequest->nRefCount;
          (*pRefCount)--;
          if (!*pRefCount) {
            ((AUDIOSTREAM*)pCurrentRequest)->~AUDIOSTREAM();
            SMem::SMemFree(pCurrentRequest, "delete", -1, 0);
          }
        }

        pCurrentRequest = pNextRequest;
      } while (pNextRequest);
    }

    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ hFile->bStreamActive = 0;
    LeaveCriticalSection(&lpCriticalSection_00779068);
    return 1;
}

// Re-prioritises the queued Storm reads into pReadBuffer: SFILE_SetRequestUrgentByBuffer(pReadBuffer, nPriority > 0), then signals ghAsyncIOEvent if nPriority > 0. SetLastError(0x57) on a NULL buffer. Fog AsyncData passes D2AsyncData_Line0x128.pReadBuffer (+0x3c).
void __stdcall SFILE_SetRequestPriorityByBuffer(void * pReadBuffer, int nPriority) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pReadBuffer);
    D2_CHECKS_END_VOID(SErr::SErrSetLastError(0x57));
    SFILE_SetRequestUrgentByBuffer(pReadBuffer, (uint32_t)(nPriority > 0));
    if (nPriority < 1) {
      return;
    }

    /* HANDLE hEvent for SetEvent */ SetEvent(ghAsyncIOEvent);
}

// Synchronous or async file read from Storm archive - handles large files with chunked I/O
// @blizzard SFileReadFileEx2 (Storm 1.10b PPC)
// 1.14d mac: 00012ac1
int __stdcall SFileReadFileEx2(D2MPQFileStrc * pFileHandle, void * pOutputBuffer, uint32_t nBytesToRead, uint32_t * pBytesRead, LPOVERLAPPED lpOverlapped, int dwReadFlags, D2StormAsyncCompletionStrc * pCompletion) {
    if (pBytesRead) {
      *pBytesRead = 0;
    }

    D2_CHECKS_BEGIN;
    D2_CHECK(pOutputBuffer);
    D2_CHECKS_ASSUME_(pOutputBuffer);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    EnterCriticalSection(&lpCriticalSection_00779068);
    D2MPQFileStrc* pFile;
    if (!SFILE_CheckFileHandle(pFileHandle, &pFile)) {
      LeaveCriticalSection(&lpCriticalSection_00779068);
      return 0;
    }
    if (!nBytesToRead) {
      if (lpOverlapped && lpOverlapped->hEvent) {
        SetEvent(lpOverlapped->hEvent);
      }

      LeaveCriticalSection(&lpCriticalSection_00779068);
      return 1;
    }
    if (pFile->hFile != INVALID_HANDLE_VALUE && !lpOverlapped) {
      int nResult = SFILE_SyncReadFile(pOutputBuffer, nBytesToRead, pBytesRead, -1, pFile);
      LeaveCriticalSection(&lpCriticalSection_00779068);
      return nResult;
    }

    // Serve what the file's read-ahead buffer still holds.
    if (pFile->pReadBuffer && pFile->nBytesRead < pFile->nBufferSize && !lpOverlapped) {
      uint32_t nBuffered = D2_MIN(nBytesToRead, pFile->nBufferSize - pFile->nBytesRead);
      SMem::SMemCopy(pOutputBuffer, (uint8_t*)pFile->pReadBuffer + pFile->nBytesRead, nBuffered);
      pFile->nFilePos += nBuffered;
      pFile->nBytesRead += nBuffered;
      pOutputBuffer = (uint8_t*)pOutputBuffer + nBuffered;
      nBytesToRead -= nBuffered;
      if (pBytesRead) {
        *pBytesRead = nBuffered;
      }
      if (!nBytesToRead) {
        if (pFile->bChecksumEnabled && pFile->nChecksumState == 4 && pFile->dwComputedCRC != pFile->pBlockEntry->dwCRC32) {
          SErr::SErrDisplayError(0x85100083, pFile->szFileName, -4, nullptr, 0, 1);
        }

        LeaveCriticalSection(&lpCriticalSection_00779068);
        return 1;
      }
    }

    // A short synchronous read fills the read-ahead buffer up to the sector end instead.
    uint8_t* pTarget = (uint8_t*)pOutputBuffer;
    uint32_t nReadSize = nBytesToRead;
    if (!lpOverlapped) {
      uint32_t nSectorLeft = D2_MIN(0x1000, pFile->pArchive->nSectorSize - (pFile->nFilePos & (pFile->pArchive->nSectorSize - 1)));
      if (nBytesToRead < nSectorLeft) {
        pTarget = (uint8_t*)pFile->pReadBuffer;
        nReadSize = nSectorLeft;
      }
    }
    if (!nReadSize) {
      if (lpOverlapped && lpOverlapped->hEvent) {
        SetEvent(lpOverlapped->hEvent);
      }

      LeaveCriticalSection(&lpCriticalSection_00779068);
      return 1;
    }

    uint32_t nReadPos = lpOverlapped ? lpOverlapped->Offset : pFile->nFilePos;
    uint32_t nBytesAvail = 0;
    uint32_t nChunkSize = gnSFileDataChunkSize;
    if (pFile->hFile == INVALID_HANDLE_VALUE && !pFile->pArchive->nArchiveType) {
      nBytesAvail = SFILE_InternalReadUnaligned(pFile, pTarget, nReadSize, nReadPos);
      if (pFile->bChecksumEnabled && pFile->nChecksumState == 2 && pFile->nExpectedFileSize == pFile->pBlockEntry->dwFileSize) {
        CrcBuffer(nullptr, 0, &pFile->dwComputedCRC, 4);
        pFile->nChecksumState = 4;
      }
      if (lpOverlapped && lpOverlapped->hEvent) {
        SetEvent(lpOverlapped->hEvent);
      }
    } else {
      SFILE_CreateCdThread();
      D2StormAsyncOpStrc* pRequest = nullptr;
      HANDLE hEvent = lpOverlapped ? lpOverlapped->hEvent : CreateEventA(nullptr, TRUE, FALSE, nullptr);
      uint32_t nChunkCount = (nReadSize + nChunkSize - 1) / nChunkSize;
      for (uint32_t nChunk = 0; nChunk < nChunkCount; ++nChunk) {
        int bLastChunk = nChunk == nChunkCount - 1;
        uint32_t nChunkOffset = nChunk * nChunkSize;
        uint32_t nThisChunk = D2_MIN(nChunkSize, nReadSize - nChunkOffset);
        pRequest = SFILE_IssueRequest(pFile, nReadPos + nChunk * nChunkSize, pTarget + nChunkOffset, pTarget, nullptr, 0, nullptr, nThisChunk, 0x7fffffff, !lpOverlapped, bLastChunk ? hEvent : nullptr, (lpOverlapped || !bLastChunk) ? 1 : 0, bLastChunk, bLastChunk ? pCompletion : nullptr);
        if (!bLastChunk) {
          nBytesAvail += nThisChunk;
        }
      }

      LeaveCriticalSection(&lpCriticalSection_00779068);
      if (lpOverlapped) {
        return 1;
      }

      WaitForSingleObject(hEvent, INFINITE);
      EnterCriticalSection(&lpCriticalSection_00779068);
      CloseHandle(hEvent);
      nBytesAvail += pRequest->nChunkBytesRead;
      ((REQUEST*)pRequest)->~REQUEST();
      SMem::SMemFree(pRequest, "delete", -1, 0);
    }

    uint32_t nCopied = D2_MIN(nBytesToRead, nBytesAvail);
    if (pTarget != pOutputBuffer) {
      SMem::SMemCopy(pOutputBuffer, pTarget, nCopied);
      pFile->nBytesRead = nCopied;
      pFile->nBufferSize = nBytesAvail;
    }
    if (!lpOverlapped) {
      pFile->nFilePos += nCopied;
    }
    if (pBytesRead) {
      *pBytesRead += nCopied;
    }
    if (nCopied == nBytesToRead) {
      if (pFile->bChecksumEnabled && pFile->nChecksumState == 4 && pFile->dwComputedCRC != pFile->pBlockEntry->dwCRC32) {
        SErr::SErrDisplayError(0x85100083, pFile->szFileName, -4, nullptr, 0, 1);
      }

      LeaveCriticalSection(&lpCriticalSection_00779068);
      return 1;
    }

    SErr::SErrSetLastError(0x26);
    LeaveCriticalSection(&lpCriticalSection_00779068);
    return 0;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileLoadFileEx2"
// @wasnamed SFILE_LoadFile
// @basis behaviour-confirmed as part of a three-way arity lock. The 8-parameter worker (archive, filename, buffer, bytes, extrabytes, flags, callback, readflags) that both shorter members forward into: open, size, allocate size+extrabytes, read, close. SFileLoadFileEx2 is the only 8-parameter Load in the real API, and the extra 8th slot is precisely the readflags the 7-parameter caller pins to 0.
// @seealso SFileLoadFile 0041b650, SFileLoadFileEx 0041b680
// @sourcefile .\SOURCE\SFILE.CPP
// 1.14d mac: 00013c35
uint32_t __stdcall SFileLoadFileEx2(D2ArchiveStrc * pArchive, char * pFileHandle, void * * ppOutBuffer, DWORD * pdwOutSize, uint32_t nExtraPadBytes, uint32_t nSearchScope, LPOVERLAPPED nReadCtx, int nReadFlags) {
    D2_CHECKS_BEGIN;
    D2_CHECK(pFileHandle);
    D2_CHECK_BLANK(ppOutBuffer, *ppOutBuffer = 0);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (pdwOutSize) {
      *pdwOutSize = 0;
    }

    uint8_t* pAllocBuffer = 0;
    void* hFile = 0;
    if (SFileOpenFileEx(pArchive, pFileHandle, nSearchScope, &hFile)) {
      DWORD nFileSize = SFileGetFileSize((D2MPQFileStrc*)hFile, nullptr);
      pAllocBuffer = (uint8_t*)SMem::SMemAlloc(nFileSize + nExtraPadBytes, ".\\SOURCE\\SFILE.CPP", 0xfea, 0);
      if (SFileReadFileEx2((D2MPQFileStrc*)hFile, pAllocBuffer, nFileSize, nullptr, nReadCtx, nReadFlags, nullptr)) {
        if (nExtraPadBytes) {
          SMem::SMemZero(pAllocBuffer + nFileSize, nExtraPadBytes);
        }
        *ppOutBuffer = pAllocBuffer;
        if (pdwOutSize) {
          *pdwOutSize = nFileSize;
        }
      } else if (pAllocBuffer) {
        SMem::SMemFree(pAllocBuffer, ".\\SOURCE\\SFILE.CPP", 0x1000, 0);
      }
    }
    if (hFile) {
      SFileCloseFile((D2MPQFileStrc*)hFile);
    }

    return *ppOutBuffer != 0;
}

// @blizzard SFileReadFile (SFILE.CPP)
int __stdcall SFileReadFile(D2MPQFileStrc * pMPQFile, void * pOutputBuffer, uint32_t nBytesToRead, uint32_t * pnSize, LPOVERLAPPED pAsyncReadCtx) {
    int nResult = SFileReadFileEx2(pMPQFile, pOutputBuffer, nBytesToRead, pnSize, pAsyncReadCtx, 0, nullptr);
    return nResult;
}

// Load MPQ attributes from (attributes) file in archive
// @sourcefile .\SOURCE\SFILE.CPP
// Reads the archive's (attributes) file for SFILE_s_OpenArchive.
// Name from the PowerPC 1.13c Storm traceback table (static ReadAdditionalAttributes @10020670).
static int __stdcall SFILE_ReadAdditionalAttributes(D2ArchiveStrc * pArchive, D2MPQBlockEntryStrc * pBlockTable, uint32_t nNumEntries) {
    int bResult = 0;
    D2MPQFileStrc* pMpqFile;
    if (SFileOpenFileEx(pArchive, "(attributes)", 0, (void**)&pMpqFile)) {
      DWORD nAttrFileSize = SFileGetFileSize(pMpqFile, nullptr);
      uint8_t* pAttrData = (uint8_t*)SMem::SMemAlloc(nAttrFileSize, ".\\SOURCE\\SFILE.CPP", 0x583, 0);
      if (SFileReadFile(pMpqFile, pAttrData, nAttrFileSize, nullptr, nullptr)) {
        // A version dword, the flags of the tables present, then one table per flag with an entry per block.
        uint32_t nExpectedSize = 8;
        if (nAttrFileSize >= nExpectedSize) {
          uint32_t nAttrFlags = ((uint32_t*)pAttrData)[1];
          uint8_t* pCursor = pAttrData + 8;
          uint32_t bHasCrc = nAttrFlags & 1;
          if (nAttrFlags & 1) {
            nExpectedSize += nNumEntries * sizeof(uint32_t);
          }
          uint32_t bHasFileTime = nAttrFlags & 2;
          if (bHasFileTime) {
            nExpectedSize += nNumEntries * sizeof(FILETIME);
          }
          uint32_t bHasMd5 = nAttrFlags & 4;
          if (bHasMd5) {
            nExpectedSize += nNumEntries * sizeof(pBlockTable->abMD5);
          }
          if (nAttrFileSize == nExpectedSize) {
            if (bHasCrc) {
              for (uint32_t nBlock = 0; nBlock < nNumEntries; ++nBlock, pCursor += sizeof(uint32_t)) {
                pBlockTable[nBlock].dwCRC32 = *(uint32_t*)pCursor;
              }
            }
            if (bHasFileTime) {
              for (uint32_t nBlock = 0; nBlock < nNumEntries; ++nBlock, pCursor += sizeof(FILETIME)) {
                pBlockTable[nBlock].ftFileTime = *(FILETIME*)pCursor;
              }
            }
            if (bHasMd5) {
              for (uint32_t nBlock = 0; nBlock < nNumEntries; ++nBlock, pCursor += sizeof(pBlockTable->abMD5)) {
                uint32_t* pDigest = (uint32_t*)pBlockTable[nBlock].abMD5;
                const uint32_t* pSource = (const uint32_t*)pCursor;
                pDigest[0] = pSource[0];
                pDigest[1] = pSource[1];
                pDigest[2] = pSource[2];
                pDigest[3] = pSource[3];
              }
            }

            bResult = 1;
          }
        }
      }
      if (pAttrData) {
        SMem::SMemFree(pAttrData, ".\\SOURCE\\SFILE.CPP", 0x5aa, 0);
      }

      SFileCloseFile(pMpqFile);
    }

    return bResult;
}

// @blizzard FindChunk (SFILE.CPP)
// 1.14d mac: 00013080
static uint32_t SFILE_FindChunk(int32_t nChunkId, D2MPQFileStrc * pMPQFile, int * pnChunkSize) {
    DWORD nSeekPos;
    D2FileChunkHeaderStrc sChunkHeader;
    int bReadOk = SFileReadFile(pMPQFile, &sChunkHeader, 8, nullptr, (LPOVERLAPPED)0x0);
    while (true) {
      if (!bReadOk) {
        return 0;
      }
      if (sChunkHeader.nChunkId == nChunkId) {
        break;
      }

      nSeekPos = SFileSetFilePointer(pMPQFile, sChunkHeader.nChunkSize, nullptr, 1);
      if (nSeekPos == -1) {
        return 0;
      }

      bReadOk = SFileReadFile(pMPQFile, &sChunkHeader, 8, nullptr, (LPOVERLAPPED)0x0);
    }

    *pnChunkSize = sChunkHeader.nChunkSize;
    nSeekPos = SFileSetFilePointer(pMPQFile, 0, nullptr, 1);
    pnChunkSize[1] = nSeekPos;
    return (uint32_t)(nSeekPos != -1);
}

// Open wave file as audio stream from MPQ archive. Parses RIFF/WAVE headers, allocates audio buffer, initializes DirectSound stream with frequency/channels settings. Starts async IO thread. Returns 1 on success, 0 on failure.
// @sourcefile .\SOURCE\SFILE.CPP
// 1.14d mac: 00012465
// The start of a RIFF WAVE file; SFileDdaBeginEx reads only the RIFF part.
struct SFileWaveRiffHeader {
    uint32_t dwRiffTag;
    uint32_t dwRiffSize;
    uint32_t dwWaveTag;
    uint32_t dwChunkTag;
    uint32_t dwChunkSize;
};

BOOL __stdcall SFileDdaBeginEx(D2MPQFileStrc * hFile, uint32_t dwBufferBytes, uint32_t dwFlags, uint32_t dwInitialPos, int32_t lVolume, int32_t lPan, IDirectSoundBuffer * lpDSB) {
    D2_CHECKS_BEGIN;
    D2_CHECK(dwBufferBytes);
    D2_CHECKS_ASSUME_(dwBufferBytes);
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);
    if (!g_pDirectSound) {
      SErr::SErrSetLastError(0x85100071);
      return 0;
    }

    EnterCriticalSection(&lpCriticalSection_00779068);
    D2MPQFileStrc* pValidatedFile;
    if (!SFILE_CheckFileHandle(hFile, &pValidatedFile)) {
      LeaveCriticalSection(&lpCriticalSection_00779068);
      return 0;
    }
    if (pValidatedFile->bStreamActive) {
      SFileDdaEnd(hFile);
    }
    if (!((gnSFileDirectAccessFlags | dwFlags) & 1) && (pValidatedFile->hFile != INVALID_HANDLE_VALUE || !pValidatedFile->pArchive)) {
      SErr::SErrSetLastError(0x8510006f);
      LeaveCriticalSection(&lpCriticalSection_00779068);
      return 0;
    }
    if (!gnSSystemWaveBufferSize) {
      gnSSystemWaveBufferSize = 0x4000;
    }
    gnSFileWaveStreamBufferSize = gnSSystemWaveBufferSize;
    if (!ghAsyncIOCompletionPort) {
      ghAsyncIOCompletionPort = SMem::SMemAlloc(gnSFileWaveStreamBufferSize, ".\\SOURCE\\SFILE.CPP", 0xc5d, 0);
    }
    if (pValidatedFile->pArchive) {
      if (pValidatedFile->pArchive->nArchiveType == 0 || pValidatedFile->pArchive->nArchiveType == 1) {
        pValidatedFile->pArchive->nArchiveType = 2;
      }
    }
    LeaveCriticalSection(&lpCriticalSection_00779068);

    uint32_t nAlignRemainder = (gnSFileWaveStreamBufferSize - 1) & dwBufferBytes;
    if (nAlignRemainder) {
      dwBufferBytes += gnSFileWaveStreamBufferSize - nAlignRemainder;
    }
    if (dwBufferBytes < gnSFileWaveStreamBufferSize * 2) {
      dwBufferBytes = gnSFileWaveStreamBufferSize * 2;
    }

    SFileSetFilePointer(hFile, 0, nullptr, 0);
    SFileWaveRiffHeader sRiffHeader;
    if (SFileReadFileEx2(hFile, &sRiffHeader, offsetof(SFileWaveRiffHeader, dwChunkTag), nullptr, nullptr, 0, nullptr) && sRiffHeader.dwRiffTag == 0x46464952 && sRiffHeader.dwWaveTag == 0x45564157) {
      int anChunkInfo[2] = {0, 0};
      if (SFILE_FindChunk(0x20746d66, hFile, anChunkInfo) && (uint32_t)anChunkInfo[0] >= sizeof(PCMWAVEFORMAT)) {
        WAVEFORMATEX sWaveFormat;
        {
          PCMWAVEFORMAT sFmtChunk;
          int nFmtSize = anChunkInfo[0];
          if (!SFileReadFileEx2(hFile, &sFmtChunk, sizeof(sFmtChunk), nullptr, nullptr, 0, nullptr)
            || SFileSetFilePointer(hFile, nFmtSize - sizeof(sFmtChunk), nullptr, 1) == -1) {
            SErr::SErrSetLastError(0xd);
            return 0;
          }
          sWaveFormat.wFormatTag = sFmtChunk.wf.wFormatTag;
          sWaveFormat.nChannels = sFmtChunk.wf.nChannels;
          sWaveFormat.nSamplesPerSec = sFmtChunk.wf.nSamplesPerSec;
          sWaveFormat.nAvgBytesPerSec = sFmtChunk.wf.nAvgBytesPerSec;
          sWaveFormat.nBlockAlign = sFmtChunk.wf.nBlockAlign;
          sWaveFormat.wBitsPerSample = sFmtChunk.wBitsPerSample;
          sWaveFormat.cbSize = 0;
          if (!SFILE_FindChunk(0x61746164, hFile, anChunkInfo)) {
            SErr::SErrSetLastError(0xd);
            return 0;
          }
        }
        {
          if (dwInitialPos) {
            dwInitialPos %= anChunkInfo[0];
          }
          uint32_t nStartPos = dwInitialPos;
          BOOL bAllocatedStream = !lpDSB;
          if (bAllocatedStream) {
            DSBUFFERDESC sBufferDesc;
            SMem::SMemZero(&sBufferDesc, sizeof(sBufferDesc));
            sBufferDesc.dwSize = sizeof(sBufferDesc);
            sBufferDesc.dwFlags = 0x80;
            if (dwFlags & 0x20) {
              sBufferDesc.dwFlags = 0xa0;
            }
            if (dwFlags & 0x40) {
              sBufferDesc.dwFlags |= 0x40;
            }
            sBufferDesc.dwBufferBytes = dwBufferBytes;
            sBufferDesc.lpwfxFormat = &sWaveFormat;
            g_pDirectSound->CreateSoundBuffer(&sBufferDesc, (void**)&lpDSB, nullptr);
            if (!lpDSB) {
              return 0;
            }
          }
          if (lVolume && lVolume != 0x7fffffff) {
            lpDSB->SetVolume(lVolume);
          }
          if (lPan && lPan != 0x7fffffff) {
            lpDSB->SetPan(lPan);
          }

          EnterCriticalSection(&lpCriticalSection_00779068);
          D2StormAudioStreamRec* pAudioStreamRec = (D2StormAudioStreamRec*)SFILE_AllocFileRecord4((int**)&gSFileStreamRecordList, 2, 0, 0);
          pAudioStreamRec->pMpqFile = pValidatedFile;
          pAudioStreamRec->nBufferSize = dwBufferBytes;
          pAudioStreamRec->dwAvgBytesPerSec = sWaveFormat.nAvgBytesPerSec;
          pAudioStreamRec->nNoCleanupFlag = dwFlags >> 18 & 1;
          pAudioStreamRec->nDataChunkOffset = anChunkInfo[1];
          pAudioStreamRec->nDataChunkSize = anChunkInfo[0];
          pAudioStreamRec->lVolume = lVolume;
          pAudioStreamRec->lPan = lPan;
          pAudioStreamRec->nStreamType = 0;
          pAudioStreamRec->nInitialPos = nStartPos;
          pAudioStreamRec->nCurrentPos = nStartPos;
          pAudioStreamRec->nBytePos = nStartPos;
          pAudioStreamRec->pStream = lpDSB;
          pAudioStreamRec->bAllocatedStream = bAllocatedStream;
          pAudioStreamRec->bIs16Bit = sWaveFormat.wBitsPerSample == 8 ? 0x80 : 0;
          pAudioStreamRec->nRefCount = 1;
          pValidatedFile->nRefCount++;
          lpDSB->SetCurrentPosition(0);
          pValidatedFile->bStreamActive = 1;
          LeaveCriticalSection(&lpCriticalSection_00779068);
          SFILE_CreateCdThread();
          SetEvent(ghAsyncIOEvent);
          return 1;
        }
      }
    }

    SErr::SErrSetLastError(0xd);
    return 0;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileLoadFile"
// @wasnamed SFILE_LoadFileToMemory
// @basis behaviour-confirmed as part of a three-way arity lock. The real API has exactly one 5/7/8-parameter family: SFileLoadFile(filename, buffer, bytes, extrabytes, callback) = 5, SFileLoadFileEx(archive, filename, buffer, bytes, extrabytes, flags, callback) = 7, SFileLoadFileEx2(... , readflags) = 8. This is the 5-parameter member; it forwards to the 8-parameter worker with archive = NULL, flags = SFILE_BuildDefaultOpenFlags() and readflags = 0, which is exactly the set of defaults the 5-parameter signature implies. Note its first parameter is the FILENAME - it is currently mistyped D2ArchiveStrc *, and lands in the worker's filename slot.
// @seealso SFileLoadFileEx 0041b680, SFileLoadFileEx2 0041af60
uint32_t __stdcall SFileLoadFile(char * pArchive, void * * ppOutBuffer, DWORD * pdwOutSize, uint32_t nSize, LPOVERLAPPED nReadCtx) {
    uint32_t nOpenFlags = SFileLoadFileEx2(nullptr, pArchive, ppOutBuffer, pdwOutSize, nSize, SFILE_BuildDefaultOpenFlags(), nReadCtx, 0);
    return nOpenFlags;
}

// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileLoadFileEx"
// @wasnamed SFILE_LoadFileToMemory2
// @basis behaviour-confirmed as part of a three-way arity lock. 7 parameters, positionally identical to SFileLoadFileEx(archive, filename, buffer, bytes, extrabytes, flags, callback); the body forwards them unchanged to the 8-parameter worker with readflags = 0, which is exactly what distinguishes Ex from Ex2.
// @seealso SFileLoadFile 0041b650, SFileLoadFileEx2 0041af60
// 1.14d mac: 00013d8b
uint32_t __stdcall SFileLoadFileEx(D2ArchiveStrc * pArchive, char * pFileHandle, void * * ppOutBuffer, DWORD * pdwOutSize, uint32_t nExtraPadBytes, uint32_t nSearchScope, LPOVERLAPPED nReadCtx) {
    uint32_t nResult = SFileLoadFileEx2(pArchive, pFileHandle, ppOutBuffer, pdwOutSize, nExtraPadBytes, nSearchScope, nReadCtx, 0);
    return nResult;
}

// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard s_OpenArchive (SFILE.CPP, Storm 1.10b PPC)
// 1.14d mac: 000145e7
int __fastcall SFILE_s_OpenArchive(D2ArchiveStrc * ppArchive, uint32_t nFlags, int32_t bAllowEmpty, D2ArchiveStrc * * ppArchiveOut) {
    uint8_t* pScanBuffer = (uint8_t*)SMem::SMemAlloc(0x1000, ".\\SOURCE\\SFILE.CPP", 0x10c2, 0);
    uint32_t nBufferStart = 0;
    uint32_t nBufferSize = 0;
    for (;;) {
      if (ppArchive->nArchiveOffset >= nBufferStart + nBufferSize) {
        nBufferStart = ppArchive->nArchiveOffset;
        SetFilePointer(ppArchive->hFile, ppArchive->nArchiveOffset, nullptr, FILE_BEGIN);
        DWORD nBytesRead = 0;
        ReadFile(ppArchive->hFile, pScanBuffer, 0x1000, &nBytesRead, nullptr);
        if (nBytesRead < sizeof(D2MPQHeaderStrc) || ppArchive->nArchiveOffset + sizeof(D2MPQHeaderStrc) >= ppArchive->nArchiveFileSize) {
          SFILE_FreeArchiveRecord(ppArchive);
          SMem::SMemFree(ppArchive, "delete", -1, 0);
          SErr::SErrSetLastError(0x8510006c);
          SMem::SMemFree(pScanBuffer, ".\\SOURCE\\SFILE.CPP", 0x10df, 0);
          return 0;
        }
        nBufferSize = nBytesRead;
      }
      SMem::SMemCopy(ppArchive->pMpqHeader, pScanBuffer + ppArchive->nArchiveOffset - nBufferStart, sizeof(D2MPQHeaderStrc));
      if (ppArchive->pMpqHeader->dwMagic == 0x1a51504d && ppArchive->pMpqHeader->dwHeaderSize >= sizeof(D2MPQHeaderStrc)) {
        break;
      }
      ppArchive->nArchiveOffset += 0x200;
    }
    SMem::SMemFree(pScanBuffer, ".\\SOURCE\\SFILE.CPP", 0x1106, 0);

    ppArchive->nSectorSize = 0x200 << D2_SHIFT_COUNT(ppArchive->pMpqHeader->wSectorSizeShift);
    ppArchive->pSectorBuffer = SMem::SMemAlloc(ppArchive->nSectorSize, ".\\SOURCE\\SFILE.CPP", 0x110b, 0);
    ppArchive->pHashTable = (D2MPQHashEntryStrc*)SMem::SMemAlloc(ppArchive->pMpqHeader->dwHashTableSize * sizeof(D2MPQHashEntryStrc), ".\\SOURCE\\SFILE.CPP", 0x1114, 0);
    DWORD nBytesRead;
    SFILE_ReadFileChecked(ppArchive->pMpqHeader->dwHashTablePos + ppArchive->nArchiveOffset, (int32_t*)&ppArchive->nFilePos, ppArchive->hFile, ppArchive->pHashTable, ppArchive->pMpqHeader->dwHashTableSize * sizeof(D2MPQHashEntryStrc), &nBytesRead, ppArchive->szArchivePath);
    SFILE_Decrypt(&ppArchive->pHashTable->dwHashA, ppArchive->pMpqHeader->dwHashTableSize * sizeof(D2MPQHashEntryStrc), SFILE_Hash(3, "(hash table)"));
    ppArchive->pBlockTable = (D2MPQBlockEntryStrc*)SMem::SMemAlloc(ppArchive->pMpqHeader->dwBlockTableSize * sizeof(D2MPQBlockEntryStrc), ".\\SOURCE\\SFILE.CPP", 0x1133, 0);
    SFILE_ReadFileChecked(ppArchive->pMpqHeader->dwBlockTablePos + ppArchive->nArchiveOffset, (int32_t*)&ppArchive->nFilePos, ppArchive->hFile, ppArchive->pBlockTable, ppArchive->pMpqHeader->dwBlockTableSize << 4, &nBytesRead, ppArchive->szArchivePath);
    SFILE_Decrypt(&ppArchive->pBlockTable->dwFilePos, ppArchive->pMpqHeader->dwBlockTableSize << 4, SFILE_Hash(3, "(block table)"));
    SFILE_ShiftSectorTable(ppArchive->pBlockTable, ppArchive->pMpqHeader->dwBlockTableSize);
    if (ppArchive->nArchiveOffset) {
      for (uint32_t nBlock = 0; nBlock < ppArchive->pMpqHeader->dwBlockTableSize; ++nBlock) {
        if (ppArchive->pBlockTable[nBlock].dwFilePos) {
          ppArchive->pBlockTable[nBlock].dwFilePos += ppArchive->nArchiveOffset;
        }
      }
    }

    D2ArchiveStrc* pInsertBefore;
    for (pInsertBefore = (D2ArchiveStrc*)STORMLIST_GetHead(&gMpqArchiveList); pInsertBefore;
         pInsertBefore = (intptr_t)pInsertBefore->pNext > 0 ? pInsertBefore->pNext : nullptr) {
      if ((intptr_t)pInsertBefore->pMpqFileRecord <= (intptr_t)ppArchive->pMpqFileRecord) {
        break;
      }
    }
    STORMLIST_LinkNode(&gMpqArchiveList, ppArchive, STORMLIST_LINK_BEFORE, pInsertBefore);
    if (ppArchive->nArchiveType) {
      SFILE_CreateCdThread();
    } else if ((nFlags & 1) && !bAllowEmpty) {
      SFileCloseArchive(ppArchive);
      SErr::SErrSetLastError(0xf);
      return 0;
    }

    *ppArchiveOut = ppArchive;
    LeaveCriticalSection(&lpCriticalSection_00779068);
    SFILE_ReadAdditionalAttributes(ppArchive, ppArchive->pBlockTable, ppArchive->pMpqHeader->dwBlockTableSize);
    EnterCriticalSection(&lpCriticalSection_00779068);
    return 1;
}

// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard SFileOpenArchive (SFILE.CPP)
int __stdcall SFileOpenArchive(char * szArchiveName, int * pUserData, uint32_t nFlags, D2ArchiveStrc * * ppArchive) {
    BOOL bIsCdrom;
    HANDLE hFile;
    D2ArchiveStrc* pNewArchive;
    D2MPQHeaderStrc* pHeaderBuf;
    DWORD DVar1;
    int bOpened;
    D2ArchiveStrc* pArchive;
    char szFullPath[260];
    D2_CHECKS_BEGIN;
    D2_CHECK_ELSE_BLANK(ppArchive, *ppArchive = 0);
    D2_CHECK(szArchiveName);
    D2_CHECKS_ASSUME_(szArchiveName);
    D2_CHECK(*szArchiveName != '\0');
    D2_CHECKS_ASSUME_(*szArchiveName != '\0');
    D2_CHECKS_END(SErr::SErrSetLastError(0x57), 0);

    /* LPCRITICAL_SECTION lpCriticalSection for EnterCriticalSection */ EnterCriticalSection(&lpCriticalSection_00779068);
    SFILE_Initialize();
    SSTR::SStrCopy(szFullPath, szArchiveName, 0x104);
    szFullPath[0x103] = '\0';
    uint32_t dwFileAttribs;
    dwFileAttribs = SFILE_CheckFileExists(szFullPath);
    if (!dwFileAttribs) {
      char* pDriveSep;
      if (*szArchiveName != '\\') {
        pDriveSep = strstr(szArchiveName, ":\\");
        if (!pDriveSep) {
          pDriveSep = strstr(szArchiveName, "\\\\");
          if (!pDriveSep) {
            SFILE_ConvertRelativePathName(0, szArchiveName, szFullPath);
            goto open_archive_file;
          }
        }
      }

      SSTR::SStrCopy(szFullPath, szArchiveName, 0x104);
    }

    open_archive_file:
    bIsCdrom = SFILE_CheckForCdRom(szFullPath);
    if (!(nFlags & 1) || bIsCdrom) {
      /* HANDLE hTemplateFile for CreateFileA */ /* DWORD dwFlagsAndAttributes for CreateFileA */ /* DWORD dwCreationDisposition for CreateFileA */ /* LPSECURITY_ATTRIBUTES lpSecurityAttributes for CreateFileA */ /* DWORD dwShareMode for CreateFileA */ /* DWORD dwDesiredAccess for CreateFileA */ /* LPCSTR lpFileName for CreateFileA */ hFile = CreateFileA(szFullPath, 0x80000000, 1, (LPSECURITY_ATTRIBUTES)0x0, 3, 0, (HANDLE)0x0);
      if (hFile != (HANDLE)-1) {
        pNewArchive = (D2ArchiveStrc*)SMem::SMemAlloc(sizeof(D2ArchiveStrc), sRTTI_ARCHIVEREC_AllocTag, -2, 8);
        if (pNewArchive) {
          pNewArchive->pPrevLink = 0;
          pNewArchive->pNext = 0;
          pArchive = pNewArchive;
        } else {
          pArchive = 0;
        }

        SSTR::SStrCopy(pArchive->szArchivePath, szFullPath, 0x104);
        pArchive->hFile = hFile;
        pArchive->nArchiveType = bIsCdrom ? 3 : 0;
        pArchive->pMpqFileRecord = (D2MPQFileStrc*)pUserData;
        pArchive->nRefCount = 1;
        if (bIsCdrom) {
          pArchive->nArchiveType = 3;
        } else {
          pArchive->nArchiveType = (uint8_t)nFlags >> 1 & 1;
        }

        pArchive->nFlags = nFlags >> 2 & 1;
        pHeaderBuf = (D2MPQHeaderStrc*)SMem::SMemAlloc(sizeof(D2MPQHeaderStrc), ".\\SOURCE\\SFILE.CPP", 0x1052, 0);
        /* LPDWORD lpFileSizeHigh for GetFileSize */ /* HANDLE hFile for GetFileSize */ pArchive->pMpqHeader = pHeaderBuf;
        pArchive->nArchiveOffset = 0;
        DVar1 = GetFileSize(hFile, (LPDWORD)0x0);
        pArchive->nArchiveFileSize = DVar1;
        pArchive->nPriority = 0;
        bOpened = SFILE_s_OpenArchive(pArchive, nFlags, bIsCdrom, ppArchive);
        /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
        return bOpened;
      }
    } else {
      SErr::SErrSetLastError(0xf);
    }

    /* LPCRITICAL_SECTION lpCriticalSection for LeaveCriticalSection */ LeaveCriticalSection(&lpCriticalSection_00779068);
    return 0;
}

void StaticInit_gMpqArchiveList() {
    gMpqArchiveList.head.pNext = ~(uintptr_t)&gMpqArchiveList.head;
    atexit(StaticFini_gMpqArchiveList);
}

void StaticInit_gSFileAsyncReqQueue() {
    gSFileAsyncReqQueue.head.pNext = ~(uintptr_t)&gSFileAsyncReqQueue.head;
    atexit(StaticFini_gSFileAsyncReqQueue);
}

void StaticInit_CriticalSection_00779068() {
    InitializeCriticalSection(&lpCriticalSection_00779068);
    atexit(StaticFini_CriticalSection_00779068);
}

void StaticInit_gSFileOpenFileList() {
    gSFileOpenFileList.head.pNext = ~(uintptr_t)&gSFileOpenFileList.head;
    atexit(StaticFini_gSFileOpenFileList);
}

void StaticInit_gSFileAudioStreamList() {
    gSFileAudioStreamList.head.pNext = ~(uintptr_t)&gSFileAudioStreamList.head;
    atexit(StaticFini_gSFileAudioStreamList);
}

void StaticInit_gSFileStreamRecordList() {
    gSFileStreamRecordList.head.pNext = ~(uintptr_t)&gSFileStreamRecordList.head;
    atexit(StaticFini_gSFileStreamRecordList);
}

void StaticInit_CriticalSection_00779080() {
    InitializeCriticalSection(&lpCriticalSection_00779080);
    atexit(StaticFini_CriticalSection_00779080);
}

void StaticFini_CriticalSection_00779068() {
    DeleteCriticalSection(&lpCriticalSection_00779068);
}

void StaticFini_CriticalSection_00779080() {
    DeleteCriticalSection(&lpCriticalSection_00779080);
}

// Runs at exit: removes every element from the open MPQ archive list gMpqArchiveList, then unlinks the list head itself.
void StaticFini_gMpqArchiveList() {
    StormLinkStrc** pNextLink;
    ((TSList<::ARCHIVEREC, TSGetLink<::ARCHIVEREC>>*)&gMpqArchiveList)->UnlinkAll();
    if (!gMpqArchiveList.head.pPrevLink) {
      return;
    }

    pNextLink = (StormLinkStrc**)D2_StormNextLink(&gMpqArchiveList.head, -1);
    *pNextLink = gMpqArchiveList.head.pPrevLink;
    gMpqArchiveList.head.pPrevLink->pNext = gMpqArchiveList.head.pNext;
    gMpqArchiveList.head.pPrevLink = 0;
    gMpqArchiveList.head.pNext = 0;
}

// Runs at exit: removes every element from the async file request queue gSFileAsyncReqQueue, then unlinks the list head itself.
void StaticFini_gSFileAsyncReqQueue() {
    StormLinkStrc** pNextLink;
    ((TSList<::REQUEST, TSGetLink<::REQUEST>>*)&gSFileAsyncReqQueue)->UnlinkAll();
    if (!gSFileAsyncReqQueue.head.pPrevLink) {
      return;
    }

    pNextLink = (StormLinkStrc**)D2_StormNextLink(&gSFileAsyncReqQueue.head, -1);
    *pNextLink = gSFileAsyncReqQueue.head.pPrevLink;
    gSFileAsyncReqQueue.head.pPrevLink->pNext = gSFileAsyncReqQueue.head.pNext;
    gSFileAsyncReqQueue.head.pPrevLink = 0;
    gSFileAsyncReqQueue.head.pNext = 0;
}

// Runs at exit: removes every element from the open file list gSFileOpenFileList, then unlinks the list head itself.
void StaticFini_gSFileOpenFileList() {
    StormLinkStrc** pNextLink;
    ((TSList<::FILEREC, TSGetLink<::FILEREC>>*)&gSFileOpenFileList)->UnlinkAll();
    if (!gSFileOpenFileList.head.pPrevLink) {
      return;
    }

    pNextLink = (StormLinkStrc**)D2_StormNextLink(&gSFileOpenFileList.head, -1);
    *pNextLink = gSFileOpenFileList.head.pPrevLink;
    gSFileOpenFileList.head.pPrevLink->pNext = gSFileOpenFileList.head.pNext;
    gSFileOpenFileList.head.pPrevLink = 0;
    gSFileOpenFileList.head.pNext = 0;
}

// Runs at exit: removes every element from the audio stream list gSFileAudioStreamList, then unlinks the list head itself.
void StaticFini_gSFileAudioStreamList() {
    StormLinkStrc** pNextLink;
    ((TSList<::EVENTREC, TSGetLink<::EVENTREC>>*)&gSFileAudioStreamList)->UnlinkAll();
    if (!gSFileAudioStreamList.head.pPrevLink) {
      return;
    }

    pNextLink = (StormLinkStrc**)D2_StormNextLink(&gSFileAudioStreamList.head, -1);
    *pNextLink = gSFileAudioStreamList.head.pPrevLink;
    gSFileAudioStreamList.head.pPrevLink->pNext = gSFileAudioStreamList.head.pNext;
    gSFileAudioStreamList.head.pPrevLink = 0;
    gSFileAudioStreamList.head.pNext = 0;
}

// Runs at exit: removes every element from the stream record list gSFileStreamRecordList, then unlinks the list head itself.
void StaticFini_gSFileStreamRecordList() {
    StormLinkStrc** pNextLink;
    ((TSList<::AUDIOSTREAM, TSGetLink<::AUDIOSTREAM>>*)&gSFileStreamRecordList)->UnlinkAll();
    if (!gSFileStreamRecordList.head.pPrevLink) {
      return;
    }

    pNextLink = (StormLinkStrc**)D2_StormNextLink(&gSFileStreamRecordList.head, -1);
    *pNextLink = gSFileStreamRecordList.head.pPrevLink;
    gSFileStreamRecordList.head.pPrevLink->pNext = gSFileStreamRecordList.head.pNext;
    gSFileStreamRecordList.head.pPrevLink = 0;
    gSFileStreamRecordList.head.pNext = 0;
}

static void * keep_00419bd0 = (0 ? (SFILE_ReleaseAudioStream(*(D2StormAudioStreamRec * *)0), (void *)0) : (void *)0);
static void * keep_00415740 = (0 ? (SFILE_AddRefFileRecord(*(D2MPQFileStrc * *)0), (void *)0) : (void *)0);
static void * keep_00415750 = (0 ? (SFILE_AddRefAudioStream(*(D2StormAudioStreamRec * *)0), (void *)0) : (void *)0);
static void * keep_00419760 = (0 ? (SFILE_ReleaseFileRecord(*(D2MPQFileStrc * *)0), (void *)0) : (void *)0);

} // namespace Storm::Source::SFile
