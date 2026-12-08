#include "game/Pipe3d.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/camera/camera.h"
#include "game/fxWetDirty.h"
#include "game/gameloop.h"
#include "game/instance.h"

#include <cmath>
#include <cstdint>
#include <cstring>

// Retail globals
extern GameTracker gameTrackerX; // 0x010e52b0
extern Camera theCamera;         // 0x010fc5a0

// External retail functions
extern void DRAW_AnimateAndScroll(void* scrollInfo, void* animatedInfo); // 0x004068e0

namespace {

#ifndef TRL_USE_RETAIL_GLOBALS
static constexpr int MAX_PIPE3D_VISIBLE = 512;
static Pipe3dVisibleEntry s_pipe3dVisList[MAX_PIPE3D_VISIBLE];
static int s_pipe3dVisibleCount = 0;
#endif

inline int& GetVisibleCount()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    return *reinterpret_cast<int*>(0x010e53cc);
#else
    return s_pipe3dVisibleCount;
#endif
}

inline Pipe3dVisibleEntry* GetVisibleList()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    return reinterpret_cast<Pipe3dVisibleEntry*>(0x010efbd8);
#else
    return s_pipe3dVisList;
#endif
}

inline BaseInstance* GetMainInstanceListHead()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    return *reinterpret_cast<BaseInstance**>(0x010c59e4);
#else
    return nullptr;
#endif
}

inline BaseInstance* GetSecondaryInstanceListHead()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    return *reinterpret_cast<BaseInstance**>(0x010e5bc8);
#else
    return nullptr;
#endif
}

inline void DrawInstanceCall(BaseInstance* inst, uint32_t outcode, float dist, int fade,
                             uint32_t drawFlags, void* p5, void* p6, void* p7, void* p8)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using DrawInstFn = void(__cdecl*)(BaseInstance*, uint32_t, float, int, uint32_t, void*, void*, void*, void*);
    reinterpret_cast<DrawInstFn>(0x0040a040)(inst, outcode, dist, fade, drawFlags, p5, p6, p7, p8);
#else
    (void)inst;
    (void)outcode;
    (void)dist;
    (void)fade;
    (void)drawFlags;
    (void)p5;
    (void)p6;
    (void)p7;
    (void)p8;
#endif
}

inline int ClampFadeMin32(int fade)
{
    if (fade < 0x20) {
        return 0x20;
    }
    if (fade > 0x1000) {
        return 0x1000;
    }
    return fade;
}

// Retail: 0x00462b40 (custom register convention in retail: ecx=camera, edi=worldPos, eax=outDist)
uint16_t PIPE3D_InstanceCalcOutcode(const CameraCore* camera, const cdc::Vector* worldPos,
                                    float radius, float* outDist)
{
    *outDist = 0.0f;

    const auto* camRaw = reinterpret_cast<const uint8_t*>(camera);
    const auto* wcTransform = reinterpret_cast<const cdc::Matrix*>(camRaw + 0x20);
    const auto* wcTransform2 = reinterpret_cast<const cdc::Matrix*>(camRaw + 0x60);
    const float farPlane = *reinterpret_cast<const float*>(camRaw + 0x2b0);

    const cdc::Vector viewPos = cdc::Mul3x4(*wcTransform, *worldPos);
    const float negRadius = -radius;

    if (viewPos.x <= negRadius) {
        return 0xFFFFu;
    }
    if (radius + farPlane <= viewPos.x) {
        return 0xFFFFu;
    }
    if (viewPos.y <= negRadius) {
        return 0xFFFFu;
    }
    if (viewPos.z <= negRadius) {
        return 0xFFFFu;
    }

    const cdc::Vector3 pos3 = cdc::Vector3::Make(worldPos->x, worldPos->y, worldPos->z);
    const cdc::Vector3 p2 = (*wcTransform2) * pos3;
    if (p2.x <= negRadius) {
        return 0xFFFFu;
    }
    if (p2.y <= negRadius) {
        return 0xFFFFu;
    }

    return 0u;
}

} // namespace

