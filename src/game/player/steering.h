#pragma once

#ifndef GAME_PLAYER_STEERING_H
#define GAME_PLAYER_STEERING_H

#include "cdc/runtime/cdcMath/Math.h"

struct Instance;
struct AnimFrameRange;

// Steering globals (steering.obj)
extern AnimFrameRange** adjustmentTable;    // 0x011187d0 (PDB: 0x0111ba30)
extern float adjustmentMaxSpeed;            // 0x011187d4 (PDB: 0x0111ba34)
extern cdc::Euler targetRot;                // 0x011187e0 (PDB: 0x0111ba40)
extern cdc::Euler currentRot;               // 0x011187f0 (PDB: 0x0111ba50)

// Steering public API (steering.obj)
int  DecodeDirection(float Source, float Destination);          // 0x005b7e60 (PDB: 0x005ba7d0)
void SteerSwitchMode(Instance* instance, int mode);             // 0x005b8220 (PDB: 0x005bab90)
void SetAnimRotationAdjustmentMaxSpeed(float radsPerFrame);     // 0x005b8460 (PDB: 0x005badd0)
void SetAnimRotationZDestination(float zDestination);           // 0x005b8470 (PDB: 0x005bade0)
int  ProcessMovement(Instance* instance);                       // 0x005b8d10 (PDB: 0x005bb680)

#endif // GAME_PLAYER_STEERING_H
