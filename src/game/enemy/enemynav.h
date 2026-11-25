#ifndef TRL_GAME_ENEMY_ENEMYNAV_H
#define TRL_GAME_ENEMY_ENEMYNAV_H

#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"

struct Instance;

namespace cdc {
struct Path;
}

// PDB TI: EnemyNavHandle / size: 0x04
struct EnemyNavHandle {
    uint32_t m_handle; // 0x00
};
static_assert(sizeof(EnemyNavHandle) == 0x04, "EnemyNavHandle size mismatch");

// PDB TI: EnemyRoute / size: 0x140 (320 bytes)
struct alignas(16) EnemyRoute {
    static constexpr int MAX_PATH_LENGTH = 16;

    cdc::Vector3 m_urdest;              // 0x000
    cdc::Vector3 m_urstart;             // 0x010
    cdc::Vector3 m_path[16];            // 0x020
    uint8_t m_type[16];                 // 0x120
    uint32_t m_routeID;                 // 0x130
    uint32_t m_pathlength;              // 0x134
    int m_destUnit;                     // 0x138
    int m_startUnit;                    // 0x13c

    bool GetStart(cdc::Vector3* outStart) const;         // 0x004bc460 (PDB: 0x004bdfd0)
    void RelocateCoords(const cdc::Vector3& offset);     // 0x004bd5d0 (PDB: 0x004bf140)
};
static_assert(sizeof(EnemyRoute) == 0x140, "EnemyRoute size mismatch");

// PDB TI: TravelTask / size: 0x04
enum TravelTask {
    TT_NONE       = 0,
    TT_MOVEINDIR  = 1,
    TT_TURNTODIR  = 2,
    TT_ENDOFROUTE = 3,
    TT_JUMPUP     = 4,
    TT_JUMPDOWN   = 5
};

// PDB TI: EnemyTravelTask / size: 0x30 (48 bytes)
struct alignas(16) EnemyTravelTask {
    TravelTask m_task;      // 0x00
    float m_dir;            // 0x04
    uint8_t m_pad08[8];     // 0x08
    cdc::Vector3 m_start;   // 0x10
    cdc::Vector3 m_end;     // 0x20
};
static_assert(sizeof(EnemyTravelTask) == 0x30, "EnemyTravelTask size mismatch");

// Global navigation & blocker API (Original: game/enemy/enemynav.cpp)
void ENEMY_InitNavigation();                                     // 0x004beca0 (PDB: 0x004c0810)
void ENEMY_UpdateNavigation();                                   // 0x004bd120 (PDB: 0x004bec90)
void ENEMY_PlaceNavigationBlocker(int obstacleID, int unitID);   // 0x004bc420 (PDB: 0x004bdf90)
void ENEMY_RemoveNavigationBlocker(int obstacleID, int unitID);  // 0x004bc440 (PDB: 0x004bdfb0)
bool ENEMY_NavigationBlockerHasMoved(Instance* instance);        // 0x004bd360 (PDB: 0x004beed0)
void ENEMY_HandleNavigationBlocker(Instance* instance);          // 0x004bd500 (PDB: 0x004bf070)
void ENEMY_RemoveNavigationBlocker(Instance* instance);          // 0x004bd580 (PDB: 0x004bf0f0)

#endif // TRL_GAME_ENEMY_ENEMYNAV_H
