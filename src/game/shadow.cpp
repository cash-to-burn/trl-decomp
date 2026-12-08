#include "game/shadow.h"

#include "game/gameloop.h"
#include "game/instance.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

// Retail globals
extern GameTracker gameTrackerX; // 0x010e52b0

namespace {

inline _ShadowTracker* GetShadowTracker()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    return *reinterpret_cast<_ShadowTracker**>(0x010c092c);
#else
    static _ShadowTracker s_localShadowTracker;
    return &s_localShadowTracker;
#endif
}

// Retail byte table at 0x00f15a3c: Lara shadow bone indices terminated by 0xff.
static const uint8_t s_laraShadowBones[] = { 108, 103, 24, 53, 80, 59, 93, 73, 255 };

// Retail: 0x00465e10
void Shadow_Normalizef(cdc::Vector* v)
{
    const float len = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len != 0.0f) {
        const float inv = 1.0f / len;
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
}

// Retail: 0x00465e80
void ShadowCalcRotation(const cdc::Vector* from, const cdc::Vector* to, cdc::Vector* outRot)
{
    const float dx = to->x - from->x;
    const float dy = to->y - from->y;
    const float dz = to->z - from->z;
    const float horiz = std::sqrt(dx * dx + dy * dy);

    outRot->x = -std::atan2(dz, horiz);
    outRot->y = 0.0f;

    float yaw = std::atan2(dy, dx) + 1.5707963705062866f; // PI / 2
    if (yaw > 6.2831854820251465f) {                      // 2 * PI
        yaw -= 6.2831854820251465f;
    }
    outRot->z = yaw;
}

// Retail: 0x00465f40
void Shadow_Get_MaxMin(Instance* inst, const cdc::Matrix* lightMat,
                       float* minX, float* minY, float* minZ,
                       float* maxX, float* maxY, float* maxZ)
{
    const auto* instRaw = reinterpret_cast<const uint8_t*>(inst);
    const auto* matrices = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);

    if (inst == gameTrackerX.playerInstance) {
        for (int idx = 0; s_laraShadowBones[idx] != 0xffu; ++idx) {
            const uint8_t bone = s_laraShadowBones[idx];
            const cdc::Vector pt = cdc::Mul3x4(*lightMat, matrices[bone].col3);
            if (pt.x < *minX) *minX = pt.x;
            if (pt.y < *minY) *minY = pt.y;
            if (pt.z < *minZ) *minZ = pt.z;
            if (pt.x > *maxX) *maxX = pt.x;
            if (pt.y > *maxY) *maxY = pt.y;
            if (pt.z > *maxZ) *maxZ = pt.z;
        }
        *minX -= 24.0f;
        *minY -= 24.0f;
        *minZ -= 24.0f;
        *maxX += 24.0f;
        *maxY += 24.0f;
        *maxZ += 24.0f;
        return;
    }

    const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(instRaw + 0x94);
    const uint32_t oflags = *reinterpret_cast<const uint32_t*>(objRaw + 0x00);
    const int rootSeg = ((oflags & 0x800u) != 0u) ? static_cast<int>(static_cast<int8_t>(instRaw[0x91])) : -1;

    const int8_t shadowModelIdx = static_cast<int8_t>(objRaw[0x76]);
    const auto* modelList = *reinterpret_cast<const uint8_t* const* const*>(objRaw + 0x20);
    const uint8_t* shadowModel = modelList[shadowModelIdx];
    const int32_t numSegments = *reinterpret_cast<const int32_t*>(shadowModel + 0x04);
    const float maxRad = *reinterpret_cast<const float*>(shadowModel + 0x3c);

    for (int32_t i = 0; i < numSegments; ++i) {
        cdc::Vector pt = cdc::Mul3x4(*lightMat, matrices[i].col3);
        float px = pt.x;
        float py = pt.y;
        float pz = pt.z;
        if (i == rootSeg) {
            px -= maxRad;
            py -= maxRad;
            pz -= maxRad;
        }
        if (px < *minX) *minX = px;
        if (py < *minY) *minY = py;
        if (pz < *minZ) *minZ = pz;

        if (i == rootSeg) {
            px += maxRad * 2.0f;
            py += maxRad * 2.0f;
            pz += maxRad * 2.0f;
        }
        if (px > *maxX) *maxX = px;
        if (py > *maxY) *maxY = py;
        if (pz > *maxZ) *maxZ = pz;
    }
}

} // namespace

