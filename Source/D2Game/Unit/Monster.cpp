#include "Source/D2Game/Unit/Monster.h"
#include "Source/D2Game/Unit/Monster.inline.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/D2Headers/d2_platform.h"

namespace D2Game::UNIT::Monster {

D2AiGeneralStrc * __fastcall GetAiGeneral(D2UnitStrc * pUnit) {
    if (pUnit && pUnit->eUnitType == eD2UnitType::UNIT_MONSTER && pUnit->pUnitData.pUnitDataMonster) {
      return pUnit->pUnitData.pUnitDataMonster->pAiGeneralOrClientFlags.pAiGeneral;
    }

    return nullptr;
}

static void * keep_00541830 = (0 ? (SetComponent(*(D2UnitStrc * *)0, *(uint8_t *)0, *(uint8_t *)0), (void *)0) : (void *)0);

} // namespace D2Game::UNIT::Monster
