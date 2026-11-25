#include "cdc/runtime/cdcRender/pc/shared/PCStateManager.h"

#include <cstring>

namespace cdc {

PCStateManager::PCStateManager()
{
    Reset();
}

void PCStateManager::Reset()
{
    std::memset(m_renderStates, 0, sizeof(m_renderStates));
}

void PCStateManager::SetRenderState(uint32_t state, uint32_t value)
{
    if (state < MAX_RENDER_STATES) {
        m_renderStates[state] = value;
    }
}

uint32_t PCStateManager::GetRenderState(uint32_t state) const
{
    return (state < MAX_RENDER_STATES) ? m_renderStates[state] : 0u;
}

void PCStateManager::SetCullMode(uint32_t mode)
{
    SetRenderState(22u, mode); // D3DRS_CULLMODE
}

void PCStateManager::SetAlphaBlend(bool enable, uint32_t srcBlend, uint32_t dstBlend)
{
    SetRenderState(27u, enable ? 1u : 0u); // D3DRS_ALPHABLENDENABLE
    SetRenderState(19u, srcBlend);         // D3DRS_SRCBLEND
    SetRenderState(20u, dstBlend);         // D3DRS_DESTBLEND
}

} // namespace cdc
