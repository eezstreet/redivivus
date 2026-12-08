#include "Source/Storm/Source/SBMP.h"
#include "Source/Storm/Source/SErr.h"
#include "Source/Storm/Source/SMem.h"
#include "Source/Storm/Source/SSTR.h"
#include "Source/D2Headers/d2_platform.h"
static_assert(sizeof(void*) != 4 || sizeof(D2GifLzwEncoderStrc) == 0x134, "SMemZero(sizeof(D2GifLzwEncoderStrc)): the 32-bit layout must be the 0x134 bytes 1.14d clears");

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


#ifndef RECON_FPTD_pfnSBmpAllocCallback
#define RECON_FPTD_pfnSBmpAllocCallback
typedef void * (__stdcall *pfnSBmpAllocCallback)(uint32_t nSize);
#endif

#define HSIZE 5003 // GIF LZW hash table size for 80% occupancy

// One palette entry as GIF and PCX files store it.
struct D2SBmpRgbTripleStrc {
    uint8_t byRed;
    uint8_t byGreen;
    uint8_t byBlue;
};
static_assert(sizeof(D2SBmpRgbTripleStrc) == 3, "GIF/PCX palette entries are 3 bytes");

// The GIF87a logical screen header.
D2_PACKED_BEGIN struct __attribute__((packed)) D2SBmpGifHeaderStrc {
    char aSignature[6];
    uint16_t wWidth;
    uint16_t wHeight;
    uint8_t nFlags;
    uint8_t nBackgroundIndex;
    uint8_t nReserved;
}; D2_PACKED_END
static_assert(sizeof(D2SBmpGifHeaderStrc) == 13, "the GIF header is 13 bytes");

// The GIF image descriptor that follows the ',' separator.
D2_PACKED_BEGIN struct __attribute__((packed)) D2SBmpGifImageDescStrc {
    uint16_t wX;
    uint16_t wY;
    uint16_t wWidth;
    uint16_t wHeight;
    uint8_t nFlags;
    uint8_t nCodeSize;
}; D2_PACKED_END
static_assert(sizeof(D2SBmpGifImageDescStrc) == 10, "the GIF image descriptor is 10 bytes");
static_assert(sizeof(D2TgaHeaderStrc) == 0x12, "the TGA file header is 0x12 bytes");

