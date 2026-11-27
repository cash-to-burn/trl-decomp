#ifndef GAME_LIGHT3D_H
#define GAME_LIGHT3D_H

#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct Instance;
struct Level;
namespace cdc { struct Vector3; }

// PDB TI: 0x6dc6 / size: 0x64 (100 bytes)
// Retail array at 0x010e4c60 (16 entries)
struct LightInstance {
    float         x;              // 0x00
    float         y;              // 0x04
    float         z;              // 0x08
    float         radius;         // 0x0c
    float         r;              // 0x10
    float         g;              // 0x14
    float         b;              // 0x18
    BaseInstance* lightInstance;  // 0x1c
    float         mr;             // 0x20
    float         mg;             // 0x24
    float         mb;             // 0x28
    int           diffTime;       // 0x2c
    int           lifeTime;       // 0x30
    int8_t        inBSP;          // 0x34
    int8_t        Priority;       // 0x35
    int16_t       segment;        // 0x36
    int8_t        lightNumber;    // 0x38
    int8_t        castShadow;     // 0x39
    uint16_t      group_id;       // 0x3a
    uint16_t      fadein;         // 0x3c
    uint16_t      fadeout;        // 0x3e
    float         px;             // 0x40
    float         py;             // 0x44
    float         pz;             // 0x48
    float         cRadius;        // 0x4c
    uint16_t      nx;             // 0x50
    uint16_t      ny;             // 0x52
    uint16_t      nz;             // 0x54
    uint16_t      hotspotAngle;   // 0x56
    uint16_t      falloffAngle;   // 0x58
    uint16_t      pad;            // 0x5a
    uint32_t      lightID;        // 0x5c
    void*         pLightResource; // 0x60
};
static_assert(sizeof(LightInstance) == 0x64, "LightInstance size mismatch");
static_assert(offsetof(LightInstance, lightInstance)  == 0x1c, "LightInstance::lightInstance offset mismatch");
static_assert(offsetof(LightInstance, segment)        == 0x36, "LightInstance::segment offset mismatch");
static_assert(offsetof(LightInstance, group_id)       == 0x3a, "LightInstance::group_id offset mismatch");
static_assert(offsetof(LightInstance, fadein)         == 0x3c, "LightInstance::fadein offset mismatch");
static_assert(offsetof(LightInstance, fadeout)        == 0x3e, "LightInstance::fadeout offset mismatch");
static_assert(offsetof(LightInstance, lightID)        == 0x5c, "LightInstance::lightID offset mismatch");
static_assert(offsetof(LightInstance, pLightResource) == 0x60, "LightInstance::pLightResource offset mismatch");

// Level static/baked light entry (stride 0x24 in Level::lightList at +0xd8)
struct LevelLight {
    int32_t x;          // 0x00
    int32_t y;          // 0x04
    int32_t z;          // 0x08
    int32_t radius;     // 0x0c
    uint8_t r;          // 0x10
    uint8_t g;          // 0x11
    uint8_t b;          // 0x12
    uint8_t flags;      // 0x13 (bits 0..2: spot, bit 3: active, bit 5: disabled)
    int16_t intensity;  // 0x14 (4096 = 1.0)
    int16_t innerCos;   // 0x16
    int16_t dirX;       // 0x18
    int16_t dirY;       // 0x1a
    int16_t dirZ;       // 0x1c
    int16_t outerCos;   // 0x1e
    int16_t id;         // 0x20
    int16_t pad22;      // 0x22
};
static_assert(sizeof(LevelLight) == 0x24, "LevelLight size mismatch");

// Animated light table entry (8 bytes per keyframe)
struct LightTableEntry {
    int16_t r;      // 0x00
    int16_t g;      // 0x02
    int16_t b;      // 0x04
    int16_t radius; // 0x06
};
static_assert(sizeof(LightTableEntry) == 0x08, "LightTableEntry size mismatch");

struct LightTable {
    uint8_t          count;   // 0x00
    uint8_t          segment; // 0x01
    int16_t          speed;   // 0x02
    LightTableEntry* entries; // 0x04
};
static_assert(sizeof(LightTable) == 0x08, "LightTable size mismatch");

// Retail: 0x004598e0 | PDB: 0x0045af60 (55 B)
void LIGHT_InitDynamicLights();

// Retail: 0x00459920 | PDB: 0x0045afa0 (301 B)
void LIGHT_KillDynamicLightInstanceFadeoutWithGroup(BaseInstance* inst, int fadeout, int groupID);

// Retail: 0x00459a50 | PDB: 0x0045b0d0 (21 B)
void LIGHT_KillDynamicLightInstanceFadeout(BaseInstance* inst, int fadeout);

// Retail: 0x00459a70 | PDB: 0x0045b0f0 (29 B)
void LIGHT_SetDynamicLightPosition(LightInstance* light, const float* pos);

// Retail: 0x00459a90 | PDB: 0x0045b110 (93 B)
LightInstance* LIGHT_SetDynamicLightColorAndRadius(uint32_t lightID, int r, int g, int b, int radius);

// Retail: 0x00459af0 | PDB: 0x0045b170 (27 B)
void LIGHT_SetDynamicLightFadeTimes(LightInstance* light, uint16_t fadein, uint16_t fadeout);

// Retail: 0x00459b10 | PDB: 0x0045b190 (329 B)
int LIGHT_SetLightTable(const LightTable* table, LightInstance* light, int radiusScale, int colorScale);

// Retail: 0x00459c60 | PDB: 0x0045b2e0 (43 B)
int LIGHT_SetLightTableInstance(const LightTable* table, BaseInstance* inst, int radiusScale, int colorScale);

// Retail: 0x00459c90 | PDB: 0x0045b310 (491 B)
void LIGHT_RelocateDynamicLights(const cdc::Vector3& offset);

// Retail: 0x0045a2e0 | PDB: 0x0045b960 (60 B)
LevelLight* LIGHT_Find(int streamUnitID, int lightId);

// Retail: 0x0045a320 | PDB: 0x0045b9a0 (110 B)
void LIGHT_AddLightResource(LightInstance* light, const void* resourceDesc);

// Retail: 0x0045a390 | PDB: 0x0045b9b0 (699 B)
void LIGHT_CalcShadowPositions();

// Retail: 0x0045a650 | PDB: 0x0045bc70 (451 B)
void LIGHT_UpdateDynamicLightPositions();

// Retail: 0x0045a820 | PDB: 0x0045be40 (477 B)
LightInstance* LIGHT_CreateDynamicLight(
    BaseInstance* inst, int segment, int r, int g, int b,
    int radius, int priority, int lifeTime,
    uint8_t activeFlag, uint8_t castShadow, int checkPlayerDist);

// Retail: 0x0045aa00 | PDB: 0x0045c020 (44 B)
void LIGHT_KillDynamicLightWithID(uint32_t lightID);

// Retail: 0x0045aa50 | PDB: 0x0045c050 (181 B)
void LIGHT_KillAllDynamicLightsWithGroup(BaseInstance* inst, int groupID);

// Retail: 0x0045aaa0 | PDB: 0x0045c110 (113 B)
void LIGHT_KillAllDynamicLights(BaseInstance* inst);

// Retail: 0x0045aab0 | PDB: 0x0045c190 (3805 B)
void LIGHT_IrradianceLightSetup(
    const float* pos, float* outMatrices, float* outAmbient,
    int isPlayer, int mode, int streamUnitID);

#endif // GAME_LIGHT3D_H
