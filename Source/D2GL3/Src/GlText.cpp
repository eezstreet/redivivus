// Debug text (the /fps overlay and other D2GFX_DrawString lines) for the OpenGL 3.3 renderer.
// The string is rasterised by GDI with the same 10 px Courier the GDI renderer uses, into a strip
// of a single-channel texture, and drawn as one coloured quad (selector class 6 in the shader).
#include "Source/D2GL3/Src/GlState.h"

#if D2_OS_WIN && D2_TARGET_CLIENT

#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

#include "Source/D2GL3/Src/RenderConfig.h"
#include "Source/D2gfx/D2gfx.public.h"

namespace gl = D2GL3::gl;

namespace D2GL3 {
namespace {

constexpr int kTexW = 1024;
constexpr int kStripH = 16;
constexpr int kStrips = 32;
constexpr int kGlyphTop = kStripH * kStrips;  // the glyph atlas sits under the debug strips
constexpr int kGlyphH = 1024;
constexpr int kTexH = kGlyphTop + kGlyphH;
constexpr int kCellPx = 96;                    // the scratch bitmap a glyph is drawn into
constexpr float kTextSel = 6.0f * 8192.0f;

GLuint gTexture = 0;
int gNextStrip = 0;
HDC gDC = nullptr;
HBITMAP gBitmap = nullptr;
HFONT gFont = nullptr;
uint32_t* gBits = nullptr;
uint8_t gMask[kTexW * kStripH];

struct GlyphInfo {
    bool bValid;
    int nX, nY, nW, nH;      // the cell in the atlas
    int nOffX, nOffY;        // from the pen position / the baseline to the cell's top-left
};

// The glyph cache: an open-addressing table keyed by (character, font, sub-pixel), cleared when it fills or
// when the atlas does.
struct GlyphSlot {
    uint64_t nKey;
    bool bUsed;
    GlyphInfo info;
};
constexpr int kGlyphSlots = 1 << 14;
GlyphSlot* gGlyphs = nullptr;
int gGlyphCount = 0;

void GlyphsClear() {
    if (gGlyphs) {
        memset(gGlyphs, 0, sizeof(GlyphSlot) * kGlyphSlots);
    }
    gGlyphCount = 0;
}

GlyphSlot* GlyphFind(uint64_t nKey) {
    uint32_t n = (uint32_t)((nKey * 0x9E3779B97F4A7C15ull) >> 50);
    while (gGlyphs[n].bUsed) {
        if (gGlyphs[n].nKey == nKey) {
            return &gGlyphs[n];
        }
        n = (n + 1) & (kGlyphSlots - 1);
    }
    return &gGlyphs[n];  // the empty slot where it would go
}
int gShelfX = 0, gShelfY = 0, gShelfH = 0;
HDC gGlyphDC = nullptr;
HBITMAP gGlyphBitmap = nullptr;
uint32_t* gGlyphBits = nullptr;
uint8_t gGlyphMask[kCellPx * kCellPx];

wchar_t gFace[64] = L"";
wchar_t gFaceTitle[64] = L"";
constexpr int kTitleCellH = 20;  // cells taller than this are titles and buttons, not body text

uint16_t Be16(const uint8_t* p) { return (uint16_t)((p[0] << 8) | p[1]); }
uint32_t Be32(const uint8_t* p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]; }

// True when GDI, asked for this face name, gives back that face (not a substitute such as Arial).
bool FaceResolves(const wchar_t* szName) {
    HDC hdc = CreateCompatibleDC(nullptr);
    LOGFONTW lf = {};
    lf.lfHeight = -14;
    lf.lfWeight = 400;
    lf.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(lf.lfFaceName, szName, 31);
    HFONT hFont = CreateFontIndirectW(&lf);
    HGDIOBJ hOld = SelectObject(hdc, hFont);
    wchar_t szGot[64] = {};
    GetTextFaceW(hdc, 63, szGot);
    SelectObject(hdc, hOld);
    DeleteObject(hFont);
    DeleteDC(hdc);
    return !_wcsicmp(szGot, szName);
}

// A name for the face in a TrueType/OpenType file image that GDI accepts. The name table holds several (family,
// full name, PostScript name) and which one GDI matches depends on the font, so each is tried.
bool FontFileFamily(const uint8_t* aData, size_t nDataSize, wchar_t* szOut, int nSize) {
    if (nDataSize < 12) {
        return false;
    }
    const int nTables = Be16(&aData[4]);
    for (int i = 0; i < nTables && 12 + (i + 1) * 16 <= (int)nDataSize; i++) {
        const uint8_t* pRec = &aData[12 + i * 16];
        if (memcmp(pRec, "name", 4)) {
            continue;
        }
        const uint32_t nOff = Be32(pRec + 8);
        if (nOff + 6 > nDataSize) {
            return false;
        }
        const uint8_t* pName = &aData[nOff];
        const int nCount = Be16(pName + 2);
        const uint32_t nStrings = nOff + Be16(pName + 4);
        static const int kIds[4] = { 1, 4, 16, 6 };
        for (int nWantId : kIds) {
            for (int n = 0; n < nCount; n++) {
                const uint8_t* pN = pName + 6 + n * 12;
                if ((uint32_t)(pN + 12 - aData) > nDataSize || Be16(pN + 6) != nWantId) {
                    continue;
                }
                const int nPlatform = Be16(pN), nLen = Be16(pN + 8);
                const uint32_t nStart = nStrings + Be16(pN + 10);
                if (nStart + nLen > nDataSize || (nPlatform != 3 && nPlatform != 1)) {
                    continue;
                }
                const int nChars = nPlatform == 3 ? nLen / 2 : nLen;
                if (nChars <= 0 || nChars >= nSize || nChars > 31) {
                    continue;
                }
                wchar_t szTry[64];
                for (int c = 0; c < nChars; c++) {
                    szTry[c] = nPlatform == 3 ? (wchar_t)Be16(&aData[nStart + c * 2]) : (wchar_t)aData[nStart + c];
                }
                szTry[nChars] = 0;
                if (FaceResolves(szTry)) {
                    wcscpy(szOut, szTry);
                    return true;
                }
            }
        }
    }
    return false;
}

constexpr int kMaxFontFiles = 2;
uint8_t* gFontData[kMaxFontFiles];
HANDLE gFontHandle[kMaxFontFiles];
int gFontCount = 0;
bool gBodyOk = false;
bool gTitleOk = false;

// Loads one face the way the game loads any file: szWant is a font file name (empty means szDefaultFile), looked up
// as data/global/fonts/<name> in the MPQs, or with -direct in the game folder's data folder first. A name with a
// backslash is a game path as it stands. The file is registered with GDI for this process only. False, with the
// reason logged, when it is not found or GDI cannot use it; the caller then leaves that text to the bitmap fonts.
bool LoadFace(const char* szWant, const char* szDefaultFile, wchar_t* szOut) {
    char szPath[260];
    const char* szName = szWant[0] ? szWant : szDefaultFile;
    if (strchr(szName, '\\') || strchr(szName, '/')) {
        snprintf(szPath, sizeof(szPath), "%s", szName);
    } else {
        snprintf(szPath, sizeof(szPath), "data\\global\\fonts\\%s%s", szName, strchr(szName, '.') ? "" : ".ttf");
    }
    int nSize = 0;
    uint8_t* aData = GlLoadGameFile(szPath, &nSize);
    if (!aData) {
        LogGl("OpenGL text: font %s not found; that text uses the bitmap font", szPath);
        return false;
    }
    wchar_t szFamily[64];
    DWORD nAdded = 0;
    HANDLE hFont = AddFontMemResourceEx(aData, (DWORD)nSize, nullptr, &nAdded);
    if (!hFont || !nAdded || !FontFileFamily(aData, (size_t)nSize, szFamily, 64) || gFontCount >= kMaxFontFiles) {
        if (hFont) RemoveFontMemResourceEx(hFont);
        GlFree(aData);
        LogGl("OpenGL text: cannot use font file %s; that text uses the bitmap font", szPath);
        return false;
    }
    gFontData[gFontCount] = aData;  // kept: the system may read the image again
    gFontHandle[gFontCount++] = hFont;
    wcscpy(szOut, szFamily);
    LogGl("OpenGL text: font loaded: %s", szPath);
    return true;
}

void FreeFonts() {
    for (int i = 0; i < gFontCount; i++) {
        RemoveFontMemResourceEx(gFontHandle[i]);
        GlFree(gFontData[i]);
    }
    gFontCount = 0;
    gBodyOk = gTitleOk = false;
}

// The game's body text (items, chat, descriptions) is Formal436 BT; its titles and buttons are Exocet.
void ChooseFont() {
    gBodyOk = LoadFace(D2GL3::GetSettings().szFont, "formal436.ttf", gFace);
    gTitleOk = LoadFace(D2GL3::GetSettings().szTitleFont, "exocet.ttf", gFaceTitle);
}

// ---- HD strings -------------------------------------------------------------------------------------------
// The game font ids and how each is drawn: the face, the em size in game pixels, the extra gap after each letter
// and how heavy the strokes are (both in ems / as a ratio), how strong the shadow is, and where the baseline
// sits against the line the game gave (ems; negative is up), with a shift along the line (ems).
struct FontLook {
    bool bTitle;
    float fEm, fWeight, fSpacing, fShadow, fShiftX, fBaseY;
};
const FontLook kLooks[14] = {
    { false, 10.80f, 1.081f,  0.102f, 0.400f,  0.050f, -0.280f },  //  0 stat numbers
    { true,  14.50f, 1.010f,  0.000f, 0.356f, -0.070f, -0.200f },  //  1 normal text
    { true,  24.58f, 1.100f,  0.000f, 0.384f, -0.030f, -0.273f },  //  2 small titles
    { true,  32.84f, 1.111f,  0.000f, 0.448f, -0.020f, -0.324f },  //  3 big titles
    { false, 10.20f, 1.108f,  0.096f, 0.799f,  0.243f, -0.588f },  //  4 skill level digits
    { false, 14.43f, 1.060f,  0.127f, 0.400f,  0.024f, -0.270f },  //  5 copyright
    { false,  8.62f, 1.075f,  0.117f, 0.622f,  0.000f, -0.298f },  //  6 small text
    { true,  20.53f, 1.079f, -0.032f, 0.400f, -0.020f,  0.000f },  //  7 popup titles
    { false, 12.40f, 1.066f,  0.096f, 0.400f,  0.030f, -0.262f },  //  8 NPC dialogue
    { true,  16.40f, 1.078f, -0.014f, 0.773f,  0.000f, -0.246f },  //  9 button labels
    { true,  12.00f, 1.114f,  0.000f, 0.836f,  0.000f, -0.144f },  // 10 smaller button labels
    { true,  12.20f, 1.060f,  0.000f, 0.400f,  0.000f, -0.280f },  // 11
    { false,  9.00f, 1.140f,  0.085f, 0.400f,  0.180f, -0.319f },  // 12
    { false, 11.15f, 1.092f,  0.117f, 0.400f,  0.024f, -0.172f },  // 13 messages, chat
};

// The game's text colours 0-12 (the ones the \xffc codes pick), as the palette shows them.
const uint32_t kColours[13] = {
    0xfefefe, 0xfe6950, 0x25fe00, 0x7b7bfe, 0xdfb679, 0x7b7b7b, 0x000000,
    0xd9cd8e, 0xffb200, 0xebeb75, 0x008c00, 0xb700ff, 0x00d200,
};

constexpr int kSS = 4;  // glyphs are drawn this many times larger and averaged down, for exact fractional sizes

// One of GDI's fonts at a given em height, made once per (face, size) and kept.
HFONT FontAt(bool bTitle, int nPxTimes, float fWeight) {
    LOGFONTW lf = {};
    lf.lfHeight = -nPxTimes;
    lf.lfWeight = 400;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = ANTIALIASED_QUALITY;
    wcsncpy(lf.lfFaceName, bTitle ? gFaceTitle : gFace, 31);
    (void)fWeight;
    return CreateFontIndirectW(&lf);
}

struct Adv {
    bool bHas;
    float fEm;  // advance in ems
};
constexpr int kAdvanceKeys = 1 << 17;  // (character << 1) | title, every UTF-16 unit
struct AdvSlot {
    bool bKnown;
    Adv adv;
};
AdvSlot* gAdvances = nullptr;

// Whether the face has the character, and its advance in ems.
Adv AdvanceOf(bool bTitle, wchar_t c) {
    const uint32_t nKey = ((uint32_t)c << 1) | (bTitle ? 1u : 0u);
    if (!gAdvances) {
        gAdvances = (AdvSlot*)GlAlloc(sizeof(AdvSlot) * kAdvanceKeys);
    }
    if (gAdvances[nKey].bKnown) {
        return gAdvances[nKey].adv;
    }
    Adv a = { false, 0.0f };
    HFONT hFont = FontAt(bTitle, 1000, 1.0f);
    HGDIOBJ hOld = SelectObject(gGlyphDC, hFont);
    WORD nIndex = 0;
    GetGlyphIndicesW(gGlyphDC, &c, 1, &nIndex, GGI_MARK_NONEXISTING_GLYPHS);
    int nW = 0;
    if (nIndex != 0xffff && GetCharWidth32W(gGlyphDC, c, c, &nW)) {
        a.bHas = true;
        a.fEm = (float)nW / 1000.0f;
    }
    SelectObject(gGlyphDC, hOld);
    DeleteObject(hFont);
    gAdvances[nKey].bKnown = true;
    gAdvances[nKey].adv = a;
    return a;
}

// Draws one glyph at a size and a sub-pixel offset, averaged down from kSS times larger, and puts the ink in
// the atlas. The pen is at the pad in x and the baseline at the pad in y of the small cell.
GlyphInfo MakeGlyph(State* p, wchar_t c, int nFont, int nSub) {
    GlyphInfo info = {};
    const FontLook& L = kLooks[nFont];
    const int nBig = (int)(L.fEm * D2GL3::GetSettings().nHdSize / 100.0f * kSS + 0.5f);
    HFONT hFont = FontAt(L.bTitle, nBig, L.fWeight);
    HGDIOBJ hOld = SelectObject(gGlyphDC, hFont);
    const int nPad = 16, nBigCell = kCellPx * kSS;
    const int nPadY = 56;  // rows above the baseline: the tall capitals of the big title font reach 25+ px
    memset(gGlyphBits, 0, sizeof(uint32_t) * nBigCell * nBigCell);
    SetTextColor(gGlyphDC, 0xffffff);
    SetBkMode(gGlyphDC, TRANSPARENT);
    SetTextAlign(gGlyphDC, TA_BASELINE | TA_LEFT);
    TextOutW(gGlyphDC, nPad * kSS + nSub, nPadY * kSS, &c, 1);
    GdiFlush();
    SelectObject(gGlyphDC, hOld);
    DeleteObject(hFont);

    // Average kSS x kSS blocks down to coverage, a little stronger where the font is heavy.
    const float fExp = 1.0f / L.fWeight;
    int nMinX = kCellPx, nMinY = kCellPx, nMaxX = -1, nMaxY = -1;
    for (int y = 0; y < kCellPx; y++) {
        for (int x = 0; x < kCellPx; x++) {
            int nSum = 0;
            for (int sy = 0; sy < kSS; sy++) {
                for (int sx = 0; sx < kSS; sx++) {
                    nSum += (gGlyphBits[(y * kSS + sy) * nBigCell + x * kSS + sx] >> 8) & 0xff;
                }
            }
            float f = (float)nSum / (255.0f * kSS * kSS);
            if (L.fWeight != 1.0f && f > 0.0f) f = powf(f, fExp);
            const uint8_t v = (uint8_t)(f * 255.0f + 0.5f);
            gGlyphMask[y * kCellPx + x] = v;
            if (v) {
                if (x < nMinX) nMinX = x;
                if (x > nMaxX) nMaxX = x;
                if (y < nMinY) nMinY = y;
                if (y > nMaxY) nMaxY = y;
            }
        }
    }
    info.bValid = true;
    if (nMaxX < 0) {
        return info;  // blank
    }
    const int nW = nMaxX - nMinX + 1, nH = nMaxY - nMinY + 1;
    if (gShelfX + nW + 1 > kTexW) {
        gShelfX = 0;
        gShelfY += gShelfH + 1;
        gShelfH = 0;
    }
    if (gShelfY + nH > kGlyphH) {
        Flush(p);  // quads waiting in the batch still point at the old atlas
        GlyphsClear();
        gShelfX = gShelfY = gShelfH = 0;
    }
    static uint8_t aRows[kCellPx * kCellPx];
    for (int y = 0; y < nH; y++) {
        memcpy(aRows + y * nW, gGlyphMask + (nMinY + y) * kCellPx + nMinX, (size_t)nW);
    }
    gl::ActiveTexture(GL_TEXTURE0 + 6);
    gl::BindTexture(GL_TEXTURE_2D, gTexture);
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl::TexSubImage2D(GL_TEXTURE_2D, 0, gShelfX, kGlyphTop + gShelfY, nW, nH, GL_RED, GL_UNSIGNED_BYTE, aRows);
    info.nX = gShelfX;
    info.nY = kGlyphTop + gShelfY;
    info.nW = nW;
    info.nH = nH;
    info.nOffX = nMinX - nPad;
    info.nOffY = nMinY - nPadY;  // from the baseline to the ink's top (negative: above)
    gShelfX += nW + 1;
    if (nH > gShelfH) gShelfH = nH;
    return info;
}

// The cached glyph, made on first use. Making one can clear the cache (a full atlas), so the slot is
// looked up again afterwards.
GlyphInfo CachedGlyph(State* p, uint64_t nKey, wchar_t c, int nFont, int nSub) {
    GlyphSlot* pSlot = GlyphFind(nKey);
    if (pSlot->bUsed) {
        return pSlot->info;
    }
    const GlyphInfo info = MakeGlyph(p, c, nFont, nSub);
    if (gGlyphCount >= kGlyphSlots * 3 / 4) {
        GlyphsClear();  // the atlas still holds the old cells; they are simply made again if needed
    }
    pSlot = GlyphFind(nKey);
    pSlot->nKey = nKey;
    pSlot->bUsed = true;
    pSlot->info = info;
    gGlyphCount++;
    return info;
}

void EmitGlyph(State* p, wchar_t c, int nFont, float fPenX, int nBaseline, uint32_t dwColour, uint32_t dwShadow) {
    const int nIX = (int)floorf(fPenX);
    const int nSub = (int)((fPenX - (float)nIX) * kSS);
    const uint64_t nKey = ((uint64_t)c << 16) | ((uint64_t)nFont << 8) | (uint64_t)nSub;
    const GlyphInfo g = CachedGlyph(p, nKey, c, nFont, nSub);
    if (g.nW == 0) {
        return;
    }
    const float fL = (float)(nIX + g.nOffX), fT = (float)(nBaseline + g.nOffY);
    const float fR = fL + (float)g.nW, fB = fT + (float)g.nH;
    const float fU0 = (float)g.nX / kTexW, fU1 = (float)(g.nX + g.nW) / kTexW;
    const float fV0 = (float)g.nY / kTexH, fV1 = (float)(g.nY + g.nH) / kTexH;
    if (dwShadow) {
        Core::Vertex sh[4] = {
            { fL + 1, fT + 1, fU0, fV0, dwShadow }, { fL + 1, fB + 1, fU0, fV1, dwShadow },
            { fR + 1, fB + 1, fU1, fV1, dwShadow }, { fR + 1, fT + 1, fU1, fV0, dwShadow },
        };
        EmitQuad(p, Core::kBlendAlpha, sh, kTextSel);
    }
    Core::Vertex q[4] = {
        { fL, fT, fU0, fV0, dwColour }, { fL, fB, fU0, fV1, dwColour },
        { fR, fB, fU1, fV1, dwColour }, { fR, fT, fU1, fV0, dwColour },
    };
    EmitQuad(p, Core::kBlendAlpha, q, kTextSel);
}

// The height of a capital letter in this font, in pixels, from the ink of an H.
int CapHeight(int nFont) {
    static int aCap[14];
    if (!aCap[nFont]) {
        const uint64_t nKey = ((uint64_t)'H' << 16) | ((uint64_t)nFont << 8);
        const GlyphInfo g = CachedGlyph(GetState(), nKey, L'H', nFont, 0);
        aCap[nFont] = g.nH > 0 ? g.nH : 1;
    }
    return aCap[nFont];
}

// One string of game text: colour codes (the 0xff 'c' digit sequence), newlines, left or centred. The letters
// are laid out with the HD font's own advances and spacing, not the sprite font's. Returns 0 when the string
// cannot be drawn this way (a font id without a look, a character the face lacks) and the sprites draw it.
int __stdcall DrawStringHook(const uint16_t* wsz, int nX, int nY, int nWidth, int nPalette, int bCenter, int nFont, int nLineStep, const D2gfx::D2GFX::D2HdTextBoxStrc* pBox) {
    State* p = GetState();
    if (!p || !gGlyphDC || !wsz || nFont < 0 || nFont >= 14) {
        return 0;
    }
    const FontLook& L = kLooks[nFont];
    if (!(L.bTitle ? gTitleOk : gBodyOk)) {
        return 0;  // that face was not found: the bitmap font draws this string
    }
    const float fEm = L.fEm * D2GL3::GetSettings().nHdSize / 100.0f;
    const float fSpacing = L.fSpacing * fEm;

    struct Item {
        wchar_t c;       // 0 for a newline
        uint8_t nColour;
        float fAdvance;
    };
    static Item aItems[1100];
    int nItems = 0;
    int nColour = nPalette >= 0 && nPalette <= 12 ? nPalette : 0;
    for (int i = 0; wsz[i] && nItems < 1090; i++) {
        const wchar_t c = wsz[i];
        if (c == 0xff && wsz[i + 1] == 'c' && wsz[i + 2] >= '0' && wsz[i + 2] <= '<') {
            nColour = wsz[i + 2] - '0';
            i += 2;
            continue;
        }
        if (c == '\n') {
            aItems[nItems++] = { 0, (uint8_t)nColour, 0.0f };
            continue;
        }
        if (c < 0x20 || c > 0x2000 || c == 0xff) {
            return 0;
        }
        const Adv a = AdvanceOf(L.bTitle, c);
        if (!a.bHas) {
            return 0;
        }
        aItems[nItems++] = { c, (uint8_t)nColour, a.fEm * fEm + fSpacing };
    }
    if (!nItems) {
        return 1;
    }

    auto lineWidth = [&](int from) {
        float w = 0.0f;
        for (int i = from; i < nItems && aItems[i].c; i++) w += aItems[i].fAdvance;
        return w;
    };

    const int nShadowA = (int)(255.0f * (L.fShadow < 0.3f ? 0.3f : (L.fShadow > 0.9f ? 0.9f : L.fShadow)) * 0.8f);
    const uint32_t dwShadow = (uint32_t)nShadowA << 24;
    int nBaseline0 = nY + (int)floorf(L.fBaseY * fEm + 0.5f) + D2GL3::GetSettings().nHdY;
    int nLines = 1;
    for (int i = 0; i < nItems; i++) {
        if (!aItems[i].c && i + 1 < nItems) nLines++;
    }
    if (pBox && pBox->nCapHeight > 0) {
        // Sit the capitals where the sprite font's capitals sit: the centres of the two cap bands coincide, which
        // is the bottom edge when the heights match and keeps a taller or shorter font looking level with them.
        const float fSpriteCentre = (float)(nY + pBox->nCapBaseOffset) - (float)pBox->nCapHeight * 0.5f;
        nBaseline0 = (int)floorf(fSpriteCentre + (float)CapHeight(nFont) * 0.5f + 0.5f) + D2GL3::GetSettings().nHdY;
    }
    const bool bClipRows = pBox && pBox->nClipTop != pBox->nClipBottom;
    const bool bClipCols = pBox && pBox->nClipLeft != pBox->nClipRight;
    const bool bClip = bClipRows || bClipCols;
    if (bClip) {
        Flush(p);
        gl::Enable(GL_SCISSOR_TEST);
        int nTop = 0, nBottom = p->nHeight, nLeft = 0, nRight = p->nWidth;
        if (bClipRows) {
            nTop = pBox->nClipTop < 0 ? 0 : pBox->nClipTop;
            nBottom = pBox->nClipBottom;
        }
        if (bClipCols) {
            nLeft = pBox->nClipLeft < 0 ? 0 : pBox->nClipLeft;
            nRight = pBox->nClipRight;
        }
        gl::Scissor(nLeft, p->nHeight - nBottom, nRight - nLeft > 0 ? nRight - nLeft : 0, nBottom - nTop > 0 ? nBottom - nTop : 0);
    }
    int nLine = 0;
    float fPenX = (float)nX + L.fShiftX * fEm;
    if (bCenter) fPenX += ((float)nWidth - lineWidth(0)) * 0.5f;
    for (int i = 0; i < nItems; i++) {
        if (!aItems[i].c) {
            nLine++;
            fPenX = (float)nX + L.fShiftX * fEm;
            if (bCenter) fPenX += ((float)nWidth - lineWidth(i + 1)) * 0.5f;
            continue;
        }
        const uint32_t nAlpha = pBox && pBox->nAlpha > 0 && pBox->nAlpha < 255 ? (uint32_t)pBox->nAlpha : 255;
        const uint32_t dwColour = (nAlpha << 24) | kColours[aItems[i].nColour];
        const uint32_t dwFadedShadow = ((((dwShadow >> 24) * nAlpha) / 255) << 24);
        if (aItems[i].c != ' ') {
            EmitGlyph(p, aItems[i].c, nFont, fPenX, nBaseline0 + nLine * nLineStep, dwColour, aItems[i].nColour == 6 ? 0 : dwFadedShadow);
        }
        fPenX += aItems[i].fAdvance;
    }
    if (bClip) {
        Flush(p);
        gl::Disable(GL_SCISSOR_TEST);
    }
    return 1;
}

}  // namespace

