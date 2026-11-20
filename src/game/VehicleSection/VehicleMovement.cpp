#include "game/VehicleSection/VehicleMovement.h"

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/vehicle/Vehicle.h"
#include "game/Save/SaveDataWorkSpace.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/player/player.h"
#include "game/state.h"
#include <cstring>

// External engine helpers
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);
// 0x00452570 (PDB: 0x00453ad0 / ?SetGameValue@@YAXW4GameValueType@@M_N@Z)
extern void SetGameValue(int gameValueType, float value, bool flag);
// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query);
// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_Post(Instance* instance, int message, int data);

namespace {

// Minimal prefix of VehicleObjData (vehicleobj.obj): ObjState (0x54) + Vehicle* at +0x54.
struct VehicleObjDataPrefix {
    ObjState state;
    Vehicle* vehicle;
};

} // namespace

namespace VehicleMovementImpl {

static VehicleMovementData m_data;          // 0x01159330 (PDB seg 3: 0x0024d328)
static DTPHeader* m_header = nullptr;       // 0x01159370 (PDB seg 3: 0x0024d368)
static Instance* m_instance = nullptr;      // 0x01159374 (PDB seg 3: 0x0024d36c)
static bool m_vehicleModeEnabled = false;   // 0x01159378 (PDB seg 3: 0x0024d370)

// 0x005d6c90 (PDB: 0x005d97b0 / ?Idle@VehicleMovementImpl@@YAPAUMessage@@PAUInstance@@PAU2@@Z)
static Message* Idle(Instance* instance, Message* message)
{
    if (message->ID == 0x100007) {
        Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
        if (instance->currentStreamUnitID == playerInst->currentStreamUnitID) {
            const evControlSaveDataData* saveWrap = reinterpret_cast<const evControlSaveDataData*>(message->Data);
            const VehicleMovementSaveData* saveData = static_cast<const VehicleMovementSaveData*>(saveWrap->data);
            DTPHeader* header = static_cast<DTPHeader*>(instance->object->data);
            m_header = header;

            if (saveData->dirControlIndex >= 0) {
                m_data.directionControl.activeDirControl = &header->dirDefList[saveData->dirControlIndex];
            } else {
                m_data.directionControl.activeDirControl = nullptr;
            }
            m_data.directionControl.dirControlCount = saveData->dirControlCount;
            m_data.directionControl.dirWarningIndex = saveData->dirWarningIndex;
            m_data.directionControl.angle = saveData->dirAngle;
            m_data.directionControl.handled = saveData->dirHandled;

            if (saveData->speedControlIndex >= 0) {
                m_data.speedControl.activeSpeedControl = &header->speedDefList[saveData->speedControlIndex];
            } else {
                m_data.speedControl.activeSpeedControl = nullptr;
            }
            m_data.speedControl.speedControlCount = saveData->speedControlCount;
            m_data.speedControl.speedWarningIndex = saveData->speedWarningIndex;
            m_data.speedControl.handled = saveData->speedHandled;

            m_data.direction = saveData->direction;
            m_data.angle = saveData->angle;
            m_data.progressInterpDelta = saveData->progressInterpDelta;
            m_data.progressCurrent = saveData->progressCurrent;
            m_data.progressTarget = saveData->progressTarget;
            m_data.progressCount = saveData->progressCount;

            m_instance = instance;
        }
    } else if (message->ID == 0x100008) {
        if (instance == m_instance) {
            const cdc::Vector3* offset = reinterpret_cast<const cdc::Vector3*>(message->Data);
            m_data.progressFurthestY += offset->y;
        }
    }

    return nullptr;
}

// 0x005d6dd0 (PDB: 0x005d98f0 / ?SetActiveDirectionControl@VehicleMovementImpl@@YAXPBD@Z)
static void SetActiveDirectionControl(const char* name)
{
    if (!m_header) {
        return;
    }

    for (uint32_t i = 0; i < m_header->dirDefCount; ++i) {
        if (std::strcmp(name, m_header->dirDefList[i].name) == 0) {
            m_data.directionControl.activeDirControl = &m_header->dirDefList[i];
            return;
        }
    }
}

// 0x005d6e50 (PDB: 0x005d9970 / ?SetActiveSpeedControl@VehicleMovementImpl@@YAXPBD@Z)
static void SetActiveSpeedControl(const char* name)
{
    if (!m_header) {
        return;
    }

    for (uint32_t i = 0; i < m_header->speedDefCount; ++i) {
        if (std::strcmp(name, m_header->speedDefList[i].name) == 0) {
            m_data.speedControl.activeSpeedControl = &m_header->speedDefList[i];
        }
    }
}

// 0x005d6ed0 (PDB: 0x005d99f0 / ?UpdateDirectionControl@VehicleMovementImpl@@YAXXZ)
static void UpdateDirectionControl()
{
    DirectionDefinition* def = m_data.directionControl.activeDirControl;
    if (!def) {
        return;
    }

    if (!gPlayer->vehicle) {
        m_data.directionControl.dirWarningIndex = -1;
        m_data.direction = 1.0f;
        return;
    }

    Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
    const float playerY = playerInst->position.y;
    if (playerY > m_data.progressFurthestY) {
        m_data.progressFurthestY = playerY;
    }

    int warningIdx = m_data.directionControl.dirWarningIndex;
    if (m_data.direction < 0.0f && static_cast<float>(m_data.directionControl.angle) < m_data.angle) {
        const float maxVal = static_cast<float>(def->items[def->count - 1]);
        m_data.directionControl.dirControlCount =
            maxVal * ((m_data.progressFurthestY - playerY) * (1.0f / 30000.0f));
    } else {
        warningIdx = -1;
        m_data.directionControl.dirWarningIndex = -1;
        m_data.directionControl.dirControlCount = 0.0f;
    }

    const int prevWarningIdx = warningIdx;
    for (uint32_t i = 0; i < def->count; ++i) {
        if (static_cast<float>(def->items[i]) <= m_data.directionControl.dirControlCount) {
            warningIdx = static_cast<int>(i);
            m_data.directionControl.dirWarningIndex = warningIdx;
        }
    }

    if (prevWarningIdx != warningIdx) {
        m_data.directionControl.handled = false;
    }
}

// 0x005d7000 (PDB: 0x005d9b20 / ?UpdateSpeedControl@VehicleMovementImpl@@YAXXZ)
static void UpdateSpeedControl()
{
    if (!gPlayer->vehicle) {
        return;
    }

    SpeedDefinition* def = m_data.speedControl.activeSpeedControl;
    if (!def) {
        return;
    }

    const VehicleObjDataPrefix* vehData = static_cast<const VehicleObjDataPrefix*>(gPlayer->vehicle->extraData);
    if (!vehData || !vehData->vehicle) {
        return;
    }

    Vehicle* veh = vehData->vehicle;
    int warningIdx = m_data.speedControl.speedWarningIndex;
    if (static_cast<float>(def->speed) > veh->GetMPH()) {
        m_data.speedControl.speedControlCount += g_gameTracker.actualTimeMult;
    } else {
        warningIdx = -1;
        m_data.speedControl.speedWarningIndex = -1;
        m_data.speedControl.speedControlCount = 0.0f;
    }

    const int prevWarningIdx = warningIdx;
    for (uint32_t i = 0; i < def->count; ++i) {
        if (static_cast<float>(def->items[i]) <= m_data.speedControl.speedControlCount) {
            warningIdx = static_cast<int>(i);
            m_data.speedControl.speedWarningIndex = warningIdx;
        }
    }

    if (prevWarningIdx != warningIdx) {
        m_data.speedControl.handled = false;
    }
}

// 0x005d70e0 (PDB: 0x005d9c00 / ?UpdateProgress@VehicleMovementImpl@@YAXXZ)
static void UpdateProgress()
{
    if (m_data.progressCount > 0.0f) {
        m_data.progressCurrent += g_gameTracker.actualTimeMult * m_data.progressInterpDelta;
        m_data.progressCount -= g_gameTracker.actualTimeMult;
        SetGameValue(0x2f, m_data.progressCurrent, true);
    } else {
        m_data.progressCurrent = m_data.progressTarget;
        SetGameValue(0x2f, m_data.progressTarget, true);
    }
}

} // namespace VehicleMovementImpl

