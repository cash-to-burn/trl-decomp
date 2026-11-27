// ============================================================================
// game/menu/UIItemRect.cpp — Retail-verified decompilation of
// game/menu/UIItemRect.obj
// Retail trl.exe range: 0x004eece0..0x004ef3e6 (12 live functions,
//   2 ICF-shared with UIItemRoundedRect at 0x004ef4a0/0x004ef4c0)
// PDB module: game/menu/UIItemRect.obj (tr7.pdb delta -0x1830)
// ============================================================================

#include "game/menu/UIItemRect.h"

namespace {

constexpr uintptr_t kAddr_RectFnTable      = 0x00f16aac;
constexpr uintptr_t kAddr_FrameDeltaUsec   = 0x010e53c0; // uint32_t
constexpr uintptr_t kAddr_ScreenScaleX     = 0x010fc860; // float
constexpr uintptr_t kAddr_ScreenScaleY     = 0x010fc864; // float
constexpr uintptr_t kAddr_FadeGroupAlphas  = 0x011136f8; // float[]
constexpr uintptr_t kAddr_MemMgrInitFlag   = 0x01159cf4; // uint8_t
constexpr uintptr_t kAddr_MemMgrInstance   = 0x01159cfc; // Allocator*

struct RectQuadVertex {
    float    x;
    float    y;
    float    z;
    uint32_t color;
    float    u;
    float    v;
    uint32_t pad0;
    uint32_t pad1;
};

static_assert(sizeof(RectQuadVertex) == 0x20, "RectQuadVertex size mismatch");

inline void Call_RND_DrawQuad(uint32_t flags, int32_t textureID, const RectQuadVertex* verts, int count)
{
    reinterpret_cast<void (*)(uint32_t, int32_t, const RectQuadVertex*, int)>(0x00406ae0)(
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

inline bool Call_UIApplyHideFunction(uint16_t hideFnID, uint16_t gameValue, int32_t param,
                                     uint32_t invertFlag, int arg4, int arg5)
{
    return reinterpret_cast<bool (*)(uint32_t, uint32_t, int32_t, uint32_t, int, int)>(0x004ebd90)(
        hideFnID, gameValue, param, invertFlag, arg4, arg5);
}

inline void* Call_UIMemoryManager_Alloc(int size, int alignMode)
{
    return reinterpret_cast<void* (*)(int, int)>(0x004f3520)(size, alignMode);
}

inline bool Call_UIMemoryManager_IsHeapAlloc(void* ptr)
{
    return reinterpret_cast<bool (*)(void*)>(0x004f35f0)(ptr);
}

inline void Call_UIMenu_OnChangeSound(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3fb0)(menu);
}

inline float Call_UIScreen_GetBaseZ()
{
    return reinterpret_cast<float (*)()>(0x004f7030)();
}

inline float* Call_UIScreen_GetRegHeightAdjust(int regId)
{
    return reinterpret_cast<float* (*)(int)>(0x004f7590)(regId);
}

inline void Call_MemMgr_Free(void* ptr)
{
    if (*reinterpret_cast<uint8_t*>(kAddr_MemMgrInitFlag) == 0) {
        reinterpret_cast<void (*)()>(0x005d9a00)();
    }
    void* mgr = *reinterpret_cast<void**>(kAddr_MemMgrInstance);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using FreeFn = void (__thiscall*)(void*, void*);
    reinterpret_cast<FreeFn>(vtable[0x38 / 4])(mgr, ptr);
}

} // namespace

// Retail: 0x004eece0 | PDB: 0x004f0510
bool UIItemRect_Init(UIItem* item)
{
    UIItemRect* rect = static_cast<UIItemRect*>(item);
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
            rect->runRect->frameTimeRemaining = rect->textureAnimSpeed;
            rect->runRect->animRun.soundCount = maxSounds;
            Call_UIAnimRun_ClearAnimation(&rect->runRect->animRun);
            if (rect->textureAnimSpeed > 0.0f) {
                rect->textureIndex = 0;
            }
        }
    } else {
        ++run->refCount;
    }

    return rect->runRect != nullptr;
}

// Retail: 0x004eed90 | PDB: 0x004f05c0
void UIItemRect_Destroy(UIItem* item)
{
    UIItemRect* rect = static_cast<UIItemRect*>(item);
    UIItemRectRunData* run = rect->runRect;

    if (run != nullptr) {
        --run->refCount;
        if (rect->runRect->refCount <= 0) {
            if (Call_UIMemoryManager_IsHeapAlloc(rect->runRect)) {
                Call_MemMgr_Free(rect->runRect);
            }
            rect->runRect = nullptr;
        }
    }
}

// Retail: 0x004eede0 | PDB: 0x004f0cc0
void UIItemRect_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) != 0) {
        return;
    }
    UIItemRectRunData* run = static_cast<UIItemRect*>(item)->runRect;
    if (run != nullptr) {
        run->currColor = color;
    }
}

