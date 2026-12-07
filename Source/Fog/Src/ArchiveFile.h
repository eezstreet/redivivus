// The game's file layer over Storm: loose-file and MPQ access (D2FILE_*) and the archive loader
// (ARCHIVE_*). Formerly the D2Hell module. Hand-written.
#pragma once

#include <cstdint>
#include "Source/D2Headers/d2_platform.h"

struct D2ArchiveStrc;
struct D2FogArchiveStrc;
struct D2MPQFileStrc;
struct D2PoolManagerStrc;

#ifndef RECON_FPTD_fpRequiredUserAction
#define RECON_FPTD_fpRequiredUserAction
typedef BOOL (*fpRequiredUserAction)();
#endif

namespace Fog::Src::ArchiveFile {

BOOL __fastcall CheckIfFileExists(struct D2PoolManagerStrc * pMemory, char * szFilename, struct D2MPQFileStrc * * ppFile, BOOL bDontLogError);
// Closes an open Storm file and halts if pFile is null. pMemory is unused; callers pass their pool or 0.
void __fastcall D2FILE_CloseFile(struct D2PoolManagerStrc * pMemory, struct D2MPQFileStrc * pFile);
DWORD __fastcall D2FILE_GetFileSize(struct D2PoolManagerStrc * pMemory, struct D2MPQFileStrc * pFile, LPDWORD pFileSizeOut);
DWORD __fastcall D2FILE_SeekFile(struct D2PoolManagerStrc * pMemory, struct D2MPQFileStrc * pFile, int32_t nDistanceToMove, int * pnNewPos, DWORD dwMoveMethod);
// Reads nBytesToRead into pBuffer and halts if the handle is null or the read is short.
void __fastcall D2FILE_ReadFile(struct D2PoolManagerStrc * pMemory, struct D2MPQFileStrc * pFile, void * pBuffer, uint32_t nBytesToRead);
void __stdcall D2FILE_ReadFile_HaltTail(int nLine);
uint32_t __fastcall D2FILE_OpenAndReadFile(struct D2PoolManagerStrc * pMemory, char * szText, void * pBuffer, uint32_t nBufSize);
void * __fastcall D2FILE_AllocAndLoadD2File(struct D2PoolManagerStrc * pMemory, char * szFilename, uint32_t * pSize, char * szFile, int32_t nLine);
struct D2FogArchiveStrc * __fastcall ARCHIVE_LoadMPQ(char * szMpqFileName, int32_t nZero, ::fpRequiredUserAction nfpRequiredUserAction, int32_t nTimeTBC);
void __fastcall ARCHIVE_FreeMpqFile(struct D2FogArchiveStrc * pFogArchive);

}  // namespace Fog::Src::ArchiveFile