// Retail: 0x00462a50 | PDB: 0x00464410
void PIPE3D_LabelInstanceListsInvisible()
{
    GetVisibleCount() = 0;

    for (BaseInstance* inst = GetMainInstanceListHead(); inst != nullptr;) {
        auto* raw = reinterpret_cast<uint8_t*>(inst);
        *reinterpret_cast<uint32_t*>(raw + 0xa4) &= ~0x200u;
        inst = *reinterpret_cast<BaseInstance**>(raw + 0x08);
    }

    for (BaseInstance* inst = GetSecondaryInstanceListHead(); inst != nullptr;) {
        auto* raw = reinterpret_cast<uint8_t*>(inst);
        *reinterpret_cast<uint32_t*>(raw + 0xa4) &= ~0x200u;
        inst = *reinterpret_cast<BaseInstance**>(raw + 0x08);
    }
}

// Retail: 0x00462aa0 | PDB: 0x00464460
void PIPE3D_InstanceShowObjectsWithStrName(StreamUnit* unit, const char* name, bool show)
{
    const int unitId = *reinterpret_cast<const int*>(unit);
    for (BaseInstance* inst = GetMainInstanceListHead(); inst != nullptr;) {
        auto* raw = reinterpret_cast<uint8_t*>(inst);
        const int16_t instUnitId = *reinterpret_cast<const int16_t*>(raw + 0xb2);
        if (static_cast<int>(instUnitId) == unitId) {
            const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(raw + 0x94);
            const char* objName = *reinterpret_cast<const char* const*>(objRaw + 0x48);
            if (objName != nullptr && std::strstr(objName, name) != nullptr) {
                uint32_t& flags = *reinterpret_cast<uint32_t*>(raw + 0xa4);
                if (show) {
                    flags &= ~0x800u;
                } else {
                    flags |= 0x800u;
                }
            }
        }
        inst = *reinterpret_cast<BaseInstance**>(raw + 0x08);
    }
}

// Retail: 0x00462b10 | PDB: 0x004644d0
void PIPE3D_SetLODModel(BaseInstance* instance, int modelIndex)
{
    auto* raw = reinterpret_cast<uint8_t*>(instance);
    const int8_t curModel = static_cast<int8_t>(raw[0xb0]);
    if (static_cast<int>(curModel) != modelIndex) {
        void* burnVerts = *reinterpret_cast<void**>(raw + 0xc8);
        if (burnVerts == nullptr) {
            raw[0xb0] = static_cast<uint8_t>(modelIndex);
        }
    }
}

