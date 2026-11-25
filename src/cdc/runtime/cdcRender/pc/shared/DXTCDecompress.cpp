#include "cdc/runtime/cdcRender/pc/shared/DXTCDecompress.h"

#include <cstring>

namespace cdc {

void DXTCDecompress_DXT1(const uint8_t* src, uint32_t* dstRGBA, uint32_t width, uint32_t height)
{
    (void)src;
    if (dstRGBA && width > 0 && height > 0) {
        std::memset(dstRGBA, 0, static_cast<size_t>(width) * static_cast<size_t>(height) * sizeof(uint32_t));
    }
}

void DXTCDecompress_DXT3(const uint8_t* src, uint32_t* dstRGBA, uint32_t width, uint32_t height)
{
    DXTCDecompress_DXT1(src, dstRGBA, width, height);
}

void DXTCDecompress_DXT5(const uint8_t* src, uint32_t* dstRGBA, uint32_t width, uint32_t height)
{
    DXTCDecompress_DXT1(src, dstRGBA, width, height);
}

} // namespace cdc
