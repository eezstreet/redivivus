#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Game)
#error "D2Game header included by a module that may not use D2Game (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Game) && !defined(D2_LOADS_D2Game)
#error "internal D2Game header included from another module; include D2Game's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2UnitStrc;

// Data types
#ifndef D2_DEFINED_D2LinkNodeStrc
#define D2_DEFINED_D2LinkNodeStrc
struct D2LinkNodeStrc {
    /* 0x00 */ struct D2LinkNodeStrc * pNext;
    /* 0x04 */ struct D2LinkNodeStrc * pPrev;
};

#endif // D2_DEFINED_D2LinkNodeStrc
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Game)
D2_PACKED_BEGIN struct __attribute__((packed)) D2TaskNodeStrc {
    /* 0x00 */ uint32_t dwTimestamp; // Due time (TASK_GetTimestamp + delay); lists are ordered by signed difference
    /* 0x04 */ uint32_t dwCallbackId; // TASK_Dispatch halts at line 0x463 unless 0 (TASK_GameTickCallback)
    /* 0x08 */ uint32_t dwUserData; // Game token at both enqueue sites; TASK_GameTickCallback passes it to QSERVER_FindAndLockGame
    /* 0x0C */ D2LinkNodeStrc sLink; // Link in a slot's sTaskList
}; D2_PACKED_END

#endif // D2_MODULE_D2Game
#ifndef D2_DEFINED_D2TaskQueueSlotStrc
#define D2_DEFINED_D2TaskQueueSlotStrc
D2_PACKED_BEGIN struct __attribute__((packed)) D2TaskQueueSlotStrc {
    /* 0x00 */ uint32_t nSlotIndex; // index into gaTaskQueueHeadArray / aTaskQueueCriticalSections (0..31); stored at 005649c9
    /* 0x04 */ int32_t nTaskCount; // tasks enqueued into this slot; 0 at 005649cb, +1 per task at 00564ad6
    /* 0x08 */ D2LinkNodeStrc sTaskList; // self-linked head of this slot's task list (005649d2..005649d7)
    /* 0x10 */ D2LinkNodeStrc sSlotLink; // link in the gsTaskQueueListHead ring of slots
}; D2_PACKED_END

#endif // D2_DEFINED_D2TaskQueueSlotStrc
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Game)
typedef struct D2LinkNodeStrc * PD2TaskNodeLink;

#endif // D2_MODULE_D2Game
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Game)
typedef struct D2LinkNodeStrc * PD2TaskQueueSlotLink;

#endif // D2_MODULE_D2Game
// =============================================================================
// Global data (co-located with struct definitions)
// =============================================================================

namespace D2Game::GAME::Task {

extern struct D2TaskQueueSlotStrc * gaTaskQueueHeadArray[32];

} // namespace D2Game::GAME::Task

namespace D2Game::GAME::Task {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Game)
// Appends pLink to the circular {next, prev} list pList (inserted in front of the head): link.next = pList, link.prev = pList.prev, then both neighbours point at it. Halts (Linklist.h lines 119 ptList / 120 ptLink) on NULL.
// Provenance: asm 00564278..00564282, same body as LINKLIST_InsertBefore (lines 108/109); docs/data/win-assert-oracle.tsv.
void __fastcall TASK_LinkTaskToList(struct D2LinkNodeStrc * pList, struct D2LinkNodeStrc * pLink);
struct D2LinkNodeStrc * __fastcall TASK_UnlinkTaskFromList(struct D2LinkNodeStrc * pLink);
// Returns the current millisecond tick used to timestamp tasks. Wraps GetTickCount; the return is 32 bits in EAX only - EDX is never written before RET, and the sole caller stores four bytes.
uint32_t __stdcall TASK_GetTimestamp();
// Scheduled-task callback that drives one game's server tick. Looks up+locks the game by token (pTaskNode->dwUserData), runs ServerGameLoop and FlushAllClientPackets, then either reschedules itself in the per-bucket task queue (nParam&0x1f) for the next tick, or — if the game is empty/expired (idle >300s or frame in the shutdown window) — disconnects all clients (0xB0 ConnectionTerminated + cleanup), destroys the game by token, and unlinks/frees its task node. Uses the task-queue critical sections; halts via Fog ErrorManager on queue-invariant violations.
// @sourcefile .\GAME\Task.cpp
void __stdcall TASK_GameTickCallback(uint32_t nParam, struct D2TaskNodeStrc * pTaskNode);
// @sourcefile .\GAME\Task.cpp
void __stdcall TASK_FreeAllSlots();
// Enqueues a game task: stamps pTaskNode->dwTimestamp with TASK_GetTimestamp(), stores dwCallbackId and dwUserData, then, under lpCriticalSection_0088caa8, links pTaskNode->sLink at the tail of the last slot in the gsTaskQueueListHead ring, under that slot's critical section, bumps the slot's nTaskCount and gnTaskQueueTailIndex, and moves the slot link to the ring tail. Returns 1 when queued, 0 when the ring was uninitialised (it only self-links the head) or empty. Halts on NULL links (lines 0x77, 0x78, 0x6c).
// Provenance: asm 00564a00..00564b1b, EDI is the result (00564a49, 00564b15); RET 4.
BOOL __fastcall TASK_EnqueueGameTask(struct D2TaskNodeStrc * pTaskNode, uint32_t dwCallbackId, uint32_t dwUserData);
void __fastcall TASK_Dispatch(uint32_t nParam, struct D2TaskNodeStrc * pTaskNode);
BOOL __fastcall TASK_ReturnTrue(struct D2UnitStrc * pItem);
// Registers: pItem (ECX) is passed by the callers but not read.
void __fastcall TASK_Nop(struct D2UnitStrc * pItem);
void StaticInit_CriticalSection_0088caa8();
// Constructs the 32 task-queue critical sections in aTaskQueueCriticalSections through the compiler's array iterator, InitCriticalSection per element; THREADING_DeleteCriticalSection_Thunk is the matching destructor.
void StaticInit_aTaskQueueCriticalSections();
void StaticFini_CriticalSection_0088caa8();
void StaticFini_aTaskQueueCriticalSections();
#endif // D2_MODULE_D2Game
// 3 internal functions (defined in .cpp)

} // namespace D2Game::GAME::Task