// ============================================================================
// game/menu/UIItemRRectOutline.cpp — Retail-verified decompilation of
// game/menu/UIItemRRectOutline.obj
// Retail trl.exe range: 0x004eff40..0x004f0dd4 (11 live functions)
// PDB module: game/menu/UIItemRRectOutline.obj (tr7.pdb delta -0x1830)
// ============================================================================

#include "game/menu/UIItemRRectOutline.h"

#include <cmath>

namespace {

constexpr uintptr_t kAddr_RRectOutlineFnTable = 0x00f16b2c;
constexpr uintptr_t kAddr_ScreenScaleX        = 0x010fc860; // float
constexpr uintptr_t kAddr_ScreenScaleY        = 0x010fc864; // float
constexpr uintptr_t kAddr_FadeGroupAlphas     = 0x011136f8; // float[]

constexpr float kHalfPi      = 1.5707963705062866f; // 0x00f04424
constexpr float kFourThirds  = 1.3333332538604736f; // 0x00f04430

struct RRectOutlineVertex {
    float    x;
    float    y;
    float    z;
    uint32_t color;
    float    u;
    float    v;
    uint32_t pad0;
    uint32_t pad1;
};

static_assert(sizeof(RRectOutlineVertex) == 0x20, "RRectOutlineVertex size mismatch");

inline void Call_RND_DrawQuad(uint32_t flags, int32_t textureID, const RRectOutlineVertex* verts, int count)
{
    reinterpret_cast<void (*)(uint32_t, int32_t, const RRectOutlineVertex*, int)>(0x00406ae0)(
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

// Retail: 0x004eff40 | PDB: 0x004f1770
bool UIItemRRectOutline_Init(UIItem* item)
{
    UIItemRRectOutline* rect = static_cast<UIItemRRectOutline*>(item);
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

// Retail: 0x004effd0 | PDB: 0x004f1800
void UIItemRRectOutline_Destroy(UIItem* item)
{
    UIItemRRectOutline* rect = static_cast<UIItemRRectOutline*>(item);
    UIItemRectRunData* run = rect->runRect;

    if (run != nullptr) {
        --run->refCount;
        if (rect->runRect->refCount <= 0) {
            rect->runRect = nullptr;
        }
    }
}

// Retail: 0x004efff0 | PDB: 0x004f1820
void UIItemRRectOutline_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) != 0) {
        return;
    }
    UIItemRectRunData* run = static_cast<UIItemRRectOutline*>(item)->runRect;
    if (run != nullptr) {
        run->currColor = color;
    }
}

// Retail: 0x004f0010 | PDB: 0x004f1840
void UIItemRRectOutline_ResetColor(UIItem* item)
{
    UIItemRectRunData* run = static_cast<UIItemRRectOutline*>(item)->runRect;
    if (run != nullptr) {
        run->currColor = run->resetColor;
    }
}

// Retail: 0x004f0030 | PDB: 0x004f1860
void UIItemRRectOutline_SetAlphaMod(UIItem* item, float alpha)
{
    UIItemRectRunData* run = static_cast<UIItemRRectOutline*>(item)->runRect;
    if (run != nullptr) {
        run->alphaMod = alpha;
    }
}

// Retail: 0x004f0050 | PDB: 0x004f1880
UIAnimRun* UIItemRRectOutline_GetAnimRun(UIItem* item)
{
    UIItemRectRunData* run = static_cast<UIItemRRectOutline*>(item)->runRect;
    return (run != nullptr) ? &run->animRun : nullptr;
}

// Retail: 0x004f0070 | PDB: 0x004f18a0
UIAnimGroupSets* UIItemRRectOutline_GetAnimGroupSets(UIItem* item)
{
    return static_cast<UIItemRRectOutline*>(item)->style->animGroup;
}

// Retail: 0x004f0080 | PDB: 0x004f18b0
void UIItemRRectOutline::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_RRectOutlineFnTable);
}

