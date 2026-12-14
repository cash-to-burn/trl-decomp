#include "hooks_tier11_fxdraw_renderlayer.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/fxdraw.h"
#include "game/pc/RenderLayer.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, pure __cdecl, >= 5 bytes, no relative branch in stolen bytes):
// game/fxdraw.cpp
const uint8_t kPrologue_RandFloat[6] = {
    0x51, 0xA1, 0x1C, 0x59, 0x0E, 0x01
};
const uint8_t kPrologue_DrawGlowQuad[6] = {
    0x81, 0xEC, 0x8C, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_DrawScreenPoly[6] = {
    0x81, 0xEC, 0x80, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_DrawSnow[6] = {
    0x81, 0xEC, 0x90, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_DrawFSFX[5] = {
    0xA1, 0x20, 0x09, 0x0C, 0x01
};
const uint8_t kPrologue_RenderFSFX[9] = {
    0x83, 0xEC, 0x08, 0x8B, 0x15, 0x20, 0x09, 0x0C, 0x01
};
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
const uint8_t kPrologue_DrawRing[8] = {
    0x8B, 0x44, 0x24, 0x30, 0x8B, 0x4C, 0x24, 0x28
};
// game/pc/RenderLayer.cpp
const uint8_t kPrologue_GetPCRD[5] = {
    0xA1, 0x0C, 0x27, 0x00, 0x01
};
const uint8_t kPrologue_GetDOFList[5] = {
    0xA1, 0x1C, 0x27, 0x00, 0x01
};
const uint8_t kPrologue_RL_EndScene[6] = {
    0x8B, 0x0D, 0x0C, 0x27, 0x00, 0x01
};
const uint8_t kPrologue_RL_GetVertMod[5] = {
    0xB8, 0x40, 0x27, 0x00, 0x01
};
const uint8_t kPrologue_RL_DrawPrimArg0[8] = {
    0x83, 0xEC, 0x18, 0x53, 0x8B, 0x5C, 0x24, 0x20
};
const uint8_t kPrologue_RL_DrawTris3D[5] = {
    0x83, 0xEC, 0x18, 0x53, 0x55
};
const uint8_t kPrologue_RL_DrawLines[7] = {
    0x83, 0xEC, 0x18, 0x8B, 0x44, 0x24, 0x20
};
const uint8_t kPrologue_RL_PrepareObj[6] = {
    0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C
};
const uint8_t kPrologue_RL_ReleaseObj[6] = {
    0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C
};
const uint8_t kPrologue_RL_ReleaseArea[8] = {
    0x53, 0x55, 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x14
};

struct Tier11Entry {
    const char*    name;
    uintptr_t      retailAddr;
    void*          detourFn;
    const uint8_t* prologue;
    size_t         prologueLen;
    InlineDetour   hook;
    volatile LONG  hits;
};

static inline void LogMilestone(const char* name, LONG hit)
{
    if (hit == 1000 || hit == 100000 || hit == 1000000) {
        HookLog("MILESTONE [%s]: %ld hits", name, static_cast<long>(hit));
    }
}

enum Tier11Index {
    // game/fxdraw.cpp (11)
    T11_RAND_FLOAT = 0,
    T11_DRAW_GLOW_QUAD,
    T11_DRAW_SCREEN_POLY,
    T11_DRAW_SNOW,
    T11_DRAW_FSFX,
    T11_RENDER_FSFX,
    T11_LIGHTNING,
    T11_PARTICLE_RIBBON,
    T11_HALVE_PLANE_RING,
    T11_DRAW_RING2,
    T11_DRAW_RING,
    // game/pc/RenderLayer.cpp (14)
    T11_RL_GET_PCRD,
    T11_RL_GET_DOF_LIST,
    T11_RL_D3D_END_SCENE,
    T11_RL_GET_VERT_MOD,
    T11_RL_DRAW_TRIS_2D_SORT,
    T11_RL_DRAW_QUADS_2D_SORT,
    T11_RL_DRAW_TRIS,
    T11_RL_DRAW_QUADS,
    T11_RL_DRAW_LINES,
    T11_RL_PREPARE_OBJ,
    T11_RL_RELEASE_OBJ,
    T11_RL_PREPARE_AREA,
    T11_RL_RELEASE_AREA,
    T11_RL_SETUP_VIEWPORT,
    T11_COUNT
};

extern Tier11Entry g_tier11Hooks[T11_COUNT];

// ---------------------------------------------------------------------------
// game/fxdraw.cpp wrappers
// ---------------------------------------------------------------------------
static float __cdecl Detour_MATH3D_RandFloat(float minVal, float maxVal)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RAND_FLOAT].hits);
    float res = MATH3D_RandFloat(minVal, maxVal);
    if (hit == 1) {
        HookLog("FIRST HIT [MATH3D_RandFloat] [%.2f,%.2f] -> %.4f",
                static_cast<double>(minVal), static_cast<double>(maxVal), static_cast<double>(res));
    } else {
        LogMilestone("MATH3D_RandFloat", hit);
    }
    return res;
}

