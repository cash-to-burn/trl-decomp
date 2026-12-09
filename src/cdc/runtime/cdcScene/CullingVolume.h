#pragma once

#ifndef CDC_SCENE_CULLINGVOLUME_H
#define CDC_SCENE_CULLINGVOLUME_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace cdc {

class SceneCell;
struct RenderViewport;

// PDB TI: 0x1b78 / size: 0x20 (32 bytes)
struct alignas(16) CullingSphere {
    float m_radius;       // 0x00
    uint32_t m_pad04[3];  // 0x04
    Vector m_origin;      // 0x10

    // 0x00ece760 (PDB: 0x00ed1090 / ?Transform@CullingSphere@cdc@@QAEXABVMatrix@2@@Z)
    void Transform(const Matrix& mat)
    {
        const float x = m_origin.x;
        const float y = m_origin.y;
        const float z = m_origin.z;
        m_origin.x = mat.col0.x * x + mat.col1.x * y + mat.col2.x * z + mat.col3.x;
        m_origin.y = mat.col0.y * x + mat.col1.y * y + mat.col2.y * z + mat.col3.y;
        m_origin.z = mat.col0.z * x + mat.col1.z * y + mat.col2.z * z + mat.col3.z;
        m_origin.w = mat.col0.w * x + mat.col1.w * y + mat.col2.w * z + mat.col3.w;
    }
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

    // 0x00ecf2f0 (PDB: 0x00ed1be0 / ?Set@CullingCone@cdc@@QAEXABVVector@2@0M@Z)
    void Set(const Vector& p0, const Vector& p1, float radius)
    {
        m_origin = p0;
        m_dir.x = p1.x - p0.x;
        m_dir.y = p1.y - p0.y;
        m_dir.z = p1.z - p0.z;
        m_dir.w = p1.w - p0.w;
        m_radius = radius;

        const float lenSq = m_dir.x * m_dir.x + m_dir.y * m_dir.y + m_dir.z * m_dir.z;
        const float len = std::sqrt(lenSq);
        m_height = len;
        if (len > 0.0f) {
            const float invLen = 1.0f / len;
            m_dir.x *= invLen;
            m_dir.y *= invLen;
            m_dir.z *= invLen;
            m_dir.w *= invLen;
        }
    }

    // 0x00ece7b0 (PDB: 0x00ed10e0 / ?Transform@CullingCone@cdc@@QAEXABVMatrix@2@@Z)
    void Transform(const Matrix& mat)
    {
        const float ox = m_origin.x, oy = m_origin.y, oz = m_origin.z;
        m_origin.x = mat.col0.x * ox + mat.col1.x * oy + mat.col2.x * oz + mat.col3.x;
        m_origin.y = mat.col0.y * ox + mat.col1.y * oy + mat.col2.y * oz + mat.col3.y;
        m_origin.z = mat.col0.z * ox + mat.col1.z * oy + mat.col2.z * oz + mat.col3.z;
        m_origin.w = mat.col0.w * ox + mat.col1.w * oy + mat.col2.w * oz + mat.col3.w;

        const float dx = m_dir.x, dy = m_dir.y, dz = m_dir.z;
        m_dir.x = mat.col0.x * dx + mat.col1.x * dy + mat.col2.x * dz;
        m_dir.y = mat.col0.y * dx + mat.col1.y * dy + mat.col2.y * dz;
        m_dir.z = mat.col0.z * dx + mat.col1.z * dy + mat.col2.z * dz;
        m_dir.w = 0.0f;
    }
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

    // 0x00ecf2f0 (ICF with CullingCone::Set)
    void Set(const Vector& p0, const Vector& p1, float radius)
    {
        reinterpret_cast<CullingCone*>(this)->Set(p0, p1, radius);
    }

    // 0x00ece7b0 (ICF with CullingCone::Transform)
    void Transform(const Matrix& mat)
    {
        reinterpret_cast<CullingCone*>(this)->Transform(mat);
    }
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

    // 0x00ece8f0 (PDB: 0x00ed1220 / ?Translate@CullingBox@cdc@@QAEXABVVector@2@@Z)
    void Translate(const Vector& delta)
    {
        m_trans.col3.x += delta.x;
        m_trans.col3.y += delta.y;
        m_trans.col3.z += delta.z;
    }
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

// PDB TI: 0x1c12 / size: 0x20 (32 bytes)
struct alignas(16) CullingAABB {
    Vector m_center;      // 0x00
    Vector m_extents;     // 0x10

