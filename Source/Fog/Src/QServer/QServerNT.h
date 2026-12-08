#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_Fog)
#error "Fog header included by a module that may not use Fog (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_Fog) && !defined(D2_LOADS_Fog)
#error "internal Fog header included from another module; include Fog's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"
#include "Source/Fog/D2QServerStrc.h"

// Forward declarations
struct D2QServerClientConnectionStrc;
struct D2QServerClientPacketStrc;
struct D2QServerHacklistEntryStrc;
struct D2QServerIpConnCountEntryStrc;
struct D2QServerIpRateEntryStrc;
struct D2QServerModePacketNodeStrc;
#ifndef _WIN32  // provided by the Win32 SDK / CRT on Windows
struct sockaddr;
#endif // _WIN32
struct D2QServerStrc;
#ifndef RECON_FPTD_fpD2QServerLineHook
#define RECON_FPTD_fpD2QServerLineHook
typedef void (__fastcall *fpD2QServerLineHook)(uint32_t nIpAddress, char * szFile, int nLine);
#endif
#ifndef RECON_FPTD_fpD2QServerPacketClassifier
#define RECON_FPTD_fpD2QServerPacketClassifier
typedef int32_t (__fastcall *fpD2QServerPacketClassifier)(uint8_t * pbPacket, size_t nSize, uint32_t * pnPacketSize, int * pnUnknown, int * pnPacketClass, int * pnTimeoutMs, uint32_t dwArg1, uint32_t dwArg2, uint32_t nParam);
#endif
#ifndef RECON_FPTD_fpD2QServerSinglePlayerSendHook
#define RECON_FPTD_fpD2QServerSinglePlayerSendHook
typedef int32_t (__fastcall *fpD2QServerSinglePlayerSendHook)(struct D2QServerStrc * pQServer, char * pBytes, uint32_t nSize);
#endif
#ifndef RECON_FPTD_fpD2QServerSourceLineHook
#define RECON_FPTD_fpD2QServerSourceLineHook
typedef int32_t (__fastcall *fpD2QServerSourceLineHook)(struct D2QServerStrc * pQServer, uint32_t nClientId, char * pszSourceFile, int nLine);
#endif

// Data types
#include "Source/Fog/Fog.h"
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Fog)
struct D2QServerWorkerThreadContextStrc {
    /* 0x00 */ struct D2QServerStrc * pQServer;
    /* 0x04 */ int nWorkerIndex;
};

#endif // D2_MODULE_Fog
namespace Fog::Src::QServer::QServerNT {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_Fog)
void __fastcall AwaitAndClose(struct D2QServerStrc * pQserver);
// Accept thread entry point for QServer network listener. Polls listening socket with select(), accepts incoming client connections via AcceptConnection(), and periodically sweeps expired hacklist entries to enforce IP-based rate limiting. Telemetry tracks performance of each accept operation substage (hacklist check, connection limit, IP rate, IOCP attachment, initial recv).
DWORD __stdcall AcceptThreadMain(struct D2QServerWorkerThreadContextStrc * lpThreadParam);
BOOL __fastcall SendToClientLocal(struct D2QServerStrc * pQServer, struct D2QServerClientConnectionStrc * pQServerClient, char * pBytes, int nSize);
// NOTE: Register params: pQServer (ECX): D2QServerStrc *, nWorkerIndex (EDX): int
int __fastcall PumpIoCompletionQueueForWorker(struct D2QServerStrc * pQServer, int nWorkerIndex, uint32_t dwTimeoutMs);
// lpStartAddress parameter of CreateThread
DWORD __stdcall IoWorkerThreadMain(struct D2QServerWorkerThreadContextStrc * lpThreadParam);
SOCKET __fastcall StartListening(struct D2QServerStrc * pQServer, uint32_t nPort);
SOCKET __fastcall CreateSocketLocal(struct D2QServerStrc * pQServer, int nPort);
#endif // D2_MODULE_Fog
// 5 internal functions (defined in .cpp)

} // namespace Fog::Src::QServer::QServerNT