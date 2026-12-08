#include "game/Scene/Scene.h"

#include "game/BGObjectDrawable.h"
#include "game/InstanceDrawable.h"
#include "game/camera/camera.h"
#include "game/gameloop.h"
#include "game/instance.h"
#include "game/Stream/stream.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

// Retail globals
extern GameTracker gameTrackerX; // 0x010e52b0
extern Camera theCamera;         // 0x010fc5a0

namespace {

// Minimal virtual dispatch helpers for cdc::IScene, cdc::ISceneEntity,
// cdc::ISceneCellGroup, cdc::ISceneCell, cdc::IScenePortal, cdc::ISceneLight,
// cdc::IRenderDevice, cdc::IRenderLight, and cdc::IRenderTerrain.
inline void* VtblSlot(const void* obj, std::size_t byteOffset)
{
    void* const* vtbl = *reinterpret_cast<void* const* const*>(obj);
    return vtbl[byteOffset / sizeof(void*)];
}

// ---------------------------------------------------------------------------
// Local / retail state
// ---------------------------------------------------------------------------
static void* s_scene = nullptr;              // 0x011407d0 (cdc::IScene*)
static SceneLayer::StreamMode s_streamMode = SceneLayer::STREAM_MODE_NORMAL; // 0x011407d4
static bool s_sceneDirty = false;            // 0x011407d8
static bool s_relocatePending = false;       // 0x011407d9
static void* s_pointLightTemplate = nullptr; // 0x011407dc
static void* s_spotLightTemplate = nullptr;  // 0x011407e0
static cdc::Vector s_worldRelocateOffset = { 0.0f, 0.0f, 0.0f, 0.0f }; // 0x011407f0
static bool s_sceneEnabled = true;           // 0x00f17844

static std::vector<void*> s_dynamicLights;      // 0x011407e4..0x011407ec
static std::vector<void*> s_pendingPortals;     // 0x01140800..0x01140808
static std::vector<void*> s_tempRenderEntities; // 0x0114080c..0x01140814

// PDB: CellGroupUserData (size 0x50, inherits cdc::RCObject)
// Retail ctor: 0x005c2e30 | dtor: 0x005c2ef0
struct CellGroupUserData {
    uint16_t refCount;   // +0x04
    uint16_t flags;      // +0x06
    StreamUnit* unit;    // +0x08
    std::vector<CellTerrainDataEntry> terrainData; // +0x0c..0x14
    std::vector<TerrainUserData> terrainUserData;  // +0x18..0x20
    std::vector<void*> extraList;                  // +0x24..0x2c
    cdc::Vector pendingOffset;                     // +0x30
    bool streamedIn;                               // +0x40

    explicit CellGroupUserData(StreamUnit* u)
        : refCount(0)
        , flags(0)
        , unit(u)
        , pendingOffset{ 0.0f, 0.0f, 0.0f, 0.0f }
        , streamedIn(false)
    {
    }
    virtual ~CellGroupUserData() = default;
};

// PDB: TerrainCallback : cdc::ISceneTerrainCallback
// Retail BeforeDrawTerrain: 0x005c2270
class TerrainCallback {
public:
    virtual ~TerrainCallback() = default;

    // Retail: 0x005c2270 | PDB: 0x005c4560
    virtual bool BeforeDrawTerrain(cdc::IRenderTerrain* terrain, void* userData, cdc::Matrix* mat)
    {
        (void)terrain;
        if (userData == nullptr) {
            return true;
        }

        const auto* ud = static_cast<const TerrainUserData*>(userData);
        const auto* grpRaw = reinterpret_cast<const uint8_t*>(ud->group);
        const auto* lvlRaw = *reinterpret_cast<const uint8_t* const*>(grpRaw + 0x34);
        const int32_t unitId = *reinterpret_cast<const int32_t*>(lvlRaw + 0xb4);
        StreamUnit* unit = STREAM_GetStreamUnitWithID(unitId);

        const uint32_t grpFlags = *reinterpret_cast<const uint32_t*>(grpRaw + 0x20);
        if ((grpFlags & 1u) != 0u) {
            return false;
        }
        if (unit != nullptr && reinterpret_cast<const uint8_t*>(unit)[0x05] != 0u) {
            return false;
        }

        if ((grpFlags & 0x200000u) != 0u) {
            if (static_cast<const void*>(lvlRaw) != static_cast<const void*>(gameTrackerX.level)) {
                return false;
            }
            const auto* levelOffset = reinterpret_cast<const cdc::Vector*>(lvlRaw + 0x110);
            const auto* grpPos = reinterpret_cast<const cdc::Vector*>(grpRaw + 0x10);
            const float ox = *reinterpret_cast<const float*>(grpRaw + 0xa0);
            const float oy = *reinterpret_cast<const float*>(grpRaw + 0xa4);
            const float oz = *reinterpret_cast<const float*>(grpRaw + 0xa8);
            const auto* camPos = reinterpret_cast<const cdc::Vector*>(&theCamera);

            const cdc::Vector3 skyTrans = cdc::Vector3::Make(
                camPos->x + grpPos->x - levelOffset->x - ox,
                camPos->y + grpPos->y - levelOffset->y - oy,
                camPos->z + grpPos->z - levelOffset->z - oz);
            mat->SetTrans(skyTrans);
            return true;
        }

        mat->col3.x += *reinterpret_cast<const float*>(grpRaw + 0x10);
        mat->col3.y += *reinterpret_cast<const float*>(grpRaw + 0x14);
        mat->col3.z += *reinterpret_cast<const float*>(grpRaw + 0x18);
        return true;
    }
};

static TerrainCallback s_terrainCallback; // 0x00f1785c

inline void NormalizeVec(cdc::Vector& v)
{
    const float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.0f) {
        const float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
}

inline cdc::Vector CrossVec(const cdc::Vector& a, const cdc::Vector& b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
        0.0f
    };
}

inline cdc::Matrix MatrixFromAxes(const cdc::Vector& x, const cdc::Vector& y, const cdc::Vector& z)
{
    cdc::Matrix m;
    m.col0 = { x.x, x.y, x.z, 0.0f };
    m.col1 = { y.x, y.y, y.z, 0.0f };
    m.col2 = { z.x, z.y, z.z, 0.0f };
    m.col3 = { 0.0f, 0.0f, 0.0f, 1.0f };
    return m;
}

inline void* CellGroupGetCell(void* cellGroup, uint32_t idx)
{
    using Fn = void*(__thiscall*)(void*, uint32_t);
    return reinterpret_cast<Fn>(VtblSlot(cellGroup, 0x0c))(cellGroup, idx);
}

inline void CellGroupTranslate(void* cellGroup, const cdc::Vector* delta)
{
    using Fn = void(__thiscall*)(void*, const cdc::Vector*);
    reinterpret_cast<Fn>(VtblSlot(cellGroup, 0x10))(cellGroup, delta);
}

inline void CellGroupSetUserData(void* cellGroup, void* ud)
{
    using Fn = void(__thiscall*)(void*, void*);
    reinterpret_cast<Fn>(VtblSlot(cellGroup, 0x1c))(cellGroup, ud);
}

inline void* CellGroupGetUserData(void* cellGroup)
{
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(VtblSlot(cellGroup, 0x20))(cellGroup);
}

inline void CellGroupSetName(void* cellGroup, const char* name)
{
    using Fn = void(__thiscall*)(void*, const char*);
    reinterpret_cast<Fn>(VtblSlot(cellGroup, 0x24))(cellGroup, name);
}

inline void CellGroupRelease(void* cellGroup)
{
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(VtblSlot(cellGroup, 0x00))(cellGroup);
}

