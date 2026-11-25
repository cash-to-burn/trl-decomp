#include "game/BGObjectDrawable.h"

// PDB: 0x005c3180
BGObjectDrawable::BGObjectDrawable(BGInstance* bgInstance)
    : m_bgInstance(bgInstance)
    , m_sceneEntity(nullptr)
{
}

// PDB: 0x005c3100
void BGObjectDrawable::OnEntityRelease()
{
    m_sceneEntity = nullptr;
}

// PDB: 0x005c3110
bool BGObjectDrawable::GetBoundingSphere(cdc::Vector3* center, float* radius) const
{
    if (!m_bgInstance) {
        return false;
    }
    if (center) {
        center->x = 0.0f;
        center->y = 0.0f;
        center->z = 0.0f;
        center->w = 1.0f;
    }
    if (radius) {
        *radius = 100.0f;
    }
    return true;
}

// PDB: 0x004c3790
bool BGObjectDrawable::GetBoundingBox(cdc::Vector3* minOut, cdc::Vector3* maxOut) const
{
    (void)minOut;
    (void)maxOut;
    return false;
}

// PDB: 0x005c3140
uint32_t BGObjectDrawable::GetLightMask() const
{
    return 0xFFFFFFFFu;
}

// PDB: 0x005c3150
int BGObjectDrawable::GetLightingMode() const
{
    return 0;
}

// PDB: 0x0055d060
void BGObjectDrawable::DrawToProjector(void* projector)
{
    (void)projector;
}

// PDB: 0x0055d060
void BGObjectDrawable::DrawWithProjector(void* projector)
{
    (void)projector;
}

// PDB: 0x005c3160
void BGObjectDrawable::KillSCI()
{
    m_sceneEntity = nullptr;
}

// PDB: 0x005c31e0
void BGObjectDrawable::Draw(const cdc::Matrix* viewMatrix, uint32_t flags)
{
    (void)viewMatrix;
    (void)flags;
    if (!m_bgInstance) {
        return;
    }
}
