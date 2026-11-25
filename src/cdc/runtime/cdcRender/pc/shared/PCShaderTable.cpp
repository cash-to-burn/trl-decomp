#include "cdc/runtime/cdcRender/pc/shared/PCShaderTable.h"

#include <cstdlib>

namespace cdc {

// PDB: 0x00ecd7f0
void PCShaderTable::PreWarm()
{
}

// PDB: 0x00ecd820
PCVertexShaderTable::PCVertexShaderTable(uint32_t count)
    : m_shaders(nullptr)
    , m_count(count)
{
    if (count > 0) {
        m_shaders = static_cast<PCVertexShader**>(std::calloc(count, sizeof(PCVertexShader*)));
    }
}

// PDB: 0x00ecd8f0
PCVertexShaderTable::~PCVertexShaderTable()
{
    Destroy();
}

// PDB: 0x00ecd660
void PCVertexShaderTable::Destroy()
{
    if (m_shaders) {
        for (uint32_t i = 0; i < m_count; ++i) {
            delete m_shaders[i];
        }
        std::free(m_shaders);
        m_shaders = nullptr;
    }
    m_count = 0;
}

// PDB: 0x00ecd6c0
PCVertexShader* PCVertexShaderTable::GetVertexShader(uint32_t index)
{
    if (!m_shaders || index >= m_count) {
        return nullptr;
    }
    return m_shaders[index];
}

// PDB: 0x00450370
void PCVertexShaderTable::PreWarmShader(uint32_t index)
{
    (void)index;
}

// PDB: 0x00ecd910
PCPixelShaderTable::PCPixelShaderTable(uint32_t count)
    : m_shaders(nullptr)
    , m_count(count)
{
    if (count > 0) {
        m_shaders = static_cast<PCPixelShader**>(std::calloc(count, sizeof(PCPixelShader*)));
    }
}

// PDB: 0x00ecd9e0
PCPixelShaderTable::~PCPixelShaderTable()
{
    Destroy();
}

// PDB: 0x00ecd710
void PCPixelShaderTable::Destroy()
{
    if (m_shaders) {
        for (uint32_t i = 0; i < m_count; ++i) {
            delete m_shaders[i];
        }
        std::free(m_shaders);
        m_shaders = nullptr;
    }
    m_count = 0;
}

// PDB: 0x00ecd770
PCPixelShader* PCPixelShaderTable::GetPixelShader(uint32_t index)
{
    if (!m_shaders || index >= m_count) {
        return nullptr;
    }
    return m_shaders[index];
}

// PDB: 0x00ecda00
void PCPixelShaderTable::PreWarmShader(uint32_t index)
{
    (void)index;
}

} // namespace cdc
