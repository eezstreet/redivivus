#pragma once
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_SEES_D2Win)
#error "D2Win header included by a module that may not use D2Win (original DLL import graph; see module-gates.tsv)"
#endif
#if defined(D2_MODULE_LIBRARIES) && defined(D2_MODULE_STRICT) && !defined(D2_GATE_FROM_ROOT) && !defined(D2_MODULE_D2Win) && !defined(D2_LOADS_D2Win)
#error "internal D2Win header included from another module; include D2Win's public header (see module-gates.tsv)"
#endif

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdarg>
#include "Source/D2Headers/d2_platform.h"

// Forward declarations
struct D2TextLineStrc;
struct DC6;

struct D2FontTableHeaderStrc;
struct D2FontGlyphStrc;

// Data types
#include "Source/D2Win/D2Win.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2Win/D2Win.h"
#include "Source/D2Win/D2Win.h"
// =============================================================================
// Global data (co-located with struct definitions)
// =============================================================================

namespace D2Win::Src::D2WinFont {

extern D2TooltipTextStrc DisplayedTooltip;

} // namespace D2Win::Src::D2WinFont

namespace D2Win::Src::D2WinFont {

// Function declarations
// @sourcefile .\Src\D2WinFont.cpp
void __stdcall D2WINFONT_FreeFontCache();
int32_t __fastcall D2WINFONT_GetStringPixelWidthN(uint16_t * pwszString, int32_t nMaxChars);
int32_t __fastcall DRAW_text0(uint16_t * wszText);
uint32_t __stdcall D2WINFONT_GetCurrentFontHeight();
// Renders wide string with vertical crop region (startY, endY). Used for scrollable text boxes. Handles color codes, image glyphs (0xFFÿ prefix), newlines. Checks renderer mode and applies vertical clipping per glyph.
void __fastcall D2WINFONT_DrawVerticalCroppedText(uint16_t * wszText, int32_t nX, uint32_t nY, int32_t nUnused, int32_t nCropStartY, int32_t nCropHeight);
void __fastcall TEXT_TooltipSetAttributes(uint16_t * wszBuffer, int32_t nTooltipX, int32_t nTooltipY, int32_t nTooltipColor, int32_t nCenterFlag);
// Sets tooltip attributes (text, position, size, alignment) and custom field 0x810. Wrapper around TEXT_TooltipSetAttributes.
void __fastcall D2WINFONT_SetTooltipAttributesWithCustomField(uint16_t * wszText, int32_t nX, int32_t nY, int32_t nColor, int32_t nAlignment, int32_t nBarFill);
void __fastcall DRAW_text(uint16_t * wMessage, int32_t nX, int32_t nY, int32_t dwColor, BOOL bMultiLineCenter);
// Draws text with background rectangle. Calculates text dimensions, clamps to screen bounds, draws solid rect, then renders centered text. Used for tooltips and popups.
void __fastcall D2WINFONT_DrawTextWithBackgroundRect(uint16_t * wszText, uint32_t nX, int32_t nY, DWORD dwBackgroundColor, DRAWMODE eDrawMode, GLOBALPALLETE eGlobalPalette);
void __fastcall TEXT_CalcTextDimensions(uint16_t * szBuffer, int * nSizeX, int * nSizeY);
// Validates character code against font character set bitmask. Uses table at aFontNames[14+]. Returns 1 if character is valid in current font, 0 otherwise. 0xFF always returns 0 (reserved for color codes).
BOOL __fastcall D2WINFONT_IsFontCharacterValid(uint8_t nCharCode);
void __fastcall IMAGE_DrawDC6ImageOnScreen(struct DC6 * pDC6, int32_t nPosX, int32_t nPoxY, int32_t nAlignment, DRAWMODE eDrawMode, GLOBALPALLETE nGlobalPaletteShift);
// @sourcefile .\Src\D2WinFont.cpp
void __fastcall D2WINFONT_FreeWordWrapList(void * * ppNodeList);
// @sourcefile .\Src\D2WinFont.cpp
struct D2TextLineStrc * __fastcall D2WINFONT_WordWrapString(uint16_t * wszText, int * pnLineCount, int32_t nMaxWidth);
int32_t __fastcall SetAndReturnLastFont(int32_t nFontId);
void __stdcall Draw_UnitNameUnderCursor();
// Redivivus: SHIFTCOMPARE. Fills / draws (and empties) the second tooltip, which sits beside the first one.
void __fastcall TEXT_CompareTooltipSetAttributes(uint16_t * wszBuffer, int32_t nPrimaryX, int32_t nPrimaryY, int32_t nPrimaryCenterFlag, int32_t nColor);
void __stdcall DRAW_CompareTooltipUnderCursor();
// Module-private: no other module references these
#if !defined(D2_MODULE_LIBRARIES) || defined(D2_MODULE_D2Win)
struct D2FontGlyphStrc * __fastcall FONT_GetCharWidthCallback(uint16_t wCharCode);
struct D2FontGlyphStrc * __fastcall D2WINFONT_LookupGlyphEntry(uint16_t wCharCode);
int32_t __fastcall D2WINFONT_GetStringPixelWidth(uint16_t * pwszString, int32_t nSize);
// Right-to-left text renderer (for RTL languages). Draws glyphs from right edge backwards with horizontal bounds checking. Processes color codes, newlines. Returns pointer to last glyph data.
void __fastcall D2WINFONT_DrawTickerText(uint16_t * wszText, int32_t nXStart, int32_t nY, GLOBALPALLETE eGlobalPalette, uint32_t nScrollOffsetX, uint32_t nClipWidth);
// Draws text with optional background box. If bDrawBackground is non-zero, calculates text width and adds 8px padding. Forwards to DrawWideStringWithDrawMode.
void __fastcall D2WINFONT_DrawTextWithOptionalBackground(uint16_t * wszText, int32_t nX, int32_t nY, GLOBALPALLETE eGlobalPalette, int32_t bDrawBackground, DRAWMODE eDrawMode);
// Draws text with simple background rect (no padding). Clamps to screen bounds, draws solid rect exactly text width, renders text. Simpler variant of DrawTextWithBackgroundRect.
void __fastcall D2WINFONT_DrawTextWithSimpleBackground(uint16_t * wszText, int32_t nX, int32_t nY, DWORD dwBackgroundColor, DRAWMODE eDrawMode, GLOBALPALLETE eGlobalPalette);
// Draws text with background rect offset by -4px horizontally. Calculates text height, clamps to screen, draws inset rectangle, renders text. Used for UI tooltips with padding.
void __fastcall D2WINFONT_DrawTextWithOffsetBackground(uint16_t * wszText, int32_t nX, int32_t nY, int32_t nWidth, DWORD dwBackgroundColor, DRAWMODE eDrawMode, GLOBALPALLETE eGlobalPalette);
// @sourcefile .\Src\D2WinFont.cpp
struct D2TextLineStrc * __stdcall D2WINFONT_AllocWordWrapNode(uint16_t * pwszText, uint32_t nSize, int32_t bTrimLeadingSpace);
void __stdcall D2WINFONT_InitFontSystem();
void StaticInit_DisplayedTooltip();
void StaticInit_gwFontHeightDefault();
void StaticInit_gnFontTableCharWidthCache();
#endif // D2_MODULE_D2Win
// 10 internal functions (defined in .cpp)

} // namespace D2Win::Src::D2WinFont