inline void EntitySetTransform(void* entity, const cdc::Matrix* mat)
{
    using Fn = void(__thiscall*)(void*, const cdc::Matrix*);
    reinterpret_cast<Fn>(VtblSlot(entity, 0x00))(entity, mat);
}

inline const cdc::Matrix* EntityGetTransform(void* entity)
{
    using Fn = const cdc::Matrix*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(VtblSlot(entity, 0x04))(entity);
}

inline void EntitySetDrawable(void* entity, cdc::IDrawable* drawable)
{
    using Fn = void(__thiscall*)(void*, cdc::IDrawable*);
    reinterpret_cast<Fn>(VtblSlot(entity, 0x08))(entity, drawable);
}

inline void EntitySetEnabled(void* entity, uint32_t enabled)
{
    using Fn = void(__thiscall*)(void*, uint32_t);
    reinterpret_cast<Fn>(VtblSlot(entity, 0x1c))(entity, enabled);
}

inline void EntitySetCell(void* entity, void* cell)
{
    using Fn = void(__thiscall*)(void*, void*);
    reinterpret_cast<Fn>(VtblSlot(entity, 0x24))(entity, cell);
}

inline void EntityRelease(void* entity)
{
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(VtblSlot(entity, 0x30))(entity);
}

inline void* LightGetTemplate(void* light)
{
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(VtblSlot(light, 0x38))(light);
}

inline void LightSetRange(void* light, float range)
{
    using Fn = void(__thiscall*)(void*, float);
    reinterpret_cast<Fn>(VtblSlot(light, 0x3c))(light, range);
}

inline void* LightGetInstance(void* light)
{
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(VtblSlot(light, 0x40))(light);
}

inline void LightSetMask(void* light, uint32_t mask)
{
    using Fn = void(__thiscall*)(void*, uint32_t);
    reinterpret_cast<Fn>(VtblSlot(light, 0x4c))(light, mask);
}

inline void LightSetCastShadows(void* light, uint32_t cast)
{
    using Fn = void(__thiscall*)(void*, uint32_t);
    reinterpret_cast<Fn>(VtblSlot(light, 0x50))(light, cast);
}

inline void LightInstSetIntensity(void* lightInst, float intensity)
{
    using Fn = void(__thiscall*)(void*, float);
    reinterpret_cast<Fn>(VtblSlot(lightInst, 0x0c))(lightInst, intensity);
}

inline void LightInstSetColor(void* lightInst, const cdc::Vector* color)
{
    using Fn = void(__thiscall*)(void*, const cdc::Vector*);
    reinterpret_cast<Fn>(VtblSlot(lightInst, 0x10))(lightInst, color);
}

inline void LightInstSetSpecColor(void* lightInst, const cdc::Vector* color)
{
    using Fn = void(__thiscall*)(void*, const cdc::Vector*);
    reinterpret_cast<Fn>(VtblSlot(lightInst, 0x14))(lightInst, color);
}

inline void LightInstSetSpotAngles(void* lightInst, float innerAngle, float outerAngle)
{
    using Fn = void(__thiscall*)(void*, float, float);
    reinterpret_cast<Fn>(VtblSlot(lightInst, 0x20))(lightInst, innerAngle, outerAngle);
}

inline void* SceneCreateEntity(void* scene)
{
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(VtblSlot(scene, 0x14))(scene);
}

inline void* SceneCreateLight(void* scene, void* lightTemplate)
{
    using Fn = void*(__thiscall*)(void*, void*);
    return reinterpret_cast<Fn>(VtblSlot(scene, 0x18))(scene, lightTemplate);
}

// Retail: 0x005c1fd0 | PDB: 0x005c4290
inline void* CreatePointLight(const cdc::Vector* color, const cdc::Vector* pos, float range, float intensity)
{
    if (s_scene == nullptr) {
        return nullptr;
    }
    void* light = SceneCreateLight(s_scene, s_pointLightTemplate);
    cdc::Matrix mat;
    mat.Identity();
    mat.col3 = { pos->x, pos->y, pos->z, 1.0f };
    EntitySetTransform(light, &mat);
    LightSetRange(light, range);

    void* lightInst = LightGetInstance(light);
    LightInstSetColor(lightInst, color);
    LightInstSetIntensity(lightInst, intensity);
    return light;
}

// Retail: 0x005c2480 | PDB: 0x005c4770
inline void* CreateSpotLight(const cdc::Vector* color, const cdc::Vector* pos, const cdc::Vector* dir,
                             float range, float intensity, float innerAngle, float outerAngle)
{
    if (s_scene == nullptr) {
        return nullptr;
    }
    void* light = SceneCreateLight(s_scene, s_spotLightTemplate);
    void* lightInst = LightGetInstance(light);
    LightInstSetColor(lightInst, color);
    LightInstSetIntensity(lightInst, intensity);
    LightInstSetSpotAngles(lightInst, innerAngle, outerAngle);

    cdc::Vector zAxis = *dir;
    NormalizeVec(zAxis);

    cdc::Vector xAxis;
    cdc::Vector yAxis;
    if (zAxis.z < 0.999f && zAxis.z > -0.999f) {
        const cdc::Vector up = { 0.0f, 0.0f, 1.0f, 0.0f };
        xAxis = CrossVec(up, zAxis);
        NormalizeVec(xAxis);
        yAxis = CrossVec(zAxis, xAxis);
        NormalizeVec(yAxis);
    } else {
        xAxis = { 1.0f, 0.0f, 0.0f, 0.0f };
        yAxis = { 0.0f, 1.0f, 0.0f, 0.0f };
    }

    const cdc::Matrix basis = MatrixFromAxes(xAxis, yAxis, zAxis);
    cdc::Matrix mat;
    cdc::OrthonormalInverse3x4(&mat, basis);
    mat.SetTrans(cdc::Vector3::Make(pos->x, pos->y, pos->z));

    EntitySetTransform(light, &mat);
    LightSetRange(light, range);
    return light;
}

