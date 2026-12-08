#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Common)
#error "D2Common header included by a module that may not use D2Common (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Common) && !defined(D2_LOADS_D2Common)
#error "internal D2Common header included from another module; include D2Common's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2PoolManagerStrc;
#ifndef RECON_FPTD_pfnTextMessageCompare
#define RECON_FPTD_pfnTextMessageCompare
typedef int32_t (__fastcall *pfnTextMessageCompare)(uint16_t * pnCodeA, uint16_t * pnCodeB);
#endif

// Data types
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
namespace D2Common::Text {

// Function declarations
// @sourcefile .\Text\Text.cpp
struct D2GSPacketSrv0x27_TextStrc * __stdcall STRUCT_AllocTxtMessageForPacket0x27(struct D2PoolManagerStrc * pMemory);
// @sourcefile .\Text\Text.cpp
void __stdcall STRUCT_FreeTxtMessageForPacket0x27(struct D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text);
// @sourcefile .\Text\Text.cpp
void __stdcall AddNewGossipText(struct D2GSPacketSrv0x27_TextStrc * pGossipText, int32_t nStringIndex, int32_t bMenu);
int32_t __stdcall TEXT_CountMessagesOfType2(struct D2GSPacketSrv0x27_TextStrc * pMsgList);
uint16_t __stdcall TEXT_GetMessageByIndex(struct D2GSPacketSrv0x27_TextStrc * pMsgList, int32_t nTargetIndex);
uint16_t __stdcall OVERHEAD_GetMessageType0(struct D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text, int32_t nIndex);
uint16_t __stdcall OVERHEAD_GetMessageType1(struct D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text, int32_t nTargetIndex);
void __stdcall BuildPacket0x27Messages(struct D2GSPacketSrv0x27_TextStrc * pTxtMsg, uint8_t * pOutMessageData);
// @sourcefile .\Text\Text.cpp
void __stdcall StoreMessages(struct D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text, uint8_t * pPacketData);
// @sourcefile .\Text\Text.cpp
void __stdcall TEXT_SortMessageList(struct D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text);
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Common)
int32_t __fastcall TEXT_CompareMessagesByCode(uint16_t * pnCodeA, uint16_t * pnCodeB);
void __thiscall TEXT_SortMessages(uint16_t nCount, uint16_t * pEntries, pfnTextMessageCompare pfnCompare);
#endif // D2_MODULE_D2Common
// 1 internal function (defined in .cpp)

} // namespace D2Common::Text