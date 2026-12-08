#include "Source/D2CMP/Draw.h"
#include "Source/D2CMP/Src/Tilecmp.h"
#include "Source/Fog/Fog.h"
#include "Source/Fog/Fog.h"
#include "Source/Storm/Storm.h"
#include "Source/D2Headers/d2_platform.h"

static_assert(sizeof(D2PcxHeaderStrc) == 0x80, "D2PcxHeaderStrc: the PCX file header is the 0x80 bytes on disk");
static_assert(sizeof(PcxPaletteTrailer) == 0x301, "PcxPaletteTrailer: the PCX palette trailer is the 0x301 bytes on disk");

// The screen blend takes the brightest channel with the Windows SDK max macro, as windef.h
// defines it for VC8.
#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


#ifndef RECON_FPTD_pfnRGBToPaletteIndex
#define RECON_FPTD_pfnRGBToPaletteIndex
typedef uint8_t (__stdcall *pfnRGBToPaletteIndex)(uint8_t nRed, uint8_t nGreen, uint8_t nBlue);
#endif


namespace D2CMP::Draw {

// 1.14d mac: 00131ff7
uint8_t __stdcall D2GFX_FindNearestPaletteIndex(LPPALETTEENTRY pPallete, uint32_t nPaletteSize, int32_t nRed, int32_t nGreen, int32_t nBlue) {
    int nRedDiff;
    uint8_t bVar1 = 0;
    uint32_t nMinDistance = -1;
    uint32_t nBestIndex = 0;
    uint32_t nCurrentIndex = 0;
    if (nPaletteSize > 0) {
      uint32_t nColorDistance;
      do {
        nRedDiff = (uint32_t)pPallete[nCurrentIndex].peRed - nRed;
        nColorDistance = ((uint32_t)pPallete[nCurrentIndex].peBlue - nBlue) * ((uint32_t)pPallete[nCurrentIndex].peBlue - nBlue) + ((uint32_t)pPallete[nCurrentIndex].peGreen - nGreen) * ((uint32_t)pPallete[nCurrentIndex].peGreen - nGreen) + nRedDiff * nRedDiff;
        if (nColorDistance < nMinDistance) {
          nBestIndex = nCurrentIndex;
          nMinDistance = nColorDistance;
        }

        nCurrentIndex++;
      } while (nCurrentIndex < nPaletteSize);

      bVar1 = (uint8_t)nBestIndex;
    }

    return bVar1;
}

} // namespace D2CMP::Draw