// Retail: 0x005c26c0 | PDB: 0x005c4a10
inline void* CreateNextGenLight(uint8_t* dynLightRaw)
{
    if (s_scene == nullptr) {
        return nullptr;
    }

    void* renderLight = *reinterpret_cast<void**>(dynLightRaw + 0x60);
    using GetParamsFn = uint8_t*(__thiscall*)(void*);
    const uint8_t* params = reinterpret_cast<GetParamsFn>(VtblSlot(renderLight, 0x0c))(renderLight);
    if (params[0x18] == 0u && params[0x41c] == 0u) {
        return nullptr;
    }

    const uint32_t lightType = *reinterpret_cast<const uint32_t*>(params + 0x00);
    if (lightType == 1u) {
        const auto* instRaw = *reinterpret_cast<const uint8_t* const*>(dynLightRaw + 0x1c);
        const void* linkParent = *reinterpret_cast<void* const*>(instRaw + 0xb8);
        if (linkParent == static_cast<const void*>(gameTrackerX.playerInstance)) {
            const int16_t unitId = *reinterpret_cast<const int16_t*>(instRaw + 0xb2);
            StreamUnit* unit = STREAM_GetStreamUnitWithID(static_cast<int>(unitId));
            if (unit == nullptr) {
                return nullptr;
            }
            const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(
                reinterpret_cast<const uint8_t*>(unit) + 0x08);
            const auto* envRaw = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0xfc);
            if (envRaw[0x1c8] == 0u) {
                return nullptr;
            }
            using SetShadowFn = void(__thiscall*)(void*, uint32_t);
            reinterpret_cast<SetShadowFn>(VtblSlot(renderLight, 0x10))(renderLight, envRaw[0x1c9]);
        }
    }

    void* light = SceneCreateLight(s_scene, renderLight);
    cdc::Vector pos = {
        *reinterpret_cast<const float*>(dynLightRaw + 0x00),
        *reinterpret_cast<const float*>(dynLightRaw + 0x04),
        *reinterpret_cast<const float*>(dynLightRaw + 0x08),
        0.0f
    };
    cdc::Vector dir = {
        static_cast<float>(*reinterpret_cast<const int16_t*>(dynLightRaw + 0x50)),
        static_cast<float>(*reinterpret_cast<const int16_t*>(dynLightRaw + 0x52)),
        static_cast<float>(*reinterpret_cast<const int16_t*>(dynLightRaw + 0x54)),
        0.0f
    };

    const float dirLenSq = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
    if (dirLenSq <= 1.0e-4f) {
        const int16_t seg = *reinterpret_cast<const int16_t*>(dynLightRaw + 0x36);
        const auto* instRaw = *reinterpret_cast<const uint8_t* const*>(dynLightRaw + 0x1c);
        if (seg >= 0) {
            const auto* mats = *reinterpret_cast<const cdc::Matrix* const*>(instRaw + 0x80);
            dir = { -mats[seg].col1.x, -mats[seg].col1.y, -mats[seg].col1.z, 0.0f };
        }
    }

    cdc::Matrix mat;
    if (lightType == 1u) {
        const auto* instRaw = *reinterpret_cast<const uint8_t* const*>(dynLightRaw + 0x1c);
        if (*reinterpret_cast<void* const*>(instRaw + 0xb8) == static_cast<const void*>(gameTrackerX.playerInstance)) {
            pos.x -= dir.x * 570.0f; // 0x440e8000
            pos.y -= dir.y * 570.0f;
            pos.z -= dir.z * 570.0f;
        }
        cdc::Vector zAxis = dir;
        NormalizeVec(zAxis);
        const cdc::Vector up = { 0.0f, 0.0f, 1.0f, 0.0f };
        cdc::Vector xAxis = CrossVec(up, zAxis);
        NormalizeVec(xAxis);
        cdc::Vector yAxis = CrossVec(zAxis, xAxis);
        NormalizeVec(yAxis);
        mat = MatrixFromAxes(xAxis, yAxis, zAxis);
    } else {
        mat.Identity();
    }

    mat.SetTrans(cdc::Vector3::Make(pos.x, pos.y, pos.z));
    EntitySetTransform(light, &mat);
    return light;
}

// Retail: 0x005c2a10 | PDB: 0x005c4dc0
inline float GetDistanceToLight(void* light, const cdc::Vector& point)
{
    const cdc::Matrix* mat = EntityGetTransform(light);
    const cdc::Vector lightPos = mat->col3;

    void* tmpl = LightGetTemplate(light);
    using GetParamsFn = const uint8_t*(__thiscall*)(void*);
    const uint8_t* params = reinterpret_cast<GetParamsFn>(VtblSlot(tmpl, 0x0c))(tmpl);
    const uint32_t lightType = *reinterpret_cast<const uint32_t*>(params + 0x00);
    const float range = *reinterpret_cast<const float*>(params + 0x04);

    const cdc::Vector diff = { point.x - lightPos.x, point.y - lightPos.y, point.z - lightPos.z, 0.0f };

    float result = 0.0f;
    if (lightType == 0u) {
        const float dist = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
        result = dist - range;
    } else if (lightType == 1u || lightType == 2u) {
        const cdc::Vector fwdLocal = { 0.0f, 0.0f, 1.0f, 0.0f };
        const cdc::Vector fwd = cdc::Mul3x3(*mat, fwdLocal);
        const float tRaw = (diff.x * fwd.x + diff.y * fwd.y + diff.z * fwd.z) / range;
        const float t = std::max(0.0f, std::min(1.0f, tRaw));
        const cdc::Vector closest = {
            lightPos.x + fwd.x * (t * range) - point.x,
            lightPos.y + fwd.y * (t * range) - point.y,
            lightPos.z + fwd.z * (t * range) - point.z,
            0.0f
        };
        const float dist = std::sqrt(closest.x * closest.x + closest.y * closest.y + closest.z * closest.z);
        if (lightType == 2u) {
            const float coneWidth = *reinterpret_cast<const float*>(params + 0x10);
            result = dist - (coneWidth * 0.5f) * t;
        } else {
            const float spotRad = *reinterpret_cast<const float*>(params + 0x14);
            result = dist - spotRad;
        }
    }

    return (result > 0.0f) ? result : 0.0f;
}

// Retail: 0x005c1db0 | PDB: 0x005c4070
void UpdateInstances()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    BaseInstance* lists[2] = {
        *reinterpret_cast<BaseInstance**>(0x010c59e4),
        *reinterpret_cast<BaseInstance**>(0x010e5bc8)
    };
#else
    BaseInstance* lists[2] = { nullptr, nullptr };
#endif

    for (int listIdx = 0; listIdx < 2; ++listIdx) {
        for (BaseInstance* inst = lists[listIdx]; inst != nullptr;) {
            auto* raw = reinterpret_cast<uint8_t*>(inst);
            const int16_t unitId = *reinterpret_cast<const int16_t*>(raw + 0xb2);
            StreamUnit* unit = STREAM_GetStreamUnitWithID(static_cast<int>(unitId));
            const bool unitHidden = (unit == nullptr) || (reinterpret_cast<const uint8_t*>(unit)[0x05] != 0u);

            void* entity = *reinterpret_cast<void**>(raw + 0xfc);
            if (entity == nullptr && !unitHidden) {
                SceneLayer::AddInstance(inst);
                entity = *reinterpret_cast<void**>(raw + 0xfc);
            }

            const uint32_t flags = *reinterpret_cast<const uint32_t*>(raw + 0xa4);
            const auto* matrices = *reinterpret_cast<const cdc::Matrix* const*>(raw + 0x80);
            if ((flags & 0x800u) == 0u && !unitHidden && matrices != nullptr && entity != nullptr) {
                if (listIdx == 1 && unit != nullptr) {
                    void* cellGroup = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(unit) + 0x58);
                    if (cellGroup != nullptr) {
                        EntitySetCell(entity, CellGroupGetCell(cellGroup, 0u));
                    }
                }
                EntitySetEnabled(entity, 1u);
                const int8_t rootSeg = static_cast<int8_t>(raw[0x91]);
                EntitySetTransform(entity, &matrices[rootSeg]);
            } else if (entity != nullptr) {
                EntitySetEnabled(entity, 0u);
            }

            inst = *reinterpret_cast<BaseInstance**>(raw + 0x08);
        }
    }
}

// Retail: 0x005c1f40 | PDB: 0x005c4200
void UpdateBGObjects()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    for (uint8_t* unitRaw = reinterpret_cast<uint8_t*>(0x01158238);
         unitRaw < reinterpret_cast<uint8_t*>(0x01158518);
         unitRaw += 0x5c) {
        if (unitRaw[0x04] != 2u) {
            continue;
        }
        const bool hidden = (unitRaw[0x05] != 0u);
        const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(unitRaw + 0x08);
        const auto* terrainRaw = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x00);
        const uint32_t count = *reinterpret_cast<const uint32_t*>(terrainRaw + 0x28);
        uint8_t* bgBase = *reinterpret_cast<uint8_t* const*>(terrainRaw + 0x2c);

        for (uint32_t i = 0; i < count; ++i) {
            uint8_t* bg = bgBase + i * 0xf0;
            void* entity = *reinterpret_cast<void**>(bg + 0xe8);
            if (entity != nullptr) {
                EntitySetEnabled(entity, hidden ? 0u : 1u);
                if (!hidden) {
                    EntitySetTransform(entity, reinterpret_cast<const cdc::Matrix*>(bg + 0x40));
                }
            }
        }
    }
