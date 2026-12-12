#include "Source/D2Common/Quests/Core/QuestWire.h"
#include "Source/D2Common/Quests/Core/QuestStore.h"

#include <string.h>

namespace D2Common::QuestWire {

static int32_t PutU8(uint8_t* p, int32_t n, uint32_t dw) { p[n] = (uint8_t)dw; return n + 1; }
static int32_t PutU16(uint8_t* p, int32_t n, uint32_t dw) { p[n] = (uint8_t)dw; p[n + 1] = (uint8_t)(dw >> 8); return n + 2; }
static int32_t PutU32(uint8_t* p, int32_t n, uint32_t dw) { n = PutU16(p, n, dw); return PutU16(p, n, dw >> 16); }
static uint32_t GetU16(const uint8_t* p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8); }
static uint32_t GetU32(const uint8_t* p) { return GetU16(p) | (GetU16(p + 2) << 16); }

static int32_t Head(uint8_t* pOut, int32_t nSub) {
    int32_t n = PutU8(pOut, 0, D2QUEST_PACKET_ID);
    n = PutU16(pOut, n, 0);
    return PutU8(pOut, n, (uint32_t)nSub);
}

static int32_t Finish(uint8_t* pOut, int32_t n) {
    PutU16(pOut, 1, (uint32_t)n);
    return n;
}

int32_t QUESTWIRE_BuildRecord(const D2QuestRecordStrc* pRec, uint8_t* pOut, int32_t nCap) {
    if (nCap < 3 + 4 + 4 + 1 + 1 + 2 * D2QUEST_MAX_OBJECTIVES + 12) {
        return 0;
    }

    int32_t n = Head(pOut, QSUB_RECORD);
    n = PutU32(pOut, n, pRec->dwId);
    n = PutU32(pOut, n, pRec->dwState);
    n = PutU8(pOut, n, pRec->nOutcome);
    n = PutU8(pOut, n, pRec->nNumCounters);
    for (int32_t i = 0; i < pRec->nNumCounters; i++) {
        const int32_t nValue = pRec->aCounters[i] < 0 ? 0 : (pRec->aCounters[i] > 0xffff ? 0xffff : pRec->aCounters[i]);
        n = PutU16(pOut, n, (uint32_t)nValue);
    }
    n = PutU32(pOut, n, pRec->dwStarted);
    n = PutU32(pOut, n, pRec->dwFinished);
    n = PutU32(pOut, n, pRec->dwFlags);
    return Finish(pOut, n);
}

int32_t QUESTWIRE_BuildClear(uint8_t* pOut, int32_t nCap) {
    if (nCap < 4) {
        return 0;
    }
    return Finish(pOut, Head(pOut, QSUB_CLEAR));
}

int32_t QUESTWIRE_BuildNotify(int32_t nKind, uint32_t dwQuest, uint8_t* pOut, int32_t nCap) {
    if (nCap < 9) {
        return 0;
    }
    int32_t n = Head(pOut, QSUB_NOTIFY);
    n = PutU8(pOut, n, (uint32_t)nKind);
    n = PutU32(pOut, n, dwQuest);
    return Finish(pOut, n);
}

int32_t QUESTWIRE_BuildBits(int32_t nWhich, const uint8_t* pBits, int32_t nBits, uint8_t* pOut, int32_t nCap) {
    if (nBits < 0 || nBits > 255 || nCap < 6 + nBits) {
        return 0;
    }
    int32_t n = Head(pOut, QSUB_BITS);
    n = PutU8(pOut, n, (uint32_t)nWhich);
    n = PutU8(pOut, n, (uint32_t)nBits);
    for (int32_t i = 0; i < nBits; i++) {
        n = PutU8(pOut, n, pBits[i]);
    }
    return Finish(pOut, n);
}

int32_t QUESTWIRE_ReadBits(const uint8_t* pPacket, int32_t nSize, int32_t* pnWhich, const uint8_t** ppBits, int32_t* pnBits) {
    if (nSize < 6 || pPacket[0] != D2QUEST_PACKET_ID || (int32_t)GetU16(pPacket + 1) != nSize || pPacket[3] != QSUB_BITS || nSize != 6 + pPacket[5]) {
        return 0;
    }
    *pnWhich = pPacket[4];
    *pnBits = pPacket[5];
    *ppBits = pPacket + 6;
    return 1;
}

int32_t QUESTWIRE_Apply(D2QuestRecordLogStrc* pLog, const uint8_t* pPacket, int32_t nSize, int32_t* pnKind, uint32_t* pdwQuest) {
    if (nSize < 4 || pPacket[0] != D2QUEST_PACKET_ID || (int32_t)GetU16(pPacket + 1) != nSize) {
        return 0;
    }

    const uint8_t* p = pPacket + 4;
    const int32_t nBody = nSize - 4;
    switch (pPacket[3]) {
        case QSUB_CLEAR:
            pLog->nNumRecords = 0;
            return QSUB_CLEAR;

        case QSUB_BITS:
            return QSUB_BITS;  // opaque to the log: QUESTWIRE_ReadBits

        case QSUB_NOTIFY:
            if (nBody < 5) {
                return 0;
            }
            *pnKind = p[0];
            *pdwQuest = GetU32(p + 1);
            return QSUB_NOTIFY;

        case QSUB_RECORD: {
            if (nBody < 10) {
                return 0;
            }
            const int32_t nCounters = p[9];
            if (nCounters > D2QUEST_MAX_OBJECTIVES || nBody != 10 + 2 * nCounters + 12) {
                return 0;
            }
            D2QuestRecordStrc* pRec = D2Common::QuestStore::QUESTSTORE_Ensure(pLog, GetU32(p));
            if (!pRec) {
                return 0;
            }
            pRec->dwState = GetU32(p + 4);
            pRec->nOutcome = p[8];
            pRec->nNumCounters = (uint8_t)nCounters;
            for (int32_t i = 0; i < nCounters; i++) {
                pRec->aCounters[i] = (int32_t)GetU16(p + 10 + 2 * i);
            }
            pRec->dwStarted = GetU32(p + 10 + 2 * nCounters);
            pRec->dwFinished = GetU32(p + 14 + 2 * nCounters);
            pRec->dwFlags = GetU32(p + 18 + 2 * nCounters);
            return QSUB_RECORD;
        }
    }

    return 0;
}

}  // namespace D2Common::QuestWire
