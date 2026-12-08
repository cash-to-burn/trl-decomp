#include "game/BGObjectDrawable.h"

#include <cstdint>
#include <cstring>

namespace {

// Minimal COM/virtual-table dispatch helpers matching retail cdc::RenderModelInstance,
// cdc::RenderMesh, cdc::ShadowCasterInstance, and cdc::ISceneLight vtable layouts.
inline void* GetVtblSlot(const void* obj, std::size_t byteOffset)
{
    void* const* vtbl = *reinterpret_cast<void* const* const*>(obj);
    return vtbl[byteOffset / sizeof(void*)];
}

inline void ReleaseSCI(void* sci)
{
    using ReleaseFn = void(__thiscall*)(void*);
    reinterpret_cast<ReleaseFn>(GetVtblSlot(sci, 0x00))(sci);
}

inline void* RMIGetRenderMesh(void* rmi)
{
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x10))(rmi);
}

inline void* RMICreateShadowCasterInstance(void* rmi)
{
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x0c))(rmi);
}

inline void RMIDraw(void* rmi, const cdc::Matrix* mat)
{
    using Fn = void(__thiscall*)(void*, const cdc::Matrix*);
    reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x78))(rmi, mat);
}

inline int MeshHasShadowGeometry(void* mesh)
{
    using Fn = int(__thiscall*)(void*);
    return reinterpret_cast<Fn>(GetVtblSlot(mesh, 0x24))(mesh);
}

inline void SCISetTransform(void* sci, const cdc::Matrix* mat)
{
    using Fn = void(__thiscall*)(void*, const cdc::Matrix*);
    reinterpret_cast<Fn>(GetVtblSlot(sci, 0x0c))(sci, mat);
}

inline void* SceneLightGetShadowRenderer(const cdc::ISceneLight* light)
{
    using Fn = void*(__thiscall*)(const cdc::ISceneLight*);
    return reinterpret_cast<Fn>(GetVtblSlot(light, 0x40))(light);
}

inline void ShadowRendererAddCaster(void* renderer, void* sci)
{
    using Fn = void(__thiscall*)(void*, void*);
    reinterpret_cast<Fn>(GetVtblSlot(renderer, 0x24))(renderer, sci);
}

inline cdc::Matrix BuildBGWorldMatrix(const BGInstance* bgInst)
{
    const auto* raw = reinterpret_cast<const uint8_t*>(bgInst);
    cdc::Matrix worldMat;
    std::memcpy(&worldMat, raw + 0x40, sizeof(cdc::Matrix));

    const auto* bgObj = *reinterpret_cast<const uint8_t* const*>(raw + 0xc0);
    const auto* objOffset = reinterpret_cast<const cdc::Vector*>(bgObj + 0x10);
    const cdc::Vector3 negOffset = cdc::Vector3::Make(-objOffset->x, -objOffset->y, -objOffset->z);
    const cdc::Vector3 trans = worldMat * negOffset;
    worldMat.SetTrans(trans);
    return worldMat;
}

} // namespace

// Retail: 0x005c09e0 | PDB: 0x005c3180
BGObjectDrawable::BGObjectDrawable(BGInstance* bgInstance)
    : m_bgInstance(bgInstance)
    , m_sci(nullptr)
{
}

// Retail: 0x005c0a00 | PDB: 0x005c31a0
BGObjectDrawable::~BGObjectDrawable()
{
    KillSCI();
}

// Retail: 0x005c0c20 | PDB: 0x005c3100
void BGObjectDrawable::OnEntityRelease()
{
    delete this;
}

// Retail: 0x005c0970 | PDB: 0x005c3110
bool BGObjectDrawable::GetBoundingSphere(cdc::Vector* center, float* radius) const
{
    center->x = 0.0f;
    center->y = 0.0f;
    center->z = 0.0f;
    center->w = 0.0f;

    const auto* raw = reinterpret_cast<const uint8_t*>(m_bgInstance);
    *radius = *reinterpret_cast<const float*>(raw + 0xd0);
    return true;
}

// Retail: 0x005e2a40 | PDB: 0x004c3790
bool BGObjectDrawable::GetBoundingBox(cdc::Vector* minOut, cdc::Vector* maxOut) const
{
    (void)minOut;
    (void)maxOut;
    return false;
}

// Retail: 0x005c09b0 | PDB: 0x005c3150
uint32_t BGObjectDrawable::GetLightingMode() const
{
    return 0x40u;
}

// Retail: 0x005c09a0 | PDB: 0x005c3140
uint32_t BGObjectDrawable::GetLightMask() const
{
    return 2u;
}

// Retail: 0x005c09c0 | PDB: 0x005c3160
void BGObjectDrawable::KillSCI()
{
    if (m_sci != nullptr) {
        ReleaseSCI(m_sci);
        m_sci = nullptr;
    }
}

// Retail: 0x005c0a40 | PDB: 0x005c31e0
void BGObjectDrawable::Draw(const cdc::Matrix& mat, bool flag)
{
    (void)mat;
    (void)flag;

    const auto* raw = reinterpret_cast<const uint8_t*>(m_bgInstance);
    if ((raw[0xd6] & 1u) != 0u) {
        return;
    }

    const auto* bgObj = *reinterpret_cast<const uint8_t* const*>(raw + 0xc0);
    void* rmi = *reinterpret_cast<void* const*>(bgObj + 0x5c);
    if (rmi == nullptr) {
        return;
    }

    if (m_sci == nullptr) {
        void* mesh = RMIGetRenderMesh(rmi);
        if (MeshHasShadowGeometry(mesh) != 0) {
            m_sci = RMICreateShadowCasterInstance(rmi);
        }
    }

    const cdc::Matrix worldMat = BuildBGWorldMatrix(m_bgInstance);
    RMIDraw(rmi, &worldMat);
}

// Retail: 0x005c0b00 | PDB: 0x005c32a0
void BGObjectDrawable::DrawShadow(const cdc::Matrix& mat, const cdc::ISceneLight& light, bool b1, bool b2)
{
    (void)mat;
    (void)b1;
    (void)b2;

    if (m_sci == nullptr) {
        return;
    }

    const auto* raw = reinterpret_cast<const uint8_t*>(m_bgInstance);
    if ((raw[0xd6] & 1u) != 0u) {
        return;
    }

    const auto* bgObj = *reinterpret_cast<const uint8_t* const*>(raw + 0xc0);
    void* rmi = *reinterpret_cast<void* const*>(bgObj + 0x5c);
    if (rmi == nullptr) {
        return;
    }

    const cdc::Matrix worldMat = BuildBGWorldMatrix(m_bgInstance);
    SCISetTransform(m_sci, &worldMat);

    void* shadowRenderer = SceneLightGetShadowRenderer(&light);
    ShadowRendererAddCaster(shadowRenderer, m_sci);
}

// Retail: 0x004693a0 | PDB: 0x0055d060
void BGObjectDrawable::DrawToProjector(const cdc::Matrix& mat, bool flag)
{
    (void)mat;
    (void)flag;
}

// Retail: 0x004693a0 | PDB: 0x0055d060
void BGObjectDrawable::DrawWithProjector(const cdc::Matrix& mat, bool flag)
{
    (void)mat;
    (void)flag;
}
