#include "Source/D2Common/Text/Text.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Headers/d2_pool.h"

static_assert(sizeof(void*) != 4 || sizeof(::D2GSPacketSrv0x27_TextStrc) == 0xc, "D2_NEW_AT(D2GSPacketSrv0x27_TextStrc): the 32-bit layout must be the 0xc bytes 1.14d allocates");

static_assert(sizeof(void*) != 4 || sizeof(::D2GSPacketSrv0x27_EntryStrc) == 0xc, "D2_NEW_AT(D2GSPacketSrv0x27_EntryStrc): the 32-bit layout must be the 0xc bytes 1.14d allocates");

#ifndef RECON_FPTD_pfnTextMessageCompare
#define RECON_FPTD_pfnTextMessageCompare
typedef int32_t (__fastcall *pfnTextMessageCompare)(uint16_t * pnCodeA, uint16_t * pnCodeB);
#endif

namespace D2Common::Text {

// @sourcefile .\Text\Text.cpp
// 1.14d mac: 0018aa67
D2GSPacketSrv0x27_TextStrc * __stdcall STRUCT_AllocTxtMessageForPacket0x27(D2PoolManagerStrc * pMemory) {
    D2GSPacketSrv0x27_TextStrc* pTxtMsg = D2_NEW_POOL_AT(pMemory, D2GSPacketSrv0x27_TextStrc, ".\\Text\\Text.cpp", 0x2b);
    pTxtMsg->pMemory = pMemory;
    pTxtMsg->pMessage = 0;
    pTxtMsg->nCount = 0;
    return pTxtMsg;
}

// @sourcefile .\Text\Text.cpp
// 1.14d mac: 0018aafd
static void TEXT_FreeAllMessages(D2GSPacketSrv0x27_TextStrc * ppPoolManager) {
    D2GSPacketSrv0x27_EntryStrc* pMemoryToFree = ppPoolManager->pMessage;
    while (pMemoryToFree) {
      D2GSPacketSrv0x27_EntryStrc* pNext;
      pNext = pMemoryToFree->pPrev;
      D2_FREE_POOL_AT(ppPoolManager->pMemory, pMemoryToFree, ".\\Text\\Text.cpp", 0x3c);
      pMemoryToFree = pNext;
    }

    ppPoolManager->nCount = 0;
}

// @sourcefile .\Text\Text.cpp
// 1.14d mac: 0018aab6
void __stdcall STRUCT_FreeTxtMessageForPacket0x27(D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text) {
    D2GSPacketSrv0x27_EntryStrc* pMemoryToFree = pGSPacketSrv0x27_Text->pMessage;
    while (pMemoryToFree) {
      D2GSPacketSrv0x27_EntryStrc* pPrev;
      pPrev = pMemoryToFree->pPrev;
      D2_FREE_POOL_AT(pGSPacketSrv0x27_Text->pMemory, pMemoryToFree, ".\\Text\\Text.cpp", 0x3c);
      pMemoryToFree = pPrev;
    }

    pGSPacketSrv0x27_Text->nCount = 0;
    D2_FREE_POOL_AT(pGSPacketSrv0x27_Text->pMemory, pGSPacketSrv0x27_Text, ".\\Text\\Text.cpp", 0x4c);
}

// @sourcefile .\Text\Text.cpp
void __stdcall AddNewGossipText(D2GSPacketSrv0x27_TextStrc * pGossipText, int32_t nStringIndex, int32_t bMenu) {
    D2GSPacketSrv0x27_EntryStrc* pOldHead = pGossipText->pMessage;
    D2GSPacketSrv0x27_EntryStrc* pNewEntry = D2_NEW_POOL_AT(pGossipText->pMemory, D2GSPacketSrv0x27_EntryStrc, ".\\Text\\Text.cpp", 0x5a);
    pNewEntry->pPrev = pOldHead;
    pNewEntry->nMessage = (short int)nStringIndex;
    pNewEntry->nType = bMenu;
    pGossipText->nCount++;
    pGossipText->pMessage = pNewEntry;
}

// 1.14d mac: 0018abb2
int32_t __stdcall TEXT_CountMessagesOfType2(D2GSPacketSrv0x27_TextStrc * pMsgList) {
    D2GSPacketSrv0x27_EntryStrc* pCurEntry;
    int nCount = 0;
    for (pCurEntry = pMsgList->pMessage; pCurEntry; pCurEntry = pCurEntry->pPrev) {
      if (pCurEntry->nType == 2) {
        nCount++;
      }
    }

    return nCount;
}

// 1.14d mac: 0018abd6
uint16_t __stdcall TEXT_GetMessageByIndex(D2GSPacketSrv0x27_TextStrc * pMsgList, int32_t nTargetIndex) {
    D2GSPacketSrv0x27_EntryStrc* pCurEntry = pMsgList->pMessage;
    int nIndex = 0;
    do {
      if (!pCurEntry) {
        return 0xe8c;
      }
      if (pCurEntry->nType == 2) {
        if (nIndex == nTargetIndex) {
          return pCurEntry->nMessage;
        }

        nIndex++;
      }

      pCurEntry = pCurEntry->pPrev;
    } while (true);
}

// 1.14d mac: 0018ac0a
uint16_t __stdcall OVERHEAD_GetMessageType0(D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text, int32_t nIndex) {
    D2GSPacketSrv0x27_EntryStrc* pCurEntry = pGSPacketSrv0x27_Text->pMessage;
    int nMatchCount = 0;
    do {
      if (!pCurEntry) {
        return 0xffff;
      }
      if (!pCurEntry->nType) {
        if (nMatchCount == nIndex) {
          return pCurEntry->nMessage;
        }

        nMatchCount++;
      }

      pCurEntry = pCurEntry->pPrev;
    } while (true);
}

// 1.14d mac: 0018ac3e
uint16_t __stdcall OVERHEAD_GetMessageType1(D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text, int32_t nTargetIndex) {
    D2GSPacketSrv0x27_EntryStrc* pCurEntry = pGSPacketSrv0x27_Text->pMessage;
    int nType1Count = 0;
    do {
      if (!pCurEntry) {
        return 0xffff;
      }
      if (pCurEntry->nType == 1) {
        if (nType1Count == nTargetIndex) {
          return pCurEntry->nMessage;
        }

        nType1Count++;
      }

      pCurEntry = pCurEntry->pPrev;
    } while (true);
}

// 1.14d mac: 0018ac72
void __stdcall BuildPacket0x27Messages(D2GSPacketSrv0x27_TextStrc * pTxtMsg, uint8_t * pOutMessageData) {
    int nSlot;
    D2GSPacketSrv0x27_EntryStrc* pCurEntry;
    if (!pTxtMsg) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", (void*)Fog::Src::ErrorManager::GetInstructionPointer(), 0xed);
      exit(-1);
    } else if (!pOutMessageData) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", (void*)Fog::Src::ErrorManager::GetInstructionPointer(), 0xee);
      exit(-1);
    } else {
      memset(pOutMessageData, 0, 34 * sizeof(pOutMessageData[0]));
      pCurEntry = pTxtMsg->pMessage;
      *pOutMessageData = (uint8_t)pTxtMsg->nCount;
      nSlot = 0;
      while (true) {
        if (!pCurEntry) {
          return;
        }
        if (nSlot >= 8) {
          break;
        }

        *(char*)((char*)pOutMessageData + 2) = (char)pCurEntry->nType;
        *(short int*)((char*)pOutMessageData + 4) = pCurEntry->nMessage;
        pCurEntry = pCurEntry->pPrev;
        nSlot++;
        pOutMessageData = (uint8_t*)((char*)pOutMessageData + 4);
      }

      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", (void*)Fog::Src::ErrorManager::GetInstructionPointer(), 0xf8);
      exit(-1);
    }
}

