#include "Source/D2CMP/Src/FastCmp.h"
#include "Source/D2CMP/D2CMPRoot.h"
#include "Source/D2CMP/Src/CelCmp.h"
#include "Source/D2CMP/Src/CelCmp/CELLIST.h"
#include "Source/D2CMP/Src/CelCmp/TCELENTRY.h"
#include "Source/D2Win/DC6.h"
#include "Source/D2Win/DC6Block.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2CMP/Src/FastCmp.data.h"
#include "Source/D2Headers/D2Arch.h"

// The clamps use the Windows SDK min/max macros, as windef.h defines them for VC8.
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E

#ifndef D2_ALLOC_AT
#define D2_ALLOC_AT(size, szFile, nLine) Fog::Memory::AllocClientMemory((size), (szFile), (nLine), 0)
#endif

#ifndef D2_FREE_AT
#define D2_FREE_AT(p, szFile, nLine) Fog::Memory::FreeClientMemory((p), (szFile), (nLine), 0)
#endif


#ifndef RECON_FPTD_pfnRGBToPaletteIndex
#define RECON_FPTD_pfnRGBToPaletteIndex
typedef uint8_t (__stdcall *pfnRGBToPaletteIndex)(uint8_t nRed, uint8_t nGreen, uint8_t nBlue);
#endif

static int32_t gnFastCmpEffectMapMaxRow[80] = {}; D2_STATIC_GUARD(gnFastCmpEffectMapMaxRow, "gnFastCmpEffectMapMaxRow");
static int32_t gnFastCmpEffectMapMinRow[80] = {}; D2_STATIC_GUARD(gnFastCmpEffectMapMinRow, "gnFastCmpEffectMapMinRow");
static uint32_t gaFastCmpEffectPixelOffsetTable[6400] = {}; D2_STATIC_GUARD(gaFastCmpEffectPixelOffsetTable, "gaFastCmpEffectPixelOffsetTable");
namespace D2CMP::SRC::FastCmp {
BOOL gbCodecUseFallbackDecompressor = 0; D2_GLOBAL_GUARD(gbCodecUseFallbackDecompressor, "D2CMP::SRC::FastCmp::gbCodecUseFallbackDecompressor");
} // namespace D2CMP::SRC::FastCmp