// Retail: 0x004eee00 | PDB: 0x004f0600
void UIItemRect_ResetColor(UIItem* item)
{
    UIItemRectRunData* run = static_cast<UIItemRect*>(item)->runRect;
    if (run != nullptr) {
        run->currColor = run->resetColor;
    }
}

// Retail: 0x004ef4a0 (ICF) | PDB: 0x004f0620
void UIItemRect_SetAlphaMod(UIItem* item, float alpha)
{
    UIItemRectRunData* run = static_cast<UIItemRect*>(item)->runRect;
    if (run != nullptr) {
        run->alphaMod = alpha;
    }
}

// Retail: 0x004ef4c0 (ICF) | PDB: 0x004f0610
UIAnimRun* UIItemRect_GetAnimRun(UIItem* item)
{
    UIItemRectRunData* run = static_cast<UIItemRect*>(item)->runRect;
    return (run != nullptr) ? &run->animRun : nullptr;
}

// Retail: 0x004eee20 | PDB: 0x004f0640
UIAnimGroupSets* UIItemRect_GetAnimGroupSets(UIItem* item)
{
    return static_cast<UIItemRect*>(item)->style->animGroup;
}

// Retail: 0x004eee30 | PDB: 0x004f0640
void UIItemRect::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_RectFnTable);
}

// Retail: 0x004eee40 | PDB: 0x004f0650
int UIItemRect::ProcessRect(UIMenu* menu, int ctrl)
{
    if (textureListCount <= 0) {
        return 0;
    }

    if (ctrl == 3) {
        --textureIndex;
        if (textureIndex < 0) {
            textureIndex = static_cast<int8_t>(textureListCount - 1);
        }
        if (menu != nullptr) {
            Call_UIMenu_OnChangeSound(menu);
        }
        return 3;
    }

    if (ctrl == 4) {
        if (textureIndex < 0) {
            textureIndex = 0;
        }
        ++textureIndex;
        if (textureIndex >= textureListCount) {
            textureIndex = 0;
        }
        if (menu != nullptr) {
            Call_UIMenu_OnChangeSound(menu);
        }
        return 4;
    }

    return 0;
}

// Retail: 0x004eeeb0 | PDB: 0x004f06c0
void UIItemRect::DrawRect(UIDrawInfo* drawInfo)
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
    h *= sy;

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

    RectQuadVertex verts[4] = {};
    verts[0].x = x1; verts[0].y = y1; verts[0].z = z; verts[0].color = col; verts[0].u = topLeftU;     verts[0].v = topLeftV;
    verts[1].x = x2; verts[1].y = y1; verts[1].z = z; verts[1].color = col; verts[1].u = bottomRightU; verts[1].v = topLeftV;
    verts[2].x = x1; verts[2].y = y2; verts[2].z = z; verts[2].color = col; verts[2].u = topLeftU;     verts[2].v = bottomRightV;
    verts[3].x = x2; verts[3].y = y2; verts[3].z = z; verts[3].color = col; verts[3].u = bottomRightU; verts[3].v = bottomRightV;

    uint32_t drawFlags = ((col & 0xff000000u) == 0x80000000u) ? 0x0c00u : 0x0c02u;

    if (textureListCount != 0 && textureAnimSpeed > 0.0f) {
        uint32_t deltaUsec = *reinterpret_cast<uint32_t*>(kAddr_FrameDeltaUsec);
        runRect->frameTimeRemaining -= static_cast<float>(deltaUsec) * 1.0e-6f;
        while (runRect->frameTimeRemaining <= 0.0f) {
            ++textureIndex;
            if (textureIndex >= textureListCount) {
                textureIndex = 0;
            }
            runRect->frameTimeRemaining += textureAnimSpeed;
        }
    }

    int32_t tex = 0;
    if (textureIndex >= 0 && textureIndex < textureListCount) {
        tex = TextureAnims()[textureIndex];
    } else if (textureID != 0) {
        tex = textureID;
    }

    Call_RND_DrawQuad(drawFlags, tex, verts, 1);
}

// Retail: 0x004ef350 | PDB: 0x004f0b60
void UIItemRect_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemRect* rect = static_cast<UIItemRect*>(item);
    if ((rect->itemFlags & 0x8000u) != 0) {
        return;
    }
    if (Call_UIApplyHideFunction(rect->hideFnID, rect->hideFnGameValue, rect->hideFnParam,
                                 (static_cast<uint32_t>(rect->itemFlags) >> 10) & 1u, 0, 0)) {
        return;
    }

    Call_UIAnimRun_PushToDrawInfo(&rect->runRect->animRun, drawInfo, 1);
    rect->DrawRect(drawInfo);
    Call_UIAnimRun_PopFromDrawInfo(&rect->runRect->animRun, drawInfo);
}

// Retail: 0x004ef3c0 | PDB: 0x004f0bd0
int UIItemRect_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    if ((ctrl == 3 || ctrl == 4) && (item->itemFlags & 0x8000u) == 0) {
        return static_cast<UIItemRect*>(item)->ProcessRect(menu, ctrl);
    }
    return 0;
}
