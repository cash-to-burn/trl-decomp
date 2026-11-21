#pragma once

#ifndef GAME_OBJECTS_WEAPONS_H
#define GAME_OBJECTS_WEAPONS_H

#include "common.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/projectiles.h"
#include "game/Objects/zipline.h"

struct Cloth;
struct GameTracker;
struct Instance;
struct Message;

// PDB: EInvItem (TI: 0x62f8)
enum EInvItem {
    EInvItem_None = -1,
    EInvItem_Handguns = 0,
    EInvItem_HeavyWeapon = 1,
    EInvItem_Grapple = 2,
    EInvItem_Grenades = 3,
    EInvItem_Molitovs = 4,
    EInvItem_StickyBombs = 5,
    EInvItem_HealthPacks = 6,
    EInvItem_AutoLight = 7,
    EInvItem_ManualLight = 8,
    EInvItem_Binoculars = 9,
    EInvItem_ElectronicTool = 10,
    EInvItems = 11,
};

// PDB: WeaponFlag (TI: 0x6d2e)
enum WeaponFlag {
    WEAPON_FLAG_UNLIMITED_AMMO = 0,
};

// PDB: _RealignData (size: 0x50, TI: 0x888f)
struct alignas(16) _RealignData {
    /* 0x00 */ int upAxis;
    /* 0x04 */ int flatAxis;
    /* 0x08 */ int topNode;
    /* 0x0c */ float steps;
    /* 0x10 */ float step;
    /* 0x14 */ float length;
    /* 0x18 */ uint32_t pad18[2];
    /* 0x20 */ cdc::Quat startQuat;
    /* 0x30 */ cdc::Quat destQuat;
    /* 0x40 */ cdc::Vector3 norm;
};
static_assert(sizeof(_RealignData) == 0x50, "_RealignData size mismatch");
static_assert(offsetof(_RealignData, startQuat) == 0x20, "_RealignData::startQuat offset mismatch");
static_assert(offsetof(_RealignData, norm) == 0x40, "_RealignData::norm offset mismatch");

// PDB: _InvItemProp (size: 0x70, TI: 0x8901)
struct _InvItemProp {
    /* 0x00 */ int8_t iIdleAnim;
    /* 0x01 */ int8_t iReadyAnim;
    /* 0x02 */ int8_t iLandAnim;
    /* 0x03 */ int8_t iUseAnim;
    /* 0x04 */ int8_t iOnIdleAnim;
    /* 0x05 */ int8_t iTurnOffAnim;
    /* 0x06 */ int8_t iReloadAnim;
    /* 0x07 */ int8_t iDestructAnim;
    /* 0x08 */ int8_t iPlayerEquipAnim;
    /* 0x09 */ int8_t iPlayerIdleAnim;
    /* 0x0a */ int8_t iPlayerUnequipAnim;
    /* 0x0b */ int8_t iPlayerRightUseAnim;
    /* 0x0c */ int8_t iPlayerLeftUseAnim;
    /* 0x0d */ int8_t iPlayerReloadAnim;
    /* 0x0e */ int8_t iPlayer1HIdleAnim;
    /* 0x0f */ int8_t iPlayer1HUseAnim;
    /* 0x10 */ int8_t iReadyAttachR;
    /* 0x11 */ int8_t iAwayAttachR;
    /* 0x12 */ int8_t iReadyAttachL;
    /* 0x13 */ int8_t iAwayAttachL;
    /* 0x14 */ int16_t uFireType;
    /* 0x16 */ uint16_t uPad2;
    /* 0x18 */ uint16_t uProjectileID;
    /* 0x1a */ uint16_t uProjectileSpeed;
    /* 0x1c */ float fProjectileGravity;
    /* 0x20 */ float fProjectileDistance;
    /* 0x24 */ float fProjectileDelay;
    /* 0x28 */ float fMaxAimLeftAngle;
    /* 0x2c */ float fMaxAimRightAngle;
    /* 0x30 */ float fMaxAimVertAngle;
    /* 0x34 */ float fLength;
    /* 0x38 */ int8_t fRealignUp;
    /* 0x39 */ int8_t fRealignFlat;
    /* 0x3a */ uint16_t uZoom;
    /* 0x3c */ float fZoomPanRate;
    /* 0x40 */ float fFadeTime;
    /* 0x44 */ int8_t iDropSound;
    /* 0x45 */ int8_t iInvSlot;
    /* 0x46 */ uint16_t uSplashRadius;
    /* 0x48 */ uint16_t uThrowEnergy;
    /* 0x4a */ uint8_t uThrowAngle;
    /* 0x4b */ uint8_t pad4b;
    /* 0x4c */ int8_t uProjectileAttach;
    /* 0x4d */ uint8_t pad4d[3];
    /* 0x50 */ float fProjectileTrackingAccel;
    /* 0x54 */ int8_t iUseAnim2;
    /* 0x55 */ int8_t uProjectileAttach2;
    /* 0x56 */ uint16_t uProjectileID2;
    /* 0x58 */ uint16_t uProjectileSpeed2;
    /* 0x5a */ uint16_t uSplashRadius2;
    /* 0x5c */ uint16_t uThrowEnergy2;
    /* 0x5e */ uint8_t uThrowAngle2;
    /* 0x5f */ uint8_t pad5f;
    /* 0x60 */ float fProjectileGravity2;
    /* 0x64 */ float fProjectileDistance2;
    /* 0x68 */ float fProjectileDelay2;
    /* 0x6c */ float fProjectileTrackingAccel2;
};
static_assert(sizeof(_InvItemProp) == 0x70, "_InvItemProp size mismatch");
static_assert(offsetof(_InvItemProp, uFireType) == 0x14, "_InvItemProp::uFireType offset mismatch");
static_assert(offsetof(_InvItemProp, fProjectileTrackingAccel) == 0x50, "_InvItemProp::fProjectileTrackingAccel offset mismatch");
static_assert(offsetof(_InvItemProp, fProjectileTrackingAccel2) == 0x6c, "_InvItemProp::fProjectileTrackingAccel2 offset mismatch");

