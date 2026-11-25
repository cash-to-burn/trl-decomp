#include "cdc/runtime/cdcRender/pc/shared/PCDeviceCubeTexture.h"

namespace cdc {

PCDeviceCubeTexture::PCDeviceCubeTexture(uint32_t edgeLength, uint32_t mipLevels, PCRenderFormat format)
    : m_d3dCubeTexture(nullptr)
    , m_edgeLength(edgeLength)
    , m_mipLevels(mipLevels)
    , m_format(format)
{
}

void PCDeviceCubeTexture::OnCreateDevice()
{
}

void PCDeviceCubeTexture::OnDestroyDevice()
{
    m_d3dCubeTexture = nullptr;
}

} // namespace cdc
