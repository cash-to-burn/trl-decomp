#include "game/pc/D3D/pcbgobject.h"

#include "game/pc/D3D/isse.h"
#include "game/pc/transform.h"

#include <cmath>
#include <cstdint>

namespace {

struct BGEnvMappedVertex {
    int16_t* uvPtr; // +0x00
    float nx;       // +0x04
    float ny;       // +0x08
    float nz;       // +0x0c
};
static_assert(sizeof(BGEnvMappedVertex) == 0x10, "BGEnvMappedVertex size mismatch");

struct BGEyeRefEnvMappedVertex {
    int16_t* uvPtr; // +0x00
    float nx;       // +0x04
    float ny;       // +0x08
    float nz;       // +0x0c
    int16_t vx;     // +0x10
    int16_t vy;     // +0x12
    int16_t vz;     // +0x14
    int16_t pad;    // +0x16
};
static_assert(sizeof(BGEyeRefEnvMappedVertex) == 0x18, "BGEyeRefEnvMappedVertex size mismatch");

// Retail dynamic light entry layout at 0x010e4c60 (stride 0x64).
struct RetailDynamicLight {
    float x;            // +0x00
    float y;            // +0x04
    float z;            // +0x08
    float radius;       // +0x0c
    float r;            // +0x10
    float g;            // +0x14
    float b;            // +0x18
    int active;         // +0x1c
    uint8_t rest[0x44]; // +0x20..0x63
};
static_assert(sizeof(RetailDynamicLight) == 0x64, "RetailDynamicLight size mismatch");

static inline cdc::Vector MulMatrixVec4(const cdc::Matrix& m, const cdc::Vector& v)
{
    cdc::Vector out;
    out.x = m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z + m.col3.x * v.w;
    out.y = m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z + m.col3.y * v.w;
    out.z = m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z + m.col3.z * v.w;
    out.w = m.col0.w * v.x + m.col1.w * v.y + m.col2.w * v.z + m.col3.w * v.w;
    return out;
}

static inline cdc::Vector3 MulMatrixPoint3(const cdc::Matrix& m, const cdc::Vector3& p)
{
    cdc::Vector3 out;
    out.x = m.col0.x * p.x + m.col1.x * p.y + m.col2.x * p.z + m.col3.x;
    out.y = m.col0.y * p.x + m.col1.y * p.y + m.col2.y * p.z + m.col3.y;
    out.z = m.col0.z * p.x + m.col1.z * p.y + m.col2.z * p.z + m.col3.z;
    out.w = 0.0f;
    return out;
}

static inline cdc::Vector3 MulMatrixDir3(const cdc::Matrix& m, const cdc::Vector3& d)
{
    cdc::Vector3 out;
    out.x = m.col0.x * d.x + m.col1.x * d.y + m.col2.x * d.z;
    out.y = m.col0.y * d.x + m.col1.y * d.y + m.col2.y * d.z;
    out.z = m.col0.z * d.x + m.col1.z * d.y + m.col2.z * d.z;
    out.w = 0.0f;
    return out;
}

static inline cdc::Matrix MulMatrix(const cdc::Matrix& a, const cdc::Matrix& b)
{
    cdc::Matrix out;
    const float* ma = &a.col0.x;
    const float* mb = &b.col0.x;
    float* mo = &out.col0.x;
    for (int col = 0; col < 4; ++col) {
        const float bx = mb[col * 4 + 0];
        const float by = mb[col * 4 + 1];
        const float bz = mb[col * 4 + 2];
        const float bw = mb[col * 4 + 3];
        mo[col * 4 + 0] = ma[0] * bx + ma[4] * by + ma[8]  * bz + ma[12] * bw;
        mo[col * 4 + 1] = ma[1] * bx + ma[5] * by + ma[9]  * bz + ma[13] * bw;
        mo[col * 4 + 2] = ma[2] * bx + ma[6] * by + ma[10] * bz + ma[14] * bw;
        mo[col * 4 + 3] = ma[3] * bx + ma[7] * by + ma[11] * bz + ma[15] * bw;
    }
    return out;
}

static inline cdc::Matrix OrthonormalInvert(const cdc::Matrix& m)
{
    cdc::Matrix inv;
    inv.col0.x = m.col0.x; inv.col0.y = m.col1.x; inv.col0.z = m.col2.x; inv.col0.w = 0.0f;
    inv.col1.x = m.col0.y; inv.col1.y = m.col1.y; inv.col1.z = m.col2.y; inv.col1.w = 0.0f;
    inv.col2.x = m.col0.z; inv.col2.y = m.col1.z; inv.col2.z = m.col2.z; inv.col2.w = 0.0f;
    inv.col3.x = -(m.col3.x * m.col0.x + m.col3.y * m.col0.y + m.col3.z * m.col0.z);
    inv.col3.y = -(m.col3.x * m.col1.x + m.col3.y * m.col1.y + m.col3.z * m.col1.z);
    inv.col3.z = -(m.col3.x * m.col2.x + m.col3.y * m.col2.y + m.col3.z * m.col2.z);
    inv.col3.w = 1.0f;
    return inv;
}

#ifdef TRL_USE_RETAIL_GLOBALS
static inline const uint8_t* g_shadowTracker()
{
    return *reinterpret_cast<const uint8_t* const*>(0x010c092cu);
}
static inline const RetailDynamicLight* g_dynamicLights()
{
    return reinterpret_cast<const RetailDynamicLight*>(0x010e4c60u);
}
static inline const uint8_t* g_deviceManager()
{
    return *reinterpret_cast<const uint8_t* const*>(0x01392d58u);
}
static inline int g_isNextGen()
{
    return *reinterpret_cast<const int*>(0x01002428u);
}
static inline const cdc::Matrix& g_cameraWCTransform()
{
    return *reinterpret_cast<const cdc::Matrix*>(0x010fc6c0u);
}
static inline const cdc::Vector* g_windDisplacement()
{
    return reinterpret_cast<const cdc::Vector*>(0x010fa1c0u);
}
static inline int g_debugUntextured()
{
    return *reinterpret_cast<const int*>(0x01075b10u);
}
static inline int g_debugWireframe()
{
    return *reinterpret_cast<const int*>(0x01075b14u);
}

static inline void Call_D3DShadow_AddBgInstance(BGObjectStripInfo* strip, BGInstance* inst, uint32_t shadowMask)
{
    using Fn = void (*)(BGObjectStripInfo*, BGInstance*, uint32_t);
    reinterpret_cast<Fn>(0x0040d660u)(strip, inst, shadowMask);
}
static inline void Call_D3D_GetVB(BONEVERTEX** outVerts, int* outBaseVertex, uint32_t vertCount)
{
    using Fn = void (*)(BONEVERTEX**, int*, uint32_t);
    reinterpret_cast<Fn>(0x00413ef0u)(outVerts, outBaseVertex, vertCount);
}
static inline void* Call_D3D_GetIndicesPtr(int tpageId, uint32_t numIndices, uint16_t** outIdxPtr, float scrollOffset, bool flag)
{
    using Fn = void* (*)(int, uint32_t, uint16_t**, float, bool);
    return reinterpret_cast<Fn>(0x004147d0u)(tpageId, numIndices, outIdxPtr, scrollOffset, flag);
}
static inline bool Call_D3D_TPageIDZSorted(uint32_t tpageId)
{
    using Fn = bool (*)(uint32_t);
    return reinterpret_cast<Fn>(0x00413dc0u)(tpageId);
}
static inline void Call_D3D_SetIndicesPtr(void* handle, uint16_t* endPtr, float sortZ, float extra)
{
    using Fn = void (*)(void*, uint16_t*, float, float);
    reinterpret_cast<Fn>(0x00413eb0u)(handle, endPtr, sortZ, extra);
}
#else
static RetailDynamicLight s_dynamicLights[16];
static cdc::Matrix s_cameraWCTransform;
static cdc::Vector s_windDisplacement[8];

static inline const uint8_t* g_shadowTracker() { return nullptr; }
static inline const RetailDynamicLight* g_dynamicLights() { return s_dynamicLights; }
static inline const uint8_t* g_deviceManager() { return nullptr; }
static inline int g_isNextGen() { return 0; }
static inline const cdc::Matrix& g_cameraWCTransform() { return s_cameraWCTransform; }
static inline const cdc::Vector* g_windDisplacement() { return s_windDisplacement; }
static inline int g_debugUntextured() { return 0; }
static inline int g_debugWireframe() { return 0; }

static inline void Call_D3DShadow_AddBgInstance(BGObjectStripInfo*, BGInstance*, uint32_t) {}
static inline void Call_D3D_GetVB(BONEVERTEX** outVerts, int* outBaseVertex, uint32_t)
{
    *outVerts = nullptr;
    *outBaseVertex = 0;
}
static inline void* Call_D3D_GetIndicesPtr(int, uint32_t, uint16_t** outIdxPtr, float, bool)
{
    *outIdxPtr = nullptr;
    return nullptr;
}
static inline bool Call_D3D_TPageIDZSorted(uint32_t) { return false; }
static inline void Call_D3D_SetIndicesPtr(void*, uint16_t*, float, float) {}
#endif

} // namespace

