#ifndef CDC_RENDER_PC_SHARED_PCBUFFERMANAGER_H
#define CDC_RENDER_PC_SHARED_PCBUFFERMANAGER_H

#include "cdc/runtime/cdcRender/pc/shared/PCIndexPool.h"
#include "cdc/runtime/cdcRender/pc/shared/PCPrimitivePool.h"
#include "cdc/runtime/cdcRender/pc/shared/PCVertexPool.h"

namespace cdc {

class PCBufferManager {
public:
    PCBufferManager();
    void Init();
    void BeginFrame();
    PCVertexPool& GetVertexPool() { return m_vertexPool; }
    PCIndexPool& GetIndexPool() { return m_indexPool; }
    PCPrimitivePool& GetPrimitivePool() { return m_primitivePool; }

private:
    PCVertexPool m_vertexPool;
    PCIndexPool m_indexPool;
    PCPrimitivePool m_primitivePool;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCBUFFERMANAGER_H
