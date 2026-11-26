#pragma once

#ifndef GAME_ENVIRONMENTALAWARENESS_H
#define GAME_ENVIRONMENTALAWARENESS_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/camera/cameracollide.h"
#include "game/gameloop.h"
#include "game/instance.h"
#include "game/player/player.h"
#include <cstddef>
#include <cstdint>

// PDB: EdgeDeflectionRule (size: 0x24, TI: 0x66a8)
struct EdgeDeflectionRule {
    /* 0x00 */ float DropHeightMinimum;
    /* 0x04 */ float DropAngleMinimum;
    /* 0x08 */ float WallHeightMinimum;
    /* 0x0c */ uint16_t flags;
    /* 0x0e */ int16_t DropType;
    /* 0x10 */ int16_t RulePriority;
    /* 0x12 */ int16_t SafeDropRule;
    /* 0x14 */ int16_t UnsafeDropRule;
    /* 0x16 */ int16_t CombatDropRule;
    /* 0x18 */ int16_t NoMarkupSafeDropRule;
    /* 0x1a */ int16_t NoMarkupUnsafeDropRule;
    /* 0x1c */ int16_t NoMarkupCombatDropRule;
    /* 0x1e */ int16_t StepOffRule;
    /* 0x20 */ int16_t RunOffRule;
    /* 0x22 */ int16_t CombatStepOffRule;
};
static_assert(sizeof(EdgeDeflectionRule) == 0x24, "EdgeDeflectionRule size mismatch");
static_assert(offsetof(EdgeDeflectionRule, flags) == 0x0c, "EdgeDeflectionRule::flags offset mismatch");
static_assert(offsetof(EdgeDeflectionRule, RulePriority) == 0x10, "EdgeDeflectionRule::RulePriority offset mismatch");
static_assert(offsetof(EdgeDeflectionRule, SafeDropRule) == 0x12, "EdgeDeflectionRule::SafeDropRule offset mismatch");
static_assert(offsetof(EdgeDeflectionRule, NoMarkupSafeDropRule) == 0x18, "EdgeDeflectionRule::NoMarkupSafeDropRule offset mismatch");
static_assert(offsetof(EdgeDeflectionRule, NoMarkupCombatDropRule) == 0x1c, "EdgeDeflectionRule::NoMarkupCombatDropRule offset mismatch");

