#include "game/pc/D3D/RenderRA.h"

#include "game/pc/RenderLayer.h"

namespace {

#ifdef TRL_USE_RETAIL_GLOBALS
static inline RenderG2MotionBlurState& g_motionBlur()
{
    return *reinterpret_cast<RenderG2MotionBlurState*>(0x00f126f8u);
}
static inline RenderG2MotionBlurState& g_savedMotionBlur()
{
    return *reinterpret_cast<RenderG2MotionBlurState*>(0x00f48a30u);
}
static inline int& g_motionBlurOutputAlpha()
{
    return *reinterpret_cast<int*>(0x00f12714u);
}
static inline bool& g_bWidescreenEnabled()
{
    return *reinterpret_cast<bool*>(0x00f48a4cu);
}
static inline int& g_isNextGen()
{
    return *reinterpret_cast<int*>(0x01002428u);
}
static inline int g_gameTrackerTimeMult()
{
    return *reinterpret_cast<const int*>(0x01082080u);
}
static inline float g_gameTrackerTimeMultF()
{
    return *reinterpret_cast<const float*>(0x010e53d8u);
}
static inline void* g_theCameraCore()
{
    return reinterpret_cast<void*>(0x010fc5a0u);
}
static inline float g_theCameraProjDistance()
{
    return *reinterpret_cast<const float*>(0x010fc854u);
}

static inline void Call_D3D_SetBGColor(int r, int g, int b)
{
    using Fn = void (*)(int, int, int);
    reinterpret_cast<Fn>(0x00413a40u)(r, g, b);
}
static inline void Call_D3D_SetFog(int r, int g, int b, float fogNear, float fogFar)
{
    using Fn = void (*)(int, int, int, float, float);
    reinterpret_cast<Fn>(0x00413a60u)(r, g, b, fogNear, fogFar);
}
static inline void Call_CAMERA_SetProjDistance(void* cameraCore, float projDist)
{
    using Fn = void (*)(void*, float);
    reinterpret_cast<Fn>(0x0048e210u)(cameraCore, projDist);
}
static inline void Call_D3DShadow_ResetShadowLists()
{
    using Fn = void (*)();
    reinterpret_cast<Fn>(0x0040d5f0u)();
}
static inline void Call_D3D_BeginScene(bool clearBuffers)
{
    using Fn = void (*)(bool);
    reinterpret_cast<Fn>(0x00414530u)(clearBuffers);
}
static inline void Call_D3D_EndScene()
{
    using Fn = void (*)();
    reinterpret_cast<Fn>(0x00415630u)();
}
static inline void Call_STREAM_CleanupDumpedUnits()
{
    using Fn = void (*)();
    reinterpret_cast<Fn>(0x005d3e50u)();
}
#else
static RenderG2MotionBlurState s_motionBlur = { 0, 0x80, 0, 0, 0.0f, 0.0f };
static RenderG2MotionBlurState s_savedMotionBlur = { 0, 0, 0, 0, 0.0f, 0.0f };
static int s_motionBlurOutputAlpha = 0x80;
static bool s_bWidescreenEnabled = false;
static int s_isNextGen = 0;

static inline RenderG2MotionBlurState& g_motionBlur() { return s_motionBlur; }
static inline RenderG2MotionBlurState& g_savedMotionBlur() { return s_savedMotionBlur; }
static inline int& g_motionBlurOutputAlpha() { return s_motionBlurOutputAlpha; }
static inline bool& g_bWidescreenEnabled() { return s_bWidescreenEnabled; }
static inline int& g_isNextGen() { return s_isNextGen; }
static inline int g_gameTrackerTimeMult() { return 0; }
static inline float g_gameTrackerTimeMultF() { return 1.0f; }
static inline void* g_theCameraCore() { return nullptr; }
static inline float g_theCameraProjDistance() { return 0.0f; }

static inline void Call_D3D_SetBGColor(int, int, int) {}
static inline void Call_D3D_SetFog(int, int, int, float, float) {}
static inline void Call_CAMERA_SetProjDistance(void*, float) {}
static inline void Call_D3DShadow_ResetShadowLists() {}
static inline void Call_D3D_BeginScene(bool) {}
static inline void Call_D3D_EndScene() {}
static inline void Call_STREAM_CleanupDumpedUnits() {}
#endif

} // namespace

// Retail: 0x0040c590 | PDB: 0x0040cd50
void RenderG2_SetBGColor(float r, float g, float b)
{
    cdc::Vector color;
    color.x = r;
    color.y = g;
    color.z = b;
    color.w = 0.0f;
    cdcRenderLayer::G2_SetBGColor(&color);
    Call_D3D_SetBGColor(static_cast<int>(r), static_cast<int>(g), static_cast<int>(b));
}