#endif
}

// Retail: 0x005c2120 | PDB: 0x005c4410
void UpdateTranslations()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    for (uint8_t* unitRaw = reinterpret_cast<uint8_t*>(0x01158238);
         unitRaw < reinterpret_cast<uint8_t*>(0x01158238 + 8 * 0x5c);
         unitRaw += 0x5c) {
        if (unitRaw[0x04] != 2u) {
            continue;
        }
        void* cellGroup = *reinterpret_cast<void**>(unitRaw + 0x58);
        if (cellGroup == nullptr) {
            continue;
        }
        auto* ud = static_cast<CellGroupUserData*>(CellGroupGetUserData(cellGroup));
        const cdc::Vector delta = {
            ud->pendingOffset.x - s_worldRelocateOffset.x,
            ud->pendingOffset.y - s_worldRelocateOffset.y,
            ud->pendingOffset.z - s_worldRelocateOffset.z,
            0.0f
        };
        if (delta.x != 0.0f || delta.y != 0.0f || delta.z != 0.0f) {
            CellGroupTranslate(cellGroup, &delta);
            s_sceneDirty = true;

            const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(unitRaw + 0x08);
            const auto* lightList = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x100);
            const uint32_t numLights = *reinterpret_cast<const uint32_t*>(lightList + 0x00);
            for (uint32_t i = 0; i < numLights; ++i) {
                void* sceneLight = *reinterpret_cast<void* const*>(lightList + 0xa4 + i * 0xa0);
                cdc::Matrix mat = *EntityGetTransform(sceneLight);
                mat.col3.x += delta.x;
                mat.col3.y += delta.y;
                mat.col3.z += delta.z;
                EntitySetTransform(sceneLight, &mat);
            }
        }
        ud->pendingOffset = { 0.0f, 0.0f, 0.0f, 0.0f };
    }
#endif
    s_worldRelocateOffset = { 0.0f, 0.0f, 0.0f, 0.0f };
    s_relocatePending = false;
}

// Retail: 0x005c2bf0 | PDB: 0x005c4fa0
void UpdateStaticLights()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using IsCineFn = bool(__cdecl*)(int);
    const bool inCine = reinterpret_cast<IsCineFn>(0x004e5580)(0);
    using GetCineNameFn = const char*(__cdecl*)();

    for (uint32_t off = 0; off < 0x2e0u; off += 0x5cu) {
        auto* unitRaw = reinterpret_cast<uint8_t*>(0x01158238 + off);
        if (unitRaw[0x04] != 2u) {
            continue;
        }
        const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(unitRaw + 0x08);
        const auto* lightList = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x100);
        const uint32_t numLights = *reinterpret_cast<const uint32_t*>(lightList + 0x00);

        for (uint32_t i = 0; i < numLights; ++i) {
            const uint8_t* entry = lightList + 0x96 + i * 0xa0;
            void* sceneLight = *reinterpret_cast<void* const*>(entry + 0x0e);
            if (sceneLight == nullptr) {
                continue;
            }

            bool enabled = false;
            float fadeScale = 1.0f;

            if (unitRaw[0x05] == 0u) {
                bool allow = true;
                if (inCine) {
                    if (entry[0x00] == 0u) {
                        allow = false;
                    } else {
                        const char* cineFilter = *reinterpret_cast<const char* const*>(entry + 0x0a);
                        if (cineFilter != nullptr && cineFilter[0] != '\0') {
                            const char* curCine = reinterpret_cast<GetCineNameFn>(0x0041e520)();
                            if (curCine == nullptr || std::strcmp(curCine, cineFilter) != 0) {
                                allow = false;
                            }
                        }
                    }
                } else if (entry[-0x01] == 0u) {
                    allow = false;
                }

                if (allow) {
                    if (entry[-0x0e] != 0u) {
                        const cdc::Vector camPos = *reinterpret_cast<const cdc::Vector*>(&theCamera);
                        const float dist = GetDistanceToLight(sceneLight, camPos);
                        const float fadeDist = *reinterpret_cast<const float*>(entry - 0x0a);
                        const float maxDist = *reinterpret_cast<const float*>(entry - 0x12);
                        const float halfFade = fadeDist * 0.5f;
                        const float thirtyPct = maxDist * 0.3f;
                        const float margin = std::min(halfFade, thirtyPct);
                        const float cutoff = maxDist + (fadeDist - margin);
                        if (dist < cutoff) {
                            const float fadeStart = cutoff - fadeDist;
                            if (dist >= fadeStart) {
                                fadeScale = 1.0f - (dist - fadeStart) / fadeDist;
                            }
                            enabled = true;
                        }
                    } else {
                        enabled = true;
                    }
                }
            }

            EntitySetEnabled(sceneLight, enabled ? 1u : 0u);
            if (enabled) {
                float baseIntensity = 1.0f;
                if (entry[-0x32] != 0u) {
                    baseIntensity = *reinterpret_cast<const float*>(entry - 0x3e);
                } else {
                    void* tmpl = LightGetTemplate(sceneLight);
                    using GetParamsFn = const uint8_t*(__thiscall*)(void*);
                    const uint8_t* params = reinterpret_cast<GetParamsFn>(VtblSlot(tmpl, 0x0c))(tmpl);
                    baseIntensity = *reinterpret_cast<const float*>(params + 0x08);
                }
                LightInstSetIntensity(LightGetInstance(sceneLight), baseIntensity * fadeScale);
            }
        }
    }
#endif
}

// Retail: 0x005c3980 | PDB: 0x005c5c30
void UpdateDynamicLights()
{
    for (void* light : s_dynamicLights) {
        (void)LightGetTemplate(light);
        EntityRelease(light);
    }
    s_dynamicLights.clear();

#ifdef TRL_USE_RETAIL_GLOBALS
    const int nextGenMode = *reinterpret_cast<const int*>(0x01002428);
    for (int idx = 0; idx < 16; ++idx) {
        auto* dl = reinterpret_cast<uint8_t*>(0x010e4c60 + idx * 0x64);
        auto* inst = *reinterpret_cast<const uint8_t* const*>(dl + 0x1c);
        if (inst == nullptr) {
            continue;
        }
        if (*reinterpret_cast<const uint8_t*>(0x010e4c50 + idx) == 0u) {
            continue;
        }

        const float r = *reinterpret_cast<const float*>(dl + 0x10);
        const float g = *reinterpret_cast<const float*>(dl + 0x14);
        const float b = *reinterpret_cast<const float*>(dl + 0x18);
        if (r == 0.0f && g == 0.0f && b == 0.0f) {
            if (nextGenMode == 0 || *reinterpret_cast<void* const*>(dl + 0x60) == nullptr) {
                continue;
            }
        }

        const int16_t unitId = *reinterpret_cast<const int16_t*>(inst + 0xb2);
        StreamUnit* unit = STREAM_GetStreamUnitWithID(static_cast<int>(unitId));
        if (unit == nullptr || reinterpret_cast<const uint8_t*>(unit)[0x05] != 0u) {
            continue;
        }

        void* sceneLight = nullptr;
        if (nextGenMode != 0 && *reinterpret_cast<void* const*>(dl + 0x60) != nullptr) {
            sceneLight = CreateNextGenLight(dl);
        } else {
            const float maxC = std::max(r, std::max(g, b));
            float scale = 1.0f / 255.0f;
            float intensity = 1.0f;
            if (maxC > 255.0f) {
                scale = 1.0f / maxC;
                intensity = maxC * (1.0f / 255.0f);
            }
            const cdc::Vector color = { r * scale, g * scale, b * scale, 1.0f };
            const cdc::Vector pos = {
                *reinterpret_cast<const float*>(dl + 0x00),
                *reinterpret_cast<const float*>(dl + 0x04),
                *reinterpret_cast<const float*>(dl + 0x08),
                1.0f
            };
            const float range = *reinterpret_cast<const float*>(dl + 0x0c);
            const int16_t outerAngle = *reinterpret_cast<const int16_t*>(dl + 0x58);
            if (outerAngle == 0) {
                sceneLight = CreatePointLight(&color, &pos, range, intensity);
            } else {
                const cdc::Vector dir = {
                    static_cast<float>(*reinterpret_cast<const int16_t*>(dl + 0x50)),
                    static_cast<float>(*reinterpret_cast<const int16_t*>(dl + 0x52)),
                    static_cast<float>(*reinterpret_cast<const int16_t*>(dl + 0x54)),
                    0.0f
                };
                const int16_t innerAngle = *reinterpret_cast<const int16_t*>(dl + 0x56);
                sceneLight = CreateSpotLight(&color, &pos, &dir, range, intensity,
                                             static_cast<float>(innerAngle),
                                             static_cast<float>(outerAngle));
            }
        }

        if (sceneLight != nullptr) {
            void* cellGroup = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(unit) + 0x58);
            if (cellGroup != nullptr) {
                EntitySetCell(sceneLight, CellGroupGetCell(cellGroup, 0u));
            }
            s_dynamicLights.push_back(sceneLight);
        }
    }
