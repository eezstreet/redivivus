#include "Source/D2Client/UI/QuestView.h"
#include "Source/D2Common/Quests/Core/QuestDef.h"
#include "Source/D2Common/Quests/Core/QuestWire.h"
#include "Source/D2Game/Quests/Defs/QuestDefs.h"
#include "Source/D2Client/UI/QuestLog.h"
#include "Source/D2Client/UI/npcmenu.h"
#include "Source/D2Client/UI/QuestLogList.h"
#include "Source/D2Client/Sound/Sound.h"

namespace D2Client::UI::QuestView {

static D2QuestRecordLogStrc gsLog;
static int32_t gbNews;

void QUESTVIEW_Reset() {
    gsLog.nNumRecords = 0;
    gbNews = 0;
    QuestList::QUESTLIST_Reset();
}

void QUESTVIEW_Receive(const uint8_t* pPacket, int32_t nSize) {
    // The quest definitions are in this same executable; a joined game does not run the server that registers them.
    if (!D2Common::QuestDef::QUESTDEF_GetCount()) {
        D2Game::Quests::Defs::QUESTDEFS_RegisterAll();
    }

    int32_t nWhich = 0;
    const uint8_t* pBits = nullptr;
    int32_t nBits = 0;
    if (D2Common::QuestWire::QUESTWIRE_ReadBits(pPacket, nSize, &nWhich, &pBits, &nBits)) {
        if (nBits == 0x60) {
            if (nWhich == 0) {
                npcmenu::NPCMENU_ReadPlayerQuestRecord(pBits);
            } else {
                npcmenu::NPCMENU_ReadGameQuestRecord((uint8_t*)pBits);
            }
        }
        return;
    }

    int32_t nKind = 0;
    uint32_t dwQuest = 0;
    const int32_t nSub = D2Common::QuestWire::QUESTWIRE_Apply(&gsLog, pPacket, nSize, &nKind, &dwQuest);
    if (nSub == QSUB_NOTIFY) {
        const D2QuestDefStrc* pDef = D2Common::QuestDef::QUESTDEF_FindById(dwQuest);
        if (pDef && pDef->bHidden) {
            return;  // a hidden quest tells the player nothing
        }
        gbNews = 1;
        QuestList::QUESTLIST_OnChanged(nKind, dwQuest);
        QuestLog::QUESTLOG_NotifyRegistryNews();
        Sound::SOUND_PlaySound(eD2Sounds::SOUND_CURSOR_HOSTILE, nullptr, 0, 0, 0);
    } else if (nSub) {
        QuestList::QUESTLIST_OnChanged(-1, 0);
    }
}

const D2QuestRecordLogStrc* QUESTVIEW_GetLog() {
    return &gsLog;
}

int32_t QUESTVIEW_HasNews() {
    return gbNews;
}

void QUESTVIEW_ClearNews() {
    gbNews = 0;
}

} // namespace D2Client::UI::QuestView
