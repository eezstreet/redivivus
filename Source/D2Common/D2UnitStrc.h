#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Common)
#error "D2Common header included by a module that may not use D2Common (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Common) && !defined(D2_LOADS_D2Common)
#error "internal D2Common header included from another module; include D2Common's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/Unit.h"

// Forward declarations
struct D2AnimDataRecordStrc;
struct D2DrlgActStrc;
struct D2DynamicPathStrc;
struct D2GfxInfoUnkStrc;
struct D2GfxUnknown_0xa8;
struct D2InventoryStrc;
struct D2LightMapStrc;
struct D2MonSeqTxt;
struct D2ParticleStrc;
struct D2PoolManagerStrc;
struct D2SUnitMsgStrc;
struct D2SkillStrc;
struct D2StatListExStrc;
struct D2TimerStrc;
enum class eD2UnitType : uint32_t;

// Data types
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2Common.h"
#ifndef D2_DEFINED_uD2UnitMode
#define D2_DEFINED_uD2UnitMode
union uD2UnitMode {
    /* 0x00 */ eD2PlayerAnimMode ePlayerMode; // match with plrmode..txt
    /* 0x00 */ eD2MonsterAnimMode eMonsterMode; // match with monmode.txt
    /* 0x00 */ eD2ObjectAnimMode eObjectMode; // match with objmode.txt
    /* 0x00 */ eD2ItemAnimMode eItemMode; // holds up information about container
    /* 0x00 */ eCollisionFlags eMissileCollision; // hold up information about missile collision
    /* 0x00 */ uint32_t field_1c; // decompiler cast: mode value at +0x1c in caller frame
    /* 0x00 */ uint32_t field_3; // decompiler cast: mode value at byte offset 3
};

#endif // D2_DEFINED_uD2UnitMode
#ifndef D2_DEFINED_uD2UnitClassId
#define D2_DEFINED_uD2UnitClassId
// The class index of a unit: which table it indexes depends on the unit's type (nUnitType).
// The views are the typed ways to read it; the conversion to int32_t is the untyped index, for
// code that does not know the unit type (it reads and writes the same four bytes).
union uD2UnitClassId {
    /* 0x00 */ eD2PlayerClassID ePlayerClass; // playerclass.txt (UNIT_PLAYER)
    /* 0x00 */ eD2MonsterClassId eMonsterClass; // monstats.txt (UNIT_MONSTER)
    /* 0x00 */ eD2ObjectClassId eObjectClass; // objects.txt (UNIT_OBJECT)
    /* 0x00 */ eMissilesId eMissileClass; // missiles.txt (UNIT_MISSILE)
    /* 0x00 */ eD2ItemClassId eItemClass; // weapons.txt, armor.txt, misc.txt (UNIT_ITEM)
    /* 0x00 */ eD2LvlWarpId eWarpClass; // lvlwarp.txt (UNIT_WARP)
    /* 0x00 */ int32_t nRaw; // the untyped index

    operator int32_t() const { return nRaw; }
    uD2UnitClassId& operator=(int32_t nValue) { nRaw = nValue; return *this; }
};

