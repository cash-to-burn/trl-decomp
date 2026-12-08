#include "game/InstanceDrawable.h"

#include "game/Pipe3d.h"
#include "game/camera/camera.h"
#include "game/gameloop.h"
#include "game/instance.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

// Retail globals
extern GameTracker gameTrackerX; // 0x010e52b0
extern Camera theCamera;         // 0x010fc5a0

namespace {

// Ambient light vector returned by retail 0x00418e90 (at 0x01002740).
inline const cdc::Vector& GetAmbientLight()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    return *reinterpret_cast<const cdc::Vector*>(0x01002740);
#else
    static const cdc::Vector s_defaultAmbient = { 0.0f, 0.0f, 0.0f, 1.0f };
    return s_defaultAmbient;
#endif
}

inline void* GetVtblSlot(const void* obj, std::size_t byteOffset)
{
    void* const* vtbl = *reinterpret_cast<void* const* const*>(obj);
    return vtbl[byteOffset / sizeof(void*)];
}

inline void ReleaseSCI(void* sci)
{
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(GetVtblSlot(sci, 0x00))(sci);
}

inline void* RMICreateShadowCasterInstance(void* rmi)
{
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x0c))(rmi);
}

inline void* RMIGetRenderMesh(void* rmi)
{
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x10))(rmi);
}

inline void RMISetColor(void* rmi, int submesh, const cdc::Vector* color)
{
    using Fn = void(__thiscall*)(void*, int, const cdc::Vector*);
    reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x14))(rmi, submesh, color);
}

inline void RMISetOpacity(void* rmi, int submesh, float opacity)
{
    using Fn = void(__thiscall*)(void*, int, float);
    reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x18))(rmi, submesh, opacity);
}

inline void RMISetDrawGroupHidden(void* rmi, uint32_t group, uint32_t hidden)
{
    using Fn = void(__thiscall*)(void*, uint32_t, uint32_t);
    reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x34))(rmi, group, hidden);
}

inline void RMIDraw(void* rmi, const cdc::Matrix* matrices)
{
    using Fn = void(__thiscall*)(void*, const cdc::Matrix*);
    reinterpret_cast<Fn>(GetVtblSlot(rmi, 0x78))(rmi, matrices);
}

inline uint32_t MeshGetNumBones(void* mesh)
{
    using Fn = uint32_t(__thiscall*)(void*);
    return reinterpret_cast<Fn>(GetVtblSlot(mesh, 0x14))(mesh);
}

inline int MeshHasShadowGeometry(void* mesh)
{
    using Fn = int(__thiscall*)(void*);
    return reinterpret_cast<Fn>(GetVtblSlot(mesh, 0x24))(mesh);
}

