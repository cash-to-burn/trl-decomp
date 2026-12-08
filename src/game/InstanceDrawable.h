#ifndef GAME_INSTANCEDRAWABLE_H
#define GAME_INSTANCEDRAWABLE_H

#include "game/BGObjectDrawable.h"

#include <cstddef>
#include <cstdint>

struct BaseInstance;

// PDB TI: 0x816f / size: 0x1c (28 bytes) / Retail vtable: 0x00f0663c
class InstanceDrawable : public cdc::IDrawable {
public:
    // Retail: 0x005c1470 | PDB: 0x005c33e0
    explicit InstanceDrawable(BaseInstance* instance);

    // Retail: 0x005c11b0 | PDB: 0x005c3680
    ~InstanceDrawable() override;

    // Retail: 0x005c0c20 | PDB: 0x005c3100
    void OnEntityRelease() override;

    // Retail: 0x005c0c30 | PDB: 0x005c3360
    bool GetBoundingSphere(cdc::Vector* center, float* radius) const override;

    // Retail: 0x005c1200 | PDB: 0x005c36d0
    bool GetBoundingBox(cdc::Vector* minOut, cdc::Vector* maxOut) const override;

    // Retail: 0x005c1860 | PDB: 0x005c33d0
    uint32_t GetLightingMode() const override;

    // Retail: 0x005c0c80 | PDB: 0x005c33b0
    uint32_t GetLightMask() const override;

    // Retail: 0x005c14c0 | PDB: 0x005c3900
    void Draw(const cdc::Matrix& mat, bool flag) override;

    // Retail: 0x005c1700 | PDB: 0x005c3d20
    void DrawShadow(const cdc::Matrix& mat, const cdc::ISceneLight& light, bool b1, bool b2) override;

    // Retail: 0x004693a0 | PDB: 0x0055d060
    void DrawToProjector(const cdc::Matrix& mat, bool flag) override;

    // Retail: 0x004693a0 | PDB: 0x0055d060
    void DrawWithProjector(const cdc::Matrix& mat, bool flag) override;

    // Retail: 0x005c0c00 | PDB: 0x005c3160
    void KillSCI();

private:
    void ResizeSkeletonMatrices(uint32_t newCount, const cdc::Matrix& fillValue);

    /* 0x04 */ BaseInstance* m_instance;
    /* 0x08 */ void* m_modelInstance;       // cdc::RenderModelInstance*
    /* 0x0c */ void* m_sci;                 // cdc::ShadowCasterInstance*
    /* 0x10 */ uint32_t m_skeletonCount;    // cdc::Vector<cdc::Matrix>::m_size
    /* 0x14 */ uint32_t m_skeletonCapacity; // cdc::Vector<cdc::Matrix>::m_capacity
    /* 0x18 */ cdc::Matrix* m_skeletonData; // cdc::Vector<cdc::Matrix>::m_data
};
static_assert(sizeof(InstanceDrawable) == 0x1c, "InstanceDrawable size mismatch");

#endif // GAME_INSTANCEDRAWABLE_H
