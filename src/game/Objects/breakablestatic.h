#pragma once

#ifndef GAME_OBJECTS_BREAKABLESTATIC_H
#define GAME_OBJECTS_BREAKABLESTATIC_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/breakable.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;
struct evMonsterHitData;

// 0x9515 in PDB
enum BreakableStaticState {
    BREAKABLESTATIC_DeactivatedState = 0,
    BREAKABLESTATIC_DeactivatingState = 1,
    BREAKABLESTATIC_ActivatingState = 2,
    BREAKABLESTATIC_IdleState = 3,
    BREAKABLESTATIC_TkLockedState = 4,
    BREAKABLESTATIC_BreakingState = 5,
    BREAKABLESTATIC_BrokenState = 6,
    BREAKABLESTATIC_DebrisState = 7,
};

// 0x9517 in PDB
enum BreakableStaticSaveDataState {
    BREAKABLESTATIC_IdleSaveDataState = 0,
    BREAKABLESTATIC_BrokenSaveDataState = 1,
    BREAKABLESTATIC_DeactivatedSaveDataState = 2,
};

// 0x894c in PDB / size: 0x08 (8 bytes)
struct BreakableStaticDamageState {
    /* 0x00 */ uint8_t idleAnim;
    /* 0x01 */ uint8_t breakAnim;
    /* 0x02 */ uint8_t tkBreakAnim;
    /* 0x03 */ uint8_t healAnim;
    /* 0x04 */ uint8_t vulnerableHitAnim;
    /* 0x05 */ uint8_t invulnerableHitAnim;
    /* 0x06 */ uint8_t pad0;
    /* 0x07 */ uint8_t pad1;
};
static_assert(sizeof(BreakableStaticDamageState) == 0x08, "BreakableStaticDamageState size mismatch");

// 0x951f in PDB / size: 0x08 (8 bytes)
struct BreakableStaticSaveData {
    /* 0x00 */ uint8_t breakableState;
    /* 0x01 */ uint8_t pad01[3];
    /* 0x04 */ float currentHitPoints;
};
static_assert(sizeof(BreakableStaticSaveData) == 0x08, "BreakableStaticSaveData size mismatch");
static_assert(offsetof(BreakableStaticSaveData, currentHitPoints) == 0x04, "BreakableStaticSaveData::currentHitPoints offset mismatch");

// 0x8982 in PDB / size: 0x48 (72 bytes)
struct BreakableStaticProp {
    /* 0x00 */ BreakableProp base;
    /* 0x2c */ float offsetFrequency;
    /* 0x30 */ float offsetAmplitude;
    /* 0x34 */ float rotationRate;
    /* 0x38 */ uint8_t breakableStaticFlags;
    /* 0x39 */ uint8_t activatedModel;
    /* 0x3a */ uint8_t deactivatedModel;
    /* 0x3b */ uint8_t activateAnim;
    /* 0x3c */ uint8_t deactivateAnim;
    /* 0x3d */ uint8_t tkAcquireAnim;
    /* 0x3e */ uint16_t pad3e;
    /* 0x40 */ BreakableStaticDamageState* damageStates;
    /* 0x44 */ uint8_t numDamageStates;
    /* 0x45 */ uint8_t pad45[3];
};
static_assert(sizeof(BreakableStaticProp) == 0x48, "BreakableStaticProp size mismatch");
static_assert(offsetof(BreakableStaticProp, offsetFrequency) == 0x2c, "BreakableStaticProp::offsetFrequency offset mismatch");
static_assert(offsetof(BreakableStaticProp, breakableStaticFlags) == 0x38, "BreakableStaticProp::breakableStaticFlags offset mismatch");
static_assert(offsetof(BreakableStaticProp, damageStates) == 0x40, "BreakableStaticProp::damageStates offset mismatch");
static_assert(offsetof(BreakableStaticProp, numDamageStates) == 0x44, "BreakableStaticProp::numDamageStates offset mismatch");

// 0x8942 in PDB / size: 0xa0 (160 bytes)
struct BreakableStaticData {
    /* 0x00 */ BreakableData base;
    /* 0x80 */ cdc::Vector3 acquirePos;
    /* 0x90 */ unsigned int timer;
    /* 0x94 */ float previousHitPoints;
    /* 0x98 */ uint8_t currentDamageState;
    /* 0x9c */ unsigned int artifactId;
};
static_assert(sizeof(BreakableStaticData) == 0xa0, "BreakableStaticData size mismatch");
static_assert(offsetof(BreakableStaticData, acquirePos) == 0x80, "BreakableStaticData::acquirePos offset mismatch");
static_assert(offsetof(BreakableStaticData, timer) == 0x90, "BreakableStaticData::timer offset mismatch");
static_assert(offsetof(BreakableStaticData, previousHitPoints) == 0x94, "BreakableStaticData::previousHitPoints offset mismatch");
static_assert(offsetof(BreakableStaticData, currentDamageState) == 0x98, "BreakableStaticData::currentDamageState offset mismatch");
static_assert(offsetof(BreakableStaticData, artifactId) == 0x9c, "BreakableStaticData::artifactId offset mismatch");

