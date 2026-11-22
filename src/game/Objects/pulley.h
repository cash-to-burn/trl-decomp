#pragma once

#ifndef GAME_OBJECTS_PULLEY_H
#define GAME_OBJECTS_PULLEY_H

#include "game/Objects/objects.h"
#include "game/Objects/zipline.h"
#include "game/Physics/Rope.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
class Joint;
struct Message;

// PDB: PulleyFlags (TI: 0x9604)
enum PulleyFlags {
    Pulley_BrokePulleyJoint = 1,
};

// 0x9608 in PDB / size: 0x1c (28 bytes)
struct PulleyProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ RopeRenderParameters renderParams;
};
static_assert(sizeof(PulleyProp) == 0x1c, "PulleyProp size mismatch");
static_assert(offsetof(PulleyProp, renderParams) == 0x08, "PulleyProp::renderParams offset mismatch");

// 0x9607 in PDB / size: 0x70 (112 bytes)
struct PulleyData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ Joint* pulleyJoint;
    /* 0x58 */ Joint* ropeJoint1;
    /* 0x5c */ Joint* ropeJoint2;
    /* 0x60 */ int flags;
    /* 0x64 */ _WasHitData wasHitData;
};
static_assert(sizeof(PulleyData) == 0x70, "PulleyData size mismatch");
static_assert(offsetof(PulleyData, pulleyJoint) == 0x54, "PulleyData::pulleyJoint offset mismatch");
static_assert(offsetof(PulleyData, ropeJoint1) == 0x58, "PulleyData::ropeJoint1 offset mismatch");
static_assert(offsetof(PulleyData, ropeJoint2) == 0x5c, "PulleyData::ropeJoint2 offset mismatch");
static_assert(offsetof(PulleyData, flags) == 0x60, "PulleyData::flags offset mismatch");
static_assert(offsetof(PulleyData, wasHitData) == 0x64, "PulleyData::wasHitData offset mismatch");

// 0x960c in PDB / size: 0x48 (72 bytes), inherits GenericIntroData
struct PulleyIntroData {
    /* 0x00 */ GenericIntroData base;
    /* 0x18 */ uint16_t groundMarker1;
    /* 0x1a */ uint16_t instance1;
    /* 0x1c */ uint8_t modelIndex1;
    /* 0x1d */ uint8_t modelMarkerIndex1;
    /* 0x1e */ uint16_t groundMarker2;
    /* 0x20 */ uint16_t instance2;
    /* 0x22 */ uint8_t modelIndex2;
    /* 0x23 */ uint8_t modelMarkerIndex2;
    /* 0x24 */ float maxLength1;
    /* 0x28 */ float maxLength2;
    /* 0x2c */ float ratio;
    /* 0x30 */ uint8_t flags;
    /* 0x31 */ uint8_t pad31[3];
    /* 0x34 */ RopeRenderParameters renderParams;
};
static_assert(sizeof(PulleyIntroData) == 0x48, "PulleyIntroData size mismatch");
static_assert(offsetof(PulleyIntroData, groundMarker1) == 0x18, "PulleyIntroData::groundMarker1 offset mismatch");
static_assert(offsetof(PulleyIntroData, instance1) == 0x1a, "PulleyIntroData::instance1 offset mismatch");
static_assert(offsetof(PulleyIntroData, groundMarker2) == 0x1e, "PulleyIntroData::groundMarker2 offset mismatch");
static_assert(offsetof(PulleyIntroData, instance2) == 0x20, "PulleyIntroData::instance2 offset mismatch");
static_assert(offsetof(PulleyIntroData, maxLength1) == 0x24, "PulleyIntroData::maxLength1 offset mismatch");
static_assert(offsetof(PulleyIntroData, ratio) == 0x2c, "PulleyIntroData::ratio offset mismatch");
static_assert(offsetof(PulleyIntroData, flags) == 0x30, "PulleyIntroData::flags offset mismatch");
static_assert(offsetof(PulleyIntroData, renderParams) == 0x34, "PulleyIntroData::renderParams offset mismatch");

// 0x00534810 (PDB: 0x005364c0 / ?PULLEY_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* PULLEY_MessageHandler(Instance* instance, Message* message);

// 0x00534870 (PDB: 0x00536520 / ?PULLEY_PulleyJointDestroyedCallback@@YAXPAXPAVJoint@@@Z)
void PULLEY_PulleyJointDestroyedCallback(void* clientData, Joint* joint);

// 0x00534890 (PDB: 0x00536540 / ?PULLEY_Rope1JointDestroyedCallback@@YAXPAXPAVJoint@@@Z)
void PULLEY_Rope1JointDestroyedCallback(void* clientData, Joint* joint);

// 0x005348b0 (PDB: 0x00536560 / ?PULLEY_Rope2JointDestroyedCallback@@YAXPAXPAVJoint@@@Z)
void PULLEY_Rope2JointDestroyedCallback(void* clientData, Joint* joint);

// 0x00534980 (PDB: 0x00536630 / ?PULLEY_Query@@YAIPAUInstance@@I@Z)
unsigned int PULLEY_Query(Instance* instance, unsigned int query);

// 0x00534b10 (PDB: 0x005367c0 / ?PULLEY_Create@@YAXPAUInstance@@@Z)
void PULLEY_Create(Instance* instance);

// 0x00534e50 (PDB: 0x00536b00 / ?PULLEY_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PULLEY_Init(Instance* instance, GameTracker* gameTracker);

// 0x00534f20 (PDB: 0x00536bd0 / ?PULLEY_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PULLEY_Process(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_PULLEY_H
