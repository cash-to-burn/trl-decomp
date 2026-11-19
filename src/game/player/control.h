#pragma once

#ifndef GAME_PLAYER_CONTROL_H
#define GAME_PLAYER_CONTROL_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/instance.h"
#include "game/player/player.h"
#include <cstddef>
#include <cstdint>

// PDB: Force (size: 0x20 bytes, TI: 0x883f)
struct alignas(16) Force {
    /* 0x00 */ cdc::Vector3 LinearForce;
    /* 0x10 */ int Type;
    /* 0x14 */ float Friction;
    /* 0x18 */ uint8_t pad18[8];
};

static_assert(sizeof(Force) == 0x20, "Force size mismatch");
static_assert(offsetof(Force, Type) == 0x10, "Force::Type offset mismatch");
static_assert(offsetof(Force, Friction) == 0x14, "Force::Friction offset mismatch");

// Subsystem globals (Original: f:\tr7\game\player\control.c)
extern Force ExternalForces[4]; // 0x01118720 (PDB: ?ExternalForces@@3PAUForce@@A)

// Control functions (Original: f:\tr7\game\player\control.c)
// 0x005b2db0 (PDB: 0x005b56b0)
void SetFallMaxZSpeed(Instance* instance, float maxZSpeed);

// 0x005b2dc0 (PDB: 0x005b56c0)
void SetFallMaxSideSpeed(Instance* instance, float maxSideSpeed);

// 0x005b2dd0 (PDB: 0x005b56d0)
void SetImpulsePhysics(Instance* instance, Player* player);

// 0x005b2e80 (PDB: 0x005b5780)
void InitExternalForces(Force* Forces, int MaxForces);

// 0x005b2ec0 (PDB: 0x005b57c0)
void SetExternalForce(Force* In, float x, float y, float z, short Space, float Friction);

// 0x005b2ef0 (PDB: 0x005b57f0)
void SetPhysics(Instance* instance, float gravity, float x, float y, float z);

// 0x005b2f50 (PDB: 0x005b5850)
void ResetExternalForces(Instance* instance);

// 0x005b3010 (PDB: 0x005b5910)
void ResetPhysics(Instance* instance, float gravity);

// 0x005b3080 (PDB: 0x005b5980)
void SetDropPhysics(Instance* instance, Player* player);

// 0x005b30d0 (PDB: 0x005b59d0)
void PhysicsApplyMomentum(Instance* instance, const cdc::Vector3& momentum, float time);

// 0x005b3400 (PDB: 0x005b5d00)
void ProcessPhysics(Player* player, CharacterState* In, int CurrentSection, int Mode);

#endif // GAME_PLAYER_CONTROL_H
