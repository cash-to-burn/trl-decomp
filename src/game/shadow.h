#ifndef GAME_SHADOW_H
#define GAME_SHADOW_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Instance;
struct TerrainLight;

// PDB TI: 0x765e / size: 0x130 (304 bytes)
struct _ShadowData {
    /* 0x000 */ cdc::Matrix viewMatrix;
    /* 0x040 */ cdc::Matrix projMatrix;
    /* 0x080 */ cdc::Matrix depthMatrix;
    /* 0x0c0 */ cdc::Vector frustumPlaneX;
    /* 0x0d0 */ cdc::Vector frustumPlaneY;
    /* 0x0e0 */ cdc::Vector frustumPlaneZ;
    /* 0x0f0 */ cdc::Vector frustumPlaneD;
    /* 0x100 */ cdc::Vector nearPlane;
    /* 0x110 */ Instance* instance;
    /* 0x114 */ float nearDist;
    /* 0x118 */ float farDist;
    /* 0x11c */ uint32_t field_11c;
    /* 0x120 */ uint32_t field_120;
    /* 0x124 */ int16_t field_124;
    /* 0x126 */ int16_t alpha;
    /* 0x128 */ float fade;
    /* 0x12c */ float intensity;
};
static_assert(sizeof(_ShadowData) == 0x130, "_ShadowData size mismatch");
static_assert(offsetof(_ShadowData, instance) == 0x110, "_ShadowData::instance offset mismatch");
static_assert(offsetof(_ShadowData, alpha) == 0x126, "_ShadowData::alpha offset mismatch");

// PDB TI: 0x7661 / size: 0x4d0 (1232 bytes)
struct _ShadowTracker {
    /* 0x000 */ int numShadows;
    /* 0x004 */ uint32_t pad04[3];
    /* 0x010 */ _ShadowData shadowData[4];
};
static_assert(sizeof(_ShadowTracker) == 0x4d0, "_ShadowTracker size mismatch");
static_assert(offsetof(_ShadowTracker, shadowData) == 0x10, "_ShadowTracker::shadowData offset mismatch");

// Retail: 0x00465de0
float MATH3D_SquareLengthCheckf(float x, float y, float z, float r);

// Retail: 0x00465f30 | PDB: 0x004678f0
void ShadowData_Reset(_ShadowTracker* tracker);

// Retail: 0x00466200 | PDB: 0x00467bc0
void ShadowConversionMatrix(cdc::Matrix* out, float dist, float scaleX, float scaleY,
                            float offsetX, float offsetY, float minZ, float maxZ,
                            float nearZ, float farZ);

// Retail: 0x004662c0 | PDB: 0x00467c80
void CreateShadow(_ShadowTracker* tracker, Instance* inst, cdc::Vector3* lightPos,
                  float radius, TerrainLight* light, int isSun);

// Retail: 0x00466d80 | PDB: 0x00468740
void ShadowInstance(Instance* inst);

// Retail: 0x00467210 | PDB: 0x00468bd0
void ShadowProcess();

// Legacy thin wrappers kept for callers
void Shadow_Init();
void Shadow_Reset();
void Shadow_Update(Instance* instance);
void Shadow_Draw(GameTracker* gameTracker);

#endif // GAME_SHADOW_H
