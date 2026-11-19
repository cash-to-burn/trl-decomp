#pragma once

#ifndef GAME_PLAYER_PLAYERFORCEMANAGER_H
#define GAME_PLAYER_PLAYERFORCEMANAGER_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

// PDB: ForceManager (size: 0x280, TI: 0x6b15)
class alignas(16) ForceManager {
public:
    // PDB: ForceManager::Force (size: 0x50, TI: 0x6b1c)
    struct alignas(16) Force {
        /* 0x00 */ bool active;
        /* 0x01 */ uint8_t pad01[3];
        /* 0x04 */ unsigned int forceType;
        /* 0x08 */ InstanceHandle targetHandle;
        /* 0x10 */ InstanceHandle sourceHandle;
        /* 0x18 */ bool posInLocal;
        /* 0x19 */ uint8_t pad19[7];
        /* 0x20 */ cdc::Vector3 pos;
        /* 0x30 */ cdc::Vector3 force;
        /* 0x40 */ float duration;
        /* 0x44 */ float timer;
        /* 0x48 */ uint8_t pad48[8];

        Force() : active(false) {}

        // 0x005b44e0 (PDB: 0x005b6df0 / ??0Force@ForceManager@@QAE@IPAUBaseInstance@@PAUInstance@@ABVVector3@cdc@@2M@Z)
        Force(
            unsigned int forceTypeIn,
            BaseInstance* targetIn,
            Instance* sourceIn,
            const cdc::Vector3& posIn,
            const cdc::Vector3& forceIn,
            float durationIn);
    };

    // 0x005b45d0 (PDB: 0x005b6ee0 / ??0ForceManager@@QAE@XZ)
    ForceManager();

    // 0x005b45a0 (PDB: 0x005b6eb0 / ?AddForce@ForceManager@@QAEXABUForce@1@@Z)
    void AddForce(const Force& forceIn);

    // 0x005b4610 (PDB: 0x005b6f20 / ?ApplyForces@ForceManager@@QAEXXZ)
    void ApplyForces();

    /* 0x000 */ Force forceArray[8];
};

static_assert(sizeof(ForceManager::Force) == 0x50, "ForceManager::Force size mismatch");
static_assert(offsetof(ForceManager::Force, forceType) == 0x04, "ForceManager::Force::forceType offset mismatch");
static_assert(offsetof(ForceManager::Force, targetHandle) == 0x08, "ForceManager::Force::targetHandle offset mismatch");
static_assert(offsetof(ForceManager::Force, sourceHandle) == 0x10, "ForceManager::Force::sourceHandle offset mismatch");
static_assert(offsetof(ForceManager::Force, posInLocal) == 0x18, "ForceManager::Force::posInLocal offset mismatch");
static_assert(offsetof(ForceManager::Force, pos) == 0x20, "ForceManager::Force::pos offset mismatch");
static_assert(offsetof(ForceManager::Force, force) == 0x30, "ForceManager::Force::force offset mismatch");
static_assert(offsetof(ForceManager::Force, duration) == 0x40, "ForceManager::Force::duration offset mismatch");
static_assert(offsetof(ForceManager::Force, timer) == 0x44, "ForceManager::Force::timer offset mismatch");
static_assert(sizeof(ForceManager) == 0x280, "ForceManager size mismatch");

#endif // GAME_PLAYER_PLAYERFORCEMANAGER_H