// Retail: 0x004f0090 | PDB: 0x004f18c0
void UIItemRRectOutline::DrawRoundedRect(uint32_t drawFlags, float cx, float cy, float z,
                                         int32_t texID, float rx, float ry, uint32_t color,
                                         float thickY, float thickX, float cu, float cv,
                                         float urx, float ury, float uthickX, float uthickY,
                                         float dirX, float dirY)
{
    RRectOutlineVertex verts[48] = {};
    int quadCount = static_cast<int>(roundQuadCount);
    float fQuadCount = static_cast<float>(quadCount);
    float dAngle = kHalfPi / fQuadCount;
    float angle = 0.0f;
    float cosPrev = 1.0f;
    float sinPrev = 0.0f;
    int vertCount = 0;

    for (int i = 0; i < quadCount && vertCount < 48; ++i) {
        float invN = 1.0f / fQuadCount;
        int rem = quadCount - i;

        float remFrac = static_cast<float>(rem) * invN;
        float iFrac   = static_cast<float>(i) * invN;

        float rOuter1 = iFrac * ry + remFrac * rx;
        float rInner1 = rOuter1 - (iFrac * thickY + remFrac * thickX);

        float uShiftX = uthickX * dirX;
        float uShiftY = uthickY * dirY;

        RRectOutlineVertex& v0 = verts[vertCount++];
        v0.x = cx + cosPrev * rInner1 * dirX;
        v0.y = cy + sinPrev * rInner1 * dirY;
        v0.z = z;
        v0.color = color;
        v0.u = cu + cosPrev * urx - uShiftX;
        v0.v = cv + sinPrev * ury - uShiftY;

        float cosA = std::cos(angle);
        float sinA = std::sin(angle);

        RRectOutlineVertex& v1 = verts[vertCount++];
        v1.x = cx + rOuter1 * cosA * dirX;
        v1.y = cy + rOuter1 * sinA * dirY;
        v1.z = z;
        v1.color = color;
        v1.u = cu + cosA * urx;
        v1.v = cv + sinA * ury;

        angle += dAngle;

        float remFrac2 = static_cast<float>(rem - 1) * invN;
        float iFrac2   = static_cast<float>(i + 1) * invN;

        float rOuter2 = iFrac2 * ry + remFrac2 * rx;
        float rInner2 = rOuter2 - (iFrac2 * thickY + remFrac2 * thickX);

        cosPrev = std::cos(angle);
        sinPrev = std::sin(angle);

        float nextOuterU = cu + cosPrev * urx;
        float nextOuterV = cv + sinPrev * ury;

        RRectOutlineVertex& v2 = verts[vertCount++];
        v2.x = cx + cosPrev * rInner2 * dirX;
        v2.y = cy + sinPrev * rInner2 * dirY;
        v2.z = z;
        v2.color = color;
        v2.u = nextOuterU - uShiftX;
        v2.v = nextOuterV - uShiftY;

        RRectOutlineVertex& v3 = verts[vertCount++];
        v3.x = cx + rOuter2 * cosPrev * dirX;
        v3.y = cy + rOuter2 * sinPrev * dirY;
        v3.z = z;
        v3.color = color;
        v3.u = nextOuterU;
        v3.v = nextOuterV;
    }

    Call_RND_DrawQuad(drawFlags, texID, verts, vertCount / 4);
}