static void __cdecl Detour_FXDRAW_DrawGlowQuad(
    DRAWVERTEX* verts, float x, float y, float z, float size,
    unsigned int color, int sortPush, int blendMode, unsigned int tpageid, int screenSpace)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_DRAW_GLOW_QUAD].hits);
    FXDRAW_DrawGlowQuad(verts, x, y, z, size, color, sortPush, blendMode, tpageid, screenSpace);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_DrawGlowQuad] color=0x%08X tpage=%d", color, sortPush);
    } else {
        LogMilestone("FXDRAW_DrawGlowQuad", hit);
    }
}

static void __cdecl Detour_FXDRAW_DrawScreenPoly(int blendMode, unsigned int color, int sortPush)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_DRAW_SCREEN_POLY].hits);
    FXDRAW_DrawScreenPoly(blendMode, color, sortPush);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_DrawScreenPoly] blend=%d color=0x%08X sort=%d",
                blendMode, color, sortPush);
    } else {
        LogMilestone("FXDRAW_DrawScreenPoly", hit);
    }
}

static void __cdecl Detour_FXDRAW_DrawSnow()
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_DRAW_SNOW].hits);
    FXDRAW_DrawSnow();
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_DrawSnow]");
    } else {
        LogMilestone("FXDRAW_DrawSnow", hit);
    }
}

static void __cdecl Detour_FXDRAW_DrawFSFX(cdc::RenderFSEffect* effect, float intensity)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_DRAW_FSFX].hits);
    FXDRAW_DrawFSFX(effect, intensity);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_DrawFSFX] effect=%p intensity=%.3f",
                effect, static_cast<double>(intensity));
    } else {
        LogMilestone("FXDRAW_DrawFSFX", hit);
    }
}

static void __cdecl Detour_FXDRAW_RenderFSFX()
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RENDER_FSFX].hits);
    FXDRAW_RenderFSFX();
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_RenderFSFX]");
    } else {
        LogMilestone("FXDRAW_RenderFSFX", hit);
    }
}

static void __cdecl Detour_FXDRAW_Lightning(
    _FXLightning* lightning, cdc::Matrix* wcTransform, cdc::Matrix* instMatrix,
    cdc::Vector3* startPos, cdc::Vector3* endPos)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_LIGHTNING].hits);
    FXDRAW_Lightning(lightning, wcTransform, instMatrix, startPos, endPos);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_Lightning] fx=%p", lightning);
    } else {
        LogMilestone("FXDRAW_Lightning", hit);
    }
}

