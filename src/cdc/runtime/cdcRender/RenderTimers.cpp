#include "cdc/runtime/cdcRender/RenderTimers.h"

#include <cstring>

namespace cdc {

RenderTimers::RenderTimers()
{
    Reset();
}

void RenderTimers::Reset()
{
    std::memset(m_passMS, 0, sizeof(m_passMS));
}

void RenderTimers::BeginPass(uint32_t passIndex)
{
    (void)passIndex;
}

void RenderTimers::EndPass(uint32_t passIndex)
{
    (void)passIndex;
}

float RenderTimers::GetPassMS(uint32_t passIndex) const
{
    return (passIndex < MAX_PASSES) ? m_passMS[passIndex] : 0.0f;
}

} // namespace cdc
