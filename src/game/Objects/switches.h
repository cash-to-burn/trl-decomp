#pragma once

#ifndef GAME_OBJECTS_SWITCHES_H
#define GAME_OBJECTS_SWITCHES_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/objects.h"
#include "game/Objects/ropeobj.h"
#include "game/Objects/vehicleobj.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;

// PDB: _SwitchProp (TI: 0x8c78, size: 0x54)
struct _SwitchProp {
    /* 0x000 */ ObjProp prop;
    /* 0x008 */ int16_t switchClass;
    /* 0x00a */ uint8_t onAnim;
    /* 0x00b */ uint8_t offAnim;
    /* 0x00c */ uint8_t failedOnAnim;
    /* 0x00d */ uint8_t failedOffAnim;
    /* 0x00e */ uint8_t shutAnim;
    /* 0x00f */ uint8_t onWalkTimer;
    /* 0x010 */ uint8_t offWalkTimer;
    /* 0x011 */ uint8_t walkMode;
    /* 0x012 */ uint8_t leftAnim;
    /* 0x013 */ uint8_t rightAnim;
    /* 0x014 */ uint8_t razielLeftAnim;
    /* 0x015 */ uint8_t razielRightAnim;
    /* 0x016 */ uint8_t razielTKLeftAnim;
    /* 0x017 */ uint8_t razielTKRightAnim;
    /* 0x018 */ uint8_t kainLeftAnim;
    /* 0x019 */ uint8_t kainRightAnim;
    /* 0x01a */ uint8_t kainTKLeftAnim;
    /* 0x01b */ uint8_t kainTKRightAnim;
    /* 0x01c */ int16_t onTimeout;
    /* 0x01e */ uint16_t edgeDistance;
    /* 0x020 */ uint8_t rotNode;
    /* 0x021 */ uint8_t razielOnAnim;
    /* 0x022 */ uint8_t razielOffAnim;
    /* 0x023 */ uint8_t razielFailedOnAnim;
    /* 0x024 */ uint8_t razielFailedOffAnim;
    /* 0x025 */ uint8_t razielTKOnAnim;
    /* 0x026 */ uint8_t razielTKOffAnim;
    /* 0x027 */ uint8_t razielTKFailedOnAnim;
    /* 0x028 */ uint8_t razielTKFailedOffAnim;
    /* 0x029 */ uint8_t kainOnAnim;
    /* 0x02a */ uint8_t kainOffAnim;
    /* 0x02b */ uint8_t kainFailedOnAnim;
    /* 0x02c */ uint8_t kainFailedOffAnim;
    /* 0x02d */ uint8_t kainTKOnAnim;
    /* 0x02e */ uint8_t kainTKOffAnim;
    /* 0x02f */ uint8_t kainTKFailedOnAnim;
    /* 0x030 */ uint8_t kainTKFailedOffAnim;
    /* 0x031 */ uint8_t startMode;
    /* 0x032 */ uint8_t startAnim;
    /* 0x033 */ uint8_t flags;
    /* 0x034 */ uint8_t timeoutAnim;
    /* 0x035 */ uint8_t pad35[3];
    /* 0x038 */ EngagementProp engageProp;
};
static_assert(sizeof(_SwitchProp) == 0x54, "_SwitchProp size mismatch");
static_assert(offsetof(_SwitchProp, onTimeout) == 0x1c, "_SwitchProp::onTimeout offset mismatch");
static_assert(offsetof(_SwitchProp, startMode) == 0x31, "_SwitchProp::startMode offset mismatch");
static_assert(offsetof(_SwitchProp, flags) == 0x33, "_SwitchProp::flags offset mismatch");
static_assert(offsetof(_SwitchProp, timeoutAnim) == 0x34, "_SwitchProp::timeoutAnim offset mismatch");
static_assert(offsetof(_SwitchProp, engageProp) == 0x38, "_SwitchProp::engageProp offset mismatch");

