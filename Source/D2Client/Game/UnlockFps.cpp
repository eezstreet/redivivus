#include "Source/D2Client/Game/UnlockFps.h"
#include <cstdlib>
#include "Source/D2Client/D2IniConfigStrc.h"
#include "Source/D2Client/Unit/Player.h"
#include "Source/D2Common/D2Common.h"
#include "Source/D2Common/D2UnitStrc.h"
#include "Source/Fog/Fog.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/D2Client.globals.h"

namespace D2Client::GAME::UnlockFps {

static const uint32_t UNLOCKFPS_PERIOD_MS = 16;      // 60 Hz
static const uint32_t UNLOCKFPS_SIM_TICK_MS = 40;    // 25 Hz: one client world update
static const int32_t UNLOCKFPS_SNAP_PX = 128;        // a jump this big is a teleport, not walking
static const uint32_t UNLOCKFPS_STATS_MS = 5000;
// Client ticks are handled on the present grid, so they arrive up to a present late and their real
// spacing alternates (about 32 and 48 ms for a 40 ms tick). The glide is timed from a smoothed tick time
// that stays on the 40 ms beat, at most this far behind the arrival, and may run on past one tick by
// this much (extrapolating at the last speed) instead of stopping dead.
static const int32_t UNLOCKFPS_MAX_LATE_MS = 24;
static const int32_t UNLOCKFPS_MAX_SINCE_MS = 64;

// Pacer.
static BOOL gbUnlockFpsTimerRaised = 0;
static BOOL gbUnlockFpsAnchored = 0;
static uint32_t gdwUnlockFpsNextPresent = 0;
static uint32_t gdwUnlockFpsLastPoll = 0;
static uint32_t gdwUnlockFpsFrameId = 1;  // changes per present; 0 never matches a cache

// The last two tick positions of the player, in screen units and in 16.16 precision units.
static BOOL gbUnlockFpsHaveSnap = 0;
static uint32_t gdwUnlockFpsLastClientTick = 0;
static int32_t gnUnlockFpsPrevX = 0;
static int32_t gnUnlockFpsPrevY = 0;
static int32_t gnUnlockFpsCurX = 0;
static int32_t gnUnlockFpsCurY = 0;
static int32_t gnUnlockFpsPrevPrecX = 0;
static int32_t gnUnlockFpsPrevPrecY = 0;
static int32_t gnUnlockFpsCurPrecX = 0;
static int32_t gnUnlockFpsCurPrecY = 0;

// The offsets, worked out once per present so every consumer in a frame agrees.
static uint32_t gdwUnlockFpsOffsetFrame = 0;
static int32_t gnUnlockFpsOffsetX = 0;
static int32_t gnUnlockFpsOffsetY = 0;
static uint32_t gdwUnlockFpsOriginFrame = 0;
static int32_t gnUnlockFpsOriginOffX = 0;
static int32_t gnUnlockFpsOriginOffY = 0;

// Every other unit that moves (monsters, missiles, other players) keeps its own last two tick positions
// in a small table. A unit is entered the first time it is asked about after a tick, so units that are
// off screen cost nothing. The local player uses the pair above, so it stays matched with the camera.
struct D2UnlockFpsUnitStrc {
    D2UnitStrc* pUnit;
    uint32_t dwUnitGUID;
    uint32_t dwSeq;           // gdwUnlockFpsTickSeq when cur was taken
    int32_t nPrevX;
    int32_t nPrevY;
    int32_t nCurX;
    int32_t nCurY;
    int32_t nPrevPrecX;
    int32_t nPrevPrecY;
    int32_t nCurPrecX;
    int32_t nCurPrecY;
    uint32_t dwFrame;         // gdwUnlockFpsFrameId the offsets below were worked out for
    int32_t nOffsetX;
    int32_t nOffsetY;
    int32_t nOffsetPrecX;
    int32_t nOffsetPrecY;
};

static const int32_t UNLOCKFPS_UNIT_SLOTS = 1024;  // a power of two
static const int32_t UNLOCKFPS_UNIT_PROBES = 8;
static D2UnlockFpsUnitStrc gaUnlockFpsUnits[UNLOCKFPS_UNIT_SLOTS] = {};
static uint32_t gdwUnlockFpsTickSeq = 1;
static uint32_t gdwUnlockFpsSinceFrame = 0;
static int32_t gnUnlockFpsSinceMs = 0;

// Counters for the log line.
static uint32_t gdwUnlockFpsStatsWindowTick = 0;
static uint32_t gdwUnlockFpsPresentCount = 0;
static uint32_t gdwUnlockFpsTickCount = 0;
// Milliseconds on a clock that is accurate to the millisecond (GetTickCount can be 15.6 ms steps).
static uint32_t UNLOCKFPS_NowMs() {
#if defined(_WIN32)
    LARGE_INTEGER liFreq;
    LARGE_INTEGER liNow;
    QueryPerformanceFrequency(&liFreq);
    QueryPerformanceCounter(&liNow);
    return (uint32_t)((uint64_t)liNow.QuadPart * 1000u / (uint64_t)liFreq.QuadPart);
#else
    return GetTickCount();
#endif
}

BOOL __fastcall IsActive() {
    const D2IniConfigStrc* pIni = ClientModeInGame::D2IniData_client;
    return pIni && pIni->bUNLOCKFPS;
}

BOOL __fastcall IsInterpActive() {
    const D2IniConfigStrc* pIni = ClientModeInGame::D2IniData_client;
    return pIni && pIni->bUNLOCKFPS && pIni->bFRAMEINTERP;
}

// Every 5 seconds, writes how many presents and client ticks there were: about 60 and 25 a second
// shows the simulation really stayed at 25 Hz.
static void UNLOCKFPS_StatsIfDue(uint32_t dwNow) {
    if (!gdwUnlockFpsStatsWindowTick) {
      gdwUnlockFpsStatsWindowTick = dwNow;
      return;
    }

    const uint32_t dwElapsed = dwNow - gdwUnlockFpsStatsWindowTick;
    if (dwElapsed < UNLOCKFPS_STATS_MS) {
      return;
    }

    Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"unlock-fps: presents %u in %u ms (~%u/s), client ticks %u (~%u/s) - sim stays 25 Hz",
      gdwUnlockFpsPresentCount, dwElapsed, gdwUnlockFpsPresentCount * 1000 / dwElapsed, gdwUnlockFpsTickCount, gdwUnlockFpsTickCount * 1000 / dwElapsed);
    gdwUnlockFpsStatsWindowTick = dwNow;
    gdwUnlockFpsPresentCount = 0;
    gdwUnlockFpsTickCount = 0;
}

