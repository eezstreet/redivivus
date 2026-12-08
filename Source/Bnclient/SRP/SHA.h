#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Bnclient)
#error "Bnclient header included by a module that may not use Bnclient (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Bnclient) && !defined(D2_LOADS_Bnclient)
#error "internal Bnclient header included from another module; include Bnclient's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct BigData;

namespace Bnclient::SHA {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Bnclient)
// Register params: pHashOut (ECX): uint8_t *, pWideStr (EDX): char *
// @sourcefile .\SHA.cpp
uint8_t * __fastcall SHA1_HashWideString(uint8_t * pHashOut, char * pWideStr, int32_t nLength);
struct BigData * __fastcall SHA1_BigIntFromUnsigned(uint32_t nValue);
struct BigData * __fastcall SHA1_FromBigIntBytes(void * pData, uint32_t nByteCount);
uint32_t __fastcall SHA1_ToBigIntBytes(struct BigData * pBigNum, uint8_t * pOutBuf, uint32_t nBufSize);
int32_t __fastcall SHA1_CompareBigInt(struct BigData * pBigA, struct BigData * pBigB);
// Compares pBigInt with the unsigned dwValue: builds a temporary BigData from dwValue (SBigNew + SBigFromUnsigned), returns SBIG_CompareBigBuffers_ForSha1(pBigInt, tmp) and frees the temporary.
// Provenance: 1.14d asm 0052a2f0.
int32_t __fastcall SHA1_BigIntCompareValue(struct BigData * pBigInt, uint32_t dwValue);
void __fastcall SHA1_BigIntAdd(struct BigData * pResult, struct BigData * pBigA, struct BigData * pBigB);
void __fastcall SHA1_BigIntSub(struct BigData * pResult, struct BigData * pBigIntA, struct BigData * pBigIntB);
void __fastcall SHA1_BigIntMulValue(struct BigData * pResult, struct BigData * pBigA, uint32_t dwValue);
void __fastcall SHA1_BigIntPowMod(struct BigData * pResult, struct BigData * pBase, struct BigData * pExponent, struct BigData * pModulus);
void __fastcall SHA1_BigIntFree(struct BigData * pBigData);
#endif // D2_MODULE_Bnclient

} // namespace Bnclient::SHA