    // 0x00ed1820 (PDB: 0x00ed4150 / ?Set@CullingAABB@cdc@@QAEXABVVector@2@0@Z)
    void Set(const Vector& mins, const Vector& maxs)
    {
        m_center.x = (mins.x + maxs.x) * 0.5f;
        m_center.y = (mins.y + maxs.y) * 0.5f;
        m_center.z = (mins.z + maxs.z) * 0.5f;
        m_center.w = (mins.w + maxs.w) * 0.5f;
        m_extents.x = maxs.x - m_center.x;
        m_extents.y = maxs.y - m_center.y;
        m_extents.z = maxs.z - m_center.z;
        m_extents.w = maxs.w - m_center.w;
    }
};
static_assert(sizeof(CullingAABB) == 0x20, "cdc::CullingAABB size mismatch");
static_assert(offsetof(CullingAABB, m_center) == 0x00, "cdc::CullingAABB::m_center offset mismatch");
static_assert(offsetof(CullingAABB, m_extents) == 0x10, "cdc::CullingAABB::m_extents offset mismatch");

// PDB TI: 0x14b0 / size: 0x30 (48 bytes)
struct alignas(16) CullingFrustum {
    Vector m_eye;                   // 0x00
    bool m_perspective;             // 0x10
    uint8_t m_pad11[3];             // 0x11
    Array<CullingPlane> m_planes;   // 0x14
    Array<Vector> m_vertices;       // 0x20
    uint32_t m_pad2c;               // 0x2c

    // 0x00ed0830 (PDB: 0x00ed3160 / ??0CullingFrustum@cdc@@QAE@XZ)
    CullingFrustum()
        : m_perspective(true)
        , m_pad11{0, 0, 0}
        , m_planes()
        , m_vertices()
        , m_pad2c(0)
    {
        m_eye.x = 0.0f;
        m_eye.y = 0.0f;
        m_eye.z = 0.0f;
        m_eye.w = 0.0f;
    }

    // 0x005fbe70
    void Reserve(uint32_t numPlanes, uint32_t numVertices)
    {
        m_planes.reserve(numPlanes);
        m_vertices.reserve(numVertices);
    }

    // 0x005f93e0
    void GetMinMaxAlongAxis(float* outMin, float* outMax, const Vector& axis) const
    {
        if (m_vertices.size == 0) {
            *outMin = 0.0f;
            *outMax = 0.0f;
            return;
        }
        float minV = Dot3(axis, m_vertices[0]);
        float maxV = minV;
        for (uint32_t i = 1; i < m_vertices.size; ++i) {
            const float d = Dot3(axis, m_vertices[i]);
            if (d < minV) minV = d;
            if (d > maxV) maxV = d;
        }
        *outMin = minV;
        *outMax = maxV;
    }

    // 0x005f9340
    void Translate(const Vector& delta)
    {
        m_eye.x += delta.x;
        m_eye.y += delta.y;
        m_eye.z += delta.z;
        for (uint32_t i = 0; i < m_planes.size; ++i) {
            m_planes[i].m_distance += Dot3(m_planes[i].m_normal, delta);
        }
        for (uint32_t i = 0; i < m_vertices.size; ++i) {
            m_vertices[i].x += delta.x;
            m_vertices[i].y += delta.y;
            m_vertices[i].z += delta.z;
        }
    }

    // 0x005fbd70
    void Transform(const Matrix& mat)
    {
        const float ex = m_eye.x, ey = m_eye.y, ez = m_eye.z;
        m_eye.x = mat.col0.x * ex + mat.col1.x * ey + mat.col2.x * ez + mat.col3.x;
        m_eye.y = mat.col0.y * ex + mat.col1.y * ey + mat.col2.y * ez + mat.col3.y;
        m_eye.z = mat.col0.z * ex + mat.col1.z * ey + mat.col2.z * ez + mat.col3.z;
        for (uint32_t i = 0; i < m_vertices.size; ++i) {
            const float vx = m_vertices[i].x, vy = m_vertices[i].y, vz = m_vertices[i].z;
            m_vertices[i].x = mat.col0.x * vx + mat.col1.x * vy + mat.col2.x * vz + mat.col3.x;
            m_vertices[i].y = mat.col0.y * vx + mat.col1.y * vy + mat.col2.y * vz + mat.col3.y;
            m_vertices[i].z = mat.col0.z * vx + mat.col1.z * vy + mat.col2.z * vz + mat.col3.z;
        }
    }

