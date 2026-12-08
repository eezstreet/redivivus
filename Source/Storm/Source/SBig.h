#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Storm)
#error "Storm header included by a module that may not use Storm (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Storm) && !defined(D2_LOADS_Storm)
#error "internal Storm header included from another module; include Storm's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct BigData;
struct BigStack;
struct EHExceptionRecord;
struct EHRegistrationNode;
struct TSGrowableArray_Uc;
typedef int _EXCEPTION_DISPOSITION;
#ifndef _WIN32  // provided by the Win32 SDK / CRT on Windows
struct _CONTEXT;
#endif // _WIN32

// Data types
#ifndef D2_DEFINED_BigBuffer
#define D2_DEFINED_BigBuffer
struct BigBuffer {
    /* 0x00 */ uint32_t nCapacity; // m_alloc - allocated element count
    /* 0x04 */ uint32_t nCount; // m_count - used element count
    /* 0x08 */ uint32_t * pData; // m_data - element array
    /* 0x0C */ uint32_t nGrowStep; // m_chunk - chunk granularity, capped at 256/sizeof(element); written by TSGrowableArray_*_CalcChunkSize
    /* 0x10 */ uint32_t nStartWord; // m_offset - BigBuffer only; Count() is m_count - m_offset (oracle .Count__9BigBuffer)

    BigBuffer();
    ~BigBuffer();
};

#endif // D2_DEFINED_BigBuffer
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
struct TSGrowableArray_Ui {
    /* 0x00 */ uint32_t nCapacity;
    /* 0x04 */ uint32_t nLen;
    /* 0x08 */ uint32_t * pData;
    /* 0x0C */ uint32_t nGrowStep;
};

#endif // D2_MODULE_Storm
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
typedef BigBuffer D2SbigArrayStrc;

