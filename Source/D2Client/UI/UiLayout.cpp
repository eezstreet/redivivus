#include "Source/D2Client/UI/UiLayout.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Client/Engine/Cursor.h"
#include "Source/D2Client/UI/Dialog.h"
#include "Source/D2Client/UI/EscMenu.h"
#include "Source/D2Client/UI/ui.h"
#include "Source/D2Client/UI/Path.h"
#include "Source/D2Client/UI/EscMenu.h"
#include "Source/Fog/Fog.h"
#include <stdlib.h>
#include "Source/D2Headers/d2_platform.h"

// Storm's handler-call hook (Storm/Source/SEVT.h), declared here: Storm's headers are not this module's to include.
namespace Storm::Source::SEVT {
typedef void (__stdcall *pfnCallHandler)(void* pData);
typedef void (__stdcall *pfnSEvtCallHook)(pfnCallHandler pfnHandler, void* pData);
void SEvtSetCallHook(pfnSEvtCallHook pfnHook);
}  // namespace Storm::Source::SEVT

namespace D2Client::UI::Layout {

namespace {

Region gnRegion = REGION_NONE;
bool gbInRegion = false;

// Handler -> the region its panel is drawn in. Fixed size: a panel table has a handful, all panels about thirty.
constexpr int kMaxBound = 96;
struct Bound {
    void* pfnHandler;
    Region eRegion;
    bool bAmbiguous;
};
Bound gaBound[kMaxBound];
int gnBound = 0;
bool gbHookSet = false;

const Bound* FindBound(void* pfnHandler) {
    for (int i = 0; i < gnBound; i++) {
        if (gaBound[i].pfnHandler == pfnHandler) {
            return &gaBound[i];
        }
    }
    return nullptr;
}

// D2_MOUSE_TRACE=1 in the environment logs every mouse-button message and what its handlers did with it.
bool TraceOn() {
    static int nState = -1;
    if (nState < 0) {
        const char* pEnv = getenv("D2_MOUSE_TRACE");
        nState = (pEnv && *pEnv == '1') ? 1 : 0;
    }
    return nState == 1;
}

void __stdcall CallHandler(Storm::Source::SEVT::pfnCallHandler pfnHandler, void* pData) {
    const Bound* pBound = FindBound((void*)pfnHandler);
    const ::D2UIMouseMsgStrc* pMsg = (const ::D2UIMouseMsgStrc*)pData;
    const bool bTrace = TraceOn() && pMsg && (pMsg->uMsg == 0x201 || pMsg->uMsg == 0x202);
    if (bTrace) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"mouse %s handler=%p bound=%d region=%d raw=(%d,%d) border=%d before handled=%d",
            pMsg->uMsg == 0x201 ? "down" : "up", (void*)pfnHandler, pBound && !pBound->bAmbiguous, pBound ? (int)pBound->eRegion : -1,
            (int)pMsg->uLParam.sMousePos.nMouseX, (int)pMsg->uLParam.sMousePos.nMouseY, (int)Path::DRAW_GetRealTypeOfBorder(), (int)pMsg->bHandled);
    }
    if (!pBound || pBound->bAmbiguous) {
        pfnHandler(pData);
        if (bTrace) {
            Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"  -> handled=%d", (int)pMsg->bHandled);
        }
        return;
    }

    // Nested calls restore what the outer one had.
    const bool bWasIn = gbInRegion;
    const Region eWas = gnRegion;
    Region eBound = pBound->eRegion;
    if (eBound == REGION_SIDES) {
        // A mouse message carries its own position, which the cursor's may not have caught up with yet.
        const bool bMouseMsg = pMsg && pMsg->uMsg >= 0x200 && pMsg->uMsg <= 0x20a;
        const int nPointerX = bMouseMsg ? (int)pMsg->uLParam.sMousePos.nMouseX : Cursor::GetMouseX();
        eBound = nPointerX < LeftPanelRight() ? REGION_LEFT : (nPointerX >= RightPanelLeft() ? REGION_RIGHT : REGION_OFF);
    }
    SetRegion(eBound);
    pfnHandler(pData);
    if (bTrace) {
        Fog::Src::LogManager::LOGFILE_WriteStringToFile((char*)"  -> handled=%d", (int)pMsg->bHandled);
    }
    if (bWasIn) {
        SetRegion(eWas);
    } else {
        ClearRegion();
    }
}


// A window in the middle of the screen that takes the mouse while it is open.
bool CenteredWindowOpen() {
    return Draw::GFX_bShowUIFlag.EscMenu || Draw::GFX_bShowUIFlag.ConfigControls || Draw::GFX_bShowUIFlag.TradePrompt || (Draw::GFX_bShowUIFlag.NpcMenu && !Draw::GFX_bShowUIFlag.NpcShop) || Draw::GFX_bShowUIFlag.HelpMenu || Dialog::IsDialogOpen() || ui::GetUIFlag(eD2UIvars::UI_MSGLOG);
}

