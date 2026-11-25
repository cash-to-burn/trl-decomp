#include "cdc/runtime/cdcRender/pc/PCDeferredShadow.h"

namespace cdc {

PCDeferredShadow::PCDeferredShadow()
    : m_intensity(0.5f)
    , m_active(false)
{
}

void PCDeferredShadow::BeginShadowPass()
{
    m_active = true;
}

void PCDeferredShadow::EndShadowPass()
{
    m_active = false;
}

} // namespace cdc
