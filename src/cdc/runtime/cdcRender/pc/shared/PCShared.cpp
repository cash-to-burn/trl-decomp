#include "cdc/runtime/cdcRender/pc/shared/PCShared.h"

namespace cdc {

uint32_t PCShared_GetFormatBPP(PCRenderFormat fmt)
{
    switch (fmt) {
    case PCFMT_A8R8G8B8:
    case PCFMT_X8R8G8B8:
    case PCFMT_D24S8:
        return 32u;
    case PCFMT_R5G6B5:
        return 16u;
    case PCFMT_DXT1:
        return 4u;
    case PCFMT_DXT3:
    case PCFMT_DXT5:
        return 8u;
    default:
        return 0u;
    }
}

uint32_t PCShared_CalcMipSize(uint32_t width, uint32_t height, PCRenderFormat fmt)
{
    if (width == 0 || height == 0) {
        return 0u;
    }
    if (fmt == PCFMT_DXT1 || fmt == PCFMT_DXT3 || fmt == PCFMT_DXT5) {
        uint32_t bw = (width + 3u) / 4u;
        uint32_t bh = (height + 3u) / 4u;
        uint32_t blockBytes = (fmt == PCFMT_DXT1) ? 8u : 16u;
        return bw * bh * blockBytes;
    }
    return (width * height * PCShared_GetFormatBPP(fmt)) / 8u;
}

} // namespace cdc