// PDB: _WeaponProp (size: 0x124, TI: 0x8912)
struct _WeaponProp {
    /* 0x000 */ ObjProp prop;
    /* 0x008 */ uint8_t analyzerBrief;
    /* 0x009 */ uint8_t pad09[3];
    /* 0x00c */ _InvItemProp invProp;
    /* 0x07c */ _ObjWeaponAttributes attr;
};
static_assert(sizeof(_WeaponProp) == 0x124, "_WeaponProp size mismatch");
static_assert(offsetof(_WeaponProp, invProp) == 0x00c, "_WeaponProp::invProp offset mismatch");
static_assert(offsetof(_WeaponProp, attr) == 0x07c, "_WeaponProp::attr offset mismatch");

// PDB: _WeaponData (size: 0x140, TI: 0x88dc)
struct alignas(16) _WeaponData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ uint32_t pad54[3];
    /* 0x060 */ _GravitateData gravData;
    /* 0x0a0 */ _RealignData realignData;
    /* 0x0f0 */ Cloth* clothList;
    /* 0x0f4 */ int bulletStrikeHmarkerID;
    /* 0x0f8 */ int laserSightHmarkerID;
    /* 0x0fc */ bool bInPickupState;
    /* 0x0fd */ uint8_t padFd[3];
    /* 0x100 */ Instance* mpOwner;
    /* 0x104 */ Instance* mpProjectile;
    /* 0x108 */ uint8_t uAmmoClip;
    /* 0x109 */ uint8_t pad109[3];
    /* 0x10c */ float fProjectileDelay;
    /* 0x110 */ float fDamage;
    /* 0x114 */ int iDamageType;
    /* 0x118 */ uint32_t pad118[2];
    /* 0x120 */ cdc::Vector3 vTargetPos;
    /* 0x130 */ int8_t iCurrentAnim;
    /* 0x131 */ bool useReadyAnimForIdle;
    /* 0x132 */ bool bContactDamage;
    /* 0x133 */ bool bAltProjectile;
    /* 0x134 */ uint8_t pad134[12];
};
static_assert(sizeof(_WeaponData) == 0x140, "_WeaponData size mismatch");
static_assert(offsetof(_WeaponData, gravData) == 0x060, "_WeaponData::gravData offset mismatch");
static_assert(offsetof(_WeaponData, realignData) == 0x0a0, "_WeaponData::realignData offset mismatch");
static_assert(offsetof(_WeaponData, bInPickupState) == 0x0fc, "_WeaponData::bInPickupState offset mismatch");
static_assert(offsetof(_WeaponData, mpOwner) == 0x100, "_WeaponData::mpOwner offset mismatch");
static_assert(offsetof(_WeaponData, uAmmoClip) == 0x108, "_WeaponData::uAmmoClip offset mismatch");
static_assert(offsetof(_WeaponData, vTargetPos) == 0x120, "_WeaponData::vTargetPos offset mismatch");
static_assert(offsetof(_WeaponData, bAltProjectile) == 0x133, "_WeaponData::bAltProjectile offset mismatch");

