#include "cdc/runtime/cdcRender/pc/PCExternalResource.h"

namespace cdc {

PCExternalResource::PCExternalResource()
    : m_refCount(1)
{
}

void PCExternalResource::Release()
{
    if (m_refCount > 0 && --m_refCount == 0) {
        delete this;
    }
}

} // namespace cdc
