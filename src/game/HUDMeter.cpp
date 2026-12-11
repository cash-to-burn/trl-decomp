#include "game/HUDMeter.h"

#include <cstring>

struct HudQuadVertex {
    float x;
    float y;
    float z;
    uint32_t color;
    float u;
    float v;
    uint32_t pad18[2];
};
static_assert(sizeof(HudQuadVertex) == 0x20, "HudQuadVertex size mismatch");

#ifndef TRL_USE_RETAIL_GLOBALS
extern void D3D_DrawImmediateQuad(int primType, void* texture, HudQuadVertex* verts, int count); // 0x00406b10
#endif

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
    // Retail 512x384 virtual HUD space mapped to NDC [-1, 1], with z + 16.5f
    constexpr float kInvHalfWidth = 0.00390625f;        // 0x00efd9f0 = 1/256
    constexpr float kInvHalfHeight = 0.0052083335f;     // 0x00f0000c = 1/192
    constexpr float kZBias = 16.5f;                     // 0x00f00008 = 16.5f

    const float x0 = x * kInvHalfWidth - 1.0f;
    const float y0 = y * kInvHalfHeight - 1.0f;
    const float x1 = (x + w) * kInvHalfWidth - 1.0f;
    const float y1 = (y + h) * kInvHalfHeight - 1.0f;
    const float zOut = z + kZBias;

    HudQuadVertex verts[4];
    std::memset(verts, 0, sizeof(verts));

    verts[0].x = x0; verts[0].y = y0; verts[0].z = zOut; verts[0].color = color; verts[0].u = 0.0f; verts[0].v = 0.0f;
    verts[1].x = x1; verts[1].y = y0; verts[1].z = zOut; verts[1].color = color; verts[1].u = 1.0f; verts[1].v = 0.0f;
    verts[2].x = x0; verts[2].y = y1; verts[2].z = zOut; verts[2].color = color; verts[2].u = 0.0f; verts[2].v = 1.0f;
    verts[3].x = x1; verts[3].y = y1; verts[3].z = zOut; verts[3].color = color; verts[3].u = 1.0f; verts[3].v = 1.0f;

#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(int, void*, HudQuadVertex*, int);
    reinterpret_cast<Fn>(0x00406b10u)(2, texture, verts, 1);
#else
    D3D_DrawImmediateQuad(2, texture, verts, 1);
#endif
}