static BOOL UNLOCKFPS_PresentDue() {
    const uint32_t dwNow = GetTickCount();
    gdwUnlockFpsLastPoll = dwNow;
    if (!IsActive()) {
      gbUnlockFpsAnchored = 0;
      return 0;
    }

    if (!gbUnlockFpsTimerRaised) {
      // Sleep and GetTickCount only have 15.6 ms steps by default, too coarse for a 16 ms grid.
      gbUnlockFpsTimerRaised = 1;
#if defined(_WIN32)
      timeBeginPeriod(1);
#endif
      Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"unlock-fps: [VIDEO] UNLOCKFPS=1 - present pacer 60 Hz, sim stays 25 Hz%s", IsInterpActive() ? " + sub-tick interpolation" : "");
    }

    if (!gbUnlockFpsAnchored) {
      gbUnlockFpsAnchored = 1;
      gdwUnlockFpsNextPresent = dwNow + UNLOCKFPS_PERIOD_MS;
      return 1;
    }

    const int32_t nLate = (int32_t)(dwNow - gdwUnlockFpsNextPresent);
    if (nLate < 0) {
      return 0;
    }

    if (nLate >= (int32_t)(UNLOCKFPS_PERIOD_MS * 4)) {
      gdwUnlockFpsNextPresent = dwNow + UNLOCKFPS_PERIOD_MS;
    } else {
      do {
        gdwUnlockFpsNextPresent += UNLOCKFPS_PERIOD_MS;
      } while ((int32_t)(dwNow - gdwUnlockFpsNextPresent) >= 0);
    }

    return 1;
}

BOOL __fastcall ShouldPresent() {
    if (!UNLOCKFPS_PresentDue()) {
      return 0;
    }

    // A new frame starts here, before the draw: the offsets are worked out at draw time, once. Starting
    // it after the draw instead let anything that asked on a pass without a draw (the mouse selection
    // does, every pass) fill the per-frame caches early with the time since the previous tick, which
    // the real draw then reused: units were drawn at the wrong place on many frames.
    gdwUnlockFpsFrameId++;
    if (!gdwUnlockFpsFrameId) {
      gdwUnlockFpsFrameId = 1;
    }

    return 1;
}

void __fastcall NotePresent() {
    gdwUnlockFpsPresentCount++;
    UNLOCKFPS_StatsIfDue(GetTickCount());
}

