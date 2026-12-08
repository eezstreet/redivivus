#include "Source/Storm/Source/SBig.h"
#include "Source/Storm/D2Srp.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/Storm/Source/SSystem.h"
#include <new>
static_assert(sizeof(void*) != 4 || sizeof(BigData) == 0x168, "SMemAlloc(sizeof(BigData)): the 32-bit layout must be the 0x168 bytes 1.14d allocates");
static_assert(sizeof(void*) != 4 || sizeof(BigBuffer) == 0x14, "eh vector iterator sizeof(BigBuffer): the 32-bit layout must be the 0x14-byte element 1.14d steps by");
static_assert(sizeof(void*) != 4 || offsetof(TSGrowableArray_Ui, pData) == 8, "TSFixedArray and TSGrowableArray share the {alloc, count, data} header");

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


#ifndef RECON_FPTD_pfnEHHandlerRoutine
#define RECON_FPTD_pfnEHHandlerRoutine
typedef _EXCEPTION_DISPOSITION (*pfnEHHandlerRoutine)(EHExceptionRecord * pExceptionRecord, EHRegistrationNode * pRegistrationNode, _CONTEXT * pContext, void * pDispatcherContext);
#endif

static char s__I_00708874[4] = { '.', 'I', '\x00', '\x00' }; D2_STATIC_GUARD(s__I_00708874, "s__I_00708874");
static char s__E_00708880[4] = { '.', 'E', '\x00', '\x00' }; D2_STATIC_GUARD(s__E_00708880, "s__E_00708880");

// The containers' constructors and destructors, inline as Storm's header templates define them
// (the 1997 STORM.H's TSArray frees its data in an inline ~TSArray; refs/hellfire, shape only).
// 1.14d proves them: BigData's constructor (00421e10) and destructor (00421d80) carry C++ EH
// frames, expand sPrimary's and sOutBuffer's inline, and hand the out-of-line BigBuffer
// constructor (00421b50) and destructor (00421810) to the eh vector iterators for sStack.
inline BigBuffer::BigBuffer() {
    nCapacity = 0;
    nCount = 0;
    pData = 0;
    nGrowStep = 0;
    nStartWord = 0;
}

inline BigBuffer::~BigBuffer() {
    if (pData) {
      Storm::Source::SMem::SMemFree(pData, s__I_00708874, -2, 0);
    }
}

inline TSGrowableArray_Uc::TSGrowableArray_Uc() {
    nCapacity = 0;
    nLen = 0;
    pData = 0;
    nGrowStep = 0;
}

inline TSGrowableArray_Uc::~TSGrowableArray_Uc() {
    if (pData) {
      Storm::Source::SMem::SMemFree(pData, s__E_00708880, -2, 0);
    }
}

inline BigStack::BigStack() {
    nUsed = 0;
}

namespace Storm::Source::SBig {

//   pnAccum: ESI:4 (uint *) - points at a 64-bit lo/hi pair
// @boundary The run's lower edge. 00420d50 WND_GetWndProc is genuine window code. Between them sit four zero-caller functions (00420db0 WND_ByteBuffer_HasRoom, 00420dd0/00420e00/00420e10 WND_EntryArray_*) which were LEFT under D2Client::WindowHandle: nothing calls them, so nothing places them on either side of the boundary. Do not assume they are window code either.
// @module-history Pass 5 established the module (contiguous SBig.cpp COMDAT run 00420eb0-00421d80, moved out of D2Client::WindowHandle with a mechanical WND_ -> SBIG_ prefix swap, tail unverified). Pass 6 bound 35 of the 45 tails to oracle template methods; this one is among the 10 it did not.
// @oracle-negative Pass 6 examined this and found NO oracle counterpart and no usable fingerprint. The oracle emits no matching symbol. Name left exactly as pass 5 left it; the tail is unverified. Do not upgrade it to a TS* method name without new evidence.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer, not a bitset. Chunk cap = 256/sizeof(element).
__attribute__((noinline)) static uint32_t __stdcall SBIG_Accumulator_AddWithCarry(ULONGLONG ullAddend, uint64_t * pnAccum) {
    *pnAccum += ullAddend;
    const uint64_t ullCarry = *pnAccum < ullAddend ? 1ULL : 0ULL;
    const uint32_t uLow = (uint32_t)*pnAccum;
    *pnAccum >>= 32;
    *pnAccum += ullCarry * 0x100000000ULL;
    return uLow;
}

// @module-history Pass 5 established the module (contiguous SBig.cpp COMDAT run 00420eb0-00421d80, moved out of D2Client::WindowHandle with a mechanical WND_ -> SBIG_ prefix swap, tail unverified). Pass 6 bound 35 of the 45 tails to oracle template methods; this one is among the 10 it did not.
// @caution THE TAIL IS ACTIVELY MISLEADING and pass 6 deliberately did NOT rename it, because what it should be called is not established. There is no multiply-and-add here: the __allmul(lo, hi, 0, 1) call is a multiply by 2^32, i.e. a 32-bit word shift. No oracle counterpart exists. Read the body before trusting or reusing this name.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer, not a bitset. Chunk cap = 256/sizeof(element).
static void __stdcall SBIG_Accumulator_MulAndAdd(uint32_t * pnAccumulator, uint32_t nAddend) {
    uint64_t nAccum;
    unsigned char* pBytes = reinterpret_cast<unsigned char*>(&nAccum);
    memcpy(pBytes + sizeof(uint32_t), pnAccumulator + 1, sizeof(uint32_t));
    memcpy(pBytes, pnAccumulator, sizeof(uint32_t));
    const uint64_t nWordRadix = 0x100000000ULL;
    const uint64_t nResult = nAccum * nWordRadix + nAddend;
    memcpy(pnAccumulator, &nResult, sizeof(nResult));
}

// @module-history Pass 5 established the module (contiguous SBig.cpp COMDAT run 00420eb0-00421d80, moved out of D2Client::WindowHandle with a mechanical WND_ -> SBIG_ prefix swap, tail unverified). Pass 6 bound 35 of the 45 tails to oracle template methods; this one is among the 10 it did not.
// @caution THE TAIL IS ACTIVELY MISLEADING and pass 6 deliberately did NOT rename it. It computes no offset; it assembles a 64-bit value from a high and a low word, MAKE64(hi, lo). No oracle counterpart exists. Read the body before trusting this name.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer, not a bitset. Chunk cap = 256/sizeof(element).
static int64_t __stdcall SBIG_Accumulator_ComputeOffset(uint32_t nMultiplicand, uint32_t nAddend) {
    int64_t u64Product = _allmul(nMultiplicand, 0, 0, 1);
    return u64Product + (uint64_t)nAddend;
}

// @was SBIG_DynArray_GetLastElement (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method CONFIRMED. Identical body to the oracle's .Top__15TSBaseArray<Ui>Fv @1009c580 - last element, i.e. m_data + (m_count-1)*4.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
uint32_t * __fastcall TSBaseArray_Ui_Top(BigBuffer * pArray) {
    if (pArray->nCount) {
      return pArray->pData + (pArray->nCount - 1);
    }

    return nullptr;
}

// @was SBIG_BitSet_RoundUpPow2_Max64 (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method CONFIRMED, and verified by hand this pass against the oracle's .CalcChunkSize__34TSGrowableArray<3RGN,10TSCD<3RGN>>FUi @10041a10, which is: when n is at least K, store K into this[0xc] and return K; otherwise repeatedly clear the lowest set bit of n while any bit remains, and return 1 if n reached zero. This function is that, with K = 0x40. The store of the cap into this[0xc] is the decisive tell and is present in both. Note the old name was wrong in DIRECTION as well as module: the loop that clears the lowest set bit rounds DOWN to a power of two, it does not round up. K = 256/sizeof(T) - 0x40 here for 4-byte elements, 8 in the oracle's RGN instantiation whose elements are 32 bytes.
// @struct The container header is +0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk. BigBuffer extends it with +0x10 m_offset, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
// Storm's TSGrowableArray<T>, the growable half of its array templates. CalcChunkSize is a member
// of the template, so SBig.cpp compiles it as an instantiation its callers cannot see into: they keep
// nothing in a scratch register across the call. The chunk is capped at 256 bytes of elements.
template<class T>
struct TSGrowableArray {
    uint32_t nCapacity;
    uint32_t nLen;
    T * pData;
    uint32_t nGrowStep;

