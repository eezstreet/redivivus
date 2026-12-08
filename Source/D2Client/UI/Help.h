#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Client)
#error "D2Client header included by a module that may not use D2Client (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Client) && !defined(D2_LOADS_D2Client)
#error "internal D2Client header included from another module; include D2Client's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2UIMouseMsgStrc;
enum class eD2UIvars : uint32_t;
enum class eD2UIvarsSetType : uint32_t;

namespace D2Client::UI::Help {

// Function declarations
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Client)
int32_t __stdcall GetSeenHelpMenuValue();
void __stdcall LoadBorder();
void __stdcall DrawBorderClassic();
void __stdcall DrawBorderXpac();
void __stdcall DrawYellowBullet();
void __stdcall DrawWhiteBulletClassic();
void __stdcall DrawWhiteBulletXpac();
void __stdcall DrawSellBtn();
void __stdcall HELP_DrawDarkOverlay();
void __stdcall FreeHelpBorder();
void __stdcall INPUT_HelpCloseButtonDown(struct D2UIMouseMsgStrc * pMsg);
void __stdcall HELP_MiniPanelKeyNoOp(struct D2UIMouseMsgStrc * pMsg);
void __stdcall HELP_HideMiniPanel();
void __stdcall HELP_DrawHelpButtonTooltip();
void __stdcall HELP_DrawHelpButton();
void __stdcall INPUT_HelpScrollButtonDown(struct D2UIMouseMsgStrc * pMsg);
void __stdcall INPUT_HelpScrollButtonUp(struct D2UIMouseMsgStrc * pMsg);
void __stdcall DRAW_UI_HelpXpac();
void __stdcall DRAW_UI_HelpClassic();
void __stdcall DrawBackgroundHelpMenu();
void __stdcall INPUT_HelpCloseButtonUp(struct D2UIMouseMsgStrc * pMsg);
void __stdcall HELP_OnEscapeOrSpace(struct D2UIMouseMsgStrc * pMsg);
#endif // D2_MODULE_D2Client
// 2 internal functions (defined in .cpp)

} // namespace D2Client::UI::Help