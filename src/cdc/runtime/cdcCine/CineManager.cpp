#include "cdc/runtime/cdcCine/CineManager.h"
#include "cdc/runtime/cdcCine/CineCommand.h"
#include "cdc/runtime/cdcCine/CineCommandFactory.h"
#include "cdc/runtime/cdcCine/CineEntity.h"
#include <cstring>

namespace cdc {

// Batch 12: cdc/runtime/cdcCine/CineController.h
class CineController {
public:
    static CineController* Create();
    static void Destroy();
};

CineManager* CineManager::s_pInstance = nullptr; // 0x011601e8

CineManager::CineManager()
    : m_cineDataList()
    , m_bUseLocalizedStringTable(false)
{
    m_cineDataList.reserve(32);
}

// 0x005e3fe0 (PDB: 0x005e6d10 / ??1CineManager@cdc@@QAE@XZ)
CineManager::~CineManager()
{
    Clear();
    CineEntityFactory::Destroy();
    CineCommandFactory::Destroy();
    CineController::Destroy();
}

// 0x005e3f60 (PDB: 0x005e6c90 / ?Create@CineManager@cdc@@SAPAV12@XZ)
CineManager* CineManager::Create()
{
    if (s_pInstance == nullptr) {
        s_pInstance = new CineManager();
    }
    CineController::Create();
    CineCommandFactory::Create();
    CineEntityFactory::Create();
    RegisterBasicCineCommands();
    return s_pInstance;
}

// 0x005e4090 (PDB: 0x005e6dc0 / ?Destroy@CineManager@cdc@@SAXXZ)
void CineManager::Destroy()
{
    CineEntityFactory::Destroy();
    CineCommandFactory::Destroy();
    CineController::Destroy();
    if (s_pInstance != nullptr) {
        delete s_pInstance;
        s_pInstance = nullptr;
    }
}

// 0x005e3d90 (PDB: 0x005e6ac0 / ?FindCineData@CineManager@cdc@@QAEPAVCineData@2@PBD@Z)
CineData* CineManager::FindCineData(const char* name)
{
    for (uint32_t i = 0; i < m_cineDataList.size; ++i) {
        CineData* pData = m_cineDataList[i].Get();
        if (std::strcmp(pData->GetName(), name) == 0) {
            return pData;
        }
    }
    return nullptr;
}

// 0x005e40e0 (PDB: 0x005e6e10 / ?AddCineData@CineManager@cdc@@QAEXPAVCineData@2@@Z)
void CineManager::AddCineData(CineData* pCineData)
{
    if (pCineData == nullptr) {
        return;
    }
    if (CineData* pExisting = FindCineData(pCineData->GetName())) {
        RemoveCineData(pExisting);
    }
    RCPtr<CineData> ref(pCineData);
    m_cineDataList.push_back(ref);
}

// 0x005e4050 (PDB: 0x005e6d80 / ?RemoveCineData@CineManager@cdc@@QAEXPAVCineData@2@@Z)
void CineManager::RemoveCineData(CineData* pCineData)
{
    if (pCineData == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < m_cineDataList.size; ++i) {
        if (m_cineDataList[i].Get() == pCineData) {
            m_cineDataList.erase(m_cineDataList.begin() + i, m_cineDataList.begin() + i + 1);
            break;
        }
    }
}

} // namespace cdc