Region RegionAtPointer(int nX, int nY) {
    if (CenteredWindowOpen()) {
        return REGION_CENTER;
    }

    // The bottom bar, with the buttons that sit above it (new stat and skill points), between the side panels.
    const int nSide = ui::ScreenSizeX / 2 - SideMargin();
    if (nY >= WorldH() - 0x31 && nX >= BarLeft() && nX < BarRight()) {
        return REGION_BAR;
    }
    if (nY >= WorldH() - 0x90 && nX >= nSide && nX < WorldW() - nSide) {
        return REGION_BAR;
    }
    // With only one side's panel open it is that panel's, wherever the pointer is: a click outside it must not be
    // read against its buttons as if it were over them.
    switch (Path::DRAW_GetRealTypeOfBorder()) {
      case 1: return REGION_RIGHT;
      case 2: return REGION_LEFT;
      default: break;
    }
    return nX < WorldW() / 2 ? REGION_LEFT : REGION_RIGHT;
}

void PointerOrigin(int nX, int nY, int* pnX, int* pnY) {
    if (IsStock()) {
        *pnX = 0;
        *pnY = 0;
        return;
    }
    if (gbInRegion) {
        OriginOf(gnRegion, pnX, pnY);
        return;
    }
    const Region eRegion = RegionAtPointer(nX, nY);
    OriginOf(eRegion, pnX, pnY);
    // Beyond the edge of its panel the pointer is over the world: put it outside the canvas, so that no button or
    // inventory cell of the panel answers to it.
    if ((eRegion == REGION_LEFT && nX >= LeftPanelRight()) || (eRegion == REGION_RIGHT && nX < RightPanelLeft())) {
        *pnX = 100000;
    }
}

}  // namespace

void SetRegion(Region eRegion) {
    gnRegion = eRegion;
    gbInRegion = true;
    int nX = 0;
    int nY = 0;
    OriginOf(eRegion, &nX, &nY);
    D2gfx::D2GFX::D2GFX_SetUiOrigin(nX, nY);
}

void BindHandlers(const ::D2UIFlagInitStrc* pTable, int nCount, Region eRegion) {
    if (!gbHookSet) {
        gbHookSet = true;
        Storm::Source::SEVT::SEvtSetCallHook(&CallHandler);
    }
    for (int i = 0; i < nCount; i++) {
        void* pfn = (void*)pTable[i].pfHandler;
        if (!pfn) {
            continue;
        }
        Bound* pBound = (Bound*)FindBound(pfn);
        if (pBound) {
            if (pBound->eRegion != eRegion) {
                if (pBound->eRegion == REGION_SIDES || eRegion == REGION_SIDES) {
                    pBound->eRegion = REGION_SIDES;
                } else {
                    pBound->bAmbiguous = true;
                }
            }
        } else if (gnBound < kMaxBound) {
            gaBound[gnBound++] = { pfn, eRegion, false };
        }
    }
}

Region PointerRegion() {
    if (CenteredWindowOpen()) {
        return REGION_CENTER;
    }
    // A panel's own: the bottom bar is not (its coordinates would land on the panel's buttons), and neither is the
    // world between two panels.
    const int nX = Cursor::GetMouseX();
    return nX < LeftPanelRight() ? REGION_LEFT : (nX >= RightPanelLeft() ? REGION_RIGHT : REGION_OFF);
}

void ClearRegion() {
    gnRegion = REGION_NONE;
    gbInRegion = false;
    D2gfx::D2GFX::D2GFX_SetUiOrigin(0, 0);
}

int UiMouseX() {
    const int nX = Cursor::GetMouseX();
    int nOriginX = 0;
    int nOriginY = 0;
    PointerOrigin(nX, Cursor::GetMouseY(), &nOriginX, &nOriginY);
    return nX - nOriginX;
}

int UiMouseY() {
    const int nY = Cursor::GetMouseY();
    int nOriginX = 0;
    int nOriginY = 0;
    PointerOrigin(Cursor::GetMouseX(), nY, &nOriginX, &nOriginY);
    return nY - nOriginY;
}

int MsgX(const ::D2UIMouseMsgStrc* pMsg) {
    const int nX = (int)pMsg->uLParam.sMousePos.nMouseX;
    int nOriginX = 0;
    int nOriginY = 0;
    PointerOrigin(nX, (int)pMsg->uLParam.sMousePos.nMouseY, &nOriginX, &nOriginY);
    return nX - nOriginX;
}

int MsgY(const ::D2UIMouseMsgStrc* pMsg) {
    const int nY = (int)pMsg->uLParam.sMousePos.nMouseY;
    int nOriginX = 0;
    int nOriginY = 0;
    PointerOrigin((int)pMsg->uLParam.sMousePos.nMouseX, nY, &nOriginX, &nOriginY);
    return nY - nOriginY;
}

}  // namespace D2Client::UI::Layout
