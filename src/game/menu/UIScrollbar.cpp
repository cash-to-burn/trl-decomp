// ============================================================================
// game/menu/UIScrollbar.cpp — Retail-verified decompilation of
// game/menu/UIScrollbar.obj
// Retail trl.exe range: 0x004f8040..0x004f8376 (1 function, 823 B)
// PDB module: game/menu/UIScrollbar.obj (tr7.pdb stream 283, delta -0x1b30)
// ============================================================================

#include "game/menu/UIScrollbar.h"

#include <cstdint>

namespace {

constexpr uintptr_t kAddr_WidescreenScaleX = 0x010fc860; // float
constexpr uintptr_t kAddr_WidescreenScaleY = 0x010fc864; // float

struct ScrollbarQuadVertex {
    float x;         // 0x00
    float y;         // 0x04
    float z;         // 0x08
    uint32_t color;  // 0x0c
    float u;         // 0x10
    float v;         // 0x14
    uint32_t pad[2]; // 0x18 (stride 0x20)
};
static_assert(sizeof(ScrollbarQuadVertex) == 0x20, "ScrollbarQuadVertex size mismatch");

// 0x0040c6b0 (RND_IsWidescreen)
inline bool Call_RND_IsWidescreen()
{
    return reinterpret_cast<bool (*)()>(0x0040c6b0)();
}

// 0x004f5fe0 (UIMouse::AddRegion)
inline void Call_UIMouse_AddRegion(float x0, float y0, float x1, float y1, int flags)
{
    reinterpret_cast<void (*)(float, float, float, float, int)>(0x004f5fe0)(x0, y0, x1, y1, flags);
}

// 0x004f62e0 (UIMouse::SetRegionTypeScrollbar)
inline void Call_UIMouse_SetRegionTypeScrollbar(const UIScrollbar* scrollbar, float barY, float barHeight)
{
    reinterpret_cast<void (*)(const UIScrollbar*, float, float)>(0x004f62e0)(scrollbar, barY, barHeight);
}

// 0x004eb540 (UIItem::GetColor)
inline uint32_t Call_UIItem_GetColor(UIItem* item, uint32_t baseColor, float alphaScale, bool applyAnim)
{
    using Fn = uint32_t (__thiscall*)(UIItem*, uint32_t, float, bool);
    return reinterpret_cast<Fn>(0x004eb540)(item, baseColor, alphaScale, applyAnim);
}

// 0x00406ae0 (RND_DrawQuad)
inline void Call_RND_DrawQuad(uint32_t flags, int32_t textureID, const ScrollbarQuadVertex* verts, int count)
{
    reinterpret_cast<void (*)(uint32_t, int32_t, const ScrollbarQuadVertex*, int)>(0x00406ae0)(
        flags, textureID, verts, count);
}

} // anonymous namespace

// 0x004f8040 (PDB: 0x004f9b70)
void UIScrollbar::Draw(UIItem* owner, int startIndex, int endIndex, int totalItems) const
{
    float x0 = startAnchorX;
    float y0 = startAnchorY;
    float x1 = endAnchorX;
    float y1 = endAnchorY;

    if ((static_cast<uint16_t>(scrollbarFlags) & 0x8000u) != 0) {
        const float* ownerPos = reinterpret_cast<const float*>(owner);
        x0 += ownerPos[0];
        y0 += ownerPos[1];
        x1 += ownerPos[0];
        y1 += ownerPos[1];
    }

    float z = static_cast<float>(anchorZ);
    float drawX = x0;
    float drawY = y0;
    float height = y1 - y0;
    float width  = x1 - x0;

    float wsScaleX = *reinterpret_cast<const float*>(kAddr_WidescreenScaleX);
    float wsScaleY = *reinterpret_cast<const float*>(kAddr_WidescreenScaleY);

    if (Call_RND_IsWidescreen() && (static_cast<uint16_t>(scrollbarFlags) & 0x4000u) == 0) {
        if ((static_cast<uint16_t>(scrollbarFlags) & 0x2000u) == 0) {
            drawX = (x0 - 0.5f) * wsScaleX + 0.5f;
            drawY = (y0 - 0.5f) * wsScaleY + 0.5f;
        }
        width  *= wsScaleX;
        height *= wsScaleY;
    }

    float totalF = static_cast<float>(totalItems);
    float thumbHeight = static_cast<float>(endIndex - startIndex) * height / totalF;
    float drawRight = drawX + width;
    float thumbTop = static_cast<float>(startIndex) * height / totalF + drawY;

    // Retail 0x004f81a7..0x004f821e: pass full scrollbar track (x0,y0,x1,y1)
    // transformed by widescreen scale to AddRegion, and (thumbTop, thumbHeight)
    // to SetRegionTypeScrollbar.
    float regionX0 = (x0 - 0.5f) * wsScaleX + 0.5f;
    float regionY0 = (y0 - 0.5f) * wsScaleY + 0.5f;
    float regionX1 = (x1 - 0.5f) * wsScaleX + 0.5f;
    float regionY1 = (y1 - 0.5f) * wsScaleY + 0.5f;
    Call_UIMouse_AddRegion(regionX0, regionY0, regionX1, regionY1, 0);
    Call_UIMouse_SetRegionTypeScrollbar(this, thumbTop, thumbHeight);

    float ndcLeft   = drawX * 2.0f - 1.0f;
    float ndcTop    = thumbTop * 2.0f - 1.0f;
    float ndcRight  = drawRight * 2.0f - 1.0f;
    float ndcBottom = (thumbTop + thumbHeight) * 2.0f - 1.0f;

    uint32_t finalColor = Call_UIItem_GetColor(owner, color, 1.0f, true);

    ScrollbarQuadVertex verts[4];
    verts[0].x = ndcLeft;  verts[0].y = ndcTop;    verts[0].z = z; verts[0].color = finalColor; verts[0].u = 0.0f; verts[0].v = 0.0f;
    verts[1].x = ndcRight; verts[1].y = ndcTop;    verts[1].z = z; verts[1].color = finalColor; verts[1].u = 1.0f; verts[1].v = 0.0f;
    verts[2].x = ndcLeft;  verts[2].y = ndcBottom; verts[2].z = z; verts[2].color = finalColor; verts[2].u = 0.0f; verts[2].v = 1.0f;
    verts[3].x = ndcRight; verts[3].y = ndcBottom; verts[3].z = z; verts[3].color = finalColor; verts[3].u = 1.0f; verts[3].v = 1.0f;

    uint32_t quadFlags = (finalColor & 0xff000000u) ? 0xc02u : 0xc00u;
    Call_RND_DrawQuad(quadFlags, textureID, verts, 1);
}
