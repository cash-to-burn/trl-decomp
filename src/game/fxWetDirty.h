#ifndef GAME_FXWETDIRTY_H
#define GAME_FXWETDIRTY_H

#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct Model;
struct _CVECTOR;
namespace cdc { struct Matrix; }

// PDB TI: 0x886f / size: 0x28 (40 bytes)
struct FXWetDirty {
    BaseInstance* fxInstance;     // 0x00
    uint16_t burn_speed;          // 0x04
    uint16_t burn_threshold;      // 0x06
    uint16_t currentFace;         // 0x08
    uint16_t facesPerFrame;       // 0x0a
    signed char updated;          // 0x0c
    signed char Max;              // 0x0d
    uint8_t toggle;               // 0x0e
    uint8_t active;               // 0x0f
    int time;                     // 0x10
    Model* model;                 // 0x14
    uint16_t fade;                // 0x18
    uint16_t runFrames;           // 0x1a
    _CVECTOR* perVertexColor;     // 0x1c
    cdc::Matrix* virtSegments;    // 0x20
    int numVerts;                 // 0x24
};
static_assert(sizeof(FXWetDirty) == 0x28, "FXWetDirty size mismatch");

void FX_EndWetDirty(FXWetDirty* fx);                              // PDB: 0x0044d0b0
void FX_WetDirtyBuildVirtualTransforms(FXWetDirty* fx);           // PDB: 0x0044d1c0
void FX_WetDirtyDraw(FXWetDirty* fx);                             // PDB: 0x0044d270
void FX_StartWetDirty(int a, int b, int c, int d, int e);         // PDB: 0x0044d3b0
void FX_Update_WetDirty(FXWetDirty* fx);                          // PDB: 0x0044dc50
void FX_WetDirty_Make_Wet(bool wet);                              // PDB: 0x0044e080
void FX_Process_WetDirty();                                       // PDB: 0x0044e180

#endif // GAME_FXWETDIRTY_H
