#include "cdc/runtime/cdcRender/pc/shared/PCDeviceTexture.h"

namespace cdc {

PCDeviceTexture::PCDeviceTexture(uint32_t width, uint32_t height, uint32_t mipLevels, PCRenderFormat format)
    : m_d3dTexture(nullptr)
    , m_width(width)
    , m_height(height)
    , m_mipLevels(mipLevels)
    , m_format(format)
{
}

void PCDeviceTexture::OnCreateDevice()
{
}

void PCDeviceTexture::OnDestroyDevice()
{
    m_d3dTexture = nullptr;
}

} // namespace cdc