void __fastcall NoteClientTick() {
    if (!IsActive()) {
      return;
    }

    // A new tick: every unit's position, when next asked for, is the one of this tick.
    gdwUnlockFpsTickSeq++;
    {
      // The tick's time on the smoothed 40 ms beat: not before the previous one plus a tick, not more
      // than UNLOCKFPS_MAX_LATE_MS before the arrival, and never after it.
      const uint32_t dwArrival = UNLOCKFPS_NowMs();
      uint32_t dwTick = dwArrival;
      if (gdwUnlockFpsLastClientTick) {
        const int32_t nPredictedToArrival = (int32_t)(dwArrival - (gdwUnlockFpsLastClientTick + UNLOCKFPS_SIM_TICK_MS));
        if (nPredictedToArrival < 0) {
          dwTick = dwArrival;
        } else if (nPredictedToArrival > UNLOCKFPS_MAX_LATE_MS) {
          dwTick = dwArrival - UNLOCKFPS_MAX_LATE_MS;
        } else {
          dwTick = gdwUnlockFpsLastClientTick + UNLOCKFPS_SIM_TICK_MS;
        }
      }

      gdwUnlockFpsLastClientTick = dwTick ? dwTick : 1;
    }
    D2UnitStrc* pPlayer = UNIT::Player::GetPlayerUnit_UI();
    if (!pPlayer) {
      gbUnlockFpsHaveSnap = 0;
      return;
    }

    const int32_t nX = D2Common::Units::GetScreenX(pPlayer);
    const int32_t nY = D2Common::Units::GetScreenY(pPlayer);
    const int32_t nPrecX = D2Common::Units::GetPrecisionX(pPlayer);
    const int32_t nPrecY = D2Common::Units::GetPrecisionY(pPlayer);
    const BOOL bSnap = !gbUnlockFpsHaveSnap
      || abs(nX - gnUnlockFpsCurX) > UNLOCKFPS_SNAP_PX
      || abs(nY - gnUnlockFpsCurY) > UNLOCKFPS_SNAP_PX;
    if (bSnap) {
      // First sample, or a teleport, level change or resurrection: nothing to glide from.
      gnUnlockFpsPrevX = nX;
      gnUnlockFpsPrevY = nY;
      gnUnlockFpsPrevPrecX = nPrecX;
      gnUnlockFpsPrevPrecY = nPrecY;
    } else {
      gnUnlockFpsPrevX = gnUnlockFpsCurX;
      gnUnlockFpsPrevY = gnUnlockFpsCurY;
      gnUnlockFpsPrevPrecX = gnUnlockFpsCurPrecX;
      gnUnlockFpsPrevPrecY = gnUnlockFpsCurPrecY;
    }

    gnUnlockFpsCurX = nX;
    gnUnlockFpsCurY = nY;
    gnUnlockFpsCurPrecX = nPrecX;
    gnUnlockFpsCurPrecY = nPrecY;
    gbUnlockFpsHaveSnap = 1;
    gdwUnlockFpsTickCount++;
    UNLOCKFPS_StatsIfDue(GetTickCount());
}

int32_t __fastcall GetIdleSleepMs() {
    if (!IsActive() || !gbUnlockFpsAnchored) {
      return 0;
    }

    // Nothing has asked to draw for a while (menu, loading, pause): leave the pump's own sleep.
    const uint32_t dwNow = GetTickCount();
    if (dwNow - gdwUnlockFpsLastPoll > 100) {
      return 0;
    }

    int32_t nSleep = (int32_t)(gdwUnlockFpsNextPresent - dwNow) - 1;
    if (nSleep < 1) {
      nSleep = 1;
    }
    if (nSleep > (int32_t)UNLOCKFPS_PERIOD_MS) {
      nSleep = (int32_t)UNLOCKFPS_PERIOD_MS;
    }

    return nSleep;
}

// How far through the current 40 ms tick the draw is: 0 right at a client tick, 40 when the next is
// due, and up to UNLOCKFPS_MAX_SINCE_MS when it is late (the glide carries on at the same speed, then
// holds, so a stalled simulation does not run away).
// Read once per present, so every offset worked out for a frame uses the same clock.
static int32_t UNLOCKFPS_MsSinceTick() {
    if (gdwUnlockFpsSinceFrame != gdwUnlockFpsFrameId) {
      int32_t dwSince = (int32_t)(UNLOCKFPS_NowMs() - gdwUnlockFpsLastClientTick);
      if (dwSince < 0) {
        dwSince = 0;
      }
      if (dwSince > UNLOCKFPS_MAX_SINCE_MS) {
        dwSince = UNLOCKFPS_MAX_SINCE_MS;
      }

      gnUnlockFpsSinceMs = (int32_t)dwSince;
      gdwUnlockFpsSinceFrame = gdwUnlockFpsFrameId;
    }

    return gnUnlockFpsSinceMs;
}