// Retail: 0x0040c600 | PDB: 0x0040cdc0
void RenderG2_SetFog(float r, float g, float b, float fogNear, float fogFar)
{
    cdc::Vector color;
    color.x = r;
    color.y = g;
    color.z = b;
    color.w = 0.0f;
    cdcRenderLayer::G2_SetFog(&color, fogNear, fogFar);
    Call_D3D_SetFog(static_cast<int>(r), static_cast<int>(g), static_cast<int>(b), fogNear, fogFar);
}

// Retail: 0x0040c690 | PDB: 0x0040ce50
void RenderG2_SetWideScreen(bool widescreen)
{
    g_bWidescreenEnabled() = widescreen;
    Call_CAMERA_SetProjDistance(g_theCameraCore(), g_theCameraProjDistance());
}

// Retail: 0x0040c6b0 | PDB: 0x0040ce70
bool RenderG2_IsWideScreenEnabled()
{
    return g_bWidescreenEnabled();
}

// Retail: 0x0040c6c0 | PDB: 0x0040ce80
void RenderG2_BeginScene(bool clearBuffers)
{
    if (g_isNextGen() == 0) {
        Call_D3DShadow_ResetShadowLists();
    }
    Call_D3D_BeginScene(clearBuffers);
}

// Retail: 0x0040c6e0 | PDB: 0x0040cea0
void RenderG2_MotionBlur(int blurPercent, int fadeFrames, int holdTime)
{
    RenderG2MotionBlurState& mb = g_motionBlur();

    if (blurPercent == 0 && fadeFrames == 0) {
        mb.active = 0;
        return;
    }

    mb.currentAlphaF = static_cast<float>(mb.currentAlpha);
    const int target = ((100 - blurPercent) * 128) / 100;
    mb.active = 1;
    mb.targetAlpha = target;
    mb.holdTimer = holdTime;

    if (fadeFrames != 0) {
        mb.alphaRate = static_cast<float>(target - mb.currentAlpha) / static_cast<float>(fadeFrames);
    } else {
        mb.currentAlpha = target;
        mb.alphaRate = 0.0f;
        mb.active = (blurPercent != 0) ? 1 : 0;
    }
}

// Retail: 0x0040c780 | PDB: 0x0040cf40
void RenderG2_SaveMotionBlur()
{
    g_savedMotionBlur() = g_motionBlur();
    g_motionBlur().active = 0;
}

// Retail: 0x0040c7d0 | PDB: 0x0040cf90
void RenderG2_RestoreMotionBlur()
{
    g_motionBlur() = g_savedMotionBlur();
}

// Retail: 0x0040c820 | PDB: 0x0040cfe0
void RenderG2_SetGlobalAmbient(const cdc::Vector3& ambient)
{
    cdcRenderLayer::G2_SetGlobalAmbient(reinterpret_cast<const cdc::Vector*>(&ambient));
}

// Retail: 0x0040c830 | PDB: 0x0040cff0
void RenderG2_SetVertexColorModulation(const cdc::Vector3& modulation)
{
    cdcRenderLayer::G2_SetVertexColorModulation(reinterpret_cast<const cdc::Vector*>(&modulation));
}

// Retail: 0x0040c840 | PDB: 0x0040d000
void RenderG2_EndScene(RenderG2_FrameRate frameRate)
{
    (void)frameRate;
    RenderG2MotionBlurState& mb = g_motionBlur();

    if (mb.active == 0) {
        g_motionBlurOutputAlpha() = 0x80;
        Call_D3D_EndScene();
        Call_STREAM_CleanupDumpedUnits();
        return;
    }

    int curAlpha = mb.currentAlpha;
    int targetAlpha;

    if (mb.holdTimer != 0) {
        mb.holdTimer -= g_gameTrackerTimeMult();
        if (mb.holdTimer <= 0) {
            targetAlpha = 0x80;
            mb.currentAlphaF = static_cast<float>(curAlpha);
            mb.active = 1;
            mb.targetAlpha = targetAlpha;
            mb.holdTimer = 0;
            mb.alphaRate = static_cast<float>(targetAlpha - curAlpha) * 0.2f;
        } else {
            targetAlpha = mb.targetAlpha;
        }
    } else {
        targetAlpha = mb.targetAlpha;
    }

    if (mb.alphaRate != 0.0f) {
        mb.currentAlphaF += g_gameTrackerTimeMultF() * mb.alphaRate;
        curAlpha = static_cast<int>(mb.currentAlphaF);
        mb.currentAlpha = curAlpha;

        if ((mb.alphaRate < 0.0f && curAlpha < targetAlpha) ||
            (mb.alphaRate > 0.0f && curAlpha > targetAlpha)) {
            curAlpha = targetAlpha;
            mb.currentAlpha = targetAlpha;
            mb.alphaRate = 0.0f;
            if (targetAlpha == 0x80) {
                mb.active = 0;
                mb.holdTimer = 0;
            }
        }
    }

    g_motionBlurOutputAlpha() = curAlpha;
    Call_D3D_EndScene();
    Call_STREAM_CleanupDumpedUnits();
}