inline void SCISetTransform(void* sci, const cdc::Matrix* matrices)
{
    using Fn = void(__thiscall*)(void*, const cdc::Matrix*);
    reinterpret_cast<Fn>(GetVtblSlot(sci, 0x0c))(sci, matrices);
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

// Retail: 0x005c0bc0
void ApplyDrawGroupMask(void* rmi, uint32_t mask, uint32_t hide)
{
    uint32_t group = 1u;
    while (mask != 0u) {
        if ((mask & 1u) != 0u) {
            RMISetDrawGroupHidden(rmi, group, hide);
        }
        mask >>= 1;
        ++group;
    }
}

// Retail: 0x005c0ca0
void ComputeFadeAndLOD(int* outFade, int* outFadeType, BaseInstance* inst, Object* obj)
{
    int fade = static_cast<int>(INSTANCE_GetFadeValue(inst) * 4096.0f);
    const auto* instRaw = reinterpret_cast<const uint8_t*>(inst);
    const auto* objRaw = reinterpret_cast<const uint8_t*>(obj);

    *outFadeType = static_cast<int>(instRaw[0xd0]);

    const uint32_t oflags = *reinterpret_cast<const uint32_t*>(objRaw + 0x00);
    const uint32_t oflags2 = *reinterpret_cast<const uint32_t*>(objRaw + 0x04);

    const bool doLOD = (fade != 0x1000) && ((oflags & 0x200000u) != 0u) && (instRaw[0xb1] == 0u);

    const int16_t camMode = *reinterpret_cast<const int16_t*>(
        reinterpret_cast<const uint8_t*>(&theCamera) + 0x314);
    const bool isFarFade = (camMode != 12) && (camMode != 11) && ((oflags2 & 0x8000u) != 0u);

    const float distSq = *reinterpret_cast<const float*>(instRaw + 0xa0);
    if (isFarFade) {
        // 0x00f0093c = 1048576.0f (1024^2), 0x00f00938 = 230400.0f (480^2)
        if (distSq <= 1048576.0f) {
            if (distSq <= 230400.0f) {
                fade = 0x1000;
            } else {
                // 0x00eff610 = 1024.0f, 0x00f00934 = 4096.0f / 544.0f = 7.52941179f
                fade = static_cast<int>((1024.0f - std::sqrt(distSq)) * 7.529411792755127f);
                *outFadeType = 0;
            }
        }
    }

    if (fade < 0) {
        fade = 0;
    } else if (fade > 0x1000) {
        fade = 0x1000;
    }

    if (doLOD) {
        const float lod1Dist = static_cast<float>(*reinterpret_cast<const int32_t*>(objRaw + 0x6c));
        const float lod2Dist = static_cast<float>(*reinterpret_cast<const int32_t*>(objRaw + 0x70));
        const int8_t lod1Model = static_cast<int8_t>(objRaw[0x74]);
        const int8_t lod2Model = static_cast<int8_t>(objRaw[0x75]);
        const int8_t curModel = static_cast<int8_t>(instRaw[0xb0]);

        if (lod2Model != -1 && distSq > lod2Dist * lod2Dist) {
            if (curModel != lod2Model) {
                PIPE3D_SetLODModel(inst, static_cast<int>(lod2Model));
            }
            *outFade = fade;
            return;
        }
        if (lod1Model != -1 && distSq > lod1Dist * lod1Dist) {
            if (curModel != lod1Model) {
                PIPE3D_SetLODModel(inst, static_cast<int>(lod1Model));
            }
            *outFade = fade;
            return;
        }
        if (curModel != 0) {
            PIPE3D_SetLODModel(inst, 0);
        }
    }

    *outFade = fade;
}

// Retail: 0x005c0f40 (static bind-pose offset cache at 0x0113f7c0, 256 vectors)
void CalcSkeletonMatrices(const Model* model, const cdc::Matrix* boneMatrices, uint32_t numBones,
                          cdc::Matrix* outMatrices)
{
    static cdc::Vector s_bindOffsets[256];

    const auto* modelRaw = reinterpret_cast<const uint8_t*>(model);
    const uint32_t numSegments = *reinterpret_cast<const uint32_t*>(modelRaw + 0x04);
    const auto* segBase = *reinterpret_cast<const uint8_t* const*>(modelRaw + 0x0c);

    for (uint32_t i = 0; i < numBones; ++i) {
        if (i > numSegments) {
            outMatrices[i].Identity();
            continue;
        }

        const uint8_t* seg = segBase + i * 0x40;
        cdc::Vector bindPos;
        std::memcpy(&bindPos, seg + 0x20, sizeof(cdc::Vector));
        const int32_t parent = *reinterpret_cast<const int32_t*>(seg + 0x38);
        if (parent >= 0 && parent < 256) {
            bindPos.x += s_bindOffsets[parent].x;
            bindPos.y += s_bindOffsets[parent].y;
            bindPos.z += s_bindOffsets[parent].z;
            bindPos.w += s_bindOffsets[parent].w;
        }
        if (i < 256) {
            s_bindOffsets[i] = bindPos;
        }

        const cdc::Matrix& src = boneMatrices[i];
        cdc::Matrix& dst = outMatrices[i];
        dst.col0.x = src.col0.x;
        dst.col0.y = src.col0.y;
        dst.col0.z = src.col0.z;
        dst.col1.x = src.col1.x;
        dst.col1.y = src.col1.y;
        dst.col1.z = src.col1.z;
        dst.col2.x = src.col2.x;
        dst.col2.y = src.col2.y;
        dst.col2.z = src.col2.z;

        const cdc::Vector negBind = { -bindPos.x, -bindPos.y, -bindPos.z, -bindPos.w };
        const cdc::Vector trans = cdc::Mul3x4(src, negBind);
        dst.col3.x = trans.x;
        dst.col3.y = trans.y;
        dst.col3.z = trans.z;
    }
}

} // namespace

