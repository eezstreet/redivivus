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
struct EHExceptionRecord;
struct EHRegistrationNode;
typedef int _EXCEPTION_DISPOSITION;
#ifndef _WIN32  // provided by the Win32 SDK / CRT on Windows
struct _CONTEXT;
#endif // _WIN32

// Data types
#ifndef D2_DEFINED_D2Sha1ContextStrc
#define D2_DEFINED_D2Sha1ContextStrc
struct D2Sha1ContextStrc {
    /* 0x00 */ uint64_t qwBitCount; // message length in bits; Sha1_Append adds to it with add/adc (00425def)
    /* 0x08 */ uint32_t aState[5]; // H0..H4; Sha1_Initialize stores 0x67452301..0xc3d2e1f0
    /* 0x1C */ uint8_t aBuffer[64]; // partial 64-byte block; Sha1_Append buffers at ctx+0x1c
    /* 0x5C */ uint32_t dwUnknown5C;
};

#endif // D2_DEFINED_D2Sha1ContextStrc
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
D2_PACKED_BEGIN struct __attribute__((packed)) D2SsigContextStrc {
    /* 0x00 */ uint32_t nModulusLen; // RSA modulus length in bytes, also the signature length; Finish passes it to CryptRSA_Prepare as nModulusLen
    /* 0x04 */ uint32_t nExponentLen; // RSA public exponent length in bytes; Finish passes it to CryptRSA_Prepare as nExponentLen
    /* 0x08 */ uint32_t nBytesBuffered; // bytes currently in pDataBuffer
    /* 0x0C */ uint32_t nBufferSize; // allocated buffer size == nModulusLen+4 ("SIGN" magic + signature); returned by SSignatureVerifyStream_GetSignatureLength
    /* 0x10 */ uint8_t * pDataBuffer; // rolling data window; SMemAlloc'd
    /* 0x14 */ uint8_t field_0x14;
    /* 0x15 */ uint8_t field_0x15;
    /* 0x16 */ uint8_t field_0x16;
    /* 0x17 */ uint8_t field_0x17;
    /* 0x18 */ D2Sha1ContextStrc sSha1; // SHA-1 context; SSignatureVerifyStream_* pass &ctx+0x18 to Sha1_*
}; D2_PACKED_END