// Retail: 0x00465de0
float MATH3D_SquareLengthCheckf(float x, float y, float z, float r)
{
    return x * x + y * y + z * z - r * r;
}

// Retail: 0x00465f30 | PDB: 0x004678f0
void ShadowData_Reset(_ShadowTracker* tracker)
{
    if (tracker != nullptr) {
        tracker->numShadows = 0;
    }
}

// Retail: 0x00466200 | PDB: 0x00467bc0
void ShadowConversionMatrix(cdc::Matrix* out, float dist, float scaleX, float scaleY,
                            float offsetX, float offsetY, float minZ, float maxZ,
                            float nearZ, float farZ)
{
    float dz = farZ - nearZ;
    if (dz < 1.0f) {
        dz = 1.0f;
    }

    out->Identity();
    out->col0.x = dist;
    out->col1.y = dist;
    out->col2.z = 0.0f;
    out->col2.w = 1.0f;
    out->col3.z = 1.0f;
    out->col3.w = 0.0f;

    cdc::Matrix m;
    m.Identity();
    const float invDz = 1.0f / dz;
    m.col0.x = scaleX;
    m.col1.y = scaleY;
    m.col2.z = (maxZ - minZ) * invDz * nearZ * farZ;
    m.col3.x = offsetX;
    m.col3.y = offsetY;
    m.col3.z = (minZ * farZ - maxZ * nearZ) * invDz;

    cdc::Mul4x4(out, m, *out);
}

