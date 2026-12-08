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
struct CMDPARAMS;
struct SCMD;
struct StormLinkStrc;
struct StormLinkedListStrc;
#ifndef RECON_FPTD_SCMDCALLBACK
#define RECON_FPTD_SCMDCALLBACK
typedef BOOL (__stdcall *SCMDCALLBACK)(struct CMDPARAMS * pParams, char * szCmdLine);
#endif
#ifndef RECON_FPTD_pfnSCmdErrorCallback
#define RECON_FPTD_pfnSCmdErrorCallback
typedef int32_t (__stdcall *pfnSCmdErrorCallback)(uint32_t * pErrorInfo);
#endif
#ifndef RECON_FPTD_pfnSCmdUnknownArgCallback
#define RECON_FPTD_pfnSCmdUnknownArgCallback
typedef int (__stdcall *pfnSCmdUnknownArgCallback)(char * szArg);
#endif

struct CMDDEF;

// Data types
#include "Source/Storm/Storm.h"
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
struct CMDERROR {
    /* 0x00 */ uint32_t dwErrorCode;
    /* 0x04 */ char * pszItem;
    /* 0x08 */ char * pszErrorText;
};

#endif // D2_MODULE_Storm
#include "Source/Storm/Storm.h"
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
struct StormCmdProcessingStrc {
    /* 0x00 */ struct CMDDEF * pCmdDef;
    /* 0x04 */ char szName[16];
    /* 0x14 */ int nNameLen;
};

#endif // D2_MODULE_Storm
#include "Source/Storm/Storm.h"
namespace Storm::Source {

// Function declarations
// Registers one command-line argument definition into Storm's command list.
// @oracle SCmdRegisterArgument
// @oracle-source Storm export vector SCmdRegisterArgument @100cbcac -> code 10008240 = the traceback-named function .SCmdRegisterArgument, in Mac PPC 1.10b Storm
// @rename-basis Behaviour plus a cross-architecture body match. .SCmdRegisterArgument is reached from .SCmdRegisterArgList @10008550 with all eight PowerPC argument registers r3..r10 loaded; this function has the same eight arguments and is called from SCmdRegisterArgList 006c4e50 with the same eight values in the same order, (rec[0], rec[1], rec[2], 0, 0, 1, -1, rec[3]).
// @former-name SCMD_RegisterCommand
BOOL __stdcall SCmdRegisterArgument(uint32_t dwFlags, uint32_t dwId, char * szText, void * pVariable, uint32_t dwVariableBytes, uint32_t dwSetValue, uint32_t dwSetMask, SCMDCALLBACK pfnCallback);
// Registers an array of dwCount command-argument definitions by calling SCmdRegisterArgument once per 16-byte record. NULL list -> SetLastError(0x57); stops and returns FALSE on the first failed registration.
// @oracle SCmdRegisterArgList
// @oracle-source Storm export vector SCmdRegisterArgList @100cbca4 -> code 10008550 in Mac PPC 1.10b Storm
// @rename-basis Instruction-for-instruction cross-architecture match, the strongest available here. PPC 10008550: null-check the list pointer, else SetLastError(0x57) and return 0; loop dwCount times over 0x10-byte records loading +0, +4, +8, +0xc into r3, r4, r5, r10 with r6=0, r7=0, r8=1, r9=-1, and calling .SCmdRegisterArgument; bail out returning 0 on any failure; return 1. This function is the same loop with the same constants: SCmdRegisterArgument(rec[0], rec[1], rec[2], 0, 0, 1, -1, rec[3]) over records advanced by 4 dwords.
// @former-name FOG_AppendToBuffer (invented, and in the wrong module - it is not Fog and it appends to nothing)
// @namespace-fix moved Global -> Storm::Source::SCMD
BOOL __stdcall SCmdRegisterArgList(struct ARGLIST * pArgList, uint32_t nCount);
// Tokenises a command string and dispatches each token against the registered command list, optionally skipping the first token. Reports 0x8510006d through the error callback when a required argument was not supplied.
// @oracle SCmdProcess
// @oracle-source Storm export vector SCmdProcess @100cbc94 -> code 100086c0 = the traceback-named function .SCmdProcess, in Mac PPC 1.10b Storm
// @rename-basis Behaviour plus a cross-architecture body match. .SCmdProcess reads r3..r6, i.e. exactly four arguments, and is the target of the two-argument command-line wrapper at 10008640 which supplies its own second argument as the literal 1. This function has the same four arguments and is likewise the target of SCmdProcessCommandLine 006c50b0, which calls it as (GetCommandLineA(), 1, arg1, arg2) - the same literal 1 in the same slot, which is the skip-argv[0] flag.
// @former-name SCMD_ParseCommandLine (also resolves a duplicate-name collision: 006c4a00 carried the same name)
int __stdcall SCmdProcess(char * szCommandLine, int bSkipFirstToken, pfnSCmdUnknownArgCallback pfnUnknownCallback, pfnSCmdErrorCallback pfnErrorCallback);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Storm)
// @blizzard ProcessString (SCMD.CPP)
BOOL __fastcall SCMD_ProcessString(char * * ppszCursor, struct StormCmdProcessingStrc * pProcessing, struct CMDDEF * * pCmdList, pfnSCmdUnknownArgCallback pfnUnknownCallback, pfnSCmdErrorCallback pfnErrorCallback);
void StaticInit_gStormCmdListBackslash();
void StaticInit_gStormCmdListSlash();
// Runs at exit: removes every element from the Storm command-argument list gStormCmdListHeadBackslash, then unlinks the list head itself.
void StaticFini_gStormCmdListBackslash();
// Runs at exit: removes every element from the Storm command-argument list gStormCmdListHeadSlash, then unlinks the list head itself.
void StaticFini_gStormCmdListSlash();
#endif // D2_MODULE_Storm
// 9 internal functions (defined in .cpp)

} // namespace Storm::Source