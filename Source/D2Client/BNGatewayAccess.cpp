#include "Source/D2Client/BNGatewayAccess.h"
#include "Source/D2Client/D2BNetGatewayAccessStr.h"
#include "Source/D2Headers/d2_platform.h"

namespace D2Client::BNGatewayAccess {

int32_t __stdcall CurGateway(D2BNetGatewayAccessStr * pGatewayAccess) {
    /* 0x2e690  2  ?CurGateway@BNGatewayAccess@@QAGHXZ */ return pGatewayAccess->nCurGatewayIdx;
}

} // namespace D2Client::BNGatewayAccess