// 0x96f7 in PDB / size: 0x20 (32 bytes)
struct BreakableStaticIntroData {
    /* 0x00 */ GenericIntroData base;
    /* 0x18 */ unsigned int artifactId;
    /* 0x1c */ uint8_t startActivated;
    /* 0x1d */ uint8_t pad1d[3];
};
static_assert(sizeof(BreakableStaticIntroData) == 0x20, "BreakableStaticIntroData size mismatch");
static_assert(offsetof(BreakableStaticIntroData, artifactId) == 0x18, "BreakableStaticIntroData::artifactId offset mismatch");
static_assert(offsetof(BreakableStaticIntroData, startActivated) == 0x1c, "BreakableStaticIntroData::startActivated offset mismatch");

// 0x005233f0 (PDB: 0x00524fe0 / ?BREAKABLESTATIC_PickCurrentDamageState@@YAEEMME@Z)
uint8_t BREAKABLESTATIC_PickCurrentDamageState(
    uint8_t numDamageStates,
    float currentHitPoints,
    float maxHitPoints,
    uint8_t bIncludeDebris);

// 0x00523450 (PDB: 0x00525040 / ?BREAKABLESTATIC_UpdateDamageState@@YAXPAUInstance@@@Z)
void BREAKABLESTATIC_UpdateDamageState(Instance* instance);

// 0x00523580 (PDB: 0x00525170 / ?BREAKABLESTATIC_IsActivated@@YA_NPBUBreakableData@@@Z)
bool BREAKABLESTATIC_IsActivated(const BreakableData* data);

// 0x00523590 (PDB: 0x00525180 / ?BREAKABLESTATIC_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLESTATIC_Process(Instance* instance, GameTracker* gameTracker);

// 0x005236c0 (PDB: 0x005252b0 / ?BREAKABLESTATIC_Query@@YAIPAUInstance@@I@Z)
unsigned int BREAKABLESTATIC_Query(Instance* instance, unsigned int query);

// 0x004702f0 (PDB: 0x004702f0 / ?BREAKABLESTATIC_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLESTATIC_Collide(Instance* instance, GameTracker* gameTracker);

// 0x005239a0 (PDB: 0x00525590 / ?BREAKABLESTATIC_Break@@YAXPAUInstance@@_N@Z)
void BREAKABLESTATIC_Break(Instance* thisInstance, bool fromMessage);

// 0x00523a90 (PDB: 0x00525680 / ?BREAKABLESTATIC_AttemptToInflictDamage@@YAXPAUInstance@@PBUevMonsterHitData@@H_N2@Z)
void BREAKABLESTATIC_AttemptToInflictDamage(
    Instance* thisInstance,
    const evMonsterHitData* hitData,
    int messageId,
    bool forceDamage,
    bool inflictOnlyOneHitPointOfDamage);

// 0x005256f0 in PDB / COMDAT no-op
void BREAKABLESTATIC_CommonUninit(Instance* instance);

// 0x00523b10 (PDB: 0x00525700 / ?BREAKABLESTATIC_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void BREAKABLESTATIC_ProcessIntroData(Instance* instance, void* introData);

// 0x00523b70 (PDB: 0x00525760 / ?BREAKABLESTATIC_ProceduralTKAcquireAnimation@@YAXPAUInstance@@@Z)
void BREAKABLESTATIC_ProceduralTKAcquireAnimation(Instance* thisInstance);

// 0x00523c40 (PDB: 0x00525830 / ?BREAKABLESTATIC_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* BREAKABLESTATIC_MessageHandler(Instance* instance, Message* message);

// 0x00524490 (PDB: 0x00526080 / ?BREAKABLESTATIC_CommonInit@@YAXPAUInstance@@PAUBreakableStaticData@@@Z)
void BREAKABLESTATIC_CommonInit(Instance* instance, BreakableStaticData* data);

// 0x005245e0 (PDB: 0x005261d0 / ?BREAKABLESTATIC_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void BREAKABLESTATIC_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_BREAKABLESTATIC_H
