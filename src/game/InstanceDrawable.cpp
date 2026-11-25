#include "game/InstanceDrawable.h"

#include "game/instance.h"

// PDB: 0x005c33e0
InstanceDrawable::InstanceDrawable(Instance* instance)
    : m_instance(instance)
    , m_sceneEntity(nullptr)
    , m_flags(0)
{
}

// PDB: 0x005c3100
void InstanceDrawable::OnEntityRelease()
{
    m_sceneEntity = nullptr;
}

// PDB: 0x005c3160
void InstanceDrawable::KillSCI()
{
    m_sceneEntity = nullptr;
}

// PDB: 0x005c3360
bool InstanceDrawable::GetBoundingSphere(cdc::Vector3* center, float* radius) const
{
    if (!m_instance) {
        return false;
    }
    if (center) {
        *center = m_instance->position;
    }
    if (radius) {
        *radius = 128.0f;
    }
    return true;
}

// PDB: 0x005c36d0
bool InstanceDrawable::GetBoundingBox(cdc::Vector3* minOut, cdc::Vector3* maxOut) const
{
    if (!m_instance) {
        return false;
    }
    if (minOut) {
        minOut->x = m_instance->position.x - 64.0f;
        minOut->y = m_instance->position.y - 64.0f;
        minOut->z = m_instance->position.z - 64.0f;
        minOut->w = 1.0f;
    }
    if (maxOut) {
        maxOut->x = m_instance->position.x + 64.0f;
        maxOut->y = m_instance->position.y + 64.0f;
        maxOut->z = m_instance->position.z + 64.0f;
        maxOut->w = 1.0f;
    }
    return true;
}

// PDB: 0x005c33b0
uint32_t InstanceDrawable::GetLightMask() const
{
    return 0xFFFFFFFFu;
}

// PDB: 0x005c33d0
int InstanceDrawable::GetLightingMode() const
{
    return 0;
}

// PDB: 0x0055d060
void InstanceDrawable::DrawToProjector(void* projector)
{
    (void)projector;
}

// PDB: 0x0055d060
void InstanceDrawable::DrawWithProjector(void* projector)
{
    (void)projector;
}

// PDB: 0x005c3900
void InstanceDrawable::Draw(const cdc::Matrix* viewMatrix, uint32_t flags)
{
    (void)viewMatrix;
    (void)flags;
    if (!m_instance) {
        return;
    }
}

// PDB: 0x005c3d20
void InstanceDrawable::DrawShadow()
{
    if (!m_instance) {
        return;
    }
}
