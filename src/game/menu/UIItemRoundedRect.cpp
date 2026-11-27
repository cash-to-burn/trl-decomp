// ============================================================================
// game/menu/UIItemRoundedRect.cpp — Retail-verified decompilation of
// game/menu/UIItemRoundedRect.obj
// Retail trl.exe range: 0x004ef3f0..0x004eff34 (10 live functions;
//   SetColor/ResetColor/GetAnimGroupSets ICF-shared with UIItemRect)
// PDB module: game/menu/UIItemRoundedRect.obj (tr7.pdb delta -0x1810/-0x1830)
// ============================================================================

#include "game/menu/UIItemRoundedRect.h"

#include <cmath>

namespace {

constexpr uintptr_t kAddr_RoundedRectFnTable = 0x00f16aec;
constexpr uintptr_t kAddr_ScreenScaleX       = 0x010fc860; // float
constexpr uintptr_t kAddr_ScreenScaleY       = 0x010fc864; // float
constexpr uintptr_t kAddr_FadeGroupAlphas    = 0x011136f8; // float[]

constexpr float kHalfPi = 1.5707963705062866f; // 0x00f0440c

struct RRectVertex {
    float    x;
    float    y;
    float    z;
    uint32_t color;
    float    u;
    float    v;
    uint32_t pad0;
    uint32_t pad1;
};

static_assert(sizeof(RRectVertex) == 0x20, "RRectVertex size mismatch");

inline void Call_RND_DrawTriangles(uint32_t flags, int32_t textureID, const RRectVertex* verts, int triCount)
{
    reinterpret_cast<void (*)(uint32_t, int32_t, const RRectVertex*, int)>(0x00406600)(
        flags, textureID, verts, triCount);
}

inline void Call_RND_DrawQuad(uint32_t flags, int32_t textureID, const RRectVertex* verts, int count)
{
    reinterpret_cast<void (*)(uint32_t, int32_t, const RRectVertex*, int)>(0x00406ae0)(
        flags, textureID, verts, count);
}

inline bool Call_IsWidescreen()
{
    return reinterpret_cast<bool (*)()>(0x0040c6b0)();
}

inline int Call_UIAnimGroupSets_MaxPlayedSounds(UIAnimGroupSets* groupSets)
{
    using Fn = int (__thiscall*)(UIAnimGroupSets*);
    return reinterpret_cast<Fn>(0x004e8720)(groupSets);
}

inline void Call_UIAnimRun_ClearAnimation(UIAnimRun* run)
{
    using Fn = void (__thiscall*)(UIAnimRun*);
    reinterpret_cast<Fn>(0x004e8750)(run);
}

inline void Call_UIAnimRun_PopFromDrawInfo(UIAnimRun* run, UIDrawInfo* drawInfo)
{
    using Fn = void (__thiscall*)(UIAnimRun*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004e8810)(run, drawInfo);
}

inline void Call_UIAnimRun_PushToDrawInfo(UIAnimRun* run, UIDrawInfo* drawInfo, int flags)
{
    using Fn = void (__thiscall*)(UIAnimRun*, UIDrawInfo*, int);
    reinterpret_cast<Fn>(0x004e8880)(run, drawInfo, flags);
}

inline uint32_t Call_UIDrawInfo_GetDrawColor(UIDrawInfo* info, uint32_t baseColor,
                                             float alpha, bool applyColorAnim)
{
    using Fn = uint32_t (__thiscall*)(UIDrawInfo*, uint32_t, float, bool);
    return reinterpret_cast<Fn>(0x004eb540)(info, baseColor, alpha, applyColorAnim);
}

inline void Call_UIDrawInfo_GetTransXYZ(UIDrawInfo* info, float* x, float* y, float* z)
{
    using Fn = void (__thiscall*)(UIDrawInfo*, float*, float*, float*);
    reinterpret_cast<Fn>(0x004eb8b0)(info, x, y, z);
}

inline void Call_UIDrawInfo_GetScaleXYZ(UIDrawInfo* info, float* sx, float* sy, float* sz)
{
    using Fn = void (__thiscall*)(UIDrawInfo*, float*, float*, float*);
    reinterpret_cast<Fn>(0x004eb980)(info, sx, sy, sz);
}

inline void Call_UIItem_GetAnchor(UIItem* item, float* ioX, float* ioY, UIDrawInfo* drawInfo)
{
    using Fn = void (__thiscall*)(UIItem*, float*, float*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004ebb60)(item, ioX, ioY, drawInfo);
}

inline void* Call_UIMemoryManager_Alloc(int size, int alignMode)
{
    return reinterpret_cast<void* (*)(int, int)>(0x004f3520)(size, alignMode);
}

inline float Call_UIScreen_GetBaseZ()
{
    return reinterpret_cast<float (*)()>(0x004f7030)();
}

inline float* Call_UIScreen_GetRegHeightAdjust(int regId)
{
    return reinterpret_cast<float* (*)(int)>(0x004f7590)(regId);
}

} // namespace

