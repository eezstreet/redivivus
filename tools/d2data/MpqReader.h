#ifndef D2TOOL_MPQREADER_H
#define D2TOOL_MPQREADER_H

// A small read-only MPQ (version 1) reader for the data tools. It handles what the 1.14d
// archives use: zlib and PKWARE-implode compressed sectors, single-unit files, encryption.
// It does not write archives and does not handle patch files, bzip2 or ADPCM/Huffman sectors,
// none of which hold the tile, level or excel data the tools look at.

#include <stdint.h>

struct D2MpqStrc;

// Opens the archive. Returns NULL when the file is missing or is not an MPQ.
D2MpqStrc* D2MPQ_Open(const char* szPath);
void D2MPQ_Close(D2MpqStrc* pMpq);
const char* D2MPQ_GetPath(const D2MpqStrc* pMpq);

// 1 when the archive holds a live (not deleted) entry of that name. Names are not case
// sensitive and '/' counts as '\'.
int D2MPQ_Has(const D2MpqStrc* pMpq, const char* szName);

// Reads a whole file into a malloc'd buffer with one extra zero byte after the data, so a
// text file can be used as a string. The caller frees it. NULL when the file is missing or
// uses a feature the reader does not have; *pdwSize is the data size.
unsigned char* D2MPQ_Read(const D2MpqStrc* pMpq, const char* szName, uint32_t* pdwSize);

#endif
