#ifndef GAME_FXWETDIRTY_H
#define GAME_FXWETDIRTY_H

#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct Model;
struct Object;
struct _CVECTOR;
namespace cdc { struct Matrix; }

// PDB TI: 0x886f / size: 0x28 (40 bytes)
// Retail singleton at 0x0107f650
struct FXWetDirty {
    BaseInstance* fxInstance;     // 0x00
    uint16_t      burn_speed;     // 0x04
    uint16_t      burn_threshold; // 0x06
    uint16_t      currentFace;    // 0x08
    uint16_t      facesPerFrame;  // 0x0a
    int8_t        updated;        // 0x0c
    int8_t        Max;            // 0x0d
    uint8_t       toggle;         // 0x0e
    uint8_t       active;         // 0x0f (0 = off, 1 = wet, 2 = dirty)
    int           time;           // 0x10
    Model*        model;          // 0x14
    uint16_t      fade;           // 0x18
    int16_t       runFrames;      // 0x1a
    uint8_t*      perVertexColor; // 0x1c
    cdc::Matrix*  virtSegments;   // 0x20
    int           numVerts;       // 0x24
};
static_assert(sizeof(FXWetDirty) == 0x28, "FXWetDirty size mismatch");
static_assert(offsetof(FXWetDirty, fxInstance)     == 0x00, "FXWetDirty::fxInstance offset mismatch");
static_assert(offsetof(FXWetDirty, burn_speed)     == 0x04, "FXWetDirty::burn_speed offset mismatch");
static_assert(offsetof(FXWetDirty, currentFace)    == 0x08, "FXWetDirty::currentFace offset mismatch");
static_assert(offsetof(FXWetDirty, updated)        == 0x0c, "FXWetDirty::updated offset mismatch");
static_assert(offsetof(FXWetDirty, active)         == 0x0f, "FXWetDirty::active offset mismatch");
static_assert(offsetof(FXWetDirty, model)          == 0x14, "FXWetDirty::model offset mismatch");
static_assert(offsetof(FXWetDirty, perVertexColor) == 0x1c, "FXWetDirty::perVertexColor offset mismatch");
static_assert(offsetof(FXWetDirty, virtSegments)   == 0x20, "FXWetDirty::virtSegments offset mismatch");
static_assert(offsetof(FXWetDirty, numVerts)       == 0x24, "FXWetDirty::numVerts offset mismatch");

// Retail: 0x0044bd90 | PDB: 0x0044d0b0 (110 B)
void FX_EndWetDirty(FXWetDirty* fx);

// Retail: 0x0044be00 | PDB: 0x0044d120 (158 B)
void FX_Add_Dirt(FXWetDirty* fx, int segment, int amount);

// Retail: 0x0044bea0 | PDB: 0x0044d1c0 (167 B)
void FX_WetDirtyBuildVirtualTransforms(BaseInstance* inst, Model* model, cdc::Matrix* virtSegments);

// Retail: 0x0044bf50 | PDB: 0x0044d270 (317 B)
void FX_WetDirtyDraw(BaseInstance* inst, void* arg1, void* arg2, void* arg3);

// Retail: 0x0044c090 | PDB: 0x0044d3b0 (472 B)
void FX_StartWetDirty(int startSeg, int startVal, int burnSpeed, int facesPerFrame, int mode);

// Retail: 0x0044c270 | PDB: 0x0044d590 (1715 B)
int FX_Pick_DripPoint(BaseInstance* inst, Object* obj, const uint16_t* face, int modelIdx);

// Retail: 0x0044c930 | PDB: 0x0044dc50 (1066 B)
void FX_Update_WetDirty(FXWetDirty* fx);

// Retail: 0x0044cd60 | PDB: 0x0044e080 (247 B)
void FX_WetDirty_Make_Wet(bool fullWet);

// Retail: 0x0044ce60 | PDB: 0x0044e180 (61 B)
void FX_Process_WetDirty(FXWetDirty* fx);

// Retail: 0x0044cea0 | PDB: 0x0044e1c0 (198 B)
void FX_Increase_Dirty(int segment, int amount, int frames);

#endif // GAME_FXWETDIRTY_H