    // 0x005fd000 (implemented in cdcRender/Culling/Primitives — Batch 15)
    void SetFromViewport(const RenderViewport& viewport);

    // 0x005fd0a0 (implemented in cdcRender/Culling/Primitives — Batch 15)
    void SetFromPortal(
        const Vector& eye,
        const Vector& negNormal,
        float nearDist,
        float farDist,
        const Vector* pVerts,
        uint32_t numVerts);

    // 0x005fd3b0 (clips portal polygon against parent frustum and builds clipped frustum)
    bool ClipByPortal(
        const CullingFrustum& parentFrustum,
        const Vector* pVerts,
        uint32_t numVerts);
};
static_assert(sizeof(CullingFrustum) == 0x30, "cdc::CullingFrustum size mismatch");
static_assert(offsetof(CullingFrustum, m_eye) == 0x00, "cdc::CullingFrustum::m_eye offset mismatch");
static_assert(offsetof(CullingFrustum, m_perspective) == 0x10, "cdc::CullingFrustum::m_perspective offset mismatch");
static_assert(offsetof(CullingFrustum, m_planes) == 0x14, "cdc::CullingFrustum::m_planes offset mismatch");
static_assert(offsetof(CullingFrustum, m_vertices) == 0x20, "cdc::CullingFrustum::m_vertices offset mismatch");

// PDB TI: 0x1afe / size: 0x30 (48 bytes)
struct CullingPolytope {
    Array<Vector> m_vertices;                  // 0x00
    Array<Vector> m_planeNormals;              // 0x0c
    Array<Pair<float, float>> m_planeBounds;   // 0x18
    Array<Vector> m_edges;                     // 0x24

    CullingPolytope() = default;

    // 0x00ecf740 (PDB: 0x00ed2050 / ??1CullingPolytope@cdc@@QAE@XZ)
    ~CullingPolytope() = default;

    // 0x005fbea0
    void Reserve(uint32_t numVerts, uint32_t numPlanes, uint32_t numEdges)
    {
        m_vertices.reserve(numVerts);
        m_planeNormals.reserve(numPlanes);
        m_planeBounds.reserve(numPlanes);
        m_edges.reserve(numEdges);
    }

    // 0x005f94b0
    void Translate(const Vector& delta)
    {
        for (uint32_t i = 0; i < m_vertices.size; ++i) {
            m_vertices[i].x += delta.x;
            m_vertices[i].y += delta.y;
            m_vertices[i].z += delta.z;
        }
        for (uint32_t i = 0; i < m_planeNormals.size && i < m_planeBounds.size; ++i) {
            const float d = Dot3(m_planeNormals[i], delta);
            m_planeBounds[i].first += d;
            m_planeBounds[i].second += d;
        }
    }

    // 0x005f9560
    void Transform(const Matrix& mat)
    {
        for (uint32_t i = 0; i < m_vertices.size; ++i) {
            const float vx = m_vertices[i].x, vy = m_vertices[i].y, vz = m_vertices[i].z;
            m_vertices[i].x = mat.col0.x * vx + mat.col1.x * vy + mat.col2.x * vz + mat.col3.x;
            m_vertices[i].y = mat.col0.y * vx + mat.col1.y * vy + mat.col2.y * vz + mat.col3.y;
            m_vertices[i].z = mat.col0.z * vx + mat.col1.z * vy + mat.col2.z * vz + mat.col3.z;
        }
    }