// @sourcefile .\Text\Text.cpp
// 1.14d mac: 0018ad30
void __stdcall StoreMessages(D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text, uint8_t * pPacketData) {
    D2GSPacketSrv0x27_EntryStrc* pNewEntry;
    uint32_t byMsgType;
    short int nMsgCode;
    short int* pCurPacket;
    D2GSPacketSrv0x27_EntryStrc* pOldHead;
    int nGSPacketSrv0x27_Text;
    D2GSPacketSrv0x27_TextStrc* pTxtMsg = pGSPacketSrv0x27_Text;
    if (!pGSPacketSrv0x27_Text) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x10b);
      exit(-1);
    } else if (!pPacketData) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x10c);
      exit(-1);
    } else {
      TEXT_FreeAllMessages(pGSPacketSrv0x27_Text);
      if (!(*pPacketData < 8)) {
        Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x112);
        exit(-1);
      }

      nGSPacketSrv0x27_Text = 0x0;
      pCurPacket = (short int*)pPacketData;
      if (*pPacketData <= 0) {
        return;
      }

      do {
        byMsgType = *(uint8_t*)(pCurPacket + 1);
        nMsgCode = pCurPacket[2];
        pOldHead = pTxtMsg->pMessage;
        pNewEntry = D2_NEW_POOL_AT(pTxtMsg->pMemory, D2GSPacketSrv0x27_EntryStrc, ".\\Text\\Text.cpp", 0x5a);
        pNewEntry->pPrev = pOldHead;
        pNewEntry->nMessage = nMsgCode;
        pNewEntry->nType = byMsgType;
        pTxtMsg->nCount++;
        pTxtMsg->pMessage = pNewEntry;
        nGSPacketSrv0x27_Text++;
        pCurPacket += 2;
      } while (nGSPacketSrv0x27_Text < (int)(uint32_t)*pPacketData);

      return;
    }
}