// PDB: SensoryData (size: 0x190, TI: 0x680e) — embedded at Player + 0x0f0
struct alignas(16) SensoryData {
    /* 0x000 */ int Flags;
    /* 0x004 */ uint8_t pad004[0x0c];
    /* 0x010 */ cdc::Vector3 ForwardNormal;
    /* 0x020 */ cdc::Vector3 AboveNormal;
    /* 0x030 */ cdc::Vector3 BelowNormal;
    /* 0x040 */ cdc::Vector3 BelowPoint;
    /* 0x050 */ cdc::Vector3 Delta;
    /* 0x060 */ cdc::Vector3 LedgeAttach;
    /* 0x070 */ cdc::Vector3 EdgeDeflectionLastSafePoint;
    /* 0x080 */ cdc::Vector3 EdgeDeflectionLastPush;
    /* 0x090 */ bool EdgeDeflectionCheckWalls;
    /* 0x091 */ bool EdgeDeflectionCheckEdges;
    /* 0x092 */ bool EdgeDeflectionUnsafe;
    /* 0x093 */ bool EdgeDeflectionStepOff;
    /* 0x094 */ bool EdgeDeflectionIgnore;
    /* 0x095 */ bool EdgeDeflectionNearMarkups;
    /* 0x096 */ bool EdgeDeflectionSteepApproach;
    /* 0x097 */ bool EdgeDeflectionUnbalancedFall;
    /* 0x098 */ bool EdgeDeflectionStepOffHang;
    /* 0x099 */ uint8_t pad099[3];
    /* 0x09c */ float EdgeDeflectionBackDot;
    /* 0x0a0 */ cdc::Vector3 EdgeDeflectionPoint;
    /* 0x0b0 */ cdc::Vector3 EdgeDeflectionRelocate;
    /* 0x0c0 */ float EdgeDeflectionDrop;
    /* 0x0c4 */ float EdgeDeflectionSlope;
    /* 0x0c8 */ uint8_t pad0c8[8];
    /* 0x0d0 */ cdc::Vector3 EdgeDeflectionNormal;
    /* 0x0e0 */ int EdgeDeflectionWallXMult;
    /* 0x0e4 */ int EdgeDeflectionDropXMult;
    /* 0x0e8 */ int EdgeDeflectionNoReaction;
    /* 0x0ec */ EdgeDeflectionRule* EDRule;
    /* 0x0f0 */ int offenseSphere;
    /* 0x0f4 */ int defenseSphere;
    /* 0x0f8 */ int offenseSphereSegment;
    /* 0x0fc */ Instance* HitMonster;
    /* 0x100 */ Instance* CurrentAutoFace;
    /* 0x104 */ Instance* LastAutoFace;
    /* 0x108 */ int LastAutoFaceID;
    /* 0x10c */ EngagedInstance* EngagedList;
    /* 0x110 */ unsigned int EngagedMask;
    /* 0x114 */ unsigned int BlockEngagedMask;
    /* 0x118 */ uint8_t pad118[8];
    /* 0x120 */ float AimTweakOffset[2];
    /* 0x128 */ uint8_t pad128[8];
    /* 0x130 */ cdc::Vector3 lookAtPoint;
    /* 0x140 */ float lookAtRadius;
    /* 0x144 */ float lookAtTimeOutTime;
    /* 0x148 */ float lookAtTimeOut;
    /* 0x14c */ int heldClass;
    /* 0x150 */ cdc::Matrix marker;
};
static_assert(sizeof(SensoryData) == 0x190, "SensoryData size mismatch");
static_assert(offsetof(SensoryData, EdgeDeflectionLastSafePoint) == 0x070, "SensoryData::EdgeDeflectionLastSafePoint offset mismatch");
static_assert(offsetof(SensoryData, EdgeDeflectionLastPush) == 0x080, "SensoryData::EdgeDeflectionLastPush offset mismatch");
static_assert(offsetof(SensoryData, EdgeDeflectionCheckWalls) == 0x090, "SensoryData::EdgeDeflectionCheckWalls offset mismatch");
static_assert(offsetof(SensoryData, EdgeDeflectionBackDot) == 0x09c, "SensoryData::EdgeDeflectionBackDot offset mismatch");
static_assert(offsetof(SensoryData, EdgeDeflectionPoint) == 0x0a0, "SensoryData::EdgeDeflectionPoint offset mismatch");
static_assert(offsetof(SensoryData, EdgeDeflectionNormal) == 0x0d0, "SensoryData::EdgeDeflectionNormal offset mismatch");
static_assert(offsetof(SensoryData, EdgeDeflectionNoReaction) == 0x0e8, "SensoryData::EdgeDeflectionNoReaction offset mismatch");
static_assert(offsetof(SensoryData, EDRule) == 0x0ec, "SensoryData::EDRule offset mismatch");
static_assert(offsetof(SensoryData, EngagedList) == 0x10c, "SensoryData::EngagedList offset mismatch");
static_assert(offsetof(SensoryData, marker) == 0x150, "SensoryData::marker offset mismatch");

// PDB: 0x00412a80 (?PhysicsCheckBlockers@@YAHPAUInstance@@PAUGameTracker@@HFH@Z)
int PhysicsCheckBlockers(Instance* instance, GameTracker* gameTracker, int Data, short Mode, int flags);

// 0x00427680 (PDB: 0x004283f0 / ?PhysicsDecoupleLinkedMove@@YAXPAUInstance@@@Z)
void PhysicsDecoupleLinkedMove(Instance* instance);

// 0x00427720 (PDB: 0x00428490 / ?PhysicsApplyWeightToBody@@YAXIPAUInstance@@PAUBaseInstance@@MABVVector3@cdc@@@Z)
void PhysicsApplyWeightToBody(unsigned int flags, Instance* instance, BaseInstance* target, float weight, const cdc::Vector3& pos);

// 0x00427a00 (PDB: 0x00428770 / ?PHYSICS_CheckSlopeSlide@@YAHPAUPCollideInfo@@@Z)
int PHYSICS_CheckSlopeSlide(PCollideInfo* pcollide);

// 0x00427a40 (PDB: 0x004287b0 / ?PhysicsDoLinkedMove@@YAXPAUInstance@@@Z)
void PhysicsDoLinkedMove(Instance* instance);

// 0x00427b60 (PDB: 0x004288d0 / ?PhysicsCheckSwim@@YAHPAUInstance@@HF@Z)
int PhysicsCheckSwim(Instance* instance, int Data, short Mode);

// 0x00427f70 (PDB: 0x00428d20 / ?PhysicsCheckEdgesAndWalls@@YAHPAUInstance@@HFH@Z)
int PhysicsCheckEdgesAndWalls(Instance* instance, int Data, short Mode, int flags);

// 0x0042af90 (PDB: 0x0042bd70 / ?PhysicsCheckGravity@@YAHPAUInstance@@HFMIH@Z)
int PhysicsCheckGravity(Instance* instance, int Data, short Mode, float weight, unsigned int weightFlags, int flags);

#endif // GAME_ENVIRONMENTALAWARENESS_H