namespace D2CMP::SRC::FastCmp {

// EAX is loaded from pbRLEData at entry and advanced through the whole RLE-skip loop; RET leaves the advanced pointer in EAX, matching the caller's own extraout variable name pbRLEData.
D2_INLINE uint8_t * __fastcall FASTCMP_SkipRLERows(uint8_t * pbRLEData, int32_t nRowsToSkip) {
    uint8_t bRLEToken;
    for (; nRowsToSkip; nRowsToSkip--) {
      while (true) {
        bRLEToken = *pbRLEData;
        pbRLEData++;
        if ((char)bRLEToken < 0) {
          if (!(bRLEToken & 0x7f)) {
            break;
          }
        } else {
          pbRLEData += (char)bRLEToken;
        }
      }
    }

    return pbRLEData;
}

// 1.14d mac: 0012ed3a
void __fastcall FASTCMP_DecompressRLE(uint8_t * pImageHeader, uint8_t * pbDstBuffer, int32_t nRowCount, int32_t nDstPitch) {
    uint8_t* pbNextRow = pbDstBuffer + nDstPitch;
    while (true) {
      char nToken = *pImageHeader;
      pImageHeader++;
      if (nToken < 0) {
        nToken &= 0x7f;
        if (!nToken) {
          nRowCount--;
          if (!nRowCount) {
            return;
          }

          pbDstBuffer = pbNextRow;
          pbNextRow += nDstPitch;
        } else {
          pbDstBuffer += nToken;
        }
      } else {
        memcpy(pbDstBuffer, pImageHeader, nToken);
        pImageHeader += nToken;
        pbDstBuffer += nToken;
      }
    }
}

// 1.14d mac: 0012ed9b
void __fastcall FASTCMP_DecompressRLEWithClip(uint8_t * pImageHeader, uint8_t * nDstPitch, int32_t nRowCount, int32_t pbDstBuffer, int32_t nDrawStartX, int32_t nDrawEndX, int32_t nImageWidth) {
    int32_t nRowStartX = nDrawStartX;
    uint8_t* pNextRowBase = nDstPitch + pbDstBuffer;
    for (;;) {
      char cToken = (char)*pImageHeader;
      pImageHeader++;
      if (cToken < 0) {
        cToken &= 0x7f;
        if (!cToken) {
          nRowCount--;
          if (!nRowCount) {
            break;
          }

          nDrawStartX = nRowStartX;
          nDstPitch = pNextRowBase;
          pNextRowBase += pbDstBuffer;
        } else {
          nDrawStartX += cToken;
          nDstPitch += cToken;
        }
      } else {
        int nNegX = -nDrawStartX;
        int nClipStart = nDrawEndX + nNegX;
        if (nClipStart < 0) {
          nClipStart = 0;
        }

        int nClipEnd = nNegX + nImageWidth;
        if (nClipEnd > cToken) {
          nClipEnd = cToken;
        }
        if (nClipEnd - nClipStart > 0) {
          memcpy(nDstPitch + nClipStart, pImageHeader + nClipStart, nClipEnd - nClipStart);
        }

        pImageHeader += cToken;
        nDrawStartX += cToken;
        nDstPitch += cToken;
      }
    }
}

// 1.14d mac: 0012ee21
void __fastcall FASTCMP_DecompressRLEWithBlend(uint8_t * pbSrcStream, uint8_t * pbDst, int32_t nRows, int32_t nStride, uint8_t * nBlendTableBase, uint8_t * nBlendTableOffset) {
    uint8_t* pbNextRow = pbDst + nStride;
    for (;;) {
      char chToken = (char)*pbSrcStream++;
      if (chToken < 0) {
        chToken &= 0x7f;
        if (!chToken) {
          if (--nRows == 0) {
            return;
          }
          pbDst = pbNextRow;
          pbNextRow += nStride;
        } else {
          pbDst += chToken;
        }
      } else {
        const int nRunLen = chToken;
        int nFullChunks = nRunLen >> 3;
        const uint32_t nRemainder = nRunLen & 7;
        switch (nRemainder) {
          case 7:
            pbDst[6] = nBlendTableOffset[((uint32_t)pbDst[6] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[6]]];
          case 6:
            pbDst[5] = nBlendTableOffset[((uint32_t)pbDst[5] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[5]]];
          case 5:
            pbDst[4] = nBlendTableOffset[((uint32_t)pbDst[4] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[4]]];
          case 4:
            pbDst[3] = nBlendTableOffset[((uint32_t)pbDst[3] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[3]]];
          case 3:
            pbDst[2] = nBlendTableOffset[((uint32_t)pbDst[2] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[2]]];
          case 2:
            pbDst[1] = nBlendTableOffset[((uint32_t)pbDst[1] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[1]]];
          case 1:
            *pbDst = nBlendTableOffset[((uint32_t)*pbDst << 8) + (uint32_t)nBlendTableBase[*pbSrcStream]];
          case 0:
            pbDst += nRemainder;
            pbSrcStream += nRemainder;
            while (nFullChunks) {
              pbDst[7] = nBlendTableOffset[((uint32_t)pbDst[7] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[7]]];
              pbDst[6] = nBlendTableOffset[((uint32_t)pbDst[6] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[6]]];
              pbDst[5] = nBlendTableOffset[((uint32_t)pbDst[5] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[5]]];
              pbDst[4] = nBlendTableOffset[((uint32_t)pbDst[4] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[4]]];
              pbDst[3] = nBlendTableOffset[((uint32_t)pbDst[3] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[3]]];
              pbDst[2] = nBlendTableOffset[((uint32_t)pbDst[2] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[2]]];
              pbDst[1] = nBlendTableOffset[((uint32_t)pbDst[1] << 8) + (uint32_t)nBlendTableBase[pbSrcStream[1]]];
              *pbDst = nBlendTableOffset[((uint32_t)*pbDst << 8) + (uint32_t)nBlendTableBase[*pbSrcStream]];
              --nFullChunks;
              pbDst += 8;
              pbSrcStream += 8;
            }
        }
      }
    }
}

// 1.14d mac: 0012f108
void __fastcall FASTCMP_DecompressRLEWithBlendAndClip(uint8_t * pRLEData, uint8_t * nDstBase, int32_t nRows, int32_t nStride, int32_t nClipStartX, int32_t nDrawStartX, int32_t nDrawEndX, uint8_t * pPaletteTrans, uint8_t * nBlendTableOffset) {
    int32_t nStartX = nClipStartX;
    uint8_t* pNextRow = nDstBase + nStride;
    while (true) {
        char nToken = (char)*pRLEData++;
        if (nToken < 0) {
            nToken &= 0x7f;
            if (!nToken) {
                if (!--nRows) {
                    return;
                }
                nClipStartX = nStartX;
                nDstBase = pNextRow;
                pNextRow += nStride;
            } else {
                nClipStartX += nToken;
                nDstBase += nToken;
            }
            continue;
        }

        int nSkip = nDrawStartX - nClipStartX;
        if (nSkip < 0) {
            nSkip = 0;
        }
        int nEnd = nDrawEndX - nClipStartX;
        if (nEnd > nToken) {
            nEnd = nToken;
        }
        int nCount = nEnd - nSkip;
        if (nCount > 0) {
            uint8_t* pSrcRun = pRLEData;
            uint8_t* pDstRun = nDstBase;
            pRLEData += nSkip;
            nDstBase += nSkip;
            nCount >>= 3;
            int nRemainder = (nEnd - nSkip) & 7;
            switch (nRemainder) {
                case 7: nDstBase[6] = nBlendTableOffset[(nDstBase[6] << 8) + pPaletteTrans[pRLEData[6]]];
                case 6: nDstBase[5] = nBlendTableOffset[(nDstBase[5] << 8) + pPaletteTrans[pRLEData[5]]];
                case 5: nDstBase[4] = nBlendTableOffset[(nDstBase[4] << 8) + pPaletteTrans[pRLEData[4]]];
                case 4: nDstBase[3] = nBlendTableOffset[(nDstBase[3] << 8) + pPaletteTrans[pRLEData[3]]];
                case 3: nDstBase[2] = nBlendTableOffset[(nDstBase[2] << 8) + pPaletteTrans[pRLEData[2]]];
                case 2: nDstBase[1] = nBlendTableOffset[(nDstBase[1] << 8) + pPaletteTrans[pRLEData[1]]];
                case 1: nDstBase[0] = nBlendTableOffset[(nDstBase[0] << 8) + pPaletteTrans[pRLEData[0]]];
                case 0:
                    nDstBase += nRemainder;
                    pRLEData += nRemainder;
                    while (nCount--) {
                        nDstBase[7] = nBlendTableOffset[(nDstBase[7] << 8) + pPaletteTrans[pRLEData[7]]];
                        nDstBase[6] = nBlendTableOffset[(nDstBase[6] << 8) + pPaletteTrans[pRLEData[6]]];
                        nDstBase[5] = nBlendTableOffset[(nDstBase[5] << 8) + pPaletteTrans[pRLEData[5]]];
                        nDstBase[4] = nBlendTableOffset[(nDstBase[4] << 8) + pPaletteTrans[pRLEData[4]]];
                        nDstBase[3] = nBlendTableOffset[(nDstBase[3] << 8) + pPaletteTrans[pRLEData[3]]];
                        nDstBase[2] = nBlendTableOffset[(nDstBase[2] << 8) + pPaletteTrans[pRLEData[2]]];
                        nDstBase[1] = nBlendTableOffset[(nDstBase[1] << 8) + pPaletteTrans[pRLEData[1]]];
                        nDstBase[0] = nBlendTableOffset[(nDstBase[0] << 8) + pPaletteTrans[pRLEData[0]]];
                        nDstBase += 8;
                        pRLEData += 8;
                    }
            }
            nClipStartX += nToken;
            pRLEData = pSrcRun + nToken;
            nDstBase = pDstRun + nToken;
        } else {
            nClipStartX += nToken;
            pRLEData += nToken;
            nDstBase += nToken;
        }
    }
}

// 1.14d mac: 0012f41c
void __fastcall FASTCMP_DecompressRLEWithLookup2(uint8_t * pbSrcStream, uint8_t * pDst, int32_t nRowCount, int32_t nDstPitch, uint8_t * pLookupTable1, uint8_t * pLookupTable2) {
    uint8_t* pbNextRow = pDst + nDstPitch;
    for (;;) {
      char chToken = (char)*pbSrcStream++;
      if (chToken < 0) {
        chToken &= 0x7f;
        if (!chToken) {
          if (--nRowCount == 0) {
            return;
          }
          pDst = pbNextRow;
          pbNextRow += nDstPitch;
        } else {
          pDst += chToken;
        }
      } else {
        const int nRunLen = chToken;
        int nFullChunks = nRunLen >> 3;
        const uint32_t nRemainder = nRunLen & 7;
        switch (nRemainder) {
          case 7:
            pDst[6] = pLookupTable1[pLookupTable2[pbSrcStream[6]]];
          case 6:
            pDst[5] = pLookupTable1[pLookupTable2[pbSrcStream[5]]];
          case 5:
            pDst[4] = pLookupTable1[pLookupTable2[pbSrcStream[4]]];
          case 4:
            pDst[3] = pLookupTable1[pLookupTable2[pbSrcStream[3]]];
          case 3:
            pDst[2] = pLookupTable1[pLookupTable2[pbSrcStream[2]]];
          case 2:
            pDst[1] = pLookupTable1[pLookupTable2[pbSrcStream[1]]];
          case 1:
            *pDst = pLookupTable1[pLookupTable2[*pbSrcStream]];
          case 0:
            pDst += nRemainder;
            pbSrcStream += nRemainder;
            while (nFullChunks) {
              pDst[7] = pLookupTable1[pLookupTable2[pbSrcStream[7]]];
              pDst[6] = pLookupTable1[pLookupTable2[pbSrcStream[6]]];
              pDst[5] = pLookupTable1[pLookupTable2[pbSrcStream[5]]];
              pDst[4] = pLookupTable1[pLookupTable2[pbSrcStream[4]]];
              pDst[3] = pLookupTable1[pLookupTable2[pbSrcStream[3]]];
              pDst[2] = pLookupTable1[pLookupTable2[pbSrcStream[2]]];
              pDst[1] = pLookupTable1[pLookupTable2[pbSrcStream[1]]];
              *pDst = pLookupTable1[pLookupTable2[*pbSrcStream]];
              --nFullChunks;
              pDst += 8;
              pbSrcStream += 8;
            }
        }
      }
    }
}

// 1.14d mac: 0012f64c
void __fastcall FASTCMP_DecompressRLEWithLookup2AndClip(uint8_t * pbSrcStream, uint8_t * pDstBuffer, int32_t nRowCount, int32_t nDstPitch, int32_t nDrawX, int32_t nClipLeft, int32_t nClipRight, uint8_t * pLookupTable1, uint8_t * pLookupTable2) {
    int32_t nStartX = nDrawX;
    uint8_t* pNextRow = pDstBuffer + nDstPitch;
    while (true) {
        char nToken = (char)*pbSrcStream++;
        if (nToken < 0) {
            nToken &= 0x7f;
            if (!nToken) {
                if (!--nRowCount) {
                    return;
                }
                nDrawX = nStartX;
                pDstBuffer = pNextRow;
                pNextRow += nDstPitch;
            } else {
                nDrawX += nToken;
                pDstBuffer += nToken;
            }
            continue;
        }
        int nSkip = nClipLeft - nDrawX;
        if (nSkip < 0) {
            nSkip = 0;
        }
        int nEnd = nClipRight - nDrawX;
        if (nEnd > nToken) {
            nEnd = nToken;
        }
        int nCount = nEnd - nSkip;
        if (nCount > 0) {
            uint8_t* pSrcRun = pbSrcStream;
            uint8_t* pDstRun = pDstBuffer;
            pbSrcStream += nSkip;
            pDstBuffer += nSkip;
            nCount >>= 3;
            switch ((nEnd - nSkip) & 7) {
                case 7: pDstBuffer[6] = pLookupTable1[pLookupTable2[pbSrcStream[6]]];
                case 6: pDstBuffer[5] = pLookupTable1[pLookupTable2[pbSrcStream[5]]];
                case 5: pDstBuffer[4] = pLookupTable1[pLookupTable2[pbSrcStream[4]]];
                case 4: pDstBuffer[3] = pLookupTable1[pLookupTable2[pbSrcStream[3]]];
                case 3: pDstBuffer[2] = pLookupTable1[pLookupTable2[pbSrcStream[2]]];
                case 2: pDstBuffer[1] = pLookupTable1[pLookupTable2[pbSrcStream[1]]];
                case 1: pDstBuffer[0] = pLookupTable1[pLookupTable2[pbSrcStream[0]]];
                case 0:
                    pDstBuffer += (nEnd - nSkip) & 7;
                    pbSrcStream += (nEnd - nSkip) & 7;
                    if (nCount) {
                        do {
                            pDstBuffer[7] = pLookupTable1[pLookupTable2[pbSrcStream[7]]];
                            pDstBuffer[6] = pLookupTable1[pLookupTable2[pbSrcStream[6]]];
                            pDstBuffer[5] = pLookupTable1[pLookupTable2[pbSrcStream[5]]];
                            pDstBuffer[4] = pLookupTable1[pLookupTable2[pbSrcStream[4]]];
                            pDstBuffer[3] = pLookupTable1[pLookupTable2[pbSrcStream[3]]];
                            pDstBuffer[2] = pLookupTable1[pLookupTable2[pbSrcStream[2]]];
                            pDstBuffer[1] = pLookupTable1[pLookupTable2[pbSrcStream[1]]];
                            pDstBuffer[0] = pLookupTable1[pLookupTable2[pbSrcStream[0]]];
                            --nCount;
                            pDstBuffer += 8;
                            pbSrcStream += 8;
                        } while (nCount);
                    }
            }
            nDrawX += nToken;
            pbSrcStream = pSrcRun + nToken;
            pDstBuffer = pDstRun + nToken;
            continue;
        }
        nDrawX += nToken;
        pbSrcStream += nToken;
        pDstBuffer += nToken;
    }
}

void __fastcall FASTCMP_DecompressRLEWithLookup1(uint8_t * pbSrcStream, uint8_t * pDst, int32_t nRowCount, int32_t nDstPitch, uint8_t * pLookupTable) {
    uint8_t* pbNextRow = pDst + nDstPitch;
    for (;;) {
      char chToken = (char)*pbSrcStream++;
      if (chToken < 0) {
        chToken &= 0x7f;
        if (!chToken) {
          if (--nRowCount == 0) {
            return;
          }
          pDst = pbNextRow;
          pbNextRow += nDstPitch;
        } else {
          pDst += chToken;
        }
      } else {
        const int nRunLen = chToken;
        int nFullChunks = nRunLen >> 3;
        const uint32_t nRemainder = nRunLen & 7;
        switch (nRemainder) {
          case 7:
            pDst[6] = pLookupTable[pbSrcStream[6]];
          case 6:
            pDst[5] = pLookupTable[pbSrcStream[5]];
          case 5:
            pDst[4] = pLookupTable[pbSrcStream[4]];
          case 4:
            pDst[3] = pLookupTable[pbSrcStream[3]];
          case 3:
            pDst[2] = pLookupTable[pbSrcStream[2]];
          case 2:
            pDst[1] = pLookupTable[pbSrcStream[1]];
          case 1:
            *pDst = pLookupTable[*pbSrcStream];
          case 0:
            pDst += nRemainder;
            pbSrcStream += nRemainder;
            while (nFullChunks) {
              pDst[7] = pLookupTable[pbSrcStream[7]];
              pDst[6] = pLookupTable[pbSrcStream[6]];
              pDst[5] = pLookupTable[pbSrcStream[5]];
              pDst[4] = pLookupTable[pbSrcStream[4]];
              pDst[3] = pLookupTable[pbSrcStream[3]];
              pDst[2] = pLookupTable[pbSrcStream[2]];
              pDst[1] = pLookupTable[pbSrcStream[1]];
              *pDst = pLookupTable[*pbSrcStream];
              --nFullChunks;
              pDst += 8;
              pbSrcStream += 8;
            }
        }
      }
    }
}

void __fastcall FASTCMP_DecompressRLEWithLookup1AndClip(uint8_t * pbSrcStream, uint8_t * pDstBuffer, int32_t nRowCount, int32_t nDstPitch, int32_t nDrawX, int32_t nClipLeft, int32_t nClipRight, uint8_t * pLookupTable) {
    int32_t nStartX = nDrawX;
    uint8_t* pNextRow = pDstBuffer + nDstPitch;
    while (true) {
        char nToken = (char)*pbSrcStream++;
        if (nToken < 0) {
            nToken &= 0x7f;
            if (!nToken) {
                if (!--nRowCount) {
                    return;
                }
                nDrawX = nStartX;
                pDstBuffer = pNextRow;
                pNextRow += nDstPitch;
            } else {
                nDrawX += nToken;
                pDstBuffer += nToken;
            }
            continue;
        }
        int nSkip = nClipLeft - nDrawX;
        if (nSkip < 0) {
            nSkip = 0;
        }
        int nCount = nClipRight - nDrawX;
        if (nCount > nToken) {
            nCount = nToken;
        }
        nCount -= nSkip;
        if (nCount > 0) {
            int nBlocks = nCount >> 3;
            uint8_t* pSrcRun = pbSrcStream;
            uint8_t* pDstRun = pDstBuffer;
            pbSrcStream += nSkip;
            pDstBuffer += nSkip;
            nCount &= 7;
            switch (nCount) {
                case 7: pDstBuffer[6] = pLookupTable[pbSrcStream[6]];
                case 6: pDstBuffer[5] = pLookupTable[pbSrcStream[5]];
                case 5: pDstBuffer[4] = pLookupTable[pbSrcStream[4]];
                case 4: pDstBuffer[3] = pLookupTable[pbSrcStream[3]];
                case 3: pDstBuffer[2] = pLookupTable[pbSrcStream[2]];
                case 2: pDstBuffer[1] = pLookupTable[pbSrcStream[1]];
                case 1: pDstBuffer[0] = pLookupTable[pbSrcStream[0]];
                case 0:
                    pDstBuffer += nCount;
                    pbSrcStream += nCount;
                    if (nBlocks) {
                        do {
                            pDstBuffer[7] = pLookupTable[pbSrcStream[7]];
                            pDstBuffer[6] = pLookupTable[pbSrcStream[6]];
                            pDstBuffer[5] = pLookupTable[pbSrcStream[5]];
                            pDstBuffer[4] = pLookupTable[pbSrcStream[4]];
                            pDstBuffer[3] = pLookupTable[pbSrcStream[3]];
                            pDstBuffer[2] = pLookupTable[pbSrcStream[2]];
                            pDstBuffer[1] = pLookupTable[pbSrcStream[1]];
                            pDstBuffer[0] = pLookupTable[pbSrcStream[0]];
                            --nBlocks;
                            pDstBuffer += 8;
                            pbSrcStream += 8;
                        } while (nBlocks);
                    }
            }
            nDrawX += nToken;
            pbSrcStream = pSrcRun + nToken;
            pDstBuffer = pDstRun + nToken;
            continue;
        }
        nDrawX += nToken;
        pbSrcStream += nToken;
        pDstBuffer += nToken;
    }
}

// 1.14d mac: 0012fcd8
void __fastcall FASTCMP_DecompressRLEWithBlend2(uint8_t * pbSrcStream, uint8_t * pbDst, int32_t nRowCount, int32_t nDstPitch, uint8_t * pLookupTable, uint8_t * pBlendTable) {
    uint8_t* pbNextRow = pbDst + nDstPitch;
    for (;;) {
      char chToken = (char)*pbSrcStream++;
      if (chToken < 0) {
        chToken &= 0x7f;
        if (!chToken) {
          if (--nRowCount == 0) {
            return;
          }
          pbDst = pbNextRow;
          pbNextRow += nDstPitch;
        } else {
          pbDst += chToken;
        }
      } else {
        const int nRunLen = chToken;
        int nFullChunks = nRunLen >> 3;
        const uint32_t nRemainder = nRunLen & 7;
        switch (nRemainder) {
          case 7:
            pbDst[6] = pBlendTable[((uint32_t)pbDst[6] << 8) + (uint32_t)pLookupTable[pbSrcStream[6]]];
          case 6:
            pbDst[5] = pBlendTable[((uint32_t)pbDst[5] << 8) + (uint32_t)pLookupTable[pbSrcStream[5]]];
          case 5:
            pbDst[4] = pBlendTable[((uint32_t)pbDst[4] << 8) + (uint32_t)pLookupTable[pbSrcStream[4]]];
          case 4:
            pbDst[3] = pBlendTable[((uint32_t)pbDst[3] << 8) + (uint32_t)pLookupTable[pbSrcStream[3]]];
          case 3:
            pbDst[2] = pBlendTable[((uint32_t)pbDst[2] << 8) + (uint32_t)pLookupTable[pbSrcStream[2]]];
          case 2:
            pbDst[1] = pBlendTable[((uint32_t)pbDst[1] << 8) + (uint32_t)pLookupTable[pbSrcStream[1]]];
          case 1:
            *pbDst = pBlendTable[((uint32_t)*pbDst << 8) + (uint32_t)pLookupTable[*pbSrcStream]];
          case 0:
            pbDst += nRemainder;
            pbSrcStream += nRemainder;
            while (nFullChunks) {
              pbDst[7] = pBlendTable[((uint32_t)pbDst[7] << 8) + (uint32_t)pLookupTable[pbSrcStream[7]]];
              pbDst[6] = pBlendTable[((uint32_t)pbDst[6] << 8) + (uint32_t)pLookupTable[pbSrcStream[6]]];
              pbDst[5] = pBlendTable[((uint32_t)pbDst[5] << 8) + (uint32_t)pLookupTable[pbSrcStream[5]]];
              pbDst[4] = pBlendTable[((uint32_t)pbDst[4] << 8) + (uint32_t)pLookupTable[pbSrcStream[4]]];
              pbDst[3] = pBlendTable[((uint32_t)pbDst[3] << 8) + (uint32_t)pLookupTable[pbSrcStream[3]]];
              pbDst[2] = pBlendTable[((uint32_t)pbDst[2] << 8) + (uint32_t)pLookupTable[pbSrcStream[2]]];
              pbDst[1] = pBlendTable[((uint32_t)pbDst[1] << 8) + (uint32_t)pLookupTable[pbSrcStream[1]]];
              *pbDst = pBlendTable[((uint32_t)*pbDst << 8) + (uint32_t)pLookupTable[*pbSrcStream]];
              --nFullChunks;
              pbDst += 8;
              pbSrcStream += 8;
            }
        }
      }
    }
}

// 1.14d mac: 0012ffc0
void __fastcall FASTCMP_DecompressRLEWithBlend2AndClip(uint8_t * pbSrcStream, uint8_t * pDstBuffer, int32_t nRowCount, int32_t nDstPitch, int32_t nDrawX, int32_t nClipLeft, int32_t nClipRight, uint8_t * pLookupTable, uint8_t * pBlendTable) {
    int32_t nStartX = nDrawX;
    uint8_t* pNextRow = pDstBuffer + nDstPitch;
    while (true) {
        char nToken = (char)*pbSrcStream++;
        if (nToken < 0) {
            nToken &= 0x7f;
            if (!nToken) {
                if (!--nRowCount) {
                    return;
                }
                nDrawX = nStartX;
                pDstBuffer = pNextRow;
                pNextRow += nDstPitch;
            } else {
                nDrawX += nToken;
                pDstBuffer += nToken;
            }
        } else {
        int nSkip = nClipLeft - nDrawX;
        if (nSkip < 0) {
            nSkip = 0;
        }
        int nEnd = nClipRight - nDrawX;
        if (nEnd > nToken) {
            nEnd = nToken;
        }
        int nCount = nEnd - nSkip;
        if (nCount > 0) {
            int nBlocks = nCount >> 3;
            uint8_t* pSrcRun = pbSrcStream;
            uint8_t* pDstRun = pDstBuffer;
            pbSrcStream += nSkip;
            pDstBuffer += nSkip;
            int nRemainder = nCount & 7;
            switch (nRemainder) {
                case 7: pDstBuffer[6] = pBlendTable[(pDstBuffer[6] << 8) + pLookupTable[pbSrcStream[6]]];
                case 6: pDstBuffer[5] = pBlendTable[(pDstBuffer[5] << 8) + pLookupTable[pbSrcStream[5]]];
                case 5: pDstBuffer[4] = pBlendTable[(pDstBuffer[4] << 8) + pLookupTable[pbSrcStream[4]]];
                case 4: pDstBuffer[3] = pBlendTable[(pDstBuffer[3] << 8) + pLookupTable[pbSrcStream[3]]];
                case 3: pDstBuffer[2] = pBlendTable[(pDstBuffer[2] << 8) + pLookupTable[pbSrcStream[2]]];
                case 2: pDstBuffer[1] = pBlendTable[(pDstBuffer[1] << 8) + pLookupTable[pbSrcStream[1]]];
                case 1: pDstBuffer[0] = pBlendTable[(pDstBuffer[0] << 8) + pLookupTable[pbSrcStream[0]]];
                case 0:
                    pDstBuffer += nRemainder;
                    pbSrcStream += nRemainder;
                    while (nBlocks) {
                        pDstBuffer[7] = pBlendTable[(pDstBuffer[7] << 8) + pLookupTable[pbSrcStream[7]]];
                        pDstBuffer[6] = pBlendTable[(pDstBuffer[6] << 8) + pLookupTable[pbSrcStream[6]]];
                        pDstBuffer[5] = pBlendTable[(pDstBuffer[5] << 8) + pLookupTable[pbSrcStream[5]]];
                        pDstBuffer[4] = pBlendTable[(pDstBuffer[4] << 8) + pLookupTable[pbSrcStream[4]]];
                        pDstBuffer[3] = pBlendTable[(pDstBuffer[3] << 8) + pLookupTable[pbSrcStream[3]]];
                        pDstBuffer[2] = pBlendTable[(pDstBuffer[2] << 8) + pLookupTable[pbSrcStream[2]]];
                        pDstBuffer[1] = pBlendTable[(pDstBuffer[1] << 8) + pLookupTable[pbSrcStream[1]]];
                        pDstBuffer[0] = pBlendTable[(pDstBuffer[0] << 8) + pLookupTable[pbSrcStream[0]]];
                        --nBlocks;
                        pDstBuffer += 8;
                        pbSrcStream += 8;
                    }
            }
            nDrawX += nToken;
            pbSrcStream = pSrcRun + nToken;
            pDstBuffer = pDstRun + nToken;
        } else {
            nDrawX += nToken;
            pbSrcStream += nToken;
            pDstBuffer += nToken;
        }
        }
    }
}

void __fastcall FASTCMP_DecompressRLEWithLookup1_v2(uint8_t * pbSrcStream, uint8_t * pDst, int32_t nRowCount, int32_t nDstPitch, uint8_t * pLookupTable) {
    uint8_t* pbNextRow = pDst + nDstPitch;
    for (;;) {
      char chToken = (char)*pbSrcStream++;
      if (chToken < 0) {
        chToken &= 0x7f;
        if (!chToken) {
          if (--nRowCount == 0) {
            return;
          }
          pDst = pbNextRow;
          pbNextRow += nDstPitch;
        } else {
          pDst += chToken;
        }
      } else {
        const int nRunLen = chToken;
        int nFullChunks = nRunLen >> 3;
        const uint32_t nRemainder = nRunLen & 7;
        switch (nRemainder) {
          case 7:
            pDst[6] = pLookupTable[pbSrcStream[6]];
          case 6:
            pDst[5] = pLookupTable[pbSrcStream[5]];
          case 5:
            pDst[4] = pLookupTable[pbSrcStream[4]];
          case 4:
            pDst[3] = pLookupTable[pbSrcStream[3]];
          case 3:
            pDst[2] = pLookupTable[pbSrcStream[2]];
          case 2:
            pDst[1] = pLookupTable[pbSrcStream[1]];
          case 1:
            *pDst = pLookupTable[*pbSrcStream];
          case 0:
            pDst += nRemainder;
            pbSrcStream += nRemainder;
            while (nFullChunks) {
              pDst[7] = pLookupTable[pbSrcStream[7]];
              pDst[6] = pLookupTable[pbSrcStream[6]];
              pDst[5] = pLookupTable[pbSrcStream[5]];
              pDst[4] = pLookupTable[pbSrcStream[4]];
              pDst[3] = pLookupTable[pbSrcStream[3]];
              pDst[2] = pLookupTable[pbSrcStream[2]];
              pDst[1] = pLookupTable[pbSrcStream[1]];
              *pDst = pLookupTable[*pbSrcStream];
              --nFullChunks;
              pDst += 8;
              pbSrcStream += 8;
            }
        }
      }
    }
}

void __fastcall FASTCMP_DecompressRLEWithLookup1AndClip_v2(uint8_t * pbSrcStream, uint8_t * pDstBuffer, int32_t nRowCount, int32_t nDstPitch, int32_t nDrawX, int32_t nClipLeft, int32_t nClipRight, uint8_t * pLookupTable) {
    int32_t nStartX = nDrawX;
    uint8_t* pNextRow = pDstBuffer + nDstPitch;
    while (true) {
        char nToken = (char)*pbSrcStream++;
        if (nToken < 0) {
            nToken &= 0x7f;
            if (!nToken) {
                if (!--nRowCount) {
                    return;
                }
                nDrawX = nStartX;
                pDstBuffer = pNextRow;
                pNextRow += nDstPitch;
            } else {
                nDrawX += nToken;
                pDstBuffer += nToken;
            }
            continue;
        }
        int nSkip = nClipLeft - nDrawX;
        if (nSkip < 0) {
            nSkip = 0;
        }
        int nCount = nClipRight - nDrawX;
        if (nCount > nToken) {
            nCount = nToken;
        }
        nCount -= nSkip;
        if (nCount > 0) {
            int nBlocks = nCount >> 3;
            uint8_t* pSrcRun = pbSrcStream;
            uint8_t* pDstRun = pDstBuffer;
            pbSrcStream += nSkip;
            pDstBuffer += nSkip;
            nCount &= 7;
            switch (nCount) {
                case 7: pDstBuffer[6] = pLookupTable[pbSrcStream[6]];
                case 6: pDstBuffer[5] = pLookupTable[pbSrcStream[5]];
                case 5: pDstBuffer[4] = pLookupTable[pbSrcStream[4]];
                case 4: pDstBuffer[3] = pLookupTable[pbSrcStream[3]];
                case 3: pDstBuffer[2] = pLookupTable[pbSrcStream[2]];
                case 2: pDstBuffer[1] = pLookupTable[pbSrcStream[1]];
                case 1: pDstBuffer[0] = pLookupTable[pbSrcStream[0]];
                case 0:
                    pDstBuffer += nCount;
                    pbSrcStream += nCount;
                    if (nBlocks) {
                        do {
                            pDstBuffer[7] = pLookupTable[pbSrcStream[7]];
                            pDstBuffer[6] = pLookupTable[pbSrcStream[6]];
                            pDstBuffer[5] = pLookupTable[pbSrcStream[5]];
                            pDstBuffer[4] = pLookupTable[pbSrcStream[4]];
                            pDstBuffer[3] = pLookupTable[pbSrcStream[3]];
                            pDstBuffer[2] = pLookupTable[pbSrcStream[2]];
                            pDstBuffer[1] = pLookupTable[pbSrcStream[1]];
                            pDstBuffer[0] = pLookupTable[pbSrcStream[0]];
                            --nBlocks;
                            pDstBuffer += 8;
                            pbSrcStream += 8;
                        } while (nBlocks);
                    }
            }
            nDrawX += nToken;
            pbSrcStream = pSrcRun + nToken;
            pDstBuffer = pDstRun + nToken;
            continue;
        }
        nDrawX += nToken;
        pbSrcStream += nToken;
        pDstBuffer += nToken;
    }
}

// 1.14d mac: 001306cc
void __fastcall FASTCMP_DecompressRLEWithBlend3(uint8_t * pbSrcStream, uint8_t * pbDst, int32_t nRowCount, int32_t nDstPitch, uint8_t * pBlendTable) {
    uint8_t* pbNextRow = pbDst + nDstPitch;
    for (;;) {
      char chToken = (char)*pbSrcStream++;
      if (chToken < 0) {
        chToken &= 0x7f;
        if (!chToken) {
          if (--nRowCount == 0) {
            return;
          }
          pbDst = pbNextRow;
          pbNextRow += nDstPitch;
        } else {
          pbDst += chToken;
        }
      } else {
        const int nRunLen = chToken;
        int nFullChunks = nRunLen >> 3;
        const uint32_t nRemainder = nRunLen & 7;
        switch (nRemainder) {
          case 7:
            pbDst[6] = pBlendTable[(uint32_t)pbSrcStream[6] + ((uint32_t)pbDst[6] << 8)];
          case 6:
            pbDst[5] = pBlendTable[(uint32_t)pbSrcStream[5] + ((uint32_t)pbDst[5] << 8)];
          case 5:
            pbDst[4] = pBlendTable[(uint32_t)pbSrcStream[4] + ((uint32_t)pbDst[4] << 8)];
          case 4:
            pbDst[3] = pBlendTable[(uint32_t)pbSrcStream[3] + ((uint32_t)pbDst[3] << 8)];
          case 3:
            pbDst[2] = pBlendTable[(uint32_t)pbSrcStream[2] + ((uint32_t)pbDst[2] << 8)];
          case 2:
            pbDst[1] = pBlendTable[(uint32_t)pbSrcStream[1] + ((uint32_t)pbDst[1] << 8)];
          case 1:
            *pbDst = pBlendTable[(uint32_t)*pbSrcStream + ((uint32_t)*pbDst << 8)];
          case 0:
            pbDst += nRemainder;
            pbSrcStream += nRemainder;
            while (nFullChunks) {
              pbDst[7] = pBlendTable[(uint32_t)pbSrcStream[7] + ((uint32_t)pbDst[7] << 8)];
              pbDst[6] = pBlendTable[(uint32_t)pbSrcStream[6] + ((uint32_t)pbDst[6] << 8)];
              pbDst[5] = pBlendTable[(uint32_t)pbSrcStream[5] + ((uint32_t)pbDst[5] << 8)];
              pbDst[4] = pBlendTable[(uint32_t)pbSrcStream[4] + ((uint32_t)pbDst[4] << 8)];
              pbDst[3] = pBlendTable[(uint32_t)pbSrcStream[3] + ((uint32_t)pbDst[3] << 8)];
              pbDst[2] = pBlendTable[(uint32_t)pbSrcStream[2] + ((uint32_t)pbDst[2] << 8)];
              pbDst[1] = pBlendTable[(uint32_t)pbSrcStream[1] + ((uint32_t)pbDst[1] << 8)];
              *pbDst = pBlendTable[(uint32_t)*pbSrcStream + ((uint32_t)*pbDst << 8)];
              --nFullChunks;
              pbDst += 8;
              pbSrcStream += 8;
            }
        }
      }
    }
}

// 1.14d mac: 0013093c
void __fastcall FASTCMP_DecompressRLEWithBlend3AndClip(uint8_t * pbSrcStream, uint8_t * pDstBuffer, int32_t nRowCount, int32_t nDstPitch, int32_t nDrawX, int32_t nClipLeft, int32_t nClipRight, uint8_t * pBlendTable) {
    int32_t nStartX = nDrawX;
    uint8_t* pNextRow = pDstBuffer + nDstPitch;
    while (true) {
        char nToken = (char)*pbSrcStream++;
        if (nToken < 0) {
            nToken &= 0x7f;
            if (!nToken) {
                if (!--nRowCount) {
                    return;
                }
                nDrawX = nStartX;
                pDstBuffer = pNextRow;
                pNextRow += nDstPitch;
            } else {
                nDrawX += nToken;
                pDstBuffer += nToken;
            }
            continue;
        }
        int nSkip = nClipLeft - nDrawX;
        if (nSkip < 0) {
            nSkip = 0;
        }
        int nCount = nClipRight - nDrawX;
        if (nCount > nToken) {
            nCount = nToken;
        }
        nCount -= nSkip;
        if (nCount > 0) {
            int nBlocks = nCount >> 3;
            uint8_t* pSrcRun = pbSrcStream;
            uint8_t* pDstRun = pDstBuffer;
            pbSrcStream += nSkip;
            pDstBuffer += nSkip;
            nCount &= 7;
            switch (nCount) {
                case 7: pDstBuffer[6] = pBlendTable[(pDstBuffer[6] << 8) + pbSrcStream[6]];
                case 6: pDstBuffer[5] = pBlendTable[(pDstBuffer[5] << 8) + pbSrcStream[5]];
                case 5: pDstBuffer[4] = pBlendTable[(pDstBuffer[4] << 8) + pbSrcStream[4]];
                case 4: pDstBuffer[3] = pBlendTable[(pDstBuffer[3] << 8) + pbSrcStream[3]];
                case 3: pDstBuffer[2] = pBlendTable[(pDstBuffer[2] << 8) + pbSrcStream[2]];
                case 2: pDstBuffer[1] = pBlendTable[(pDstBuffer[1] << 8) + pbSrcStream[1]];
                case 1: pDstBuffer[0] = pBlendTable[(pDstBuffer[0] << 8) + pbSrcStream[0]];
                case 0:
                    if (nBlocks) {
                        pDstBuffer += nCount;
                        pbSrcStream += nCount;
                        do {
                            pDstBuffer[7] = pBlendTable[(pDstBuffer[7] << 8) + pbSrcStream[7]];
                            pDstBuffer[6] = pBlendTable[(pDstBuffer[6] << 8) + pbSrcStream[6]];
                            pDstBuffer[5] = pBlendTable[(pDstBuffer[5] << 8) + pbSrcStream[5]];
                            pDstBuffer[4] = pBlendTable[(pDstBuffer[4] << 8) + pbSrcStream[4]];
                            pDstBuffer[3] = pBlendTable[(pDstBuffer[3] << 8) + pbSrcStream[3]];
                            pDstBuffer[2] = pBlendTable[(pDstBuffer[2] << 8) + pbSrcStream[2]];
                            pDstBuffer[1] = pBlendTable[(pDstBuffer[1] << 8) + pbSrcStream[1]];
                            pDstBuffer[0] = pBlendTable[(pDstBuffer[0] << 8) + pbSrcStream[0]];
                            --nBlocks;
                            pDstBuffer += 8;
                            pbSrcStream += 8;
                        } while (nBlocks);
                    }
            }
            nDrawX += nToken;
            pbSrcStream = pSrcRun + nToken;
            pDstBuffer = pDstRun + nToken;
            continue;
        }
        nDrawX += nToken;
        pbSrcStream += nToken;
        pDstBuffer += nToken;
    }
}

// Decompress RLE image data - dispatcher to choose optimal decompression path
// 1.14d mac: 00130c01
void __fastcall FASTCMP_DecompressRLEDispatcher(uint8_t * pImageHeader, uint8_t * pbDecompressedOutput, int32_t nDrawX, int32_t nClipLeft, int32_t nClipRight, uint32_t nDstPitch, int32_t nStartRow, int32_t nRowCount, uint8_t * pLookupTable1, uint8_t * pBlendTable, uint8_t * pLookupTable2) {
    int32_t nStartX = nDrawX;
    int nWidth = ((DC6Block*)pImageHeader)->nWidth;
    if (nDstPitch < (uint32_t)nWidth) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 1514);
        exit(-1);
    }
    if ((uint32_t)(nStartRow + nRowCount) > (uint32_t)((DC6Block*)pImageHeader)->nHeight) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 1515);
        exit(-1);
    }

    uint8_t* pbSrc = FASTCMP_SkipRLERows((uint8_t*)((DC6Block*)pImageHeader)->data, nStartRow);
    int32_t nStride = (((DC6Block*)pImageHeader)->nFlip & 1) ? nDstPitch : -(int32_t)nDstPitch;

    if (gbCodecUseFallbackDecompressor) {
        uint8_t* pbNextRow = pbDecompressedOutput + nStride;
        while (true) {
            char nToken = (char)*pbSrc++;
            if (nToken < 0) {
                nToken &= 0x7f;
                if (!nToken) {
                    nDrawX = nStartX;
                    pbDecompressedOutput = pbNextRow;
                    pbNextRow += nStride;
                    if (!--nRowCount) {
                        return;
                    }
                } else {
                    nDrawX += nToken;
                    pbDecompressedOutput += nToken;
                }
                continue;
            }

            int nRun = nToken;
            uint8_t* pbSrcEnd = pbSrc + nRun;
            uint8_t* pbDstEnd = pbDecompressedOutput + nRun;
            int nCount = nRun;
            if (nClipLeft || nClipRight) {
                int nSkip = nClipLeft - nDrawX > 0 ? nClipLeft - nDrawX : 0;
                int nEnd = nClipRight - nDrawX > 0 ? nClipRight - nDrawX : 0;
                nEnd = nEnd < nRun ? nEnd : nRun;
                nCount = nEnd - nSkip;
                if (nCount <= 0) {
                    nCount = 0;
                } else {
                    pbDecompressedOutput += nSkip;
                    pbSrc += nSkip;
                }
            }

            uint8_t* pbSrcStop = pbSrc + nCount;
            if (pLookupTable1) {
                if (pBlendTable) {
                    while (pbSrc < pbSrcStop) {
                        *pbDecompressedOutput = pBlendTable[pLookupTable1[*pbSrc] + (*pbDecompressedOutput << 8)];
                        ++pbSrc;
                        ++pbDecompressedOutput;
                    }
                } else if (pLookupTable2) {
                    while (pbSrc < pbSrcStop) {
                        *pbDecompressedOutput = pLookupTable1[pLookupTable2[*pbSrc]];
                        ++pbSrc;
                        ++pbDecompressedOutput;
                    }
                } else {
                    while (pbSrc < pbSrcStop) {
                        *pbDecompressedOutput = pLookupTable1[*pbSrc];
                        ++pbSrc;
                        ++pbDecompressedOutput;
                    }
                }
            } else if (pLookupTable2) {
                if (pBlendTable) {
                    while (pbSrc < pbSrcStop) {
                        *pbDecompressedOutput = pBlendTable[pLookupTable2[*pbSrc] + (*pbDecompressedOutput << 8)];
                        ++pbSrc;
                        ++pbDecompressedOutput;
                    }
                } else {
                    while (pbSrc < pbSrcStop) {
                        *pbDecompressedOutput = pLookupTable2[*pbSrc];
                        ++pbSrc;
                        ++pbDecompressedOutput;
                    }
                }
            } else if (pBlendTable) {
                while (pbSrc < pbSrcStop) {
                    *pbDecompressedOutput = pBlendTable[*pbSrc + (*pbDecompressedOutput << 8)];
                    ++pbSrc;
                    ++pbDecompressedOutput;
                }
            } else {
                while (pbSrc < pbSrcStop) {
                    *pbDecompressedOutput = *pbSrc;
                    ++pbSrc;
                    ++pbDecompressedOutput;
                }
            }

            nDrawX += nRun;
            pbSrc = pbSrcEnd;
            pbDecompressedOutput = pbDstEnd;
        }
    }

    BOOL bNoClip = (!nClipLeft && !nClipRight) || (nDrawX >= nClipLeft && nDrawX + nWidth < nClipRight);
    if (pLookupTable1) {
        if (pBlendTable) {
            if (bNoClip) {
                FASTCMP_DecompressRLEWithBlend(pbSrc, pbDecompressedOutput, nRowCount, nStride, pLookupTable1, pBlendTable);
            } else {
                FASTCMP_DecompressRLEWithBlendAndClip(pbSrc, pbDecompressedOutput, nRowCount, nStride, nDrawX, nClipLeft, nClipRight, pLookupTable1, pBlendTable);
            }
        } else if (pLookupTable2) {
            if (bNoClip) {
                FASTCMP_DecompressRLEWithLookup2(pbSrc, pbDecompressedOutput, nRowCount, nStride, pLookupTable1, pLookupTable2);
            } else {
                FASTCMP_DecompressRLEWithLookup2AndClip(pbSrc, pbDecompressedOutput, nRowCount, nStride, nDrawX, nClipLeft, nClipRight, pLookupTable1, pLookupTable2);
            }
        } else {
            if (bNoClip) {
                FASTCMP_DecompressRLEWithLookup1(pbSrc, pbDecompressedOutput, nRowCount, nStride, pLookupTable1);
            } else {
                FASTCMP_DecompressRLEWithLookup1AndClip(pbSrc, pbDecompressedOutput, nRowCount, nStride, nDrawX, nClipLeft, nClipRight, pLookupTable1);
            }
        }
    } else if (pLookupTable2) {
        if (pBlendTable) {
            if (bNoClip) {
                FASTCMP_DecompressRLEWithBlend2(pbSrc, pbDecompressedOutput, nRowCount, nStride, pLookupTable2, pBlendTable);
            } else {
                FASTCMP_DecompressRLEWithBlend2AndClip(pbSrc, pbDecompressedOutput, nRowCount, nStride, nDrawX, nClipLeft, nClipRight, pLookupTable2, pBlendTable);
            }
        } else {
            if (bNoClip) {
                FASTCMP_DecompressRLEWithLookup1_v2(pbSrc, pbDecompressedOutput, nRowCount, nStride, pLookupTable2);
            } else {
                FASTCMP_DecompressRLEWithLookup1AndClip_v2(pbSrc, pbDecompressedOutput, nRowCount, nStride, nDrawX, nClipLeft, nClipRight, pLookupTable2);
            }
        }
    } else if (pBlendTable) {
        if (bNoClip) {
            FASTCMP_DecompressRLEWithBlend3(pbSrc, pbDecompressedOutput, nRowCount, nStride, pBlendTable);
        } else {
            FASTCMP_DecompressRLEWithBlend3AndClip(pbSrc, pbDecompressedOutput, nRowCount, nStride, nDrawX, nClipLeft, nClipRight, pBlendTable);
        }
    } else {
        if (bNoClip) {
            FASTCMP_DecompressRLE(pbSrc, pbDecompressedOutput, nRowCount, nStride);
        } else {
            FASTCMP_DecompressRLEWithClip(pbSrc, pbDecompressedOutput, nRowCount, nStride, nDrawX, nClipLeft, nClipRight);
        }
    }
}

