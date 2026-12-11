#include "game/Draw2D.h"

#include <cstdint>
#include <cstring>

namespace {

struct Draw2DVertex {
    float x;
    float y;
    float z;
    uint32_t color;
    float u;
    float v;
    uint32_t pad18[2];
};
static_assert(sizeof(Draw2DVertex) == 0x20, "Draw2DVertex size mismatch");

inline void Retail_DrawQuads2DForceSort(uint32_t flags, void* texture, Draw2DVertex* verts, int count)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(uint32_t, void*, Draw2DVertex*, int);
    reinterpret_cast<Fn>(0x00406ae0u)(flags, texture, verts, count);
#else
    (void)flags; (void)texture; (void)verts; (void)count;
#endif
}

} // namespace

// 0x004274d0 (PDB: 0x00428280 / ?Draw2D_FullRect@@YAXMI@Z)
void Draw2D_FullRect(float z, unsigned int color)
{
    Draw2DVertex verts[4];
    std::memset(verts, 0, sizeof(verts));

    verts[0].x = -1.0f; verts[0].y = -1.0f; verts[0].z = z; verts[0].color = color; verts[0].u = 0.0f; verts[0].v = 0.0f;
    verts[1].x =  1.0f; verts[1].y = -1.0f; verts[1].z = z; verts[1].color = color; verts[1].u = 1.0f; verts[1].v = 0.0f;
    verts[2].x = -1.0f; verts[2].y =  1.0f; verts[2].z = z; verts[2].color = color; verts[2].u = 0.0f; verts[2].v = 1.0f;
    verts[3].x =  1.0f; verts[3].y =  1.0f; verts[3].z = z; verts[3].color = color; verts[3].u = 1.0f; verts[3].v = 1.0f;

    const uint32_t flags = ((color & 0xFF000000u) == 0x80000000u) ? 0x400u : 0x402u;
    Retail_DrawQuads2DForceSort(flags, nullptr, verts, 1);
}