    uint32_t CalcChunkSize(uint32_t nValue);
};

template<class T>
uint32_t TSGrowableArray<T>::CalcChunkSize(uint32_t nValue) {
    if (nValue < 0x100 / sizeof(T)) {
      while (nValue & nValue - 1) {
        nValue &= nValue - 1;
      }

      if (nValue < 1) {
        return 1;
      }
    } else {
      nGrowStep = 0x100 / sizeof(T);
      nValue = 0x100 / sizeof(T);
    }

    return nValue;
}

// D2_RoundUp, rounding up to a granularity, as its callers inlined it: the parameter changed and returned.
static inline uint32_t D2_RoundUp(uint32_t n, uint32_t g) {
    if (n % g) {
        n = g - n % g + n;
    }
    return n;
}

static inline uint32_t BigBuffer_Count(BigBuffer * pBig) {
    return pBig->nCount - pBig->nStartWord;
}

// The low limb of a 64-bit accumulator, leaving the carry in it.
static inline uint32_t SBIG_ExtractLowPart(uint64_t * pnAccum) {
    uint32_t nLow = (uint32_t)*pnAccum;
    *pnAccum >>= 32;
    return nLow;
}
// The same for a borrow: the remaining high part is sign-extended.
// 00420f00 is the out-of-line copy, with no callers; BigBuffer_Sub_Ui and BigBuffer_Sub expand it.
static inline uint32_t SBIG_ExtractLowPartSigned(uint64_t * pnAccum) {
    uint32_t nLow = (uint32_t)*pnAccum;
    *pnAccum >>= 32;
    if (*pnAccum >= 0x80000000) {
      *pnAccum |= 0xFFFFFFFF00000000ULL;
    }
    return nLow;
}
static inline BOOL BigBuffer_IsUsed(BigBuffer * pBig, uint32_t nIndex) {
    return nIndex + pBig->nStartWord < pBig->nCount;
}
static inline uint32_t BigBuffer_Get(BigBuffer * pBig, uint32_t nIndex) {
    return BigBuffer_IsUsed(pBig, nIndex) ? pBig->pData[pBig->nStartWord + nIndex] : 0;
}
static inline void BigBuffer_Reserve(BigBuffer * pBig, uint32_t nAdditional) {
    nAdditional += pBig->nCount;
    if (nAdditional > pBig->nCapacity) {
      uint32_t nChunk = pBig->nGrowStep ? pBig->nGrowStep : ((TSGrowableArray<uint32_t>*)pBig)->CalcChunkSize(nAdditional);
      TSFixedArray_Ui_ReallocData(pBig, D2_RoundUp(nAdditional, nChunk));
    }
}
static inline void BigBuffer_GrowToFit(BigBuffer * pBig, uint32_t nIndex) {
    if (nIndex < pBig->nCount) {
      return;
    }
    BigBuffer_Reserve(pBig, nIndex - pBig->nCount + 1);
    SMem::SMemZero(&pBig->pData[pBig->nCount], (nIndex - pBig->nCount + 1) * sizeof(uint32_t));
    pBig->nCount = nIndex + 1;
}
static inline uint32_t * BigBuffer_At(BigBuffer * pBig, uint32_t nIndex) {
    BigBuffer_GrowToFit(pBig, pBig->nStartWord + nIndex);
    return &pBig->pData[pBig->nStartWord + nIndex];
}
// The array's own SetCount: grow (rounded to the chunk) when needed, then set the used length.
static inline void BigBuffer_SetLength(BigBuffer * pBig, uint32_t nLength) {
    if (nLength > pBig->nCount) {
      BigBuffer_Reserve(pBig, nLength - pBig->nCount);
    }
    pBig->nCount = nLength;
}
// SetCount counts limbs from the offset.
static inline void BigBuffer_SetCount(BigBuffer * pBig, uint32_t nCount) {
    BigBuffer_SetLength(pBig, pBig->nStartWord + nCount);
}


// @was SBIG_BitSet_RoundUpPow2_Max256A (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method CONFIRMED. Same structure as TSGrowableArray_Ui_CalcChunkSize 004210a0 with K = 0x100, i.e. 256/1 for byte elements. This is the instantiation using SMem tag 0x708880.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
uint32_t __thiscall TSGrowableArray_Uc_CalcChunkSize(BigBuffer * pThis, uint32_t nValue) {
    if (nValue < 0x100) {
      while (nValue & nValue - 1) {
        nValue &= nValue - 1;
      }

      if (nValue < 1) {
        return 1;
      }
    } else {
      pThis->nGrowStep = 0x100;
      nValue = 0x100;
    }

    return nValue;
}

// TSFixedArray<unsigned char>::ReallocData: sets pBuffer->nCapacity = nNewSize and SMemReAllocs the byte data in place (flag 0x10); if that fails, SMemAllocs a new block, copies min(nLen, nNewSize) bytes and frees the old one.
// Provenance: 1.14d asm 004211c0 (SMem tag 0x708880); PPC Storm 1.10b .ReallocData__31TSFixedArray<...>FUi has the same shape.
void __thiscall TSFixedArray_Uc_ReallocData(TSGrowableArray_Uc * pBuffer, uint32_t nNewSize) {
    uint32_t uCopyIdx;
    uint8_t* pOldBuffer = pBuffer->pData;
    pBuffer->nCapacity = nNewSize;
    uint8_t* pReallocated = (uint8_t*)SMem::SMemReAlloc((uint32_t*)pOldBuffer, nNewSize, s__E_00708880, -2, 0x10);
    pBuffer->pData = pReallocated;
    if (pReallocated) {
      return;
    }

    uint8_t* pAllocated = (uint8_t*)SMem::SMemAlloc(nNewSize, s__E_00708880, -2, 0);
    pBuffer->pData = pAllocated;
    if (!pOldBuffer) {
      return;
    }
    if (nNewSize >= pBuffer->nLen) {
      nNewSize = pBuffer->nLen;
    }

    for (uCopyIdx = 0; uCopyIdx < nNewSize; uCopyIdx++) {
      if (pBuffer->pData + uCopyIdx) {
        pBuffer->pData[uCopyIdx] = pOldBuffer[uCopyIdx];
      }
    }

    SMem::SMemFree(pOldBuffer, s__E_00708880, -2, 0);
}

// @was SBIG_BitSet_GetWord (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method NOUN CORRECTION ONLY. Reads a limb at an offset. Tail unchanged and unverified.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
uint32_t __thiscall SBIG_BigBuffer_GetWord(BigBuffer * pThis, int32_t nOffset) {
    if (pThis->nStartWord + nOffset < pThis->nCount) {
      return pThis->pData[pThis->nStartWord + nOffset];
    }

    return 0;
}

// @was SBIG_BitSet_Compare (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method PLAUSIBLE. The module has .Compare__FRC9BigBufferUi, the scalar overload already bound to BigBuffer_Compare_Ui 00422570; this is the two-BigBuffer overload, which MWCC inlined rather than emitting. Naming records the operand type, which is the part that was demonstrably wrong before - see the BitSet note.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
int32_t __stdcall BigBuffer_Compare(BigBuffer * pBitSetA, BigBuffer * pBitSetB) {
    int32_t nResult = 0;
    for (uint32_t i = 0; BigBuffer_IsUsed(pBitSetA, i) || BigBuffer_IsUsed(pBitSetB, i); i++) {
      if (BigBuffer_Get(pBitSetA, i) != BigBuffer_Get(pBitSetB, i)) {
        nResult = BigBuffer_Get(pBitSetA, i) > BigBuffer_Get(pBitSetB, i) ? 1 : -1;
      }
    }
    return nResult;
}

// @was SBIG_BitSet_FindHighestBit (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method NOUN CORRECTION ONLY. Inlined on the oracle side, so no name is available. Tail unchanged and unverified.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
int32_t __stdcall SBIG_BigBuffer_FindHighestBit(BigBuffer * pBitSet) {
    uint32_t nCount = pBitSet->nCount;
    uint32_t nStart = pBitSet->nStartWord;
    uint32_t nWords = nCount - nStart;
    for (uint32_t nWordIndex = nWords; nWordIndex != 0;) {
      nWordIndex--;
      if (nStart + nWordIndex < nCount && pBitSet->pData[nStart + nWordIndex]) {
        uint32_t uMask = 0x80000000;
        for (uint32_t nBit = 0x20; nBit != 0;) {
          nBit--;
          if (SBIG_BigBuffer_GetWord(pBitSet, nWordIndex) & uMask) {
            return nWordIndex * 0x20 + nBit;
          }

          uMask >>= 1;
        }
      }
    }

    return 0;
}

// @caution Its only two callers are Fog::SHA::SHA1_ApplyBigInt and Fog::SHA::SHA1_CompareBigInt, not SBig. It is a 9-byte thunk onto SBIG_BitSet_Compare, so it was moved with the rest, but it may in truth be a COMDAT of the Fog SHA translation unit. Unresolved.
// @was SBIG_BitSet_CompareWrapper (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method NOUN CORRECTION ONLY. 9-byte thunk onto BigBuffer_Compare 004212f0. Retains pass 5's caution: its only two callers are Fog::SHA::SHA1_ApplyBigInt and Fog::SHA::SHA1_CompareBigInt, not SBig, so it may be a COMDAT of the Fog SHA translation unit rather than of SBig.cpp.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
int32_t __stdcall SBIG_CompareBigBuffers_ForSha1(BigData * pBigA, BigData * pBigB) {
    int32_t nCmp = BigBuffer_Compare(&pBigA->sPrimary, &pBigB->sPrimary);
    return nCmp;
}

// @was SBIG_ArrayDwordAssignFromData (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method PLAUSIBLE, upgraded this pass. It is the inner element-copy body of the oracle's .__as__ @100395e0, which MSVC outlined. Its call site inside TSGrowableArray_Ui_Assign 00421ba0 is Copy(src.m_count, src.m_data) on this, which is the Copy(Ui, const T*) signature. Not independently confirmed against a standalone oracle symbol, because MWCC never emitted one.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
void __thiscall TSBaseArray_Ui_Copy(TSGrowableArray_Ui * pArray, uint32_t nCount, uint32_t * pSrc) {
    pArray->nCapacity = nCount;
    if (pArray->pData || nCount) {
      uint32_t* pNewBuffer;
      pNewBuffer = (uint32_t*)SMem::SMemReAlloc(pArray->pData, nCount * sizeof(*pArray->pData), s__I_00708874, -2, 0);
      pArray->pData = pNewBuffer;
    }

    uint32_t nIndex = 0;
    if (nCount > 0) {
      do {
        if (pArray->pData + nIndex) {
          pArray->pData[nIndex] = *pSrc;
        }

        nIndex++;
        pSrc++;
      } while (nIndex < nCount);
    }

    pArray->nLen = nCount;
}

// BigBuffer assignment, as the bignum routines inline it: the limbs (skipped for self-assignment),
// then the chunk size and the offset.
static inline void BigBuffer_Assign(BigBuffer * pDest, BigBuffer * pSrc) {
    if (pDest != pSrc) {
      TSBaseArray_Ui_Copy((TSGrowableArray_Ui*)pDest, pSrc->nCount, pSrc->pData);
    }
    pDest->nGrowStep = pSrc->nGrowStep;
    pDest->nStartWord = pSrc->nStartWord;
}

// @was SBIG_ArrayDwordRealloc (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method CONFIRMED. n*4 sizing, SMemReAlloc flag 0x10 with the alloc/copy/free fallback. Matches the block the oracle inlines into .SetCount__29TSGrowableArray<Ui,8TSCD<Ui>>FUi @1009b120. Dword instantiation, SMem tag 0x708874.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
// 1.14d mac: 0005caba Storm::Source::SBig::TSFixedArray_Ui_ReallocData
void __thiscall TSFixedArray_Ui_ReallocData(BigBuffer * pArray, uint32_t nCapacity) {
    uint32_t* pOldBuffer = pArray->pData;
    pArray->nCapacity = nCapacity;
    uint32_t* pNewBuffer = (uint32_t*)SMem::SMemReAlloc(pOldBuffer, nCapacity * sizeof(*pOldBuffer), s__I_00708874, -2, 0x10);
    pArray->pData = pNewBuffer;
    if (pNewBuffer) {
      return;
    }

    uint32_t* pFallbackBuffer = (uint32_t*)SMem::SMemAlloc(nCapacity * sizeof(uint32_t), s__I_00708874, -2, 0);
    pArray->pData = pFallbackBuffer;
    if (!pOldBuffer) {
      return;
    }
    if (nCapacity >= pArray->nCount) {
      nCapacity = pArray->nCount;
    }

    for (uint32_t i = 0; i < nCapacity; i++) {
      uint32_t* pSlot = &pArray->pData[i];
      if (pSlot) {
        *pSlot = pOldBuffer[i];
      }
    }

    SMem::SMemFree(pOldBuffer, s__I_00708874, -2, 0);
}


// @oracle 2026-08-28 pass 5. MODULE FILING FIX. This function was filed under D2Client::WindowHandle with a WND_ name. It is not window code: it sits in the contiguous run 00420eb0-00421d80, and every function in that run that has any caller at all is called only from Storm::Source::SBig (BigBuffer_*, SBIG_*, SBig* wrappers). The run is address-adjacent to SBIG_Constructor 00421e10 and is MSVC's COMDAT block for the template containers that SBig.cpp instantiates. The PPC oracle names those templates: TSGrowableArray<Ui,TSCD<Ui>> for the limb array (.SetCount__29TSGrowableArray<Ui,8TSCD<Ui>>FUi @1009b120), TSBaseArray<Ui> for element access (.__vc__15TSBaseArray<Ui>FUi @1009b390, .Top__15TSBaseArray<Ui>Fv @1009c580), TSGrowableArray<Uc,TSCD<Uc>> for the byte output arrays, plus TSFixedArray/TSCD, with methods Reserve(Ui,i), SetCount(Ui), ReallocData(Ui), RoundToChunk(Ui,Ui) const, CalcChunkSize(Ui), operator[](Ui), Top(), New(), NewElement(). Moved to Storm::Source::SBig and re-prefixed SBIG_. THE DESCRIPTIVE TAIL OF THE NAME IS UNCHANGED AND UNVERIFIED - only the module claim was corrected. Mapping the tails onto the TS* method names above is the obvious next pass.
// @oracle-name ToBinaryAppend(TSGrowableArray<unsigned char>&, const BigBuffer&). PPC mangled symbol ".ToBinaryAppend__FR29TSGrowableArray<Uc,8TSCD<Uc>>RC9BigBuffer" @1009ab90. Established in pass 4 as BigBuffer_ToBinary's sole callee and one of BigBuffer_ToStream's; the filing is what was left undone. Free function, not a member - hence the BigBuffer_ disambiguator prefix used throughout this module.
void __stdcall BigBuffer_ToBinaryAppend(TSGrowableArray_Uc * pByteBuffer, BigBuffer * pBignum) {
    uint8_t byOut;
    uint32_t nOffsetWords = pBignum->nStartWord;
    uint32_t nWordValue = pBignum->nCount;
    uint32_t nWordCount = nWordValue - nOffsetWords;
    uint32_t nByteIndex = 0;
    if ((uint32_t)(nWordCount & 0x3fffffff) <= 0) {
      return;
    }

    do {
      uint32_t nWordIndex;
      nWordIndex = nOffsetWords + (nByteIndex >> 2);
      if (nWordIndex < nWordValue) {
        nWordValue = pBignum->pData[nWordIndex];
      } else {
        nWordValue = 0;
      }

      nWordValue >>= ((uint8_t)nByteIndex & 3) * '\b';
      if (nWordValue || (nByteIndex >> 2) + 1 < nWordCount) {
        nOffsetWords = pByteBuffer->nLen + 1;
        if (nOffsetWords > pByteBuffer->nCapacity) {
          nWordCount = pByteBuffer->nGrowStep;
          if (!nWordCount) {
            nWordCount = TSGrowableArray_Uc_CalcChunkSize((BigBuffer*)pByteBuffer, nOffsetWords);
          }
          if (nOffsetWords % nWordCount) {
            nOffsetWords = nWordCount - nOffsetWords % nWordCount + nOffsetWords;
          }

          TSFixedArray_Uc_ReallocData(pByteBuffer, nOffsetWords);
        }

        nOffsetWords = pByteBuffer->nLen;
        pByteBuffer->nLen = nOffsetWords + 1;
        byOut = (uint8_t)nWordValue;
        pByteBuffer->pData[nOffsetWords] = byOut;
      }

      nOffsetWords = pBignum->nStartWord;
      nWordValue = pBignum->nCount;
      nWordCount = nWordValue - nOffsetWords;
      nByteIndex++;
    } while (nByteIndex < nWordCount * 4);
}



void __thiscall SBIG_GrowToIndex(BigBuffer * pDwordArray, int32_t nIndex) {
    uint32_t nNewCapacity;
    uint32_t nTargetIndex = pDwordArray->nStartWord + nIndex;
    if (nTargetIndex < pDwordArray->nCount) {
      return;
    }

    uint32_t nNewLen = nTargetIndex + 1;
    if (nNewLen > pDwordArray->nCapacity) {
      uint32_t nGranularity;
      nGranularity = pDwordArray->nGrowStep;
      if (!nGranularity) {
        nGranularity = ((TSGrowableArray<uint32_t>*)pDwordArray)->CalcChunkSize(nNewLen);
      }

      nNewCapacity = nNewLen;
      if (nNewLen % nGranularity) {
        nNewCapacity = nGranularity - nNewLen % nGranularity + nNewLen;
      }

      TSFixedArray_Ui_ReallocData(pDwordArray, nNewCapacity);
    }

    SMem::SMemZero(pDwordArray->pData + pDwordArray->nCount, (nTargetIndex + 1 - pDwordArray->nCount) * sizeof(*pDwordArray->pData));
    pDwordArray->nCount = nNewLen;
}

void __thiscall SBIG_GrowToIndexNoZero(BigBuffer * pDwordArray, int32_t nIndex) {
    BigBuffer_SetCount(pDwordArray, nIndex);
}

void __fastcall SBIG_TrimLeadingZeros(BigBuffer * pDwordArray) {
    while (pDwordArray->nCount - pDwordArray->nStartWord != 0) {
      if (*TSBaseArray_Ui_Top(pDwordArray)) {
        return;
      }

      uint32_t nNewLen = pDwordArray->nCount - 1;
      if (nNewLen > pDwordArray->nCount && nNewLen > pDwordArray->nCapacity) {
        uint32_t nGranularity = pDwordArray->nGrowStep;
        if (!nGranularity) {
          nGranularity = ((TSGrowableArray<uint32_t>*)pDwordArray)->CalcChunkSize(nNewLen);
        }

        uint32_t nNewCapacity = nNewLen;
        if (nNewLen % nGranularity) {
          nNewCapacity = nGranularity - nNewLen % nGranularity + nNewLen;
        }

        TSFixedArray_Ui_ReallocData(pDwordArray, nNewCapacity);
      }

      pDwordArray->nCount = nNewLen;
    }
}

// @renamed-from SBIG_Add (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Add__FR9BigBufferRC9BigBufferRC9BigBuffer @100a01a0 -- sole target of SBigAdd's forwarder in both builds; 3 buffer args.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_Add(BigBuffer * pSourceA, BigBuffer * pSourceB, BigBuffer * pDest) {
    uint64_t nCarry = 0;
    uint32_t i = 0;
    for (; nCarry || BigBuffer_IsUsed(pSourceA, i) || BigBuffer_IsUsed(pSourceB, i); i++) {
      nCarry += (uint64_t)BigBuffer_Get(pSourceA, i) + BigBuffer_Get(pSourceB, i);
      *BigBuffer_At(pDest, i) = SBIG_ExtractLowPart(&nCarry);
    }