// Retail: 0x00412660 | PDB: 0x00411a30
uint32_t CullBGInstanceShadows(const BGInstance* bgInstance)
{
    const uint8_t* tracker = g_shadowTracker();
    if (tracker == nullptr) {
        return 0u;
    }

    const int numShadows = *reinterpret_cast<const int*>(tracker);
    if (numShadows <= 0) {
        return 0u;
    }

    cdc::Vector worldPos;
    worldPos.x = bgInstance->matrix.col3.x;
    worldPos.y = bgInstance->matrix.col3.y;
    worldPos.z = bgInstance->matrix.col3.z;
    worldPos.w = 1.0f;
    const float radius = bgInstance->radius;
    const float negRadius = -radius;

    uint32_t mask = 0u;
    for (int i = 0; i < numShadows; ++i) {
        const uint8_t* entry = tracker + 0x124 + i * 0x130;
        const cdc::Matrix& shadowMat = *reinterpret_cast<const cdc::Matrix*>(entry - 0x54);
        const float minX = *reinterpret_cast<const float*>(entry);
        const float maxX = *reinterpret_cast<const float*>(entry + 0x04);
        const float planeX = *reinterpret_cast<const float*>(entry - 0x14);
        const float planeY = *reinterpret_cast<const float*>(entry - 0x10);
        const float planeZ = *reinterpret_cast<const float*>(entry - 0x0c);
        const float planeW = *reinterpret_cast<const float*>(entry - 0x08);

        const cdc::Vector local = MulMatrixVec4(shadowMat, worldPos);
        if (local.x > (minX - radius) &&
            local.x < (maxX + radius) &&
            local.y > negRadius &&
            local.z > negRadius &&
            local.w > negRadius) {
            const float planeDist =
                worldPos.x * planeX + worldPos.y * planeY + worldPos.z * planeZ + planeW;
            if (planeDist > negRadius) {
                mask |= (1u << i);
            }
        }
    }

    return mask;
}