// Retail: 0x004ef3f0 | PDB: 0x004f0c00
bool UIItemRoundedRect_Init(UIItem* item)
{
    UIItemRoundedRect* rect = static_cast<UIItemRoundedRect*>(item);
    UIItemRectRunData* run = rect->runRect;

    if (run == nullptr) {
        UIAnimGroupSets* animGroup = rect->style->animGroup;
        int maxSounds = (animGroup != nullptr) ? Call_UIAnimGroupSets_MaxPlayedSounds(animGroup) : 0;

        run = reinterpret_cast<UIItemRectRunData*>(
            Call_UIMemoryManager_Alloc(maxSounds * 4 + 0x20, 2));
        rect->runRect = run;
        if (run != nullptr) {
            run->refCount = 1;
            rect->runRect->resetColor = rect->style->color;
            rect->runRect->currColor  = rect->style->color;
            rect->runRect->alphaMod   = 1.0f;
            rect->runRect->animRun.soundCount = maxSounds;
            Call_UIAnimRun_ClearAnimation(&rect->runRect->animRun);
        }
    } else {
        ++run->refCount;
    }

    return rect->runRect != nullptr;
}

// Retail: 0x004ef480 | PDB: 0x004f0c90
void UIItemRoundedRect_Destroy(UIItem* item)
{
    UIItemRoundedRect* rect = static_cast<UIItemRoundedRect*>(item);
    UIItemRectRunData* run = rect->runRect;

    if (run != nullptr) {
        --run->refCount;
        if (rect->runRect->refCount <= 0) {
            rect->runRect = nullptr;
        }
    }
}

// Retail: 0x004eede0 (ICF with UIItemRect_SetColor) | PDB: 0x004f0cb0
void UIItemRoundedRect_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) != 0) {
        return;
    }
    UIItemRectRunData* run = static_cast<UIItemRoundedRect*>(item)->runRect;
    if (run != nullptr) {
        run->currColor = color;
    }
}

// Retail: 0x004eee00 (ICF with UIItemRect_ResetColor) | PDB: 0x004f0cd0
void UIItemRoundedRect_ResetColor(UIItem* item)
{
    UIItemRectRunData* run = static_cast<UIItemRoundedRect*>(item)->runRect;
    if (run != nullptr) {
        run->currColor = run->resetColor;
    }
}

// Retail: 0x004ef4a0 | PDB: 0x004f0cf0
void UIItemRoundedRect_SetAlphaMod(UIItem* item, float alpha)
{
    UIItemRectRunData* run = static_cast<UIItemRoundedRect*>(item)->runRect;
    if (run != nullptr) {
        run->alphaMod = alpha;
    }
}

// Retail: 0x004ef4c0 | PDB: 0x004f0ce0
UIAnimRun* UIItemRoundedRect_GetAnimRun(UIItem* item)
{
    UIItemRectRunData* run = static_cast<UIItemRoundedRect*>(item)->runRect;
    return (run != nullptr) ? &run->animRun : nullptr;
}

// Retail: 0x004eee20 (ICF with UIItemRect_GetAnimGroupSets) | PDB: 0x004f0640
UIAnimGroupSets* UIItemRoundedRect_GetAnimGroupSets(UIItem* item)
{
    return static_cast<UIItemRoundedRect*>(item)->style->animGroup;
}

// Retail: 0x004ef4e0 | PDB: 0x004f0d10
void UIItemRoundedRect::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_RoundedRectFnTable);
}