#endif
}

} // namespace

namespace SceneLayer {

// Retail: 0x005c1b00 | PDB: 0x005c3df0
void Init()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using InitSceneSysFn = void(__cdecl*)();
    reinterpret_cast<InitSceneSysFn>(0x00ed6ed0)();

    void* sceneMgr = *reinterpret_cast<void**>(0x01392df8);
    void* renderDev = *reinterpret_cast<void**>(0x0117a44c);
    const uint32_t arg1 = *reinterpret_cast<const uint32_t*>(0x00f17854);
    const uint32_t arg2 = *reinterpret_cast<const uint32_t*>(0x00f17858);

    using CreateSceneFn = void*(__thiscall*)(void*, void*, uint32_t, uint32_t);
    s_scene = reinterpret_cast<CreateSceneFn>(0x00ed7360)(sceneMgr, renderDev, arg1, arg2);

    using SetFlagFn = void(__thiscall*)(void*, uint32_t);
    reinterpret_cast<SetFlagFn>(VtblSlot(s_scene, 0x30))(s_scene, 0u);

    using SetTerrainCbFn = void(__thiscall*)(void*, void*);
    reinterpret_cast<SetTerrainCbFn>(VtblSlot(s_scene, 0x20))(s_scene, &s_terrainCallback);

    // Build quadratic falloff LUT (1 - (i/255)^2) for point & spot light templates
    alignas(16) uint8_t lightParams[0x18c0] = {};
    *reinterpret_cast<float*>(lightParams + 0x04) = 1.0f;
    *reinterpret_cast<float*>(lightParams + 0x08) = 1.0f;
    lightParams[0x18] = 1u;
    lightParams[0x41c] = 1u;
    *reinterpret_cast<float*>(lightParams + 0x820) = 0.02f;
    for (int i = 0; i < 256; ++i) {
        const float t = static_cast<float>(i) * (1.0f / 255.0f);
        const float falloff = 1.0f - t * t;
        *reinterpret_cast<float*>(lightParams + 0x1c + i * 4) = falloff;
        *reinterpret_cast<float*>(lightParams + 0x420 + i * 4) = falloff;
    }

    using CreateRenderLightFn = void*(__thiscall*)(void*, void*);
    *reinterpret_cast<uint32_t*>(lightParams + 0x00) = 0u;
    s_pointLightTemplate = reinterpret_cast<CreateRenderLightFn>(VtblSlot(renderDev, 0xc4))(renderDev, lightParams);
    *reinterpret_cast<uint32_t*>(lightParams + 0x00) = 1u;
    s_spotLightTemplate = reinterpret_cast<CreateRenderLightFn>(VtblSlot(renderDev, 0xc4))(renderDev, lightParams);
#else
    (void)s_terrainCallback;
#endif
}

// Retail: 0x005c1c10 | PDB: 0x005c3ef0
void Destroy()
{
    if (s_pointLightTemplate != nullptr) {
        using ReleaseFn = void(__thiscall*)(void*);
        reinterpret_cast<ReleaseFn>(VtblSlot(s_pointLightTemplate, 0x08))(s_pointLightTemplate);
        s_pointLightTemplate = nullptr;
    }
    if (s_spotLightTemplate != nullptr) {
        using ReleaseFn = void(__thiscall*)(void*);
        reinterpret_cast<ReleaseFn>(VtblSlot(s_spotLightTemplate, 0x08))(s_spotLightTemplate);
        s_spotLightTemplate = nullptr;
    }
    if (s_scene != nullptr) {
        using ReleaseFn = void(__thiscall*)(void*);
        reinterpret_cast<ReleaseFn>(VtblSlot(s_scene, 0x00))(s_scene);
        s_scene = nullptr;
    }
#ifdef TRL_USE_RETAIL_GLOBALS
    using DestroySceneSysFn = void(__cdecl*)();
    reinterpret_cast<DestroySceneSysFn>(0x00ed7010)();
#endif
}

// Retail: 0x005c1c60 | PDB: 0x005c3f20
void SetEnabled(bool enabled)
{
    s_sceneEnabled = enabled;
}

// Retail: 0x005c1c70 | PDB: 0x005c3f30
void SetStreamMode(StreamMode mode)
{
    s_streamMode = mode;
}

void SetStreamMode(bool mode)
{
    SetStreamMode(mode ? STREAM_MODE_TRACK : STREAM_MODE_NORMAL);
}

// Retail: 0x005c1c80 | PDB: 0x005c3f40
void StreamUnitDataDumped(StreamUnit* unit)
{
    if (unit == nullptr) {
        return;
    }
    auto* unitRaw = reinterpret_cast<uint8_t*>(unit);
    void* cellGroup = *reinterpret_cast<void**>(unitRaw + 0x58);
    if (cellGroup == nullptr) {
        return;
    }

    const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(unitRaw + 0x08);
    const auto* terrainRaw = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x00);
    const uint32_t numBG = *reinterpret_cast<const uint32_t*>(terrainRaw + 0x28);
    uint8_t* bgBase = *reinterpret_cast<uint8_t* const*>(terrainRaw + 0x2c);

    for (uint32_t i = 0; i < numBG; ++i) {
        void*& bgEntity = *reinterpret_cast<void**>(bgBase + i * 0xf0 + 0xe8);
        if (bgEntity != nullptr) {
            EntityRelease(bgEntity);
            bgEntity = nullptr;
        }
    }

    void* cell = CellGroupGetCell(cellGroup, 0u);
    using ClearCellFn = void(__thiscall*)(void*);
    reinterpret_cast<ClearCellFn>(VtblSlot(cell, 0x08))(cell);
}

