#ifndef GAME_PC_RENDERLAYER_H
#define GAME_PC_RENDERLAYER_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/fxdraw.h"

#include <cstddef>
#include <cstdint>

struct Level;
struct Object;

namespace cdc {
class RenderDevice;
}

namespace cdcRenderLayer {

// 24-byte converted vertex passed to PCRenderDevice immediate draw calls
struct RenderVertex24 {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0c */ uint32_t color;
    /* 0x10 */ float u;
    /* 0x14 */ float v;
};
static_assert(sizeof(RenderVertex24) == 0x18, "RenderVertex24 size mismatch");

// 16-byte converted line vertex
struct LineVertex16 {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0c */ uint32_t color;
};
static_assert(sizeof(LineVertex16) == 0x10, "LineVertex16 size mismatch");

// 24-byte deferred/immediate primitive batch entry (retail array at 0x01002820)
struct PrimitiveBatch {
    /* 0x00 */ int32_t kind;        // 0 = 2D, 1 = 3D, 2 = lines
    /* 0x04 */ uint32_t primCount;
    /* 0x08 */ uint32_t polyFlags;
    /* 0x0c */ float sortZ;
    /* 0x10 */ void* texture;
    /* 0x14 */ void* verts;
};
static_assert(sizeof(PrimitiveBatch) == 0x18, "PrimitiveBatch size mismatch");

// 0xc0-byte viewport state matching cdc::RenderViewport (retail 0x01002750)
struct RenderViewportState {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float width;
    /* 0x0c */ float height;
    /* 0x10 */ float minZ;
    /* 0x14 */ float maxZ;
    /* 0x18 */ float nearPlane;
    /* 0x1c */ float farPlane;
    /* 0x20 */ float fovY;
    /* 0x24 */ float aspect;
    /* 0x28 */ float scaleX;
    /* 0x2c */ float scaleY;
    /* 0x30 */ cdc::Matrix viewMatrix;
    /* 0x70 */ uint32_t clearFlags;
    /* 0x74 */ float bgColor[4];
    /* 0x84 */ uint8_t flag84;
    /* 0x85 */ uint8_t flag85;
    /* 0x86 */ uint8_t pad86[2];
    /* 0x88 */ uint32_t field88;
    /* 0x8c */ uint32_t field8c;
    /* 0x90 */ uint8_t flag90;
    /* 0x91 */ uint8_t useClipPlane;
    /* 0x92 */ uint8_t pad92[14];
    /* 0xa0 */ cdc::Vector clipPlane;
    /* 0xb0 */ cdc::Vector vertexModulation;
};
static_assert(sizeof(RenderViewportState) == 0xc0, "RenderViewportState size mismatch");
static_assert(offsetof(RenderViewportState, viewMatrix) == 0x30, "RenderViewportState::viewMatrix offset mismatch");
static_assert(offsetof(RenderViewportState, clearFlags) == 0x70, "RenderViewportState::clearFlags offset mismatch");
static_assert(offsetof(RenderViewportState, clipPlane) == 0xa0, "RenderViewportState::clipPlane offset mismatch");

// Retail: 0x004193b0 | PDB: 0x00418700
bool Create(void* hwnd);
bool Create();

// Retail: 0x00419740 | PDB: 0x004189a0
void Destroy();

// Retail: 0x00418730 | PDB: 0x00417ad0
cdc::RenderDevice* GetPCRD();
cdc::RenderDevice* GetDevice();

// Retail: 0x00418740 | PDB: 0x00417ae0
void* GetDOFList();

// Retail: 0x004186b0 | PDB: 0x00417a50
void BeginFrame();

// Retail: 0x00418700 | PDB: 0x00417aa0
void EndFrame();

// Retail: 0x00418d60 | PDB: 0x00418100
void D3D_BeginScene();

// Retail: 0x00418d80 | PDB: 0x00418120
void D3D_EndScene();

// Retail: 0x00418dd0 | PDB: 0x00418170
void G2_SetBGColor(const cdc::Vector* color);

// Retail: 0x00418e10 | PDB: 0x004181b0
void G2_SetFog(const cdc::Vector* color, float fogNear, float fogFar);

// Retail: 0x00418e60 | PDB: 0x00418200
void G2_SetGlobalAmbient(const cdc::Vector* color);

// Retail: 0x00418e90 | PDB: 0x00418230
cdc::Vector* GetVertexColorModulation();

// Retail: 0x00418ea0 | PDB: 0x00418240
void G2_SetVertexColorModulation(const cdc::Vector* color);

// Retail: 0x00418ad0 | PDB: 0x00417e70
void DRAW_DrawTriangles2DForceSort(uint32_t flags, uint32_t tpageId,
                                   const DRAWVERTEX* verts, uint32_t triCount, float sortZ);

// Retail: 0x00418b90 | PDB: 0x00417f30
void DRAW_DrawQuads2DForceSort(uint32_t flags, uint32_t tpageId,
                               const DRAWVERTEX* verts, uint32_t quadCount, float sortZ);

// Retail: 0x004199a0 | PDB: 0x00418be0
void DRAW_DrawTriangles(uint32_t flags, uint32_t tpageId,
                        const DRAWVERTEX* verts, uint32_t triCount);

// Retail: 0x00419a60 | PDB: 0x00418ca0
void DRAW_DrawQuads(uint32_t flags, uint32_t tpageId,
                    const DRAWVERTEX* verts, uint32_t quadCount);

// Retail: 0x00419b20 | PDB: 0x00418d60
void DRAW_DrawLines(const void* verts, uint32_t lineCount);

// Retail: 0x00419010 | PDB: 0x004183b0
void DRAW_PrepareObjectForDraw(Object* object);

// Retail: 0x00419060 | PDB: 0x00418400
void DRAW_ReleaseObject(Object* object);

// Retail: 0x00419170 | PDB: 0x00418510
void DRAW_PrepareAreaForDraw(Level* level);

// Retail: 0x00419450 | PDB: 0x00418640
void DRAW_ReleaseArea(Level* level);

// Retail: 0x00419b70 | PDB: 0x00418db0
void SetupViewport();

// Retail: 0x00419f20 | PDB: 0x00419160
void RenderReflectionBuffer();

} // namespace cdcRenderLayer

#endif // GAME_PC_RENDERLAYER_H
