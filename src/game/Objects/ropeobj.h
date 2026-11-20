#ifndef GAME_OBJECTS_ROPEOBJ_H
#define GAME_OBJECTS_ROPEOBJ_H

#include "game/Objects/zipline.h"
#include "game/Physics/Rope.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct LayeredSound;
class Rope;

// PDB: ROPEOBJ_ConnectionType (TI: 0x9564)
enum ROPEOBJ_ConnectionType : uint8_t {
    ROPEOBJ_Ground = 0,
    ROPEOBJ_Air    = 1,
    ROPEOBJ_Body   = 2,
};

// Size: 0x04 bytes (TI: 0x6e4b)
struct _ObjSaveData {
    /* 0x000 */ uint32_t mode;
};
static_assert(sizeof(_ObjSaveData) == 0x04, "_ObjSaveData size mismatch");

// Size: 0x08 bytes (TI: 0x700a)
struct RopeObjSaveData {
    /* 0x000 */ _ObjSaveData state;
    /* 0x004 */ int saveFlags;
};
static_assert(sizeof(RopeObjSaveData) == 0x08, "RopeObjSaveData size mismatch");

// Size: 0x48 bytes (TI: 0x6ea8)
struct RopeObjProp {
    /* 0x000 */ ObjProp prop;
    /* 0x008 */ float gravity;
    /* 0x00c */ float damping;
    /* 0x010 */ float dampingRampStart;
    /* 0x014 */ float dampingRampEnd;
    /* 0x018 */ float lateralDamping;
    /* 0x01c */ float minClimbOffset;
    /* 0x020 */ float maxClimbOffset;
    /* 0x024 */ float linearDensity;
    /* 0x028 */ float windVelocity;
    /* 0x02c */ float softness;
    /* 0x030 */ LayeredSound* sound;
    /* 0x034 */ RopeRenderParameters renderParams;
};
static_assert(sizeof(RopeObjProp) == 0x48, "RopeObjProp size mismatch");
static_assert(offsetof(RopeObjProp, sound) == 0x30, "RopeObjProp::sound offset mismatch");
static_assert(offsetof(RopeObjProp, renderParams) == 0x34, "RopeObjProp::renderParams offset mismatch");

// Size: 0x74 bytes (TI: 0x9566)
struct RopeObjIntroData : public GenericIntroData {
    /* 0x018 */ uint8_t topConnectType;
    /* 0x019 */ uint8_t bottomConnectType;
    /* 0x01a */ uint16_t topConnectInstance;
    /* 0x01c */ uint8_t topConnectModelIndex;
    /* 0x01d */ uint8_t topConnectModelMarkerIndex;
    /* 0x01e */ uint16_t bottomConnectInstance;
    /* 0x020 */ uint8_t bottomConnectModelIndex;
    /* 0x021 */ uint8_t bottomConnectModelMarkerIndex;
    /* 0x022 */ uint16_t pad022;
    /* 0x024 */ float gravity;
    /* 0x028 */ float damping;
    /* 0x02c */ float dampingRampStart;
    /* 0x030 */ float dampingRampEnd;
    /* 0x034 */ float lateralDamping;
    /* 0x038 */ float minClimbOffset;
    /* 0x03c */ float maxClimbOffset;
    /* 0x040 */ float linearDensity;
    /* 0x044 */ float windVelocity;
    /* 0x048 */ float softness;
    /* 0x04c */ uint16_t collisionPlaneInstance0;
    /* 0x04e */ uint16_t collisionPlaneInstance1;
    /* 0x050 */ int ropeCameraDTPID;
    /* 0x054 */ uint32_t ropeCameraOverridesMovement;
    /* 0x058 */ float soundInputMin;
    /* 0x05c */ float soundInputMax;
    /* 0x060 */ RopeRenderParameters renderParams;
};
static_assert(sizeof(RopeObjIntroData) == 0x74, "RopeObjIntroData size mismatch");

// Size: 0x78 bytes (TI: 0x7013)
struct RopeObjData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ Rope* rope;
    /* 0x058 */ void* markup;
    /* 0x05c */ _WasHitData wasHitData;
    /* 0x068 */ int flags;
    /* 0x06c */ bool pendingRestore;
    /* 0x06d */ uint8_t pad06d[3];
    /* 0x070 */ RopeObjSaveData pendingRestoreData;
};
static_assert(sizeof(RopeObjData) == 0x78, "RopeObjData size mismatch");
static_assert(offsetof(RopeObjData, rope) == 0x54, "RopeObjData::rope offset mismatch");
static_assert(offsetof(RopeObjData, markup) == 0x58, "RopeObjData::markup offset mismatch");
static_assert(offsetof(RopeObjData, wasHitData) == 0x5c, "RopeObjData::wasHitData offset mismatch");
static_assert(offsetof(RopeObjData, flags) == 0x68, "RopeObjData::flags offset mismatch");
static_assert(offsetof(RopeObjData, pendingRestore) == 0x6c, "RopeObjData::pendingRestore offset mismatch");
static_assert(offsetof(RopeObjData, pendingRestoreData) == 0x70, "RopeObjData::pendingRestoreData offset mismatch");

// 0x0053d2c0 (PDB: 0x0053f2c0 / ?ROPEOBJ_Query@@YAIPAUInstance@@I@Z)
unsigned int ROPEOBJ_Query(Instance* instance, unsigned int query);

// 0x0053d500 (PDB: 0x0053f500 / ?ROPEOBJ_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void ROPEOBJ_ProcessIntroData(Instance* instance, void* introData);

// 0x0053d570 (PDB: 0x0053f570 / ?ROPEOBJ_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ROPEOBJ_Init(Instance* instance, GameTracker* gameTracker);

// 0x0053d7d0 (PDB: 0x0053f7d0 / ?ROPEOBJ_CreateRope@@YAXPAUInstance@@@Z)
void ROPEOBJ_CreateRope(Instance* instance);

// 0x0053e130 (PDB: 0x00540130 / ?ROPEOBJ_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ROPEOBJ_Process(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_ROPEOBJ_H