// Retail: 0x005c1d00 | PDB: 0x005c3fc0
void AddInstance(BaseInstance* instance)
{
    if (s_scene == nullptr || instance == nullptr) {
        return;
    }
    auto* raw = reinterpret_cast<uint8_t*>(instance);
    void* entity = SceneCreateEntity(s_scene);
    *reinterpret_cast<void**>(raw + 0xfc) = entity;

    auto* drawable = new InstanceDrawable(instance);
    EntitySetDrawable(entity, drawable);

    const int16_t unitId = *reinterpret_cast<const int16_t*>(raw + 0xb2);
    StreamUnit* unit = STREAM_GetStreamUnitWithID(static_cast<int>(unitId));
    if (unit != nullptr) {
        void* cellGroup = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(unit) + 0x58);
        if (cellGroup != nullptr) {
            EntitySetCell(entity, CellGroupGetCell(cellGroup, 0u));
        }
    }
}

// Retail: 0x005c1d80 | PDB: 0x005c4040
void RemoveInstance(BaseInstance* instance)
{
    if (s_scene == nullptr || instance == nullptr) {
        return;
    }
    auto* raw = reinterpret_cast<uint8_t*>(instance);
    void*& entity = *reinterpret_cast<void**>(raw + 0xfc);
    if (entity != nullptr) {
        EntityRelease(entity);
        entity = nullptr;
    }
}

// Retail: 0x005c2090 | PDB: 0x005c4380
void RelocateWorld(const cdc::Vector3& offset)
{
    if (!s_sceneEnabled || s_scene == nullptr) {
        return;
    }
    const cdc::Vector v = { offset.x, offset.y, offset.z, 0.0f };
    using RelocateFn = void(__thiscall*)(void*, const cdc::Vector*);
    reinterpret_cast<RelocateFn>(VtblSlot(s_scene, 0x40))(s_scene, &v);
    s_worldRelocateOffset.x += offset.x;
    s_worldRelocateOffset.y += offset.y;
    s_worldRelocateOffset.z += offset.z;
}

// Retail: 0x005c20d0 | PDB: 0x005c43c0
void RelocateUnit(StreamUnit* unit, const cdc::Vector3& offset)
{
    if (unit == nullptr) {
        return;
    }
    void* cellGroup = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(unit) + 0x58);
    if (cellGroup == nullptr) {
        return;
    }
    if (!s_sceneEnabled) {
        const cdc::Vector v = { offset.x, offset.y, offset.z, 0.0f };
        CellGroupTranslate(cellGroup, &v);
        return;
    }
    auto* ud = static_cast<CellGroupUserData*>(CellGroupGetUserData(cellGroup));
    ud->pendingOffset.x += offset.x;
    ud->pendingOffset.y += offset.y;
    ud->pendingOffset.z += offset.z;
    s_relocatePending = true;
}

// Retail: 0x005c2360 | PDB: 0x005c4650
void StreamOut(StreamUnit* unit)
{
    if (s_scene == nullptr || unit == nullptr) {
        return;
    }
    auto* unitRaw = reinterpret_cast<uint8_t*>(unit);
    void*& cellGroup = *reinterpret_cast<void**>(unitRaw + 0x58);
    if (cellGroup == nullptr) {
        return;
    }

    (void)CellGroupGetUserData(cellGroup);

    const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(unitRaw + 0x08);
    const auto* terrainRaw = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x00);
    const uint32_t numBG = *reinterpret_cast<const uint32_t*>(terrainRaw + 0x28);
    uint8_t* bgBase = *reinterpret_cast<uint8_t* const*>(terrainRaw + 0x2c);
    for (uint32_t i = 0; i < numBG; ++i) {
        void*& bgEntity = *reinterpret_cast<void**>(bgBase + i * 0xf0 + 0xe8);
        if (bgEntity != nullptr) {
            EntityRelease(bgEntity);
            bgEntity = nullptr;
        }
    }

    auto* lightList = *reinterpret_cast<uint8_t* const*>(levelRaw + 0x100);
    const uint32_t numLights = *reinterpret_cast<const uint32_t*>(lightList + 0x00);
    for (uint32_t i = 0; i < numLights; ++i) {
        void*& sceneLight = *reinterpret_cast<void**>(lightList + 0xa4 + i * 0xa0);
        if (sceneLight != nullptr) {
            EntityRelease(sceneLight);
            sceneLight = nullptr;
        }
    }

    void* cell = CellGroupGetCell(cellGroup, 0u);
    for (std::size_t i = 0; i < s_pendingPortals.size(); ++i) {
        void* portal = s_pendingPortals[i];
        using GetFromCellFn = void*(__thiscall*)(void*);
        if (reinterpret_cast<GetFromCellFn>(VtblSlot(portal, 0x0c))(portal) == cell) {
            using ReleasePortalFn = void(__thiscall*)(void*);
            reinterpret_cast<ReleasePortalFn>(VtblSlot(portal, 0x00))(portal);
            s_pendingPortals[i] = s_pendingPortals.back();
            s_pendingPortals.pop_back();
            --i;
        }
    }

    CellGroupRelease(cellGroup);
    cellGroup = nullptr;
}