    // 0x005fd970 (builds shadow hull from frustum + light origin/direction)
    void CreateShadowHull(const CullingFrustum& frustum, const Vector& pointOrDir, bool isPerspective);
};
static_assert(sizeof(CullingPolytope) == 0x30, "cdc::CullingPolytope size mismatch");
static_assert(offsetof(CullingPolytope, m_vertices) == 0x00, "cdc::CullingPolytope::m_vertices offset mismatch");
static_assert(offsetof(CullingPolytope, m_planeNormals) == 0x0c, "cdc::CullingPolytope::m_planeNormals offset mismatch");
static_assert(offsetof(CullingPolytope, m_planeBounds) == 0x18, "cdc::CullingPolytope::m_planeBounds offset mismatch");
static_assert(offsetof(CullingPolytope, m_edges) == 0x24, "cdc::CullingPolytope::m_edges offset mismatch");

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
        kNothing = 8,
        kEverything = 9,
    };

    typedef void (*DestructorFn)(void*);

    // 0x00ece920 (PDB: 0x00ed1250 / ??0CullingMultiVolume@cdc@@QAE@XZ)
    CullingMultiVolume()
        : m_type(kSphere)
        , m_pDestructor(nullptr)
    {
        CullingSphere& s = AsSphereMutable();
        s.m_radius = 1.0f;
        s.m_origin.x = 0.0f;
        s.m_origin.y = 0.0f;
        s.m_origin.z = 0.0f;
        s.m_origin.w = 0.0f;
    }

    ~CullingMultiVolume()
    {
        DestroyCurrent();
    }

    void DestroyCurrent()
    {
        if (m_pDestructor != nullptr) {
            m_pDestructor(m_data);
            m_pDestructor = nullptr;
        }
    }

    // 0x00ece740 (PDB: 0x00ed1050 / ?SetEverything@CullingMultiVolume@cdc@@QAEXXZ)
    void SetEverything()
    {
        DestroyCurrent();
        m_type = kEverything;
    }

    void SetNothing()
    {
        DestroyCurrent();
        m_type = kNothing;
    }

    void Clear()
    {
        SetEverything();
    }

    // 0x00ece840 (PDB: 0x00ed1170 / ?SetSphere@CullingMultiVolume@cdc@@QAEXMABVVector@2@@Z)
    void SetSphere(float radius, const Vector& origin)
    {
        DestroyCurrent();
        m_type = kSphere;
        CullingSphere& s = AsSphereMutable();
        s.m_radius = radius;
        s.m_origin = origin;
    }

    // 0x00ecf3c0 (PDB: 0x00ed1cb0 / ?SetCone@CullingMultiVolume@cdc@@QAEXABVVector@2@0M@Z)
    void SetCone(const Vector& p0, const Vector& p1, float radius)
    {
        DestroyCurrent();
        m_type = kCone;
        AsConeMutable().Set(p0, p1, radius);
    }

    // 0x00ecf400 (PDB: 0x00ed1cf0 / ?SetCapsule@CullingMultiVolume@cdc@@QAEXABVVector@2@0M@Z)
    void SetCapsule(const Vector& p0, const Vector& p1, float radius)
    {
        DestroyCurrent();
        m_type = kCapsule;
        AsCapsuleMutable().Set(p0, p1, radius);
    }

    // 0x00ece9a0 (PDB: 0x00ed12d0 / ?SetBox@CullingMultiVolume@cdc@@QAEXABVVector@2@0@Z)
    void SetBox(const Vector& mins, const Vector& maxs)
    {
        DestroyCurrent();
        m_type = kBox;
        CullingBox& b = AsBoxMutable();
        b.m_mins = mins;
        b.m_maxs = maxs;
        b.m_trans.col0.x = 1.0f; b.m_trans.col0.y = 0.0f; b.m_trans.col0.z = 0.0f; b.m_trans.col0.w = 0.0f;
        b.m_trans.col1.x = 0.0f; b.m_trans.col1.y = 1.0f; b.m_trans.col1.z = 0.0f; b.m_trans.col1.w = 0.0f;
        b.m_trans.col2.x = 0.0f; b.m_trans.col2.y = 0.0f; b.m_trans.col2.z = 1.0f; b.m_trans.col2.w = 0.0f;
        b.m_trans.col3.x = 0.0f; b.m_trans.col3.y = 0.0f; b.m_trans.col3.z = 0.0f; b.m_trans.col3.w = 1.0f;
    }

    // 0x00ece890 (PDB: 0x00ed11c0 / ?Transform@CullingMultiVolume@cdc@@QAEXABVMatrix@2@@Z)
    void Transform(const Matrix& mat)
    {
        switch (m_type) {
        case kSphere:
            AsSphereMutable().Transform(mat);
            break;
        case kCone:
            AsConeMutable().Transform(mat);
            break;
        case kCapsule:
            AsCapsuleMutable().Transform(mat);
            break;
        case kBox: {
            CullingBox& b = AsBoxMutable();
            Matrix res;
            const Vector* cols[4] = { &b.m_trans.col0, &b.m_trans.col1, &b.m_trans.col2, &b.m_trans.col3 };
            Vector* outCols[4] = { &res.col0, &res.col1, &res.col2, &res.col3 };
            for (int c = 0; c < 4; ++c) {
                const Vector& v = *cols[c];
                outCols[c]->x = mat.col0.x * v.x + mat.col1.x * v.y + mat.col2.x * v.z + mat.col3.x * v.w;
                outCols[c]->y = mat.col0.y * v.x + mat.col1.y * v.y + mat.col2.y * v.z + mat.col3.y * v.w;
                outCols[c]->z = mat.col0.z * v.x + mat.col1.z * v.y + mat.col2.z * v.z + mat.col3.z * v.w;
                outCols[c]->w = mat.col0.w * v.x + mat.col1.w * v.y + mat.col2.w * v.z + mat.col3.w * v.w;
            }
            b.m_trans = res;
            break;
        }
        case kFrustum:
            AsFrustumMutable().Transform(mat);
            break;
        case kPolytope:
            AsPolytopeMutable().Transform(mat);
            break;
        default:
            break;
        }
    }

    // 0x00ecea10 (PDB: 0x00ed1340 / ?Translate@CullingMultiVolume@cdc@@QAEXABVVector@2@@Z)
    void Translate(const Vector& delta)
    {
        switch (m_type) {
        case kSphere: {
            CullingSphere& s = AsSphereMutable();
            s.m_origin.x += delta.x;
            s.m_origin.y += delta.y;
            s.m_origin.z += delta.z;
            s.m_origin.w += delta.w;
            break;
        }
        case kCone: {
            CullingCone& c = AsConeMutable();
            c.m_origin.x += delta.x;
            c.m_origin.y += delta.y;
            c.m_origin.z += delta.z;
            c.m_origin.w += delta.w;
            break;
        }
        case kCapsule: {
            CullingCapsule& cap = AsCapsuleMutable();
            cap.m_origin.x += delta.x;
            cap.m_origin.y += delta.y;
            cap.m_origin.z += delta.z;
            cap.m_origin.w += delta.w;
            break;
        }
        case kBox:
            AsBoxMutable().Translate(delta);
            break;
        case kFrustum:
            AsFrustumMutable().Translate(delta);
            break;
        case kPolytope:
            AsPolytopeMutable().Translate(delta);
            break;
        default:
            break;
        }
    }

    uint32_t GetType() const { return m_type; }

    const CullingSphere& AsSphere() const { return *reinterpret_cast<const CullingSphere*>(m_data); }
    const CullingCone& AsCone() const { return *reinterpret_cast<const CullingCone*>(m_data); }
    const CullingCapsule& AsCapsule() const { return *reinterpret_cast<const CullingCapsule*>(m_data); }
    const CullingBox& AsBox() const { return *reinterpret_cast<const CullingBox*>(m_data); }
    const CullingFrustum& AsFrustum() const { return *reinterpret_cast<const CullingFrustum*>(m_data); }
    const CullingPolytope& AsPolytope() const { return *reinterpret_cast<const CullingPolytope*>(m_data); }

    CullingSphere& AsSphereMutable() { return *reinterpret_cast<CullingSphere*>(m_data); }
    CullingCone& AsConeMutable() { return *reinterpret_cast<CullingCone*>(m_data); }
    CullingCapsule& AsCapsuleMutable() { return *reinterpret_cast<CullingCapsule*>(m_data); }
    CullingBox& AsBoxMutable() { return *reinterpret_cast<CullingBox*>(m_data); }
    CullingFrustum& AsFrustumMutable() { return *reinterpret_cast<CullingFrustum*>(m_data); }
    CullingPolytope& AsPolytopeMutable() { return *reinterpret_cast<CullingPolytope*>(m_data); }

    alignas(16) uint8_t m_data[0x60];  // 0x00
    uint32_t m_type;                   // 0x60
    DestructorFn m_pDestructor;        // 0x64
    uint32_t m_pad68[2];               // 0x68
};
static_assert(sizeof(CullingMultiVolume) == 0x70, "cdc::CullingMultiVolume size mismatch");
static_assert(offsetof(CullingMultiVolume, m_data) == 0x00, "cdc::CullingMultiVolume::m_data offset mismatch");
static_assert(offsetof(CullingMultiVolume, m_type) == 0x60, "cdc::CullingMultiVolume::m_type offset mismatch");
static_assert(offsetof(CullingMultiVolume, m_pDestructor) == 0x64, "cdc::CullingMultiVolume::m_pDestructor offset mismatch");

