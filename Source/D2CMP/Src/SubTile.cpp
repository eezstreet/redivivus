#include "Source/D2CMP/Src/SubTile.h"
#include "Source/D2CMP/D2CMPRoot.h"
#include "Source/D2Common/D2TileLibraryEntryStrc.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E

// A subtile is 32 x 32 pixels, one byte each: a row is SUBTILE_ROW_BYTES apart.
enum { SUBTILE_ROW_BYTES = 32, SUBTILE_ROWS = 32 };

#ifndef D2_ALLOC_AT
#define D2_ALLOC_AT(size, szFile, nLine) Fog::Memory::AllocClientMemory((size), (szFile), (nLine), 0)
#endif

#ifndef D2_NEW_AT
#define D2_NEW_AT(T, szFile, nLine) ((T*)D2_ALLOC_AT(sizeof(T), (szFile), (nLine)))
#endif

static_assert(sizeof(void*) != 4 || sizeof(::D2GroundSubTileStrc) == 0x14, "D2_NEW_AT(D2GroundSubTileStrc): the 32-bit layout must be the 0x14 bytes 1.14d allocates");

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif


#ifndef RECON_FPTD_pfnRGBToPaletteIndex
#define RECON_FPTD_pfnRGBToPaletteIndex
typedef uint8_t (__stdcall *pfnRGBToPaletteIndex)(uint8_t nRed, uint8_t nGreen, uint8_t nBlue);
#endif

namespace D2CMP::SRC::SubTile {

} // namespace D2CMP::SRC::SubTile