// Retail: 0x00462c40 | PDB: 0x00464600
void PIPE3D_CheckInstanceVisibility(CameraCore* camera, BaseInstance* instance, Level* level)
{
    auto* instRaw = reinterpret_cast<uint8_t*>(instance);
    const int8_t curModelIdx = static_cast<int8_t>(instRaw[0xb0]);
    const int8_t lodModelIdx = static_cast<int8_t>(instRaw[0xb1]);
    const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(instRaw + 0x94);
    const auto* modelList = *reinterpret_cast<const uint8_t* const* const*>(objRaw + 0x20);

    const uint8_t* curModel = modelList[curModelIdx];
    const uint8_t* lodModel = modelList[lodModelIdx];
    const float radius = *reinterpret_cast<const float*>(lodModel + 0x3c);

    const int8_t rootSeg = static_cast<int8_t>(instRaw[0x91]);
    const auto* matrices = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);
    const cdc::Vector worldPos = matrices[rootSeg].col3;

    float dist = 0.0f;
    const uint16_t oc = PIPE3D_InstanceCalcOutcode(camera, &worldPos, radius, &dist);
    if (oc == 0xFFFFu) {
        return;
    }

    if ((static_cast<int8_t>(instRaw[0xa4]) & 0x80) == 0) {
        void* scrollInfo = *reinterpret_cast<void* const*>(curModel + 0x54);
        void* animInfo = *reinterpret_cast<void* const*>(curModel + 0x50);
        DRAW_AnimateAndScroll(scrollInfo, animInfo);
    }

    *reinterpret_cast<uint32_t*>(instRaw + 0xa4) |= 0x200u;

    if ((*reinterpret_cast<const uint32_t*>(objRaw + 0x00) & 0x10000000u) != 0u) {
        return;
    }
    if ((*reinterpret_cast<const uint32_t*>(instRaw + 0xa8) & 0x400000u) != 0u) {
        return;
    }

    int& visCount = GetVisibleCount();
    const int entryIdx = visCount++;
    Pipe3dVisibleEntry& entry = GetVisibleList()[entryIdx];
    entry.instance = instance;
    entry.outcode = oc;
    entry.reflOutcode = 0xFFFFu;
    entry.dist = dist;

    const uint8_t reflectFlag = instRaw[0xd2];
    const uint8_t flags3 = instRaw[0xac];
    auto* linkParent = *reinterpret_cast<uint8_t**>(instRaw + 0xb8);

    if (reflectFlag == 0u && (flags3 & 4u) == 0u) {
        if (linkParent == nullptr || linkParent[0xd2] == 0u) {
            return;
        }
        *reinterpret_cast<uint32_t*>(instRaw + 0x60) = *reinterpret_cast<uint32_t*>(instRaw + 0x10);
        *reinterpret_cast<uint32_t*>(instRaw + 0x64) = *reinterpret_cast<uint32_t*>(instRaw + 0x14);
        const float parentReflZ = *reinterpret_cast<const float*>(linkParent + 0x68);
        *reinterpret_cast<float*>(instRaw + 0x68) = parentReflZ;

        cdc::Vector reflPos = worldPos;
        reflPos.z = parentReflZ - (worldPos.z - parentReflZ);

        float reflDist = 0.0f;
        const uint16_t reflOc = PIPE3D_InstanceCalcOutcode(camera, &reflPos, radius, &reflDist);
        entry.reflOutcode = reflOc;
        if (reflOc == 0xFFFFu) {
            return;
        }
        instRaw[0xd2] = 1u;
        if (entry.dist >= 0.0f && reflDist > entry.dist) {
            entry.dist = reflDist;
        }
        return;
    }

    if ((flags3 & 4u) != 0u) {
        const uint8_t camFlags = *(reinterpret_cast<const uint8_t*>(&theCamera) + 0x31c);
        if ((camFlags & 0xf0u) != 0u || level == nullptr) {
            entry.reflOutcode = 0xFFFFu;
            return;
        }
        const float waterZ = *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(level) + 0x04);
        if (waterZ == -16777216.0f) { // 0xcb7a0000
            entry.reflOutcode = 0xFFFFu;
            return;
        }

        if (*reinterpret_cast<const void* const*>(instRaw + 0xe4) != nullptr) {
            const auto* offsetVec = reinterpret_cast<const cdc::Vector3*>(instRaw + 0x70);
            const cdc::Vector3 worldOff = matrices[0] * (*offsetVec);
            *reinterpret_cast<float*>(instRaw + 0x60) = worldOff.x;
            *reinterpret_cast<float*>(instRaw + 0x64) = worldOff.y;
            *reinterpret_cast<float*>(instRaw + 0x68) = waterZ;
        } else {
            std::memcpy(instRaw + 0x60, instRaw + 0x10, 16);
            float reflZ = waterZ;
            const float maxZ = *reinterpret_cast<const float*>(instRaw + 0x18) + 16.0f;
            if (reflZ > maxZ) {
                reflZ = maxZ;
            }
            *reinterpret_cast<float*>(instRaw + 0x68) = reflZ;
        }
    }

    const float reflZ = *reinterpret_cast<const float*>(instRaw + 0x68);
    cdc::Vector reflPos = worldPos;
    reflPos.z = reflZ - (worldPos.z - reflZ);

    float reflDist = 0.0f;
    const uint16_t reflOc = PIPE3D_InstanceCalcOutcode(camera, &reflPos, radius, &reflDist);
    entry.reflOutcode = reflOc;
    if (reflOc != 0xFFFFu && entry.dist >= 0.0f && reflDist > entry.dist) {
        entry.dist = reflDist;
    }
}

