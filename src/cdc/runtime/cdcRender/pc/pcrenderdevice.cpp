#include "cdc/runtime/cdcRender/pc/pcrenderdevice.h"

namespace cdc {

PCRenderDevice::PCRenderDevice()
    : m_frameIndex(0)
{
    m_bufferManager.Init();
    m_shaderManager.Init();
    m_stateManager.Reset();
    m_lightManager.Reset();
}

void PCRenderDevice::BeginFrame()
{
    ++m_frameIndex;
    m_bufferManager.BeginFrame();
    m_lightManager.Reset();
    m_effectManager.BeginFrame();
}

void PCRenderDevice::EndFrame()
{
}

void PCRenderDevice::Clear(uint32_t color, float depth)
{
    (void)color;
    (void)depth;
}

} // namespace cdc