#endif // D2_MODULE_Storm
namespace Storm::Source::SBig {

// Function declarations
// @caution Its only two callers are Fog::SHA::SHA1_ApplyBigInt and Fog::SHA::SHA1_CompareBigInt, not SBig. It is a 9-byte thunk onto SBIG_BitSet_Compare, so it was moved with the rest, but it may in truth be a COMDAT of the Fog SHA translation unit. Unresolved.
// @was SBIG_BitSet_CompareWrapper (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method NOUN CORRECTION ONLY. 9-byte thunk onto BigBuffer_Compare 004212f0. Retains pass 5's caution: its only two callers are Fog::SHA::SHA1_ApplyBigInt and Fog::SHA::SHA1_CompareBigInt, not SBig, so it may be a COMDAT of the Fog SHA translation unit rather than of SBig.cpp.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
int32_t __stdcall SBIG_CompareBigBuffers_ForSha1(struct BigData * pBigA, struct BigData * pBigB);
// @renamed-from SBIG_AddWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC export vector SBigAdd -> 1009a250, 64B thunk, single bl .Add__FR9BigBufferRC9BigBufferRC9BigBuffer. 1.14d: 3-arg forwarder onto BigBuffer_Add 00422300.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
// @module-note 44 of Storm's 47 SBig* exports are present in 1.14d and are now named. SBigCompare, SBigIsEven and SBigToUnsigned have NO 1.14d counterpart: the C wrapper run 00423790-00423d60 is 32 consecutive functions with no gaps, and those three names have no slot in it. Their BigBuffer methods do survive, because other routines call them - Compare is BigBuffer_Compare_Ui 00422570, reached from BigBuffer_ToStr. Also recorded here: in the PPC, BigBuffer_ToBinary's sole callee is .ToBinaryAppend__FR29TSGrowableArray<Uc,8TSCD<Uc>>RC9BigBuffer and BigBuffer_ToStream additionally calls .EncodeDataBytes__FR29TSGrowableArray<Uc,8TSCD<Uc>>Ui; the 1.14d counterparts are WND_ArrayByteAppendPackedBignum and WND_ArrayByteEncodeVarint, both currently misfiled under D2Client::WindowHandle. Not moved here - that is a whole TSGrowableArray module's worth of work.
void __stdcall SBigAdd(struct BigData * pResult, struct BigData * pBigA, struct BigData * pBigB);
// @renamed-from SBIG_ImportBytesWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigFromBinary -> 10099cd0, single bl .FromBinary__FR9BigBufferPCvUi. 1.14d: 3-arg forwarder onto BigBuffer_FromBinary 00423380.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigFromBinary(struct BigData * pDstBignum, void * pSrcBytes, uint32_t nByteCount);
// @renamed-from SBIG_SetValueWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigFromUnsigned -> 10099bf0, single bl .FromUnsigned__FR9BigBufferUi. 1.14d: 2-arg forwarder onto BigBuffer_FromUnsigned 00423540.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigFromUnsigned(struct BigData * pDstBignum, uint32_t dwValue);
// @sourcefile .\SOURCE\SBig.cpp
// @renamed-from SBIG_AllocNew (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigNew -> 100995c0, calls .SMemAlloc + .__construct_array. 1.14d: SMemAlloc(0x168, .\SOURCE\SBig.cpp:0x521) then the EH vector constructor. 12 callers outside SBig, pairing with SBigDel 00424e40.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigNew(struct BigData * * ppBigData);
// @renamed-from SBIG_SubWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigSub -> 100992a0, single bl .Sub__FR9BigBufferRC9BigBufferRC9BigBuffer. 1.14d: 3-arg forwarder onto BigBuffer_Sub 00423100.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigSub(struct BigData * pResult, struct BigData * pBigA, struct BigData * pBigB);
// @renamed-from SBIG_ExportBytesLimited (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigToBinaryBuffer -> 10098f00, 192B: .ToBinary + BlockMoveData into a caller buffer. 1.14d: 4 args, BigBuffer_ToBinary then STORM_Memcpy. The memcpy is the discriminator against the Array and Ptr forms.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigToBinaryBuffer(struct BigData * pBigData, void * pDest, uint32_t nMaxBytes, uint32_t * pnSize);
// @renamed-from SBIG_FreeAndDestruct (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigDel -> 10099e10, frees the buffer array then the object. 1.14d: __stdcall, 1 arg, ArrayContainerDestructor + SMemFree, 11 callers outside SBig pairing with SBigNew's 12. NOT 00423820, which takes this in ECX plus a delete-flags byte and is the compiler-generated scalar deleting destructor.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigDel(struct BigData * pBigData);
// @renamed-from SBIG_MontgomeryMulWrapper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigMul -> 100998c0, single bl .Mul__FR9BigBufferRC9BigBufferRC9BigBufferR8BigStack. 1.14d: 3-arg forwarder onto BigBuffer_Mul 004242c0. Was SBIG_MontgomeryMulWrapper; there is no Montgomery arithmetic in Storm's bignum.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigMul(struct BigData * pResult, struct BigData * pBigA, struct BigData * pBigB);
// @renamed-from SBIG_RSA_ModPow (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm -- PPC SBigPowMod -> 100994b0, single bl .PowMod__FR9BigBufferRC9BigBufferRC9BigBufferRC9BigBufferR8BigStackR (5 args -> 4-arg C API). 1.14d: 4-arg forwarder onto BigBuffer_PowMod 00425150, whose callee set {SetOne, MulMod, Square, Div} matches .PowMod's {SetOne, Mul, Div, Square}.
// @oracle-note Real Storm export name, present in the 337-name TVector export table at 100cbc34-100ce064.
void __stdcall SBigPowMod(struct BigData * pResult, struct BigData * pBase, struct BigData * pExponent, struct BigData * pModulus);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
// @was SBIG_DynArray_GetLastElement (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method CONFIRMED. Identical body to the oracle's .Top__15TSBaseArray<Ui>Fv @1009c580 - last element, i.e. m_data + (m_count-1)*4.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
uint32_t * __fastcall TSBaseArray_Ui_Top(struct BigBuffer * pArray);
// @was SBIG_BitSet_RoundUpPow2_Max256A (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method CONFIRMED. Same structure as TSGrowableArray_Ui_CalcChunkSize 004210a0 with K = 0x100, i.e. 256/1 for byte elements. This is the instantiation using SMem tag 0x708880.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
uint32_t __thiscall TSGrowableArray_Uc_CalcChunkSize(struct BigBuffer * pThis, uint32_t nValue);
// TSFixedArray<unsigned char>::ReallocData: sets pBuffer->nCapacity = nNewSize and SMemReAllocs the byte data in place (flag 0x10); if that fails, SMemAllocs a new block, copies min(nLen, nNewSize) bytes and frees the old one.
// Provenance: 1.14d asm 004211c0 (SMem tag 0x708880); PPC Storm 1.10b .ReallocData__31TSFixedArray<...>FUi has the same shape.
void __thiscall TSFixedArray_Uc_ReallocData(struct TSGrowableArray_Uc * pBuffer, uint32_t nNewSize);
// @was SBIG_BitSet_GetWord (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method NOUN CORRECTION ONLY. Reads a limb at an offset. Tail unchanged and unverified.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
uint32_t __thiscall SBIG_BigBuffer_GetWord(struct BigBuffer * pThis, int32_t nOffset);
// @was SBIG_BitSet_Compare (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method PLAUSIBLE. The module has .Compare__FRC9BigBufferUi, the scalar overload already bound to BigBuffer_Compare_Ui 00422570; this is the two-BigBuffer overload, which MWCC inlined rather than emitting. Naming records the operand type, which is the part that was demonstrably wrong before - see the BitSet note.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
int32_t __stdcall BigBuffer_Compare(struct BigBuffer * pBitSetA, struct BigBuffer * pBitSetB);
// @was SBIG_BitSet_FindHighestBit (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method NOUN CORRECTION ONLY. Inlined on the oracle side, so no name is available. Tail unchanged and unverified.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
int32_t __stdcall SBIG_BigBuffer_FindHighestBit(struct BigBuffer * pBitSet);
// @was SBIG_ArrayDwordAssignFromData (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method PLAUSIBLE, upgraded this pass. It is the inner element-copy body of the oracle's .__as__ @100395e0, which MSVC outlined. Its call site inside TSGrowableArray_Ui_Assign 00421ba0 is Copy(src.m_count, src.m_data) on this, which is the Copy(Ui, const T*) signature. Not independently confirmed against a standalone oracle symbol, because MWCC never emitted one.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
void __thiscall TSBaseArray_Ui_Copy(struct TSGrowableArray_Ui * pArray, uint32_t nCount, uint32_t * pSrc);
// @was SBIG_ArrayDwordRealloc (pass 6, 2026.08.28)
// @module-history Pass 5 established the module: this function sits in the contiguous COMDAT run 00420eb0-00421d80 that SBig.cpp instantiates, and it was moved out of D2Client::WindowHandle into Storm::Source::SBig with a mechanical WND_ -> SBIG_ prefix swap, its descriptive tail left unverified. Pass 6 bound the tail.
// @oracle-method CONFIRMED. n*4 sizing, SMemReAlloc flag 0x10 with the alloc/copy/free fallback. Matches the block the oracle inlines into .SetCount__29TSGrowableArray<Ui,8TSCD<Ui>>FUi @1009b120. Dword instantiation, SMem tag 0x708874.
// @struct The container header is {+0 m_alloc, +4 m_count, +8 m_data, +0xc m_chunk}. BigBuffer extends it with {+0x10 m_offset}, proven by the oracle's .Count__9BigBuffer being m_count - m_offset. The Ghidra type still called D2WndBitSetStrc IS BigBuffer; it is not a bitset. Chunk cap = 256/sizeof(element).
void __thiscall TSFixedArray_Ui_ReallocData(struct BigBuffer * pArray, uint32_t nCapacity);
// @oracle 2026-08-28 pass 5. MODULE FILING FIX. This function was filed under D2Client::WindowHandle with a WND_ name. It is not window code: it sits in the contiguous run 00420eb0-00421d80, and every function in that run that has any caller at all is called only from Storm::Source::SBig (BigBuffer_*, SBIG_*, SBig* wrappers). The run is address-adjacent to SBIG_Constructor 00421e10 and is MSVC's COMDAT block for the template containers that SBig.cpp instantiates. The PPC oracle names those templates: TSGrowableArray<Ui,TSCD<Ui>> for the limb array (.SetCount__29TSGrowableArray<Ui,8TSCD<Ui>>FUi @1009b120), TSBaseArray<Ui> for element access (.__vc__15TSBaseArray<Ui>FUi @1009b390, .Top__15TSBaseArray<Ui>Fv @1009c580), TSGrowableArray<Uc,TSCD<Uc>> for the byte output arrays, plus TSFixedArray/TSCD, with methods Reserve(Ui,i), SetCount(Ui), ReallocData(Ui), RoundToChunk(Ui,Ui) const, CalcChunkSize(Ui), operator[](Ui), Top(), New(), NewElement(). Moved to Storm::Source::SBig and re-prefixed SBIG_. THE DESCRIPTIVE TAIL OF THE NAME IS UNCHANGED AND UNVERIFIED - only the module claim was corrected. Mapping the tails onto the TS* method names above is the obvious next pass.
// @oracle-name ToBinaryAppend(TSGrowableArray<unsigned char>&, const BigBuffer&). PPC mangled symbol ".ToBinaryAppend__FR29TSGrowableArray<Uc,8TSCD<Uc>>RC9BigBuffer" @1009ab90. Established in pass 4 as BigBuffer_ToBinary's sole callee and one of BigBuffer_ToStream's; the filing is what was left undone. Free function, not a member - hence the BigBuffer_ disambiguator prefix used throughout this module.
void __stdcall BigBuffer_ToBinaryAppend(struct TSGrowableArray_Uc * pByteBuffer, struct BigBuffer * pBignum);
void __thiscall SBIG_GrowToIndex(struct BigBuffer * pDwordArray, int32_t nIndex);
void __thiscall SBIG_GrowToIndexNoZero(struct BigBuffer * pDwordArray, int32_t nIndex);
void __fastcall SBIG_TrimLeadingZeros(struct BigBuffer * pDwordArray);
// @renamed-from SBIG_MontgomeryMulHelper (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Mul__FR9BigBufferRC9BigBufferRC9BigBufferR8BigStack @1009d720 -- 4 args; like .Mul it calls no other bignum routine, only array growth. Called by .Rand, .Pow, .PowMod, .InvMod, .IsPrime exactly where 1.14d calls this. There is NO Montgomery arithmetic anywhere in Storm's bignum - was SBIG_MontgomeryMulHelper, an invention.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
void __stdcall BigBuffer_Mul(struct BigBuffer * pnResult, struct BigBuffer * pnA, struct BigBuffer * pnB, struct BigStack * pStack);
// @renamed-from SBIG_ModSquare (2026-08-28, Storm PowerPC oracle pass 4)
// @oracle Mac PPC 1.10b Storm mangled symbol .Square__FR9BigBufferRC9BigBufferR8BigStack @1009c000 -- 3 args; like .Square it calls no other bignum routine. Called by .PowMod where 1.14d PowMod calls this. Was SBIG_ModSquare.
// @oracle-note Internal, NOT an export: absent from the 337-name export table by design. The real symbol is the free function without a class qualifier; the BigBuffer_ prefix is a local disambiguator, and _Ui / _Ux are the MWCC mangling tokens for the scalar overloads.
void __stdcall BigBuffer_Square(struct BigBuffer * pnResult, struct BigBuffer * pnInput, struct BigStack * pStack);
#endif // D2_MODULE_Storm
// 41 internal functions (defined in .cpp)

} // namespace Storm::Source::SBig