// PDB TI: 0x17f6 / size: 0xa0 (160 bytes)
struct alignas(16) ScenePortal {
    Vector* m_pVertices;     // 0x00
    uint32_t m_numVertices;  // 0x04
    SceneCell* m_pToCell;    // 0x08
    uint32_t m_pad0c;        // 0x0c
    CullingPlane m_plane;    // 0x10 (0x20 bytes)
    CullingBox m_bbox;       // 0x30 (0x60 bytes)
    bool m_traversing;       // 0x90
    uint8_t m_pad91[0x0f];   // 0x91..0x9f
};
static_assert(sizeof(ScenePortal) == 0xa0, "cdc::ScenePortal size mismatch");
static_assert(offsetof(ScenePortal, m_plane) == 0x10, "cdc::ScenePortal::m_plane offset mismatch");
static_assert(offsetof(ScenePortal, m_bbox) == 0x30, "cdc::ScenePortal::m_bbox offset mismatch");
static_assert(offsetof(ScenePortal, m_traversing) == 0x90, "cdc::ScenePortal::m_traversing offset mismatch");

// ---------------------------------------------------------------------------
// Intersection helpers (retail-verified from Light.obj & Scene.obj)
// ---------------------------------------------------------------------------

// 0x00ecf230 (PDB: 0x00ed1b30 / ?Intersects@cdc@@YA_NABVCullingSphere@1@ABVVector@1@@Z)
inline bool Intersects(const CullingSphere& sphere, const Vector& point)
{
    const float dx = sphere.m_origin.x - point.x;
    const float dy = sphere.m_origin.y - point.y;
    const float dz = sphere.m_origin.z - point.z;
    const float distSq = dx * dx + dy * dy + dz * dz;
    return distSq < (sphere.m_radius * sphere.m_radius);
}

