#include "Source/D2Client/Renderer/Direct3D.h"
#include "Source/D2Headers/d2_platform.h"

#define DEFAULT_SECURITY_COOKIE 0xBB40E64E


namespace D2Client::Renderer {

void __fastcall RENDERER_D3D_CopyPixelsWithStride(uint8_t * pSrc, uint8_t * pDest, size_t nWidthBytes, int nHeight, int nDestPitch, uint32_t dwParam6) {
    for (int i = 0; i < nHeight; i++) {
      memcpy(pDest, pSrc, nWidthBytes);
      pSrc += nWidthBytes;
      pDest += nDestPitch;
    }
}

} // namespace D2Client::Renderer