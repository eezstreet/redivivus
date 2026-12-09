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
void * __fastcall D2FILE_AllocAndLoadD2File(struct D2PoolManagerStrc * pMemory, char * szFilename, uint32_t * pSize, char * szFile, int32_t nLine);
struct D2FogArchiveStrc * __fastcall ARCHIVE_LoadMPQ(char * szMpqFileName, int32_t nZero, ::fpRequiredUserAction nfpRequiredUserAction, int32_t nTimeTBC);
void __fastcall ARCHIVE_FreeMpqFile(struct D2FogArchiveStrc * pFogArchive);

// Redivivus: -mod <folder>. The folder is the game folder's subfolder of that name, or a full path. Its
// *.mpq archives are opened above every stock archive (ARCHIVE_LoadModArchives, name order, later wins),
// and with -direct its loose files are found before any other copy. 0, and no mod, when the folder is
// not there. An empty name clears the mod.
BOOL __fastcall ARCHIVE_SetModDir(const char * szMod);
// The last component of the mod folder, which names its save folder; "" without a mod.
const char * __fastcall ARCHIVE_GetModName();
// Opens the mod's archives; call after the stock archives. Does nothing without a mod.
void __fastcall ARCHIVE_LoadModArchives();
void __fastcall ARCHIVE_FreeModArchives();

}  // namespace Fog::Src::ArchiveFile
