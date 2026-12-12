#include "Source/D2Common/Quests/Core/QuestStore.h"

#include <string.h>

namespace D2Common::QuestStore {

#define QTAG_DIFFICULTY 1
#define QTAG_QUEST 2

#define QFIELD_ID 1
#define QFIELD_STATE 2
#define QFIELD_OUTCOME 3
#define QFIELD_FLAGS 4
#define QFIELD_COUNTERS 5
#define QFIELD_START 6
#define QFIELD_FINISH 7

// A growing write into a caller's buffer; it stops writing, and remembers, when the buffer is full.
struct D2QuestWriterStrc {
    uint8_t* pBuf;
    int32_t nCap;
    int32_t nLen;
    int32_t bOverflow;
};

static void PutByte(D2QuestWriterStrc* pW, uint8_t nByte) {
    if (pW->nLen < pW->nCap) {
        pW->pBuf[pW->nLen] = nByte;
    } else {
        pW->bOverflow = 1;
    }
    pW->nLen++;
}

static void PutBytes(D2QuestWriterStrc* pW, const uint8_t* pData, int32_t nCount) {
    for (int32_t i = 0; i < nCount; i++) {
        PutByte(pW, pData[i]);
    }
}

static void Put16(D2QuestWriterStrc* pW, uint16_t n) {
    PutByte(pW, (uint8_t)n);
    PutByte(pW, (uint8_t)(n >> 8));
}

static void Put32(D2QuestWriterStrc* pW, uint32_t dw) {
    for (int32_t i = 0; i < 4; i++) {
        PutByte(pW, (uint8_t)(dw >> (8 * i)));
    }
}

static uint16_t Get16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t Get32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

static int32_t PutVarintTo(uint8_t* pOut, int32_t n) {
    uint32_t dw = ((uint32_t)n << 1) ^ (uint32_t)(n >> 31);  // zigzag, so small negatives stay small
    int32_t nLen = 0;
    while (dw >= 0x80) {
        pOut[nLen++] = (uint8_t)(dw | 0x80);
        dw >>= 7;
    }
    pOut[nLen++] = (uint8_t)dw;
    return nLen;
}

static int32_t GetVarint(const uint8_t** ppData, const uint8_t* pEnd, int32_t* pnOut) {
    uint32_t dw = 0;
    const uint8_t* p = *ppData;
    for (int32_t nShift = 0; nShift < 35; nShift += 7) {
        if (p >= pEnd) {
            return 0;
        }
        const uint8_t nByte = *p++;
        dw |= (uint32_t)(nByte & 0x7f) << nShift;
        if (!(nByte & 0x80)) {
            *pnOut = (int32_t)((dw >> 1) ^ (~(dw & 1) + 1));
            *ppData = p;
            return 1;
        }
    }
    return 0;
}

// An item with a payload of nLen bytes already in pData: tag, length, payload.
static void PutItem(D2QuestWriterStrc* pW, uint16_t nTag, const uint8_t* pData, int32_t nLen) {
    Put16(pW, nTag);
    Put32(pW, (uint32_t)nLen);
    PutBytes(pW, pData, nLen);
}

static void PutU32Item(D2QuestWriterStrc* pW, uint16_t nTag, uint32_t dw) {
    uint8_t aBytes[4] = { (uint8_t)dw, (uint8_t)(dw >> 8), (uint8_t)(dw >> 16), (uint8_t)(dw >> 24) };
    PutItem(pW, nTag, aBytes, 4);
}

// The size of the next item at p, or 0 if the framing is broken. Fills the tag and the payload.
static int32_t ReadItem(const uint8_t* p, const uint8_t* pEnd, uint16_t* pnTag, const uint8_t** ppPayload, int32_t* pnLen) {
    if (pEnd - p < 6) {
        return 0;
    }
    const uint32_t dwLen = Get32(p + 2);
    if (dwLen > (uint32_t)(pEnd - p - 6)) {
        return 0;
    }
    *pnTag = Get16(p);
    *ppPayload = p + 6;
    *pnLen = (int32_t)dwLen;
    return 6 + (int32_t)dwLen;
}

static void SaveQuest(D2QuestWriterStrc* pW, const D2QuestRecordStrc* pRec) {
    uint8_t aBody[96 + D2QUEST_UNKNOWN_BYTES];
    D2QuestWriterStrc sBody = { aBody, (int32_t)sizeof(aBody), 0, 0 };
    PutU32Item(&sBody, QFIELD_ID, pRec->dwId);
    PutU32Item(&sBody, QFIELD_STATE, pRec->dwState);
    if (pRec->nOutcome) {
        PutItem(&sBody, QFIELD_OUTCOME, &pRec->nOutcome, 1);
    }
    if (pRec->dwFlags) {
        PutU32Item(&sBody, QFIELD_FLAGS, pRec->dwFlags);
    }
    if (pRec->nNumCounters) {
        uint8_t aCounters[D2QUEST_MAX_OBJECTIVES * 5];
        int32_t nLen = 0;
        for (int32_t i = 0; i < pRec->nNumCounters && i < D2QUEST_MAX_OBJECTIVES; i++) {
            nLen += PutVarintTo(aCounters + nLen, pRec->aCounters[i]);
        }
        PutItem(&sBody, QFIELD_COUNTERS, aCounters, nLen);
    }
    if (pRec->dwStarted) {
        PutU32Item(&sBody, QFIELD_START, pRec->dwStarted);
    }
    if (pRec->dwFinished) {
        PutU32Item(&sBody, QFIELD_FINISH, pRec->dwFinished);
    }
    PutBytes(&sBody, pRec->aUnknown, pRec->nNumUnknown);
    PutItem(pW, QTAG_QUEST, aBody, sBody.nLen);
}

static int32_t LoadQuest(const uint8_t* pData, int32_t nLen, D2QuestRecordStrc* pRec) {
    int32_t bHasId = 0;
    const uint8_t* p = pData;
    const uint8_t* pEnd = pData + nLen;
    memset(pRec, 0, sizeof(*pRec));
    pRec->bAcknowledged = 1;
    while (p < pEnd) {
        uint16_t nTag;
        const uint8_t* pPayload;
        int32_t nPayload;
        const int32_t nItem = ReadItem(p, pEnd, &nTag, &pPayload, &nPayload);
        if (!nItem) {
            return 0;
        }
        switch (nTag) {
            case QFIELD_ID:
                if (nPayload == 4) { pRec->dwId = Get32(pPayload); bHasId = 1; }
                break;
            case QFIELD_STATE:
                if (nPayload == 4) pRec->dwState = Get32(pPayload);
                break;
            case QFIELD_OUTCOME:
                if (nPayload == 1) pRec->nOutcome = pPayload[0];
                break;
            case QFIELD_FLAGS:
                if (nPayload == 4) pRec->dwFlags = Get32(pPayload);
                break;
            case QFIELD_START:
                if (nPayload == 4) pRec->dwStarted = Get32(pPayload);
                break;
            case QFIELD_FINISH:
                if (nPayload == 4) pRec->dwFinished = Get32(pPayload);
                break;
            case QFIELD_COUNTERS: {
                const uint8_t* q = pPayload;
                int32_t nCounter;
                while (q < pPayload + nPayload && pRec->nNumCounters < D2QUEST_MAX_OBJECTIVES && GetVarint(&q, pPayload + nPayload, &nCounter)) {
                    pRec->aCounters[pRec->nNumCounters++] = nCounter;
                }
                break;
            }
            default:
                // A field a newer build wrote: keep it so a rewrite does not lose it.
                if (pRec->nNumUnknown + nItem <= D2QUEST_UNKNOWN_BYTES) {
                    memcpy(pRec->aUnknown + pRec->nNumUnknown, p, nItem);
                    pRec->nNumUnknown = (uint8_t)(pRec->nNumUnknown + nItem);
                }
                break;
        }
        p += nItem;
    }
    return bHasId;
}

void QUESTSTORE_Clear(D2QuestStoreStrc* pStore) { memset(pStore, 0, sizeof(*pStore)); }

D2QuestRecordStrc* QUESTSTORE_Find(D2QuestRecordLogStrc* pLog, uint32_t dwId) {
    for (int32_t i = 0; i < pLog->nNumRecords; i++) {
        if (pLog->aRecords[i].dwId == dwId) {
            return &pLog->aRecords[i];
        }
    }
    return 0;
}

D2QuestRecordStrc* QUESTSTORE_Ensure(D2QuestRecordLogStrc* pLog, uint32_t dwId) {
    D2QuestRecordStrc* pRec = QUESTSTORE_Find(pLog, dwId);
    if (pRec) {
        return pRec;
    }
    if (pLog->nNumRecords >= D2QUEST_MAX_RECORDS) {
        return 0;
    }
    pRec = &pLog->aRecords[pLog->nNumRecords++];
    memset(pRec, 0, sizeof(*pRec));
    pRec->dwId = dwId;
    pRec->bAcknowledged = 1;
    return pRec;
}

int32_t QUESTSTORE_Save(const D2QuestStoreStrc* pStore, uint8_t* pOut, int32_t nCap) {
    // The body is written first into the caller's buffer after a 10-byte header, then the header is filled in.
    D2QuestWriterStrc sW = { pOut, nCap, 10, 0 };
    if (nCap < 10) {
        return 0;
    }
    for (int32_t nDiff = 0; nDiff < D2QUEST_DIFFICULTIES; nDiff++) {
        // A difficulty item's length is known only at the end, so it is patched in.
        const int32_t nStart = sW.nLen;
        Put16(&sW, QTAG_DIFFICULTY);
        Put32(&sW, 0);
        PutByte(&sW, (uint8_t)nDiff);
        const D2QuestRecordLogStrc* pLog = &pStore->aLogs[nDiff];
        for (int32_t i = 0; i < pLog->nNumRecords; i++) {
            SaveQuest(&sW, &pLog->aRecords[i]);
        }
        if (!sW.bOverflow) {
            const uint32_t dwLen = (uint32_t)(sW.nLen - nStart - 6);
            for (int32_t b = 0; b < 4; b++) {
                pOut[nStart + 2 + b] = (uint8_t)(dwLen >> (8 * b));
            }
        }
    }
    PutBytes(&sW, pStore->aTopUnknown, pStore->nNumTopUnknown);
    if (sW.bOverflow) {
        return 0;
    }
    pOut[0] = 'Q'; pOut[1] = 'S'; pOut[2] = 'T'; pOut[3] = '2';
    pOut[4] = (uint8_t)D2QUEST_FORMAT_VERSION;
    pOut[5] = (uint8_t)(D2QUEST_FORMAT_VERSION >> 8);
    const uint32_t dwBody = (uint32_t)(sW.nLen - 10);
    for (int32_t b = 0; b < 4; b++) {
        pOut[6 + b] = (uint8_t)(dwBody >> (8 * b));
    }
    return sW.nLen;
}

int32_t QUESTSTORE_Load(D2QuestStoreStrc* pStore, const uint8_t* pData, int32_t nSize) {
    QUESTSTORE_Clear(pStore);
    if (nSize < 10 || memcmp(pData, "QST2", 4) != 0) {
        return 0;
    }
    const uint32_t dwBody = Get32(pData + 6);
    if (dwBody > (uint32_t)(nSize - 10)) {
        return 0;
    }
    const uint8_t* p = pData + 10;
    const uint8_t* pEnd = p + dwBody;
    while (p < pEnd) {
        uint16_t nTag;
        const uint8_t* pPayload;
        int32_t nPayload;
        const int32_t nItem = ReadItem(p, pEnd, &nTag, &pPayload, &nPayload);
        if (!nItem) {
            QUESTSTORE_Clear(pStore);
            return 0;
        }
        if (nTag == QTAG_DIFFICULTY && nPayload >= 1 && pPayload[0] < D2QUEST_DIFFICULTIES) {
            D2QuestRecordLogStrc* pLog = &pStore->aLogs[pPayload[0]];
            const uint8_t* q = pPayload + 1;
            const uint8_t* pQEnd = pPayload + nPayload;
            while (q < pQEnd) {
                uint16_t nQTag;
                const uint8_t* pQPayload;
                int32_t nQPayload;
                const int32_t nQItem = ReadItem(q, pQEnd, &nQTag, &pQPayload, &nQPayload);
                if (!nQItem) {
                    QUESTSTORE_Clear(pStore);
                    return 0;
                }
                if (nQTag == QTAG_QUEST && pLog->nNumRecords < D2QUEST_MAX_RECORDS) {
                    if (LoadQuest(pQPayload, nQPayload, &pLog->aRecords[pLog->nNumRecords])) {
                        pLog->nNumRecords++;
                    }
                }
                q += nQItem;
            }
        } else if (pStore->nNumTopUnknown + nItem <= D2QUEST_TOP_UNKNOWN_BYTES) {
            memcpy(pStore->aTopUnknown + pStore->nNumTopUnknown, p, nItem);
            pStore->nNumTopUnknown += nItem;
        }
        p += nItem;
    }
    return 10 + (int32_t)dwBody;
}

}  // namespace D2Common::QuestStore