// PDB: SingleFireDataBlock (size: 0x40, TI: 0x7d1a)
struct alignas(16) SingleFireDataBlock {
    /* 0x00 */ bool hasTargetPos;
    /* 0x01 */ bool bHeadshot;
    /* 0x02 */ bool bAltProjectile;
    /* 0x03 */ uint8_t pad03[13];
    /* 0x10 */ cdc::Vector3 vTargetPos;
    /* 0x20 */ float fJitterAngle;
    /* 0x24 */ float fThrowVelocity;
    /* 0x28 */ float fDamage;
    /* 0x2c */ int iDamageType;
    /* 0x30 */ float lifetime;
    /* 0x34 */ Instance* targetInst;
    /* 0x38 */ uint8_t iLeadTargetID;
    /* 0x39 */ uint8_t pad39;
    /* 0x3a */ uint8_t launchHeight;
    /* 0x3b */ uint8_t pad3b;
    /* 0x3c */ uint8_t maxZVel;
    /* 0x3d */ uint8_t pad3d[3];
};
static_assert(sizeof(SingleFireDataBlock) == 0x40, "SingleFireDataBlock size mismatch");
static_assert(offsetof(SingleFireDataBlock, vTargetPos) == 0x10, "SingleFireDataBlock::vTargetPos offset mismatch");
static_assert(offsetof(SingleFireDataBlock, targetInst) == 0x34, "SingleFireDataBlock::targetInst offset mismatch");

// PDB: STraceFireData (size: 0x70, TI: 0x94d0)
struct alignas(16) STraceFireData {
    /* 0x00 */ cdc::Vector3 vTargetPos;
    /* 0x10 */ cdc::Vector3 vBulletHit;
    /* 0x20 */ cdc::Vector3 vLineOfSight;
    /* 0x30 */ cdc::Vector3 attackPos;
    /* 0x40 */ cdc::Vector3 vMissPos;
    /* 0x50 */ cdc::Vector3 normal;
    /* 0x60 */ Instance* m_hitInstance;
    /* 0x64 */ int8_t iHPrimID;
    /* 0x65 */ int8_t iHitMaterialType;
    /* 0x66 */ uint8_t pad66[10];
};
static_assert(sizeof(STraceFireData) == 0x70, "STraceFireData size mismatch");
static_assert(offsetof(STraceFireData, m_hitInstance) == 0x60, "STraceFireData::m_hitInstance offset mismatch");
static_assert(offsetof(STraceFireData, iHitMaterialType) == 0x65, "STraceFireData::iHitMaterialType offset mismatch");

// PDB: evMonsterFireProjectileData (size: 0x28, TI: 0xbc4b)
struct evMonsterFireProjectileData {
    /* 0x00 */ uint16_t objectId;
    /* 0x02 */ int8_t objectModel;
    /* 0x03 */ int8_t objectSegment;
    /* 0x04 */ Instance* target;
    /* 0x08 */ float damage;
    /* 0x0c */ float velocity;
    /* 0x10 */ float gravity;
    /* 0x14 */ float elevation;
    /* 0x18 */ float trackAccl;
    /* 0x1c */ uint8_t trackTime;
    /* 0x1d */ uint8_t pad1d;
    /* 0x1e */ uint8_t noTrackTime;
    /* 0x1f */ uint8_t pad1f;
    /* 0x20 */ uint8_t throwType;
    /* 0x21 */ uint8_t pad21;
    /* 0x22 */ uint8_t throwAngle;
    /* 0x23 */ uint8_t pad23;
    /* 0x24 */ uint8_t throwEnergy;
    /* 0x25 */ uint8_t pad25[3];
};
static_assert(sizeof(evMonsterFireProjectileData) == 0x28, "evMonsterFireProjectileData size mismatch");
static_assert(offsetof(evMonsterFireProjectileData, target) == 0x04, "evMonsterFireProjectileData::target offset mismatch");
static_assert(offsetof(evMonsterFireProjectileData, throwEnergy) == 0x24, "evMonsterFireProjectileData::throwEnergy offset mismatch");