bool TextInit() {
    GlFree(gGlyphs);
    gGlyphs = (GlyphSlot*)GlAlloc(sizeof(GlyphSlot) * kGlyphSlots);
    gGlyphCount = 0;
    gl::GenTextures(1, &gTexture);
    gl::ActiveTexture(GL_TEXTURE0 + 6);
    gl::BindTexture(GL_TEXTURE_2D, gTexture);
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_R8, kTexW, kTexH, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
    bmi.bmiHeader.biWidth = kTexW;
    bmi.bmiHeader.biHeight = -kStripH;  // top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    gDC = CreateCompatibleDC(nullptr);
    gBitmap = CreateDIBSection(gDC, &bmi, DIB_RGB_COLORS, (void**)&gBits, nullptr, 0);
    if (!gDC || !gBitmap || !gBits) {
        return false;
    }
    SelectObject(gDC, gBitmap);
    gFont = CreateFontA(10, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 1, "Courier");
    SelectObject(gDC, gFont);
    SetTextColor(gDC, 0xffffff);
    SetBkColor(gDC, 0);
    SetBkMode(gDC, TRANSPARENT);
    gNextStrip = 0;

    BITMAPINFO gbmi = bmi;
    gbmi.bmiHeader.biWidth = kCellPx * kSS;
    gbmi.bmiHeader.biHeight = -kCellPx * kSS;
    gGlyphDC = CreateCompatibleDC(nullptr);
    gGlyphBitmap = CreateDIBSection(gGlyphDC, &gbmi, DIB_RGB_COLORS, (void**)&gGlyphBits, nullptr, 0);
    if (gGlyphDC && gGlyphBitmap && gGlyphBits) {
        SelectObject(gGlyphDC, gGlyphBitmap);
        if (D2GL3::GetSettings().nHdText) {
            ChooseFont();
            D2gfx::D2GFX::D2GFX_SetDrawStringHook(&DrawStringHook);
        }
    }
    return true;
}

