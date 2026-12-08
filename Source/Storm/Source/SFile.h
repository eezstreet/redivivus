#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Storm)
#error "Storm header included by a module that may not use Storm (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Storm) && !defined(D2_LOADS_Storm)
#error "internal Storm header included from another module; include Storm's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2ArchiveStrc;
struct D2MPQFileStrc;
struct D2StormAsyncCompletionStrc;
struct D2StormAsyncOpStrc;
struct EHExceptionRecord;
struct EHRegistrationNode;
struct IDirectSound;
struct StormLinkedListStrc;
typedef int _EXCEPTION_DISPOSITION;
#ifndef _WIN32  // provided by the Win32 SDK / CRT on Windows
struct _CONTEXT;
#endif // _WIN32
#ifndef RECON_FPTD_DSB_GetCaps
#define RECON_FPTD_DSB_GetCaps
typedef HRESULT (__stdcall *DSB_GetCaps)(void * This, void * pDSBufferCaps);
#endif
#ifndef RECON_FPTD_DSB_GetCurrentPosition
#define RECON_FPTD_DSB_GetCurrentPosition
typedef HRESULT (__stdcall *DSB_GetCurrentPosition)(void * pThis, DWORD * pdwCurrentPlayCursor, DWORD * pdwCurrentWriteCursor);
#endif
#ifndef RECON_FPTD_DSB_GetPan
#define RECON_FPTD_DSB_GetPan
typedef HRESULT (__stdcall *DSB_GetPan)(void * pThis, LONG * plPan);
#endif
#ifndef RECON_FPTD_DSB_GetStatus
#define RECON_FPTD_DSB_GetStatus
typedef HRESULT (__stdcall *DSB_GetStatus)(void * This, DWORD * pdwStatus);
#endif
#ifndef RECON_FPTD_DSB_GetVolume
#define RECON_FPTD_DSB_GetVolume
typedef HRESULT (__stdcall *DSB_GetVolume)(void * pThis, LONG * plVolume);
#endif
#ifndef RECON_FPTD_DSB_Lock
#define RECON_FPTD_DSB_Lock
typedef HRESULT (__stdcall *DSB_Lock)(void * This, DWORD dwOffset, DWORD dwBytes, void * * ppvAudioPtr1, DWORD * pdwAudioBytes1, void * * ppvAudioPtr2, DWORD * pdwAudioBytes2, DWORD dwFlags);
#endif
#ifndef RECON_FPTD_DSB_Play
#define RECON_FPTD_DSB_Play
typedef HRESULT (__stdcall *DSB_Play)(void * This, DWORD dwReserved1, DWORD dwPriority, DWORD dwFlags);
#endif
#ifndef RECON_FPTD_DSB_Restore
#define RECON_FPTD_DSB_Restore
typedef HRESULT (__stdcall *DSB_Restore)(void * This);
#endif
#ifndef RECON_FPTD_DSB_SetCurrentPosition
#define RECON_FPTD_DSB_SetCurrentPosition
typedef HRESULT (__stdcall *DSB_SetCurrentPosition)(void * This, DWORD dwNewPosition);
#endif
#ifndef RECON_FPTD_DSB_SetFormat
#define RECON_FPTD_DSB_SetFormat
typedef HRESULT (__stdcall *DSB_SetFormat)(void * This, void * pcfxFormat);
#endif
#ifndef RECON_FPTD_DSB_SetPan
#define RECON_FPTD_DSB_SetPan
typedef HRESULT (__stdcall *DSB_SetPan)(void * This, LONG lPan);
#endif
#ifndef RECON_FPTD_DSB_SetVolume
#define RECON_FPTD_DSB_SetVolume
typedef HRESULT (__stdcall *DSB_SetVolume)(void * This, LONG lVolume);
#endif
#ifndef RECON_FPTD_DSB_Stop
#define RECON_FPTD_DSB_Stop
typedef HRESULT (__stdcall *DSB_Stop)(void * This);
#endif
#ifndef RECON_FPTD_DSB_Unlock
#define RECON_FPTD_DSB_Unlock
typedef HRESULT (__stdcall *DSB_Unlock)(void * This, void * pvAudioPtr1, DWORD dwAudioBytes1, void * pvAudioPtr2, DWORD dwAudioBytes2);
#endif
#ifndef RECON_FPTD_IUnknown_AddRef
#define RECON_FPTD_IUnknown_AddRef
typedef ULONG (__stdcall *IUnknown_AddRef)(void * This);
#endif
#ifndef RECON_FPTD_IUnknown_QueryInterface
#define RECON_FPTD_IUnknown_QueryInterface
typedef HRESULT (__stdcall *IUnknown_QueryInterface)(void * This, GUID * riid, void * * ppvObject);
#endif
#ifndef RECON_FPTD_IUnknown_Release
#define RECON_FPTD_IUnknown_Release
typedef ULONG (__stdcall *IUnknown_Release)(void * This);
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
#ifndef RECON_FPTD_pfnSFileOpenCallback
#define RECON_FPTD_pfnSFileOpenCallback
typedef void (__stdcall *pfnSFileOpenCallback)(char * szFileName, void * pUserParam);
#endif
#ifndef RECON_FPTD_pfnSFileReadError
#define RECON_FPTD_pfnSFileReadError
typedef int (__stdcall *pfnSFileReadError)(void * pnBytesRead, uint32_t dwLastError, int32_t nRetryCount);
#endif