// Retail: 0x004f0440 | PDB: 0x004f1c70
void UIItemRRectOutline::DrawRect(UIDrawInfo* drawInfo)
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
    float thY = thickness;
    float thX = thickness;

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

    if (thY >= 1.0f) {
        thY *= (1.0f / 448.0f);
    } else {
        thY *= kFourThirds;
    }
    if (thX >= 1.0f) {
        thX *= (1.0f / 512.0f);
    }
    thY *= 2.0f;
    thX *= 2.0f;

    w  *= sx;
    rw *= sx;
    h  *= sy;
    rh *= sy;

    if (Call_IsWidescreen()) {
        if ((rectFlags & 0x8000u) == 0) {
            float scaleX = *reinterpret_cast<float*>(kAddr_ScreenScaleX);
            float scaleY = *reinterpret_cast<float*>(kAddr_ScreenScaleY);
            if ((rectFlags & 0x4000u) == 0) {
                ax = (ax - 0.5f) * scaleX + 0.5f;
                ay = (ay - 0.5f) * scaleY + 0.5f;
            }
            w  *= scaleX;
            h  *= scaleY;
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

    float urx  = (w > 0.0f) ? (rw  / (w * 2.0f)) : 0.0f;
    float ury  = (h > 0.0f) ? (rh  / (h * 2.0f)) : 0.0f;
    float uthX = (w > 0.0f) ? (thX / (w * 2.0f)) : 0.0f;
    float uthY = (h > 0.0f) ? (thY / (h * 2.0f)) : 0.0f;

    bool flatBottom = ((rectFlags >> 12) & 1u) != 0;
    int32_t tex = textureID;

    float innerLeft  = x1 + rw;
    float innerRight = x2 - rw;
    float innerTop   = y1 + rh;
    float innerBot   = flatBottom ? y2 : (y2 - rh);
    float innerBotV  = flatBottom ? bottomRightV : (bottomRightV - ury);

    // Top border quad
    RRectOutlineVertex verts[4] = {};
    verts[0].x = innerLeft;  verts[0].y = y1;       verts[0].z = z; verts[0].color = col; verts[0].u = topLeftU + urx;     verts[0].v = topLeftV;
    verts[1].x = innerRight; verts[1].y = y1;       verts[1].z = z; verts[1].color = col; verts[1].u = bottomRightU - urx; verts[1].v = topLeftV;
    verts[2].x = innerLeft;  verts[2].y = y1 + thY; verts[2].z = z; verts[2].color = col; verts[2].u = topLeftU + urx;     verts[2].v = topLeftV + uthY;
    verts[3].x = innerRight; verts[3].y = y1 + thY; verts[3].z = z; verts[3].color = col; verts[3].u = bottomRightU - urx; verts[3].v = topLeftV + uthY;
    Call_RND_DrawQuad(drawFlags, tex, verts, 1);

    // Bottom border quad
    verts[0].y = y2 - thY; verts[0].v = bottomRightV - uthY;
    verts[1].y = y2 - thY; verts[1].v = bottomRightV - uthY;
    verts[2].y = y2;       verts[2].v = bottomRightV;
    verts[3].y = y2;       verts[3].v = bottomRightV;
    if (flatBottom) {
        verts[0].x = x1 + thX; verts[0].u = topLeftU;
        verts[1].x = x2 - thX; verts[1].u = bottomRightU;
        verts[2].x = x1 + thX; verts[2].u = topLeftU;
        verts[3].x = x2 - thX; verts[3].u = bottomRightU;
    }
    Call_RND_DrawQuad(drawFlags, tex, verts, 1);

    // Left border quad
    verts[0].x = x1;       verts[0].y = innerTop; verts[0].u = topLeftU;        verts[0].v = topLeftV + ury;
    verts[1].x = x1 + thX; verts[1].y = innerTop; verts[1].u = topLeftU + uthX; verts[1].v = topLeftV + ury;
    verts[2].x = x1;       verts[2].y = innerBot; verts[2].u = topLeftU;        verts[2].v = innerBotV;
    verts[3].x = x1 + thX; verts[3].y = innerBot; verts[3].u = topLeftU + uthX; verts[3].v = innerBotV;
    Call_RND_DrawQuad(drawFlags, tex, verts, 1);

    // Right border quad
    verts[0].x = x2 - thX; verts[0].y = innerTop; verts[0].u = bottomRightU - uthX; verts[0].v = topLeftV + ury;
    verts[1].x = x2;       verts[1].y = innerTop; verts[1].u = bottomRightU;        verts[1].v = topLeftV + ury;
    verts[2].x = x2 - thX; verts[2].y = innerBot; verts[2].u = bottomRightU - uthX; verts[2].v = innerBotV;
    verts[3].x = x2;       verts[3].y = innerBot; verts[3].u = bottomRightU;        verts[3].v = innerBotV;
    Call_RND_DrawQuad(drawFlags, tex, verts, 1);

    // Rounded outline corners: BR, TL, BL, TR
    if (!flatBottom) {
        DrawRoundedRect(drawFlags, innerRight, y2 - rh, z, tex, rw, rh, col,
                        thY, thX, bottomRightU - urx, bottomRightV - ury,
                        urx, ury, uthX, uthY, 1.0f, 1.0f);
    }

    DrawRoundedRect(drawFlags, innerLeft, innerTop, z, tex, rw, rh, col,
                    thY, thX, topLeftU + urx, topLeftV + ury,
                    -urx, -ury, uthX, uthY, -1.0f, -1.0f);

    if (!flatBottom) {
        DrawRoundedRect(drawFlags, innerLeft, y2 - rh, z, tex, rw, rh, col,
                        thY, thX, topLeftU + urx, bottomRightV - ury,
                        -urx, ury, uthX, uthY, -1.0f, 1.0f);
    }

    DrawRoundedRect(drawFlags, innerRight, innerTop, z, tex, rw, rh, col,
                    thY, thX, bottomRightU - urx, topLeftV + ury,
                    urx, -ury, uthX, uthY, 1.0f, -1.0f);
}

// Retail: 0x004f0da0 | PDB: 0x004f25d0
void UIItemRRectOutline_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemRRectOutline* rect = static_cast<UIItemRRectOutline*>(item);
    if ((rect->itemFlags & 0x8000u) != 0) {
        return;
    }

    Call_UIAnimRun_PushToDrawInfo(&rect->runRect->animRun, drawInfo, 1);
    rect->DrawRect(drawInfo);
    Call_UIAnimRun_PopFromDrawInfo(&rect->runRect->animRun, drawInfo);
}
