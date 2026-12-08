// Public interface of Bnclient: what other modules of the tree use from it - the functions
// and globals they reference and the types they reach. Ours, not original: the original
// public headers are not in the evidence.

#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Bnclient)
#error "Bnclient header included by a module that may not use Bnclient (original DLL import graph; see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include "Source/D2Headers/d2_platform.h"
#include "Source/Storm/Storm.h"

// Forward declarations
struct D2BNetClientCallbacksStrc;
struct D2BNetGatewayAccessStr;
struct D2BnNewsEntryStrc;

// Data types
#include "Source/Bnclient/SRP/SRP.h"
#include "Source/Bnclient/BnMessQueue.h"
#include "Source/Bnclient/Cache.h"
#include "Source/Bnclient/Cache.h"
#include "Source/Bnclient/BnSend.h"
#include "Source/Bnclient/BnSend.h"
#include "Source/Bnclient/BnSend.h"
#include "Source/Bnclient/SRP/SRP.h"
#include "Source/Bnclient/SRP/SRP.h"
#include "Source/Bnclient/net_sid.h"
#include "Source/Bnclient/SRP/SRP.h"

// Functions
namespace Bnclient {
// Initializes the BNet lobby chat message queue via BNMESSQUEUE_Initialize, then returns a pointer to the global sgBNetClientCallbacks structure used for lobby chat callbacks.
struct D2BNetClientCallbacksStrc * __fastcall BNCLIENT_GetCallbacks();
// Returns a pointer to the global sgBNetClientCallbacks structure (lobby chat message queue) without initialization; use BNCLIENT_GetCallbacks on first access.
struct D2BNetClientCallbacksStrc * __stdcall BNCLIENT_GetCallbackTable();
} // namespace Bnclient
namespace Bnclient::_net_sid {
// SHA-0 block transform (plain XOR schedule, no rotate). Every state rotate is SHL|SAR on a signed word, so for negative words it differs from both SHA-0 and SHA-1.
// Name per redivivus issue #36 (asm-verified hash variant, 00523ba0..00523be3).
void __stdcall SHA0_Transform(uint32_t * pShaCtx);
void __stdcall NET_SID_CLIENT_ClearSHAContexts();
void __stdcall NET_SID_CLIENT_ClearIDEAContexts();
} // namespace Bnclient::_net_sid
namespace Bnclient::BNGatewayAccess {
// @sourcefile .\BNetGW.cpp
void __stdcall SaveAndUnload(struct D2BNetGatewayAccessStr * pGatewayAccess);
char * __stdcall Name(struct D2BNetGatewayAccessStr * pGatewayAccess, int nIndex);
char * __stdcall Realm(struct D2BNetGatewayAccessStr * pGatewayAccess, int32_t nIndex);
void __stdcall SetCurGateway(struct D2BNetGatewayAccessStr * pGatewayAccess, int32_t nGatewayIdx);
// BNGatewayAccess::Load — Battle.net gateway-list loader. Asserts (ERROR_Halt, line 0x6c) when the registry gateway list isn't a 3n+1 entry count (missing/contended registry in a shared wineprefix).
void __stdcall Load(struct D2BNetGatewayAccessStr * pGatewayAccess);
} // namespace Bnclient::BNGatewayAccess
