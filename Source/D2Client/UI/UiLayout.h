// Redivivus: the in-game screen can be larger than 800x600 (docs/config.md, -res).
//
// The UI is laid out for a canvas of ScreenSizeX x ScreenSizeY (640x480 or 800x600, the art and the inventory.txt
// and belts.txt rows are made for those), so it keeps those values. The world is the whole screen, whose size is
// WorldW() x WorldH(). The part of the screen beyond the canvas is ExtraX() x ExtraY(), zero at the stock sizes,
// where everything here gives the original value.
//
// A panel is drawn in canvas coordinates between D2GFX_SetUiOrigin calls (see Region) that put it on the screen:
//   left panels      at the left edge, the bottom of the canvas on the bottom of the screen
//   right panels     at the right edge, likewise
//   the bottom bar   in the middle of the bottom edge
//   centred windows  in the middle of the screen
#pragma once

#include "Source/D2gfx/D2gfx.public.h"

struct D2UIMouseMsgStrc;
struct D2UIFlagInitStrc;

namespace D2Client::UI::ui { extern int ScreenSizeX; }
namespace D2Client::UI::Inv { extern int ScreenSizeY; }

namespace D2Client::UI::Layout {

inline int WorldW() { return D2gfx::D2GFX::D2GFX_GetWorldWidth(); }
inline int WorldH() { return D2gfx::D2GFX::D2GFX_GetWorldHeight(); }

inline int ExtraX() { const int n = WorldW() - ui::ScreenSizeX; return n > 0 ? n : 0; }
inline int ExtraY() { const int n = WorldH() - Inv::ScreenSizeY; return n > 0 ? n : 0; }
inline bool IsStock() { return !ExtraX() && !ExtraY(); }

// The bottom of the world: the screen's, but for the bottom bar's height (nBarHeight, 0x2f for most of the code)
// at the stock sizes; on a larger screen the world is drawn behind the bar and its sides, to the screen's bottom.
inline int WorldBottom(int nBarHeight) { return IsStock() ? WorldH() - nBarHeight : WorldH(); }

// The width of a side panel in screen x, and how far the world moves when one is open (half of it: the player stays
// in the middle of what the panel leaves). At the stock sizes the panels are 80 pixels in from the canvas' edges and
// the width is the canvas' half; on a larger screen they are flush with the screen's edges, so it is the 640 layout's.
inline int PanelWidth();
inline int PanelShift() { return PanelWidth() / 2; }
inline int LeftPanelRight() { return PanelWidth(); }
inline int RightPanelLeft() { return WorldW() - PanelWidth(); }

// The bottom bar of the canvas, in screen x.
inline int BarLeft() { return ExtraX() / 2; }
inline int BarRight() { return ExtraX() / 2 + ui::ScreenSizeX; }

// The side panels are the 640x480 layout in the middle of the 800x600 canvas, so they are 80 pixels in from its edges;
// on a larger screen they go to the edges of the screen.
inline int SideMargin() { return ExtraX() > 0 ? (ui::ScreenSizeX - 640) / 2 : 0; }

inline int PanelWidth() { return ui::ScreenSizeX / 2 - SideMargin(); }

// On a screen wider than the canvas the panels are flush with its edges and the bar keeps the middle, so none of the
// shuffling the stock layout does for them (the world's clip, the mini panel's shift, no world with both open) applies.
inline bool WideWorld() { return ExtraX() > 0; }

// The panels are anchored to the bottom: on a taller screen the world shows above them.
inline int PanelTop() { return ExtraY(); }

// How far the world's culling must reach past the screen on each side so the shifted world has no gap at the edge.
inline int WorldShiftMargin() { return WideWorld() ? PanelShift() : 0; }

// The pointer is over an open panel. nBorderType is the real one (Path::DRAW_GetRealTypeOfBorder): 1 right, 2 left,
// 3 both. With both open on a wide screen the world is still in the middle.
inline bool PanelBlocksPointer(int nBorderType, int nX, int nY) {
    if (WideWorld() && nY < PanelTop()) {
        return false;
    }
    switch (nBorderType) {
      case 1: return nX >= RightPanelLeft();
      case 2: return nX < LeftPanelRight();
      case 3: return !WideWorld() || nX < LeftPanelRight() || nX >= RightPanelLeft();
      default: return false;
    }
}

enum Region {
    REGION_NONE,    // no origin: the screen's own coordinates (the world, and what is laid out for the screen)
    REGION_LEFT,
    REGION_RIGHT,
    REGION_BAR,
    REGION_CENTER,
    REGION_SIDES,   // only for BindHandlers: the left panel's, the right panel's, or outside both, by where the pointer is
    REGION_OFF,     // the pointer is over the world between two panels: out of the canvas
};

inline void OriginOf(Region eRegion, int* pnX, int* pnY) {
    switch (eRegion) {
      case REGION_LEFT:
        *pnX = -SideMargin();
        *pnY = ExtraY();
        break;
      case REGION_RIGHT:
        *pnX = ExtraX() + SideMargin();
        *pnY = ExtraY();
        break;
      case REGION_BAR:
        *pnX = ExtraX() / 2;
        *pnY = ExtraY();
        break;
      case REGION_CENTER:
        *pnX = ExtraX() / 2;
        *pnY = ExtraY() / 2;
        break;
      case REGION_OFF:
        *pnX = 100000;
        *pnY = 0;
        break;
      default:
        *pnX = 0;
        *pnY = 0;
        break;
    }
}

// Draws in a region until ClearRegion: the draw functions put the panel on the screen and the mouse functions
// below give the canvas position of the pointer in the same region. Outside a region (the world, everything laid
// out for the screen) both are the screen's.
void SetRegion(Region eRegion);

// Binds the handlers of a panel's table to the region its panel is drawn in, so they read the mouse in that region's
// canvas coordinates whichever way the pointer is (a click beside the panel must not be read as one on its buttons).
// A handler bound to two regions (shared by panels on both sides) is left to the pointer's.
void BindHandlers(const ::D2UIFlagInitStrc* pTable, int nCount, Region eRegion);
void ClearRegion();

// The region the pointer is in, as a message handler without a bound region reads it (UiMouseX / MsgX).
Region PointerRegion();

// The mouse in canvas coordinates, for the UI code. Inside a region (drawing) it is that region's; in a message
// handler there is none, so the region is the one under the pointer: the bar at the bottom, a window in the middle
// while a centred one (Esc menu, NPC menu, dialogs) is open, else the left or right panel by the pointer's side.
// At the stock sizes this is the screen's position.
int UiMouseX();
int UiMouseY();
int MsgX(const ::D2UIMouseMsgStrc* pMsg);
int MsgY(const ::D2UIMouseMsgStrc* pMsg);

// Draws a panel in a region: the origin is back to none when the scope ends.
struct RegionScope {
    explicit RegionScope(Region eRegion) { SetRegion(eRegion); }
    void Set(Region eRegion) { SetRegion(eRegion); }
    ~RegionScope() { ClearRegion(); }
    RegionScope(const RegionScope&) = delete;
    RegionScope& operator=(const RegionScope&) = delete;
};

}  // namespace D2Client::UI::Layout
