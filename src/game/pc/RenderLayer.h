#ifndef GAME_PC_RENDERLAYER_H
#define GAME_PC_RENDERLAYER_H

#include <cstdint>

struct Object;
struct Level;

namespace cdc {
class RenderDevice;
}

namespace cdcRenderLayer {

void Create();                                                                     // PDB: 0x00418700
cdc::RenderDevice* GetDevice();                                                    // 0x00418730
cdc::RenderDevice* GetPCRD();                                                      // PDB: 0x00417ad0
void* GetDOFList();                                                                // PDB: 0x00417ae0
void BeginFrame();                                                                 // PDB: 0x00417a50
void EndFrame();                                                                   // PDB: 0x00417aa0
void D3D_BeginScene();                                                             // PDB: 0x00418100
void D3D_EndScene();                                                               // PDB: 0x00418120
void G2_SetBGColor(uint8_t r, uint8_t g, uint8_t b);                               // PDB: 0x00418170
void G2_SetFog(float fogNear, float fogFar, uint32_t fogColor);                    // PDB: 0x004181b0
void G2_SetGlobalAmbient(float r, float g, float b);                               // PDB: 0x00418200
uint32_t GetVertexColorModulation();                                               // PDB: 0x00418230
void G2_SetVertexColorModulation(uint32_t color);                                  // PDB: 0x00418240
void DRAW_DrawTriangles2DForceSort(const void* verts, int triCount, float z);      // PDB: 0x00417e70
void DRAW_DrawQuads2DForceSort(const void* verts, int quadCount, float z);         // PDB: 0x00417f30
void DRAW_PrepareObjectForDraw(Object* object);                                    // PDB: 0x004183b0
void DRAW_ReleaseObject(Object* object);                                           // PDB: 0x00418400
void DRAW_PrepareAreaForDraw(Level* level);                                        // PDB: 0x00418510
void DRAW_ReleaseArea(Level* level);                                               // PDB: 0x00418640

} // namespace cdcRenderLayer

#endif // GAME_PC_RENDERLAYER_H
