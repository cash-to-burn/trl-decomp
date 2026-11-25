#include "cdc/runtime/cdcRender/pc/shared/PCDIPLinearize.h"

namespace cdc {

PCDIPLinearize::PCDIPLinearize()
    : m_drawCount(0)
    , m_primCount(0)
{
}

void PCDIPLinearize::Reset()
{
    m_drawCount = 0;
    m_primCount = 0;
}

void PCDIPLinearize::RecordDraw(uint32_t primCount)
{
    ++m_drawCount;
    m_primCount += primCount;
}

} // namespace cdc