// Retail: 0x005c1430 / 0x005c0ea0 / 0x005c0e30 / 0x005c0e60
void InstanceDrawable::ResizeSkeletonMatrices(uint32_t newCount, const cdc::Matrix& fillValue)
{
    if (newCount > m_skeletonCount) {
        if (newCount > m_skeletonCapacity) {
            auto* newBuf = static_cast<cdc::Matrix*>(std::malloc(newCount * sizeof(cdc::Matrix)));
            if (newBuf == nullptr) {
                return;
            }
            if (m_skeletonData != nullptr && m_skeletonCount > 0u) {
                std::memcpy(newBuf, m_skeletonData, m_skeletonCount * sizeof(cdc::Matrix));
            }
            if (m_skeletonCapacity != 0u && m_skeletonData != nullptr) {
                std::free(m_skeletonData);
            }
            m_skeletonData = newBuf;
            m_skeletonCapacity = newCount;
        }
        for (uint32_t i = m_skeletonCount; i < newCount; ++i) {
            m_skeletonData[i] = fillValue;
        }
    }
    m_skeletonCount = newCount;
}

// Retail: 0x005c1470 | PDB: 0x005c33e0
InstanceDrawable::InstanceDrawable(BaseInstance* instance)
    : m_instance(instance)
    , m_modelInstance(nullptr)
    , m_sci(nullptr)
    , m_skeletonCount(0u)
    , m_skeletonCapacity(0u)
    , m_skeletonData(nullptr)
{
}

// Retail: 0x005c11b0 | PDB: 0x005c3680
InstanceDrawable::~InstanceDrawable()
{
    KillSCI();
    if (m_skeletonCapacity != 0u && m_skeletonData != nullptr) {
        std::free(m_skeletonData);
        m_skeletonData = nullptr;
        m_skeletonCapacity = 0u;
        m_skeletonCount = 0u;
    }
}

// Retail: 0x005c0c20 | PDB: 0x005c3100
void InstanceDrawable::OnEntityRelease()
{
    delete this;
}

// Retail: 0x005c0c00 | PDB: 0x005c3160
void InstanceDrawable::KillSCI()
{
    if (m_sci != nullptr) {
        ReleaseSCI(m_sci);
        m_sci = nullptr;
        m_modelInstance = nullptr;
    }
}

// Retail: 0x005c0c30 | PDB: 0x005c3360
bool InstanceDrawable::GetBoundingSphere(cdc::Vector* center, float* radius) const
{
    const auto* instRaw = reinterpret_cast<const uint8_t*>(m_instance);
    const int8_t curModel = static_cast<int8_t>(instRaw[0xb0]);
    const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(instRaw + 0x94);
    const auto* modelList = *reinterpret_cast<const uint8_t* const* const*>(objRaw + 0x20);
    const uint8_t* modelRaw = modelList[curModel];

    const int32_t numSegments = *reinterpret_cast<const int32_t*>(modelRaw + 0x04);
    if (numSegments > 1) {
        return false;
    }

    center->x = 0.0f;
    center->y = 0.0f;
    center->z = 0.0f;
    center->w = 0.0f;
    *radius = *reinterpret_cast<const float*>(modelRaw + 0x3c);
    return true;
}

