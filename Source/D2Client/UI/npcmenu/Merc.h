#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Client)
#error "D2Client header included by a module that may not use D2Client (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Client) && !defined(D2_LOADS_D2Client)
#error "internal D2Client header included from another module; include D2Client's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2BitBufferStrc;
struct D2GSPacketSrv0x4E;
struct D2GSPacketSrv0x8A;
struct D2UnitStrc;

// Data types
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
#include "Source/D2Common/Merc.h"
namespace D2Client::UI::npcmenu::Merc {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Client)
void __fastcall AddMercForHireToGlobalList(struct D2GSPacketSrv0x4E * pPacket);
void __fastcall NET_D2GS_CLIENT_Incoming0x4F_INITMERCENARYLIST(char * pBytes);
struct D2BitBufferStrc * __stdcall NPCMENU_GetGameQuestRecord();
void __fastcall NPCMENU_SetSelectedMercIndex(uint16_t wMercNameId);
void __fastcall NPCMENU_MercItemFoundCb(struct D2UnitStrc * pUnit);
void __fastcall NPCMENU_HandleMercListPacket(struct D2GSPacketSrv0x8A * pPacket);
void __stdcall NPCMENU_ResurrectMerc();
int __stdcall NPCMENU_ShowMercResurrectDialog();
void __fastcall MERC_ClearHireInventory(struct D2UnitStrc * pUnit);
#endif // D2_MODULE_D2Client

} // namespace D2Client::UI::npcmenu::Merc