// Retail: 0x00462f40 | PDB: 0x00464900
void PIPE3D_InstanceListMarkVisible(StreamUnit* unit, GameTracker* gt, CameraCore* camera)
{
    (void)gt;
    const auto* unitRaw = reinterpret_cast<const uint8_t*>(unit);
    const int unitId = *reinterpret_cast<const int*>(unitRaw + 0x00);
    auto* level = *reinterpret_cast<Level* const*>(unitRaw + 0x08);

    auto* playerRaw = reinterpret_cast<uint8_t*>(gameTrackerX.playerInstance);
    if (playerRaw != nullptr && playerRaw[0xd2] == 0u) {
        *reinterpret_cast<uint32_t*>(playerRaw + 0xac) |= 4u;
    }

    for (BaseInstance* inst = GetMainInstanceListHead(); inst != nullptr;) {
        auto* raw = reinterpret_cast<uint8_t*>(inst);
        const int16_t instUnitId = *reinterpret_cast<const int16_t*>(raw + 0xb2);
        if (static_cast<int>(instUnitId) == unitId) {
            if ((*reinterpret_cast<const uint32_t*>(raw + 0xa4) & 0x800u) == 0u) {
                PIPE3D_CheckInstanceVisibility(camera, inst, level);
            }
        }
        inst = *reinterpret_cast<BaseInstance**>(raw + 0x08);
    }

    for (BaseInstance* inst = GetSecondaryInstanceListHead(); inst != nullptr;) {
        auto* raw = reinterpret_cast<uint8_t*>(inst);
        const int16_t instUnitId = *reinterpret_cast<const int16_t*>(raw + 0xb2);
        if (static_cast<int>(instUnitId) == unitId) {
            if ((*reinterpret_cast<const uint32_t*>(raw + 0xa4) & 0x800u) == 0u) {
                PIPE3D_CheckInstanceVisibility(camera, inst, level);
            }
        }
        inst = *reinterpret_cast<BaseInstance**>(raw + 0x08);
    }

    playerRaw = reinterpret_cast<uint8_t*>(gameTrackerX.playerInstance);
    if (playerRaw != nullptr) {
        *reinterpret_cast<uint32_t*>(playerRaw + 0xac) &= ~4u;
    }
}

// Retail: 0x00463000 | PDB: 0x004649c0
void PIPE3D_InstanceListMarkCostumesVisible(StreamUnit* unit, GameTracker* gt, CameraCore* camera)
{
    (void)gt;
    const auto* unitRaw = reinterpret_cast<const uint8_t*>(unit);
    const int unitId = *reinterpret_cast<const int*>(unitRaw + 0x00);
    auto* level = *reinterpret_cast<Level* const*>(unitRaw + 0x08);

    for (BaseInstance* inst = GetMainInstanceListHead(); inst != nullptr;) {
        auto* raw = reinterpret_cast<uint8_t*>(inst);
        const int16_t instUnitId = *reinterpret_cast<const int16_t*>(raw + 0xb2);
        if (static_cast<int>(instUnitId) == unitId) {
            if ((*reinterpret_cast<const uint32_t*>(raw + 0xa4) & 0x800u) == 0u) {
                const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(raw + 0x94);
                const char* objName = *reinterpret_cast<const char* const*>(objRaw + 0x48);
                if (objName != nullptr &&
                    (std::strstr(objName, "cine_lara") != nullptr ||
                     std::strstr(objName, "costume_lara") != nullptr)) {
                    PIPE3D_CheckInstanceVisibility(camera, inst, level);
                }
            }
        }
        inst = *reinterpret_cast<BaseInstance**>(raw + 0x08);
    }
}

