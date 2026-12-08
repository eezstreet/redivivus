#include "Source/D2Common/Chat/Ignorelist/StringEntryNode.h"
#include "Source/Storm/Storm.h"
#include "Source/D2Headers/d2_platform.h"

namespace D2Common::Chat::Ignorelist::StringEntryNode {

::StringEntryNode * __thiscall ScalarDeletingDestructor(::StringEntryNode * pThis, uint32_t dwFlags) {
    pThis->Destructor();
    if (dwFlags & 1 && pThis) {
      Storm::Source::SMem::SMemFree(pThis, "delete", -1, 0);
    }

    return pThis;
}

} // namespace D2Common::Chat::Ignorelist::StringEntryNode