#include "Source/Bnclient/Debug.h"
#include "Source/Bnclient/BnSend.h"
#include "Source/Bnclient/BnSend.data.h"
#include "Source/Storm/Storm.h"
#include "Source/D2Headers/d2_platform.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


namespace Bnclient::Debug {

// 1.14d mac: 0005aacf
void __fastcall DEBUG_SetLoggingFlag(D2IniConfigStrc * nLoggingFlag) {
    // Static local variables (originally global data)
    static D2IniConfigStrc * g_nDebugLoggingFlag; D2_STATIC_GUARD_BSS(g_nDebugLoggingFlag, "Bnclient::Debug::DEBUG_SetLoggingFlag::g_nDebugLoggingFlag");

    g_nDebugLoggingFlag = nLoggingFlag;
}

// Returns _time32(pTime) with pTime passed in EAX (CRT inline time() copy).
// Provenance: asm 0051a470..0051a479; unreferenced in 1.14d.
static __time32_t __stdcall DEBUG_GetTime32(__time32_t * pTime) {
    __time32_t _Var1 = _time32(pTime);
    return _Var1;
}

void DEBUG_Trace(char * str, ...) {

}

static void * keep_0051a470 = (0 ? (DEBUG_GetTime32(*(__time32_t * *)0), (void *)0) : (void *)0);

} // namespace Bnclient::Debug

// The SID_CLIENTID2 sender and the token accessors sit in this object, not in BnSend's: BnSend's
// callers of BNSEND_GetServerToken reload their globals and keep no register live across it.
namespace Bnclient::BnSend {

// 1.14d mac: 00056253
void __fastcall BNSEND_SetServerToken(uint32_t nServerToken) {
    g_nBNetServerToken = nServerToken;
}

// Returns cached Battle.net server token (g_nBNetServerToken) received from SID_AUTH_INFO. Used during CD key authentication.
uint32_t __stdcall BNSEND_GetServerToken() {
    return g_nBNetServerToken;
}

// 1.14d mac: 00056278
void __fastcall BNSEND_SetClientToken(DWORD nClientToken) {
    g_nBNetClientToken = nClientToken;
}

// 1.14d mac: 0005628c
DWORD __stdcall BNCLIENT_GetBNetClientToken() {
    return g_nBNetClientToken;
}

} // namespace Bnclient::BnSend