#endif // D2_MODULE_Storm
namespace Storm::Source::SSignature {

// Function declarations
// Storm SBig SHA-1 implementation - init, update, and finalize functions
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_SHA1Init. Oracle ".Initialize__4Sha1Fv" @100a2e60. Basis: both take only 'this'; both write count[0]=count[1]=0 then the five SHA-1 IV words 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0 at +8..+0x18 (the PPC builds the same five constants with lis/addi pairs). SHA-1 confirmed by constant, not by name.
void __fastcall Sha1_Initialize(struct D2Sha1ContextStrc * pCtx);
// Storm SBig SHA-1 implementation - init, update, and finalize functions
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_SHA1Update. Oracle ".Append__4Sha1FPCvUl" @100a2c10 = Append(const void*, unsigned long). Basis: this+2 args in both; sole callee is Sha1_Pump / Sha1::Pump in both; both update a 64-bit bit counter by (len<<3) with carry before buffering.
void __thiscall Sha1_Append(struct D2Sha1ContextStrc * pCtx, uint8_t * pData, uint32_t nLen);
// Storm SBig SHA-1 implementation - init, update, and finalize functions
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_SHA1Final. Oracle ".Finalize__4Sha1FPUc" @100a2ae0 = Finalize(unsigned char*). Basis: this+1 arg in both; sole callee is Sha1_Append / Sha1::Append in both; both emit the 8-byte big-endian bit length and then the 5 state words.
void __thiscall Sha1_Finalize(struct D2Sha1ContextStrc * pCtx, uint8_t * pDigest);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
// @sourcefile .\SOURCE\SSignature.cpp
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SSIG_AllocContext. Storm export, exact string "SSignatureVerifyStream_Begin" (PPC export vector 100cdfc4 -> code 100a3c90). Basis: callee set {operator new / SMemAlloc, Sha1::Initialize} == 1.14d {SMemAlloc, Sha1_Initialize}, and PPC reads exactly r3,r4,r5 = 3 args, matching this function's 3 params. Allocates the 0x78-byte verify-stream context and a nModulusLen+4 data buffer, and inits the embedded Sha1 at ctx+0x18.
void __fastcall SSignatureVerifyStream_Begin(struct D2SsigContextStrc * * ppContext, uint32_t nModulusLen, uint32_t nExponentLen);
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SSIG_GetBufferSize. Storm export (PPC vector 100cdfcc -> 100a3c40). Basis: the PPC body is literally two instructions, "lwz r3,0xc(r3); blr" - one argument, returns field +0xc. This function is 4 bytes, 1 param, returns the same field. No other SSignature function has that shape.
uint32_t __fastcall SSignatureVerifyStream_GetSignatureLength(struct D2SsigContextStrc * pContext);
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SSIG_UpdateHash. Storm export (PPC vector 100cdfd4 -> 100a3af0). Basis: callee set {Sha1::Append, BlockMoveData} == 1.14d {Sha1_Append, SSYSTEM_Memmove, STORM_Memcpy}; PPC reads r3,r4,r5 = 3 args == 3 params here.
void __fastcall SSignatureVerifyStream_ProvideData(struct D2SsigContextStrc * pContext, uint8_t * pData, uint32_t nDataLen);
struct BigData * * __fastcall SSIG_InitRSAPair(struct BigData * * pRSAPair);
void __fastcall SSIG_FreeRSAPair(struct BigData * * pRSAPair);
// @sourcefile .\SOURCE\SSignature.cpp
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SSIG_VerifySignature. Storm export (PPC vector 100cdfdc -> 100a3960). Basis: exact callee-set fingerprint. PPC {Sha1::Finalize, BlockMoveData, SBigNew, Crypt::RSA::Prepare, Crypt::RSA::Process, SBigDel, SMemFree} == 1.14d {Sha1_Finalize, STORM_Memcpy, SSIG_InitRSAPair(SBigNew), CryptRSA_Prepare, CryptRSA_Process, SSIG_FreeRSAPair(SBigDel), SMemFree}. PPC reads r3,r4,r5 = 3 args == 3 params here. Both builds also test the little-endian "SIGN" magic 0x5349474e before verifying. It is the only SSignature function that frees the context, which is what makes it Finish rather than the one-shot Verify.
int __fastcall SSignatureVerifyStream_Finish(struct D2SsigContextStrc * pContext, void * pModulusBytes, void * pExponentBytes);
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_SHA1_Round1, filed under SBig. CONFIRMED CORRECT as to operation and ordering - one of the few Storm names in this database that survived checking. Body: E += rol(A,5) + ((~B & D) | (B & C)) + 0x5A827999 + W; B = rol(B,30). That is Ch with K1, i.e. SHA-1 rounds 0..19. No PPC counterpart: MWCC inlined every round into Sha1::Pump, so these four are MSVC out-of-line COMDAT copies with zero callers in this build. Kept the descriptive name (uppercase SHA1_, deliberately unlike the oracle-derived Sha1_ methods) and moved to the SSignature module.
void __fastcall SHA1_Round1(uint32_t nA, uint32_t * pnB, uint32_t nC, uint32_t nD, uint32_t * pnE, uint32_t * pnW);
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_SHA1_Round2. Confirmed: E += rol(A,5) + (B ^ C ^ D) + 0x6ED9EBA1 + W - Parity with K2, SHA-1 rounds 20..39. See SHA1_Round1's plate for provenance.
void __fastcall SHA1_Round2(uint32_t nA, uint32_t * pnB, uint32_t nC, uint32_t nD, uint32_t * pnE, uint32_t * pnW);
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_SHA1_Round3. Confirmed: E += rol(A,5) + ((B & C) | (B & D) | (C & D)) + 0x8F1BBCDC + W - Maj with K3, SHA-1 rounds 40..59. See SHA1_Round1's plate.
void __fastcall SHA1_Round3(uint32_t nA, uint32_t * pnB, uint32_t nC, uint32_t nD, uint32_t * pnE, uint32_t * pnW);
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_SHA1_Round4. Confirmed: E += rol(A,5) + (B ^ C ^ D) + 0xCA62C1D6 + W - Parity with K4, SHA-1 rounds 60..79. See SHA1_Round1's plate.
void __fastcall SHA1_Round4(uint32_t nA, uint32_t * pnB, uint32_t nC, uint32_t nD, uint32_t * pnE, uint32_t * pnW);
void __fastcall Unreferenced_00425830(uint32_t * pValue, uint8_t * pBytes);
// SHA-1 cryptographic hash transform. Processes 512-bit message block in 80 rounds (4 phases with different functions). Updates 5 hash state variables (A,B,C,D,E).
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_SHA1Transform, and filed under Storm::Source::SBig. Oracle name is the class method Sha1::Pump, PPC mangled symbol ".Pump__4Sha1FPUlPCUc" @100a2ee0 = Pump(unsigned long*, const unsigned char*). Basis: same two arguments (state array, 64-byte block), no callees in either build, and it is the sole callee of Sha1_Append/Sha1::Append. PPC body 1680 bytes vs 1339 here - both fully unrolled. NOT part of SBig: it is a client of SBig's file, not a member; module fixed to SSignature.
void __fastcall Sha1_Pump(uint32_t * pHashState, uint8_t * pBuffer);
// @oracle 2026-08-28 pass 5. Oracle: Mac PPC 1.10b Storm.
// Was SBIG_RSA_LoadKeyPair. Oracle: ".Prepare__Q25Crypt3RSAFPCvUlPCvUl" @100a2a50 = Crypt::RSA::Prepare(const void*, unsigned long, const void*, unsigned long). Basis: PPC body is exactly two bl .SBigFromBinary calls on this[0] and this[4], and reads r3..r7 = this+4 args; this function is byte-for-byte the same shape with this+4 params. So the object is a pair of BigBuffer handles at +0 and +4.
// ppKey[0] is the modulus and ppKey[1] the exponent: CryptRSA_Process calls SBigPowMod(out, in, ppKey[1], ppKey[0]). SSignatureGenerate passes one modulus with its private then its public exponent, so neither pair is 'public' or 'private' as a whole.
void __thiscall CryptRSA_Prepare(struct BigData * * ppKey, void * pModulusBytes, uint32_t nModulusLen, void * pExponentBytes, uint32_t nExponentLen);
// Crypt::RSA::Process: one RSA operation in place on nDataLen bytes at pData. Loads the bytes into a BigData, computes SBigPowMod(out, in, ppKey[1] exponent, ppKey[0] modulus), writes the result back with SBigToBinaryBuffer and zero-fills any shorter tail; used for both signing (SSignatureGenerate) and verifying (SSignatureVerifyStream_Finish).
// Provenance: 1.14d asm 004260a0; PPC Storm 1.10b symbol Process__Q25Crypt3RSAFPUcUl with the same callee set.
void __thiscall CryptRSA_Process(struct BigData * * ppKey, uint8_t * pData, uint32_t nDataLen);
_EXCEPTION_DISPOSITION __GSHandlerCheck_EH_6c9ef8(struct EHExceptionRecord * pExceptionRecord, struct EHRegistrationNode * pRegistrationNode, struct _CONTEXT * pContext, void * pDispatcherContext);
#endif // D2_MODULE_Storm
// 2 internal functions (defined in .cpp)

} // namespace Storm::Source::SSignature