void __stdcall DRAW_DebugFillRect(uint8_t * nRowStart, int32_t nRowStride) {
    uint8_t* pRow = nRowStart;
    int nTableRow = 0;
    for (int i = 0; i < 40; i++) {
      int nOffset = gnFastCmpEffectMapMaxRow[i] + nTableRow;
      uint8_t* pbPixel = pRow + gnFastCmpEffectMapMaxRow[i];
      uint8_t* pEnd = pRow + min(gnFastCmpEffectMapMinRow[i], 0x29);
      while (pbPixel < pEnd) {
        *pbPixel = pbPixel[gaFastCmpEffectPixelOffsetTable[nOffset]];
        pbPixel++;
        nOffset++;
      }

      nOffset = gnFastCmpEffectMapMinRow[i] + nTableRow;
      pbPixel = pRow + gnFastCmpEffectMapMinRow[i];
      pEnd = pRow + max(0x28, gnFastCmpEffectMapMaxRow[i]);
      while (pbPixel > pEnd) {
        *pbPixel = pbPixel[gaFastCmpEffectPixelOffsetTable[nOffset]];
        pbPixel--;
        nOffset--;
      }

      nTableRow += 0x50;
      pRow += nRowStride;
    }

    pRow = nRowStart + nRowStride * 0x4f;
    nTableRow = 0x18b0;
    for (int i = 0x4f; i >= 40; i--) {
      int nOffset = gnFastCmpEffectMapMaxRow[i] + nTableRow;
      uint8_t* pbPixel = pRow + gnFastCmpEffectMapMaxRow[i];
      uint8_t* pEnd = pRow + min(gnFastCmpEffectMapMinRow[i], 0x29);
      while (pbPixel < pEnd) {
        *pbPixel = pbPixel[gaFastCmpEffectPixelOffsetTable[nOffset]];
        pbPixel++;
        nOffset++;
      }

      nOffset = gnFastCmpEffectMapMinRow[i] + nTableRow;
      pbPixel = pRow + gnFastCmpEffectMapMinRow[i];
      pEnd = pRow + max(0x28, gnFastCmpEffectMapMaxRow[i]);
      while (pbPixel > pEnd) {
        *pbPixel = pbPixel[gaFastCmpEffectPixelOffsetTable[nOffset]];
        pbPixel--;
        nOffset--;
      }

      nTableRow -= 0x50;
      pRow -= nRowStride;
    }
}

