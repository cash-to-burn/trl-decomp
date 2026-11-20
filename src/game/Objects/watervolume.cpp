#include "game/Objects/watervolume.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/ragdoll/Ragdoll.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/Stream/stream.h"
#include "game/WaterProxy.h"
#include "game/collide.h"
#include "game/main.h"
#include "game/markup.h"
#include "game/math3d.h"
#include "game/state.h"
#include <cmath>
#include <cstring>

namespace cdc {
// 0x005d9c30 (PDB: 0x005dc770 / ?FatalError@cdc@@YAXPBDZZ)
extern void FatalError(const char* fmt, ...);
} // namespace cdc

// External object/FX/enemy/physics-sound declarations
// 0x00453620 (PDB: 0x00454b60 / ?GenericProcessIntroData@@YAXPAUInstance@@PAX@Z)
extern void GenericProcessIntroData(Instance* instance, void* introData);
// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
extern void OBJ_SwitchState(Instance* instance, ObjStateHandler handler, unsigned int initMode);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);
// 0x00439fd0 (PDB: 0x0043b260 / ?FX_EndWaterCurrent@@YAXPAUInstance@@@Z)
extern void FX_EndWaterCurrent(Instance* instance);
// 0x004dee60 (PDB: 0x004702f0 / ?FX_StartWaterCurrent@@YAXPAUInstance@@ABVVector3@cdc@@1M@Z)
extern void FX_StartWaterCurrent(
    Instance* instance,
    const cdc::Vector3& pos,
    const cdc::Vector3& dir,
    float speed);
// 0x004bbbf0 (PDB: 0x004bd760 / ?ENEMY_AddWaterVolumeToTracker@@YAXPAUInstance@@ABVVector3@cdc@@1@Z)
extern void ENEMY_AddWaterVolumeToTracker(
    Instance* instance,
    const cdc::Vector3& lo,
    const cdc::Vector3& hi);
// 0x004bb140 (PDB: 0x004bccb0 / ?ENEMY_RemoveWaterVolumeFromTracker@@YAXPAUInstance@@@Z)
extern void ENEMY_RemoveWaterVolumeFromTracker(Instance* instance);

struct SoundContact {
    // 0x005c5ba0 (PDB: 0x005c8100 / ?CreateFrom@SoundContact@@QAEXABUWaterReport@@@Z)
    void CreateFrom(const WaterReport& report);
};

struct PhysicsSoundDB {
    // 0x005c74a0 (PDB: 0x005c9a50 / ?Lookup@PhysicsSoundDB@@QAEPAULayeredSound@@PBVBody@@PBUInstance@@@Z)
    LayeredSound* Lookup(const Body* body, const Instance* instance);
};

struct PhysicsSoundSystem {
    // 0x005c7040 (PDB: 0x005c95f0 / ?NewContact@PhysicsSoundSystem@@QAEPAVSoundContact@@PBVBody@@0PAULayeredSound@@@Z)
    SoundContact* NewContact(const Body* body1, const Body* body2, LayeredSound* sound);
};

extern PhysicsSoundSystem gPhysicsSoundSystem; // 0x0114d1a4
extern PhysicsSoundDB gPhysicsSoundDB;         // 0x0114d1f8

static inline float ClampFloat(float val, float lo, float hi)
{
    if (val < lo) {
        return lo;
    }
    if (val > hi) {
        return hi;
    }
    return val;
}

