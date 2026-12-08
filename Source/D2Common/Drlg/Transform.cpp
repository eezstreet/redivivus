#include "Source/D2Common/Drlg/Transform.h"
#include "Source/D2Headers/d2_platform.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


namespace D2Common::Drlg::Transform {

// 1.14d mac: 001667b1
void __stdcall CoordsMapToScreen(int32_t * pX, int32_t * pY) {
    int x = *pX;
    int y = *pY;
    *pX = (x - y) * 0x10;
    *pY = (y + x) * 8;
}

// 1.14d mac: 001667d4
void __stdcall DRLG_MapWorldToScreenCoords(int32_t * pX, int32_t * pY) {
    int x = *pX;
    int y = *pY;
    *pX = x - y >> 1;
    *pY = y + x >> 2;
}

// 1.14d mac: 001667f6
void __stdcall CoordsMiniMapToScreen(int32_t * pX, int32_t * pY) {
    int x = *pX;
    int y = *pY;
    *pX = (x - y) * 0x50;
    *pY = (y + x) * 0x50 >> 1;
}

// Converts orthogonal (width, height) to isometric tile coordinates divided by 160 (0xA0). Formula: isoX = (h*2 + w) / 160, isoY = (h*2 - w) / 160. Used by drawing/automap code.
// 1.14d mac: 0016681b
void __stdcall DRLG_OrthToIsoCoordsDiv160(int32_t nX, int32_t nY, int32_t * pX, int32_t * pY) {
    *pX = 2 * nY + nX;
    *pY = 2 * nY - nX;
    if (*pX < 0) {
      *pX = *pX / 160 - 1;
    } else {
      *pX /= 160;
    }

    if (*pY < 0) {
      *pY = *pY / 160 - 1;
    } else {
      *pY /= 160;
    }
}

void __stdcall SizeMiniMapToScreen(int32_t nWidth, int32_t nHeight, int32_t * pX, int32_t * pY) {
    *pX = (nWidth - nHeight) * 0x50;
    *pY = (nWidth + nHeight) * 0x28;
    *pX += -0x50;
    *pY += 0x50;
}

// Isometric transform with >>5 shift (divide by 32).
// Converts high-precision world coords (16-bit fixed-point) to screen pixels.
// screenX = (worldX - worldY) >> 5, screenY = (worldX + worldY) >> 5.
// Used for tiles, perspective adjust, particle position.
// 1.14d mac: 00166899
void __stdcall DRLG_ScreenToWorldShift5(int32_t * pX, int32_t * pY) {
    int nX = *pX;
    int nY = *pY;
    *pX = nY * 2 + nX >> 5;
    *pY = nY * 2 - nX >> 5;
}

// 1.14d mac: 001668bd
void __stdcall CoordsRoomToWorld(int32_t * pX, int32_t * pY) {
    *pX *= 5;
    *pY *= 5;
}

} // namespace D2Common::Drlg::Transform