// Retail: 0x004127a0 | PDB: 0x00411b70
uint32_t CullBGInstanceLights(const BGInstance* bgInstance)
{
    const cdc::Matrix invMat = OrthonormalInvert(bgInstance->matrix);
    const RetailDynamicLight* lights = g_dynamicLights();

    uint32_t mask = 0u;
    int activeCount = 0;

    for (int i = 0; i < 16; ++i) {
        const RetailDynamicLight& light = lights[i];
        if (light.active == 0) {
            continue;
        }
        if (light.r == 0.0f && light.g == 0.0f && light.b == 0.0f) {
            continue;
        }
        if (activeCount == 6) {
            break;
        }

        cdc::Vector3 lightPos;
        lightPos.x = light.x;
        lightPos.y = light.y;
        lightPos.z = light.z;
        lightPos.w = 0.0f;

        const cdc::Vector3 localPos = MulMatrixPoint3(invMat, lightPos);
        const float dist = std::sqrt(
            localPos.x * localPos.x +
            localPos.y * localPos.y +
            localPos.z * localPos.z);

        if (dist < (light.radius + bgInstance->radius)) {
            mask |= (1u << i);
            ++activeCount;
        }
    }

    return mask;
}

// Retail: 0x004128e0 | PDB: 0x00411cd0
int SetupBGInstanceLights(const BGInstance* bgInstance, uint32_t lightMask, PCBGLightInfo* outLights)
{
    if (lightMask == 0u) {
        return 0;
    }

    const BGObject* bgObj = bgInstance->bgObject;
    const float invScaleX = 1.0f / bgObj->objectScale.x;
    const float invScaleY = 1.0f / bgObj->objectScale.y;
    const float invScaleZ = 1.0f / bgObj->objectScale.z;

    const cdc::Matrix invMat = OrthonormalInvert(bgInstance->matrix);
    cdc::Matrix scaleMat;
    scaleMat.Identity();
    scaleMat.col0.x = invScaleX;
    scaleMat.col1.y = invScaleY;
    scaleMat.col2.z = invScaleZ;

    const cdc::Matrix worldToLocal = MulMatrix(scaleMat, invMat);
    const RetailDynamicLight* lights = g_dynamicLights();

    int outCount = 0;
    for (int i = 0; i < 16; ++i) {
        const RetailDynamicLight& light = lights[i];
        if (light.active == 0) {
            continue;
        }
        if (light.r == 0.0f && light.g == 0.0f && light.b == 0.0f) {
            continue;
        }

        cdc::Vector3 lightPos;
        lightPos.x = light.x;
        lightPos.y = light.y;
        lightPos.z = light.z;
        lightPos.w = 0.0f;

        const cdc::Vector3 localPos = MulMatrixPoint3(worldToLocal, lightPos);
        if ((lightMask & (1u << i)) != 0u) {
            PCBGLightInfo& dst = outLights[outCount++];
            dst.pos = localPos;
            dst.radius = invScaleX * light.radius;

            const float invRadius = invScaleZ / light.radius;
            constexpr float kColorScale = (1.0f / 1024.0f) * 255.0f;
            dst.r = light.r * (1.0f / 1024.0f) * invRadius * 255.0f;
            dst.g = light.g * (1.0f / 1024.0f) * invRadius * 255.0f;
            dst.b = light.b * (1.0f / 1024.0f) * invRadius * 255.0f;
            (void)kColorScale;
        }
    }

    return outCount;
}

