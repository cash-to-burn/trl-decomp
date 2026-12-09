#pragma once

#ifndef CDC_SCENE_CULLINGVOLUME_H
#define CDC_SCENE_CULLINGVOLUME_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

// PDB TI: 0x1b78 / size: 0x20 (32 bytes)
struct alignas(16) CullingSphere {
    float m_radius;       // 0x00
    uint32_t m_pad04[3];  // 0x04
    Vector m_origin;      // 0x10
};
static_assert(sizeof(CullingSphere) == 0x20, "cdc::CullingSphere size mismatch");
static_assert(offsetof(CullingSphere, m_radius) == 0x00, "cdc::CullingSphere::m_radius offset mismatch");
static_assert(offsetof(CullingSphere, m_origin) == 0x10, "cdc::CullingSphere::m_origin offset mismatch");

// PDB TI: 0x1c4d / size: 0x30 (48 bytes)
struct alignas(16) CullingCone {
    Vector m_origin;      // 0x00
    Vector m_dir;         // 0x10
    float m_radius;       // 0x20
    float m_height;       // 0x24
    uint32_t m_pad28[2];  // 0x28
};
static_assert(sizeof(CullingCone) == 0x30, "cdc::CullingCone size mismatch");
static_assert(offsetof(CullingCone, m_origin) == 0x00, "cdc::CullingCone::m_origin offset mismatch");
static_assert(offsetof(CullingCone, m_dir) == 0x10, "cdc::CullingCone::m_dir offset mismatch");
static_assert(offsetof(CullingCone, m_radius) == 0x20, "cdc::CullingCone::m_radius offset mismatch");
static_assert(offsetof(CullingCone, m_height) == 0x24, "cdc::CullingCone::m_height offset mismatch");

// PDB TI: 0x1981 / size: 0x30 (48 bytes)
struct alignas(16) CullingCapsule {
    Vector m_origin;      // 0x00
    Vector m_dir;         // 0x10
    float m_radius;       // 0x20
    float m_height;       // 0x24
    uint32_t m_pad28[2];  // 0x28
};
static_assert(sizeof(CullingCapsule) == 0x30, "cdc::CullingCapsule size mismatch");
static_assert(offsetof(CullingCapsule, m_origin) == 0x00, "cdc::CullingCapsule::m_origin offset mismatch");
static_assert(offsetof(CullingCapsule, m_dir) == 0x10, "cdc::CullingCapsule::m_dir offset mismatch");
static_assert(offsetof(CullingCapsule, m_radius) == 0x20, "cdc::CullingCapsule::m_radius offset mismatch");
static_assert(offsetof(CullingCapsule, m_height) == 0x24, "cdc::CullingCapsule::m_height offset mismatch");

// PDB TI: 0x1bc9 / size: 0x60 (96 bytes)
struct alignas(16) CullingBox {
    Vector m_mins;        // 0x00
    Vector m_maxs;        // 0x10
    Matrix m_trans;       // 0x20
};
static_assert(sizeof(CullingBox) == 0x60, "cdc::CullingBox size mismatch");
static_assert(offsetof(CullingBox, m_mins) == 0x00, "cdc::CullingBox::m_mins offset mismatch");
static_assert(offsetof(CullingBox, m_maxs) == 0x10, "cdc::CullingBox::m_maxs offset mismatch");
static_assert(offsetof(CullingBox, m_trans) == 0x20, "cdc::CullingBox::m_trans offset mismatch");

// PDB TI: 0x15fe / size: 0x20 (32 bytes)
struct alignas(16) CullingPlane {
    Vector m_normal;      // 0x00
    float m_distance;     // 0x10
    uint32_t m_pad14[3];  // 0x14
};
static_assert(sizeof(CullingPlane) == 0x20, "cdc::CullingPlane size mismatch");
static_assert(offsetof(CullingPlane, m_normal) == 0x00, "cdc::CullingPlane::m_normal offset mismatch");
static_assert(offsetof(CullingPlane, m_distance) == 0x10, "cdc::CullingPlane::m_distance offset mismatch");

// PDB TI: 0x1437 / size: 0x70 (112 bytes)
class alignas(16) CullingMultiVolume {
public:
    enum Type : uint32_t {
        kSphere = 0,
        kCone = 1,
        kPreparedCone = 2,
        kCapsule = 3,
        kPreparedCapsule = 4,
        kBox = 5,
        kFrustum = 6,
        kPolytope = 7,
        kEmpty = 9,
    };

    typedef void (*DestructorFn)(void*);

    // 0x00ece920
    CullingMultiVolume()
        : m_type(kEmpty)
        , m_pDestructor(nullptr)
    {
    }

    ~CullingMultiVolume()
    {
        Clear();
    }

    void Clear()
    {
        if (m_pDestructor != nullptr) {
            m_pDestructor(m_data);
            m_pDestructor = nullptr;
        }
        m_type = kEmpty;
    }

    uint32_t GetType() const { return m_type; }

    const CullingSphere& AsSphere() const
    {
        return *reinterpret_cast<const CullingSphere*>(m_data);
    }

    const CullingCone& AsCone() const
    {
        return *reinterpret_cast<const CullingCone*>(m_data);
    }

    const CullingCapsule& AsCapsule() const
    {
        return *reinterpret_cast<const CullingCapsule*>(m_data);
    }

    const CullingBox& AsBox() const
    {
        return *reinterpret_cast<const CullingBox*>(m_data);
    }

    alignas(16) uint8_t m_data[0x60];  // 0x00
    uint32_t m_type;                   // 0x60
    DestructorFn m_pDestructor;        // 0x64
    uint32_t m_pad68[2];               // 0x68
};
static_assert(sizeof(CullingMultiVolume) == 0x70, "cdc::CullingMultiVolume size mismatch");
static_assert(offsetof(CullingMultiVolume, m_data) == 0x00, "cdc::CullingMultiVolume::m_data offset mismatch");
static_assert(offsetof(CullingMultiVolume, m_type) == 0x60, "cdc::CullingMultiVolume::m_type offset mismatch");
static_assert(offsetof(CullingMultiVolume, m_pDestructor) == 0x64, "cdc::CullingMultiVolume::m_pDestructor offset mismatch");

} // namespace cdc

#endif // CDC_SCENE_CULLINGVOLUME_H
