#include "Source/D2GL3/Core/RenderMath.h"

namespace D2GL3::Core {

void PerspectiveInit(PerspectiveState* pState) {
    int32_t nZ = -0x1000;
    for (int i = 0; i < kPerspectiveTableSize; i++) {
        int32_t nClampedZ;
        if (nZ > -2999 && nZ < 2999) {
            nClampedZ = nZ;
        } else if (nZ <= -2999) {
            nClampedZ = -2999;
        } else {
            nClampedZ = 2999;
        }
        pState->aZDivision[i] = 0x2ee000 / (nClampedZ - 3000);
        nZ++;
    }
    pState->nSpriteScale = kDefaultSpriteScale;
}

void PerspectiveSetOrigin(PerspectiveState* pState, int32_t nOriginX, int32_t nOriginY) {
    pState->nOriginX = nOriginX;
    pState->nOriginY = nOriginY;
}

void PerspectiveSetWindow(PerspectiveState* pState, int32_t nWidth, int32_t nHeight) {
    pState->nWindowWidth = nWidth;
    pState->nWindowHeight = nHeight;
}

void PerspectiveSetDefaultScale(PerspectiveState* pState) {
    pState->nSpriteScale = kDefaultSpriteScale;
}

void PerspectiveAdjustPosition(const PerspectiveState* pState, int32_t nPosX, int32_t nPosY,
                               int32_t nBias, int32_t* pScreenX, int32_t* pScreenY) {
    const int32_t nRotatedX = (nPosX - pState->nOriginX) * 0x18 >> 0x10;
    const int32_t nRotatedY = (nPosY - pState->nOriginY) * 0x18 >> 0x10;
    const int32_t nDepth = (nRotatedY + nRotatedX) * 0x2d4;
    const int32_t nHeight = nBias * 0x4cc;
    const uint32_t nZDivisionScale =
        (uint32_t)pState->aZDivision[((nDepth * 0x376 + nHeight * 0x200) >> 0x14) - 0x1000 & 0x1fff];
    *pScreenX = ((int32_t)((nRotatedY - nRotatedX) * nZDivisionScale * 0x2d4) >> 0x14) + pState->nWindowWidth / 2;
    *pScreenY = ((int32_t)((nHeight * 0x376 - nDepth * 0x200 >> 10) * nZDivisionScale) >> 0x14) - 0x20 +
                pState->nWindowHeight / 2;
}

void PerspectiveScalePosition(PerspectiveState* pState, int32_t nPosX, int32_t nPosY, int32_t nAngle,
                              int32_t* pScreenX, int32_t* pScreenY, bool bOrder) {
    (void)nAngle;
    const int32_t nIsoX = (nPosX - pState->nOriginX) * 0x18 >> 0x10;
    const int32_t nIsoY = (nPosY - pState->nOriginY) * 0x18 >> 0x10;
    const int32_t nIsoDepth = (nIsoY + nIsoX) * 0x2d4;
    const int32_t nRawYOffset = nIsoDepth * -0x200 >> 10;
    const int32_t nZTableIndex = nIsoDepth * 0x376 >> 0x14;
    const int32_t nZPerspectiveScale = pState->aZDivision[nZTableIndex - 0x1000 & 0x1fff];
    const int32_t nYAdjust = nRawYOffset * nZPerspectiveScale >> 0x14;
    *pScreenX = ((nIsoY - nIsoX) * nZPerspectiveScale * 0x2d4 >> 0x14) + pState->nWindowWidth / 2;
    *pScreenY = pState->nWindowHeight / 2 + nYAdjust - 0x10;
    const int32_t nScaleDelta =
        nYAdjust - ((nRawYOffset + 0x37400) * pState->aZDivision[nZTableIndex - 0xf80 & 0x1fff] >> 0x14);
    pState->nSpriteScale = bOrder ? (nScaleDelta * 0x4cc >> 10) : (nScaleDelta * 0x466 >> 10);
}

void LightTableInit(LightTable* pTable) {
    for (int nRow = 0; nRow < 256; nRow++) {
        for (int nCol = 0; nCol < 256; nCol++) {
            pTable->aMul[nRow * 256 + nCol] = (uint8_t)((nRow * nCol) / 255);
        }
    }
}

uint32_t LightPackSprite(const LightTable* pTable, uint32_t dwPackedLight, uint8_t byAlpha) {
    const uint8_t* pRow = &pTable->aMul[(uint8_t)dwPackedLight << 8];
    return (((uint32_t)byAlpha << 8 | pRow[(uint8_t)(dwPackedLight >> 8)]) << 8 | pRow[(uint8_t)(dwPackedLight >> 16)]) << 8 |
           pRow[dwPackedLight >> 24];
}

uint32_t LightPackShadow(const LightTable* pTable, uint8_t nIntensity, uint8_t byGlobalR,
                         uint8_t byGlobalG, uint8_t byGlobalB, uint8_t byAlpha) {
    const uint8_t* pRow = &pTable->aMul[nIntensity << 8];
    return (((uint32_t)byAlpha << 8 | pRow[byGlobalR]) << 8 | pRow[byGlobalG]) << 8 | pRow[byGlobalB];
}

} // namespace D2GL3::Core
