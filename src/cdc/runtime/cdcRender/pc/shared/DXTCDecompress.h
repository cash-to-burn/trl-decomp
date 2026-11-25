#ifndef CDC_RENDER_PC_SHARED_DXTCDECOMPRESS_H
#define CDC_RENDER_PC_SHARED_DXTCDECOMPRESS_H

#include <cstdint>

namespace cdc {

void DXTCDecompress_DXT1(const uint8_t* src, uint32_t* dstRGBA, uint32_t width, uint32_t height);
void DXTCDecompress_DXT3(const uint8_t* src, uint32_t* dstRGBA, uint32_t width, uint32_t height);
void DXTCDecompress_DXT5(const uint8_t* src, uint32_t* dstRGBA, uint32_t width, uint32_t height);

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_DXTCDECOMPRESS_H