struct IDirectSoundBuffer;
struct IDirectSoundBufferVtbl;

// Data types
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
struct D2FileChunkHeaderStrc {
    D2FileChunkHeaderStrc() = default;
    D2FileChunkHeaderStrc(uint64_t v) { *reinterpret_cast<uint64_t*>(this) = v; }
    operator uint64_t() const { return *reinterpret_cast<const uint64_t*>(this); }
    D2FileChunkHeaderStrc(int32_t a0, int32_t a1) : nChunkId(a0), nChunkSize(a1) {}

    /* 0x00 */ int32_t nChunkId;
    /* 0x04 */ int32_t nChunkSize; // SetFilePointer distance
};

#endif // D2_MODULE_Storm
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
struct D2LzwBufferStateStrc {
    /* 0x00 */ uint8_t * pSrc;
    /* 0x04 */ uint32_t nSrcPos;
    /* 0x08 */ uint8_t * pDst;
    /* 0x0C */ uint32_t nDstPos;
    /* 0x10 */ uint32_t nSrcSize;
};

#endif // D2_MODULE_Storm
#ifndef D2_DEFINED_D2MPQBlockEntryStrc
#define D2_DEFINED_D2MPQBlockEntryStrc
D2_PACKED_BEGIN struct __attribute__((packed)) D2MPQBlockEntryStrc {
    /* 0x00 */ uint32_t dwFilePos; // offset of the file data in the archive
    /* 0x04 */ uint32_t dwCompressedSize;
    /* 0x08 */ uint32_t dwFileSize;
    /* 0x0C */ uint32_t dwFlags; // 0xff00 compressed/imploded mask, 0x10000 encrypted
    /* 0x10 */ FILETIME ftFileTime; // (attributes) bit 2
    /* 0x18 */ uint32_t dwCRC32; // (attributes) bit 1
    /* 0x1C */ uint8_t abMD5[16]; // (attributes) bit 4
}; D2_PACKED_END

