#pragma once

#ifndef GAME_INPUT_INPUTSYSTEM_H
#define GAME_INPUT_INPUTSYSTEM_H

#include <cstddef>
#include <cstdint>

class InputDevice;
class InputSystem;
struct InputActionConfig;

// PDB: INPUTAXIS (TI: 0x862e)
enum INPUTAXIS {
    INPUTAXIS_LANALOGUEX = 0,
    INPUTAXIS_LANALOGUEY = 1,
    INPUTAXIS_RANALOGUEX = 2,
    INPUTAXIS_RANALOGUEY = 3,
    INPUTAXIS_MOUSEX     = 16,
    INPUTAXIS_MOUSEY     = 17,
};

// PDB: INPUTACTION (TI: 0x62e0, partial relevant constants)
enum INPUTACTION {
    INPUTACTION_NONE                     = 0,
    INPUTACTION_UP                       = 1,
    INPUTACTION_DOWN                     = 2,
    INPUTACTION_LEFT                     = 3,
    INPUTACTION_RIGHT                    = 4,
    INPUTACTION_DPAD_UP                  = 5,
    INPUTACTION_DPAD_DOWN                = 6,
    INPUTACTION_DPAD_LEFT                = 7,
    INPUTACTION_DPAD_RIGHT               = 8,
    INPUTACTION_START                    = 9,
    INPUTACTION_L1                       = 20,
    INPUTACTION_R1                       = 21,
    INPUTACTION_L2                       = 22,
    INPUTACTION_R2                       = 23,
    INPUTACTION_SwimmingSurfaceSwim      = 132,
    INPUTACTION_SwimmingSubmergedTurn    = 133,
    INPUTACTION_SwimmingSubmergedSwim    = 134,
    INPUTACTION_SwimmingDivetoSubmerged  = 135,
    INPUTACTION_SwimmingResurface        = 136,
    INPUTACTION_SwimmingClimbOut         = 137,
    INPUTACTION_SwimmingWalkOut          = 138,
    INPUTACTION_SwimmingFast             = 139,
    INPUTACTION_VehicleGas               = 206,
    INPUTACTION_VehicleBrake             = 207,
};

// Size: 0x14 bytes (TI: 0x70c2)
class InputActionMapper {
public:
    // Size: 0x18 bytes (TI: 0x70e7)
    struct ActionResult {
        /* 0x00 */ unsigned int state;
        /* 0x04 */ unsigned int lastModTime;
        /* 0x08 */ unsigned int savedState[2];
        /* 0x10 */ unsigned int savedLastModTime[2];
    };

    struct ActionState;
    struct ActionPart;

    /* 0x00 */ ActionResult* m_pActionResults;
    /* 0x04 */ ActionState* m_pActionStates;
    /* 0x08 */ ActionPart* m_pActionParts;
    /* 0x0c */ const InputActionConfig* m_pConfig;
    /* 0x10 */ InputSystem* m_pInputSys;
};

// Size: 0x28 bytes (TI: 0x6fbd)
class InputSystem {
public:
    struct Button;

    // Size: 0x0c bytes (TI: 0x6fd5)
    struct Axis {
        /* 0x00 */ float value;
        /* 0x04 */ float savedValue[2];
    };

    /* 0x00 */ unsigned int m_numButtons;
    /* 0x04 */ unsigned int m_numAxis;
    /* 0x08 */ InputDevice* m_pDevice;
    /* 0x0c */ bool m_bRequestFullState;
    /* 0x0d */ uint8_t pad0d[3];
    /* 0x10 */ Button* m_pButtons;
    /* 0x14 */ Axis* m_pAxis;
    /* 0x18 */ InputActionMapper* m_pActionMapper;
    /* 0x1c */ unsigned int m_timeStamp;
    /* 0x20 */ unsigned int m_savedTimeStamps[2];

    float GetAxisValue(int axis); // 0x004e3c50 (PDB: 0x004e55d0)
};

static_assert(sizeof(InputActionMapper::ActionResult) == 0x18, "InputActionMapper::ActionResult size mismatch");
static_assert(sizeof(InputActionMapper) == 0x14, "InputActionMapper size mismatch");
static_assert(sizeof(InputSystem::Axis) == 0x0c, "InputSystem::Axis size mismatch");
static_assert(sizeof(InputSystem) == 0x28, "InputSystem size mismatch");
static_assert(offsetof(InputSystem, m_pAxis) == 0x14, "InputSystem::m_pAxis offset mismatch");
static_assert(offsetof(InputSystem, m_pActionMapper) == 0x18, "InputSystem::m_pActionMapper offset mismatch");

extern InputSystem* INPUT_instances[]; // 0x011015c0 (PDB: 0x011047c0)

#endif // GAME_INPUT_INPUTSYSTEM_H
