#ifndef CDC_RENDER_PC_SHARED_PCSHARED_H
#define CDC_RENDER_PC_SHARED_PCSHARED_H

#include <cstdint>

namespace cdc {

enum PCRenderFormat {
    PCFMT_UNKNOWN = 0,
    PCFMT_A8R8G8B8,
    PCFMT_X8R8G8B8,
    PCFMT_R5G6B5,
    PCFMT_DXT1,
    PCFMT_DXT3,
    PCFMT_DXT5,
    PCFMT_D24S8
};

uint32_t PCShared_GetFormatBPP(PCRenderFormat fmt);
uint32_t PCShared_CalcMipSize(uint32_t width, uint32_t height, PCRenderFormat fmt);

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCSHARED_H