// Retail: 0x004662c0 | PDB: 0x00467c80
void CreateShadow(_ShadowTracker* tracker, Instance* inst, cdc::Vector3* lightPos,
                  float radius, TerrainLight* light, int isSun)
{
    if (tracker->numShadows >= 4) {
        return;
    }
    if (radius <= 0.0f) {
        return;
    }

    const auto* instRaw = reinterpret_cast<const uint8_t*>(inst);
    float distFade = 1.0f;
    float maxProjDist = 4096.0f; // 0x45800000

    auto* player = static_cast<Instance*>(gameTrackerX.playerInstance);
    if (inst != player && *reinterpret_cast<Instance* const*>(instRaw + 0xb8) != player) {
        const float camDistSq = *reinterpret_cast<const float*>(instRaw + 0xa0);
        if (camDistSq >= 81000000.0f) { // 9000^2
            return;
        }
        if (camDistSq > 64000000.0f) { // 8000^2
            distFade = (17000000.0f - (81000000.0f - camDistSq)) * 5.882353093511483e-8f;
        }
    }

    const int8_t rootSeg = static_cast<int8_t>(instRaw[0x91]);
    const auto* matrices = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);
    const cdc::Vector rootPos = matrices[rootSeg].col3;

    const cdc::Vector3 delta = cdc::Vector3::Make(
        rootPos.x - lightPos->x, rootPos.y - lightPos->y, rootPos.z - lightPos->z);
    float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);

    const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(instRaw + 0x94);
    if ((*reinterpret_cast<const uint32_t*>(objRaw + 0x00) & 0x800u) != 0u) {
        const int8_t curModel = static_cast<int8_t>(instRaw[0xb0]);
        const auto* modelList = *reinterpret_cast<const uint8_t* const* const*>(objRaw + 0x20);
        float halfRad = *reinterpret_cast<const float*>(modelList[curModel] + 0x3c) * 0.5f;
        if (halfRad < 100.0f) {
            halfRad = 100.0f;
        } else if (halfRad > 400.0f) {
            halfRad = 400.0f;
        }
        if (dist > halfRad) {
            dist -= halfRad;
        }
    } else if (dist > 50.0f) {
        dist -= 50.0f;
    }

    if (dist >= radius) {
        return;
    }
    if (inst != player) {
        return;
    }

    const auto* lightRaw = reinterpret_cast<const uint8_t*>(light);
    float spotFade = 1.0f;
    if ((lightRaw[0x13] & 7u) != 0u) {
        const float dirX = static_cast<float>(*reinterpret_cast<const int16_t*>(lightRaw + 0x18));
        const float dirY = static_cast<float>(*reinterpret_cast<const int16_t*>(lightRaw + 0x1a));
        const float dirZ = static_cast<float>(*reinterpret_cast<const int16_t*>(lightRaw + 0x1c));
        const float outerCos = static_cast<float>(*reinterpret_cast<const int16_t*>(lightRaw + 0x1e));
        const float innerCos = static_cast<float>(*reinterpret_cast<const int16_t*>(lightRaw + 0x16));

        const float dotVal = (dirX * delta.x + dirY * delta.y + dirZ * delta.z) / dist;
        if (dotVal <= outerCos) {
            return;
        }
        if (dotVal < innerCos) {
            spotFade = (dotVal - outerCos) / (innerCos - outerCos);
            if (spotFade <= 0.0f) {
                return;
            }
        }
    }

    if (INSTANCE_GetFadeValue(inst) != 0.0f) {
        if (instRaw[0xd0] <= 6u) {
            spotFade *= (1.0f - *reinterpret_cast<const float*>(instRaw + 0xcc));
        }
        if (spotFade <= 0.0f) {
            return;
        }
    }

    // Back light position off along light->instance ray by 750.0f
    const float invDist = 1.0f / dist;
    lightPos->x -= delta.x * invDist * 750.0f;
    lightPos->y -= delta.y * invDist * 750.0f;
    lightPos->z -= delta.z * invDist * 750.0f;

    float farDist = radius + 750.0f;
    dist += 750.0f;

    _ShadowData& sd = tracker->shadowData[tracker->numShadows++];
    if (isSun != 0) {
        distFade = 1.0f;
        spotFade = 1.0f;
        maxProjDist = 128000.0f; // 0x47fa0000
        dist -= 1200.0f;
    }

    if (farDist - dist > maxProjDist) {
        farDist = dist + maxProjDist;
    }

    sd.instance = inst;
    sd.nearDist = dist;
    sd.farDist = farDist;

    const float invFar = 1.0f / farDist;
    int16_t alpha = static_cast<int16_t>(255.0f - (dist * invFar) * 255.0f);
    if (alpha < 0) {
        alpha = 0;
    } else if (alpha > 255) {
        alpha = 255;
    }
    sd.alpha = alpha;
    sd.fade = spotFade * distFade;
    sd.intensity = static_cast<float>(*reinterpret_cast<const int16_t*>(lightRaw + 0x14)) * (1.0f / 4096.0f);

    const cdc::Vector lightPosVec = { lightPos->x, lightPos->y, lightPos->z, 0.0f };
    cdc::Vector rot = { 0.0f, 0.0f, 0.0f, 0.0f };
    ShadowCalcRotation(&rootPos, &lightPosVec, &rot);

    sd.viewMatrix.Identity();
    cdc::Matrix basisSwap;
    basisSwap.Identity();
    basisSwap.col1.y = 0.0f;
    basisSwap.col1.z = 1.0f;
    basisSwap.col2.y = -1.0f;
    basisSwap.col2.z = 0.0f;

    sd.viewMatrix.RotZ(-rot.z);
    sd.viewMatrix.RotX(-rot.x);
    sd.viewMatrix.RotY(-rot.y);
    cdc::Mul4x4(&sd.viewMatrix, basisSwap, sd.viewMatrix);

    cdc::Matrix invView;
    cdc::OrthonormalInverse3x4(&invView, sd.viewMatrix);

    const cdc::Vector negLightPos = { -lightPos->x, -lightPos->y, -lightPos->z, 0.0f };
    const cdc::Vector viewTrans = cdc::Mul3x3(sd.viewMatrix, negLightPos);
    sd.viewMatrix.col3.x = viewTrans.x;
    sd.viewMatrix.col3.y = viewTrans.y;
    sd.viewMatrix.col3.z = viewTrans.z;

    float minX = 16384000.0f;  // 0x4b7a0000
    float maxX = -16384000.0f; // 0xcb7a0000
    float minY = 16384000.0f;
    float maxY = -16384000.0f;
    float minZ = 16384000.0f;
    float maxZ = -16384000.0f;

    Instance* cur = inst;
    while (cur != nullptr) {
        const auto* curRaw = reinterpret_cast<const uint8_t*>(cur);
        const auto* curObj = *reinterpret_cast<const uint8_t* const*>(curRaw + 0x94);
        if (curObj[0x76] != 0xffu &&
            (*reinterpret_cast<const uint32_t*>(curRaw + 0xa4) & 0x800u) == 0u &&
            (*reinterpret_cast<const uint32_t*>(curRaw + 0xa8) & 0x10000u) == 0u) {
            Shadow_Get_MaxMin(cur, &sd.viewMatrix, &minX, &minY, &minZ, &maxX, &maxY, &maxZ);
        }
        if (cur == inst) {
            cur = *reinterpret_cast<Instance* const*>(instRaw + 0x228);
        } else {
            cur = *reinterpret_cast<Instance* const*>(curRaw + 0x22c);
        }
    }

    const float halfW = std::max(-minX, maxX) + 8.0f;
    const float halfH = std::max(-minY, maxY) + 8.0f;
    if (maxZ < sd.nearDist) {
        sd.nearDist = maxZ;
    }

    const cdc::Vector3 c0 = cdc::Vector3::Make(-halfW, -halfH, dist);
    const cdc::Vector3 c1 = cdc::Vector3::Make(-halfW, halfH, dist);
    const cdc::Vector3 c2 = cdc::Vector3::Make(halfW, -halfH, dist);
    const cdc::Vector3 c3 = cdc::Vector3::Make(halfW, halfH, dist);
    const cdc::Vector forward = { 0.0f, 0.0f, 1.0f, 0.0f };

    cdc::Vector3 n0v;
    cdc::Cross3(&n0v, c0, c1);
    cdc::Vector n0 = { n0v.x, n0v.y, n0v.z, 0.0f };
    Shadow_Normalizef(&n0);

    cdc::Vector3 n1v;
    cdc::Cross3(&n1v, c2, c0);
    cdc::Vector n1 = { n1v.x, n1v.y, n1v.z, 0.0f };
    Shadow_Normalizef(&n1);

    cdc::Vector3 n2v;
    cdc::Cross3(&n2v, c1, c3);
    cdc::Vector n2 = { n2v.x, n2v.y, n2v.z, 0.0f };
    Shadow_Normalizef(&n2);

    cdc::Vector3 n3v;
    cdc::Cross3(&n3v, c3, c2);
    cdc::Vector n3 = { n3v.x, n3v.y, n3v.z, 0.0f };
    Shadow_Normalizef(&n3);

    const cdc::Vector wn0 = cdc::Mul3x3(invView, n0);
    const cdc::Vector wn1 = cdc::Mul3x3(invView, n1);
    const cdc::Vector wn2 = cdc::Mul3x3(invView, n2);
    const cdc::Vector wn3 = cdc::Mul3x3(invView, n3);

    sd.frustumPlaneX = { wn0.x, wn1.x, wn2.x, wn3.x };
    sd.frustumPlaneY = { wn0.y, wn1.y, wn2.y, wn3.y };
    sd.frustumPlaneZ = { wn0.z, wn1.z, wn2.z, wn3.z };

    cdc::Matrix planeCols;
    planeCols.col0 = sd.frustumPlaneX;
    planeCols.col1 = sd.frustumPlaneY;
    planeCols.col2 = sd.frustumPlaneZ;
    planeCols.col3 = { 0.0f, 0.0f, 0.0f, 1.0f };
    const cdc::Vector planeDots = cdc::Mul3x3(planeCols, lightPosVec);
    sd.frustumPlaneD = { -planeDots.x, -planeDots.y, -planeDots.z, -planeDots.w };

    const cdc::Vector worldFwd = cdc::Mul3x3(invView, forward);
    sd.nearPlane.x = worldFwd.x;
    sd.nearPlane.y = worldFwd.y;
    sd.nearPlane.z = worldFwd.z;
    sd.nearPlane.w = -(worldFwd.x * lightPos->x + worldFwd.y * lightPos->y + worldFwd.z * lightPos->z);

    cdc::Matrix convMat;
    ShadowConversionMatrix(&convMat, dist, 1.0f / (halfW * 2.0f), 1.0f / (halfH * 2.0f),
                           0.5f, 0.5f, 1.0f, 0.0f, sd.nearDist, sd.farDist);
    cdc::Mul4x4(&sd.projMatrix, convMat, sd.viewMatrix);

    sd.projMatrix.col0 *= 128.0f;
    sd.projMatrix.col1 *= 128.0f;
    sd.projMatrix.col2 *= 128.0f;
    sd.projMatrix.col3 *= 128.0f;

    ShadowConversionMatrix(&convMat, dist, halfW * 2.0f, halfH * 2.0f,
                           0.0f, 0.0f, 1.0f, 1.0f, 16.0f, 65535.0f);
    cdc::Mul4x4(&sd.depthMatrix, convMat, sd.viewMatrix);

    sd.field_11c = 0u;
    sd.field_120 = 0u;
    sd.field_124 = -1;
}

