#pragma once

#ifndef GAME_OBJECTS_OBJECTS_H
#define GAME_OBJECTS_OBJECTS_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/zipline.h"
#include "game/anim/anim.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Instance;
struct Message;
struct Object;
struct evMonsterHitData;
struct evObjectThrowData;

// PDB: ERAD_Display (TI: 0x69a6)
enum ERAD_Display {
    ERAD_Display_Off = 0,
    ERAD_Display_Unscanned = 1,
    ERAD_Display_Scanned = 2,
};

// PDB: E_RAD_Icon
enum E_RAD_Icon {
    E_RAD_Icon_Movable = 0,
    E_RAD_Icon_Pickup = 1,
    E_RAD_Icon_Info = 2,
    E_RAD_Icon_Technical = 3,
    E_RAD_Icon_PhysUnstable = 4,
    E_RAD_Icon_Grapple = 5,
    E_RAD_Icon_ChemUnstable = 6,
    E_RAD_Icons = 7,
};

// Size: 0x08 (8 bytes, TI: 0x6b7e)
// Note: Retail objects place magic 0xb00b in `id` (+0x04), family in `family` (+0x02), and ability bits in `type` (+0x06).
struct ObjectData {
    /* 0x00 */ uint16_t version;
    /* 0x02 */ uint16_t family;
    /* 0x04 */ uint16_t id;
    /* 0x06 */ uint16_t type;
};
static_assert(sizeof(ObjectData) == 0x08, "ObjectData size mismatch");

// Size: 0x0c (12 bytes, TI: 0x6d56)
struct RADType {
    /* 0x00 */ unsigned int firstPlay;
    /* 0x04 */ unsigned int subsequentChoices;
    /* 0x08 */ float chanceOfSubsequentChoice;
};
static_assert(sizeof(RADType) == 0x0c, "RADType size mismatch");

// Size: 0x70 (112 bytes, TI: 0x6d6c)
struct RADInfo {
    /* 0x00 */ unsigned int uRADUnscannedColor;
    /* 0x04 */ float fRADUnscannedFadeValue;
    /* 0x08 */ unsigned int uRADScannedColor;
    /* 0x0c */ float fRADScannedFadeValue;
    /* 0x10 */ uint16_t uRADPulsePeriod[3];
    /* 0x16 */ uint16_t uRADScanPeriod;
    /* 0x18 */ int radFSFX;
    /* 0x1c */ RADType Movable;
    /* 0x28 */ RADType Pickup;
    /* 0x34 */ RADType Info;
    /* 0x40 */ RADType Technical;
    /* 0x4c */ RADType PhysUnstable;
    /* 0x58 */ RADType Grapple;
    /* 0x64 */ RADType ChemUnstable;
};
static_assert(sizeof(RADInfo) == 0x70, "RADInfo size mismatch");
static_assert(offsetof(RADInfo, uRADScanPeriod) == 0x16, "RADInfo::uRADScanPeriod offset mismatch");
static_assert(offsetof(RADInfo, ChemUnstable) == 0x64, "RADInfo::ChemUnstable offset mismatch");

// Size: 0x54 (84 bytes, TI: 0x5cab)
struct ObjectDTPData {
    // Size: 0x3c (60 bytes, TI: 0x5ca4)
    struct ObjectHeader {
        /* 0x00 */ int vvIntroDist;
        /* 0x04 */ int vvRemoveDist;
        /* 0x08 */ int introDist;
        /* 0x0c */ int removeDist;
        /* 0x10 */ float maxCheckeeDistance;
        /* 0x14 */ float lod1Dist;
        /* 0x18 */ float lod2Dist;
        /* 0x1c */ int8_t lod1model;
        /* 0x1d */ int8_t lod2model;
        /* 0x1e */ int8_t shadowmodel;
        /* 0x1f */ int8_t lightingOverride;
        /* 0x20 */ uint16_t RAD_Icon_Movable : 1;
        /* 0x20 */ uint16_t RAD_Icon_Pickup : 1;
        /* 0x20 */ uint16_t RAD_Icon_Info : 1;
        /* 0x20 */ uint16_t RAD_Icon_Technical : 1;
        /* 0x20 */ uint16_t RAD_Icon_PhysUnstable : 1;
        /* 0x20 */ uint16_t RAD_Icon_Grapple : 1;
        /* 0x20 */ uint16_t RAD_Icon_ChemUnstable : 1;
        /* 0x20 */ uint16_t RAD_Color_Override : 1;
        /* 0x20 */ uint16_t RAD_Bool_Pad : 8;
        /* 0x22 */ uint8_t uRADPulsePeriodIndex;
        /* 0x23 */ uint8_t Pad1;
        /* 0x24 */ float fRADRange;
        /* 0x28 */ unsigned int uRADUnscannedColor;
        /* 0x2c */ float fRADUnscannedFadeValue;
        /* 0x30 */ unsigned int uRADScannedColor;
        /* 0x34 */ float fRADScannedFadeValue;
        /* 0x38 */ float fGrappleReticleRadius;
    };

