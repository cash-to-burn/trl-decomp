#include "cdc/runtime/cdcRender/pc/shared/PCShaderManager.h"

#include <cstring>

namespace cdc {

PCShaderManager::PCShaderManager()
{
    std::memset(m_vsTables, 0, sizeof(m_vsTables));
    std::memset(m_psTables, 0, sizeof(m_psTables));
}

PCShaderManager::~PCShaderManager()
{
    Shutdown();
}

void PCShaderManager::Init()
{
}

void PCShaderManager::Shutdown()
{
    for (uint32_t i = 0; i < MAX_TABLES; ++i) {
        delete m_vsTables[i];
        m_vsTables[i] = nullptr;
        delete m_psTables[i];
        m_psTables[i] = nullptr;
    }
}

PCVertexShader* PCShaderManager::GetVertexShader(uint32_t tableID, uint32_t index)
{
    if (tableID >= MAX_TABLES || !m_vsTables[tableID]) {
        return nullptr;
    }
    return m_vsTables[tableID]->GetVertexShader(index);
}

PCPixelShader* PCShaderManager::GetPixelShader(uint32_t tableID, uint32_t index)
{
    if (tableID >= MAX_TABLES || !m_psTables[tableID]) {
        return nullptr;
    }
    return m_psTables[tableID]->GetPixelShader(index);
}

} // namespace cdc
