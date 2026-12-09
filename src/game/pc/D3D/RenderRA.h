#ifndef GAME_PC_D3D_RENDERRA_H
#define GAME_PC_D3D_RENDERRA_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

// PDB enum RenderG2_FrameRate
enum RenderG2_FrameRate : int {
    frameRate_DefaultLocked = 0,
    frameRate_Unlocked = 1,
};

// Retail motion-blur state block at 0x00f126f8 (saved copy at 0x00f48a30), sizeof == 0x18.
struct RenderG2MotionBlurState {
    int active;            // +0x00 (0x00f126f8)
    int currentAlpha;      // +0x04 (0x00f126fc, default 0x80)
    int targetAlpha;       // +0x08 (0x00f12700)
    int holdTimer;         // +0x0c (0x00f12704)
    float alphaRate;       // +0x10 (0x00f12708)
    float currentAlphaF;   // +0x14 (0x00f1270c)
};
static_assert(sizeof(RenderG2MotionBlurState) == 0x18, "RenderG2MotionBlurState size mismatch");
static_assert(offsetof(RenderG2MotionBlurState, alphaRate) == 0x10, "RenderG2MotionBlurState::alphaRate offset mismatch");
static_assert(offsetof(RenderG2MotionBlurState, currentAlphaF) == 0x14, "RenderG2MotionBlurState::currentAlphaF offset mismatch");

// Retail: 0x0040c590 | PDB: 0x0040cd50
void RenderG2_SetBGColor(float r, float g, float b);

// Retail: 0x0040c600 | PDB: 0x0040cdc0
void RenderG2_SetFog(float r, float g, float b, float fogNear, float fogFar);

// Retail: 0x0040c690 | PDB: 0x0040ce50
void RenderG2_SetWideScreen(bool widescreen);

// Retail: 0x0040c6b0 | PDB: 0x0040ce70
bool RenderG2_IsWideScreenEnabled();

// Retail: 0x0040c6c0 | PDB: 0x0040ce80
void RenderG2_BeginScene(bool clearBuffers);

// Retail: 0x0040c6e0 | PDB: 0x0040cea0
void RenderG2_MotionBlur(int blurPercent, int fadeFrames, int holdTime);

// Retail: 0x0040c780 | PDB: 0x0040cf40
void RenderG2_SaveMotionBlur();

// Retail: 0x0040c7d0 | PDB: 0x0040cf90
void RenderG2_RestoreMotionBlur();

// Retail: 0x0040c820 | PDB: 0x0040cfe0
void RenderG2_SetGlobalAmbient(const cdc::Vector3& ambient);

// Retail: 0x0040c830 | PDB: 0x0040cff0
void RenderG2_SetVertexColorModulation(const cdc::Vector3& modulation);

// Retail: 0x0040c840 | PDB: 0x0040d000
void RenderG2_EndScene(RenderG2_FrameRate frameRate);

#endif // GAME_PC_D3D_RENDERRA_H
