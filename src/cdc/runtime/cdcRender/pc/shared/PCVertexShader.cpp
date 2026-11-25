#include "cdc/runtime/cdcRender/pc/shared/PCVertexShader.h"

namespace cdc {

// PDB: 0x00ed05f0
PCVertexShader::PCVertexShader(const PCShaderBinary* binary)
    : m_binary(binary)
    , m_d3dShader(nullptr)
{
}

// PDB: 0x00ed0630
void PCVertexShader::OnCreateDevice()
{
    (void)m_binary;
}

// PDB: 0x00ecc6e0
void PCVertexShader::OnDestroyDevice()
{
    m_d3dShader = nullptr;
}

} // namespace cdc
