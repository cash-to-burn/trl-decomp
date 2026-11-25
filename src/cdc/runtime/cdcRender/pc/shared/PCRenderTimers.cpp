#include "cdc/runtime/cdcRender/pc/shared/PCRenderTimers.h"

namespace cdc {

PCRenderTimers::PCRenderTimers()
    : m_lastFrameMS(0.0)
    , m_frameCount(0)
{
}

void PCRenderTimers::BeginFrame()
{
    ++m_frameCount;
}

void PCRenderTimers::EndFrame()
{
}

} // namespace cdc
