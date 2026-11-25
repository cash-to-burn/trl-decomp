#pragma once

#ifndef GAME_RAGDOLL_H
#define GAME_RAGDOLL_H

#include <cstddef>
#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/ragdoll/Ragdoll.h"
#include "game/Physics/MultibodyClient.h"

// Size: 0x20 (TI: 0x888a)
struct RagdollClientBone {
    /* 0x00 */ int segment;
    uint8_t pad04[0x0c];
    /* 0x10 */ cdc::Vector3 offset;
};

static_assert(sizeof(RagdollClientBone) == 0x20, "RagdollClientBone size mismatch");
static_assert(offsetof(RagdollClientBone, offset) == 0x10, "RagdollClientBone::offset offset mismatch");

// Size: 0x130 (TI: 0x88bc)
struct RagdollClient {
    /* 0x000 */ GeometryClientData m_geometryClientData[15];
    /* 0x0f0 */ int m_boneCount;
    /* 0x0f4 */ RagdollClientBone* m_bones;
    uint8_t pad0f8[0x08];
    /* 0x100 */ cdc::Vector3 m_rootOffset1;
    /* 0x110 */ cdc::Vector3 m_rootOffset2;
    /* 0x120 */ Ragdoll* m_ragdoll;
    uint8_t pad124[0x0c];

    explicit RagdollClient(const signed char* boneList);  // 0x0048e980 (PDB: 0x00490490)
    void SetRootOffset1(const cdc::Vector3& offset);      // 0x004b7ce0 (PDB: 0x004b9850)
    void SetRootOffset2(const cdc::Vector3& offset);      // 0x0048e2a0 (PDB: 0x0048fdb0)
};

static_assert(sizeof(RagdollClient) == 0x130, "RagdollClient size mismatch");
static_assert(offsetof(RagdollClient, m_boneCount) == 0xf0, "RagdollClient::m_boneCount offset mismatch");
static_assert(offsetof(RagdollClient, m_bones) == 0xf4, "RagdollClient::m_bones offset mismatch");
static_assert(offsetof(RagdollClient, m_rootOffset1) == 0x100, "RagdollClient::m_rootOffset1 offset mismatch");
static_assert(offsetof(RagdollClient, m_rootOffset2) == 0x110, "RagdollClient::m_rootOffset2 offset mismatch");
static_assert(offsetof(RagdollClient, m_ragdoll) == 0x120, "RagdollClient::m_ragdoll offset mismatch");

#endif // GAME_RAGDOLL_H
