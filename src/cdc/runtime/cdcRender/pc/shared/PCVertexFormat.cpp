#include "cdc/runtime/cdcRender/pc/shared/PCVertexFormat.h"

namespace cdc {

PCVertexFormat::PCVertexFormat(uint32_t fvf, uint32_t stride)
    : m_d3dDecl(nullptr)
    , m_fvf(fvf)
    , m_stride(stride)
{
}

void PCVertexFormat::OnCreateDevice()
{
}

void PCVertexFormat::OnDestroyDevice()
{
    m_d3dDecl = nullptr;
}

} // namespace cdc
