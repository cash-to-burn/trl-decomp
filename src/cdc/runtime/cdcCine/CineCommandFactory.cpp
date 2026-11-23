#include "cdc/runtime/cdcCine/CineCommandFactory.h"
#include "cdc/runtime/cdcCine/CineLoader.h"
#include <cstring>

namespace cdc {

CineCommandFactory* CineCommandFactory::s_pInstance = nullptr; // 0x0115f9d4

// 0x005e0330 (PDB: 0x005e3060 / ?Create@CineCommandFactory@cdc@@SAPAV12@XZ)
CineCommandFactory* CineCommandFactory::Create()
{
    s_pInstance = new CineCommandFactory();
    return s_pInstance;
}

// 0x005e0380 (PDB: 0x005e30b0 / ?Destroy@CineCommandFactory@cdc@@SAXXZ)
void CineCommandFactory::Destroy()
{
    if (s_pInstance != nullptr) {
        delete s_pInstance;
        s_pInstance = nullptr;
    }
}

RuntimeCineCommand* CineCommandFactory::CreateCineCommandByName(const char* name)
{
    for (uint32_t i = 0; i < m_entries.size; ++i) {
        if (std::strcmp(m_entries[i].m_pCommandName, name) == 0) {
            return m_entries[i].m_pCreateFunction();
        }
    }
    return nullptr;
}

// 0x005e03e0 (PDB: 0x005e3110 / ?LoadCineCommand@CineCommandFactory@cdc@@QAEPAVRuntimeCineCommand@2@AAVDataLoader@2@@Z)
RuntimeCineCommand* CineCommandFactory::LoadCineCommand(DataLoader& loader)
{
    const char* name = loader.LoadIdentifier();
    for (uint32_t i = 0; i < m_entries.size; ++i) {
        if (std::strcmp(m_entries[i].m_pCommandName, name) == 0) {
            return m_entries[i].m_pLoadFunction(loader);
        }
    }
    return nullptr;
}

} // namespace cdc
