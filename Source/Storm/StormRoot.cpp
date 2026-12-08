#include "Source/Storm/StormRoot.h"
#include "Source/Storm/Source/SEVT.h"
#include "Source/D2Headers/d2_platform.h"

namespace Storm {

// @blizzard SMsgBreakHandlerChain (SMSG.CPP)
int __stdcall SMsgBreakHandlerChain(void * pUnderMouse) {
    int nResult = Source::SEVT::SEvtBreakHandlerChain(pUnderMouse);
    return nResult;
}

} // namespace Storm