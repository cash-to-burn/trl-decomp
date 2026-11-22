#pragma once

#ifndef GAME_OBJECTS_ANIMATED_H
#define GAME_OBJECTS_ANIMATED_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/flammable.h"
#include "game/Objects/modifiable.h"
#include "game/Objects/objects.h"
#include "game/Objects/ropeobj.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;
struct RigidBodyProp;

namespace Dialogue {
struct ConversationProp;

// 0x7b10 in PDB / size: 0x18 (24 bytes; followed by conversationPtr[numConversations])
struct DialogueProp {
    /* 0x00 */ uint16_t flags;
    /* 0x02 */ uint16_t pad02;
    /* 0x04 */ float hailDistance;
    /* 0x08 */ float enterDistance;
    /* 0x0c */ float exitDistance;
    /* 0x10 */ uint8_t facingAnim;
    /* 0x11 */ uint8_t facingJoint;
    /* 0x12 */ uint16_t facingRate;
    /* 0x14 */ int numConversations;
    /* 0x18 */ ConversationProp* conversationPtr[];
};
static_assert(sizeof(DialogueProp) == 0x18, "Dialogue::DialogueProp size mismatch");
static_assert(offsetof(DialogueProp, hailDistance) == 0x04, "DialogueProp::hailDistance offset mismatch");
static_assert(offsetof(DialogueProp, facingRate) == 0x12, "DialogueProp::facingRate offset mismatch");
static_assert(offsetof(DialogueProp, numConversations) == 0x14, "DialogueProp::numConversations offset mismatch");
} // namespace Dialogue

// 0x7b13 in PDB / size: 0x04 (4 bytes)
struct DrawGroupSetProp {
    /* 0x00 */ unsigned int drawgroups;
};
static_assert(sizeof(DrawGroupSetProp) == 0x04, "DrawGroupSetProp size mismatch");

// 0x7b8c in PDB / size: 0x08 (8 bytes; followed by drawgroupsPtr[numDrawgroupSets])
struct DrawGroupControllerProp {
    /* 0x00 */ uint16_t flags;
    /* 0x02 */ uint16_t pad02;
    /* 0x04 */ int numDrawgroupSets;
    /* 0x08 */ DrawGroupSetProp* drawgroupsPtr[];
};
static_assert(sizeof(DrawGroupControllerProp) == 0x08, "DrawGroupControllerProp size mismatch");
static_assert(offsetof(DrawGroupControllerProp, numDrawgroupSets) == 0x04, "DrawGroupControllerProp::numDrawgroupSets offset mismatch");

// 0x700c in PDB / size: 0x04 (4 bytes)
struct DrawgroupIntroProp {
    /* 0x00 */ unsigned int drawgroups;
};
static_assert(sizeof(DrawgroupIntroProp) == 0x04, "DrawgroupIntroProp size mismatch");

// 0x9751 in PDB / size: 0x3c (60 bytes)
struct AnimatedProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ int8_t startAnimMode;
    /* 0x09 */ uint8_t startAnim;
    /* 0x0a */ uint8_t idleAnim;
    /* 0x0b */ uint8_t triggeredAnim;
    /* 0x0c */ int m_numExtraAnims;
    /* 0x10 */ uint8_t m_extraAnims[8];
    /* 0x18 */ float parentAnimSpeedScalar;
    /* 0x1c */ RigidBodyProp* rigidBodyProp;
    /* 0x20 */ FlammableIntroData* flammableData;
    /* 0x24 */ Dialogue::DialogueProp* dialogueProp;
    /* 0x28 */ DrawGroupControllerProp* drawgroupControllerProp;
    /* 0x2c */ _ModObjStateProp* modObjInitialState;
    /* 0x30 */ _ModObjStateProp** modObjStateProp;
    /* 0x34 */ _ModObjReactionProp** modObjReactionProp;
    /* 0x38 */ int16_t analyzerBrief;
    /* 0x3a */ int16_t lookatSegment;
};
static_assert(sizeof(AnimatedProp) == 0x3c, "AnimatedProp size mismatch");
static_assert(offsetof(AnimatedProp, m_numExtraAnims) == 0x0c, "AnimatedProp::m_numExtraAnims offset mismatch");
static_assert(offsetof(AnimatedProp, parentAnimSpeedScalar) == 0x18, "AnimatedProp::parentAnimSpeedScalar offset mismatch");
static_assert(offsetof(AnimatedProp, rigidBodyProp) == 0x1c, "AnimatedProp::rigidBodyProp offset mismatch");
static_assert(offsetof(AnimatedProp, dialogueProp) == 0x24, "AnimatedProp::dialogueProp offset mismatch");
static_assert(offsetof(AnimatedProp, analyzerBrief) == 0x38, "AnimatedProp::analyzerBrief offset mismatch");
static_assert(offsetof(AnimatedProp, lookatSegment) == 0x3a, "AnimatedProp::lookatSegment offset mismatch");

