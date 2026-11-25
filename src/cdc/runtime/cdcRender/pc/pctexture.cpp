#include "cdc/runtime/cdcRender/pc/pctexture.h"

namespace cdc {

PCTexture::PCTexture(uint32_t width, uint32_t height, PCRenderFormat format)
    : m_deviceTexture(new PCDeviceTexture(width, height, 1u, format))
    , m_width(width)
    , m_height(height)
    , m_format(format)
{
}

PCTexture::~PCTexture()
{
    delete m_deviceTexture;
    m_deviceTexture = nullptr;
}

} // namespace cdc