    /* 0x00 */ unsigned int OEDTemplateSelector;
    /* 0x04 */ void* m_pAnimBlends;
    /* 0x08 */ void* m_pAnimPatterns;
    /* 0x0c */ void* TuneDataPtr;
    /* 0x10 */ unsigned int m_numAnimBlends;
    /* 0x14 */ unsigned int m_numAnimPatterns;
    /* 0x18 */ ObjectHeader Header;
};
static_assert(sizeof(ObjectDTPData::ObjectHeader) == 0x3c, "ObjectDTPData::ObjectHeader size mismatch");
static_assert(sizeof(ObjectDTPData) == 0x54, "ObjectDTPData size mismatch");
static_assert(offsetof(ObjectDTPData, Header) == 0x18, "ObjectDTPData::Header offset mismatch");
static_assert(offsetof(ObjectDTPData::ObjectHeader, fRADRange) == 0x24, "ObjectHeader::fRADRange offset mismatch");

// 0x00531750 (PDB: 0x00533430 / ?OBJ_Post@@YAXPAUInstance@@II@Z)
void OBJ_Post(Instance* instance, unsigned int message, unsigned int data);

// 0x00531780 (PDB: 0x00533460 / OBJ_Idle)
Message* OBJ_Idle(Instance* instance, Message* message);

// 0x005317b0 (PDB: 0x00533490 / ?OBJ_CheckObject@@YAHPAUInstance@@@Z)
int OBJ_CheckObject(Instance* instance);

// 0x005317d0 (PDB: 0x005334b0 / ?OBJ_CheckFamily@@YAHPAUInstance@@G@Z)
int OBJ_CheckFamily(Instance* instance, uint16_t family);

// 0x00531800 (PDB: 0x005334e0 / ?OBJ_CheckObjectFamily@@YAHPAUObject@@G@Z)
int OBJ_CheckObjectFamily(Object* object, uint16_t family);

// 0x00531830 (PDB: 0x00533510 / ?OBJ_CheckAbility@@YAHPAUInstance@@G@Z)
int OBJ_CheckAbility(Instance* instance, uint16_t ability);

// 0x00531850 (PDB: 0x00533530 / ?OBJ_AnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
int OBJ_AnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData);

// 0x00531920 (PDB: 0x00533600 / ?OBJ_SwitchState@@YAXPAUInstance@@P6APAUMessage@@0PAU2@@ZI@Z)
void OBJ_SwitchState(Instance* instance, ObjStateHandler messageHandler, unsigned int param);

// 0x00531980 (PDB: 0x00533660 / ?OBJ_CollideOnlyWithSpheresAndBoxes@@YAXPAUInstance@@@Z)
void OBJ_CollideOnlyWithSpheresAndBoxes(Instance* instance);

// 0x005319c0 (PDB: 0x005336a0 / ?OBJ_CollideWithAll@@YAXPAUInstance@@@Z)
void OBJ_CollideWithAll(Instance* instance);

// 0x00531a00 (PDB: 0x005336e0 / ?OBJ_TurnOffCollision@@YAXPAUInstance@@H@Z)
void OBJ_TurnOffCollision(Instance* instance, int mask);

// 0x00531a90 (PDB: 0x00533770 / ?OBJ_TurnOnCollision@@YAXPAUInstance@@H@Z)
void OBJ_TurnOnCollision(Instance* instance, int mask);

// 0x00531b10 (PDB: 0x005337f0 / ?OBJ_PlayAnimOnce@@YAXPAUInstance@@E@Z)
void OBJ_PlayAnimOnce(Instance* instance, uint8_t anim);

// 0x00531b60 (PDB: 0x00533840 / ?OBJ_PlayAnimLoop@@YAXPAUInstance@@E@Z)
void OBJ_PlayAnimLoop(Instance* instance, uint8_t anim);

// 0x00531ba0 (PDB: 0x00533880 / ?OBJ_EnableOffensiveCollision@@YAXPAUInstance@@_N1@Z)
void OBJ_EnableOffensiveCollision(Instance* instance, bool enable, bool bForce);

// 0x00531c10 (PDB: 0x005338f0 / ?OBJ_EnableDefensiveCollision@@YAXPAUInstance@@_N1@Z)
void OBJ_EnableDefensiveCollision(Instance* instance, bool enable, bool bForce);