void TextShutdown() {
    FreeFonts();
    GlFree(gGlyphs);
    gGlyphs = nullptr;
    gGlyphCount = 0;
    GlFree(gAdvances);
    gAdvances = nullptr;
    if (gGlyphBitmap) DeleteObject(gGlyphBitmap);
    if (gGlyphDC) DeleteDC(gGlyphDC);
    gGlyphBitmap = nullptr;
    gGlyphDC = nullptr;
    gGlyphBits = nullptr;
    if (gFont) DeleteObject(gFont);
    if (gBitmap) DeleteObject(gBitmap);
    if (gDC) DeleteDC(gDC);
    gFont = nullptr;
    gBitmap = nullptr;
    gDC = nullptr;
    gBits = nullptr;
    if (gTexture) gl::DeleteTextures(1, &gTexture);
    gTexture = 0;
}

void TextBind() {
    gl::ActiveTexture(GL_TEXTURE0 + 6);
    gl::BindTexture(GL_TEXTURE_2D, gTexture);
}

void TextBeginFrame() {
    gNextStrip = 0;
}

void __fastcall DrawString(int nPosX, int nPosY, char* szFormat, va_list va) {
    State* p = GetState();
    if (!p || !gBits) {
        return;
    }
    char szText[512];
    wvsprintfA(szText, szFormat, va);
    for (char* c = szText; *c; c++) {
        if (*c == '\n' || *c == '\r') {
            *c = ' ';
        }
    }
    const int nLen = (int)strlen(szText);
    if (!nLen) {
        return;
    }

    if (gNextStrip >= kStrips) {
        Flush(p);  // earlier strips may still be waiting in the batch
        gNextStrip = 0;
    }
    const int nStrip = gNextStrip++;

    memset(gBits, 0, sizeof(uint32_t) * kTexW * kStripH);
    SIZE size = {};
    GetTextExtentPoint32A(gDC, szText, nLen, &size);
    const int nW = size.cx < kTexW ? (size.cx > 0 ? size.cx : 1) : kTexW;
    RECT rc = { 0, 0, kTexW, kStripH };
    DrawTextA(gDC, szText, nLen, &rc, DT_NOPREFIX | DT_SINGLELINE | DT_NOCLIP);
    GdiFlush();
    for (int i = 0; i < kTexW * kStripH; i++) {
        const uint32_t v = gBits[i];
        const uint32_t g = (v >> 8) & 0xff;
        gMask[i] = (uint8_t)g;
    }

    gl::ActiveTexture(GL_TEXTURE0 + 6);
    gl::BindTexture(GL_TEXTURE_2D, gTexture);
    gl::PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl::TexSubImage2D(GL_TEXTURE_2D, 0, 0, nStrip * kStripH, kTexW, kStripH, GL_RED, GL_UNSIGNED_BYTE, gMask);

    const float fU1 = (float)nW / kTexW;
    const float fV0 = (float)(nStrip * kStripH) / kTexH;
    const float fV1 = (float)(nStrip * kStripH + kStripH) / kTexH;
    const uint32_t dwWhite = 0xffffffffu;
    const float fL = (float)nPosX, fT = (float)nPosY, fR = fL + (float)nW, fB = fT + (float)kStripH;
    Core::Vertex q[4] = {
        { fL, fT, 0.0f, fV0, dwWhite }, { fL, fB, 0.0f, fV1, dwWhite },
        { fR, fB, fU1, fV1, dwWhite },  { fR, fT, fU1, fV0, dwWhite },
    };
    EmitQuad(p, Core::kBlendAlpha, q, kTextSel);
}

}  // namespace D2GL3

#endif
