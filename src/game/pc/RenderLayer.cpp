#include "game/pc/RenderLayer.h"

namespace cdcRenderLayer {

static cdc::RenderDevice* s_renderDevice = nullptr;
static void* s_dofList = nullptr;
static uint32_t s_bgColor = 0xFF000000u;
static float s_fogNear = 1000.0f;
static float s_fogFar = 20000.0f;
static uint32_t s_fogColor = 0xFF000000u;
static float s_ambientR = 0.25f;
static float s_ambientG = 0.25f;
static float s_ambientB = 0.25f;
static uint32_t s_vertexColorMod = 0xFFFFFFFFu;

// PDB: 0x00418700
void Create()
{
    s_vertexColorMod = 0xFFFFFFFFu;
}

// 0x00418730
cdc::RenderDevice* GetDevice()
{
    return s_renderDevice;
}

// PDB: 0x00417ad0
cdc::RenderDevice* GetPCRD()
{
    return s_renderDevice;
}

// PDB: 0x00417ae0
void* GetDOFList()
{
    return s_dofList;
}

// PDB: 0x00417a50
void BeginFrame()
{
}

// PDB: 0x00417aa0
void EndFrame()
{
}

// PDB: 0x00418100
void D3D_BeginScene()
{
}

// PDB: 0x00418120
void D3D_EndScene()
{
}

// PDB: 0x00418170
void G2_SetBGColor(uint8_t r, uint8_t g, uint8_t b)
{
    s_bgColor = 0xFF000000u | (static_cast<uint32_t>(r) << 16) |
                (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
    (void)s_bgColor;
}

// PDB: 0x004181b0
void G2_SetFog(float fogNear, float fogFar, uint32_t fogColor)
{
    s_fogNear = fogNear;
    s_fogFar = fogFar;
    s_fogColor = fogColor;
    (void)s_fogNear;
    (void)s_fogFar;
    (void)s_fogColor;
}

// PDB: 0x00418200
void G2_SetGlobalAmbient(float r, float g, float b)
{
    s_ambientR = r;
    s_ambientG = g;
    s_ambientB = b;
    (void)s_ambientR;
    (void)s_ambientG;
    (void)s_ambientB;
}

// PDB: 0x00418230
uint32_t GetVertexColorModulation()
{
    return s_vertexColorMod;
}

// PDB: 0x00418240
void G2_SetVertexColorModulation(uint32_t color)
{
    s_vertexColorMod = color;
}

// PDB: 0x00417e70
void DRAW_DrawTriangles2DForceSort(const void* verts, int triCount, float z)
{
    (void)verts;
    (void)triCount;
    (void)z;
}

// PDB: 0x00417f30
void DRAW_DrawQuads2DForceSort(const void* verts, int quadCount, float z)
{
    (void)verts;
    (void)quadCount;
    (void)z;
}

// PDB: 0x004183b0
void DRAW_PrepareObjectForDraw(Object* object)
{
    (void)object;
}

// PDB: 0x00418400
void DRAW_ReleaseObject(Object* object)
{
    (void)object;
}

// PDB: 0x00418510
void DRAW_PrepareAreaForDraw(Level* level)
{
    (void)level;
}

// PDB: 0x00418640
void DRAW_ReleaseArea(Level* level)
{
    (void)level;
}

} // namespace cdcRenderLayer