// 0x0054a170 (PDB: 0x0054c170 / ?WATERVOLUME_InitMarkupBox@@YAXPAUInstance@@@Z)
static void WATERVOLUME_InitMarkupBox(Instance* instance)
{
    WaterVolumeData* data = static_cast<WaterVolumeData*>(instance->extraData);
    gMarkUpDetector->AssociateInstance(instance, &data->markupIndex);

    if (data->markupIndex != nullptr) {
        const MarkUp* markup = gMarkUpDetector->GetMarkUp(data->markupIndex);
        const float markupBottom = static_cast<float>(markup->bbox[2]) + markup->pos[2];
        const float markupTop = static_cast<float>(markup->bbox[5]) + markup->pos[2];

        if (data->bottom != markupBottom) {
            if ((data->depthGoal - data->depth) <= 0.1f) {
                data->depthGoal += (markupBottom - data->bottom);
            }
            data->depth += (markupBottom - data->bottom);
            data->bottom = markupBottom;
        }
        if (data->top != markupTop) {
            data->top = markupTop;
        }
        if (data->depth < data->bottom) {
            data->depth = markupTop;
            data->depthGoal = markupTop;
        }
        data->fillRate = (data->depthGoal - data->depth) * 30.0f;

        data->geometry = gMultibodySystem->CreateGeometry();
        data->geometry->SetFlags(Geometry::COLLIDE_PROBES);

        GeometryClientData* gcd = static_cast<GeometryClientData*>(
            cdc::Alloc::Default()->Alloc(sizeof(GeometryClientData), cdc::kMemTagDefault));
        if (gcd != nullptr) {
            gcd->instance = nullptr;
            gcd->prim = nullptr;
            gcd->bone = nullptr;
            gcd->proxy = nullptr;
        }
        gcd->instance = instance;
        gcd->prim = nullptr;
        data->geometry->SetClientData(gcd);
        data->geometry->SetCategory(3);

        cdc::Vector3 dimensions = cdc::Vector3::Make(
            static_cast<float>(markup->bbox[3] - markup->bbox[0]),
            static_cast<float>(markup->bbox[4] - markup->bbox[1]),
            static_cast<float>(markup->bbox[5] - markup->bbox[2]),
            0.0f);
        if (dimensions.x < 0.0f) {
            dimensions.x = -dimensions.x;
        }
        if (dimensions.y < 0.0f) {
            dimensions.y = -dimensions.y;
        }
        if (dimensions.z < 0.0f) {
            dimensions.z = -dimensions.z;
        }
        data->geometry->SetBox(dimensions);

        const cdc::Vector3 boxCenter = cdc::Vector3::Make(
            markup->pos[0], markup->pos[1], markup->pos[2], 0.0f);
        data->geometry->SetRelativePosition(boxCenter);

        data->priority = -1;
        data->changed = -1;
        data->density = 4.56e-5f;
        data->linearViscosity = 0.5f;
        data->angularViscosity = 0.01f;
        data->bobFrequency = 0.0f;
        data->bobHeight = 0.0f;
        data->bobGridSize = 0.0f;
        data->flags = 0;

        const cdc::Vector3 halfDim = dimensions * 0.5f;
        ENEMY_AddWaterVolumeToTracker(instance, boxCenter - halfDim, boxCenter + halfDim);
    }

    FX_EndWaterCurrent(instance);
}

// 0x0054a480 (PDB: 0x0054c480 / ?WATERVOLUME_SetCurrentPositions@@YAXPAUInstance@@@Z)
static void WATERVOLUME_SetCurrentPositions(Instance* instance)
{
    Level* level = STREAM_GetLevelWithID(instance->currentStreamUnitID);
    WaterVolumeData* data = static_cast<WaterVolumeData*>(instance->extraData);
    for (int i = 0; i < level->numIntros; ++i) {
        const Intro& intro = level->introList[i];
        if (intro.objectID == -6) {
            if (intro.intronum == data->inflow) {
                data->inflowPos = intro.position;
            }
            if (intro.intronum == data->outflow) {
                data->outflowPos = intro.position;
            }
        }
    }
}