// Retail: 0x005c1200 | PDB: 0x005c36d0
bool InstanceDrawable::GetBoundingBox(cdc::Vector* minOut, cdc::Vector* maxOut) const
{
    const auto* instRaw = reinterpret_cast<const uint8_t*>(m_instance);
    const int8_t curModel = static_cast<int8_t>(instRaw[0xb0]);
    const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(instRaw + 0x94);
    const auto* modelList = *reinterpret_cast<const uint8_t* const* const*>(objRaw + 0x20);
    const uint8_t* modelRaw = modelList[curModel];

    const int32_t numSegments = *reinterpret_cast<const int32_t*>(modelRaw + 0x04);
    if (numSegments < 1) {
        return false;
    }

    const int8_t rootSeg = static_cast<int8_t>(instRaw[0x91]);
    const auto* matrices = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);

    cdc::Matrix invRoot;
    cdc::OrthonormalInverse3x4(&invRoot, matrices[rootSeg]);

    const cdc::Vector initPos = cdc::Mul3x4(invRoot, matrices[0].col3);
    cdc::Vector minV = initPos;
    cdc::Vector maxV = initPos;

    const auto* segBase = *reinterpret_cast<const uint8_t* const*>(modelRaw + 0x0c);
    for (int32_t i = 0; i < numSegments; ++i) {
        const uint8_t* seg = segBase + i * 0x40;
        cdc::Matrix relMat;
        cdc::Mul4x4(&relMat, invRoot, matrices[i]);

        const auto* segMin = reinterpret_cast<const cdc::Vector*>(seg + 0x00);
        const auto* segMax = reinterpret_cast<const cdc::Vector*>(seg + 0x10);
        const cdc::Vector mid = {
            (segMin->x + segMax->x) * 0.5f,
            (segMin->y + segMax->y) * 0.5f,
            (segMin->z + segMax->z) * 0.5f,
            (segMin->w + segMax->w) * 0.5f
        };
        const cdc::Vector center = cdc::Mul3x4(relMat, mid);
        const float halfR = segMin->w * 0.5f;

        minV.x = std::min(minV.x, center.x - halfR);
        minV.y = std::min(minV.y, center.y - halfR);
        minV.z = std::min(minV.z, center.z - halfR);
        minV.w = std::min(minV.w, center.w);

        maxV.x = std::max(maxV.x, center.x + halfR);
        maxV.y = std::max(maxV.y, center.y + halfR);
        maxV.z = std::max(maxV.z, center.z + halfR);
        maxV.w = std::max(maxV.w, center.w);
    }

    *minOut = minV;
    *maxOut = maxV;
    return true;
}

// Retail: 0x005c1860 | PDB: 0x005c33d0
uint32_t InstanceDrawable::GetLightingMode() const
{
    return 0x41u;
}

// Retail: 0x005c0c80 | PDB: 0x005c33b0
uint32_t InstanceDrawable::GetLightMask() const
{
    return (static_cast<const void*>(m_instance) == static_cast<const void*>(gameTrackerX.playerInstance)) ? 8u : 4u;
}

// Retail: 0x005c14c0 | PDB: 0x005c3900
void InstanceDrawable::Draw(const cdc::Matrix& mat, bool flag)
{
    (void)flag;

    auto* instRaw = reinterpret_cast<uint8_t*>(m_instance);
    *reinterpret_cast<uint32_t*>(instRaw + 0xa4) |= 0x200u;

    auto* obj = *reinterpret_cast<Object**>(instRaw + 0x94);
    const uint32_t oflags = *reinterpret_cast<const uint32_t*>(obj);
    if ((oflags & 0x10000000u) != 0u) {
        return;
    }

    const uint32_t flags2 = *reinterpret_cast<const uint32_t*>(instRaw + 0xa8);
    if ((flags2 & 0x400000u) != 0u) {
        return;
    }

    int fade = 0;
    int fadeType = 0;
    ComputeFadeAndLOD(&fade, &fadeType, m_instance, obj);

    const int8_t curModel = static_cast<int8_t>(instRaw[0xb0]);
    const auto* modelList = *reinterpret_cast<Model* const* const*>(reinterpret_cast<const uint8_t*>(obj) + 0x20);
    Model* model = modelList[curModel];
    if (model == nullptr) {
        return;
    }

    void* rmi = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(model) + 0x90);
    if (rmi == nullptr || fade == 0x1000) {
        return;
    }

    const uint32_t hiddenMask =
        *reinterpret_cast<const uint32_t*>(instRaw + 0xe0) |
        *reinterpret_cast<const uint32_t*>(instRaw + 0xdc);
    if (hiddenMask == 0xFFFFFFFFu) {
        return;
    }

    bool faded = false;
    if (fade != 0 && fadeType == 0) {
        RMISetOpacity(rmi, -1, 1.0f - static_cast<float>(fade) * (1.0f / 4096.0f));
        faded = true;
    }

    const cdc::Vector& amb = GetAmbientLight();
    cdc::Vector color = { amb.x * 0.3f, amb.y * 0.3f, amb.z * 0.3f, 1.0f };
    if ((*reinterpret_cast<const uint32_t*>(instRaw + 0xa8) & 0x40000000u) != 0u) {
        color.x += static_cast<float>(instRaw[0xd3]) * (1.0f / 255.0f);
        color.y += static_cast<float>(instRaw[0xd4]) * (1.0f / 255.0f);
        color.z += static_cast<float>(instRaw[0xd5]) * (1.0f / 255.0f);
    }
    color.w = 1.0f;
    RMISetColor(rmi, -1, &color);

    ApplyDrawGroupMask(rmi, hiddenMask, 1u);

    void* mesh = RMIGetRenderMesh(rmi);
    const uint32_t numBones = MeshGetNumBones(mesh);
    const cdc::Matrix* drawMatrices = &mat;
    if (numBones != 0u) {
        if (m_skeletonCount != numBones) {
            cdc::Matrix initMat;
            initMat.Identity();
            ResizeSkeletonMatrices(numBones, initMat);
        }
        const auto* boneMatrices = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);
        CalcSkeletonMatrices(model, boneMatrices, numBones, m_skeletonData);
        drawMatrices = m_skeletonData;
    }

    RMIDraw(rmi, drawMatrices);

    if (faded) {
        RMISetOpacity(rmi, -1, 1.0f);
    }
    ApplyDrawGroupMask(rmi, hiddenMask, 0u);
}