BOOL __fastcall GetPlayerRenderOffset(int32_t * pnX, int32_t * pnY) {
    if (pnX) {
      *pnX = 0;
    }
    if (pnY) {
      *pnY = 0;
    }
    if (!pnX || !pnY || !IsInterpActive() || !gbUnlockFpsHaveSnap || !gdwUnlockFpsLastClientTick) {
      return 0;
    }

    if (gdwUnlockFpsOffsetFrame != gdwUnlockFpsFrameId) {
      // The player is drawn at the position of the last tick; this moves it back toward the one before,
      // by everything at the tick and by nothing just before the next one (a glide that is continuous
      // from one tick to the next).
      const int32_t nSince = UNLOCKFPS_MsSinceTick();
      gnUnlockFpsOffsetX = (gnUnlockFpsCurX - gnUnlockFpsPrevX) * (nSince - (int32_t)UNLOCKFPS_SIM_TICK_MS) / (int32_t)UNLOCKFPS_SIM_TICK_MS;
      gnUnlockFpsOffsetY = (gnUnlockFpsCurY - gnUnlockFpsPrevY) * (nSince - (int32_t)UNLOCKFPS_SIM_TICK_MS) / (int32_t)UNLOCKFPS_SIM_TICK_MS;
      gdwUnlockFpsOffsetFrame = gdwUnlockFpsFrameId;
    }

    *pnX = gnUnlockFpsOffsetX;
    *pnY = gnUnlockFpsOffsetY;
    return 1;
}

BOOL __fastcall GetPlayerRenderOffsetOrigin(int32_t * pnX, int32_t * pnY) {
    if (pnX) {
      *pnX = 0;
    }
    if (pnY) {
      *pnY = 0;
    }
    if (!pnX || !pnY || !IsInterpActive() || !gbUnlockFpsHaveSnap || !gdwUnlockFpsLastClientTick) {
      return 0;
    }

    if (gdwUnlockFpsOriginFrame != gdwUnlockFpsFrameId) {
      // 16.16 positions times 40 would overflow 32 bits.
      const int64_t nSince = UNLOCKFPS_MsSinceTick();
      const int64_t nTick = UNLOCKFPS_SIM_TICK_MS;
      gnUnlockFpsOriginOffX = (int32_t)((int64_t)(gnUnlockFpsCurPrecX - gnUnlockFpsPrevPrecX) * (nSince - nTick) / nTick);
      gnUnlockFpsOriginOffY = (int32_t)((int64_t)(gnUnlockFpsCurPrecY - gnUnlockFpsPrevPrecY) * (nSince - nTick) / nTick);
      gdwUnlockFpsOriginFrame = gdwUnlockFpsFrameId;
    }

    *pnX = gnUnlockFpsOriginOffX;
    *pnY = gnUnlockFpsOriginOffY;
    return 1;
}