// 0x0054a530 (PDB: 0x0054c530 / ?WATERVOLUME_Query@@YAIPAUInstance@@I@Z)
unsigned int WATERVOLUME_Query(Instance* instance, unsigned int query)
{
    WaterVolumeData* data = static_cast<WaterVolumeData*>(instance->extraData);
    switch (query) {
    case 0x01:
        return 0x80u;
    case 0x17: {
        evControlSaveDataData* storage =
            gSaveDataWorkSpace.GetStorage(static_cast<int>(sizeof(_WaterVolumeSaveData)));
        _WaterVolumeSaveData* saveData = static_cast<_WaterVolumeSaveData*>(storage->data);
        saveData->depth = data->depth - data->bottom;
        saveData->depthGoal = data->depthGoal - data->bottom;
        saveData->fillRate = data->fillRate;
        saveData->inflow = data->inflow;
        saveData->outflow = data->outflow;
        saveData->speed = data->speed;
        saveData->radius = data->radius;
        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(storage));
    }
    case 0x52:
        return 0u;
    case 0xe1:
        return static_cast<unsigned int>(static_cast<int>(data->depth));
    case 0xe2:
        return static_cast<unsigned int>(static_cast<int>(data->depth - data->bottom));
    case 0xe3:
        return static_cast<unsigned int>(static_cast<int>(data->fillRate));
    case 0xe4:
        return static_cast<unsigned int>(static_cast<int>(data->electrification));
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x0054a6f0 (PDB: 0x0054c6f0 / ?WATERVOLUME_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void WATERVOLUME_ProcessIntroData(Instance* instance, void* data)
{
    GenericProcessIntroData(instance, data);

    WaterVolumeData* wvData = static_cast<WaterVolumeData*>(instance->extraData);
    if (wvData == nullptr) {
        return;
    }
    if (wvData->geometry == nullptr) {
        WATERVOLUME_InitMarkupBox(instance);
    }

    const WaterVolumeIntroData* intro = static_cast<const WaterVolumeIntroData*>(data);
    if (intro->waterDepth < 0.0f) {
        wvData->waterfall = true;
    } else if (intro->waterDepth > 0.0f) {
        wvData->depth = wvData->bottom + intro->waterDepth;
    }

    wvData->depthGoal = wvData->depth;
    wvData->fillRate = 0.0f;
    wvData->inflow = intro->waterInflow;
    wvData->inflowPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    wvData->outflow = intro->waterOutflow;
    wvData->outflowPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    wvData->speed = intro->waterSpeed;
    wvData->radius = intro->flowRadius;
    wvData->changed = -1;
    wvData->priority = intro->priority;

    if (intro->bobFrequency != 0) {
        wvData->bobFrequency = 188.49556f / static_cast<float>(intro->bobFrequency);
    } else {
        wvData->bobFrequency = 0.0f;
    }
    wvData->bobHeight = static_cast<float>(intro->bobHeight);
    wvData->bobGridSize = intro->bobGridSize;
    wvData->flags = static_cast<unsigned int>(intro->waterFlags);

    WATERVOLUME_SetCurrentPositions(instance);

    wvData->waterGraphic = nullptr;
    wvData->waterGraphicID = intro->AttachedInstance;
}

// 0x0054a810 (PDB: 0x0054c810 / ?WATERVOLUME_GetCurrentAtPosition@@YA?AVVector3@cdc@@PAUInstance@@ABV12@@Z)
cdc::Vector3 WATERVOLUME_GetCurrentAtPosition(Instance* instance, const cdc::Vector3& pos)
{
    const WaterVolumeData* data = static_cast<const WaterVolumeData*>(instance->extraData);
    const float flow_radius = data->radius;

    if (data->speed == 0.0f || data->inflow == data->outflow ||
        (data->inflow <= 0 && data->outflow <= 0)) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    cdc::Vector3 retvec = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

    if (data->inflow > 0 && data->outflow > 0) {
        cdc::Vector3 current_vector = data->outflowPos - data->inflowPos;
        const float current_length = current_vector.Len3();
        if (current_length == 0.0f) {
            return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        }
        current_vector.Normalize3();

        cdc::Vector3 inflow_dir = pos - data->inflowPos;
        cdc::Vector3 outflow_dir = data->outflowPos - pos;
        const float dist = inflow_dir.Len3();
        const float dot = cdc::Dot3(inflow_dir, current_vector);
        const float perpDist = (dist > dot) ? std::sqrt(dist * dist - dot * dot) : 0.0f;

        if (flow_radius <= 0.0f || perpDist <= flow_radius) {
            retvec = current_vector * data->speed;
        } else {
            const float rf = flow_radius / perpDist;
            const float rf_squared = rf * rf;
            const float raw_speed = rf_squared * data->speed;
            const float invLen = 1.0f / current_length;

            const float in_frac = 1.0f - dot * invLen;
            cdc::Vector3 inflow_vel;
            if (in_frac > 1.0f) {
                inflow_dir.Normalize3();
                inflow_vel = inflow_dir * (-(rf_squared * data->speed));
            } else if (in_frac < 0.0f) {
                inflow_vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            } else {
                if ((data->depth - pos.z) < 64.0f) {
                    inflow_dir.z = 0.0f;
                }
                inflow_dir.Normalize3();
                inflow_vel = inflow_dir * (in_frac * raw_speed);
            }

            const float out_frac = 1.0f - cdc::Dot3(outflow_dir, current_vector) * invLen;
            cdc::Vector3 outflow_vel;
            if (out_frac > 1.0f) {
                if ((data->depth - pos.z) < 64.0f) {
                    outflow_dir.z = 0.0f;
                }
                outflow_dir.Normalize3();
                outflow_vel = outflow_dir * (-(rf_squared * data->speed));
            } else if (out_frac < 0.0f) {
                outflow_vel = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            } else {
                outflow_dir.Normalize3();
                outflow_vel = outflow_dir * (out_frac * raw_speed);
            }

            retvec = inflow_vel + outflow_vel;
        }
    } else if (data->inflow > 0) {
        cdc::Vector3 inflow_dir = pos - data->inflowPos;
        if ((data->depth - pos.z) < 64.0f) {
            inflow_dir.z = 0.0f;
        }
        const float dist = inflow_dir.Len3();
        inflow_dir.Normalize3();
        if (flow_radius > 0.0f && dist > flow_radius) {
            const float ratio = flow_radius / dist;
            retvec = inflow_dir * (ratio * ratio * data->speed);
        } else {
            retvec = inflow_dir * data->speed;
        }
    } else if (data->outflow > 0) {
        cdc::Vector3 outflow_dir = data->outflowPos - pos;
        const float dist = outflow_dir.Len3();
        outflow_dir.Normalize3();
        if (flow_radius > 0.0f && dist > flow_radius) {
            const float ratio = flow_radius / dist;
            retvec = outflow_dir * (ratio * ratio * data->speed);
        } else {
            retvec = outflow_dir * data->speed;
        }
    }

    if (data->flags & 1u) {
        retvec.z = 0.0f;
    }
    return retvec;
}

// 0x0054ad20 (PDB: 0x0054cd20 / ?WATERVOLUME_GetBobAtPosition@@YAMPAUInstance@@ABVVector3@cdc@@@Z)
float WATERVOLUME_GetBobAtPosition(Instance* instance, const cdc::Vector3& pos)
{
    const WaterVolumeData* data = static_cast<const WaterVolumeData*>(instance->extraData);
    float depth = data->depth - data->bottom;
    const float surfaceZ = data->depth;

    if (data->bobHeight <= 0.0f || data->bobFrequency <= 0.0f || data->bobGridSize <= 0.0f) {
        return 0.0f;
    }

    const float invGrid = (data->bobGridSize > 0.0f) ? (1.0f / data->bobGridSize) : 1.0f;
    const float phase =
        static_cast<float>(g_gameTracker.currentTime) * data->bobFrequency * (1.0f / 1024.0f) +
        pos.y * invGrid +
        pos.x * invGrid;
    const float bob = (std::sin(phase) * 0.5f - 0.5f) * data->bobHeight;

    depth += bob;
    if (depth <= 0.0f) {
        return bob;
    }

    const float depthBelowSurface = ClampFloat((surfaceZ + bob) - pos.z, 0.0f, depth);
    return (1.0f - depthBelowSurface / depth) * bob;
}

// 0x0054ae20 (PDB: 0x0054ce20 / ?WATERVOLUME_Idle@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
static Message* WATERVOLUME_Idle(Instance* instance, Message* message)
{
    WaterVolumeData* data = static_cast<WaterVolumeData*>(instance->extraData);
    switch (message->ID) {
    case 0x100007: {
        const evControlSaveDataData* saveWrap =
            reinterpret_cast<const evControlSaveDataData*>(message->Data);
        const _WaterVolumeSaveData* save =
            static_cast<const _WaterVolumeSaveData*>(saveWrap->data);
        data->state.mode = save->state.mode;
        data->depth = save->depth + data->bottom;
        data->depthGoal = save->depthGoal + data->bottom;
        data->fillRate = save->fillRate;
        data->inflow = save->inflow;
        data->outflow = save->outflow;
        data->speed = save->speed;
        data->radius = save->radius;
        WATERVOLUME_SetCurrentPositions(instance);
        data->changed = 0;
        return nullptr;
    }
    case 0x100008: {
        const cdc::Vector3& offset = *reinterpret_cast<const cdc::Vector3*>(message->Data);
        data->inflowPos = data->inflowPos + offset;
        data->outflowPos = data->outflowPos + offset;
        data->bottom += offset.z;
        data->top += offset.z;
        data->depth += offset.z;
        data->depthGoal += offset.z;
        return nullptr;
    }
    case 0x800021:
        data->state.mode &= ~0x2000u;
        instance->iflags2 &= ~0x2;
        return nullptr;
    case 0x800022:
        data->state.mode |= 0x2000u;
        instance->iflags2 |= 0x2;
        return nullptr;
    case 0x800095: {
        const evElectrificationData* ev =
            reinterpret_cast<const evElectrificationData*>(message->Data);
        data->electrification = ev->electrification;
        data->electricDuration = static_cast<float>(ev->duration);
        data->changed = 0;
        return nullptr;
    }
    case 0x80009e: {
        const evWaterLevelData* ev =
            reinterpret_cast<const evWaterLevelData*>(message->Data);
        const float float_value = static_cast<float>(ev->levelChangeValue);
        const float float_delta = static_cast<float>(ev->levelDeltaPerSecond);
        const float combined_delta = float_delta + data->fillRate;

        switch (ev->levelChangeType) {
        case 1:
            data->depthGoal = float_value;
            break;
        case 2:
            data->depthGoal = data->bottom + float_value;
            break;
        case 3: {
            Level* level = STREAM_GetLevelWithID(instance->currentStreamUnitID);
            bool found = false;
            for (int ii = 0; ii < level->numIntros; ++ii) {
                const Intro& intro = level->introList[ii];
                if (intro.objectID == -6 && static_cast<int>(intro.intronum) == ev->levelChangeValue) {
                    data->depthGoal = intro.position.z;
                    found = true;
                }
            }
            if (!found) {
                cdc::FatalError(
                    "Can't find marker %d for water volume %d\n",
                    ev->levelChangeValue,
                    static_cast<int>(instance->introNum));
            }
            break;
        }
        case 4:
            data->depthGoal += float_value;
            break;
        default:
            break;
        }

        const float diff = data->depthGoal - data->depth;
        if (float_delta == 0.0f) {
            data->fillRate = diff * 100.0f;
        } else if (diff * combined_delta > 0.0f) {
            data->fillRate = combined_delta;
        } else if (diff * float_delta > 0.0f) {
            data->fillRate = float_delta;
        } else if (diff * data->fillRate <= 0.0f) {
            data->fillRate = -float_delta;
        }
        data->changed = 0;
        return nullptr;
    }
    case 0x80009f: {
        const evWaterCurrentData* ev =
            reinterpret_cast<const evWaterCurrentData*>(message->Data);
        FX_EndWaterCurrent(instance);
        if (ev->inflowMarker >= 0) {
            data->inflow = ev->inflowMarker;
        }
        if (ev->outflowMarker >= 0) {
            data->outflow = ev->outflowMarker;
        }
        if (static_cast<float>(ev->speed) >= 0.0f) {
            data->speed = static_cast<float>(ev->speed);
        }
        WATERVOLUME_SetCurrentPositions(instance);
        data->changed = 0;
        return nullptr;
    }
    default:
        return message;
    }
}

// 0x0054b1a0 (PDB: 0x0054d1a0 / ?WATERVOLUME_AddBuoyancyForce@@YAXPAUInstance@@@Z)
static void WATERVOLUME_AddBuoyancyForce(Instance* water)
{
    if (water->iflags2 & 0x20000000) {
        return;
    }

    WaterVolumeData* wvData = static_cast<WaterVolumeData*>(water->extraData);
    Geometry* waterGeom = wvData->geometry;
    float waterLevel = wvData->depth;

    const cdc::Vector3 center = waterGeom->GetPosition();
    const cdc::Vector3 width = waterGeom->GetBoxWidth();
    const cdc::Vector3 halfWidth = width * 0.5f;
    const cdc::Vector3 lo = center - halfWidth;
    const cdc::Vector3 hi = center + halfWidth;

    Geometry* geometries[64];
    const int numGeometries = gMultibodySystem->QueryBox(lo, hi, geometries, 64);

    for (int i = 0; i < numGeometries; ++i) {
        Geometry* objectGeom = geometries[i];
        const uint8_t category = objectGeom->GetCategory();
        if (category != 1 && category != 6) {
            continue;
        }

        Body* body = objectGeom->GetBody();
        if (body == nullptr) {
            continue;
        }

        GeometryClientData* gcd = static_cast<GeometryClientData*>(objectGeom->GetClientData());
        BaseInstance* objInst = gcd->instance;
        if (objInst->instanceID == 0) {
            continue;
        }

        const cdc::Vector3 normal = cdc::Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f);
        const cdc::Vector3 pos = objectGeom->GetPosition();
        const cdc::Vector3 current = WATERVOLUME_GetCurrentAtPosition(water, pos);

        if (current.IsZero3()) {
            const float bob = WATERVOLUME_GetBobAtPosition(water, pos);
            if (bob != 0.0f) {
                waterLevel += bob;
                body->WakeUp();
            }
        }

        if (wvData->changed < 150) {
            body->WakeUp();
        }

        if (wvData->waterfall) {
            cdc::Vector3 vel_diff = current - body->GetLinearVelocity();
            const float dot = cdc::Dot3(vel_diff, current);
            if (dot > 0.0f) {
                vel_diff.Normalize3();
                const cdc::Vector3 wf_force =
                    vel_diff * (body->GetMass() * dot * (1.0f / 15.0f));
                body->AddForce(wf_force, body->GetPosition());
            }
        } else {
            float density = wvData->density;
            float linearViscosity = wvData->linearViscosity;
            float angularViscosity = wvData->angularViscosity;

            GeometryClientData* clientData =
                static_cast<GeometryClientData*>(objectGeom->GetClientData());
            if (clientData != nullptr) {
                if (clientData->prim != nullptr) {
                    float factor = 1.0f;
                    if (clientData->prim->type == 5) {
                        factor = static_cast<float>(clientData->prim->data.hbox->physCollide.buoyancyFactor) * 0.01f;
                    } else if (clientData->prim->type == 1) {
                        factor = static_cast<float>(clientData->prim->data.hsphere->physCollide.buoyancyFactor) * 0.01f;
                    } else if (clientData->prim->type == 10) {
                        factor = static_cast<float>(clientData->prim->data.hcapsule->physCollide.buoyancyFactor) * 0.01f;
                    }
                    density *= factor;
                    angularViscosity *= factor;
                    linearViscosity *= factor;
                } else if (clientData->bone != nullptr) {
                    const float factor = clientData->bone->m_buoyancyFactor;
                    density *= factor;
                    angularViscosity *= factor * 0.1f;
                    linearViscosity *= factor * 0.5f;
                }
            }

            if (density > 0.0f) {
                objectGeom->AddBuoyancyForce(
                    normal, waterLevel, density, current, linearViscosity, angularViscosity);
            }
        }

        LayeredSound* sound = gPhysicsSoundDB.Lookup(body, water);
        if (sound != nullptr && (pos.z - objectGeom->GetGenericRadius()) <= waterLevel) {
            SoundContact* contact = gPhysicsSoundSystem.NewContact(nullptr, body, sound);
            if (contact != nullptr) {
                WaterReport report;
                report.position = pos;
                const cdc::Vector3 vel_diff = current - body->GetLinearVelocity();
                report.speed = vel_diff.Len3();
                report.instance = objInst;
                contact->CreateFrom(report);
            }
        }

        const float linearZSpeed = body->GetLinearVelocity().z;
        const cdc::Vector3 angVel = body->GetAngularVelocity();
        const float angSpeedXY = angVel.Len2();

        const float prevRelZ = (pos.z - linearZSpeed * g_gameTracker.timeMult) - waterLevel;
        const float curRelZ = pos.z - waterLevel;
        const float curSign = (curRelZ >= 0.0f) ? 1.0f : -1.0f;
        const float prevSign = (prevRelZ >= 0.0f) ? 1.0f : -1.0f;
        const bool crossedSurface = (curSign != prevSign);

        cdc::Vector3 targetPoint = pos;
        cdc::Vector3 disturbPoint;
        cdc::Vector3 disturbNormal;

        if (angSpeedXY > 0.02f) {
            targetPoint.z = waterLevel - 1000.0f;
            objectGeom->GetClosestPoint(&disturbPoint, &disturbNormal, targetPoint);
            const float strength = angSpeedXY * 1000.0f;
            WaterProxyDisturbPoint(disturbPoint, -strength);

            targetPoint.z = waterLevel + 2000.0f;
            objectGeom->GetClosestPoint(&disturbPoint, &disturbNormal, targetPoint);
            if ((disturbPoint.z - waterLevel) < 12.5f) {
                WaterProxyDisturbPoint(disturbPoint, strength);
            }
        } else if (crossedSurface || std::fabs(linearZSpeed) > 2.0f) {
            targetPoint.z = waterLevel + linearZSpeed * 500.0f;
            objectGeom->GetClosestPoint(&disturbPoint, &disturbNormal, targetPoint);
            if (crossedSurface ||
                std::fabs(disturbPoint.z - waterLevel) <= objectGeom->GetGenericRadius()) {
                WaterProxyDisturbPoint(disturbPoint, linearZSpeed * 5.0f);
            }
        }

        if (!(objInst->iflags & 0x400000)) {
            Instance* inst = static_cast<Instance*>(objInst);
            const bool do_electrical = (static_cast<float>(wvData->electrification) > 0.0f);
            const float zDiff = pos.z - waterLevel;

            if (zDiff <= 0.0f) {
                INSTANCE_Post(inst, 0x800092, SetModifiableStimulusData(12, 0, -1));
                INSTANCE_Post(inst, 0x800029, -1);
            } else if (objectGeom->GetGenericRadius() >= zDiff) {
                INSTANCE_Post(inst, 0x800092, SetModifiableStimulusData(12, 0, 3));
            } else {
                continue;
            }

            if (do_electrical) {
                INSTANCE_Post(inst, 0x800095, SetElectrificationData(wvData->electrification, 1));
                INSTANCE_Post(
                    inst,
                    0x1000000,
                    SetMonsterHitData(
                        water,
                        water,
                        nullptr,
                        static_cast<float>(wvData->electrification),
                        0,
                        0,
                        nullptr,
                        -1,
                        3,
                        0,
                        -1,
                        0,
                        nullptr,
                        nullptr,
                        -1,
                        -1,
                        DamageCategory_Unknown,
                        nullptr,
                        false));
            }
        }
    }
}

// 0x0054b9d0 (PDB: 0x0054d9d0 / ?WATERVOLUME_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WATERVOLUME_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (!(instance->iflags & 0x20000)) {
        WaterVolumeData* data = static_cast<WaterVolumeData*>(
            cdc::Alloc::Default()->Alloc(sizeof(WaterVolumeData), cdc::kMemTagDefault));
        instance->extraData = data;
        std::memset(data, 0, sizeof(WaterVolumeData));

        data->state.mode = 0x1001;
        data->state.handler = nullptr;
        OBJ_SwitchState(instance, WATERVOLUME_Idle, 0);

        data->bottom = instance->position.z;
        data->top = instance->position.z + 1.0f;
        data->fillRate = 0.0f;
        data->electrification = 0;
        data->electricDuration = 0.0f;
        data->waterfall = false;
        data->changed = -1;
        data->priority = -1;
        data->depth = data->bottom - 1.0f;
        data->depthGoal = data->depth;
        data->bobFrequency = 0.0f;
        data->bobHeight = 0.0f;
        data->bobGridSize = 0.0f;
        data->flags = 0;
        data->geometry = nullptr;
        data->markupIndex = nullptr;

        WATERVOLUME_InitMarkupBox(instance);
    } else {
        WaterVolumeData* data = static_cast<WaterVolumeData*>(instance->extraData);
        gMarkUpDetector->DisAssociateInstance(instance, data->markupIndex);
        ENEMY_RemoveWaterVolumeFromTracker(instance);
        if (data->geometry != nullptr) {
            cdc::Alloc::Default()->Free(data->geometry->GetClientData());
            gMultibodySystem->DestroyGeometry(data->geometry);
            data->geometry = nullptr;
        }
    }
}