// Retail: 0x005c1700 | PDB: 0x005c3d20
void InstanceDrawable::DrawShadow(const cdc::Matrix& mat, const cdc::ISceneLight& light, bool b1, bool b2)
{
    (void)b1;
    (void)b2;

    auto* instRaw = reinterpret_cast<uint8_t*>(m_instance);
    auto* obj = *reinterpret_cast<Object**>(instRaw + 0x94);

    int fade = 0;
    int fadeType = 0;
    ComputeFadeAndLOD(&fade, &fadeType, m_instance, obj);
    if (fade >= 0x800) {
        return;
    }

    const int8_t curModel = static_cast<int8_t>(instRaw[0xb0]);
    const auto* modelList = *reinterpret_cast<Model* const* const*>(reinterpret_cast<const uint8_t*>(obj) + 0x20);
    Model* model = modelList[curModel];
    void* rmi = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(model) + 0x90);
    if (rmi == nullptr) {
        return;
    }

    void* mesh = RMIGetRenderMesh(rmi);
    if (m_modelInstance != rmi) {
        if (MeshHasShadowGeometry(mesh) == 0) {
            return;
        }
        KillSCI();
        m_sci = RMICreateShadowCasterInstance(rmi);
        m_modelInstance = rmi;
    }

    const uint32_t hiddenMask =
        *reinterpret_cast<const uint32_t*>(instRaw + 0xe0) |
        *reinterpret_cast<const uint32_t*>(instRaw + 0xdc);
    if (hiddenMask == 0xFFFFFFFFu) {
        return;
    }

    const uint32_t numBones = MeshGetNumBones(RMIGetRenderMesh(rmi));
    const cdc::Matrix* drawMatrices = &mat;
    if (numBones != 0u) {
        if (m_skeletonCount != numBones) {
            cdc::Matrix initMat;
            initMat.Identity();
            ResizeSkeletonMatrices(numBones, initMat);
        }
        const auto* boneMatrices = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);
        CalcSkeletonMatrices(model, boneMatrices, numBones, m_skeletonData);
        drawMatrices = m_skeletonData;
    }

    SCISetTransform(m_sci, drawMatrices);
    void* shadowRenderer = SceneLightGetShadowRenderer(&light);
    ShadowRendererAddCaster(shadowRenderer, m_sci);

    ApplyDrawGroupMask(rmi, hiddenMask, 0u);
}

// Retail: 0x004693a0 | PDB: 0x0055d060
void InstanceDrawable::DrawToProjector(const cdc::Matrix& mat, bool flag)
{
    (void)mat;
    (void)flag;
}

// Retail: 0x004693a0 | PDB: 0x0055d060
void InstanceDrawable::DrawWithProjector(const cdc::Matrix& mat, bool flag)
{
    (void)mat;
    (void)flag;
}
