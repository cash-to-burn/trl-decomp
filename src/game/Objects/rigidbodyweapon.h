#pragma once

#ifndef GAME_OBJECTS_RIGIDBODYWEAPON_H
#define GAME_OBJECTS_RIGIDBODYWEAPON_H

#include "common.h"
#include "game/Objects/weapons.h"

struct GameTracker;
struct Instance;
struct Message;
struct RigidBodyProp;

// PDB: RBWeaponProp (size: 0x128, TI: 0x9570)
struct RBWeaponProp {
    /* 0x000 */ _WeaponProp weaponProp;
    /* 0x124 */ RigidBodyProp* rigidBodyProp;
};
static_assert(sizeof(RBWeaponProp) == 0x128, "RBWeaponProp size mismatch");
static_assert(offsetof(RBWeaponProp, rigidBodyProp) == 0x124, "RBWeaponProp::rigidBodyProp offset mismatch");

// 0x0053c1f0 (PDB: 0x0053e150 / ?RBWEAPON_GetIdleAnim@@YAHPAUInstance@@@Z)
int RBWEAPON_GetIdleAnim(Instance* instance);
// 0x0053c220 (PDB: 0x0053e180 / RBWEAPON_Default)
Message* RBWEAPON_Default(Instance* instance, Message* message);
// 0x0053c810 (PDB: 0x0053e810 / RBWEAPON_Idle)
Message* RBWEAPON_Idle(Instance* instance, Message* message);
// 0x0053cbf0 (PDB: 0x0053ebf0 / RBWEAPON_Owned)
Message* RBWEAPON_Owned(Instance* instance, Message* message);
// 0x0053cfd0 (PDB: 0x0053efd0 / ?RBWEAPON_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RBWEAPON_Init(Instance* instance, GameTracker* gameTracker);
// 0x0054cee0 (PDB: 0x0054eee0 / ?RBWEAPON_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void RBWEAPON_Process(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_RIGIDBODYWEAPON_H