int32_t __fastcall TEXT_CompareMessagesByCode(uint16_t * pnCodeA, uint16_t * pnCodeB) {
    if (*pnCodeA > *pnCodeB) {
      return 1;
    }
    if (*pnCodeA < *pnCodeB) {
      return -1;
    }

    return 0;
}

// The scratch record TEXT_SortMessageList sorts. It is always 12 bytes (the stride that function uses when it fills the
// buffer); D2GSPacketSrv0x27_EntryStrc is 16 bytes on x64 because of its pPrev pointer, so it cannot be used to walk the buffer.
struct D2TextSortRecord {
    short nMessage;
    uint8_t field_0x2;
    uint8_t field_0x3;
    int nType;
    int nPad;
};
static_assert(sizeof(D2TextSortRecord) == 12, "TEXT_SortMessageList fills its buffer with 12-byte records");

void __thiscall TEXT_SortMessages(uint16_t nCount, uint16_t * pEntries, pfnTextMessageCompare pfnCompare) {
    if (nCount <= 1) {
      return;
    }

    D2TextSortRecord* pArray = (D2TextSortRecord*)pEntries;
    D2TextSortRecord sPrev;
    sPrev.nMessage = pArray[0].nMessage;
    sPrev.nType = pArray[0].nType;

    for (uint32_t i = 1; i < nCount; ++i) {
      D2TextSortRecord sPivot;
      sPivot.nMessage = pArray[i].nMessage;
      sPivot.nType = pArray[i].nType;
      if ((*pfnCompare)((uint16_t*)&sPrev, (uint16_t*)&sPivot) > 0) {
        pArray[i].nMessage = sPrev.nMessage;
        pArray[i].nType = sPrev.nType;

        uint32_t nInsertIndex = i - 1;
        while (nInsertIndex > 0) {
          D2TextSortRecord sInner;
          sInner.nType = pArray[nInsertIndex - 1].nType;
          sInner.nMessage = pArray[nInsertIndex - 1].nMessage;
          if ((*pfnCompare)((uint16_t*)&sInner, (uint16_t*)&sPivot) <= 0) {
            break;
          }

          pArray[nInsertIndex].nType = sInner.nType;
          pArray[nInsertIndex].nMessage = sInner.nMessage;
          --nInsertIndex;
        }

        pArray[nInsertIndex].nType = sPivot.nType;
        pArray[nInsertIndex].nMessage = sPivot.nMessage;
      } else {
        sPrev.nMessage = sPivot.nMessage;
        sPrev.nType = sPivot.nType;
      }
    }
}

// @sourcefile .\Text\Text.cpp
// 1.14d mac: 0018ae3e
void __stdcall TEXT_SortMessageList(D2GSPacketSrv0x27_TextStrc * pGSPacketSrv0x27_Text) {
    if (!pGSPacketSrv0x27_Text) {
      Fog::Src::ErrorManager::ERROR_UnrecoverableInternalError_Halt("", Fog::Src::ErrorManager::GetInstructionPointer(), 0x165);
      exit(-1);
    }
    if ((uint16_t)pGSPacketSrv0x27_Text->nCount <= 1) {
      return;
    }

    D2GSPacketSrv0x27_EntryStrc* pCurEntry = pGSPacketSrv0x27_Text->pMessage;
    uint16_t* pSortBuf = (uint16_t*)D2_ALLOC_POOL_AT(pGSPacketSrv0x27_Text->pMemory, (uint32_t)(uint16_t)pGSPacketSrv0x27_Text->nCount * 0xc, ".\\Text\\Text.cpp", 0x16c);
    uint16_t* pBufSlot = pSortBuf;
    for (; pCurEntry; pCurEntry = pCurEntry->pPrev) {
      *pBufSlot = pCurEntry->nMessage;
      *(int*)(pBufSlot + 2) = pCurEntry->nType;
      pBufSlot += 6;
    }

    TEXT_SortMessages(pGSPacketSrv0x27_Text->nCount, pSortBuf, TEXT_CompareMessagesByCode);
    pCurEntry = pGSPacketSrv0x27_Text->pMessage;
    int iEntry = 0;
    if ((uint16_t)pGSPacketSrv0x27_Text->nCount > 0) {
      pBufSlot = pSortBuf;
      do {
        pCurEntry->nMessage = *pBufSlot;
        pCurEntry->nType = *(int*)(pBufSlot + 2);
        pCurEntry = pCurEntry->pPrev;
        iEntry++;
        pBufSlot += 6;
      } while (iEntry < (int)(uint32_t)(uint16_t)pGSPacketSrv0x27_Text->nCount);
    }

    D2_FREE_POOL_AT(pGSPacketSrv0x27_Text->pMemory, pSortBuf, ".\\Text\\Text.cpp", 0x17e);
}

} // namespace D2Common::Text