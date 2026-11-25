#include "game/HUDMeter.h"

#include <cstring>

struct HudQuadVertex {
    float x;
    float y;
    float z;
    float rhw;
    uint32_t color;
    float u;
    float v;
    uint32_t pad1c;
};
static_assert(sizeof(HudQuadVertex) == 0x20, "HudQuadVertex size mismatch");

extern void D3D_DrawImmediateQuad(int primType, void* texture, HudQuadVertex* verts, int count); // 0x00406b10

// 0x00454290 (PDB: 0x00455890 / HUDMeter::DrawRectARGB)
void HUDMeter::DrawRectARGB(
    float x,
    float y,
    float w,
    float h,
    uint32_t color,
    void* texture,
    float z)
{
    // Normalized 640x480 virtual HUD coordinate space with -0.5 texel center offset
    constexpr float kVirtWidth = 640.0f;
    constexpr float kVirtHeight = 480.0f;
    constexpr float kHalfPixel = 0.5f;

    float x0 = x * kVirtWidth - kHalfPixel;
    float y0 = y * kVirtHeight - kHalfPixel;
    float x1 = (x + w) * kVirtWidth - kHalfPixel;
    float y1 = (y + h) * kVirtHeight - kHalfPixel;

    HudQuadVertex verts[4];
    std::memset(verts, 0, sizeof(verts));

    verts[0].x = x0; verts[0].y = y0; verts[0].z = z; verts[0].rhw = 1.0f; verts[0].color = color; verts[0].u = 0.0f; verts[0].v = 0.0f;
    verts[1].x = x1; verts[1].y = y0; verts[1].z = z; verts[1].rhw = 1.0f; verts[1].color = color; verts[1].u = 1.0f; verts[1].v = 0.0f;
    verts[2].x = x0; verts[2].y = y1; verts[2].z = z; verts[2].rhw = 1.0f; verts[2].color = color; verts[2].u = 0.0f; verts[2].v = 1.0f;
    verts[3].x = x1; verts[3].y = y1; verts[3].z = z; verts[3].rhw = 1.0f; verts[3].color = color; verts[3].u = 1.0f; verts[3].v = 1.0f;

    D3D_DrawImmediateQuad(2, texture, verts, 1);
}
