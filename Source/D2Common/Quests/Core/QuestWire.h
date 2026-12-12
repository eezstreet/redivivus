#pragma once
// The quest sync packet (server to client, opcode D2QUEST_PACKET_ID), built and read here so it can be tested alone.
//
//   packet  := 0x2D u16 totalSize(including these three bytes) u8 sub payload
//   sub 1 record := u32 id, u32 state, u8 outcome, u8 n, u16 counters[n], u32 started, u32 finished
//   sub 2 clear  := (nothing) the client forgets every quest, a full sync follows
//   sub 3 notify := u8 kind (eD2QuestChange), u32 id
// The client keeps one log (the current difficulty's); a record replaces the one with the same id.

#include "Source/D2Common/Quests/Core/QuestTypes.h"

#define D2QUEST_PACKET_ID 0x2D
#define D2QUEST_PACKET_MAX 64

enum eD2QuestSub {
    QSUB_RECORD = 1,
    QSUB_CLEAR = 2,
    QSUB_NOTIFY = 3,
};

namespace D2Common::QuestWire {

// Each returns the packet size, or 0 if it does not fit in nCap.
int32_t QUESTWIRE_BuildRecord(const D2QuestRecordStrc* pRec, uint8_t* pOut, int32_t nCap);
int32_t QUESTWIRE_BuildClear(uint8_t* pOut, int32_t nCap);
int32_t QUESTWIRE_BuildNotify(int32_t nKind, uint32_t dwQuest, uint8_t* pOut, int32_t nCap);

// Applies a packet to the client's log. Returns the sub-type applied (QSUB_*), or 0 if the packet is malformed or
// from a newer protocol. For a notify, *pnKind and *pdwQuest say what happened.
int32_t QUESTWIRE_Apply(D2QuestRecordLogStrc* pLog, const uint8_t* pPacket, int32_t nSize, int32_t* pnKind, uint32_t* pdwQuest);

}  // namespace D2Common::QuestWire