// 0x94cb in PDB / size: 0xa0 (160 bytes)
struct alignas(16) AnimatedData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ uint8_t waterState;
    /* 0x55 */ uint8_t restoreAnim;
    /* 0x56 */ uint8_t restoreFrame;
    /* 0x57 */ uint8_t restoreAnimMode;
    /* 0x58 */ uint8_t pad58[8];
    /* 0x60 */ cdc::Vector3 centerOfMass;
    /* 0x70 */ cdc::Vector3 previousPos;
    /* 0x80 */ unsigned int flags;
    /* 0x84 */ int16_t analyzerTextIndex;
    /* 0x86 */ int8_t FXMode;
    /* 0x87 */ uint8_t pad87;
    /* 0x88 */ _WasHitData wasHitData;
};
static_assert(sizeof(AnimatedData) == 0xa0, "AnimatedData size mismatch");
static_assert(offsetof(AnimatedData, waterState) == 0x54, "AnimatedData::waterState offset mismatch");
static_assert(offsetof(AnimatedData, centerOfMass) == 0x60, "AnimatedData::centerOfMass offset mismatch");
static_assert(offsetof(AnimatedData, previousPos) == 0x70, "AnimatedData::previousPos offset mismatch");
static_assert(offsetof(AnimatedData, flags) == 0x80, "AnimatedData::flags offset mismatch");
static_assert(offsetof(AnimatedData, analyzerTextIndex) == 0x84, "AnimatedData::analyzerTextIndex offset mismatch");
static_assert(offsetof(AnimatedData, FXMode) == 0x86, "AnimatedData::FXMode offset mismatch");
static_assert(offsetof(AnimatedData, wasHitData) == 0x88, "AnimatedData::wasHitData offset mismatch");

// 0x974b in PDB / size: 0x18 (24 bytes)
struct _AnimatedSaveData {
    /* 0x00 */ _ObjSaveData state;
    /* 0x04 */ int16_t anim;
    /* 0x06 */ int16_t frame;
    /* 0x08 */ int animMode;
    /* 0x0c */ FlammableSaveData flammable;
    /* 0x14 */ ModObjSaveData modifiable;
};
static_assert(sizeof(_AnimatedSaveData) == 0x18, "_AnimatedSaveData size mismatch");
static_assert(offsetof(_AnimatedSaveData, flammable) == 0x0c, "_AnimatedSaveData::flammable offset mismatch");
static_assert(offsetof(_AnimatedSaveData, modifiable) == 0x14, "_AnimatedSaveData::modifiable offset mismatch");

// 0x975e in PDB / size: 0x20 (32 bytes), inherits GenericIntroData
struct AnimatedIntroData {
    /* 0x00 */ GenericIntroData base;
    /* 0x18 */ DrawgroupIntroProp* drawgroupPointer;
    /* 0x1c */ int16_t analyzerSpecific;
    /* 0x1e */ uint16_t pad1e;
};
static_assert(sizeof(AnimatedIntroData) == 0x20, "AnimatedIntroData size mismatch");
static_assert(offsetof(AnimatedIntroData, drawgroupPointer) == 0x18, "AnimatedIntroData::drawgroupPointer offset mismatch");
static_assert(offsetof(AnimatedIntroData, analyzerSpecific) == 0x1c, "AnimatedIntroData::analyzerSpecific offset mismatch");

// 0x0051f860 (PDB: 0x00521390 / ?ANIMATE_SetAnimMode@@YAXPAUBaseInstance@@H@Z)
void ANIMATE_SetAnimMode(BaseInstance* instance, int mode);

// 0x0051f8b0 (PDB: 0x005213e0 / ?ANIMATE_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void ANIMATE_ProcessIntroData(Instance* instance, void* voidData);

// 0x0051f900 (PDB: 0x00521430 / ?ANIMATE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ANIMATE_Process(Instance* instance, GameTracker* gameTracker);

// 0x0051faf0 (PDB: 0x00521620 / ?ANIMATE_MessageHandler@@YAPAUMessage@@PAUInstance@@PAU1@@Z)
Message* ANIMATE_MessageHandler(Instance* instance, Message* message);

// 0x00520420 (PDB: 0x00521f50 / ?ANIMATE_Query@@YAIPAUInstance@@I@Z)
unsigned int ANIMATE_Query(Instance* instance, unsigned int query);

// 0x00520be0 (PDB: 0x00522710 / ?ANIMATE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ANIMATE_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_ANIMATED_H