// 0x00531c90 (PDB: 0x00533970 / ?OBJ_InitRADTimers@@YAXXZ)
void OBJ_InitRADTimers();

// 0x00531cc0 (PDB: 0x005339a0 / ?OBJ_ProcessRADTimers@@YAXXZ)
void OBJ_ProcessRADTimers();

// 0x00531dd0 (PDB: 0x00533aa0 / ?OBJ_SetRADDisplayMode@@YAXPAUInstance@@W4ERAD_Display@@@Z)
void OBJ_SetRADDisplayMode(Instance* instance, ERAD_Display mode);

// 0x00531eb0 (PDB: 0x00533b80 / ?OBJ_SetRADScanTarget@@YAXPAUInstance@@_N@Z)
void OBJ_SetRADScanTarget(Instance* instance, bool enabled);

// 0x004702f0 in retail ICF (PDB: OBJ_ReportInvalidObject)
void OBJ_ReportInvalidObject(Instance* instance);

// 0x00531f60 (PDB: 0x00533c30 / ?SetWasHitData@@YAXPBUevMonsterHitData@@AAU_WasHitData@@@Z)
void SetWasHitData(const evMonsterHitData* hitData, _WasHitData& wasHitData);

// 0x00531f80 (PDB: 0x00533c50 / ?SetWasHitData@@YAXPBUMessage@@AAU_WasHitData@@@Z)
void SetWasHitData(const Message* message, _WasHitData& wasHitData);

// 0x00531fb0 (PDB: 0x00533c80 / ?QueryWasHit@@YA_NABU_WasHitData@@@Z)
bool QueryWasHit(const _WasHitData& hitData);

// 0x00531fd0 (PDB: 0x00533ca0 / ?QueryLastDamageType@@YAHABU_WasHitData@@@Z)
int QueryLastDamageType(const _WasHitData& hitData);

// 0x00531fe0 (PDB: 0x00533cb0 / ?QueryLastHitAtom@@YAFABU_WasHitData@@@Z)
short QueryLastHitAtom(const _WasHitData& hitData);

// 0x00531ff0 (PDB: 0x00533cc0 / ?QueryLastHitHPrim@@YAFABU_WasHitData@@@Z)
short QueryLastHitHPrim(const _WasHitData& hitData);

// 0x00532000 (PDB: 0x00533cd0 / ?ObjectCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ObjectCollide(Instance* instance, GameTracker* gameTracker);

// 0x00532040 (PDB: 0x00533d10 / ?ObjectAdditionalCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ObjectAdditionalCollide(Instance* instance, GameTracker* gameTracker);

// 0x005322e0 (PDB: 0x00533fb0 / OBJ_CheckRotation)
int OBJ_CheckRotation(Instance* instance, const cdc::Quat& rot, const cdc::Vector3& upVec, float step);

// 0x005323a0 (PDB: 0x00534070 / ?OBJ_InitRADData@@YAXPAUInstance@@@Z)
void OBJ_InitRADData(Instance* instance);

// 0x00532410 (PDB: 0x005340e0 / ?OBJ_DisplayRADData@@YAXPAUInstance@@@Z)
void OBJ_DisplayRADData(Instance* instance);

// 0x00532a40 (PDB: 0x005346f0 / ?ObjectProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ObjectProcess(Instance* instance, GameTracker* gameTracker);

// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
unsigned int ObjectQuery(Instance* instance, unsigned int query);

// 0x00533020 (PDB: 0x00534cd0 / ?OBJ_SetTrackingThrowDirection@@YAXPAUInstance@@0M@Z)
void OBJ_SetTrackingThrowDirection(Instance* instance, Instance* target, float rate);

// 0x00533080 (PDB: 0x00534d30 / ?OBJ_SetThrowDirection@@YAXPAUInstance@@PBUevObjectThrowData@@PAPAU1@@Z)
void OBJ_SetThrowDirection(Instance* instance, const evObjectThrowData* throwData, Instance** outTarget);

// 0x00533170 (PDB: 0x00534e20 / ?OBJ_Realign@@YAMPAUInstance@@@Z)
float OBJ_Realign(Instance* instance);

// 0x005333a0 (PDB: 0x00535050 / ?ObjectInit@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ObjectInit(Instance* instance, GameTracker* gameTracker);

// 0x00533cf0 (PDB: 0x005359a0 / ?OBJ_Throw@@YAXPAUInstance@@PAUevObjectThrowData@@@Z)
void OBJ_Throw(Instance* instance, evObjectThrowData* throwData);

#endif // GAME_OBJECTS_OBJECTS_H