// PDB: _SwitchData (TI: 0x8d2d, size: 0x90)
struct _SwitchData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ int mode;
    /* 0x058 */ float accumulator;
    /* 0x05c */ unsigned int onTimer;
    /* 0x060 */ float targetZRotation;
    /* 0x064 */ uint8_t pad64[12];
    /* 0x070 */ cdc::Vector3 axis;
    /* 0x080 */ int16_t onTimeout;
    /* 0x082 */ int8_t switchRot;
    /* 0x083 */ uint8_t pad83[13];
};
static_assert(sizeof(_SwitchData) == 0x90, "_SwitchData size mismatch");
static_assert(offsetof(_SwitchData, mode) == 0x54, "_SwitchData::mode offset mismatch");
static_assert(offsetof(_SwitchData, accumulator) == 0x58, "_SwitchData::accumulator offset mismatch");
static_assert(offsetof(_SwitchData, onTimer) == 0x5c, "_SwitchData::onTimer offset mismatch");
static_assert(offsetof(_SwitchData, targetZRotation) == 0x60, "_SwitchData::targetZRotation offset mismatch");
static_assert(offsetof(_SwitchData, axis) == 0x70, "_SwitchData::axis offset mismatch");
static_assert(offsetof(_SwitchData, onTimeout) == 0x80, "_SwitchData::onTimeout offset mismatch");
static_assert(offsetof(_SwitchData, switchRot) == 0x82, "_SwitchData::switchRot offset mismatch");

// PDB: _SwitchSaveData (TI: 0x9532, size: 0x20)
struct _SwitchSaveData {
    /* 0x000 */ _ObjSaveData state;
    /* 0x004 */ int mode;
    /* 0x008 */ float accumulator;
    /* 0x00c */ float targetZRotation;
    /* 0x010 */ float zRot;
    /* 0x014 */ int16_t anim;
    /* 0x016 */ int16_t frame;
    /* 0x018 */ int animMode;
    /* 0x01c */ int8_t switchRot;
    /* 0x01d */ uint8_t pad1d[3];
};
static_assert(sizeof(_SwitchSaveData) == 0x20, "_SwitchSaveData size mismatch");
static_assert(offsetof(_SwitchSaveData, anim) == 0x14, "_SwitchSaveData::anim offset mismatch");
static_assert(offsetof(_SwitchSaveData, animMode) == 0x18, "_SwitchSaveData::animMode offset mismatch");
static_assert(offsetof(_SwitchSaveData, switchRot) == 0x1c, "_SwitchSaveData::switchRot offset mismatch");

// PDB: SwitchIntroData (TI: 0x9534, size: 0x1c)
struct SwitchIntroData : public GenericIntroData {
    /* 0x018 */ int16_t onTimeout;
    /* 0x01a */ uint16_t pad1a;
};
static_assert(sizeof(SwitchIntroData) == 0x1c, "SwitchIntroData size mismatch");

// 0x00542db0 (PDB: 0x00544db0 / ?SWITCH_Query@@YAIPAUInstance@@I@Z)
unsigned int SWITCH_Query(Instance* instance, unsigned int query);

// 0x00543000 (PDB: 0x00545000 / ?SWITCH_Toggle@@YAXPAUInstance@@@Z)
void SWITCH_Toggle(Instance* instance);

// 0x005431b0 (PDB: 0x005451b0 / ?SWITCH_Set@@YAXPAUInstance@@H@Z)
void SWITCH_Set(Instance* instance, int on);

// 0x00543290 (PDB: 0x00545290 / ?SWITCH_Rotate@@YAXPAUInstance@@H@Z)
void SWITCH_Rotate(Instance* instance, int mode);

// 0x005433b0 (PDB: 0x005453b0 / ?SWITCH_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void SWITCH_ProcessIntroData(Instance* instance, void* introData);

// 0x005433e0 (PDB: 0x005453e0 / ?SWITCH_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SWITCH_Process(Instance* instance, GameTracker* gameTracker);

// 0x005436e0 (PDB: 0x005456e0 / ?SWITCH_Idle@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* SWITCH_Idle(Instance* instance, Message* message);

// 0x00543900 (PDB: 0x00545900 / ?SWITCH_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SWITCH_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_SWITCHES_H