static void __cdecl Detour_FXDRAW_Draw_Particle_Ribbon(
    cdc::Matrix* wcTransform, FXParticleGen* gen, _FXTracker* fxTracker)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_PARTICLE_RIBBON].hits);
    FXDRAW_Draw_Particle_Ribbon(wcTransform, gen, fxTracker);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_Draw_Particle_Ribbon] gen=%p", gen);
    } else {
        LogMilestone("FXDRAW_Draw_Particle_Ribbon", hit);
    }
}

static void __cdecl Detour_FXDRAW_HalvePlaneGetRingPoints(
    Instance* inst, cdc::Matrix* wcTransform, VertexPool* vpool, _FXCutplane* cutplane)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_HALVE_PLANE_RING].hits);
    FXDRAW_HalvePlaneGetRingPoints(inst, wcTransform, vpool, cutplane);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_HalvePlaneGetRingPoints] inst=%p", inst);
    } else {
        LogMilestone("FXDRAW_HalvePlaneGetRingPoints", hit);
    }
}

static void __cdecl Detour_FXDRAW_DrawRing2(
    cdc::Matrix* wcTransform, const cdc::Vector3& pos, cdc::Matrix* ringMat,
    int r1, int r2, int r3, int h1, int h2, int h3,
    int predX, int predY, int zCheck, int color, int tpageid, _FXBlastringEffect* effect)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_DRAW_RING2].hits);
    FXDRAW_DrawRing2(wcTransform, pos, ringMat, r1, r2, r3, h1, h2, h3,
                     predX, predY, zCheck, color, tpageid, effect);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_DrawRing2] r=(%d,%d,%d) tpage=%d", r1, r2, r3, tpageid);
    } else {
        LogMilestone("FXDRAW_DrawRing2", hit);
    }
}

static void __cdecl Detour_FXDRAW_DrawRing(
    cdc::Matrix* wcTransform, const cdc::Vector3& pos, cdc::Matrix* ringMat,
    int r1, int r2, int r3, int h1, int h2, int h3,
    int zCheck, int color, _FXBlastringEffect* effect)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_DRAW_RING].hits);
    FXDRAW_DrawRing(wcTransform, pos, ringMat, r1, r2, r3, h1, h2, h3, zCheck, color, effect);
    if (hit == 1) {
        HookLog("FIRST HIT [FXDRAW_DrawRing] r=(%d,%d,%d)", r1, r2, r3);
    } else {
        LogMilestone("FXDRAW_DrawRing", hit);
    }
}

// ---------------------------------------------------------------------------
// game/pc/RenderLayer.cpp wrappers
// ---------------------------------------------------------------------------
static cdc::RenderDevice* __cdecl Detour_RL_GetPCRD()
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_GET_PCRD].hits);
    cdc::RenderDevice* res = cdcRenderLayer::GetPCRD();
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::GetPCRD] -> %p", res);
    } else {
        LogMilestone("cdcRenderLayer::GetPCRD", hit);
    }
    return res;
}

static void* __cdecl Detour_RL_GetDOFList()
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_GET_DOF_LIST].hits);
    void* res = cdcRenderLayer::GetDOFList();
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::GetDOFList] -> %p", res);
    } else {
        LogMilestone("cdcRenderLayer::GetDOFList", hit);
    }
    return res;
}

static void __cdecl Detour_RL_D3D_EndScene()
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_D3D_END_SCENE].hits);
    cdcRenderLayer::D3D_EndScene();
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::D3D_EndScene]");
    } else {
        LogMilestone("cdcRenderLayer::D3D_EndScene", hit);
    }
}

static cdc::Vector* __cdecl Detour_RL_GetVertexColorModulation()
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_GET_VERT_MOD].hits);
    cdc::Vector* res = cdcRenderLayer::GetVertexColorModulation();
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::GetVertexColorModulation] -> %p", res);
    } else {
        LogMilestone("cdcRenderLayer::GetVertexColorModulation", hit);
    }
    return res;
}

