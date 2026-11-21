#pragma once

#ifndef GAME_OBJECTS_PROJECTILES_H
#define GAME_OBJECTS_PROJECTILES_H

#include "common.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/zipline.h"

struct GameTracker;
struct Instance;
struct LightInstance;
struct LightTable;
struct Message;

// PDB: _ObjWeaponAttributes (size: 0xa8, TI: 0x889e)
struct _ObjWeaponAttributes {
    /* 0x000 */ float fDamage;
    /* 0x004 */ unsigned int eDamageType;
    /* 0x008 */ float fFarDamageDist;
    /* 0x00c */ float fFarDamage;
    /* 0x010 */ unsigned int eFarDamageType;
    /* 0x014 */ int8_t iHeavyWeaponID;
    /* 0x015 */ int8_t bulletsPerShot;
    /* 0x016 */ int8_t leftHandSphere;
    /* 0x017 */ int8_t rightHandSphere;
    /* 0x018 */ int8_t iAmmoType;
    /* 0x019 */ uint8_t uClipSize;
    /* 0x01a */ uint16_t uPickupAmmo;
    /* 0x01c */ float fJitterArc;
    /* 0x020 */ float fMaxJitterArc;
    /* 0x024 */ float fLongRangeDist;
    /* 0x028 */ float fLongRangeJitterArc;
    /* 0x02c */ float fPreAttackTime;
    /* 0x030 */ float fAttackTime;
    /* 0x034 */ float fPostAttackTime;
    /* 0x038 */ float fRecoverTime;
    /* 0x03c */ float fIncDamage;
    /* 0x040 */ unsigned int eIncDamageType;
    /* 0x044 */ float fIncJitterArc;
    /* 0x048 */ float fIncLongRangeDist;
    /* 0x04c */ float fIncLongRangeJitterArc;
    /* 0x050 */ float fIncPreAttackTime;
    /* 0x054 */ float fIncAttackTime;
    /* 0x058 */ float fIncPostAttackTime;
    /* 0x05c */ float fIncRecoverTime;
    /* 0x060 */ int8_t iPlayerIncRightUseAnim;
    /* 0x061 */ int8_t iPlayerIncLeftUseAnim;
    /* 0x062 */ int8_t iUserAttack2Anim;
    /* 0x063 */ int8_t iUserAttack3Anim;
    /* 0x064 */ float fBestShotDamage;
    /* 0x068 */ unsigned int eBestShotDamageType;
    /* 0x06c */ float fJitterAttackIncrease;
    /* 0x070 */ float fJitterRateHitIncrease;
    /* 0x074 */ float fHeadshotDamageBonus;
    /* 0x078 */ float fMissMinAngle;
    /* 0x07c */ float fMissMaxAngle;
    /* 0x080 */ float fAADamage;
    /* 0x084 */ unsigned int eAADamageType;
    /* 0x088 */ float fAAJitterArc;
    /* 0x08c */ float fAATimeFactor;
    /* 0x090 */ float fAccAimJitterArc;
    /* 0x094 */ float fAccAimLongRangeJitterArc;
    /* 0x098 */ float fFreeFireJitterArc;
    /* 0x09c */ float fAutoFireTime;
    /* 0x0a0 */ unsigned int flags;
    /* 0x0a4 */ LightTable* light;
};
static_assert(sizeof(_ObjWeaponAttributes) == 0xa8, "_ObjWeaponAttributes size mismatch");
static_assert(offsetof(_ObjWeaponAttributes, light) == 0x0a4, "_ObjWeaponAttributes::light offset mismatch");

// PDB: __Projectile (size: 0x2c, TI: 0x9624)
struct __Projectile {
    /* 0x00 */ int8_t model;
    /* 0x01 */ int8_t startAnim;
    /* 0x02 */ int8_t loopAnim;
    /* 0x03 */ int8_t endAnim;
    /* 0x04 */ int flags;
    /* 0x08 */ float damage;
    /* 0x0c */ float speed;
    /* 0x10 */ int16_t throwangle;
    /* 0x12 */ int16_t throwenergy;
    /* 0x14 */ int16_t searchangle;
    /* 0x16 */ int16_t searchenergy;
    /* 0x18 */ int16_t searchthrowenergy;
    /* 0x1a */ int16_t searchelevation;
    /* 0x1c */ int16_t searchtop;
    /* 0x1e */ int16_t searchbottom;
    /* 0x20 */ int16_t searchwidth;
    /* 0x22 */ int16_t knockbackDist;
    /* 0x24 */ uint8_t knockbackFrames;
    /* 0x25 */ int8_t attackType;
    /* 0x26 */ int8_t throwType;
    /* 0x27 */ uint8_t hitFXID;
    /* 0x28 */ void* weapon; // _ObjWeaponAttributes* (light ptr at +0xa4)
};
static_assert(sizeof(__Projectile) == 0x2c, "__Projectile size mismatch");
static_assert(offsetof(__Projectile, throwenergy) == 0x12, "__Projectile::throwenergy offset mismatch");
static_assert(offsetof(__Projectile, hitFXID) == 0x27, "__Projectile::hitFXID offset mismatch");
static_assert(offsetof(__Projectile, weapon) == 0x28, "__Projectile::weapon offset mismatch");

// PDB: __ProjectileProp (size: 0x10, TI: 0x9612)
struct __ProjectileProp {
    /* 0x00 */ ObjProp prop;
    /* 0x08 */ int totalProjectiles;
    /* 0x0c */ __Projectile* data;
};
static_assert(sizeof(__ProjectileProp) == 0x10, "__ProjectileProp size mismatch");