    uint32_t nNewCount = pDest->nStartWord + i;
    if (nNewCount > pDest->nCount && nNewCount > pDest->nCapacity) {
      uint32_t nGranularity = pDest->nGrowStep;
      if (!nGranularity) {
        nGranularity = ((TSGrowableArray<uint32_t>*)pDest)->CalcChunkSize(nNewCount);
      }

      uint32_t nNewCapacity = nNewCount;
      if (nNewCount % nGranularity) {
        nNewCapacity = nGranularity - nNewCount % nGranularity + nNewCount;
      }

      TSFixedArray_Ui_ReallocData(pDest, nNewCapacity);
    }

    pDest->nCount = nNewCount;
}

// @renamed-from SBIG_DivModValue64 (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Div__FR9BigBufferPUiRC9BigBufferUx @1009fdd0 -- scalar divide with a uint* remainder out-param and a 64-bit divisor; called by .ToStr, .IsPrime and .Div in the PPC exactly where 1.14d ToStr/IsPrime/Div call this. Was SBIG_DivModValue64.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_Div_Ux(uint32_t * pRemainderOut, BigBuffer * pDividend, uint64_t nDivisor, BigBuffer * pQuotient) {
    BigBuffer_SetLength(pQuotient, (int)pQuotient->nStartWord - (int)pDividend->nStartWord + pDividend->nCount);
    uint64_t nRem = 0;
    uint32_t nWordIndex = BigBuffer_Count(pDividend);
    while (nWordIndex) {
      nWordIndex--;
      nRem = nRem * 0x100000000ULL + BigBuffer_Get(pDividend, nWordIndex);
      *BigBuffer_At(pQuotient, nWordIndex) = (uint32_t)(nRem / nDivisor);
      nRem %= nDivisor;
    }

    SBIG_TrimLeadingZeros(pQuotient);
    *pRemainderOut = (uint32_t)nRem;
}

