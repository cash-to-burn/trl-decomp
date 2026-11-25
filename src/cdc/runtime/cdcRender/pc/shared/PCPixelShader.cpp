#include "cdc/runtime/cdcRender/pc/shared/PCPixelShader.h"

namespace cdc {

PCPixelShader::PCPixelShader(const PCShaderBinary* binary)
    : m_binary(binary)
    , m_d3dShader(nullptr)
{
}

void PCPixelShader::OnCreateDevice()
{
    (void)m_binary;
}

void PCPixelShader::OnDestroyDevice()
{
    m_d3dShader = nullptr;
}

} // namespace cdc
