#pragma once
// A player's quest progress, and how it is saved. See QuestTypes.h for the data.
//
// Save format (forward compatible; append-only):
//   section  := "QST2" u16 formatVersion u32 bodyLength  body
//   body     := item*
//   item     := u16 tag  u32 length  payload[length]            (unknown tags are skipped, and kept on rewrite)
//   kTagDifficulty payload := u8 difficulty  item*              (the quest records of that difficulty)
//   kTagQuest      payload := item*                             (the fields below; unknown ones are kept)
//   quest fields: id u32, state u32, outcome u8, flags u32, counters (zigzag varints), started u32, finished u32
// A quest id the running build does not know is just a record that is never touched, and is written back unchanged.
// Fields a record has that this build does not know (up to D2QUEST_UNKNOWN_BYTES) are written back too.

#include "Source/D2Common/Quests/Core/QuestTypes.h"

namespace D2Common::QuestStore {

#define D2QUEST_FORMAT_VERSION 1

void QUESTSTORE_Clear(D2QuestStoreStrc* pStore);

D2QuestRecordStrc* QUESTSTORE_Find(D2QuestRecordLogStrc* pLog, uint32_t dwId);
// The record for dwId, added if it is not there; null if the log is full.
D2QuestRecordStrc* QUESTSTORE_Ensure(D2QuestRecordLogStrc* pLog, uint32_t dwId);

// Writes the section into pOut (nCap bytes). Returns its size, or 0 if it does not fit.
int32_t QUESTSTORE_Save(const D2QuestStoreStrc* pStore, uint8_t* pOut, int32_t nCap);
// Reads a section from pData (nSize bytes available). Returns the bytes it used, or 0 on bad data, with the store left
// empty. A newer format version is accepted as long as the framing is intact.
int32_t QUESTSTORE_Load(D2QuestStoreStrc* pStore, const uint8_t* pData, int32_t nSize);

}  // namespace D2Common::QuestStore
