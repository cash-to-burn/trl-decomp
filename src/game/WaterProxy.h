#ifndef GAME_WATERPROXY_H
#define GAME_WATERPROXY_H

#include "cdc/runtime/cdcMath/Math.h"

// 0x0046f2f0 (PDB: 0x00470c60 / ?WaterProxyDisturbPoint@@YAXABVVector3@cdc@@M@Z)
void WaterProxyDisturbPoint(const cdc::Vector3& pos, float strength);

// 0x0046f360 (PDB: 0x00470cd0 / ?WaterProxyDisturbLinear@@YAXABVVector3@cdc@@0M@Z)
void WaterProxyDisturbLinear(const cdc::Vector3& pos0, const cdc::Vector3& pos1, float strength);

#endif // GAME_WATERPROXY_H
