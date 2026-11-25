#include "cdc/runtime/cdcRender/pc/shared/PCBufferManager.h"

namespace cdc {

PCBufferManager::PCBufferManager() = default;

void PCBufferManager::Init()
{
    m_vertexPool.Init(4u * 1024u * 1024u);
    m_indexPool.Init(512u * 1024u);
    m_primitivePool.Init(1024u * 1024u);
}

void PCBufferManager::BeginFrame()
{
    m_vertexPool.Reset();
    m_indexPool.Reset();
    m_primitivePool.Reset();
}

} // namespace cdc