// 0x00ecf440 (PDB: 0x00ed1d30 / ?Intersects@cdc@@YA_NABVCullingFrustum@1@ABVVector@1@@Z)
inline bool Intersects(const CullingFrustum& frustum, const Vector& point)
{
    for (uint32_t i = 0; i < frustum.m_planes.size; ++i) {
        const CullingPlane& plane = frustum.m_planes[i];
        const float d = Dot3(plane.m_normal, point) - plane.m_distance;
        if (d > 0.0f) {
            return false;
        }
    }
    return true;
}

// 0x00ecf600 (PDB: 0x00ed1f10 / ?Intersects@cdc@@YA_NABVCullingBox@1@ABVVector@1@@Z)
bool Intersects(const CullingBox& box, const Vector& point);

// 0x00ecf6c0 (PDB: 0x00ed1fd0 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVVector@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const Vector& point);

// 0x00ecf4b0 (PDB: 0x00ed1da0 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVCullingBox@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const CullingBox& box);

// 0x00ed03d0 (PDB: 0x00ed2d00 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVCullingSphere@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const CullingSphere& sphere);

// 0x00ed0470 (PDB: 0x00ed2da0 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVCullingCone@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const CullingCone& cone);

// 0x00ed04d0 (PDB: 0x00ed2e00 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVCullingCapsule@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const CullingCapsule& capsule);

// 0x00ed0530 (PDB: 0x00ed2e60 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVCullingFrustum@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const CullingFrustum& frustum);

// 0x00ed05b0 (PDB: 0x00ed2ee0 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@ABVCullingPolytope@1@@Z)
bool Intersects(const CullingMultiVolume& vol, const CullingPolytope& polytope);

// 0x00ed0610 (PDB: 0x00ed2f40 / ?Intersects@cdc@@YA_NABVCullingMultiVolume@1@0@Z)
bool Intersects(const CullingMultiVolume& a, const CullingMultiVolume& b);

// 0x005fa0f0 (frustum vs frustum intersection)
bool Intersects(const CullingFrustum& a, const CullingFrustum& b);

// 0x005fa510 (frustum vs AABB: 0 = outside, 1 = intersects, 2 = completely inside)
uint32_t Intersects(const CullingFrustum& frustum, const CullingAABB& aabb);

// 0x005fb300 (polytope vs AABB: 0 = outside, 1 = intersects, 2 = completely inside)
uint32_t Intersects(const CullingPolytope& polytope, const CullingAABB& aabb);

// 0x00ed1a20 (PDB: 0x00ed4350 / ?Intersects@cdc@@YA?AW4CullingResult@1@ABVCullingMultiVolume@1@ABVCullingAABB@1@@Z)
uint32_t Intersects(const CullingMultiVolume& vol, const CullingAABB& aabb);

} // namespace cdc

#endif // CDC_SCENE_CULLINGVOLUME_H
