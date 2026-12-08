#include "Source/D2CMP/Pallete.h"
#include "Source/D2CMP/Src/TileProjects.h"
#include "Source/D2Common/D2TileLibraryEntryStrc.h"
#include "Source/Fog/Fog.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


#ifndef RECON_FPTD_pfnTileEntryEnum
#define RECON_FPTD_pfnTileEntryEnum
typedef void (__fastcall *pfnTileEntryEnum)(D2TileLibraryEntryStrc * pTileEntry, void * pContext);
#endif

static uint8_t gaItemPaletteData[241920] = { 0 }; D2_STATIC_GUARD(gaItemPaletteData, "gaItemPaletteData");

namespace D2CMP::Pallete {

// 1.14d mac: 001320db
void __fastcall PALETTE_LoadFromFile(char * szPaletteName, int32_t nPaletteSet) {
    char szPath[260];
    D2MPQFileStrc* pArchive;
    strcpy(szPath, "Data\\Global\\Items\\Palette\\");
    strcat(szPath, szPaletteName);
    strcat(szPath, ".dat");
    uint32_t nPaletteDataSize = 0x1500;
    if (!Fog::Src::ArchiveFile::CheckIfFileExists(nullptr, szPath, &pArchive, 1)) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x39);
      exit(-1);
      memset(gaItemPaletteData + nPaletteSet * 0x6900, 0, nPaletteDataSize);
    } else {
      Fog::Src::ArchiveFile::D2FILE_ReadFile(nullptr, pArchive, gaItemPaletteData + nPaletteSet * 0x6900, nPaletteDataSize);
      Fog::Src::ArchiveFile::D2FILE_CloseFile(nullptr, pArchive);
    }
}

// 1.14d mac: 0013204b
void __stdcall PALETTE_InitItemPalettes() {
    PALETTE_LoadFromFile("grey", 1);
    PALETTE_LoadFromFile("grey2", 2);
    PALETTE_LoadFromFile("gold", 3);
    PALETTE_LoadFromFile("brown", 4);
    PALETTE_LoadFromFile("greybrown", 5);
    PALETTE_LoadFromFile("invgrey", 6);
    PALETTE_LoadFromFile("invgrey2", 7);
    PALETTE_LoadFromFile("invgreybrown", 8);
}

// 1.14d mac: 0013223f
void __stdcall PALETTE_SetAct(int32_t nAct) {
    // Static local variables (originally global data)
    static uint32_t nPalleteAct = 0x1; D2_STATIC_GUARD(nPalleteAct, "D2CMP::Pallete::PALETTE_SetAct::nPalleteAct");

    if (!(nAct - 1U <= 4)) {
      return;
    }

    nPalleteAct = nAct;
}

// 1.14d mac: 00132244
uint8_t * __stdcall PALETTE_GetItemPalette(int32_t nPaletteSet, int32_t nRow) {
    if (nPaletteSet < 9 && nRow < 0x15 && nPaletteSet && (nPaletteSet <= 2 || nPaletteSet > 4)) {
      return gaItemPaletteData + (nPaletteSet * 0x69 + nRow) * 0x100;
    }

    return nullptr;
}

} // namespace D2CMP::Pallete