// 0x005d6b60 (PDB: 0x005d9680 / ?Query@VehicleMovement@@SAIPAUInstance@@I@Z)
unsigned int VehicleMovement::Query(Instance* instance, unsigned int query)
{
    using namespace VehicleMovementImpl;
    switch (query) {
    case 0x01:
        return 0x20u;
    case 0x17: {
        if (instance != m_instance) {
            return 0u;
        }
        evControlSaveDataData* storage = gSaveDataWorkSpace.GetStorage(sizeof(VehicleMovementSaveData));
        VehicleMovementSaveData* saveData = static_cast<VehicleMovementSaveData*>(storage->data);

        saveData->dirControlIndex = -1;
        for (uint32_t i = 0; i < m_header->dirDefCount; ++i) {
            if (m_data.directionControl.activeDirControl == &m_header->dirDefList[i]) {
                saveData->dirControlIndex = static_cast<int>(i);
            }
        }
        saveData->dirControlCount = m_data.directionControl.dirControlCount;
        saveData->dirWarningIndex = m_data.directionControl.dirWarningIndex;
        saveData->dirAngle = m_data.directionControl.angle;
        saveData->dirHandled = m_data.directionControl.handled;

        saveData->speedControlIndex = -1;
        for (uint32_t i = 0; i < m_header->speedDefCount; ++i) {
            if (m_data.speedControl.activeSpeedControl == &m_header->speedDefList[i]) {
                saveData->speedControlIndex = static_cast<int>(i);
            }
        }
        saveData->speedControlCount = m_data.speedControl.speedControlCount;
        saveData->speedWarningIndex = m_data.speedControl.speedWarningIndex;
        saveData->speedHandled = m_data.speedControl.handled;

        saveData->direction = m_data.direction;
        saveData->angle = m_data.angle;
        saveData->progressInterpDelta = m_data.progressInterpDelta;
        saveData->progressCurrent = m_data.progressCurrent;
        saveData->progressTarget = m_data.progressTarget;
        saveData->progressCount = m_data.progressCount;

        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(storage));
    }
    case 0x52:
        return 1u;
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x005d7150 (PDB: 0x005d9c70 / ?VEHMOVEMENT_SetLevelProgress@@YAXHH@Z)
void VEHMOVEMENT_SetLevelProgress(int target, int duration)
{
    using namespace VehicleMovementImpl;
    m_data.progressTarget = static_cast<float>(target);
    const float dur = static_cast<float>(duration);
    m_data.progressInterpDelta = (m_data.progressTarget - m_data.progressCurrent) / dur;
    m_data.progressCount = dur;
}

// 0x005d7180 (PDB: 0x005d9ca0 / ?VEHMOVEMENT_AddLevelProgress@@YAXHH@Z)
void VEHMOVEMENT_AddLevelProgress(int delta, int duration)
{
    using namespace VehicleMovementImpl;
    m_data.progressTarget += static_cast<float>(delta);
    const float dur = static_cast<float>(duration);
    m_data.progressInterpDelta = (m_data.progressTarget - m_data.progressCurrent) / dur;
    m_data.progressCount = dur;
}

// 0x005d71b0 (PDB: 0x005d9cd0 / ?VEHMOVEMENT_SetActiveDirectionControl@@YAXPBD@Z)
void VEHMOVEMENT_SetActiveDirectionControl(const char* name)
{
    VehicleMovementImpl::SetActiveDirectionControl(name);
}

// 0x005d71c0 (PDB: 0x005d9ce0 / ?VEHMOVEMENT_SetReverseAngle@@YAXH@Z)
void VEHMOVEMENT_SetReverseAngle(int angle)
{
    VehicleMovementImpl::m_data.directionControl.angle = angle;
}

// 0x005d71d0 (PDB: 0x005d9cf0 / ?VEHMOVEMENT_SetDirectionHandled@@YAXXZ)
void VEHMOVEMENT_SetDirectionHandled()
{
    VehicleMovementImpl::m_data.directionControl.handled = true;
}

// 0x005d71e0 (PDB: 0x005d9d00 / ?VEHMOVEMENT_IsDirectionForward@@YA_NXZ)
bool VEHMOVEMENT_IsDirectionForward()
{
    using namespace VehicleMovementImpl;
    if (!gPlayer->vehicle || !gPlayer->vehicle->extraData) {
        return true;
    }
    if (m_data.direction < 0.0f && static_cast<float>(m_data.directionControl.angle) < m_data.angle) {
        return false;
    }
    return true;
}

// 0x005d7230 (PDB: 0x005d9d50 / ?VEHMOVEMENT_GetDirectionLevel@@YAHXZ)
int VEHMOVEMENT_GetDirectionLevel()
{
    using namespace VehicleMovementImpl;
    if (m_data.directionControl.handled) {
        return -1;
    }
    return m_data.directionControl.dirWarningIndex;
}

// 0x005d7250 (PDB: 0x005d9d70 / ?VEHMOVEMENT_SetActiveSpeedControl@@YAXPBD@Z)
void VEHMOVEMENT_SetActiveSpeedControl(const char* name)
{
    VehicleMovementImpl::SetActiveSpeedControl(name);
}

// 0x005d7260 (PDB: 0x005d9d80 / ?VEHMOVEMENT_SetSpeedHandled@@YAXXZ)
void VEHMOVEMENT_SetSpeedHandled()
{
    VehicleMovementImpl::m_data.speedControl.handled = true;
}

// 0x005d7270 (PDB: 0x005d9d90 / ?VEHMOVEMENT_GetSpeedLevel@@YAHXZ)
int VEHMOVEMENT_GetSpeedLevel()
{
    using namespace VehicleMovementImpl;
    if (m_data.speedControl.handled) {
        return -1;
    }
    return m_data.speedControl.speedWarningIndex;
}

// 0x005d7290 (PDB: 0x005d9db0 / ?VEHMOVEMENT_EnterVehicleMode@@YAXXZ)
void VEHMOVEMENT_EnterVehicleMode()
{
    VehicleMovementImpl::m_vehicleModeEnabled = true;
    // Retail also invokes a no-op HUD callback (0x00613790: ret 4) with true.
}

// 0x005d72b0 (PDB: 0x005d9dd0 / ?VEHMOVEMENT_ExitVehicleMode@@YAXXZ)
void VEHMOVEMENT_ExitVehicleMode()
{
    VehicleMovementImpl::m_vehicleModeEnabled = false;
    // Retail also invokes a no-op HUD callback (0x00613790: ret 4) with false.
}

// 0x005d72d0 (PDB: 0x005d9df0 / ?VEHMOVEMENT_IsVehicleModeEnabled@@YA_NXZ)
bool VEHMOVEMENT_IsVehicleModeEnabled()
{
    return VehicleMovementImpl::m_vehicleModeEnabled;
}

// 0x005d72e0 (PDB: 0x005d9e00 / ?VEHMOVEMENT_GetRelativeSpeed@@YAHXZ)
int VEHMOVEMENT_GetRelativeSpeed()
{
    if (gPlayer->vehicle) {
        return static_cast<int>(INSTANCE_Query(gPlayer->vehicle, 0x133));
    }
    return 0;
}

// 0x005d7310 (PDB: 0x005d9e30 / ?VEHMOVEMENT_SetRelativeSpeed@@YAXH@Z)
void VEHMOVEMENT_SetRelativeSpeed(int speed)
{
    if (gPlayer->vehicle) {
        INSTANCE_Post(gPlayer->vehicle, 0x4004d, speed);
    }
}

// 0x005d7340 (PDB: 0x005d9e60 / ?Init@VehicleMovement@@SAXPAUInstance@@PAUGameTracker@@@Z)
void VehicleMovement::Init(Instance* instance, GameTracker* gameTracker)
{
    using namespace VehicleMovementImpl;
    (void)gameTracker;

    if (instance->iflags & 0x20000) {
        instance->iflags2 &= ~0x80;
        if (instance == m_instance) {
            m_instance = nullptr;
            m_header = nullptr;
        }
        return;
    }

    instance->iflags |= 0x10000;

    VehicleMovementState* state = static_cast<VehicleMovementState*>(
        cdc::Alloc::Default()->Alloc(sizeof(VehicleMovementState), cdc::kMemTagDefault));
    instance->extraData = state;
    state->state.handler = &VehicleMovementImpl::Idle;

    if (m_instance == nullptr) {
        m_data.directionControl.activeDirControl = nullptr;
        m_data.directionControl.handled = false;
        m_data.directionControl.dirControlCount = 0.0f;
        m_data.directionControl.dirWarningIndex = -1;
        m_data.directionControl.angle = 90;

        m_data.speedControl.activeSpeedControl = nullptr;
        m_data.speedControl.handled = false;
        m_data.speedControl.speedControlCount = 0.0f;
        m_data.speedControl.speedWarningIndex = -1;

        m_instance = instance;
        m_header = static_cast<DTPHeader*>(instance->object->data);

        m_data.direction = 0.0f;
        m_data.angle = 0.0f;
        m_data.progressInterpDelta = 0.0f;
        m_data.progressCurrent = 0.0f;
        m_data.progressTarget = 0.0f;
        m_data.progressCount = 0.0f;
        m_data.progressFurthestY = -1.0e8f; // 0xccbebc20
    }
}

// 0x005d7470 (PDB: 0x005d9f90 / ?Process@VehicleMovement@@SAXPAUInstance@@PAUGameTracker@@@Z)
void VehicleMovement::Process(Instance* instance, GameTracker* gameTracker)
{
    using namespace VehicleMovementImpl;
    constexpr float kRadToDeg = 57.2957763671875f; // 0xf06ee8 (0x42652ee0)

    Instance* playerInst = static_cast<Instance*>(gameTracker->playerInstance);
    if (!m_instance) {
        return;
    }

    if (playerInst->currentStreamUnitID != m_instance->currentStreamUnitID &&
        playerInst->currentStreamUnitID == instance->currentStreamUnitID) {
        m_instance = instance;
    } else if (m_instance != instance) {
        return;
    }

    if (instance->currentStreamUnitID != playerInst->currentStreamUnitID) {
        instance->iflags2 &= ~0x80;
        return;
    }

    instance->iflags2 |= 0x80;

    const cdc::Vector3 forward = -playerInst->matrix->col1;
    const cdc::Vector3 worldY = cdc::Vector3::Make(0.0f, 1.0f, 0.0f, 0.0f);
    m_data.direction = cdc::Dot3(worldY, forward);

    float lenY = worldY.Len3();
    const float lenFwd = forward.Len3();
    if (lenY < 0.1f) {
        lenY = 0.1f;
    }

    m_data.angle = cdc::ACos(m_data.direction / (lenFwd * lenY)) * kRadToDeg;

    UpdateDirectionControl();
    UpdateSpeedControl();
    UpdateProgress();
}