namespace Storm::Source::SBMP {

// Validates TGA file header structure. Checks image type (1, 2, 9, or 10), color map type (0 or 1), bit depth (8, 24, or 32), and verifies image dimensions are within valid range (< 257).
static BOOL __stdcall SBMP_ValidateTGAHeader(TGAHeaderStrc * descriptor) {
    uint8_t nImageType = descriptor->nImageType;
    if ((nImageType == '\x01' || nImageType == '\x02' || nImageType == '\t' || nImageType == '\n') && (descriptor->nColorMapType == '\0' && (descriptor->nPixelDepth == '\x18' && !(descriptor->nDescriptor & 0xf) || descriptor->nPixelDepth == ' ' && (descriptor->nDescriptor & 0xf) == 8) || descriptor->nColorMapType == '\x01' && descriptor->nPixelDepth == '\b' && descriptor->nCMapLength + descriptor->nCMapFirst <= 0x100 && (descriptor->nCMapEntrySize == '\x18' || descriptor->nCMapEntrySize == ' ')) && !(descriptor->nDescriptor & 0xc0)) {
      return 1;
    }

    return 0;
}

// Decodes TGA color map (palette) into RGBA format. Reads palette entries from file, converts BGR(A) to RGBA byte order, and pads with alpha channel if needed. Supports 3 or 4 bytes per palette entry.
static BOOL __fastcall SBMP_DecodeTGAPalette(D2TgaHeaderStrc * pHeader, uint8_t * pPaletteData, int nPaletteDataSize, uint32_t * pPaletteOut) {
    int nBytesPerEntry = (pHeader->byColorMapEntrySize + 7) / 8;
    int nIndex = pHeader->wColorMapFirst;
    int nEnd = nIndex + pHeader->wColorMapLength;
    if ((nEnd - nIndex) * nBytesPerEntry != nPaletteDataSize) {
      return 0;
    }

    SMem::SMemZero(pPaletteOut, nIndex * sizeof(*pPaletteOut));
    for (; nIndex < nEnd; nIndex++) {
      uint8_t* pDstEntry = (uint8_t*)&pPaletteOut[nIndex];
      pDstEntry[0] = pPaletteData[2];
      pDstEntry[1] = pPaletteData[1];
      pDstEntry[2] = pPaletteData[0];
      pDstEntry[3] = nBytesPerEntry > 3 ? pPaletteData[3] : 0;
      pPaletteData += nBytesPerEntry;
    }

    SMem::SMemZero(pPaletteOut + nIndex, (256 - nIndex) * sizeof(*pPaletteOut));
    return 1;
}

// Decodes TGA pixel data into output buffer. Handles both uncompressed (type 1/2) and RLE-compressed (type 9/10) formats. Supports horizontal/vertical flipping via image descriptor flags. Processes raw runs and repeat runs for RLE.
static BOOL __fastcall SBMP_DecodeTGAPixels(D2TgaHeaderStrc * pHeader, uint8_t * pSrcData, int nSrcDataSize, uint8_t * pDstPixels, int nMaxBytes) {
    uint8_t* pOut = pDstPixels;
    int nWidth = pHeader->wWidth;
    int nHeight = pHeader->wHeight;
    int nBytesPerPixel = (pHeader->byPixelDepth + 7) / 8;
    int nImageSize = nBytesPerPixel * nHeight * nWidth;
    int nSize = nMaxBytes < nImageSize ? nMaxBytes : nImageSize;

    uint8_t bRightToLeft = pHeader->bRightToLeft;
    int nStepX = bRightToLeft ? -nBytesPerPixel : nBytesPerPixel;
    uint8_t bTopToBottom = pHeader->bTopToBottom;
    int nRowStep;
    if (bTopToBottom) {
      nRowStep = (nBytesPerPixel - nStepX) * nWidth;
    } else {
      nRowStep = -((nStepX + nBytesPerPixel) * nWidth);
    }

    if (bRightToLeft) {
      pOut = pDstPixels + (nWidth - 1) * nBytesPerPixel;
    }
    if (!bTopToBottom) {
      pOut += (nHeight - 1) * nBytesPerPixel * nWidth;
    }

    switch (pHeader->byImageType) {
      case 1:
      case 2: {
        if (nSrcDataSize < nSize) {
          return 0;
        }
        if (!bRightToLeft && bTopToBottom) {
          SMem::SMemCopy(pOut, pSrcData, nSize);
          break;
        }

        int nCount = nSize / nBytesPerPixel;
        int nColumn = nWidth;
        while (nCount--) {
          switch (nBytesPerPixel) {
            case 4:
              *(uint32_t*)pOut = *(uint32_t*)pSrcData;
              break;
            case 3:
              pOut[2] = pSrcData[2];
            case 2:
              pOut[1] = pSrcData[1];
            case 1:
              pOut[0] = pSrcData[0];
          }

          pOut += nStepX;
          if (!--nColumn) {
            nColumn = nWidth;
            pOut += nRowStep;
          }

          pSrcData += nBytesPerPixel;
        }
        break;
      }
      case 9:
      case 10: {
        int nPixels = nSize / nBytesPerPixel;
        int nColumn = nWidth;
        uint8_t* pSrcEnd = pSrcData + nSrcDataSize;
        while (nPixels) {
          if (pSrcData >= pSrcEnd) {
            return 1;
          }

          int nRun = *pSrcData++;
          if (nRun & 0x80) {
            nRun = (nRun & 0x7f) + 1;
            if (nRun >= nPixels) {
              nRun = nPixels;
            }

            nPixels -= nRun;
            if (pSrcData + nBytesPerPixel > pSrcEnd) {
              return 0;
            }

            while (nRun--) {
              switch (nBytesPerPixel) {
                case 4:
                  *(uint32_t*)pOut = *(uint32_t*)pSrcData;
                  break;
                case 3:
                  pOut[2] = pSrcData[2];
                case 2:
                  pOut[1] = pSrcData[1];
                case 1:
                  pOut[0] = pSrcData[0];
              }

              pOut += nStepX;
              if (!--nColumn) {
                nColumn = nWidth;
                pOut += nRowStep;
              }
            }

            pSrcData += nBytesPerPixel;
          } else {
            int nRaw = nRun + 1;
            if (nRaw >= nPixels) {
              nRaw = nPixels;
            }

            nPixels -= nRaw;
            if (pSrcData + nRaw * nBytesPerPixel > pSrcEnd) {
              return 0;
            }

            while (nRaw--) {
              switch (nBytesPerPixel) {
                case 4:
                  *(uint32_t*)pOut = *(uint32_t*)pSrcData;
                  break;
                case 3:
                  pOut[2] = pSrcData[2];
                case 2:
                  pOut[1] = pSrcData[1];
                case 1:
                  pOut[0] = pSrcData[0];
              }

              pOut += nStepX;
              if (!--nColumn) {
                nColumn = nWidth;
                pOut += nRowStep;
              }

              pSrcData += nBytesPerPixel;
            }
          }
        }
        break;
      }
      default:
        return 0;
    }

    return 1;
}

static int __stdcall SBMP_LoadFromMemory(D2TgaHeaderStrc * pHeader, uint32_t dataSize, uint32_t * pPaletteOut, uint8_t * pixels, int nMaxPixelBytes, uint32_t * pWidth, uint32_t * pHeight, uint32_t * pBpp) {
    if (dataSize < sizeof(D2TgaHeaderStrc)) {
      return 0;
    }
    if (!SBMP_ValidateTGAHeader((TGAHeaderStrc*)pHeader)) {
      return 0;
    }

    int nBpp = pHeader->byPixelDepth;
    int nWidth = pHeader->wWidth;
    int nHeight = pHeader->wHeight;
    int nColorMapSize;
    if (pHeader->byColorMapType) {
      nColorMapSize = (pHeader->byColorMapEntrySize + 7) / 8 * pHeader->wColorMapLength;
    } else {
      nColorMapSize = 0;
    }

    int nImageSize;
    if (pHeader->byImageType >= 9) {
      nImageSize = 1;
    } else {
      nImageSize = (nBpp + 7) / 8 * nHeight * nWidth;
    }
    if (pHeader->byIdLength + nImageSize + nColorMapSize + sizeof(D2TgaHeaderStrc) > dataSize) {
      return 0;
    }

    if (pWidth) {
      *pWidth = nWidth;
    }
    if (pHeight) {
      *pHeight = nHeight;
    }
    if (pBpp) {
      *pBpp = nBpp;
    }

    if (pPaletteOut && pHeader->byColorMapType) {
      uint8_t* pColorMap = (uint8_t*)pHeader + pHeader->byIdLength + sizeof(D2TgaHeaderStrc);
      if (!SBMP_DecodeTGAPalette(pHeader, pColorMap, nColorMapSize, pPaletteOut)) {
        return 0;
      }
    }

    if (pixels) {
      uint8_t* pSrc = (uint8_t*)pHeader + pHeader->byIdLength + nColorMapSize + sizeof(D2TgaHeaderStrc);
      if (!SBMP_DecodeTGAPixels(pHeader, pSrc, (int)((uint8_t*)pHeader - pSrc + dataSize), pixels, nMaxPixelBytes)) {
        return 0;
      }
    }

    return 1;
}

// @blizzard FlipImage (SBMP.CPP)
static void __stdcall SBMP_FlipImage(void * dst, uint8_t * src, int dstSize, int rowWidth, int srcStride, int numRows) {
    D2_CHECKS_BEGIN;
    D2_CHECK(dst);
    D2_CHECKS_ASSUME_(dst);
    D2_CHECK(src);
    D2_CHECKS_ASSUME_(src);
    D2_CHECK(dstSize);
    D2_CHECKS_ASSUME_(dstSize);
    D2_CHECK(rowWidth);
    D2_CHECKS_ASSUME_(rowWidth);
    D2_CHECK(srcStride);
    D2_CHECKS_ASSUME_(srcStride);
    D2_CHECK(numRows);
    D2_CHECKS_ASSUME_(numRows);
    D2_CHECKS_END_VOID(SErr::SErrSetLastError(0x57));
    src += (numRows - 1) * srcStride;
    uint8_t* pDstEnd = (uint8_t*)dst + dstSize;
    do {
      int nRemaining = (int)(pDstEnd - (uint8_t*)dst);
      numRows--;
      int nCopySize = rowWidth;
      if (rowWidth >= nRemaining) {
        nCopySize = nRemaining;
      }
      if (!nCopySize) {
        break;
      }

      SMem::SMemCopy(dst, src, nCopySize);
      dst = (uint8_t*)dst + nCopySize;
      src -= srcStride;
    } while (numRows);
}

// Write bitmap data to PCX format file with RLE compression and palette
// @sourcefile .\SOURCE\SBMP.CPP
// @blizzard EncodePcx256File (SBMP.CPP)
// The PCX trailing 256-colour palette: the 0x0C marker, then 256 RGB triples.
struct D2PcxPaletteBlockStrc {
    uint8_t byMarker;
    D2SBmpRgbTripleStrc aColors[256];
};
static_assert(sizeof(D2PcxPaletteBlockStrc) == 0x301, "PCX palette block is 769 bytes");

// @blizzard UncompressPcxImage (SBMP.CPP)
static void __fastcall SBMP_UncompressPcxImage(uint8_t * dst, uint8_t * src, uint32_t dstSize, uint32_t srcSize, uint32_t width, uint32_t stride, int nPlanes) {
    uint8_t* pDstEnd = dst + dstSize;
    uint8_t* pSrcEnd = src + srcSize;
    int nRowBytes = width * nPlanes;
    uint32_t nColumn = 0;
    int nPlaneIdx = nPlanes - 1;

    while (dst + nColumn < pDstEnd && src < pSrcEnd) {
      uint8_t byToken = *src++;
      if (byToken >= 0xc0) {
        uint32_t nCount = byToken & 0x3f;
        if (nCount >= (uint32_t)(pDstEnd - dst)) {
          nCount = (uint32_t)(pDstEnd - dst);
        }

        byToken = *src++;
        do {
          if (nColumn >= width) {
            uint32_t nSkip = nCount < stride - nColumn ? nCount : stride - nColumn;
            nColumn += nSkip;
            if (nColumn >= stride) {
              nColumn -= stride;
              if (--nPlaneIdx < 0) {
                dst += nRowBytes;
                nPlaneIdx = nPlanes - 1;
              }
            }

            nCount -= nSkip;
            if (!nCount) {
              break;
            }
          }

          int nRun = nCount < width - nColumn ? nCount : width - nColumn;
          switch (nPlanes) {
            case 1:
              memset(dst + nColumn, byToken, nRun);
              break;
            case 3: {
              int nOffset = nColumn * 3 + nPlaneIdx;
              int nEnd = nOffset + (pDstEnd - dst < nRun * 3 ? pDstEnd - dst : nRun * 3);
              for (; nOffset < nEnd; nOffset += 3) {
                dst[nOffset] = byToken;
              }
              break;
            }
            default: {
              int nOffset = nColumn * nPlanes + nPlaneIdx;
              int nEnd = nOffset + (pDstEnd - dst < nRun * nPlanes ? pDstEnd - dst : nRun * nPlanes);
              for (; nOffset < nEnd; nOffset += nPlanes) {
                dst[nOffset] = byToken;
              }
              break;
            }
          }

          nColumn += nRun;
          if (nColumn >= stride) {
            nColumn -= stride;
            if (--nPlaneIdx < 0) {
              dst += nRowBytes;
              nPlaneIdx = nPlanes - 1;
            }
          }

          nCount -= nRun;
        } while (nCount > 0);
      } else {
        if (nColumn < width) {
          switch (nPlanes) {
            case 1:
              dst[nColumn] = byToken;
              break;
            case 3:
              if (dst + (nColumn * 3 + nPlaneIdx) < pDstEnd) {
                dst[nColumn * 3 + nPlaneIdx] = byToken;
              }
              break;
            default:
              if (dst + (nColumn * nPlanes + nPlaneIdx) < pDstEnd) {
                dst[nColumn * nPlanes + nPlaneIdx] = byToken;
              }
              break;
          }
        }

        nColumn++;
        if (nColumn >= stride) {
          nColumn -= stride;
          if (--nPlaneIdx < 0) {
            dst += nRowBytes;
            nPlaneIdx = nPlanes - 1;
          }
        }
      }
    }
}

// @blizzard DetermineImageType (SBMP.CPP)
static int __stdcall SBMP_DetermineImageType(uint16_t magic) {
    switch (magic) {
      case 0x50a:
        return 2;
      case 0x4d42:
        return 1;
      default:
        return 3;
    }
}

// Load a BMP from a raw in-memory file blob; pData points at the BITMAPFILEHEADER (14 bytes) followed immediately by BITMAPINFOHEADER and palette/pixel data
// @blizzard DecodeBmpMem (SBMP.CPP)
static int __fastcall SBMP_DecodeBmpMem(uint8_t * pData, uint8_t * pPalette, void * pixels, int dstSize, int * pWidth, int * pHeight, uint32_t * pBpp) {
    BITMAPFILEHEADER* pFileHeader = (BITMAPFILEHEADER*)pData;
    BITMAPINFOHEADER* pInfoHeader = (BITMAPINFOHEADER*)(pFileHeader + 1);
    if (pWidth) {
      *pWidth = pInfoHeader->biWidth;
    }
    if (pHeight) {
      *pHeight = pInfoHeader->biHeight;
    }
    if (pBpp) {
      *pBpp = pInfoHeader->biBitCount;
    }

    if (pInfoHeader->biBitCount > 8) {
      pPalette = nullptr;
    }
    if (pPalette) {
      RGBQUAD* pColors = (RGBQUAD*)(pInfoHeader + 1);
      for (int i = 0; i < 256; i++) {
        pPalette[i * 4 + 0] = pColors[i].rgbRed;
        pPalette[i * 4 + 1] = pColors[i].rgbGreen;
        pPalette[i * 4 + 2] = pColors[i].rgbBlue;
        pPalette[i * 4 + 3] = 0;
      }
    }

    if (pixels) {
      uint32_t nOffset = pFileHeader->bfOffBits - sizeof(BITMAPFILEHEADER) - sizeof(BITMAPINFOHEADER) - (pPalette ? 256 * sizeof(RGBQUAD) : 0);
      int rowWidth = (pInfoHeader->biWidth * pInfoHeader->biBitCount) >> 3;
      int srcStride = rowWidth;
      if (srcStride & 3) {
        srcStride += 4 - (srcStride & 3);
      }

      SBMP_FlipImage(pixels, pData + nOffset, dstSize, rowWidth, srcStride, pInfoHeader->biHeight);
    }

    return 1;
}

// @blizzard DecodePcxMem (SBMP.CPP)
static int __fastcall SBMP_DecodePcxMem(D2PcxHeaderStrc * pHeader, uint32_t dataSize, uint8_t * palette, uint8_t * pixels, uint32_t dstSize, uint32_t * pWidth, int * pHeight, int * pBpp) {
    uint32_t width = pHeader->wXMax - pHeader->wXMin + 1;
    int nHeight = pHeader->wYMax - pHeader->wYMin + 1;
    int nBpp = pHeader->byBitsPerPixel * pHeader->byPlanes;
    if (pWidth) {
      *pWidth = width;
    }
    if (pHeight) {
      *pHeight = nHeight;
    }
    if (pBpp) {
      *pBpp = nBpp;
    }

    if (pixels) {
      uint32_t nLimit = (nBpp + 7) / 8 * nHeight * width;
      if (dstSize < nLimit) {
        nLimit = dstSize;
      }

      SBMP_UncompressPcxImage(pixels, (uint8_t*)(pHeader + 1), nLimit, dataSize - (nBpp == 8 ? 0x301 : 0) - sizeof(D2PcxHeaderStrc), width, pHeader->wBytesPerLine, pHeader->byPlanes);
    }

    if (palette && nBpp == 8) {
      D2SBmpRgbTripleStrc* pColors = (D2SBmpRgbTripleStrc*)((uint8_t*)pHeader + dataSize - sizeof(D2SBmpRgbTripleStrc) * 256);
      for (int i = 0; i < 256; i++) {
        palette[i * 4 + 0] = pColors[i].byRed;
        palette[i * 4 + 1] = pColors[i].byGreen;
        palette[i * 4 + 2] = pColors[i].byBlue;
        palette[i * 4 + 3] = 0;
      }
    }

    return 1;
}

// Decodes an image already held in memory. With nFormat 0 it sniffs the first two bytes via SBMP_DetectFormat, then dispatches to SBMP_LoadBMPFromMemory / SBMP_LoadGIFFromMemory / SBMP_LoadFromMemory (TGA).
// @oracle SBmpDecodeImage
// @oracle-source Storm export vector SBmpDecodeImage @100cbc64 -> code 10004d00 = the traceback-named function .SBmpDecodeImage, in Mac PPC 1.10b Storm
// @rename-basis Behaviour. The only SBmp entry point that touches no file at all: it takes a source pointer and a byte count instead of a path, and it is the only one with an explicit format-selector argument. SBmpAllocLoadImage 006c6e70 calls it twice - once with a NULL destination to probe the dimensions, once to decode - which is what a decode-from-memory primitive is for.
// @former-name SBMP_LoadImageFromMemory
// Returns BOOL. Selectors 1, 2 and 3 dispatch to the BMP, PCX and TGA memory decoders. The selector-2 branch calls SBMP_DecodePcxMem at 006c6990.
BOOL __stdcall SBmpDecodeImage(int nFormat, void * pData, uint32_t nDataSize, void * pPalette, uint8_t * pbPixels, int nPixelBufSize, uint32_t * pnWidth, uint32_t * pnHeight, uint32_t * pnBpp) {
    if (pnWidth) {
      *pnWidth = 0;
    }
    if (pnHeight) {
      *pnHeight = 0;
    }
    if (pnBpp) {
      *pnBpp = 0;
    }

    int nValid = -1;
    nValid &= pData ? -1 : 0;
    nValid &= nDataSize ? -1 : 0;
    nValid &= (nPixelBufSize || !pbPixels) ? -1 : 0;
    if (!nValid) {
      SErr::SErrSetLastError(0x57);
      return 0;
    }

    if (!nFormat && nDataSize >= 2) {
      nFormat = SBMP_DetermineImageType(*(uint16_t*)pData);
    }

    switch (nFormat) {
      case 1:
        return SBMP_DecodeBmpMem((uint8_t*)pData, (uint8_t*)pPalette, pbPixels, nPixelBufSize, (int*)pnWidth, (int*)pnHeight, pnBpp);
      case 2:
        return SBMP_DecodePcxMem((D2PcxHeaderStrc*)pData, nDataSize, (uint8_t*)pPalette, pbPixels, nPixelBufSize, pnWidth, (int*)pnHeight, (int*)pnBpp);
      case 3:
        return SBMP_LoadFromMemory((D2TgaHeaderStrc*)pData, nDataSize, (uint32_t*)pPalette, pbPixels, nPixelBufSize, pnWidth, pnHeight, pnBpp);
    }

    return 0;
}

} // namespace Storm::Source::SBMP