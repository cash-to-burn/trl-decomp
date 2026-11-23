#pragma once

#ifndef GAME_GAMECINEENTITY_H
#define GAME_GAMECINEENTITY_H

#include "cdc/runtime/cdcCine/CineEntity.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

struct Instance;

// Size: 0x14 bytes (TI: 0x5d79)
class GameCineEntity : public cdc::CineEntity, public cdc::CineEntityCreator<GameCineEntity> {
public:
    GameCineEntity();

    // 0x0044f4f0 (PDB: 0x00450880)
    ~GameCineEntity() override;

    // 0x0044f3c0 (PDB: 0x00450750)
    const char* GetName() const override;

    // 0x0044f050 (PDB: 0x004503a0)
    bool Init(const cdc::CineActor& actor) override;

    // 0x0044f3d0 (PDB: 0x00450760)
    void SetPosition(const cdc::Vector3& pos) override;
    // 0x0044f0f0 (PDB: 0x00450440)
    cdc::Vector3 GetPosition() const override;

    // 0x0044f180 (PDB: 0x004504d0)
    void SetRotation(const cdc::Euler& rot) override;
    // 0x0044f200 (PDB: 0x00450550)
    cdc::Euler GetRotation() const override;

    // 0x0044f290 (PDB: 0x004505e0)
    void SetScale(const cdc::Vector3& scale) override;
    // 0x0044f2c0 (PDB: 0x00450610)
    cdc::Vector3 GetScale() const override;

    // 0x0044f350 (PDB: 0x004506a0)
    void Hide(bool hide) override;

    void DeInit();
    void SetFloor(bool floor) { m_floor = floor; }
    Instance* GetInstance() const { return m_pInstance; }

    /* 0x04 */ Instance* m_pInstance;
    /* 0x08 */ bool m_floor;
    /* 0x09 */ bool m_animationControlled;
    /* 0x0c */ float m_timeSinceAnimUpdate;
    /* 0x10 */ bool m_noDeactivate;
    /* 0x11 */ bool m_firstMoveDone;
};
static_assert(sizeof(GameCineEntity) == 0x14, "GameCineEntity size mismatch");

// 0x0044f550 (PDB: 0x004508e0)
void RegisterGameCineEntities();

#endif // GAME_GAMECINEENTITY_H