// @renamed-from SBIG_MulValue64 (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Mul__FR9BigBufferRC9BigBufferUx @1009d9f0 -- scalar overload with a 64-bit multiplier; called by .FromStr and .Div where 1.14d calls this. Was SBIG_MulValue64.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_Mul_Ux(BigBuffer * pDest, BigBuffer * pSource, uint64_t nMultiplier) {
    uint64_t nCarry = 0;
    uint32_t i = 0;
    for (; nCarry || BigBuffer_IsUsed(pSource, i); i++) {
      nCarry += BigBuffer_Get(pSource, i) * nMultiplier;
      *BigBuffer_At(pDest, i) = SBIG_ExtractLowPart(&nCarry);
    }
    BigBuffer_SetCount(pDest, i);
}

// @renamed-from SBIG_SetToOne (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .SetOne__FR9BigBuffer @1009c6b0 -- sole target of SBigSetOne's forwarder; also called by .InvMod and .PowMod where 1.14d does the same. Was SBIG_SetToOne.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void BigBuffer_SetOne(BigBuffer * pResult) {
    uint32_t nAlignedCount;
    uint32_t nNeededCount = pResult->nStartWord + 1;
    if (nNeededCount > pResult->nCount && nNeededCount > pResult->nCapacity) {
      uint32_t nChunkSize;
      nChunkSize = pResult->nGrowStep;
      if (!nChunkSize) {
        nChunkSize = ((TSGrowableArray<uint32_t>*)pResult)->CalcChunkSize(nNeededCount);
      }

      nAlignedCount = nNeededCount;
      if (nNeededCount % nChunkSize) {
        nAlignedCount = nChunkSize - nNeededCount % nChunkSize + nNeededCount;
      }

      TSFixedArray_Ui_ReallocData(pResult, nAlignedCount);
    }

    pResult->nCount = nNeededCount;
    SBIG_GrowToIndex(pResult, 0);
    pResult->pData[pResult->nStartWord] = 1;
}

// @renamed-from SBIG_ShrinkToOffset (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .SetZero__FR9BigBuffer @1009c660 -- sole target of SBigSetZero's forwarder; PPC body is one SetCount(0). Also called by .InvMod, .FromStr and .Div where 1.14d calls this. Was SBIG_ShrinkToOffset.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void BigBuffer_SetZero(BigBuffer * pResult) {
    uint32_t nAlignedCount;
    uint32_t nValue = pResult->nStartWord;
    if (nValue > pResult->nCount && nValue > pResult->nCapacity) {
      uint32_t nChunkSize;
      nChunkSize = pResult->nGrowStep;
      if (!nChunkSize) {
        nChunkSize = ((TSGrowableArray<uint32_t>*)pResult)->CalcChunkSize(nValue);
      }

      nAlignedCount = nValue;
      if (nValue % nChunkSize) {
        nAlignedCount = nChunkSize - nValue % nChunkSize + nValue;
      }

      TSFixedArray_Ui_ReallocData(pResult, nAlignedCount);
    }

    pResult->nCount = nValue;
}

// @renamed-from SBIG_ShiftLeft (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Shl__FR9BigBufferRC9BigBufferUi @1009c3f0 -- sole target of SBigShl's forwarder; also called by .Rand and .Div.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_Shl(BigBuffer * pResult, BigBuffer * pSrc, uint32_t nShiftBits) {
    uint32_t nWordShift = nShiftBits / 32;
    uint32_t nBitShift = nShiftBits % 32;
    uint32_t nResultCount = BigBuffer_Count(pSrc) + nWordShift + 1;
    uint32_t i = nResultCount;
    while (i) {
      i--;
      uint32_t dwWord = 0;
      if (i >= nWordShift) {
        dwWord = BigBuffer_Get(pSrc, i - nWordShift) << nBitShift;
      }
      if (i > nWordShift && nBitShift) {
        dwWord += BigBuffer_Get(pSrc, i - nWordShift - 1) >> (32 - nBitShift);
      }
      *BigBuffer_At(pResult, i) = dwWord;
    }
    BigBuffer_SetCount(pResult, nResultCount);
    SBIG_TrimLeadingZeros(pResult);
}

// @renamed-from SBIG_ShiftRight (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Shr__FR9BigBufferRC9BigBufferUi @1009c2c0 -- sole target of SBigShr's forwarder; also called by .Rand, .Div and .IsPrime.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_Shr(BigBuffer * pResult, BigBuffer * pSrc, uint32_t nShiftBits) {
    uint32_t nWordShift = nShiftBits / 32;
    uint32_t nBitShift = nShiftBits % 32;
    uint32_t i = 0;
    for (; BigBuffer_IsUsed(pSrc, i + nWordShift); i++) {
      uint32_t dwWord = BigBuffer_Get(pSrc, i + nWordShift) >> nBitShift;
      if (nBitShift) {
        dwWord += BigBuffer_Get(pSrc, i + nWordShift + 1) << (32 - nBitShift);
      }
      *BigBuffer_At(pResult, i) = dwWord;
    }
    BigBuffer_SetCount(pResult, i);
}

// @renamed-from SBIG_Sub (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Sub__FR9BigBufferRC9BigBufferRC9BigBuffer @1009bd70 -- sole target of SBigSub's forwarder; also called by .Div, .InvMod and .FindPrime.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_Sub(BigBuffer * pResult, BigBuffer * pLhs, BigBuffer * pRhs) {
    uint32_t dwLhsWord;
    uint32_t nChunkSize;
    uint32_t nAlignedCount;
    uint32_t dwResultWord;
    uint32_t dwRhsWord;
    int i;
    uint64_t nBorrow = 0;
    for (i = 0; pLhs->nStartWord + i < pLhs->nCount || pRhs->nStartWord + i < pRhs->nCount; i++) {
      dwLhsWord = pLhs->nStartWord + i;
      if (dwLhsWord < pLhs->nCount) {
        dwLhsWord = pLhs->pData[dwLhsWord];
      } else {
        dwLhsWord = 0;
      }

      dwRhsWord = pRhs->nStartWord + i;
      if (dwRhsWord < pRhs->nCount) {
        dwRhsWord = pRhs->pData[dwRhsWord];
      } else {
        dwRhsWord = 0;
      }

      nBorrow += (uint64_t)dwLhsWord - dwRhsWord;
      dwResultWord = SBIG_ExtractLowPartSigned(&nBorrow);

      dwLhsWord = pResult->nStartWord + i;
      if (dwLhsWord >= pResult->nCount) {
        dwRhsWord = dwLhsWord + 1;
        if (dwRhsWord > pResult->nCapacity) {
          nChunkSize = pResult->nGrowStep;
          if (!nChunkSize) {
            nChunkSize = ((TSGrowableArray<uint32_t>*)pResult)->CalcChunkSize(dwRhsWord);
          }

          nAlignedCount = dwRhsWord;
          if (dwRhsWord % nChunkSize) {
            nAlignedCount = nChunkSize - dwRhsWord % nChunkSize + dwRhsWord;
          }

          TSFixedArray_Ui_ReallocData(pResult, nAlignedCount);
        }

        SMem::SMemZero(pResult->pData + pResult->nCount, (dwLhsWord + 1 - pResult->nCount) * sizeof(*pResult->pData));
        pResult->nCount = dwRhsWord;
      }

      pResult->pData[pResult->nStartWord + i] = dwResultWord;
    }

    BigBuffer_SetCount(pResult, i);
}