// Retail: 0x00412b30 | PDB: 0x00411f20
void BGOBJECT_Draw(Terrain* terrain, CameraCore* cameraCore)
{
    const uint8_t* dm = g_deviceManager();
    if (dm != nullptr && *reinterpret_cast<const int*>(dm + 0x10) != 0) {
        return;
    }
    if (g_isNextGen() != 0) {
        return;
    }

    const uint8_t* terrainRaw = reinterpret_cast<const uint8_t*>(terrain);
    const uint32_t numInstances = *reinterpret_cast<const uint32_t*>(terrainRaw + 0x28);
    if (numInstances == 0u) {
        return;
    }

    BGInstance* instanceList = *reinterpret_cast<BGInstance* const*>(terrainRaw + 0x2c);
    const uint8_t* camRaw = reinterpret_cast<const uint8_t*>(cameraCore);
    const cdc::Matrix& frustumA = *reinterpret_cast<const cdc::Matrix*>(camRaw + 0x20);
    const cdc::Matrix& frustumB = *reinterpret_cast<const cdc::Matrix*>(camRaw + 0x60);
    const float farPlane = *reinterpret_cast<const float*>(camRaw + 0x2b0);

    const cdc::Matrix& wcTransform = g_cameraWCTransform();
    const cdc::Vector* windVecs = g_windDisplacement();

    for (uint32_t instIdx = 0; instIdx < numInstances; ++instIdx) {
        BGInstance& inst = instanceList[instIdx];
        BGObject* bgObj = inst.bgObject;
        if ((inst.BGflags & 0x0001u) != 0u) {
            continue;
        }

        const float radius = inst.radius;
        const float negRadius = -radius;

        cdc::Vector pos;
        pos.x = inst.matrix.col3.x;
        pos.y = inst.matrix.col3.y;
        pos.z = inst.matrix.col3.z;
        pos.w = 1.0f;

        const cdc::Vector clipA = MulMatrixVec4(frustumA, pos);
        if (clipA.x <= negRadius) {
            continue;
        }
        if ((radius + farPlane) <= clipA.x) {
            continue;
        }
        if (clipA.y <= negRadius || clipA.z <= negRadius || clipA.w <= negRadius) {
            continue;
        }

        const cdc::Vector clipB = MulMatrixVec4(frustumB, pos);
        if (clipB.x <= negRadius || clipB.y <= negRadius) {
            continue;
        }

        // LOD selection based on reciprocal near distance.
        const float dist = clipA.x - radius;
        const float invDist = (dist <= 0.0f) ? 1.0f : (1.0f / dist);
        int lod = 0;
        if (invDist < bgObj->lodDistance[1] && bgObj->bgObjectStripInfo[2] != nullptr) {
            lod = 2;
        } else if (invDist < bgObj->lodDistance[0] && bgObj->bgObjectStripInfo[1] != nullptr) {
            lod = 1;
        }
        BGObjectStripInfo* stripInfo = bgObj->bgObjectStripInfo[lod];

        // Shadow culling & registration.
        const uint32_t shadowMask = CullBGInstanceShadows(&inst);
        if (shadowMask != 0u) {
            Call_D3DShadow_AddBgInstance(stripInfo, &inst, shadowMask);
        }

        // Dynamic light culling & local-space setup (up to 6 lights).
        const uint32_t lightMask = CullBGInstanceLights(&inst);
        PCBGLightInfo bgLights[6];
        const int numLights = SetupBGInstanceLights(&inst, lightMask, bgLights);

        // Build scaled world-view and unscaled world-view matrices.
        cdc::Matrix scaledWorld = inst.matrix;
        TRANS_ScaleMatrixf(&scaledWorld, &bgObj->objectScale);
        const cdc::Matrix worldView = MulMatrix(wcTransform, scaledWorld);
        const cdc::Matrix rotWorldView = MulMatrix(wcTransform, inst.matrix);

        // Update sphere environment-mapped UVs.
        const BGEnvMappedVertex* envVert =
            static_cast<const BGEnvMappedVertex*>(bgObj->envMappedVertices);
        while (envVert != nullptr && envVert->uvPtr != nullptr) {
            const float uVal =
                (rotWorldView.col0.x * envVert->nx +
                 rotWorldView.col1.x * envVert->ny +
                 rotWorldView.col2.x * envVert->nz + 1.0f) * 0.5f * 4096.0f;
            envVert->uvPtr[0] = static_cast<int16_t>(static_cast<int>(uVal));

            const float vVal =
                (rotWorldView.col0.y * envVert->nx +
                 rotWorldView.col1.y * envVert->ny +
                 rotWorldView.col2.y * envVert->nz + 1.0f) * 0.5f * 4096.0f;
            envVert->uvPtr[1] = static_cast<int16_t>(static_cast<int>(vVal));
            ++envVert;
        }

        // Update eye-reflected environment-mapped UVs.
        const BGEyeRefEnvMappedVertex* eyeVert =
            static_cast<const BGEyeRefEnvMappedVertex*>(bgObj->eyeRefEnvMappedVertices);
        while (eyeVert != nullptr && eyeVert->uvPtr != nullptr) {
            cdc::Vector3 nLocal;
            nLocal.x = eyeVert->nx;
            nLocal.y = eyeVert->ny;
            nLocal.z = eyeVert->nz;
            nLocal.w = 0.0f;

            cdc::Vector3 vLocal;
            vLocal.x = static_cast<float>(eyeVert->vx);
            vLocal.y = static_cast<float>(eyeVert->vy);
            vLocal.z = static_cast<float>(eyeVert->vz);
            vLocal.w = 0.0f;

            const cdc::Vector3 nView = MulMatrixDir3(rotWorldView, nLocal);
            const cdc::Vector3 vView = MulMatrixPoint3(worldView, vLocal);
            const float dotNV = nView.x * vView.x + nView.y * vView.y + nView.z * vView.z;

            float rx = vView.x - 2.0f * dotNV * nView.x;
            float ry = vView.y - 2.0f * dotNV * nView.y;
            float rz = vView.z - 2.0f * dotNV * nView.z;
            const float rLen = std::sqrt(rx * rx + ry * ry + rz * rz);
            if (rLen > 0.0f) {
                const float invRLen = 1.0f / rLen;
                rx *= invRLen;
                ry *= invRLen;
            }

            eyeVert->uvPtr[0] = static_cast<int16_t>(static_cast<int>((rx * 0.5f + 0.5f) * 4096.0f));
            eyeVert->uvPtr[1] = static_cast<int16_t>(static_cast<int>((ry * 0.5f + 0.5f) * 4096.0f));
            ++eyeVert;
        }

        // Allocate dynamic vertex buffer slice and transform all vertices.
        BONEVERTEX* vbVerts = nullptr;
        int baseVertex = 0;
        const uint32_t vertCount = static_cast<uint32_t>(bgObj->vertexCount);
        Call_D3D_GetVB(&vbVerts, &baseVertex, vertCount);

        const uint32_t* colorList = bgObj->colorLists + static_cast<int>(inst.colorDataIndex) * bgObj->vertexCount;
        const PcBgoVertex12* srcVerts = bgObj->vertexList;
        constexpr float kWindScale = 0.0009768010349944234f; // 1.0f / 1023.75f
        constexpr float kUvScale = 1.0f / 4096.0f;

        if (vbVerts != nullptr) {
            if (lightMask != 0u) {
                for (uint32_t v = 0; v < vertCount; ++v) {
                    const PcBgoVertex12& sv = srcVerts[v];
                    const int windIdx = static_cast<int>(sv.windPacked) & 7;
                    const float windWeight = static_cast<float>(sv.windPacked >> 3) * kWindScale;

                    cdc::Vector3 localPt;
                    localPt.x = static_cast<float>(sv.x) + windWeight * windVecs[windIdx].x;
                    localPt.y = static_cast<float>(sv.y) + windWeight * windVecs[windIdx].y;
                    localPt.z = static_cast<float>(sv.z) + windWeight * windVecs[windIdx].z;
                    localPt.w = 0.0f;

                    const cdc::Vector3 viewPt = MulMatrixPoint3(worldView, localPt);
                    vbVerts[v].x = viewPt.x;
                    vbVerts[v].y = viewPt.y;
                    vbVerts[v].z = viewPt.z;

                    const uint32_t baseCol = colorList[v];
                    float cr = static_cast<float>((baseCol >> 16) & 0xffu);
                    float cg = static_cast<float>((baseCol >> 8) & 0xffu);
                    float cb = static_cast<float>(baseCol & 0xffu);

                    for (int l = 0; l < numLights; ++l) {
                        const PCBGLightInfo& lt = bgLights[l];
                        const float dx = lt.pos.x - localPt.x;
                        const float dy = lt.pos.y - localPt.y;
                        const float dz = lt.pos.z - localPt.z;
                        const float atten = lt.radius - std::sqrt(dx * dx + dy * dy + dz * dz);

                        const float addR = atten * lt.r;
                        const float addG = atten * lt.g;
                        const float addB = atten * lt.b;
                        if (addR > 0.0f) { cr += addR; }
                        if (addG > 0.0f) { cg += addG; }
                        if (addB > 0.0f) { cb += addB; }
                    }

                    uint32_t outR = static_cast<uint32_t>(static_cast<int>(cr));
                    uint32_t outG = static_cast<uint32_t>(static_cast<int>(cg));
                    uint32_t outB = static_cast<uint32_t>(static_cast<int>(cb));
                    if (outR > 0xffu) { outR = 0xffu; }
                    if (outG > 0xffu) { outG = 0xffu; }
                    if (outB > 0xffu) { outB = 0xffu; }

                    vbVerts[v].color = (baseCol & 0xff000000u) | (outR << 16) | (outG << 8) | outB;
                    vbVerts[v].u = static_cast<float>(sv.u) * kUvScale;
                    vbVerts[v].v = static_cast<float>(sv.v) * kUvScale;
                }
            } else {
                for (uint32_t v = 0; v < vertCount; ++v) {
                    const PcBgoVertex12& sv = srcVerts[v];
                    const int windIdx = static_cast<int>(sv.windPacked) & 7;
                    const float windWeight = static_cast<float>(sv.windPacked >> 3) * kWindScale;

                    cdc::Vector3 localPt;
                    localPt.x = static_cast<float>(sv.x) + windWeight * windVecs[windIdx].x;
                    localPt.y = static_cast<float>(sv.y) + windWeight * windVecs[windIdx].y;
                    localPt.z = static_cast<float>(sv.z) + windWeight * windVecs[windIdx].z;
                    localPt.w = 0.0f;

                    const cdc::Vector3 viewPt = MulMatrixPoint3(worldView, localPt);
                    vbVerts[v].x = viewPt.x;
                    vbVerts[v].y = viewPt.y;
                    vbVerts[v].z = viewPt.z;
                    vbVerts[v].color = colorList[v];
                    vbVerts[v].u = static_cast<float>(sv.u) * kUvScale;
                    vbVerts[v].v = static_cast<float>(sv.v) * kUvScale;
                }
            }
        }

        // Submit each texture strip in the LOD chain.
        BGObjectStripInfo* strip = stripInfo;
        while (strip != nullptr && strip->numVertices != 0) {
            uint32_t tpageId = static_cast<uint32_t>(strip->tpageid);
            if (g_debugUntextured() != 0) {
                tpageId &= ~0x7ffu;
            }
            if (g_debugWireframe() != 0) {
                tpageId |= 0x800u;
            }
            if ((inst.BGflags & 0x0002u) != 0u) {
                tpageId &= ~0x200000u;
            }

            uint16_t* dstIndices = nullptr;
            void* handle = Call_D3D_GetIndicesPtr(
                static_cast<int>(tpageId),
                static_cast<uint32_t>(strip->numVertices),
                &dstIndices,
                strip->scrollOffset,
                false);

            const uint16_t* srcIndices = reinterpret_cast<const uint16_t*>(strip + 1);
            uint16_t* endIndices = dstIndices;
            if (dstIndices != nullptr) {
                endIndices = WriteTerrainIndices_ISSE(
                    srcIndices,
                    dstIndices,
                    static_cast<uint32_t>(strip->numVertices),
                    static_cast<uint32_t>(baseVertex));
            }

            float sortZ = 0.0f;
            if (Call_D3D_TPageIDZSorted(tpageId)) {
                sortZ =
                    static_cast<float>(strip->sortVertexX) * worldView.col0.z +
                    static_cast<float>(strip->sortVertexY) * worldView.col1.z +
                    static_cast<float>(strip->sortVertexZ) * worldView.col2.z +
                    static_cast<float>(strip->sortPush) +
                    worldView.col3.z;
            }

            Call_D3D_SetIndicesPtr(handle, endIndices, sortZ, 0.0f);
            strip = strip->nextTexture;
        }
    }
}