#endif // D2_DEFINED_D2MPQBlockEntryStrc
#ifndef D2_DEFINED_D2StormAudioStreamRec
#define D2_DEFINED_D2StormAudioStreamRec
struct D2StormAudioStreamRec {
    /* 0x00 */ struct D2StormAudioStreamRec * pPrevLink;
    /* 0x04 */ struct D2StormAudioStreamRec * pNext;
    /* 0x08 */ struct D2MPQFileStrc * pMpqFile; // source MPQ file record (compared as HSFILE)
    /* 0x0C */ uint32_t nWritePos; // write cursor into the circular DirectSound buffer; passed to IDirectSoundBuffer::Lock, advanced by bytes written and wrapped by nBufferSize
    /* 0x10 */ uint32_t dwAvgBytesPerSec; // WAVEFORMATEX.nAvgBytesPerSec parsed from the 'fmt ' chunk in SFileDdaBeginEx
    /* 0x14 */ uint32_t nNoCleanupFlag; // nFlags>>0x12 & 1
    /* 0x18 */ int nStreamType;
    /* 0x1C */ uint32_t nBytesPastEnd;
    /* 0x20 */ uint32_t nDataChunkOffset;
    /* 0x24 */ uint32_t nDataChunkSize;
    /* 0x28 */ uint32_t nInitialPos;
    /* 0x2C */ uint32_t nCurrentPos;
    /* 0x30 */ uint32_t nBytePos;
    /* 0x34 */ int lVolume; // DSB SetVolume/GetVolume (vtbl slots 15/6); 0x7fffffff = leave unchanged
    /* 0x38 */ int lPan; // DSB SetPan/GetPan (vtbl slots 16/7); 0x7fffffff = leave unchanged
    /* 0x3C */ struct IDirectSoundBuffer * pStream; // IDirectSoundBuffer created by IDirectSound::CreateSoundBuffer (vtbl+0x0c)
    /* 0x40 */ uint32_t nBufferSize;
    /* 0x44 */ uint32_t bAllocatedStream;
    /* 0x48 */ uint8_t bIs16Bit;
    /* 0x49 */ uint8_t field_0x49[3];
    /* 0x4C */ uint32_t nRefCount; // SFileDdaBeginEx sets 1; ADD [rec+0x4c],-1 / JNZ before every destroy
};

#endif // D2_DEFINED_D2StormAudioStreamRec
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
struct D2StormCryptApiStrc {
    /* 0x00 */ pfnCryptAcquireContextA pfnAcquireContext;
    /* 0x04 */ pfnCryptCreateHash pfnCreateHash;
    /* 0x08 */ pfnCryptDestroyHash pfnDestroyHash;
    /* 0x0C */ pfnCryptDestroyKey pfnDestroyKey;
    /* 0x10 */ pfnCryptHashData pfnHashData;
    /* 0x14 */ pfnCryptImportKey pfnImportKey;
    /* 0x18 */ pfnCryptReleaseContext pfnReleaseContext;
    /* 0x1C */ pfnCryptSignHashA pfnSignHash;
    /* 0x20 */ pfnCryptVerifySignatureA pfnVerifySignature;
};

#endif // D2_MODULE_Storm
#ifndef D2_DEFINED_IDirectSoundBuffer
#define D2_DEFINED_IDirectSoundBuffer
struct IDirectSoundBuffer {
    /* 0x00 */ struct IDirectSoundBufferVtbl * lpVtbl;
};

#endif // D2_DEFINED_IDirectSoundBuffer
#ifndef D2_DEFINED_IDirectSoundBufferVtbl
#define D2_DEFINED_IDirectSoundBufferVtbl
struct IDirectSoundBufferVtbl {
    /* 0x00 */ HRESULT (__stdcall *QueryInterface)(void *, GUID *, void * *);
    /* 0x04 */ ULONG (__stdcall *AddRef)(void *);
    /* 0x08 */ ULONG (__stdcall *Release)(void *);
    /* 0x0C */ HRESULT (__stdcall *GetCaps)(void *, void *);
    /* 0x10 */ HRESULT (__stdcall *GetCurrentPosition)(void *, DWORD *, DWORD *);
    /* 0x14 */ void * GetFormat;
    /* 0x18 */ HRESULT (__stdcall *GetVolume)(void *, LONG *);
    /* 0x1C */ HRESULT (__stdcall *GetPan)(void *, LONG *);
    /* 0x20 */ void * GetFrequency;
    /* 0x24 */ HRESULT (__stdcall *GetStatus)(void *, DWORD *);
    /* 0x28 */ void * Initialize;
    /* 0x2C */ HRESULT (__stdcall *Lock)(void *, DWORD, DWORD, void * *, DWORD *, void * *, DWORD *, DWORD);
    /* 0x30 */ HRESULT (__stdcall *Play)(void *, DWORD, DWORD, DWORD);
    /* 0x34 */ HRESULT (__stdcall *SetCurrentPosition)(void *, DWORD);
    /* 0x38 */ HRESULT (__stdcall *SetFormat)(void *, void *);
    /* 0x3C */ HRESULT (__stdcall *SetVolume)(void *, LONG);
    /* 0x40 */ HRESULT (__stdcall *SetPan)(void *, LONG);
    /* 0x44 */ void * SetFrequency;
    /* 0x48 */ HRESULT (__stdcall *Stop)(void *);
    /* 0x4C */ HRESULT (__stdcall *Unlock)(void *, void *, DWORD, void *, DWORD);
    /* 0x50 */ HRESULT (__stdcall *Restore)(void *);
};