// @renamed-from SBIG_ImportBytes (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .FromBinary__FR9BigBufferPCvUi @1009b7b0 -- sole target of SBigFromBinary's forwarder; also the sole bignum callee of .FromStream, matching 1.14d FromStream. Was SBIG_ImportBytes.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_FromBinary(void * pSrcBytes, uint32_t nByteCount, BigBuffer * pResult) {
    uint32_t nNewCount = pResult->nStartWord;
    if (nNewCount > pResult->nCount && nNewCount > pResult->nCapacity) {
      uint32_t nGranularity = pResult->nGrowStep;
      if (!nGranularity) {
        nGranularity = ((TSGrowableArray<uint32_t>*)pResult)->CalcChunkSize(nNewCount);
      }

      uint32_t nNewCapacity = nNewCount;
      if (nNewCount % nGranularity) {
        nNewCapacity = nGranularity - nNewCount % nGranularity + nNewCount;
      }

      TSFixedArray_Ui_ReallocData(pResult, nNewCapacity);
    }

    pResult->nCount = nNewCount;
    for (uint32_t i = 0; i < nByteCount; i++) {
      uint32_t nWordIndex = i >> 2;
      uint32_t nByteInWord = i & 3;
      uint32_t nByte = ((uint8_t*)pSrcBytes)[i]; // steer-ok: the original reads the source byte before the SBIG_GrowToIndex call
      uint32_t dwCurWord;
      if (nByteInWord) {
        SBIG_GrowToIndex(pResult, nWordIndex);
        dwCurWord = pResult->pData[pResult->nStartWord + nWordIndex];
      } else {
        dwCurWord = 0;
      }

      uint32_t nDestIndex = pResult->nStartWord + nWordIndex;
      if (nDestIndex >= pResult->nCount) {
        uint32_t nNewLen = nDestIndex + 1;
        if (nNewLen > pResult->nCapacity) {
          uint32_t nGranularity = pResult->nGrowStep;
          if (!nGranularity) {
            nGranularity = ((TSGrowableArray<uint32_t>*)pResult)->CalcChunkSize(nNewLen);
          }

          uint32_t nNewCapacity = nNewLen;
          if (nNewLen % nGranularity) {
            nNewCapacity = nGranularity - nNewLen % nGranularity + nNewLen;
          }

          TSFixedArray_Ui_ReallocData(pResult, nNewCapacity);
        }

        SMem::SMemZero(pResult->pData + pResult->nCount, (nDestIndex + 1 - pResult->nCount) * sizeof(*pResult->pData));
        pResult->nCount = nNewLen;
      }

      pResult->pData[pResult->nStartWord + nWordIndex] = (nByte << nByteInWord * 8) + dwCurWord;
    }
}

// @renamed-from SBIG_SetValue (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .FromUnsigned__FR9BigBufferUi @1009b080 -- sole target of SBigFromUnsigned's forwarder; also called by .IsPrime where 1.14d IsPrime calls this. Was SBIG_SetValue.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_FromUnsigned(uint32_t dwValue, BigBuffer * pResult) {
    uint32_t nChunkSize;
    uint32_t nNeededCount;
    uint32_t nIndex = pResult->nStartWord;
    if (nIndex >= pResult->nCount) {
      uint32_t nAlignedCount;
      nNeededCount = nIndex + 1;
      if (nNeededCount > pResult->nCapacity) {
        nChunkSize = pResult->nGrowStep;
        if (!nChunkSize) {
          nChunkSize = ((TSGrowableArray<uint32_t>*)pResult)->CalcChunkSize(nNeededCount);
        }

        nAlignedCount = nNeededCount;
        if (nNeededCount % nChunkSize) {
          nAlignedCount = nChunkSize - nNeededCount % nChunkSize + nNeededCount;
        }

        TSFixedArray_Ui_ReallocData(pResult, nAlignedCount);
      }

      SMem::SMemZero(pResult->pData + pResult->nCount, (nIndex + 1 - pResult->nCount) * sizeof(*pResult->pData));
      pResult->nCount = nNeededCount;
    }

    pResult->pData[pResult->nStartWord] = dwValue;
    nIndex = pResult->nStartWord + 1;
    if (nIndex > pResult->nCount && nIndex > pResult->nCapacity) {
      nNeededCount = pResult->nGrowStep;
      if (!nNeededCount) {
        nNeededCount = ((TSGrowableArray<uint32_t>*)pResult)->CalcChunkSize(nIndex);
      }

      nChunkSize = nIndex;
      if (nIndex % nNeededCount) {
        nChunkSize = nNeededCount - nIndex % nNeededCount + nIndex;
      }

      TSFixedArray_Ui_ReallocData(pResult, nChunkSize);
    }

    pResult->nCount = nIndex;
}

// @renamed-from SBIG_ExportBytes (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .ToBinary__FR29TSGrowableArray<Uc,8TSCD<Uc>>RC9BigBuffer @1009ae00 -- the target of all three SBigToBinary* forms; like .ToBinary its only callee is ToBinaryAppend. Was SBIG_ExportBytes.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void BigBuffer_ToBinary(BigBuffer * pBigNum, TSGrowableArray_Uc * pOutBuffer) {
    pOutBuffer->nLen = 0;
    BigBuffer_ToBinaryAppend(pOutBuffer, pBigNum);
}

// @renamed-from SBIG_AddWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC export vector SBigAdd -> 1009a250, 64B thunk, single bl .Add__FR9BigBufferRC9BigBufferRC9BigBuffer. 1.14d: 3-arg forwarder onto BigBuffer_Add 00422300.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
// @module-note 44 of Storm's 47 SBig* exports are present in 1.14d and are now named. SBigCompare, SBigIsEven and SBigToUnsigned have NO 1.14d counterpart: the C wrapper run 00423790-00423d60 is 32 consecutive functions with no gaps, and those three names have no slot in it. Their BigBuffer methods do survive, because other routines call them - Compare is BigBuffer_Compare_Ui 00422570, reached from BigBuffer_ToStr. Also recorded here: in the PPC, BigBuffer_ToBinary's sole callee is .ToBinaryAppend__FR29TSGrowableArray<Uc,8TSCD<Uc>>RC9BigBuffer and BigBuffer_ToStream additionally calls .EncodeDataBytes__FR29TSGrowableArray<Uc,8TSCD<Uc>>Ui; the 1.14d counterparts are WND_ArrayByteAppendPackedBignum and WND_ArrayByteEncodeVarint, both currently misfiled under D2Client::WindowHandle. Not moved here - that is a whole TSGrowableArray module's worth of work.
void __stdcall SBigAdd(BigData * pResult, BigData * pBigA, BigData * pBigB) {
    BigBuffer_Add(&pBigA->sPrimary, &pBigB->sPrimary, &pResult->sPrimary);
}

// @renamed-from SBIG_ImportBytesWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigFromBinary -> 10099cd0, single bl .FromBinary__FR9BigBufferPCvUi. 1.14d: 3-arg forwarder onto BigBuffer_FromBinary 00423380.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigFromBinary(BigData * pDstBignum, void * pSrcBytes, uint32_t nByteCount) {
    BigBuffer_FromBinary(pSrcBytes, nByteCount, &pDstBignum->sPrimary);
}

// @renamed-from SBIG_SetValueWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigFromUnsigned -> 10099bf0, single bl .FromUnsigned__FR9BigBufferUi. 1.14d: 2-arg forwarder onto BigBuffer_FromUnsigned 00423540.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigFromUnsigned(BigData * pDstBignum, uint32_t dwValue) {
    BigBuffer_FromUnsigned(dwValue, &pDstBignum->sPrimary);
}

// @sourcefile .\SOURCE\SBig.cpp
// @renamed-from SBIG_AllocNew (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigNew -> 100995c0, calls .SMemAlloc + .__construct_array. 1.14d: SMemAlloc(0x168, .\SOURCE\SBig.cpp:0x521) then the EH vector constructor. 12 callers outside SBig, pairing with SBigDel 00424e40.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigNew(BigData * * ppBigData) {
    *ppBigData = new (SMem::SMemAlloc(sizeof(BigData), ".\\SOURCE\\SBig.cpp", 0x521, 0)) BigData;
}

// @renamed-from SBIG_SubWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigSub -> 100992a0, single bl .Sub__FR9BigBufferRC9BigBufferRC9BigBuffer. 1.14d: 3-arg forwarder onto BigBuffer_Sub 00423100.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigSub(BigData * pResult, BigData * pBigA, BigData * pBigB) {
    BigBuffer_Sub(&pResult->sPrimary, &pBigA->sPrimary, &pBigB->sPrimary);
}

// @renamed-from SBIG_ExportBytesLimited (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigToBinaryBuffer -> 10098f00, 192B: .ToBinary + BlockMoveData into a caller buffer. 1.14d: 4 args, BigBuffer_ToBinary then STORM_Memcpy. The memcpy is the discriminator against the Array and Ptr forms.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigToBinaryBuffer(BigData * pBigData, void * pDest, uint32_t nMaxBytes, uint32_t * pnSize) {
    BigBuffer_ToBinary(&pBigData->sPrimary, &pBigData->sOutBuffer);
    uint32_t nOutLen = pBigData->sOutBuffer.nLen;
    if (nOutLen < nMaxBytes) {
      nMaxBytes = nOutLen;
    }

    SMem::SMemCopy(pDest, pBigData->sOutBuffer.pData, nMaxBytes);
    if (!pnSize) {
      return;
    }

    *pnSize = nMaxBytes;
}