static void __cdecl Detour_RL_DRAW_DrawTriangles2DForceSort(
    uint32_t flags, uint32_t tpageId, const DRAWVERTEX* verts, uint32_t triCount, float sortZ)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_DRAW_TRIS_2D_SORT].hits);
    cdcRenderLayer::DRAW_DrawTriangles2DForceSort(flags, tpageId, verts, triCount, sortZ);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_DrawTriangles2DForceSort] count=%u tpage=0x%X",
                triCount, tpageId);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_DrawTriangles2DForceSort", hit);
    }
}

static void __cdecl Detour_RL_DRAW_DrawQuads2DForceSort(
    uint32_t flags, uint32_t tpageId, const DRAWVERTEX* verts, uint32_t quadCount, float sortZ)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_DRAW_QUADS_2D_SORT].hits);
    cdcRenderLayer::DRAW_DrawQuads2DForceSort(flags, tpageId, verts, quadCount, sortZ);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_DrawQuads2DForceSort] count=%u tpage=0x%X",
                quadCount, tpageId);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_DrawQuads2DForceSort", hit);
    }
}

static void __cdecl Detour_RL_DRAW_DrawTriangles(
    uint32_t flags, uint32_t tpageId, const DRAWVERTEX* verts, uint32_t triCount)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_DRAW_TRIS].hits);
    cdcRenderLayer::DRAW_DrawTriangles(flags, tpageId, verts, triCount);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_DrawTriangles] count=%u tpage=0x%X",
                triCount, tpageId);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_DrawTriangles", hit);
    }
}

static void __cdecl Detour_RL_DRAW_DrawQuads(
    uint32_t flags, uint32_t tpageId, const DRAWVERTEX* verts, uint32_t quadCount)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_DRAW_QUADS].hits);
    cdcRenderLayer::DRAW_DrawQuads(flags, tpageId, verts, quadCount);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_DrawQuads] count=%u tpage=0x%X",
                quadCount, tpageId);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_DrawQuads", hit);
    }
}

static void __cdecl Detour_RL_DRAW_DrawLines(const void* verts, uint32_t lineCount)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_DRAW_LINES].hits);
    cdcRenderLayer::DRAW_DrawLines(verts, lineCount);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_DrawLines] count=%u", lineCount);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_DrawLines", hit);
    }
}

static void __cdecl Detour_RL_DRAW_PrepareObjectForDraw(Object* object)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_PREPARE_OBJ].hits);
    cdcRenderLayer::DRAW_PrepareObjectForDraw(object);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_PrepareObjectForDraw] obj=%p", object);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_PrepareObjectForDraw", hit);
    }
}

static void __cdecl Detour_RL_DRAW_ReleaseObject(Object* object)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_RELEASE_OBJ].hits);
    cdcRenderLayer::DRAW_ReleaseObject(object);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_ReleaseObject] obj=%p", object);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_ReleaseObject", hit);
    }
}

static void __cdecl Detour_RL_DRAW_PrepareAreaForDraw(Level* level)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_PREPARE_AREA].hits);
    cdcRenderLayer::DRAW_PrepareAreaForDraw(level);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_PrepareAreaForDraw] level=%p", level);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_PrepareAreaForDraw", hit);
    }
}

static void __cdecl Detour_RL_DRAW_ReleaseArea(Level* level)
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_RELEASE_AREA].hits);
    cdcRenderLayer::DRAW_ReleaseArea(level);
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::DRAW_ReleaseArea] level=%p", level);
    } else {
        LogMilestone("cdcRenderLayer::DRAW_ReleaseArea", hit);
    }
}

static void __cdecl Detour_RL_SetupViewport()
{
    LONG hit = InterlockedIncrement(&g_tier11Hooks[T11_RL_SETUP_VIEWPORT].hits);
    cdcRenderLayer::SetupViewport();
    if (hit == 1) {
        HookLog("FIRST HIT [cdcRenderLayer::SetupViewport]");
    } else {
        LogMilestone("cdcRenderLayer::SetupViewport", hit);
    }
}

