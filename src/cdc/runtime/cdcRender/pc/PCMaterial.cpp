#include "cdc/runtime/cdcRender/pc/PCMaterial.h"

namespace cdc {

PCMaterial::PCMaterial()
    : m_diffuseTex(nullptr)
    , m_normalTex(nullptr)
    , m_blendMode(0)
    , m_materialFlags(0)
{
}

void PCMaterial::Bind(uint32_t passIndex)
{
    (void)passIndex;
}

} // namespace cdc
