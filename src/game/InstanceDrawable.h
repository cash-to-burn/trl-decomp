#ifndef GAME_INSTANCEDRAWABLE_H
#define GAME_INSTANCEDRAWABLE_H

#include "game/BGObjectDrawable.h"

struct Instance;

// PDB TI: 0x816f / size: 0x10 (16 bytes)
class InstanceDrawable : public cdc::IDrawable {
public:
    explicit InstanceDrawable(Instance* instance); // PDB: 0x005c33e0
    ~InstanceDrawable() override = default;

    void Draw(const cdc::Matrix* viewMatrix, uint32_t flags) override; // PDB: 0x005c3900
    bool GetBoundingSphere(cdc::Vector3* center, float* radius) const override; // PDB: 0x005c3360
    bool GetBoundingBox(cdc::Vector3* minOut, cdc::Vector3* maxOut) const override; // PDB: 0x005c36d0
    uint32_t GetLightMask() const override; // PDB: 0x005c33b0
    int GetLightingMode() const override;   // PDB: 0x005c33d0
    void DrawToProjector(void* projector) override;   // PDB: 0x0055d060
    void DrawWithProjector(void* projector) override; // PDB: 0x0055d060
    void OnEntityRelease() override;                  // PDB: 0x005c3100
    void KillSCI();                                   // PDB: 0x005c3160
    void DrawShadow();                                // PDB: 0x005c3d20

private:
    Instance* m_instance;  // 0x04
    void* m_sceneEntity;   // 0x08
    uint32_t m_flags;      // 0x0c
};
static_assert(sizeof(InstanceDrawable) == 0x10, "InstanceDrawable size mismatch");

#endif // GAME_INSTANCEDRAWABLE_H