// Retail: 0x004ef4f0 | PDB: 0x004f0d20
void UIItemRoundedRect::DrawRoundedRect(uint32_t drawFlags, float cx, float cy, float z,
                                        int32_t texID, float rx, float ry, uint32_t color,
                                        float cu, float cv, float urx, float ury,
                                        float dirX, float dirY)
{
    RRectVertex verts[36] = {};
    int triCount = static_cast<int>(roundTriCount);
    float fTriCount = static_cast<float>(triCount);
    float dAngle = kHalfPi / fTriCount;
    float angle = 0.0f;
    int vertCount = 0;

    for (int i = 0; i < triCount && vertCount < 36; ++i) {
        float invTriCount = 1.0f / fTriCount;
        int rem = triCount - i;

        RRectVertex& v0 = verts[vertCount++];
        v0.x = cx;
        v0.y = cy;
        v0.z = z;
        v0.color = color;
        v0.u = cu;
        v0.v = cv;

        float r1 = static_cast<float>(rem) * invTriCount * rx
                 + static_cast<float>(i) * invTriCount * ry;
        float cosA = std::cos(angle);
        float sinA = std::sin(angle);

        RRectVertex& v1 = verts[vertCount++];
        v1.x = cx + r1 * cosA * dirX;
        v1.y = cy + r1 * sinA * dirY;
        v1.z = z;
        v1.color = color;
        v1.u = cu + cosA * urx;
        v1.v = cv + sinA * ury;

        angle += dAngle;

        float r2 = static_cast<float>(rem - 1) * invTriCount * rx
                 + static_cast<float>(i + 1) * invTriCount * ry;
        float cosB = std::cos(angle);
        float sinB = std::sin(angle);

        RRectVertex& v2 = verts[vertCount++];
        v2.x = cx + r2 * cosB * dirX;
        v2.y = cy + r2 * sinB * dirY;
        v2.z = z;
        v2.color = color;
        v2.u = cu + cosB * urx;
        v2.v = cv + sinB * ury;
    }

    Call_RND_DrawTriangles(drawFlags, texID, verts, vertCount / 3);
}

