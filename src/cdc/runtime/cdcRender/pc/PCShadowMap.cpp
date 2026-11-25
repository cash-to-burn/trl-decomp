#include "cdc/runtime/cdcRender/pc/PCShadowMap.h"

namespace cdc {

PCShadowMap::PCShadowMap(uint32_t resolution)
    : m_resolution(resolution)
    , m_depthBias(0.0005f)
{
}

void PCShadowMap::BeginProject()
{
    PCProjectedBase::BeginProject();
    (void)m_depthBias;
}

void PCShadowMap::EndProject()
{
    PCProjectedBase::EndProject();
}

} // namespace cdc