// Big integer division with modulo: divides pDividend by pDivisor, writing quotient and remainder.
// @renamed-from SBIG_DivMod (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Div__FR9BigBufferR9BigBufferRC9BigBufferRC9BigBufferR8BigStack @1009f6a0 -- 5 args (quot, rem, a, b, stack); callee set {SetZero, Div_Ux, Shl, 64-bit divide, Mul_Ux, Sub, Shr} matches .Div one for one. Was SBIG_DivMod.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_Div(BigBuffer * pQuotient, BigBuffer * pRemainder, BigBuffer * pDivisor, BigStack * pStack, BigBuffer * pDividend) {
    BigBuffer* pResult_00;
    uint32_t nNormShift;
    int nTopIndex;
    uint32_t nDivisorHigh;
    int32_t nCmpResult;
    uint32_t nAlignChunk;
    uint32_t uBitIter;
    uint32_t uBitIter2;
    uint32_t nShift;
    int64_t nDividend64;
    uint64_t uAligned;
    uint32_t nBitMask;
    uint32_t* pDividendData;
    BigBuffer* pSubOperand;
    uint32_t* pTopWordData;
    uint32_t uNeeded;
    SBIG_TrimLeadingZeros(pDividend);
    SBIG_TrimLeadingZeros(pDivisor);
    uint32_t uVar1;
    uVar1 = pDivisor->nStartWord;
    uint32_t nDividendLen;
    nDividendLen = pDividend->nCount - pDividend->nStartWord;
    uint32_t nDivisorLen;
    nDivisorLen = pDivisor->nCount - uVar1;
    if (nDivisorLen > nDividendLen) {
      BigBuffer_Assign(pRemainder, pDividend);
      BigBuffer_SetZero(pQuotient);
      return;
    }
    if (nDivisorLen > 1) {
      BigBuffer* pResult;
      uVar1 = pStack->nUsed;
      pResult = pStack->aBuffers + uVar1;
      pResult_00 = pStack->aBuffers + (uVar1 + 1);
      pStack->nUsed = uVar1 + 3;
      nDivisorHigh = SBIG_BigBuffer_FindHighestBit(pDivisor);
      nNormShift = 0x1f - (nDivisorHigh & 0x1f);
      BigBuffer_Shl(pResult, pDividend, nNormShift);
      BigBuffer_Shl(pResult_00, pDivisor, nNormShift);
      nTopIndex = nDivisorLen - 1;
      SBIG_GrowToIndex(pResult_00, nTopIndex);
      nDivisorHigh = pResult_00->pData[pResult_00->nStartWord + nTopIndex] + 1;
      nShift = nDividendLen - nDivisorLen + 1;
      SBIG_GrowToIndexNoZero(pQuotient, nShift);
      while (nShift) {
        nShift--;
        pQuotient->nStartWord = nShift;
        if (nShift) {
          SBIG_GrowToIndex(pQuotient, -1);
        }

        pResult->nStartWord = nShift;
        if (nShift) {
          SBIG_GrowToIndex(pResult, -1);
        }

        SBIG_GrowToIndex(pResult, nDivisorLen);
        if (!nDivisorHigh) {
          nAlignChunk = pResult->nStartWord;
          pDividendData = pResult->pData;
          SBIG_GrowToIndex(pQuotient, 0);
          nAlignChunk = pDividendData[nAlignChunk + nDivisorLen];
        } else {
          nAlignChunk = pResult->nStartWord;
          pDividendData = pResult->pData;
          SBIG_GrowToIndex(pResult, nTopIndex);
          uBitIter = pResult->nStartWord;
          pTopWordData = pResult->pData;
          nDividend64 = _allmul(pDividendData[nAlignChunk + nDivisorLen], 0, 0, 1);
          nDividend64 += (uint64_t)pTopWordData[uBitIter + nTopIndex];
          SBIG_GrowToIndex(pQuotient, 0);
          uAligned = (uint64_t)nDividend64 / nDivisorHigh;
          nAlignChunk = (uint32_t)uAligned;
        }

        pQuotient->pData[pQuotient->nStartWord] = nAlignChunk;
        SBIG_GrowToIndex(pQuotient, 0);
        if (!pQuotient->pData[pQuotient->nStartWord]) {
          goto correct_quotient_digit;
        }

        SBIG_GrowToIndex(pQuotient, 0);
        BigBuffer_Mul_Ux(pStack->aBuffers + (uVar1 + 2), pResult_00, pQuotient->pData[pQuotient->nStartWord]);
        pSubOperand = pStack->aBuffers + (uVar1 + 2);
        while (true) {
          BigBuffer_Sub(pResult, pResult, pSubOperand);
          correct_quotient_digit:
          nDividendLen = pResult->nStartWord + nDivisorLen;
          if (nDividendLen >= pResult->nCount) {
            uNeeded = nDividendLen + 1;
            if (uNeeded > pResult->nCapacity) {
              nAlignChunk = pResult->nGrowStep;
              if (!nAlignChunk) {
                if (uNeeded < 0x40) {
                  nAlignChunk = uNeeded;
                  for (uBitIter2 = nDividendLen & uNeeded; uBitIter2; uBitIter2 = uBitIter2 - 1 & uBitIter2) {
                    nAlignChunk = uBitIter2;
                  }

                  if (nAlignChunk < 1) {
                    nAlignChunk = 1;
                  }
                } else {
                  pResult->nGrowStep = 0x40;
                  nAlignChunk = 0x40;
                }
              }

              uBitIter = uNeeded;
              if (uNeeded % nAlignChunk) {
                uBitIter = nAlignChunk - uNeeded % nAlignChunk + uNeeded;
              }

              TSFixedArray_Ui_ReallocData(pResult, uBitIter);
            }

            SMem::SMemZero(pResult->pData + pResult->nCount, (nDividendLen + 1 - pResult->nCount) * sizeof(*pResult->pData));
            pResult->nCount = uNeeded;
          }
          if (!pResult->pData[pResult->nStartWord + nDivisorLen]) {
            nCmpResult = BigBuffer_Compare(pResult, pResult_00);
            if (nCmpResult < 0) {
              break;
            }
          }

          nDividendLen = pQuotient->nStartWord;
          if (nDividendLen >= pQuotient->nCount) {
            uNeeded = nDividendLen + 1;
            if (uNeeded > pQuotient->nCapacity) {
              uBitIter2 = pQuotient->nGrowStep;
              if (!uBitIter2) {
                if (uNeeded < 0x40) {
                  uBitIter2 = uNeeded;
                  for (nBitMask = nDividendLen & uNeeded; nBitMask; nBitMask = nBitMask - 1 & nBitMask) {
                    uBitIter2 = nBitMask;
                  }

                  if (uBitIter2 < 1) {
                    uBitIter2 = 1;
                  }
                } else {
                  pQuotient->nGrowStep = 0x40;
                  uBitIter2 = 0x40;
                }
              }

              nAlignChunk = uNeeded;
              if (uNeeded % uBitIter2) {
                nAlignChunk = uBitIter2 - uNeeded % uBitIter2 + uNeeded;
              }

              TSFixedArray_Ui_ReallocData(pQuotient, nAlignChunk);
            }

            SMem::SMemZero(pQuotient->pData + pQuotient->nCount, (nDividendLen + 1 - pQuotient->nCount) * sizeof(*pQuotient->pData));
            pQuotient->nCount = uNeeded;
          }

          pQuotient->pData[pQuotient->nStartWord]++;
          pSubOperand = pResult_00;
        }
      }

      BigBuffer_Shr(pRemainder, pResult, nNormShift);
      SBIG_TrimLeadingZeros(pRemainder);
      pStack->nUsed -= 3;
      return;
    }
    if (uVar1 < pDivisor->nCount) {
      nShift = pDivisor->pData[uVar1];
    } else {
      nShift = 0;
    }

    SBIG_GrowToIndex(pRemainder, 0);
    BigBuffer_Div_Ux(pRemainder->pData + pRemainder->nStartWord, pDividend, nShift, pQuotient);
    SBIG_GrowToIndexNoZero(pRemainder, 1);
}