// The table entry for pUnit with its offsets worked out for this present, or null when the unit is not
// one that is interpolated.
static D2UnlockFpsUnitStrc* UNLOCKFPS_GetUnitEntry(D2UnitStrc* pUnit) {
    if (!pUnit || !IsInterpActive() || !gdwUnlockFpsLastClientTick) {
      return nullptr;
    }

    // Players, monsters and missiles move on a dynamic path; objects, items and warps do not move.
    const eD2UnitType eType = pUnit->eUnitType;
    if (eType != eD2UnitType::UNIT_PLAYER && eType != eD2UnitType::UNIT_MONSTER && eType != eD2UnitType::UNIT_MISSILE) {
      return nullptr;
    }

    // Find the unit's slot, or the first free or out of date one on its probe run.
    const uint32_t dwHash = (uint32_t)(((uintptr_t)pUnit >> 4) * 2654435761u);
    D2UnlockFpsUnitStrc* pEntry = nullptr;
    for (int32_t i = 0; i < UNLOCKFPS_UNIT_PROBES; i++) {
      D2UnlockFpsUnitStrc* pSlot = &gaUnlockFpsUnits[(dwHash + i) & (UNLOCKFPS_UNIT_SLOTS - 1)];
      if (pSlot->pUnit == pUnit) {
        pEntry = pSlot;
        break;
      }

      if (!pEntry && (!pSlot->pUnit || gdwUnlockFpsTickSeq - pSlot->dwSeq > 2)) {
        pEntry = pSlot;
      }
    }
    if (!pEntry) {
      pEntry = &gaUnlockFpsUnits[dwHash & (UNLOCKFPS_UNIT_SLOTS - 1)];
    }

    if (pEntry->pUnit != pUnit || pEntry->dwUnitGUID != pUnit->nUnitGUID || pEntry->dwSeq != gdwUnlockFpsTickSeq) {
      const int32_t nX = D2Common::Units::GetScreenX(pUnit);
      const int32_t nY = D2Common::Units::GetScreenY(pUnit);
      const int32_t nPrecX = D2Common::Units::GetPrecisionX(pUnit);
      const int32_t nPrecY = D2Common::Units::GetPrecisionY(pUnit);
      // Glide only from the position of the tick before: a unit that was not asked about then (it was off
      // screen, or is new, or the slot was another unit) or one that jumped starts from where it is.
      const BOOL bSameUnit = pEntry->pUnit == pUnit && pEntry->dwUnitGUID == pUnit->nUnitGUID
        && gdwUnlockFpsTickSeq - pEntry->dwSeq == 1
        && abs(nX - pEntry->nCurX) <= UNLOCKFPS_SNAP_PX && abs(nY - pEntry->nCurY) <= UNLOCKFPS_SNAP_PX;
      if (bSameUnit) {
        pEntry->nPrevX = pEntry->nCurX;
        pEntry->nPrevY = pEntry->nCurY;
        pEntry->nPrevPrecX = pEntry->nCurPrecX;
        pEntry->nPrevPrecY = pEntry->nCurPrecY;
      } else {
        pEntry->nPrevX = nX;
        pEntry->nPrevY = nY;
        pEntry->nPrevPrecX = nPrecX;
        pEntry->nPrevPrecY = nPrecY;
      }

      pEntry->pUnit = pUnit;
      pEntry->dwUnitGUID = pUnit->nUnitGUID;
      pEntry->nCurX = nX;
      pEntry->nCurY = nY;
      pEntry->nCurPrecX = nPrecX;
      pEntry->nCurPrecY = nPrecY;
      pEntry->dwSeq = gdwUnlockFpsTickSeq;
      pEntry->dwFrame = 0;
    }

    if (pEntry->dwFrame != gdwUnlockFpsFrameId) {
      const int64_t nSince = UNLOCKFPS_MsSinceTick();
      const int64_t nTick = UNLOCKFPS_SIM_TICK_MS;
      pEntry->nOffsetX = (int32_t)((int64_t)(pEntry->nCurX - pEntry->nPrevX) * (nSince - nTick) / nTick);
      pEntry->nOffsetY = (int32_t)((int64_t)(pEntry->nCurY - pEntry->nPrevY) * (nSince - nTick) / nTick);
      pEntry->nOffsetPrecX = (int32_t)((int64_t)(pEntry->nCurPrecX - pEntry->nPrevPrecX) * (nSince - nTick) / nTick);
      pEntry->nOffsetPrecY = (int32_t)((int64_t)(pEntry->nCurPrecY - pEntry->nPrevPrecY) * (nSince - nTick) / nTick);
      pEntry->dwFrame = gdwUnlockFpsFrameId;
    }

    return pEntry;
}

void __fastcall AddUnitRenderOffset(D2UnitStrc * pUnit, int32_t * pnX, int32_t * pnY) {
    int32_t nOffsetX;
    int32_t nOffsetY;
    if (pUnit && pUnit == UNIT::Player::GetPlayerUnit_UI()) {
      if (GetPlayerRenderOffset(&nOffsetX, &nOffsetY)) {
        *pnX += nOffsetX;
        *pnY += nOffsetY;
      }
      return;
    }

    const D2UnlockFpsUnitStrc* pEntry = UNLOCKFPS_GetUnitEntry(pUnit);
    if (pEntry) {
      *pnX += pEntry->nOffsetX;
      *pnY += pEntry->nOffsetY;
    }
}

void __fastcall AddUnitRenderOffsetOrigin(D2UnitStrc * pUnit, int32_t * pnPrecisionX, int32_t * pnPrecisionY) {
    int32_t nOffsetX;
    int32_t nOffsetY;
    if (pUnit && pUnit == UNIT::Player::GetPlayerUnit_UI()) {
      if (GetPlayerRenderOffsetOrigin(&nOffsetX, &nOffsetY)) {
        *pnPrecisionX += nOffsetX;
        *pnPrecisionY += nOffsetY;
      }
      return;
    }

    const D2UnlockFpsUnitStrc* pEntry = UNLOCKFPS_GetUnitEntry(pUnit);
    if (pEntry) {
      *pnPrecisionX += pEntry->nOffsetPrecX;
      *pnPrecisionY += pEntry->nOffsetPrecY;
    }
}

} // namespace D2Client::GAME::UnlockFps
