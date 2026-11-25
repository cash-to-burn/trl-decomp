#include "cdc/runtime/cdcRender/pc/PCProjectedBase.h"

#include <cstring>

namespace cdc {

PCProjectedBase::PCProjectedBase()
    : m_target(nullptr)
{
    std::memset(&m_projMatrix, 0, sizeof(m_projMatrix));
    m_projMatrix.col0.x = 1.0f;
    m_projMatrix.col1.y = 1.0f;
    m_projMatrix.col2.z = 1.0f;
    m_projMatrix.col3.w = 1.0f;
}

void PCProjectedBase::BeginProject()
{
}

void PCProjectedBase::EndProject()
{
}

} // namespace cdc