// @renamed-from SBIG_MontgomeryMulHelper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Mul__FR9BigBufferRC9BigBufferRC9BigBufferR8BigStack @1009d720 -- 4 args; like .Mul it calls no other bignum routine, only array growth. Called by .Rand, .Pow, .PowMod, .InvMod, .IsPrime exactly where 1.14d calls this. There is NO Montgomery arithmetic anywhere in Storm's bignum - was SBIG_MontgomeryMulHelper, an invention.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
void __stdcall BigBuffer_Mul(BigBuffer * pnResult, BigBuffer * pnA, BigBuffer * pnB, BigStack * pStack) {
    uint32_t uGrowStep;
    uint32_t uAlignedCap;
    uint32_t uLen;
    uint32_t uNewCapacity;
    int iInnerNext;
    BigBuffer* pnAcc;
    uint32_t dwCarry;
    int iInner;
    uint32_t dwWordB;
    int iAccPos;
    int64_t llProduct;
    if (pnResult == pnA || (pnAcc = pnResult , pnResult == pnB)) {
      uLen = pStack->nUsed;
      pStack->nUsed = uLen + 1;
      pnAcc = pStack->aBuffers + uLen;
    }

    uLen = pnAcc->nStartWord;
    if (uLen > pnAcc->nCount && uLen > pnAcc->nCapacity) {
      uGrowStep = pnAcc->nGrowStep;
      if (!uGrowStep) {
        uGrowStep = ((TSGrowableArray<uint32_t>*)pnAcc)->CalcChunkSize(uLen);
      }

      uAlignedCap = uLen;
      if (uLen % uGrowStep) {
        uAlignedCap = uGrowStep - uLen % uGrowStep + uLen;
      }

      TSFixedArray_Ui_ReallocData(pnAcc, uAlignedCap);
    }

    pnAcc->nCount = uLen;
    int32_t iOuter = 0;
    if (pnA->nStartWord < pnA->nCount) {
      uint32_t uBitIter;
      do {
        iInnerNext = 0;
        uLen = pnB->nCount;
        uGrowStep = pnB->nStartWord;
        dwCarry = 0;
        llProduct = 0;
        iInner = 0;
        iAccPos = iOuter;
        if (uGrowStep < uLen) {
          do {
            if (uGrowStep + iInner < uLen) {
              dwWordB = pnB->pData[uGrowStep + iInner];
            } else {
              dwWordB = 0;
            }

            uLen = pnAcc->nStartWord + iAccPos;
            if (uLen >= pnAcc->nCount) {
              uGrowStep = uLen + 1;
              if (uGrowStep > pnAcc->nCapacity) {
                uAlignedCap = pnAcc->nGrowStep;
                if (!uAlignedCap) {
                  if (uGrowStep < 0x40) {
                    uAlignedCap = uGrowStep;
                    for (uBitIter = uLen & uGrowStep; uBitIter; uBitIter = uBitIter - 1 & uBitIter) {
                      uAlignedCap = uBitIter;
                    }

                    if (uAlignedCap < 1) {
                      uAlignedCap = 1;
                    }
                  } else {
                    pnAcc->nGrowStep = 0x40;
                    uAlignedCap = 0x40;
                  }
                }

                uBitIter = uGrowStep;
                if (uGrowStep % uAlignedCap) {
                  uBitIter = uAlignedCap - uGrowStep % uAlignedCap + uGrowStep;
                }

                TSFixedArray_Ui_ReallocData(pnAcc, uBitIter);
              }

              SMem::SMemZero(pnAcc->pData + pnAcc->nCount, (uLen + 1 - pnAcc->nCount) * sizeof(*pnAcc->pData));
              pnAcc->nCount = uGrowStep;
            }

            uLen = pnAcc->nStartWord + iAccPos;
            uNewCapacity = SBIG_BigBuffer_GetWord(pnA, iOuter);
            llProduct = (uint64_t)uNewCapacity * (uint64_t)dwWordB + (uint64_t)pnAcc->pData[uLen] + (uint64_t)dwCarry;
            dwCarry = (uint32_t)((uint64_t)llProduct >> 0x20);
            if (uLen >= pnAcc->nCount) {
              uGrowStep = uLen + 1;
              if (uGrowStep > pnAcc->nCapacity) {
                uAlignedCap = pnAcc->nGrowStep;
                if (!uAlignedCap) {
                  if (uGrowStep < 0x40) {
                    uAlignedCap = uGrowStep;
                    for (uBitIter = uLen & uGrowStep; uBitIter; uBitIter = uBitIter - 1 & uBitIter) {
                      uAlignedCap = uBitIter;
                    }

                    if (uAlignedCap < 1) {
                      uAlignedCap = 1;
                    }
                  } else {
                    pnAcc->nGrowStep = 0x40;
                    uAlignedCap = 0x40;
                  }
                }

                uNewCapacity = uGrowStep;
                if (uGrowStep % uAlignedCap) {
                  uNewCapacity = uAlignedCap - uGrowStep % uAlignedCap + uGrowStep;
                }

                TSFixedArray_Ui_ReallocData(pnAcc, uNewCapacity);
              }

              SMem::SMemZero(pnAcc->pData + pnAcc->nCount, (uLen + 1 - pnAcc->nCount) * sizeof(*pnAcc->pData));
              pnAcc->nCount = uGrowStep;
            }

            pnAcc->pData[pnAcc->nStartWord + iAccPos] = (uint32_t)llProduct;
            iAccPos++;
            iInnerNext = iInner + 1;
            uLen = pnB->nCount;
            uGrowStep = pnB->nStartWord;
            iInner = iInnerNext;
          } while (uGrowStep + iInnerNext < uLen);
        }

        dwCarry = (uint32_t)((uint64_t)llProduct >> 0x20);
        uLen = pnAcc->nStartWord + (iInnerNext + iOuter);
        if (uLen >= pnAcc->nCount) {
          uGrowStep = uLen + 1;
          if (uGrowStep > pnAcc->nCapacity) {
            uAlignedCap = pnAcc->nGrowStep;
            if (!uAlignedCap) {
              if (uGrowStep < 0x40) {
                uAlignedCap = uGrowStep;
                for (uBitIter = uLen & uGrowStep; uBitIter; uBitIter = uBitIter - 1 & uBitIter) {
                  uAlignedCap = uBitIter;
                }

                if (uAlignedCap < 1) {
                  uAlignedCap = 1;
                }
              } else {
                pnAcc->nGrowStep = 0x40;
                uAlignedCap = 0x40;
              }
            }

            uNewCapacity = uGrowStep;
            if (uGrowStep % uAlignedCap) {
              uNewCapacity = uAlignedCap - uGrowStep % uAlignedCap + uGrowStep;
            }

            TSFixedArray_Ui_ReallocData(pnAcc, uNewCapacity);
          }

          SMem::SMemZero(pnAcc->pData + pnAcc->nCount, (uLen + 1 - pnAcc->nCount) * sizeof(*pnAcc->pData));
          pnAcc->nCount = uGrowStep;
        }

        pnAcc->pData[pnAcc->nStartWord + (iInnerNext + iOuter)] = dwCarry;
        iOuter++;
      } while (pnA->nStartWord + iOuter < pnA->nCount);
    }
    if (pnResult == pnAcc) {
      return;
    }

    BigBuffer_Assign(pnResult, pnAcc);
    pStack->nUsed--;
}

// @renamed-from SBIG_ModMul (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol (no PPC counterpart - MWCC inlined it into the SBigMulMod thunk) -- 1.14d-only factored body of SBigMulMod: Mul into a BigStack temp, then Div reducing that temp by the modulus; the remainder goes to pnResult (Stack[0x4]). Was SBIG_ModMul.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
static void __stdcall BigBuffer_MulMod(BigBuffer * pnB, BigBuffer * pnResult, BigBuffer * pnA, BigBuffer * pnModulus, BigStack * pStack) {
    uint32_t nStackBase = pStack->nUsed;
    BigBuffer* pnTmp = pStack->aBuffers + nStackBase;
    pStack->nUsed = nStackBase + 1;
    BigBuffer_Mul(pnTmp, pnA, pnB, pStack);
    BigBuffer_Div(pnTmp, pnResult, pnModulus, pStack, pnTmp);
    pStack->nUsed--;
}