// Retail: 0x005c2f70 | PDB: 0x005c5330
void PreStreamIn(StreamUnit* unit)
{
    if (s_scene == nullptr || unit == nullptr) {
        return;
    }
    auto* unitRaw = reinterpret_cast<uint8_t*>(unit);
    if (*reinterpret_cast<void**>(unitRaw + 0x58) != nullptr) {
        return;
    }

    using CreateCellGroupFn = void*(__thiscall*)(void*, void*);
#ifdef TRL_USE_RETAIL_GLOBALS
    void* cellGroupDesc = reinterpret_cast<void*>(0x00f1786c);
#else
    void* cellGroupDesc = nullptr;
#endif
    void* cellGroup = reinterpret_cast<CreateCellGroupFn>(VtblSlot(s_scene, 0x08))(s_scene, cellGroupDesc);
    *reinterpret_cast<void**>(unitRaw + 0x58) = cellGroup;

    auto* ud = new CellGroupUserData(unit);
    CellGroupSetUserData(cellGroup, ud);

    const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(unitRaw + 0x08);
    const auto* levelOffset = reinterpret_cast<const cdc::Vector*>(levelRaw + 0x110);
    const cdc::Vector negOffset = { -levelOffset->x, -levelOffset->y, -levelOffset->z, -levelOffset->w };
    CellGroupTranslate(cellGroup, &negOffset);

    const char* unitName = reinterpret_cast<const char*>(unitRaw + 0x0c);
    CellGroupSetName(cellGroup, unitName);

    const bool expandPortals =
        (std::strncmp(unitName, "vtrain", 6) == 0) || (std::strncmp(unitName, "vehone", 6) == 0);

    void* cell = CellGroupGetCell(cellGroup, 0u);
    const auto* terrainRaw = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x00);
    const uint32_t numPortals = *reinterpret_cast<const uint32_t*>(terrainRaw + 0x0c);
    const auto* portalsBase = *reinterpret_cast<const uint8_t* const*>(terrainRaw + 0x10);

    using AddPortalFn = void(__thiscall*)(void*, uint32_t, const cdc::Vector*, uint32_t);
    for (uint32_t i = 0; i < numPortals; ++i) {
        const auto* quad = reinterpret_cast<const cdc::Vector*>(portalsBase + i * 0xa0 + 0x50);
        if (expandPortals) {
            cdc::Vector centroid = {
                (quad[0].x + quad[1].x + quad[2].x + quad[3].x) * 0.25f,
                (quad[0].y + quad[1].y + quad[2].y + quad[3].y) * 0.25f,
                (quad[0].z + quad[1].z + quad[2].z + quad[3].z) * 0.25f,
                (quad[0].w + quad[1].w + quad[2].w + quad[3].w) * 0.25f
            };
            cdc::Vector expanded[4];
            for (int v = 0; v < 4; ++v) {
                expanded[v] = {
                    quad[v].x * 2.0f - centroid.x,
                    quad[v].y * 2.0f - centroid.y,
                    quad[v].z * 2.0f - centroid.z,
                    quad[v].w * 2.0f - centroid.w
                };
            }
            reinterpret_cast<AddPortalFn>(VtblSlot(cell, 0x10))(cell, 0u, expanded, 4u);
        } else {
            reinterpret_cast<AddPortalFn>(VtblSlot(cell, 0x10))(cell, 0u, quad, 4u);
        }
    }

    auto* lightList = *reinterpret_cast<uint8_t* const*>(levelRaw + 0x100);
    const uint32_t numLights = *reinterpret_cast<const uint32_t*>(lightList + 0x00);
    for (uint32_t i = 0; i < numLights; ++i) {
        uint8_t* entry = lightList + 0x70 + i * 0xa0;
        uint8_t* tmplData = *reinterpret_cast<uint8_t**>(entry - 0x1c);
        void* renderLight = *reinterpret_cast<void**>(tmplData + 0x18c0);
#ifdef TRL_USE_RETAIL_GLOBALS
        if (renderLight == nullptr) {
            alignas(16) uint8_t copyParams[0x18c4];
            std::memcpy(copyParams, tmplData, 0x18c4);
            void* tex = *reinterpret_cast<void**>(copyParams + 0xc30);
            if (tex != nullptr) {
                using ResolveTexFn = void*(__cdecl*)(void*);
                *reinterpret_cast<void**>(copyParams + 0xc30) = reinterpret_cast<ResolveTexFn>(0x0040e200)(tex);
            }
            void* renderDev = *reinterpret_cast<void**>(0x0117a44c);
            using CreateRenderLightFn = void*(__thiscall*)(void*, void*);
            renderLight = reinterpret_cast<CreateRenderLightFn>(VtblSlot(renderDev, 0xc4))(renderDev, copyParams);
            *reinterpret_cast<void**>(tmplData + 0x18c0) = renderLight;
        }
#endif
        if (renderLight == nullptr) {
            continue;
        }

        void* sceneLight = SceneCreateLight(s_scene, renderLight);
        EntitySetEnabled(sceneLight, 0u);
        using SetFlag14Fn = void(__thiscall*)(void*, uint32_t);
        reinterpret_cast<SetFlag14Fn>(VtblSlot(sceneLight, 0x14))(sceneLight, 0u);
        EntitySetCell(sceneLight, cell);
        LightSetCastShadows(sceneLight, (entry[0x2b] == 0u) ? 1u : 0u);

        if (entry[0x00] != 0u) {
            LightSetRange(sceneLight, *reinterpret_cast<const float*>(entry - 0x04));
        }

        void* lightInst = LightGetInstance(sceneLight);
        if (entry[-0x08] != 0u) {
            const cdc::Vector diffColor = {
                static_cast<float>(entry[-0x0b]) * (1.0f / 255.0f),
                static_cast<float>(entry[-0x0a]) * (1.0f / 255.0f),
                static_cast<float>(entry[-0x09]) * (1.0f / 255.0f),
                1.0f
            };
            LightInstSetColor(lightInst, &diffColor);
        }
        if (entry[0x08] != 0u) {
            const cdc::Vector specColor = {
                static_cast<float>(entry[0x01]) * (1.0f / 255.0f),
                static_cast<float>(entry[0x02]) * (1.0f / 255.0f),
                static_cast<float>(entry[0x03]) * (1.0f / 255.0f),
                1.0f
            };
            LightInstSetSpecColor(lightInst, &specColor);
        }
        if (entry[-0x0c] != 0u) {
            LightInstSetIntensity(lightInst, *reinterpret_cast<const float*>(entry - 0x18));
        }

        cdc::Matrix mat;
        std::memcpy(&mat, entry - 0x60, sizeof(cdc::Matrix));
        mat.col3.x += negOffset.x;
        mat.col3.y += negOffset.y;
        mat.col3.z += negOffset.z;
        EntitySetTransform(sceneLight, &mat);

        uint32_t lightMask = 0u;
        if (entry[0x29] != 0u) lightMask |= 2u;
        if (entry[0x28] != 0u) lightMask |= 4u;
        if (entry[0x27] != 0u) lightMask |= 8u;
        if (entry[0x2a] != 0u) lightMask |= 1u;
        LightSetMask(sceneLight, lightMask);

        *reinterpret_cast<void**>(entry + 0x34) = sceneLight;
    }
}