// 0x0054bb10 (PDB: 0x0054db10 / ?WATERVOLUME_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WATERVOLUME_Process(Instance* instance, GameTracker* gameTracker)
{
    WaterVolumeData* data = static_cast<WaterVolumeData*>(instance->extraData);
    if (data->geometry == nullptr) {
        WATERVOLUME_InitMarkupBox(instance);
        WATERVOLUME_SetCurrentPositions(instance);
        return;
    }

    if (data->changed < 30000) {
        data->changed++;
    }

    if (data->depth != data->depthGoal) {
        const float remaining = data->depthGoal - data->depth;
        const float depth_change = g_gameTracker.timeMult * data->fillRate;
        if ((remaining > 0.0f && remaining > depth_change) ||
            (remaining < 0.0f && remaining < depth_change)) {
            data->depth += depth_change;
        } else {
            data->depth = data->depthGoal;
            data->fillRate = 0.0f;
        }
        data->changed = 0;
    }

    if (data->changed == 0) {
        if (data->waterGraphic != nullptr) {
            const cdc::Vector3 wgp = data->waterGraphic->position;
            data->waterGraphic->position = cdc::Vector3::Make(wgp.x, wgp.y, data->depth);
        } else if (data->waterGraphicID > 0) {
            data->waterGraphic = INSTANCE_Find(static_cast<int>(data->waterGraphicID));
        }
    }

    if (data->electricDuration > 0.0f) {
        data->electricDuration -= gameTracker->timeMult;
        if (data->electricDuration <= 0.0f) {
            data->electricDuration = 0.0f;
            data->electrification = 0;
        }
    }

    const float speed = data->speed * 0.1f;
    float surface_speed = (speed < 0.01f) ? 0.01f : speed;
    const cdc::Vector3 zeroVec = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    cdc::Vector3 surface_direction = cdc::Vector3::Make(0.0f, 0.0f, -1.0f, 0.0f);
    const float sampleRadius = (data->radius > 0.0f) ? data->radius : 1000.0f;

    cdc::Vector3 pos = zeroVec;
    if (data->markupIndex != nullptr) {
        const MarkUp* markup = gMarkUpDetector->GetMarkUp(data->markupIndex);
        constexpr float kRandScale09 = 0.9f / 32767.0f;
        pos.x = markup->pos[0] + static_cast<float>(markup->bbox[0]) * 0.9f +
                static_cast<float>(markup->bbox[3] - markup->bbox[0]) *
                    static_cast<float>(MATH3D_rand()) * kRandScale09;
        pos.y = markup->pos[1] + static_cast<float>(markup->bbox[1]) * 0.9f +
                static_cast<float>(markup->bbox[4] - markup->bbox[1]) *
                    static_cast<float>(MATH3D_rand()) * kRandScale09;
        pos.z = markup->pos[2] + static_cast<float>(markup->bbox[2]) * 0.9f +
                static_cast<float>(markup->bbox[5] - markup->bbox[2]) *
                    static_cast<float>(MATH3D_rand()) * kRandScale09;
    } else {
        if (data->inflow > 0) {
            pos = data->inflowPos;
        } else if (data->outflow > 0) {
            pos = data->outflowPos;
        } else {
            pos = instance->position;
        }
        constexpr float kRandScale2 = 2.0f / 32767.0f;
        pos.x += (static_cast<float>(MATH3D_rand()) * kRandScale2 - 1.0f) * sampleRadius;
        pos.y += (static_cast<float>(MATH3D_rand()) * kRandScale2 - 1.0f) * sampleRadius;
        pos.z += (static_cast<float>(MATH3D_rand()) * kRandScale2 - 1.0f) * sampleRadius;
    }

    if (pos.z > data->depth) {
        pos.z = data->depth;
    }

    if (data->inflow > 0) {
        cdc::Vector3 inflow_direction = pos - data->inflowPos;
        float in_speed = speed;
        if (data->radius > 0.0f && inflow_direction.Len3() > data->radius) {
            in_speed = (speed * data->radius) / inflow_direction.Len3();
        }
        const float maxZ = (data->depth - pos.z) * inflow_direction.Len3() * 0.01f;
        if (inflow_direction.z > maxZ) {
            inflow_direction.z = maxZ;
        }
        if (inflow_direction.IsZero3()) {
            inflow_direction = zeroVec;
        } else {
            inflow_direction.Normalize3();
        }
        FX_StartWaterCurrent(instance, pos, inflow_direction, in_speed);
        WaterProxyDisturbLinear(pos, inflow_direction, in_speed * -5.0f);
        surface_direction = inflow_direction;
        surface_speed = in_speed;
    }

    if (data->outflow > 0) {
        cdc::Vector3 outflow_direction = data->outflowPos - pos;
        float out_speed = speed;
        if (data->radius > 0.0f && outflow_direction.Len3() > data->radius) {
            out_speed = (speed * data->radius) / outflow_direction.Len3();
        }
        const float maxZ = (data->depth - pos.z) * outflow_direction.Len3() * 0.01f;
        if (outflow_direction.z > maxZ) {
            outflow_direction.z = maxZ;
        }
        if (outflow_direction.IsZero3()) {
            outflow_direction = zeroVec;
        } else {
            outflow_direction.Normalize3();
        }
        FX_StartWaterCurrent(instance, pos, outflow_direction, out_speed);
        surface_direction = outflow_direction;
        surface_speed = out_speed;
    }

    if (data->inflow > 0 && data->outflow > 0) {
        cdc::Vector3 current_direction = data->outflowPos - data->inflowPos;
        const float maxZ = (data->depth - pos.z) * current_direction.Len3() * 0.01f;
        if (current_direction.z > maxZ) {
            current_direction.z = maxZ;
        }
        if (current_direction.IsZero3()) {
            current_direction = zeroVec;
        } else {
            current_direction.Normalize3();
        }
        FX_StartWaterCurrent(instance, pos, current_direction, speed);
        WaterProxyDisturbLinear(pos, current_direction, speed * -5.0f);
        surface_direction = current_direction;
        surface_speed = speed;
    }

    pos.z = 0.0f;
    surface_direction.z = -0.01f;
    surface_direction.Normalize3();
    FX_StartWaterCurrent(instance, pos, surface_direction, surface_speed);

    WATERVOLUME_AddBuoyancyForce(instance);
}