// @renamed-from SBIG_ModSquare (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Square__FR9BigBufferRC9BigBufferR8BigStack @1009c000 -- 3 args; like .Square it calls no other bignum routine. Called by .PowMod where 1.14d PowMod calls this. Was SBIG_ModSquare.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
void __stdcall BigBuffer_Square(BigBuffer * pnResult, BigBuffer * pnInput, BigStack * pStack) {
    uint32_t uGrowStep;
    uint32_t uBitIter;
    uint32_t nCapacity;
    uint32_t uBitIter2;
    int nArenaTop;
    uint32_t uNewCapacity;
    uint64_t carry128;
    uint32_t uNeededCount;
    uint32_t dwWordB;
    uint32_t iInner;
    uint32_t* pAccData;
    uint32_t uProduct64;
    BigBuffer* pnAcc = pnResult;
    if (pnResult == pnInput) {
      uNewCapacity = pStack->nUsed;
      pStack->nUsed = uNewCapacity + 1;
      pnAcc = pStack->aBuffers + uNewCapacity;
    }

    uNewCapacity = pnAcc->nStartWord;
    if (uNewCapacity > pnAcc->nCount && uNewCapacity > pnAcc->nCapacity) {
      uGrowStep = pnAcc->nGrowStep;
      if (!uGrowStep) {
        uGrowStep = ((TSGrowableArray<uint32_t>*)pnAcc)->CalcChunkSize(uNewCapacity);
      }

      uBitIter = uNewCapacity;
      if (uNewCapacity % uGrowStep) {
        uBitIter = uGrowStep - uNewCapacity % uGrowStep + uNewCapacity;
      }

      dwWordB = uNewCapacity;
      TSFixedArray_Ui_ReallocData(pnAcc, uBitIter);
    }

    pnAcc->nCount = uNewCapacity;
    uint32_t iOuter = 0;
    if (pnInput->nStartWord < pnInput->nCount) {
      uint32_t uGrowStep2;
      carry128 = 0;
      iInner = 0;
      while (true) {
        do {
          uNewCapacity = iOuter;
          uGrowStep = pnInput->nStartWord + iInner;
          if (uGrowStep < pnInput->nCount) {
            dwWordB = pnInput->pData[uGrowStep];
          } else {
            dwWordB = 0;
          }

          uBitIter = SBIG_BigBuffer_GetWord(pnInput, iOuter);
          uProduct64 = dwWordB;
          dwWordB = iInner + uNewCapacity;
          uNewCapacity = pnAcc->nStartWord + dwWordB;
          if (uNewCapacity >= pnAcc->nCount) {
            uGrowStep = uNewCapacity + 1;
            if (uGrowStep > pnAcc->nCapacity) {
              uGrowStep2 = pnAcc->nGrowStep;
              if (!uGrowStep2) {
                if (uGrowStep < 0x40) {
                  uGrowStep2 = uGrowStep;
                  for (uBitIter2 = uNewCapacity & uGrowStep; uBitIter2; uBitIter2 = uBitIter2 - 1 & uBitIter2) {
                    uGrowStep2 = uBitIter2;
                  }

                  if (uGrowStep2 < 1) {
                    uGrowStep2 = 1;
                  }
                } else {
                  pnAcc->nGrowStep = 0x40;
                  uGrowStep2 = 0x40;
                }
              }

              nCapacity = uGrowStep;
              if (uGrowStep % uGrowStep2) {
                nCapacity = uGrowStep2 - uGrowStep % uGrowStep2 + uGrowStep;
              }

              uNeededCount = uGrowStep;
              TSFixedArray_Ui_ReallocData(pnAcc, nCapacity);
            }

            SMem::SMemZero(pnAcc->pData + pnAcc->nCount, (uNewCapacity + 1 - pnAcc->nCount) * sizeof(*pnAcc->pData));
            pnAcc->nCount = uGrowStep;
          }

          uNewCapacity = pnAcc->pData[pnAcc->nStartWord + dwWordB];
          if (iInner < iOuter) {
            carry128 = uBitIter * (uint64_t)uProduct64 + carry128;
          }

          uNeededCount = pnAcc->nStartWord + dwWordB;
          if (uNeededCount >= pnAcc->nCount) {
            uGrowStep = uNeededCount + 1;
            if (uGrowStep > pnAcc->nCapacity) {
              uGrowStep2 = pnAcc->nGrowStep;
              if (!uGrowStep2) {
                if (uGrowStep < 0x40) {
                  uGrowStep2 = uGrowStep;
                  for (uBitIter2 = uNeededCount & uGrowStep; uBitIter2; uBitIter2 = uBitIter2 - 1 & uBitIter2) {
                    uGrowStep2 = uBitIter2;
                  }

                  if (uGrowStep2 < 1) {
                    uGrowStep2 = 1;
                  }
                } else {
                  pnAcc->nGrowStep = 0x40;
                  uGrowStep2 = 0x40;
                }
              }

              uBitIter2 = uGrowStep;
              if (uGrowStep % uGrowStep2) {
                uBitIter2 = uGrowStep2 - uGrowStep % uGrowStep2 + uGrowStep;
              }

              TSFixedArray_Ui_ReallocData(pnAcc, uBitIter2);
            }

            SMem::SMemZero(pnAcc->pData + pnAcc->nCount, (uNeededCount + 1 - pnAcc->nCount) * sizeof(*pnAcc->pData));
            pnAcc->nCount = uGrowStep;
          }

          pAccData = pnAcc->pData;
          nArenaTop = pnAcc->nStartWord + dwWordB;
          uBitIter = SBIG_Accumulator_AddWithCarry(uBitIter * (uint64_t)uProduct64 + (uint64_t)uNewCapacity, &carry128);
          pAccData[nArenaTop] = uBitIter;
          iInner++;
        } while (iInner <= iOuter);

        dwWordB = iInner + iOuter;
        uNewCapacity = pnAcc->nStartWord + dwWordB;
        if (uNewCapacity >= pnAcc->nCount) {
          uGrowStep = uNewCapacity + 1;
          if (uGrowStep > pnAcc->nCapacity) {
            uGrowStep2 = pnAcc->nGrowStep;
            if (!uGrowStep2) {
              if (uGrowStep < 0x40) {
                uGrowStep2 = uGrowStep;
                for (uBitIter2 = uNewCapacity & uGrowStep; uBitIter2; uBitIter2 = uBitIter2 - 1 & uBitIter2) {
                  uGrowStep2 = uBitIter2;
                }

                if (uGrowStep2 < 1) {
                  uGrowStep2 = 1;
                }
              } else {
                pnAcc->nGrowStep = 0x40;
                uGrowStep2 = 0x40;
              }
            }

            uBitIter = uGrowStep;
            if (uGrowStep % uGrowStep2) {
              uBitIter = uGrowStep2 - uGrowStep % uGrowStep2 + uGrowStep;
            }

            uNeededCount = uGrowStep;
            TSFixedArray_Ui_ReallocData(pnAcc, uBitIter);
          }

          SMem::SMemZero(pnAcc->pData + pnAcc->nCount, (uNewCapacity + 1 - pnAcc->nCount) * sizeof(*pnAcc->pData));
          pnAcc->nCount = uGrowStep;
        }

        pnAcc->pData[pnAcc->nStartWord + dwWordB] = (uint32_t)carry128;
        iOuter++;
        if (pnInput->nStartWord + iOuter >= pnInput->nCount) {
          break;
        }

        carry128 = 0;
        iInner = 0;
      }
    }
    if (pnResult == pnAcc) {
      return;
    }

    BigBuffer_Assign(pnResult, pnAcc);
    pStack->nUsed--;
}

// @renamed-from SBIG_FreeAndDestruct (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigDel -> 10099e10, frees the buffer array then the object. 1.14d: __stdcall, 1 arg, ArrayContainerDestructor + SMemFree, 11 callers outside SBig pairing with SBigNew's 12. NOT 00423820, which takes this in ECX plus a delete-flags byte and is the compiler-generated scalar deleting destructor.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigDel(BigData * pBigData) {
    if (!pBigData) {
      return;
    }

    pBigData->~BigData();
    SMem::SMemFree(pBigData, "delete", -1, 0);
}

// @renamed-from SBIG_MontgomeryMulWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigMul -> 100998c0, single bl .Mul__FR9BigBufferRC9BigBufferRC9BigBufferR8BigStack. 1.14d: 3-arg forwarder onto BigBuffer_Mul 004242c0. Was SBIG_MontgomeryMulWrapper; there is no Montgomery arithmetic in Storm's bignum.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigMul(BigData * pResult, BigData * pBigA, BigData * pBigB) {
    BigBuffer_Mul(&pResult->sPrimary, &pBigA->sPrimary, &pBigB->sPrimary, &pResult->sStack);
}

// PowMod: *pnResult = pnBase ^ pnExponent mod pnModulus over BigBuffer digits, scanning the exponent two bits at a time (square twice, then multiply by apBasePowers[bits] = base, base^2 or base^3) with BigBuffer_MulMod/Square/Div on pStack's scratch buffers.
// Provenance: 1.14d asm 00425150; PPC Storm 1.10b symbol PowMod__FR9BigBufferRC9BigBufferRC9BigBufferRC9BigBufferR8BigStack (internal, not an export).
static void __stdcall BigBuffer_PowMod(BigBuffer * pnResult, BigBuffer * pnBase, BigBuffer * pnExponent, BigBuffer * pnModulus, BigStack * pStack) {
    SBIG_TrimLeadingZeros(pnExponent);
    if (!BigBuffer_Count(pnExponent)) {
      BigBuffer_SetOne(pnResult);
      return;
    }

    BigBuffer* pnQuotient = &pStack->aBuffers[pStack->nUsed++];
    BigBuffer* pnSquare = &pStack->aBuffers[pStack->nUsed++];
    BigBuffer* pnCube = &pStack->aBuffers[pStack->nUsed++];
    BOOL bAliased = pnResult == pnBase || pnResult == pnExponent || pnResult == pnModulus;
    BigBuffer* pnAcc = bAliased ? &pStack->aBuffers[pStack->nUsed++] : pnResult;
    BigBuffer_MulMod(pnBase, pnSquare, pnBase, pnModulus, pStack);
    BigBuffer_MulMod(pnBase, pnCube, pnSquare, pnModulus, pStack);
    BigBuffer* apPowers[3] = { pnBase, pnSquare, pnCube };
    BigBuffer_SetOne(pnAcc);

    uint32_t i = BigBuffer_Count(pnExponent);
    if (BigBuffer_Count(pnExponent)) {
      do {
        i--;
        uint32_t dwDigit = BigBuffer_Get(pnExponent, i);
        uint32_t nBits = 32;
        if (i + 1 == BigBuffer_Count(pnExponent)) {
          while (!(dwDigit & 0xC0000000)) {
            dwDigit <<= 2;
            nBits -= 2;
          }
        }
        for (; nBits > 0; nBits -= 2) {
          BigBuffer_Square(pnAcc, pnAcc, pStack);
          BigBuffer_Div(pnQuotient, pnAcc, pnModulus, pStack, pnAcc);
          BigBuffer_Square(pnAcc, pnAcc, pStack);
          BigBuffer_Div(pnQuotient, pnAcc, pnModulus, pStack, pnAcc);
          if (dwDigit >> 30) {
            BigBuffer_MulMod(apPowers[(dwDigit >> 30) - 1], pnAcc, pnAcc, pnModulus, pStack);
          }
          dwDigit <<= 2;
        }
      } while (i);
    }
    if (pnResult != pnAcc) {
      BigBuffer_Assign(pnResult, pnAcc);
      pStack->nUsed--;
    }
    pStack->nUsed -= 3;
}

// @renamed-from SBIG_RSA_ModPow (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigPowMod -> 100994b0, single bl .PowMod__FR9BigBufferRC9BigBufferRC9BigBufferRC9BigBufferR8BigStackR (5 args -> 4-arg C API). 1.14d: 4-arg forwarder onto BigBuffer_PowMod 00425150, whose callee set {SetOne, MulMod, Square, Div} matches .PowMod's {SetOne, Mul, Div, Square}.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigPowMod(BigData * pResult, BigData * pBase, BigData * pExponent, BigData * pModulus) {
    BigBuffer_PowMod(&pResult->sPrimary, &pBase->sPrimary, &pExponent->sPrimary, &pModulus->sPrimary, &pResult->sStack);
}

static void * keep_00420f00 = (0 ? (SBIG_ExtractLowPartSigned(*(uint64_t * *)0), (void *)0) : (void *)0);
static void * keep_00420f30 = (0 ? (SBIG_Accumulator_MulAndAdd(*(uint32_t * *)0, *(uint32_t *)0), (void *)0) : (void *)0);
static void * keep_00420f60 = (0 ? (SBIG_Accumulator_ComputeOffset(*(uint32_t *)0, *(uint32_t *)0), (void *)0) : (void *)0);

} // namespace Storm::Source::SBig