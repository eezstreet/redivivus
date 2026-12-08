#include "Source/Fog/Source/SSComp.h"
#include "Source/Fog/Fog.globals.h"
#include "Source/D2Headers/d2_platform.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


namespace Fog::Source::SSComp {

// 1.14d mac: 002eca6c
BOOL __fastcall COMPRESS_BuildHuffmanDecodeTable(uint8_t * pCodeLengths) {
    // Static local variables (originally global data)
    static uint8_t gaHuffmanDecodeBuffer[768] = {}; D2_STATIC_GUARD(gaHuffmanDecodeBuffer, "Fog::Source::SSComp::COMPRESS_BuildHuffmanDecodeTable::gaHuffmanDecodeBuffer");

    int anOffsets[16];
    uint8_t abSortedSymbols[256];
    uint8_t abSortedLengths[256];
    int i;
    for (i = 0; i < 16; i++) {
      anOffsets[i] = 0;
    }

    for (i = 0; i < 0x100; i++) {
      if (pCodeLengths[i] <= 0) {
        return FALSE;
      }

      if (pCodeLengths[i] >= 0x10) {
        return FALSE;
      }

      anOffsets[pCodeLengths[i]]++;
    }

    for (int nLength = 0xf; nLength > 0; nLength--) {
      int nCount = anOffsets[nLength];
      anOffsets[nLength] = anOffsets[0];
      anOffsets[0] += nCount;
    }

    for (i = 0; i < 0x100; i++) {
      abSortedSymbols[anOffsets[pCodeLengths[i]]++] = (uint8_t)i;
    }

    for (i = 0; i < 0x100; i++) {
      abSortedLengths[i] = pCodeLengths[abSortedSymbols[i]];
      gabHuffmanCodeLengths[i] = pCodeLengths[i];
    }

    gabHuffmanNextTable[abSortedSymbols[0]] = 0;
    for (i = 1; i < 0x100; i++) {
      gabHuffmanNextTable[abSortedSymbols[i]] = (uint8_t)((gabHuffmanNextTable[abSortedSymbols[i - 1]] + 1) >> (abSortedLengths[i - 1] - abSortedLengths[i]));
    }

    uint8_t* pDecodeBuf = gaHuffmanDecodeBuffer;
    for (i = 0xff; i >= 0; i--) {
      uint8_t nLength = abSortedLengths[i];
      if (nLength <= 8) {
        uint8_t bySymbol = abSortedSymbols[i];
        int nIndex = gabHuffmanNextTable[bySymbol] << (8 - nLength);
        int nFill = 1u << (8 - nLength);
        uint8_t** ppEntry = &gaHuffmanFastDecodeTable[nIndex];
        *ppEntry = pDecodeBuf;
        pDecodeBuf[0] = 0;
        (*ppEntry)[1] = bySymbol;
        pDecodeBuf += 2;
        for (int j = 0; j < nFill; j++) {
          gaHuffmanFastDecodeTable[nIndex + j] = *ppEntry;
        }
      } else {
        uint8_t* pSymbol = &abSortedSymbols[i];
        uint32_t nCode = gabHuffmanNextTable[*pSymbol];
        uint32_t nPrefix = nCode >> (uint8_t)(nLength - 8);
        if (!(nCode & ((1 << (nLength - 8)) - 1))) {
          int nSubCount = 1 << (nLength - 8);
          gaHuffmanFastDecodeTable[nPrefix] = pDecodeBuf;
          *pDecodeBuf++ = (uint8_t)(nLength - 8);
          int j = 0;
          int nSymbol = 0;
          while (j < nSubCount) {
            int nRepeat = 1 << (nLength - abSortedLengths[i + j]);
            if (nRepeat) {
              uint8_t byValue = pSymbol[nSymbol];
              pDecodeBuf += nRepeat;
              do {
                gaHuffmanFastDecodeTable[nPrefix][j + 1] = byValue;
                j++;
              } while (--nRepeat);
            }

            nSymbol++;
          }
        }
      }
    }

    return TRUE;
}

} // namespace Fog::Source::SSComp