// Retail: 0x005c33e0 | PDB: 0x005c5780
void PostStreamIn(StreamUnit* unit)
{
    if (unit == nullptr) {
        return;
    }
    auto* unitRaw = reinterpret_cast<uint8_t*>(unit);
    const auto* levelRaw = *reinterpret_cast<const uint8_t* const*>(unitRaw + 0x08);

    if (!s_sceneEnabled) {
        const auto* lightList = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x100);
        const uint32_t numLights = *reinterpret_cast<const uint32_t*>(lightList + 0x00);
        for (uint32_t i = 0; i < numLights; ++i) {
            void* sceneLight = *reinterpret_cast<void* const*>(lightList + 0xa4 + i * 0xa0);
            if (sceneLight != nullptr) {
                EntitySetEnabled(sceneLight, 0u);
            }
        }
        return;
    }

    void* cellGroup = *reinterpret_cast<void**>(unitRaw + 0x58);
    void* cell = CellGroupGetCell(cellGroup, 0u);
    auto* ud = static_cast<CellGroupUserData*>(CellGroupGetUserData(cellGroup));
    ud->terrainData.clear();

    const auto* terrainRaw = *reinterpret_cast<const uint8_t* const*>(levelRaw + 0x00);
    const uint32_t numGroups = *reinterpret_cast<const uint32_t*>(terrainRaw + 0x14);
    uint8_t* groupsBase = *reinterpret_cast<uint8_t* const*>(terrainRaw + 0x18);
    const char* unitName = reinterpret_cast<const char*>(unitRaw + 0x0c);

    for (uint32_t i = 0; i < numGroups; ++i) {
        uint8_t* grp = groupsBase + i * 0xb0;
        const uint32_t grpFlags = *reinterpret_cast<const uint32_t*>(grp + 0x20);
        void* renderTerrain = *reinterpret_cast<void**>(grp + 0x9c);
        if ((grpFlags & 0x20000u) != 0u || renderTerrain == nullptr) {
            continue;
        }

        uint32_t cellFlags = 0u;
        uint32_t lightMask = 1u;
        if ((grpFlags & 0x200000u) != 0u) {
            cellFlags = 1u;
            lightMask = 0u;
        }
        const uint32_t grpId = *reinterpret_cast<const uint32_t*>(grp + 0x24);
        if ((std::strcmp(unitName, "flashback17") == 0 && grpId == 1u) ||
            (std::strcmp(unitName, "grave9") == 0 && grpId == 0x63u)) {
            cellFlags |= 1u;
        }

        ud->terrainData.push_back({ renderTerrain, cellFlags, lightMask, reinterpret_cast<TerrainGroup*>(grp) });
        ud->terrainUserData.push_back({ reinterpret_cast<TerrainGroup*>(grp), unit });
    }

    const auto* extraTerrains = *reinterpret_cast<const uint8_t* const*>(terrainRaw + 0x64);
    if (extraTerrains != nullptr) {
        const uint32_t numExtra = *reinterpret_cast<const uint32_t*>(extraTerrains + 0x00);
        void* const* extraArr = *reinterpret_cast<void* const* const*>(extraTerrains + 0x04);
        for (uint32_t i = 0; i < numExtra; ++i) {
            if (extraArr[i] != nullptr) {
                const uint32_t lightMask = (i == 0u) ? 2u : 1u;
                ud->terrainData.push_back({ extraArr[i], 0u, lightMask, nullptr });
                ud->terrainUserData.push_back({ nullptr, unit });
            }
        }
    }

    for (std::size_t i = 0; i < ud->terrainData.size(); ++i) {
        void* rt = ud->terrainData[i].renderTerrain;
        using SetUserDataFn = void(__thiscall*)(void*, void*);
        reinterpret_cast<SetUserDataFn>(VtblSlot(rt, 0x28))(rt, &ud->terrainUserData[i]);
    }

    uint32_t cellDataDesc[11] = {};
    cellDataDesc[1] = static_cast<uint32_t>(ud->terrainData.size());
    cellDataDesc[7] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(ud->terrainData.data()));
    using SetCellDataFn = void(__thiscall*)(void*, void*, uint32_t);
    reinterpret_cast<SetCellDataFn>(VtblSlot(cell, 0x04))(cell, cellDataDesc, 0u);

    const uint32_t numBG = *reinterpret_cast<const uint32_t*>(terrainRaw + 0x28);
    uint8_t* bgBase = *reinterpret_cast<uint8_t* const*>(terrainRaw + 0x2c);
    for (uint32_t i = 0; i < numBG; ++i) {
        uint8_t* bg = bgBase + i * 0xf0;
        void* bgEntity = SceneCreateEntity(s_scene);
        *reinterpret_cast<void**>(bg + 0xe8) = bgEntity;
        auto* bgDrawable = new BGObjectDrawable(reinterpret_cast<BGInstance*>(bg));
        EntitySetDrawable(bgEntity, bgDrawable);
        EntitySetCell(bgEntity, cell);
    }

    ud->streamedIn = true;

    for (std::size_t i = 0; i < s_pendingPortals.size(); ++i) {
        void* portal = s_pendingPortals[i];
        using GetCellFn = void*(__thiscall*)(void*);
        void* toCell = reinterpret_cast<GetCellFn>(VtblSlot(portal, 0x10))(portal);
        if (toCell == nullptr) {
            continue;
        }
        void* fromCell = reinterpret_cast<GetCellFn>(VtblSlot(portal, 0x0c))(portal);
        void* fromGroup = reinterpret_cast<GetCellFn>(VtblSlot(fromCell, 0x00))(fromCell);
        void* toGroup = reinterpret_cast<GetCellFn>(VtblSlot(toCell, 0x00))(toCell);
        auto* fromUd = static_cast<CellGroupUserData*>(CellGroupGetUserData(fromGroup));
        auto* toUd = static_cast<CellGroupUserData*>(CellGroupGetUserData(toGroup));
        if (fromUd->streamedIn && toUd->streamedIn) {
            using SetPortalEnabledFn = void(__thiscall*)(void*, uint32_t);
            reinterpret_cast<SetPortalEnabledFn>(VtblSlot(portal, 0x08))(portal, 1u);
            s_pendingPortals[i] = s_pendingPortals.back();
            s_pendingPortals.pop_back();
            --i;
        }
    }

    s_sceneDirty = true;
}

// Retail: 0x005c37f0 | PDB: 0x005c5b60
void StreamUnitDataLoaded(StreamUnit* unit)
{
    if (unit == nullptr) {
        return;
    }
    if (*reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(unit) + 0x58) == nullptr) {
        return;
    }
    PostStreamIn(unit);
}

// Retail: 0x005c3820 | PDB: 0x005c4300
void Render(cdc::ISceneCell* startCell)
{
    if (s_scene == nullptr) {
        return;
    }

    void* cell = startCell;
    if (cell == nullptr && gameTrackerX.level != nullptr) {
        const int32_t unitId = *reinterpret_cast<const int32_t*>(
            reinterpret_cast<const uint8_t*>(gameTrackerX.level) + 0xb4);
        StreamUnit* unit = STREAM_GetStreamUnitWithID(unitId);
        if (unit != nullptr) {
            void* cellGroup = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(unit) + 0x58);
            if (cellGroup != nullptr) {
                cell = CellGroupGetCell(cellGroup, 0u);
            }
        }
    }

    using SetStartCellFn = void(__thiscall*)(void*, void*);
    reinterpret_cast<SetStartCellFn>(VtblSlot(s_scene, 0x38))(s_scene, cell);

    for (void* ent : s_tempRenderEntities) {
        EntitySetCell(ent, cell);
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    void* renderDev = *reinterpret_cast<void**>(0x0117a44c);
    using GetCurSceneFn = void*(__thiscall*)(void*);
    void* curRenderScene = reinterpret_cast<GetCurSceneFn>(VtblSlot(renderDev, 0x18))(renderDev);
    if (curRenderScene != nullptr) {
        using RenderFn = void(__thiscall*)(void*, void*);
        reinterpret_cast<RenderFn>(VtblSlot(s_scene, 0x04))(s_scene, curRenderScene);
    }
#endif

    for (void* ent : s_tempRenderEntities) {
        EntityRelease(ent);
    }
    s_tempRenderEntities.clear();
}

// Retail: 0x005c38e0 | PDB: 0x005c5b90
void HookPortal(StreamUnit* fromUnit, uint32_t portalIndex, StreamUnit* toUnit)
{
    if (fromUnit == nullptr || toUnit == nullptr) {
        return;
    }
    void* fromGroup = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(fromUnit) + 0x58);
    void* toGroup = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(toUnit) + 0x58);
    if (fromGroup == nullptr || toGroup == nullptr) {
        return;
    }

    void* fromCell = CellGroupGetCell(fromGroup, 0u);
    using GetPortalFn = void*(__thiscall*)(void*, uint32_t);
    void* portal = reinterpret_cast<GetPortalFn>(VtblSlot(fromCell, 0x18))(fromCell, portalIndex);

    void* toCell = CellGroupGetCell(toGroup, 0u);
    using SetTargetCellFn = void(__thiscall*)(void*, void*);
    reinterpret_cast<SetTargetCellFn>(VtblSlot(portal, 0x14))(portal, toCell);

    if (std::find(s_pendingPortals.begin(), s_pendingPortals.end(), portal) == s_pendingPortals.end()) {
        s_pendingPortals.push_back(portal);
    }
}

// Retail: 0x005c3c40 | PDB: 0x005c5f20
void Update()
{
    if (s_relocatePending) {
        UpdateTranslations();
    }
    if (s_sceneDirty && s_scene != nullptr) {
        using RebuildFn = void(__thiscall*)(void*);
        reinterpret_cast<RebuildFn>(VtblSlot(s_scene, 0x44))(s_scene);
        s_sceneDirty = false;
    }
    if (gameTrackerX.level != nullptr) {
        UpdateInstances();
        UpdateBGObjects();
        UpdateStaticLights();
        UpdateDynamicLights();
    }
}

} // namespace SceneLayer

// Legacy thin wrappers
void GameScene_Init()
{
    SceneLayer::Init();
}

void GameScene_Destroy()
{
    SceneLayer::Destroy();
}

void GameScene_Update(GameTracker* gameTracker)
{
    (void)gameTracker;
    SceneLayer::Update();
}

void GameScene_Draw(GameTracker* gameTracker)
{
    (void)gameTracker;
    SceneLayer::Render(nullptr);
}

void GameScene_AddDrawable(cdc::IDrawable* drawable)
{
    (void)drawable;
}

void GameScene_RemoveDrawable(cdc::IDrawable* drawable)
{
    (void)drawable;
}