Tier11Entry g_tier11Hooks[T11_COUNT] = {
    // game/fxdraw.cpp (11)
    { "MATH3D_RandFloat",                             0x004462B0, reinterpret_cast<void*>(&Detour_MATH3D_RandFloat),                             kPrologue_RandFloat,        sizeof(kPrologue_RandFloat),        {}, 0 },
    { "FXDRAW_DrawGlowQuad",                          0x004462F0, reinterpret_cast<void*>(&Detour_FXDRAW_DrawGlowQuad),                          kPrologue_DrawGlowQuad,     sizeof(kPrologue_DrawGlowQuad),     {}, 0 },
    { "FXDRAW_DrawScreenPoly",                        0x00446490, reinterpret_cast<void*>(&Detour_FXDRAW_DrawScreenPoly),                        kPrologue_DrawScreenPoly,   sizeof(kPrologue_DrawScreenPoly),   {}, 0 },
    { "FXDRAW_DrawSnow",                              0x004465D0, reinterpret_cast<void*>(&Detour_FXDRAW_DrawSnow),                              kPrologue_DrawSnow,         sizeof(kPrologue_DrawSnow),         {}, 0 },
    { "FXDRAW_DrawFSFX",                              0x004475D0, reinterpret_cast<void*>(&Detour_FXDRAW_DrawFSFX),                              kPrologue_DrawFSFX,         sizeof(kPrologue_DrawFSFX),         {}, 0 },
    { "FXDRAW_RenderFSFX",                            0x00447600, reinterpret_cast<void*>(&Detour_FXDRAW_RenderFSFX),                            kPrologue_RenderFSFX,       sizeof(kPrologue_RenderFSFX),       {}, 0 },
    { "FXDRAW_Lightning",                             0x00447850, reinterpret_cast<void*>(&Detour_FXDRAW_Lightning),                             kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16),     {}, 0 },
    { "FXDRAW_Draw_Particle_Ribbon",                  0x00448C20, reinterpret_cast<void*>(&Detour_FXDRAW_Draw_Particle_Ribbon),                  kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16),     {}, 0 },
    { "FXDRAW_HalvePlaneGetRingPoints",               0x0044A6C0, reinterpret_cast<void*>(&Detour_FXDRAW_HalvePlaneGetRingPoints),               kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16),     {}, 0 },
    { "FXDRAW_DrawRing2",                             0x0044A850, reinterpret_cast<void*>(&Detour_FXDRAW_DrawRing2),                             kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16),     {}, 0 },
    { "FXDRAW_DrawRing",                              0x0044BD40, reinterpret_cast<void*>(&Detour_FXDRAW_DrawRing),                              kPrologue_DrawRing,         sizeof(kPrologue_DrawRing),         {}, 0 },
    // game/pc/RenderLayer.cpp (14)
    { "cdcRenderLayer::GetPCRD",                      0x00418730, reinterpret_cast<void*>(&Detour_RL_GetPCRD),                                   kPrologue_GetPCRD,          sizeof(kPrologue_GetPCRD),          {}, 0 },
    { "cdcRenderLayer::GetDOFList",                   0x00418740, reinterpret_cast<void*>(&Detour_RL_GetDOFList),                                kPrologue_GetDOFList,       sizeof(kPrologue_GetDOFList),       {}, 0 },
    { "cdcRenderLayer::D3D_EndScene",                 0x00418D80, reinterpret_cast<void*>(&Detour_RL_D3D_EndScene),                              kPrologue_RL_EndScene,      sizeof(kPrologue_RL_EndScene),      {}, 0 },
    { "cdcRenderLayer::GetVertexColorModulation",     0x00418E90, reinterpret_cast<void*>(&Detour_RL_GetVertexColorModulation),                  kPrologue_RL_GetVertMod,    sizeof(kPrologue_RL_GetVertMod),    {}, 0 },
    { "cdcRenderLayer::DRAW_DrawTriangles2DForceSort",0x00418AD0, reinterpret_cast<void*>(&Detour_RL_DRAW_DrawTriangles2DForceSort),             kPrologue_RL_DrawPrimArg0,  sizeof(kPrologue_RL_DrawPrimArg0),  {}, 0 },
    { "cdcRenderLayer::DRAW_DrawQuads2DForceSort",    0x00418B90, reinterpret_cast<void*>(&Detour_RL_DRAW_DrawQuads2DForceSort),                 kPrologue_RL_DrawPrimArg0,  sizeof(kPrologue_RL_DrawPrimArg0),  {}, 0 },
    { "cdcRenderLayer::DRAW_DrawTriangles",           0x004199A0, reinterpret_cast<void*>(&Detour_RL_DRAW_DrawTriangles),                        kPrologue_RL_DrawTris3D,    sizeof(kPrologue_RL_DrawTris3D),    {}, 0 },
    { "cdcRenderLayer::DRAW_DrawQuads",               0x00419A60, reinterpret_cast<void*>(&Detour_RL_DRAW_DrawQuads),                            kPrologue_RL_DrawPrimArg0,  sizeof(kPrologue_RL_DrawPrimArg0),  {}, 0 },
    { "cdcRenderLayer::DRAW_DrawLines",               0x00419B20, reinterpret_cast<void*>(&Detour_RL_DRAW_DrawLines),                            kPrologue_RL_DrawLines,     sizeof(kPrologue_RL_DrawLines),     {}, 0 },
    { "cdcRenderLayer::DRAW_PrepareObjectForDraw",    0x00419010, reinterpret_cast<void*>(&Detour_RL_DRAW_PrepareObjectForDraw),                 kPrologue_RL_PrepareObj,    sizeof(kPrologue_RL_PrepareObj),    {}, 0 },
    { "cdcRenderLayer::DRAW_ReleaseObject",           0x00419060, reinterpret_cast<void*>(&Detour_RL_DRAW_ReleaseObject),                        kPrologue_RL_ReleaseObj,    sizeof(kPrologue_RL_ReleaseObj),    {}, 0 },
    { "cdcRenderLayer::DRAW_PrepareAreaForDraw",      0x00419170, reinterpret_cast<void*>(&Detour_RL_DRAW_PrepareAreaForDraw),                   kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16),     {}, 0 },
    { "cdcRenderLayer::DRAW_ReleaseArea",             0x00419450, reinterpret_cast<void*>(&Detour_RL_DRAW_ReleaseArea),                          kPrologue_RL_ReleaseArea,   sizeof(kPrologue_RL_ReleaseArea),   {}, 0 },
    { "cdcRenderLayer::SetupViewport",                0x00419B70, reinterpret_cast<void*>(&Detour_RL_SetupViewport),                             kPrologue_FrameAlign16,     sizeof(kPrologue_FrameAlign16),     {}, 0 },
};

} // namespace

void HooksTier11_Install()
{
    HookLog("--- Installing Tier 11 FXDraw & Remaining RenderLayer Hooks ---");
    int installed = 0;
    for (int i = 0; i < T11_COUNT; ++i) {
        Tier11Entry& e = g_tier11Hooks[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("--- Tier 11 Hook Install Complete: %d / %d active ---", installed, T11_COUNT);
}

void HooksTier11_Remove()
{
    for (int i = T11_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier11Hooks[i].hook);
    }
}

void HooksTier11_LogSummary()
{
    HookLog("=== Tier 11 FXDraw & Remaining RenderLayer Summary ===");
    for (int i = 0; i < T11_COUNT; ++i) {
        const Tier11Entry& e = g_tier11Hooks[i];
        HookLog("  %-46s @ 0x%08lX [%s]: %8ld hits",
                e.name,
                static_cast<unsigned long>(e.retailAddr),
                e.hook.installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(e.hits));
    }
}