// Retail: 0x004ef780 | PDB: 0x004f0fb0
void UIItemRoundedRect::DrawRect(UIDrawInfo* drawInfo)
{
    const float* fadeAlphas = reinterpret_cast<const float*>(kAddr_FadeGroupAlphas);
    float alpha = fadeAlphas[fadeGroupID] * runRect->alphaMod;
    if (fadeGroupID2 != 0) {
        float a2 = fadeAlphas[fadeGroupID2] * runRect->alphaMod;
        if (a2 > alpha) {
            alpha = a2;
        }
    }
    if (alpha == 0.0f) {
        return;
    }

    float sx = 1.0f;
    float sy = 1.0f;
    float sz = 1.0f;
    if ((itemFlags & 0x0080u) == 0) {
        Call_UIDrawInfo_GetScaleXYZ(drawInfo, &sx, &sy, &sz);
        if (sx <= 0.0f || sy <= 0.0f) {
            return;
        }
    }

    float ax = anchorX;
    float ay = anchorY;
    float az = static_cast<float>(anchorZ);
    Call_UIItem_GetAnchor(this, &ax, &ay, drawInfo);

    if ((itemFlags & 0x0100u) == 0) {
        Call_UIDrawInfo_GetTransXYZ(drawInfo, &ax, &ay, &az);
    }

    float z = az * sz + Call_UIScreen_GetBaseZ();
    float w = width;
    float h = height;
    float rw = rwidth * 2.0f;
    float rh = rheight * 2.0f;

    if (w > 1.4f) {
        w *= (1.0f / 512.0f);
    }
    if (h > 1.4f) {
        h *= (1.0f / 448.0f);
    }

    if (regHeightAdjustID >= 0) {
        float* adj = Call_UIScreen_GetRegHeightAdjust(regHeightAdjustID);
        if (adj != nullptr) {
            if ((rectFlags & 0x2000u) == 0) {
                h += *adj;
            } else {
                ay += *adj;
            }
        }
    }

    w *= sx;
    rw *= sx;
    h *= sy;
    rh *= sy;

    if (Call_IsWidescreen()) {
        if ((rectFlags & 0x8000u) == 0) {
            float scaleX = *reinterpret_cast<float*>(kAddr_ScreenScaleX);
            float scaleY = *reinterpret_cast<float*>(kAddr_ScreenScaleY);
            if ((rectFlags & 0x4000u) == 0) {
                ax = (ax - 0.5f) * scaleX + 0.5f;
                ay = (ay - 0.5f) * scaleY + 0.5f;
            }
            w *= scaleX;
            h *= scaleY;
            rw *= scaleX;
            rh *= scaleY;
        }
        ax += wideXOffset;
    }

    if (alignHorz == 1) {
        ax -= w * 0.5f;
    } else if (alignHorz == 2) {
        ax -= w;
    }

    if (alignVert == 1) {
        ay -= h * 0.5f;
    } else if (alignVert == 2) {
        ay -= h;
    }

    float x2 = (ax + w) * 2.0f - 1.0f;
    float y2 = (ay + h) * 2.0f - 1.0f;
    float x1 = ax * 2.0f - 1.0f;
    float y1 = ay * 2.0f - 1.0f;

    bool applyColorAnim = ((itemFlags & 0x0200u) != 0x0200u);
    uint32_t col = Call_UIDrawInfo_GetDrawColor(drawInfo, runRect->currColor, alpha, applyColorAnim);
    if ((col & 0xff000000u) == 0) {
        return;
    }

    uint32_t drawFlags = ((col & 0xff000000u) == 0x80000000u) ? 0x0c00u : 0x0c02u;

    float urx = (w > 0.0f) ? (rw / (w * 2.0f)) : 0.0f;
    float ury = (h > 0.0f) ? (rh / (h * 2.0f)) : 0.0f;

    bool flatBottom = ((rectFlags >> 12) & 1u) != 0;
    int32_t tex = textureID;

    float innerLeft  = x1 + rw;
    float innerRight = x2 - rw;
    float innerTop   = y1 + rh;
    float innerBot   = flatBottom ? y2 : (y2 - rh);
    float innerBotV  = flatBottom ? bottomRightV : (bottomRightV - ury);

    // Center quad
    RRectVertex verts[4] = {};
    verts[0].x = innerLeft;  verts[0].y = y1; verts[0].z = z; verts[0].color = col; verts[0].u = topLeftU + urx;     verts[0].v = topLeftV;
    verts[1].x = innerRight; verts[1].y = y1; verts[1].z = z; verts[1].color = col; verts[1].u = bottomRightU - urx; verts[1].v = topLeftV;
    verts[2].x = innerLeft;  verts[2].y = y2; verts[2].z = z; verts[2].color = col; verts[2].u = topLeftU + urx;     verts[2].v = bottomRightV;
    verts[3].x = innerRight; verts[3].y = y2; verts[3].z = z; verts[3].color = col; verts[3].u = bottomRightU - urx; verts[3].v = bottomRightV;
    Call_RND_DrawQuad(drawFlags, tex, verts, 1);

    // Left strip
    verts[0].x = x1;        verts[0].y = innerTop; verts[0].u = topLeftU;       verts[0].v = topLeftV + ury;
    verts[1].x = innerLeft; verts[1].y = innerTop; verts[1].u = topLeftU + urx; verts[1].v = topLeftV + ury;
    verts[2].x = x1;        verts[2].y = innerBot; verts[2].u = topLeftU;       verts[2].v = innerBotV;
    verts[3].x = innerLeft; verts[3].y = innerBot; verts[3].u = topLeftU + urx; verts[3].v = innerBotV;
    Call_RND_DrawQuad(drawFlags, tex, verts, 1);

    // Right strip
    verts[0].x = innerRight; verts[0].y = innerTop; verts[0].u = bottomRightU - urx; verts[0].v = topLeftV + ury;
    verts[1].x = x2;         verts[1].y = innerTop; verts[1].u = bottomRightU;       verts[1].v = topLeftV + ury;
    verts[2].x = innerRight; verts[2].y = innerBot; verts[2].u = bottomRightU - urx; verts[2].v = innerBotV;
    verts[3].x = x2;         verts[3].y = innerBot; verts[3].u = bottomRightU;       verts[3].v = innerBotV;
    Call_RND_DrawQuad(drawFlags, tex, verts, 1);

    // Rounded corners: BR, TL, BL, TR
    if (!flatBottom) {
        DrawRoundedRect(drawFlags, innerRight, y2 - rh, z, tex, rw, rh, col,
                        bottomRightU - urx, bottomRightV - ury, urx, ury, 1.0f, 1.0f);
    }

    DrawRoundedRect(drawFlags, innerLeft, innerTop, z, tex, rw, rh, col,
                    topLeftU + urx, topLeftV + ury, -urx, -ury, -1.0f, -1.0f);

    if (!flatBottom) {
        DrawRoundedRect(drawFlags, innerLeft, y2 - rh, z, tex, rw, rh, col,
                        topLeftU + urx, bottomRightV - ury, -urx, ury, -1.0f, 1.0f);
    }

    DrawRoundedRect(drawFlags, innerRight, innerTop, z, tex, rw, rh, col,
                    bottomRightU - urx, topLeftV + ury, urx, -ury, 1.0f, -1.0f);
}

// Retail: 0x004eff00 | PDB: 0x004f1730
void UIItemRoundedRect_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemRoundedRect* rect = static_cast<UIItemRoundedRect*>(item);
    if ((rect->itemFlags & 0x8000u) != 0) {
        return;
    }

    Call_UIAnimRun_PushToDrawInfo(&rect->runRect->animRun, drawInfo, 1);
    rect->DrawRect(drawInfo);
    Call_UIAnimRun_PopFromDrawInfo(&rect->runRect->animRun, drawInfo);
}