#endif // D2_DEFINED_IDirectSoundBufferVtbl
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
union SFILE_CheckAudioStreams_Slotmc {
    operator uint32_t() const { return *reinterpret_cast<const uint32_t*>(this); }

    /* 0x00 */ void * pChunkBuffer;
    /* 0x00 */ int32_t nRequestOrdinal;
};

#endif // D2_MODULE_Storm
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
union SFILE_s_OpenArchive_Slotm8 {
    operator uint32_t() const { return *reinterpret_cast<const uint32_t*>(this); }

    /* 0x00 */ DWORD nBytesReadOut;
    /* 0x00 */ int32_t * pnHashTableSize;
};

#endif // D2_MODULE_Storm
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
union SFILE_s_OpenArchive_Slotmc {
    operator uint32_t() const { return *reinterpret_cast<const uint32_t*>(this); }

    /* 0x00 */ DWORD nBufferedBytes;
    /* 0x00 */ char * pszArchivePath;
};

#endif // D2_MODULE_Storm
#ifndef D2_DEFINED_StormLinkStrc
#define D2_DEFINED_StormLinkStrc
struct StormLinkStrc {
    /* 0x00 */ struct StormLinkStrc * pPrevLink; // points at the previous node's link, or at the list head's own link
    /* 0x04 */ intptr_t pNext; // pointer to the NEXT ITEM (not its link); end of list is ~(int)&headLink, i.e. negative
};

#endif // D2_DEFINED_StormLinkStrc

#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
D2_PACKED_BEGIN struct __attribute__((packed)) StormEventRecStrc {
    /* 0x00 */ StormLinkStrc link;
    /* 0x08 */ HANDLE hEvent;
}; D2_PACKED_END