void __fastcall FASTCMP_DecompressRLEWithAlpha(DC6Block * pFrameBlock, BYTE * pDst, int32_t nDrawX, int32_t nClipLeft, int32_t nClipRight, uint32_t nDstPitch, int32_t nSkipRows, int32_t nRowCount, BYTE * pBlendTable, uint8_t byBlendColor) {
    int32_t nStartX = nDrawX;
    if (nDstPitch < (uint32_t)pFrameBlock->nWidth) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 1871);
        exit(-1);
    }

    char* pbSrc = (char*)FASTCMP_SkipRLERows((uint8_t*)pFrameBlock->data, nSkipRows * 2);
    int nStep = -(int)nDstPitch;
    uint8_t* pNextRow = pDst + nStep;
    while (true) {
        char nToken = *pbSrc++;
        if (nToken < 0) {
            nToken &= 0x7f;
            if (!nToken) {
                pDst = pNextRow - 1;
                pNextRow += nStep - 1;
                --nStartX;
                nDrawX = nStartX;
                if (!--nRowCount) {
                    return;
                }
                do {
                    nToken = *pbSrc++;
                    if (nToken > 0) {
                        pbSrc += nToken;
                    } else {
                        nToken &= 0x7f;
                    }
                } while (nToken);
            } else {
                nDrawX += nToken;
                pDst += nToken;
            }
            continue;
        }

        int nCount = nToken;
        uint8_t* pNext = pDst + nCount;
        int nLength = nCount;
        if (nClipLeft || nClipRight) {
            int nLeft = nClipLeft - nDrawX > 0 ? nClipLeft - nDrawX : 0;
            int nRight = nClipRight - nDrawX > 0 ? nClipRight - nDrawX : 0;
            nLength = (nRight < nCount ? nRight : nCount) - nLeft;
            if (nLength <= 0) {
                nLength = 0;
            } else {
                pDst += nLeft;
            }
        }
        if (nLength) {
            if (pBlendTable) {
                uint8_t* pEnd = pDst + nLength;
                while (pDst < pEnd) {
                    *pDst = pBlendTable[(*pDst << 8) + byBlendColor];
                    ++pDst;
                }
            } else {
                memset(pDst, byBlendColor, nLength);
            }
        }
        nDrawX += nCount;
        pDst = pNext;
        pbSrc += nCount;
    }
}

} // namespace D2CMP::SRC::FastCmp