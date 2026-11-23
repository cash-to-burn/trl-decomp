#include "cdc/runtime/cdcCine/CineEntity.h"
#include <cstring>

namespace cdc {

template <>
const char* CineEntityCreator<CineCamera>::s_name = "CineCamera"; // 0x00f1848c -> "CineCamera" (0x00f0756c)

CineEntityFactory* CineEntityFactory::s_pInstance = nullptr;      // 0x0115f9e0

// 0x005e26b0 (PDB: 0x005e53e0 / ??0EditCineEntity@cdc@@QAE@XZ)
EditCineEntity::EditCineEntity()
{
    m_position = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_rotation.SetZero();
}

// 0x00459230 (PDB: 0x0045a8b0 / ?SetPosition@EditCineEntity@cdc@@UAEXABVVector3@2@@Z)
void EditCineEntity::SetPosition(const Vector3& pos)
{
    m_position = pos;
}

// 0x005e2710 (PDB: 0x005e5440 / ?GetPosition@EditCineEntity@cdc@@UBE?AVVector3@2@XZ)
Vector3 EditCineEntity::GetPosition() const
{
    return m_position;
}

// 0x005e2740 (PDB: 0x005e5470 / ?SetRotation@EditCineEntity@cdc@@UAEXABVEuler@2@@Z)
void EditCineEntity::SetRotation(const Euler& rot)
{
    m_rotation = rot;
}

// PDB: 0x005e5490 / ?GetRotation@EditCineEntity@cdc@@UBE?AVEuler@2@XZ (SecuROM thunk at 0x00509e30)
Euler EditCineEntity::GetRotation() const
{
    return m_rotation;
}

// 0x005e2760 (PDB: 0x005e54e0 / ??0CineCamera@cdc@@QAE@XZ)
CineCamera::CineCamera()
    : EditCineEntity()
    , m_fov(kDefaultFOV)
{
}

// 0x005e27a0 (PDB: 0x005e5500 / ?GetName@CineCamera@cdc@@UBEPBDXZ)
const char* CineCamera::GetName() const
{
    return CineEntityCreator<CineCamera>::s_name;
}

// 0x005e27b0 (PDB: 0x005e5510 / ?Create@CineEntityFactory@cdc@@SAPAV12@XZ)
CineEntityFactory* CineEntityFactory::Create()
{
    s_pInstance = new CineEntityFactory();
    return s_pInstance;
}

// 0x005e2860 (PDB: 0x005e55c0 / ?Destroy@CineEntityFactory@cdc@@SAXXZ)
void CineEntityFactory::Destroy()
{
    if (s_pInstance != nullptr) {
        delete s_pInstance;
        s_pInstance = nullptr;
    }
}

// 0x005e2800 (PDB: 0x005e5560 / ?CreateCineEntityByName@CineEntityFactory@cdc@@QAEPAVCineEntity@2@PBD@Z)
CineEntity* CineEntityFactory::CreateCineEntityByName(const char* name)
{
    for (uint32_t i = 0; i < m_entries.size; ++i) {
        if (std::strcmp(m_entries[i].m_pEntityName, name) == 0) {
            return m_entries[i].m_pCreateFunction();
        }
    }
    return nullptr;
}

void CineEntityFactory::AddEntry(const char* name, CineEntity* (*createFn)())
{
    CineEntityEntry entry;
    entry.m_pEntityName = name;
    entry.m_pCreateFunction = createFn;
    m_entries.push_back(entry);
}

} // namespace cdc