// Retail: 0x00466d80 | PDB: 0x00468740
void ShadowInstance(Instance* inst)
{
    _ShadowTracker* tracker = GetShadowTracker();
    if (tracker == nullptr || tracker->numShadows >= 4) {
        return;
    }

    const auto* instRaw = reinterpret_cast<const uint8_t*>(inst);
    const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(instRaw + 0x94);
    if (objRaw[0x76] == 0xffu) {
        return;
    }
    if ((*reinterpret_cast<const uint32_t*>(instRaw + 0xa4) & 0x800u) != 0u) {
        return;
    }
    const uint32_t flags2 = *reinterpret_cast<const uint32_t*>(instRaw + 0xa8);
    if ((flags2 & 0x10000u) != 0u) {
        return;
    }
    if (*reinterpret_cast<void* const*>(instRaw + 0xb8) != nullptr) {
        return;
    }
    if ((flags2 & 0x10u) != 0u) {
        return;
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    // 16 StreamUnit slots at 0x01158238 (stride 0x5c, end 0x01158518)
    for (uint8_t* unitRaw = reinterpret_cast<uint8_t*>(0x01158238);
         unitRaw < reinterpret_cast<uint8_t*>(0x01158518);
         unitRaw += 0x5c) {
        if (unitRaw[0x04] != 2u) {
            continue;
        }
        const int unitId = *reinterpret_cast<const int*>(unitRaw + 0x00);
        const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(unitRaw + 0x08);
        if (levelRaw == nullptr) {
            continue;
        }
        const bool sameUnit = (unitId == static_cast<int>(*reinterpret_cast<const int16_t*>(instRaw + 0xb2)));
        if (*reinterpret_cast<const uint32_t*>(levelRaw + 0xd4) == 0u) {
            continue;
        }

        const auto* lightArray = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0xd8);
        const auto* terrainRaw = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x00);
        const auto* offsetPtr = *reinterpret_cast<const cdc::Vector* const*>(terrainRaw + 0x1c);
        cdc::Vector unitOrigin = { 0.0f, 0.0f, 0.0f, 0.0f };
        if (offsetPtr != nullptr) {
            unitOrigin = *offsetPtr;
        }

        const int8_t rootSeg = static_cast<int8_t>(instRaw[0x91]);
        const auto* matrices = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);
        const cdc::Vector rootPos = matrices[rootSeg].col3;
        const float relX = rootPos.x - unitOrigin.x;
        const float relY = rootPos.y - unitOrigin.y;
        const float relZ = rootPos.z - unitOrigin.z;

        const int gx = static_cast<int>(relX) + 0x10000;
        const int gy = static_cast<int>(relY) + 0x10000;
        if (gx < 0 || gx >= 0x20000 || gy < 0 || gy >= 0x20000) {
            continue;
        }

        const int cellIdx = ((gy / 4096) << 5) + (gx / 4096);
        const auto* lightGrid = *reinterpret_cast<const uint16_t* const* const*>(levelRaw + 0xdc);
        const uint16_t* cellList = lightGrid[cellIdx];
        if (cellList == nullptr) {
            continue;
        }

        for (uint16_t entry = *cellList++; entry != 0xFFFFu; entry = *cellList++) {
            if ((entry & 0x8000u) == 0u) {
                continue;
            }
            if (!sameUnit && (entry & 0x4000u) == 0u) {
                continue;
            }
            auto* light = const_cast<uint8_t*>(lightArray + static_cast<uint32_t>(entry & 0x3fffu) * 36u);
            if ((light[0x13] & 0x20u) != 0u) {
                continue;
            }
            if (light[0x10] != 0u || light[0x11] != 0u || light[0x12] != 0u) {
                continue;
            }

            const float lx = static_cast<float>(*reinterpret_cast<const int32_t*>(light + 0x00));
            const float ly = static_cast<float>(*reinterpret_cast<const int32_t*>(light + 0x04));
            const float lz = static_cast<float>(*reinterpret_cast<const int32_t*>(light + 0x08));
            const float lrad = static_cast<float>(*reinterpret_cast<const int32_t*>(light + 0x0c));
            if (MATH3D_SquareLengthCheckf(lx - relX, ly - relY, lz - relZ, lrad) <= 0.0f) {
                cdc::Vector3 worldLightPos = cdc::Vector3::Make(
                    lx + unitOrigin.x, ly + unitOrigin.y, lz + unitOrigin.z);
                CreateShadow(GetShadowTracker(), inst, &worldLightPos, lrad,
                             reinterpret_cast<TerrainLight*>(light), 0);
            }
        }
    }

    // Dynamic lights at 0x010e4c60 (stride 0x64), count at 0x010e52a0
    const int numDynLights = *reinterpret_cast<const int*>(0x010e52a0);
    if (numDynLights != 0) {
        const float px = *reinterpret_cast<const float*>(instRaw + 0x10);
        const float py = *reinterpret_cast<const float*>(instRaw + 0x14);
        const float pz = *reinterpret_cast<const float*>(instRaw + 0x18);
        uint8_t tempLight[36] = {};
        tempLight[0x13] = 0u;

        int remaining = numDynLights;
        for (const uint8_t* dl = reinterpret_cast<const uint8_t*>(0x010e4c99); remaining > 0; dl += 0x64) {
            if (*reinterpret_cast<const uint32_t*>(dl - 0x1d) == 0u) {
                continue;
            }
            --remaining;
            if (dl[0] == 0u) {
                continue;
            }
            const float lx = *reinterpret_cast<const float*>(dl - 0x39);
            const float ly = *reinterpret_cast<const float*>(dl - 0x35);
            const float lz = *reinterpret_cast<const float*>(dl - 0x31);
            const float lrad = *reinterpret_cast<const float*>(dl - 0x2d);
            if (MATH3D_SquareLengthCheckf(lx - px, ly - py, lz - pz, lrad) > 0.0f) {
                continue;
            }

            cdc::Vector3 worldLightPos = cdc::Vector3::Make(lx, ly, lz);
            const int32_t age = *reinterpret_cast<const int32_t*>(dl - 0x0d);
            const int16_t fadeIn = *reinterpret_cast<const int16_t*>(dl + 0x03);
            int16_t intensity = 0x400;
            if (age < fadeIn) {
                intensity = static_cast<int16_t>((((age << 12) / fadeIn) << 10) / 4096);
            } else {
                const int32_t lifeLeft = *reinterpret_cast<const int32_t*>(dl - 0x09);
                const int16_t fadeOut = *reinterpret_cast<const int16_t*>(dl + 0x05);
                if (lifeLeft != -1 && lifeLeft < fadeOut) {
                    intensity = static_cast<int16_t>((((lifeLeft << 12) / fadeOut) << 10) / 4096);
                }
            }
            *reinterpret_cast<int16_t*>(tempLight + 0x14) = intensity;
            CreateShadow(GetShadowTracker(), inst, &worldLightPos, lrad,
                         reinterpret_cast<TerrainLight*>(tempLight), 0);
        }
    }

    // Sun shadow (intensity at 0x010f0da4, direction at 0x00f405ac)
    const int sunIntensity = *reinterpret_cast<const int*>(0x010f0da4);
    if (sunIntensity != 0) {
        uint8_t sunLight[36] = {};
        sunLight[0x13] = 0u;
        *reinterpret_cast<int16_t*>(sunLight + 0x14) = static_cast<int16_t>(sunIntensity);

        const float* sunDir = reinterpret_cast<const float*>(0x00f405ac);
        cdc::Vector3 sunPos = cdc::Vector3::Make(
            *reinterpret_cast<const float*>(instRaw + 0x10) + sunDir[0] * 22.0f,
            *reinterpret_cast<const float*>(instRaw + 0x14) + sunDir[1] * 22.0f,
            *reinterpret_cast<const float*>(instRaw + 0x18) + sunDir[2] * 22.0f);
        CreateShadow(GetShadowTracker(), inst, &sunPos, 40000.0f,
                     reinterpret_cast<TerrainLight*>(sunLight), 1);
    }
#endif
}

// Retail: 0x00467210 | PDB: 0x00468bd0
void ShadowProcess()
{
    _ShadowTracker* tracker = GetShadowTracker();
    if (tracker != nullptr) {
        tracker->numShadows = 0;
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    if (*reinterpret_cast<const int*>(0x00f128dc) == 0) {
        return;
    }
    Instance* inst = *reinterpret_cast<Instance**>(0x010c59e4);
#else
    Instance* inst = nullptr;
#endif

    while (inst != nullptr) {
        const auto* instRaw = reinterpret_cast<const uint8_t*>(inst);
        const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(instRaw + 0x94);
        if (objRaw != nullptr && objRaw[0x76] != 0xffu) {
            ShadowInstance(inst);
        }
        inst = *reinterpret_cast<Instance* const*>(instRaw + 0x08);
    }
}

void Shadow_Init()
{
    ShadowData_Reset(GetShadowTracker());
}

void Shadow_Reset()
{
    ShadowData_Reset(GetShadowTracker());
}

void Shadow_Update(Instance* instance)
{
    if (instance != nullptr) {
        ShadowInstance(instance);
    }
}

void Shadow_Draw(GameTracker* gameTracker)
{
    (void)gameTracker;
    ShadowProcess();
}