#endif // D2_MODULE_Storm
namespace Storm::Source::SFile {

// Function declarations
// Installs the process-wide IDirectSound device used by the Storm DDA (Direct Digital Audio) streaming service: rejects NULL with SetLastError(ERROR_INVALID_PARAMETER) and otherwise stores it in g_pDirectSound. Counterpart of SFileDdaDestroy, which clears the same global.
BOOL __stdcall SFileDdaInitialize(struct IDirectSound * lpDS);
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
int32_t __stdcall SFileEnableDirectAccess(BOOL D2Ini_bUseDirect);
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
void __stdcall SFileEnableSeekOptimization(BOOL bEnable);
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
int __stdcall SFileGetFileName(struct D2MPQFileStrc * pFile, char * szText, int32_t nBufferSize);
// @blizzard SFileGetFileSize (SFILE.CPP)
DWORD __stdcall SFileGetFileSize(struct D2MPQFileStrc * pMPQFile, LPDWORD pdwFileSizeHigh);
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
void __stdcall SFileSetAsyncBudget(uint32_t nBudgetBytesPerSec);
// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileSetBasePath"
// @wasnamed SFILE_SetMaxFileHandles
// @basis behaviour-confirmed, and a hard contradiction of the old name. The single parameter is a PATH STRING, not a handle count: it is length-checked against MAX_PATH (0x104, SetLastError(0xa1) = ERROR_BAD_PATHNAME on overflow), copied into the global base-path buffer lpFilename_00778f28, and a trailing backslash is appended if absent. An empty string clears the base path. Nothing in the body touches a handle table. Counterpart of SFileGetBasePath (004160a0).
int32_t __stdcall SFileSetBasePath(char * szText);
// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileSetDataChunkSize"
// @wasnamed SFILE_GetMaxFileHandles
// @basis behaviour-confirmed, and a hard contradiction of the old name in BOTH halves. It is a setter, not a getter - it writes its argument into the global. And the value is a chunk size, not a handle count: the argument is rejected unless it is a power of two ((n-1) & n == 0), and downstream the global is used as the read granularity in SFILE_ReadFile (nChunkCount = <global>) and as a byte-rate numerator in SFILE_AsyncIOWorkerThread (<global> * 1000 / gnSFileAsyncIOPriority). A maximum-file-handle count would need neither a power-of-two constraint nor a role in the read loop. NOTE: the global itself is still named gnSFileMaxFileHandles and inherits the same error; it should read gnSFileDataChunkSize.
void __stdcall SFileSetDataChunkSize(uint32_t nChunkSize);
// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileSetFilePointer". There is no "SFileSeekFile" on the 337-name list.
// @wasnamed SFILE_SeekFile
// @basis behaviour-confirmed. Win32 SetFilePointer semantics exactly: (hFile, LONG lDistanceToMove, PLONG lpDistanceToMoveHigh, DWORD dwMoveMethod), returning the new position or 0xFFFFFFFF on failure, and rejecting a non-zero high dword with ERROR_INVALID_PARAMETER. Method 0/1/2 = FILE_BEGIN/FILE_CURRENT/FILE_END, applied to the MPQ file record's logical position field, and delegated straight to the Win32 SetFilePointer when the record wraps a plain OS handle (field 0x44 != -1). Also invalidates the record's cached sector on every move.
DWORD __stdcall SFileSetFilePointer(struct D2MPQFileStrc * pMPQFile, int32_t nDistanceToMove, int * pnDistanceToMoveHigh, DWORD dwMoveMethod);
BOOL __stdcall SFileSetIoErrorMode(int32_t nErrorMode, pfnSFileReadError pfnErrorHandler);
// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard SFileUnloadFile (Storm 1.10b PPC)
int32_t __stdcall SFileUnloadFile(void * pFile);
// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard SFileAuthenticateArchive (SFILE.CPP)
int __stdcall SFileAuthenticateArchive(struct D2ArchiveStrc * pArchive, uint32_t * pdwAuthResult);
BOOL __stdcall SFileDdaGetPos(struct D2MPQFileStrc * pFile, uint32_t * pdwCurrentPos, uint32_t * pdwEndPos);
// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard SFileOpenFileEx (SFILE.CPP)
int __stdcall SFileOpenFileEx(struct D2ArchiveStrc * pArchive, char * szFileName, uint32_t dwFlags, void * * phFile);
// @blizzard SFileCloseFile (SFILE.CPP)
int __stdcall SFileCloseFile(struct D2MPQFileStrc * pMPQFile);
// @blizzard SFileOpenFile (SFILE.CPP)
int32_t __stdcall SFileOpenFile(char * szFilename, struct D2MPQFileStrc * * ppFile);
// @blizzard SFileCloseArchive (SFILE.CPP)
int __stdcall SFileCloseArchive(struct D2ArchiveStrc * pArchive);
// Shuts down async I/O subsystem by setting gbSFileAsyncIOShutdown shutdown flag, waiting for gpCurrentAsyncIORequest to finish (10ms polling, timeout when worker thread dies), then iterating gSFileStreamRecordList.pNext linked list to unlink, decrement refcount, and free all pending async file requests. Frees file record data when refcount hits zero.
BOOL __stdcall SFileDdaDestroy();
// Cancels async request without returning status. Validates handle (sets ERROR_INVALID_PARAMETER if zero), then calls SFILE_CancelAsyncRequest(param1, 0). Called by ASYNCDATA_Free to silently cancel pending I/O during cleanup.
void __stdcall SFILE_CancelAsyncRequestNoReturn(void * nAsyncHandle);
// Cancels all async I/O requests for a file handle. Validates handle, iterates gSFileStreamRecordList.pNext list, cancels any matching requests (including gpCurrentAsyncIORequest if active), unlinks from queue, decrements refcount, and frees when refcount hits zero. Clears file handle's async flag (offset 0x134). Returns 1 on success, 0 if handle invalid.
BOOL __stdcall SFileDdaEnd(struct D2MPQFileStrc * hFile);
// Re-prioritises the queued Storm reads into pReadBuffer: SFILE_SetRequestUrgentByBuffer(pReadBuffer, nPriority > 0), then signals ghAsyncIOEvent if nPriority > 0. SetLastError(0x57) on a NULL buffer. Fog AsyncData passes D2AsyncData_Line0x128.pReadBuffer (+0x3c).
void __stdcall SFILE_SetRequestPriorityByBuffer(void * pReadBuffer, int nPriority);
// Synchronous or async file read from Storm archive - handles large files with chunked I/O
// @blizzard SFileReadFileEx2 (Storm 1.10b PPC)
int __stdcall SFileReadFileEx2(struct D2MPQFileStrc * pFileHandle, void * pOutputBuffer, uint32_t nBytesToRead, uint32_t * pBytesRead, LPOVERLAPPED lpOverlapped, int dwReadFlags, struct D2StormAsyncCompletionStrc * pCompletion);
// @blizzard SFileReadFile (SFILE.CPP)
int __stdcall SFileReadFile(struct D2MPQFileStrc * pMPQFile, void * pOutputBuffer, uint32_t nBytesToRead, uint32_t * pnSize, LPOVERLAPPED pAsyncReadCtx);
// Open wave file as audio stream from MPQ archive. Parses RIFF/WAVE headers, allocates audio buffer, initializes DirectSound stream with frequency/channels settings. Starts async IO thread. Returns 1 on success, 0 on failure.
// @sourcefile .\SOURCE\SFILE.CPP
BOOL __stdcall SFileDdaBeginEx(struct D2MPQFileStrc * hFile, uint32_t dwBufferBytes, uint32_t dwFlags, uint32_t dwInitialPos, int32_t lVolume, int32_t lPan, struct IDirectSoundBuffer * lpDSB);
// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileLoadFile"
// @wasnamed SFILE_LoadFileToMemory
// @basis behaviour-confirmed as part of a three-way arity lock. The real API has exactly one 5/7/8-parameter family: SFileLoadFile(filename, buffer, bytes, extrabytes, callback) = 5, SFileLoadFileEx(archive, filename, buffer, bytes, extrabytes, flags, callback) = 7, SFileLoadFileEx2(... , readflags) = 8. This is the 5-parameter member; it forwards to the 8-parameter worker with archive = NULL, flags = SFILE_BuildDefaultOpenFlags() and readflags = 0, which is exactly the set of defaults the 5-parameter signature implies. Note its first parameter is the FILENAME - it is currently mistyped D2ArchiveStrc *, and lands in the worker's filename slot.
// @seealso SFileLoadFileEx 0041b680, SFileLoadFileEx2 0041af60
uint32_t __stdcall SFileLoadFile(char * pArchive, void * * ppOutBuffer, DWORD * pdwOutSize, uint32_t nSize, LPOVERLAPPED nReadCtx);
// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileLoadFileEx"
// @wasnamed SFILE_LoadFileToMemory2
// @basis behaviour-confirmed as part of a three-way arity lock. 7 parameters, positionally identical to SFileLoadFileEx(archive, filename, buffer, bytes, extrabytes, flags, callback); the body forwards them unchanged to the 8-parameter worker with readflags = 0, which is exactly what distinguishes Ex from Ex2.
// @seealso SFileLoadFile 0041b650, SFileLoadFileEx2 0041af60
uint32_t __stdcall SFileLoadFileEx(struct D2ArchiveStrc * pArchive, char * pFileHandle, void * * ppOutBuffer, DWORD * pdwOutSize, uint32_t nExtraPadBytes, uint32_t nSearchScope, LPOVERLAPPED nReadCtx);
// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard SFileOpenArchive (SFILE.CPP)
int __stdcall SFileOpenArchive(char * szArchiveName, int * pUserData, uint32_t nFlags, struct D2ArchiveStrc * * ppArchive);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
// Reads data from an internal buffer with bounds checking. Calculates available bytes (param3[4] - param3[1]), clamps to requested size (*param2), memcpy's from buffer (param3[0] + param3[1]), and advances read position (param3[1] += size). Returns actual bytes read.
// @blizzard DecompressLzw_BufferRead (SFILE.CPP)
uint32_t SFILE_DecompressLzw_BufferRead(void * pDstBuf, uint32_t * pnBytesRequested, struct D2LzwBufferStateStrc * pReadState);
// Writes data to an internal buffer by memcpy'ing *param2 bytes from param1 to the buffer's current write position (param3+8)[param3+0xc], then advances write position by *param2 bytes. No bounds checking performed.
// @blizzard DecompressLzw_BufferWrite (SFILE.CPP)
void SFILE_DecompressLzw_BufferWrite(void * pSrc, uint32_t * pnBytes, struct D2LzwBufferStateStrc * pBufState);
// @sourcefile .\SOURCE\SFILE.CPP
// @oracle-checked NOT a contradiction, and no rename. The previous pass flagged this as the clearest
// unexamined case of an SFile function making a claim the 337-name Storm export list does not contain.
// Checked: it is an INTERNAL helper, not an export. Body is a lock-protected wrapper that lazily
// allocates a 0x3134-byte PKWARE work buffer (SMemAlloc from this file, .\\SOURCE\\SFILE.CPP:0x2c9) and
// calls PKWARE_explode (006b01b0) with SFILE_ReadFromBuffer / SFILE_WriteToBuffer as the stream
// callbacks. The name is descriptively correct and the @sourcefile stamp already places it in SFILE.CPP,
// so SFile owning its own explode wrapper alongside SComp's is the real structure, not an error.
// @blizzard DecompressLzw (SFILE.CPP)
int32_t __stdcall SFILE_DecompressLzw(uint8_t * pDstData, uint8_t * pSrcData, int32_t nSrcSize);
void __thiscall SFILE_ShiftSectorTable(struct D2MPQBlockEntryStrc * pSectorTable, uint32_t nSectorCount);
// @blizzard BuildDefaultBasePath (SFILE.CPP)
void __stdcall SFILE_BuildDefaultBasePath();
// @blizzard CheckForCdRom (SFILE.CPP)
BOOL __stdcall SFILE_CheckForCdRom(char * szText);
void __stdcall SFILE_Initialize();
// @sourcefile .\SOURCE\SFILE.CPP
// Verifies an archive's RSA signature (default key gaSFileSignatureRsaModulus/0x100, gaSFileSignatureRsaExponent/4 when both key pointers are null). Writes 1 or 5 to *pdwAuthResult (5 = verified) and returns result==5. The pArchive, nModulusLen and nExponentLen slots are reused for the verify context, the saved file position and the read count.
// Provenance: 1.14d asm 00415bb0..00415d40.
// Strong-signature worker of SFileAuthenticateArchive.
// Name from the PowerPC 1.13c Storm traceback table (exported SFileAuthenticateArchiveEx @1001e440).
uint32_t __stdcall SFileAuthenticateArchiveEx(struct D2ArchiveStrc * pArchive, uint32_t * pdwAuthResult, void * pModulusBytes, uint32_t nModulusLen, void * pExponentBytes, uint32_t nExponentLen);
// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard InternalReadAligned (SFILE.CPP)
uint32_t __stdcall SFILE_InternalReadAligned(struct D2MPQFileStrc * pMPQFile, uint32_t nFileOffset, uint32_t * pDstBuf, uint32_t nReadLen);
void __thiscall SFILE_InsertFileRecordIntoList2(struct StormLinkedListStrc * ppListContainer, int * * pNode, int32_t nInsertMode, int * * ppListHead);
void __thiscall SFILE_InsertFileRecordIntoList4(int * * ppListContainer, int * * pNode, int32_t nInsertMode, int * * ppListHead);
// @sourcefile .\SOURCE\SFILE.CPP
void __fastcall SFILE_FreeArchiveRecord(struct D2ArchiveStrc * pArchive);
uint32_t __stdcall SFILE_BuildDefaultOpenFlags();
struct D2MPQFileStrc * __thiscall SFILE_AllocFileRecord(int * * ppArchive, int32_t nInsertMode, int32_t nExtraSize, uint32_t nFlags);
// @sourcefile .\SOURCE\SFILE.CPP
void __fastcall SFILE_FreeFileRecord(struct D2MPQFileStrc * pMPQFile);
struct StormEventRecStrc * __thiscall SFILE_RemoveAsyncRequestFromQueue(void * pListContext, struct StormEventRecStrc * pNode);
struct D2MPQFileStrc * * __thiscall SFILE_AllocFileRecord4(int * * ppArchive, int32_t nInsertMode, int32_t nExtraSize, uint32_t nFlags);
// CD-thread pass that issues refill requests for playing audio streams from their buffer position.
// Name from the PowerPC 1.13c Storm traceback table (static CheckAudioStreams @1001fdd0).
void __stdcall SFILE_CheckAudioStreams();
// Cancels a pending async file request. The PPC second parameter is IDirectSoundBuffer*; the Windows typing is unchanged.
// Name from the PowerPC 1.13c Storm traceback table (static CancelRequest @10020440).
int __stdcall SFILE_CancelRequest(void * hFileHandle, struct D2MPQFileStrc * pMPQFile);
void __stdcall SFILE_CheckRequests(struct D2ArchiveStrc * nFileHandle, uint32_t nCurrentFilePos, struct D2StormAsyncOpStrc * * ppReadyRequest, struct D2StormAsyncOpStrc * * ppTimeoutRequest, int32_t * ppMinTimeout);
// Async I/O worker thread (lpStartAddress for CreateThread). Main loop: process cancelled requests, select next request (priority vs normal queue), read file via SFILE_ReadFileBytes/SFILE_SyncReadFile, invoke completion callbacks, signal hCompletionEvent, and free request when done. Throttles based on gnSFileDataChunkSize/gnSFileAsyncBudgetBytesPerSec. Exits when gbAsyncIOWorkerShutdown shutdown flag is set. Updates gpCurrentAsyncIORequest during execution.
// @blizzard CdThreadProc (SFILE.CPP)
DWORD __stdcall SFILE_CdThreadProc(void * lpThreadParam);
// @blizzard CreateCdThread (SFILE.CPP)
void __stdcall SFILE_CreateCdThread();
// @oracle Storm PPC export table, Mac PPC 1.10b Storm: "SFileLoadFileEx2"
// @wasnamed SFILE_LoadFile
// @basis behaviour-confirmed as part of a three-way arity lock. The 8-parameter worker (archive, filename, buffer, bytes, extrabytes, flags, callback, readflags) that both shorter members forward into: open, size, allocate size+extrabytes, read, close. SFileLoadFileEx2 is the only 8-parameter Load in the real API, and the extra 8th slot is precisely the readflags the 7-parameter caller pins to 0.
// @seealso SFileLoadFile 0041b650, SFileLoadFileEx 0041b680
// @sourcefile .\SOURCE\SFILE.CPP
uint32_t __stdcall SFileLoadFileEx2(struct D2ArchiveStrc * pArchive, char * pFileHandle, void * * ppOutBuffer, DWORD * pdwOutSize, uint32_t nExtraPadBytes, uint32_t nSearchScope, LPOVERLAPPED nReadCtx, int nReadFlags);
// Load MPQ attributes from (attributes) file in archive
// @sourcefile .\SOURCE\SFILE.CPP
// @blizzard s_OpenArchive (SFILE.CPP, Storm 1.10b PPC)
int __fastcall SFILE_s_OpenArchive(struct D2ArchiveStrc * ppArchive, uint32_t nFlags, int32_t bAllowEmpty, struct D2ArchiveStrc * * ppArchiveOut);
// CRC-32 over a buffer, chained through a running value.
// Name from the PowerPC 1.13c Storm traceback table (CrcBuffer @100a2330).
void __fastcall CrcBuffer(uint8_t * pbData, int32_t nLength, uint32_t * pdwCrc, uint8_t byFlags);
void StaticInit_gMpqArchiveList();
void StaticInit_gSFileAsyncReqQueue();
void StaticInit_CriticalSection_00779068();
void StaticInit_gSFileOpenFileList();
void StaticInit_gSFileAudioStreamList();
void StaticInit_gSFileStreamRecordList();
void StaticInit_CriticalSection_00779080();
void StaticFini_CriticalSection_00779068();
void StaticFini_CriticalSection_00779080();
// Runs at exit: removes every element from the open MPQ archive list gMpqArchiveList, then unlinks the list head itself.
void StaticFini_gMpqArchiveList();
// Runs at exit: removes every element from the async file request queue gSFileAsyncReqQueue, then unlinks the list head itself.
void StaticFini_gSFileAsyncReqQueue();
// Runs at exit: removes every element from the open file list gSFileOpenFileList, then unlinks the list head itself.
void StaticFini_gSFileOpenFileList();
// Runs at exit: removes every element from the audio stream list gSFileAudioStreamList, then unlinks the list head itself.
void StaticFini_gSFileAudioStreamList();
// Runs at exit: removes every element from the stream record list gSFileStreamRecordList, then unlinks the list head itself.
void StaticFini_gSFileStreamRecordList();
#endif // D2_MODULE_Storm
// 20 internal functions (defined in .cpp)

} // namespace Storm::Source::SFile
