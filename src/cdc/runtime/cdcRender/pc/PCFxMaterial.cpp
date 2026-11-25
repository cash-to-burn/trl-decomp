#include "cdc/runtime/cdcRender/pc/PCFxMaterial.h"

namespace cdc {

PCFxMaterial::PCFxMaterial()
    : m_additive(false)
{
}

void PCFxMaterial::Bind(uint32_t passIndex)
{
    PCMaterial::Bind(passIndex);
    (void)m_additive;
}

} // namespace cdc
