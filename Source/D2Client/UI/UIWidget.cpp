#include "Source/D2Client/UI/UIWidget.h"
#include "Source/D2Client/UI/Dialog.h"
#include "Source/D2Client/D2Client.globals.h"
#include "Source/D2Headers/d2_platform.h"
#include "Source/D2Client/UI/UIWidgetClasses.h"

namespace D2Client::UI {

::UIWidget * __thiscall Constructor(::UIWidget * pThis) {
    pThis->pVtable = (UIWidgetVtable*)(void*)UI::vftable;
    return pThis;
}

} // namespace D2Client::UI

// 1.14d mac: 000c034c D2Client::UI::UIWidget::Destructor
UIWidgetBase::~UIWidgetBase() {
    pVtable = (UIWidgetVtable*)(void*)D2Client::UI::vftable;
}