// PDB: _ThrowData (size: 0x30, TI: 0x94c6)
struct _ThrowData {
    /* 0x00 */ Instance* force;
    /* 0x04 */ float physObTimer;
    /* 0x08 */ float trackingTimer;
    /* 0x0c */ float initialXRot;
    /* 0x10 */ float vel;
    /* 0x14 */ float xRotVel;
    /* 0x18 */ float yRotVel;
    /* 0x1c */ float zRotVel;
    /* 0x20 */ unsigned int throwFlags;
    /* 0x24 */ Instance* throwingInstance;
    /* 0x28 */ float damageMult;
    /* 0x2c */ int flyAnimIdx;
};
static_assert(sizeof(_ThrowData) == 0x30, "_ThrowData size mismatch");

// PDB: _GravitateData (size: 0x40, TI: 0x892e)
struct alignas(16) _GravitateData {
    /* 0x00 */ float steps;
    /* 0x04 */ float step;
    /* 0x08 */ Instance* force;
    /* 0x0c */ int linkNode;
    /* 0x10 */ cdc::Euler initRot;
    /* 0x20 */ cdc::Vector3 initPos;
    /* 0x30 */ int16_t linkAnim;
    /* 0x32 */ int16_t linkAnimMode;
    /* 0x34 */ uint8_t pad34[12];
};
static_assert(sizeof(_GravitateData) == 0x40, "_GravitateData size mismatch");
static_assert(offsetof(_GravitateData, initRot) == 0x10, "_GravitateData::initRot offset mismatch");
static_assert(offsetof(_GravitateData, linkAnim) == 0x30, "_GravitateData::linkAnim offset mismatch");

// PDB: _ProjectileData (size: 0xe0, TI: 0x9618)
struct alignas(16) _ProjectileData {
    /* 0x00 */ ObjState state;
    /* 0x54 */ int type;
    /* 0x58 */ float timer;
    /* 0x5c */ _ThrowData throwData;
    /* 0x8c */ uint32_t pad8c;
    /* 0x90 */ _GravitateData gravData;
    /* 0xd0 */ LightInstance* lightInst;
    /* 0xd4 */ int elementtype;
    /* 0xd8 */ uint8_t padD8[8];
};
static_assert(sizeof(_ProjectileData) == 0xe0, "_ProjectileData size mismatch");
static_assert(offsetof(_ProjectileData, throwData) == 0x5c, "_ProjectileData::throwData offset mismatch");
static_assert(offsetof(_ProjectileData, gravData) == 0x90, "_ProjectileData::gravData offset mismatch");
static_assert(offsetof(_ProjectileData, elementtype) == 0xd4, "_ProjectileData::elementtype offset mismatch");

// PDB: evObjectThrowData (size: 0x80, TI: 0x961e)
struct alignas(16) evObjectThrowData {
    struct alignas(16) Data {
        /* 0x00 */ Instance* target;
        /* 0x04 */ uint32_t pad04[3];
        /* 0x10 */ cdc::Vector3 position;
        /* 0x20 */ cdc::Euler direction;
        /* 0x30 */ cdc::Vector3 throwVector;
    };

    /* 0x00 */ Data data;
    /* 0x40 */ cdc::Euler angularVel;
    /* 0x50 */ uint8_t type;
    /* 0x51 */ uint8_t pad51;
    /* 0x52 */ uint8_t spinType;
    /* 0x53 */ uint8_t pad53;
    /* 0x54 */ float speed;
    /* 0x58 */ float gravity;
    /* 0x5c */ float initialXRot;
    /* 0x60 */ int altLand;
    /* 0x64 */ float damageMult;
    /* 0x68 */ float zVel;
    /* 0x6c */ int trackingTime;
    /* 0x70 */ int flyAnimIdx;
    /* 0x74 */ uint8_t pad74[12];
};
static_assert(sizeof(evObjectThrowData) == 0x80, "evObjectThrowData size mismatch");
static_assert(offsetof(evObjectThrowData, speed) == 0x54, "evObjectThrowData::speed offset mismatch");
static_assert(offsetof(evObjectThrowData, flyAnimIdx) == 0x70, "evObjectThrowData::flyAnimIdx offset mismatch");

// 0x00533f10 (PDB: 0x00535bc0 / ?PROJECTILE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PROJECTILE_Process(Instance* instance, GameTracker* gameTracker);
// 0x00533f70 (PDB: 0x00535c20 / ?PROJECTILE_Query@@YAIPAUInstance@@I@Z)
unsigned int PROJECTILE_Query(Instance* instance, unsigned int query);
// 0x00534070 (PDB: 0x00535d20 / PROJECTILE_Fly)
Message* PROJECTILE_Fly(Instance* instance, Message* message);
// 0x005341d0 (PDB: 0x00535e80 / PROJECTILE_GetObliqueDirection)
int PROJECTILE_GetObliqueDirection(Instance* instance, cdc::Vector3* outDir);
// 0x00534300 (PDB: 0x00535fb0 / PROJECTILE_Idle)
Message* PROJECTILE_Idle(Instance* instance, Message* message);
// 0x00534390 (PDB: 0x00536040 / ?PROJECTILE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PROJECTILE_Init(Instance* instance, GameTracker* gameTracker);
// 0x005344a0 (PDB: 0x00536150 / ?PROJECTILE_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void PROJECTILE_Collide(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_PROJECTILES_H