// Retail: 0x00463090 | PDB: 0x00464a50
void PIPE3D_InstanceListTransformAndDraw(GameTracker* gt, CameraCore* camera)
{
    (void)gt;
    (void)camera;

    const auto* camRaw = reinterpret_cast<const uint8_t*>(&theCamera);
    const cdc::Vector camPos = *reinterpret_cast<const cdc::Vector*>(camRaw + 0x00);
    const float projDist = *reinterpret_cast<const float*>(camRaw + 0x2b4);
    const float fovScale = 512.0f / projDist;
    const float fovScaleSq = fovScale * fovScale;

    const int16_t camMode = *reinterpret_cast<const int16_t*>(camRaw + 0x314);
    const bool allowFarFade = (camMode != 12) && (camMode != 11);

    const int visCount = GetVisibleCount();
    Pipe3dVisibleEntry* visList = GetVisibleList();

    for (int i = 0; i < visCount; ++i) {
        Pipe3dVisibleEntry& entry = visList[i];
        BaseInstance* inst = entry.instance;
        auto* instRaw = reinterpret_cast<uint8_t*>(inst);
        const auto* objRaw = *reinterpret_cast<const uint8_t* const*>(instRaw + 0x94);

        int fade = static_cast<int>(INSTANCE_GetFadeValue(inst) * 4096.0f);
        uint32_t drawFlags = 0u;

        if (fade != 0x1000 &&
            (*reinterpret_cast<const uint32_t*>(objRaw + 0x00) & 0x200000u) != 0u &&
            instRaw[0xb1] == 0u) {
            const cdc::Vector instPos = *reinterpret_cast<const cdc::Vector*>(instRaw + 0x10);
            const float dx = instPos.x - camPos.x;
            const float dy = instPos.y - camPos.y;
            const float dz = instPos.z - camPos.z;
            const float scaledDistSq = (dx * dx + dy * dy + dz * dz) * fovScaleSq;

            const float lod1Dist = static_cast<float>(*reinterpret_cast<const int32_t*>(objRaw + 0x6c));
            const float lod2Dist = static_cast<float>(*reinterpret_cast<const int32_t*>(objRaw + 0x70));
            const int8_t lod1Model = static_cast<int8_t>(objRaw[0x74]);
            const int8_t lod2Model = static_cast<int8_t>(objRaw[0x75]);
            const int8_t curModel = static_cast<int8_t>(instRaw[0xb0]);

            if (lod2Model != -1 && scaledDistSq > lod2Dist * lod2Dist) {
                if (curModel != lod2Model) {
                    PIPE3D_SetLODModel(inst, static_cast<int>(lod2Model));
                }
            } else if (lod1Model != -1 && scaledDistSq > lod1Dist * lod1Dist) {
                if (curModel != lod1Model) {
                    PIPE3D_SetLODModel(inst, static_cast<int>(lod1Model));
                }
            } else if (curModel != 0 && *reinterpret_cast<void* const*>(instRaw + 0xc8) == nullptr) {
                instRaw[0xb0] = 0u;
            }
        }

        const uint32_t flags2 = *reinterpret_cast<const uint32_t*>(instRaw + 0xa8);
        if ((flags2 & 0x1000000u) != 0u) {
            drawFlags = 0x20u;
        }
        if ((flags2 & 0x800u) != 0u) {
            drawFlags |= 0x400u;
        }
        const int8_t fadeTypeSigned = static_cast<int8_t>(instRaw[0xd0]);
        if (fadeTypeSigned < 0) {
            drawFlags |= 0x200u;
        }
        int fadeType = static_cast<int>(instRaw[0xd0]);

        if (allowFarFade && (*reinterpret_cast<const uint32_t*>(objRaw + 0x04) & 0x8000u) != 0u) {
            const int8_t rootSeg = static_cast<int8_t>(instRaw[0x91]);
            const auto* matrices = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);
            const cdc::Vector rootPos = matrices[rootSeg].col3;
            const float dx = rootPos.x - camPos.x;
            const float dy = rootPos.y - camPos.y;
            const float dz = rootPos.z - camPos.z;
            const float scaledDistSq = (dx * dx + dy * dy + dz * dz) * fovScaleSq;

            if (scaledDistSq <= 1048576.0f) {
                if (scaledDistSq <= 230400.0f) {
                    continue;
                }
                fade = static_cast<int>((1024.0f - std::sqrt(scaledDistSq)) * 7.529411792755127f);
                fadeType = 0;
            }
        }

        if (fade == 0x1000) {
            continue;
        }

        if (fade != 0 && instRaw[0xd1] == 0u) {
            if (fadeType == 0) {
                fade = ClampFadeMin32(fade);
                DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags | 4u,
                                 nullptr, nullptr, nullptr, nullptr);
                DrawInstanceCall(inst, entry.outcode, entry.dist, fade, drawFlags,
                                 nullptr, nullptr, nullptr, nullptr);
            } else if (fadeType == 1 || fadeType == 3) {
                const uint32_t passFlag = (fadeType == 1) ? 0x0au : 0x02u;
                fade = ClampFadeMin32(fade);
                DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags | 0x14u,
                                 nullptr, nullptr, nullptr, nullptr);
                if (fadeType == 3) {
                    *reinterpret_cast<uint32_t*>(instRaw + 0xa8) |= 0x40000000u;
                }
                const int blendFade = 0x1000 - (((0x1000 - fade) * fade) / 0x1000);
                DrawInstanceCall(inst, entry.outcode, entry.dist, blendFade, drawFlags | passFlag,
                                 nullptr, nullptr, nullptr, nullptr);
                *reinterpret_cast<uint32_t*>(instRaw + 0xa8) &= ~0x40000000u;
                DrawInstanceCall(inst, entry.outcode, entry.dist, fade, drawFlags,
                                 nullptr, nullptr, nullptr, nullptr);
            } else if (fadeType == 2 || fadeType == 4) {
                const uint32_t passFlag = (fadeType == 2) ? 0x0au : 0x02u;
                if (fade < 0x800) {
                    fade = ClampFadeMin32((0x800 - fade) * 2);
                    if (fadeType == 4) {
                        *reinterpret_cast<uint32_t*>(instRaw + 0xa8) = flags2 | 0x40000000u;
                    }
                    DrawInstanceCall(inst, entry.outcode, entry.dist, fade, drawFlags | passFlag,
                                     nullptr, nullptr, nullptr, nullptr);
                    *reinterpret_cast<uint32_t*>(instRaw + 0xa8) &= ~0x40000000u;
                    DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags,
                                     nullptr, nullptr, nullptr, nullptr);
                } else {
                    fade = fade * 2 - 0x1000;
                    if (fade > 0) {
                        fade = ClampFadeMin32(fade);
                        DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags | 0x14u,
                                         nullptr, nullptr, nullptr, nullptr);
                    }
                    if (fadeType == 4) {
                        *reinterpret_cast<uint32_t*>(instRaw + 0xa8) |= 0x40000000u;
                    }
                    DrawInstanceCall(inst, entry.outcode, entry.dist, fade, drawFlags | passFlag,
                                     nullptr, nullptr, nullptr, nullptr);
                    *reinterpret_cast<uint32_t*>(instRaw + 0xa8) &= ~0x40000000u;
                }
            } else if (fadeType == 5 || fadeType == 6) {
                const uint32_t passFlag = (fadeType == 5) ? 0x08u : 0x00u;
                if (fade < 0x800) {
                    fade = ClampFadeMin32(fade * 2);
                    DrawInstanceCall(inst, entry.outcode, entry.dist, fade, drawFlags,
                                     nullptr, nullptr, nullptr, nullptr);
                    *reinterpret_cast<uint32_t*>(instRaw + 0xa8) |= 0x40000000u;
                    DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags | passFlag | 0x400u,
                                     nullptr, nullptr, nullptr, nullptr);
                    *reinterpret_cast<uint32_t*>(instRaw + 0xa8) &= ~0x40000000u;
                } else {
                    fade = fade * 2 - 0x1000;
                    if (fade > 0) {
                        fade = ClampFadeMin32(fade);
                        DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags | 0x14u,
                                         nullptr, nullptr, nullptr, nullptr);
                    }
                    *reinterpret_cast<uint32_t*>(instRaw + 0xa8) |= 0x40000000u;
                    DrawInstanceCall(inst, entry.outcode, entry.dist, fade, drawFlags | passFlag | 0x400u,
                                     nullptr, nullptr, nullptr, nullptr);
                    *reinterpret_cast<uint32_t*>(instRaw + 0xa8) &= ~0x40000000u;
                }
            } else if (fadeType == 7 || fadeType == 8) {
                const uint8_t savedR = instRaw[0xd3];
                const uint8_t savedG = instRaw[0xd4];
                const uint8_t savedB = instRaw[0xd5];
                const int scale = (fade < 0x800) ? (fade * 2) : ((0x1000 - fade) * 2);

                if (fadeType == 7) {
                    instRaw[0xd3] = static_cast<uint8_t>((static_cast<int>(savedR) * scale) / 0x1000);
                    instRaw[0xd4] = static_cast<uint8_t>((static_cast<int>(savedG) * scale) / 0x1000);
                    instRaw[0xd5] = static_cast<uint8_t>((static_cast<int>(savedB) * scale) / 0x1000);
                } else {
                    instRaw[0xd3] = static_cast<uint8_t>(((static_cast<int>(savedR) * scale) / 0x2000) + 0x80);
                    instRaw[0xd4] = static_cast<uint8_t>(((static_cast<int>(savedG) * scale) / 0x2000) + 0x80);
                    instRaw[0xd5] = static_cast<uint8_t>(((static_cast<int>(savedB) * scale) / 0x2000) + 0x80);
                }

                *reinterpret_cast<uint32_t*>(instRaw + 0xa8) = flags2 | 0x40000000u;
                DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags,
                                 nullptr, nullptr, nullptr, nullptr);
                *reinterpret_cast<uint32_t*>(instRaw + 0xa8) &= ~0x40000000u;
                instRaw[0xd3] = savedR;
                instRaw[0xd4] = savedG;
                instRaw[0xd5] = savedB;
            }

            if (entry.reflOutcode != 0xFFFFu && (instRaw[0xac] & 4u) != 0u) {
                uint32_t reflFlags = drawFlags | 0x1001u;
                int reflFade = fade;
                if (fadeType == 0) {
                    reflFlags |= 0x100u;
                } else {
                    reflFade = 0;
                }
                DrawInstanceCall(inst, entry.reflOutcode, entry.dist, reflFade, reflFlags,
                                 nullptr, nullptr, nullptr, nullptr);
            }
            continue;
        }

        const int8_t extraMode = static_cast<int8_t>(instRaw[0xd1]);
        if ((extraMode & 0x10) != 0) {
            instRaw[0xd1] = 0u;
            if (extraMode == 0x12 || extraMode == 0x13 || extraMode == 0x14 || extraMode == 0x15) {
                const uint32_t modeFlag = (extraMode == 0x14 || extraMode == 0x15) ? 0x08u : 0x00u;
                *reinterpret_cast<uint32_t*>(instRaw + 0xa8) = flags2 | 0x40000000u;
                DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags | modeFlag | 0x400u,
                                 nullptr, nullptr, nullptr, nullptr);
                *reinterpret_cast<uint32_t*>(instRaw + 0xa8) &= ~0x40000000u;
                instRaw[0xd1] = (extraMode == 0x14 || extraMode == 0x12) ? 3u : 4u;
            } else {
                const uint32_t modeFlag = (extraMode == 0x16 || extraMode == 0x17) ? 0x02u : 0x0au;
                if (extraMode == 0x16 || extraMode == 0x17) {
                    *reinterpret_cast<uint32_t*>(instRaw + 0xa8) = flags2 | 0x40000000u;
                }
                DrawInstanceCall(inst, entry.outcode, entry.dist, 0, drawFlags | modeFlag,
                                 nullptr, nullptr, nullptr, nullptr);
                *reinterpret_cast<uint32_t*>(instRaw + 0xa8) &= ~0x40000000u;
                instRaw[0xd1] = (extraMode == 0x10 || extraMode == 0x16) ? 3u : 4u;
            }

            DrawInstanceCall(inst, entry.outcode, entry.dist, 0x20, drawFlags,
                             nullptr, nullptr, nullptr, nullptr);
            instRaw[0xd1] = static_cast<uint8_t>(extraMode);
        } else {
            if (extraMode != 0) {
                fade = 0;
            }
            const uint32_t normalFlags = drawFlags | ((flags2 & 0x10000u) ? 0x800u : 0u);
            DrawInstanceCall(inst, entry.outcode, entry.dist, fade, normalFlags,
                             nullptr, nullptr, nullptr, nullptr);

            if (entry.reflOutcode != 0xFFFFu) {
                if ((instRaw[0xac] & 4u) != 0u) {
                    DrawInstanceCall(inst, entry.reflOutcode, entry.dist, fade, drawFlags | 0x1001u,
                                     nullptr, nullptr, nullptr, nullptr);
                } else if (instRaw[0xd2] != 0u) {
                    DrawInstanceCall(inst, entry.reflOutcode, entry.dist, fade, drawFlags | 1u,
                                     nullptr, nullptr, nullptr, nullptr);
                }
            }
        }

        if (static_cast<void*>(inst) == static_cast<void*>(gameTrackerX.playerInstance)) {
            if (instRaw[0xd2] == 0u && entry.reflOutcode != 0xFFFFu) {
#ifdef TRL_USE_RETAIL_GLOBALS
                const uint32_t playerFlags = *reinterpret_cast<const uint32_t*>(0x010fd708);
#else
                const uint32_t playerFlags = 0u;
#endif
                if ((playerFlags & 0x18000u) == 0u) {
                    DrawInstanceCall(inst, entry.reflOutcode, entry.dist, fade, drawFlags | 0x1001u,
                                     nullptr, nullptr, nullptr, nullptr);
                }
            }

#ifdef TRL_USE_RETAIL_GLOBALS
            const uint8_t wetDirtyEnabled = *reinterpret_cast<const uint8_t*>(0x0107f65f);
#else
            const uint8_t wetDirtyEnabled = 0u;
#endif
            if (wetDirtyEnabled != 0u) {
                uint32_t distBits = 0u;
                std::memcpy(&distBits, &entry.dist, sizeof(distBits));
                FX_WetDirtyDraw(inst,
                                reinterpret_cast<void*>(static_cast<uintptr_t>(entry.outcode)),
                                reinterpret_cast<void*>(static_cast<uintptr_t>(distBits)),
                                reinterpret_cast<void*>(static_cast<uintptr_t>(drawFlags)));
            }
        }
    }
}