// Internal shared helpers used by both weapons.cpp and rigidbodyweapon.cpp
void WEAPON_PlayAnimIfNeeded(Instance* instance, _WeaponData* data, int anim);
Message* WEAPON_HandleCommonDefaultMessage(Instance* instance, Message* message, bool* outHandled);
void WEAPON_InitCommonData(Instance* instance, _WeaponData* data, const _WeaponProp* prop, int idleAnim, bool insertLaserSightMarker);

// 0x0054c2e0 (PDB: 0x0054e2e0 / ?WEAPON_Collide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WEAPON_Collide(Instance* instance, GameTracker* gameTracker);
// 0x0054c3e0 (PDB: 0x0054e3e0 / WEAPON_PreLaunchProjectile)
void WEAPON_PreLaunchProjectile(Instance* instance, bool bAltProjectile);
// 0x0054c4f0 (PDB: 0x0054e4f0 / ?WEAPON_Reload@@YAXPAUInstance@@PAG@Z)
void WEAPON_Reload(Instance* pInstance, uint16_t* puAmmoPool);
// 0x0054c550 (PDB: 0x0054e550 / ?WEAPON_RequestReload@@YAXPAUInstance@@@Z)
void WEAPON_RequestReload(Instance* pInstance);
// 0x0054c5c0 (PDB: 0x0054e5c0 / ?WEAPON_GetTotalAmmo@@YAHPAUInstance@@PAG@Z)
int WEAPON_GetTotalAmmo(Instance* pWeaponInst, uint16_t* puAmmoPool);
// 0x0054c600 (PDB: 0x0054e600 / ?WEAPON_SetContactCollision@@YAXPAUInstance@@_N@Z)
void WEAPON_SetContactCollision(Instance* pInstance, bool bOn);
// 0x0054c670 (PDB: 0x0054e670 / ?WEAPON_Query@@YAIPAUInstance@@I@Z)
unsigned int WEAPON_Query(Instance* instance, unsigned int query);
// 0x0054c910 (PDB: 0x0054e910 / WEAPON_AddJitter)
void WEAPON_AddJitter(Instance* pInstance, cdc::Vector3* vOrigin, cdc::Vector3* vDir, float fJitterArc);
// 0x0054cb70 (PDB: 0x0054eb70 / WEAPON_FireProjectile)
void WEAPON_FireProjectile(
    Instance* pInstance,
    const cdc::Vector3* vTargetPos,
    Instance* pTargetInst,
    float fDamage,
    int iDamageType,
    float fInitVel,
    uint8_t launchHeight,
    uint8_t maxZVel,
    bool bAltProjectile);
// 0x0054cd00 (PDB: 0x0054ed00 / ?WEAPON_LaunchProjectile@@YAXPAUInstance@@@Z)
void WEAPON_LaunchProjectile(Instance* pInstance);
// 0x0054cee0 (PDB: 0x0054eee0 / ?WEAPON_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WEAPON_Process(Instance* instance, GameTracker* gameTracker);
// 0x0054cfa0 (PDB: 0x0054efa0 / WEAPON_TraceFire)
void WEAPON_TraceFire(
    Instance* pInstance,
    STraceFireData* pTraceData,
    cdc::Vector3* pvDir,
    bool bAltProjectile);
// 0x0054d390 (PDB: 0x0054f390 / ?WEAPON_FireSingle@@YAXPAUInstance@@PAUSingleFireDataBlock@@@Z)
void WEAPON_FireSingle(Instance* pInstance, SingleFireDataBlock* pSingleFireInputs);
// 0x0054da80 (PDB: 0x0054fa80 / WEAPON_Default)
Message* WEAPON_Default(Instance* instance, Message* message);
// 0x0054ddf0 (PDB: 0x0054fdf0 / WEAPON_Fall)
Message* WEAPON_Fall(Instance* instance, Message* message);
// 0x0054e1b0 (PDB: 0x005501b0 / WEAPON_Idle)
Message* WEAPON_Idle(Instance* instance, Message* message);
// 0x0054e440 (PDB: 0x00550440 / WEAPON_Owned)
Message* WEAPON_Owned(Instance* instance, Message* message);
// 0x0054e7e0 (PDB: 0x005507e0 / ?WEAPON_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WEAPON_Init(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_WEAPONS_H