#endif // D2_DEFINED_uD2UnitClassId
#pragma pack(push, 1)
struct D2UnitStrc {
    /* 0x00 */ eD2UnitType eUnitType; // 0=PLAYER 1=MONSTER 2=OBJECT 3=MISSILE 4=ITEM 5=WARP
    /* 0x04 */ uD2UnitClassId nClassId; // hcIdx from PlrClass/MonStats/Objects/Missiles/Items/LvlWarps txt, by eUnitType
    /* 0x08 */ struct D2PoolManagerStrc * pMemory;
    /* 0x0C */ uint32_t nUnitGUID;
    /* 0x10 */ uD2UnitMode eAnimMode;
    /* 0x14 */ D2UnitDataUnion pUnitData;
    /* 0x18 */ eAct nAct;
    /* 0x19 */ uint8_t unk0x19[3]; // alignment padding
    /* 0x1C */ struct D2DrlgActStrc * pDrlgAct;
    /* 0x20 */ D2SeedStrc sSeed;
    /* 0x28 */ int nInitSeed;
    /* 0x2C */ D2PathUnion pPath;
    /* 0x30 */ struct D2MonSeqTxt * pAnimSeq;
    /* 0x34 */ int nSeqFrameCount;
    /* 0x38 */ int nSeqFrame;
    /* 0x3C */ uint32_t nSeqAnimSpeed;
    /* 0x40 */ uint32_t nSeqMode;
    /* 0x44 */ int nGfxCurrentFrame; // nSeqCurrentFramePrecise - 8-bit fixed point
    /* 0x48 */ int32_t nFrameCount; // frame count in 8-bit fixed point (frames << 8); compared signed (UpdateFrame, AdvanceAnimFrame) and shifted with SAR
    /* 0x4C */ short nAnimSpeed;
    /* 0x4E */ uint8_t nActionFrame;
    /* 0x4F */ uint8_t unk0x4F; // alignment padding
    /* 0x50 */ struct D2AnimDataRecordStrc * pAnimData;
    /* 0x54 */ struct D2GfxInfoStrc * pGfxInfo;
    /* 0x58 */ uint8_t * pGfxDataCopy; // struct D2GfxDataStrc* - copy of pGfxInfo
    /* 0x5C */ struct D2StatListExStrc * pStatsEx;
    /* 0x60 */ struct D2InventoryStrc * pInventory;
    /* 0x64 */ D2UnionData0x64 uSideData; // server/client union 0x64-0x90
    /* 0x94 */ eD2UnitType eOwnerType;
    /* 0x98 */ uint32_t nOwnerGUID;
    /* 0x9C */ eD2UnitType eKillerType;
    /* 0xA0 */ uint32_t nKillerGUID;
    /* 0xA4 */ struct D2HoverTextStrc * pHoverText;
    /* 0xA8 */ struct D2SkillListStrc * pSkillsList;
    /* 0xAC */ uint8_t * pCombat; // D2CombatStrc*
    /* 0xB0 */ uint32_t dwLastHitClass;
    /* 0xB4 */ uint32_t unk0xB4; // unknown
    /* 0xB8 */ uint32_t dwDropItemCode; // 4CC item code set by quest/object systems e.g. ' 2mc' ' bks'
    /* 0xBC */ uint32_t unk0xBC; // unknown[0]
    /* 0xC0 */ uint32_t unk0xC0; // unknown[1]
    /* 0xC4 */ eD2UnitFlags eUnitFlags; // dwFlags
    /* 0xC8 */ eD2UnitFlagsEx eUnitFlagsEx; // dwFlagEx
    /* 0xCC */ uint8_t * pUnused0xCC; // may be quest related
    /* 0xD0 */ int nNodeTableIndex; // dwNodeIndex
    /* 0xD4 */ uint32_t dwTickCount;
    /* 0xD8 */ struct D2ServerCmdStrc * pServerCmd; // dwSrvTickCount(server) / pPacketList(client)
    /* 0xDC */ struct D2TimerStrc * pTimerList; // head of this unit's timer list (D2TimerStrc.pNextTimerOnUnit chain)
    /* 0xE0 */ struct D2UnitStrc * pChangeNextUnit; // pUnitNext_0 - change list next
    /* 0xE4 */ struct D2UnitStrc * pListNext; // pUnitNext - hash table next
    /* 0xE8 */ struct D2UnitStrc * pRoomNext; // pRoomFirstUnit - room unit list next
    /* 0xEC */ struct D2SUnitMsgStrc * pMsgFirst; // SUnitMsgActual
    /* 0xF0 */ struct D2SUnitMsgStrc * pMsgLast; // SUnitMsgQueue
};
#pragma pack(pop)
