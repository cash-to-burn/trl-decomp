// ============================================================================
// game/menu/UIItemText.cpp — Retail-verified decompilation of
// game/menu/UIItemText.obj
// Retail trl.exe range: 0x004f1170..0x004f2330 (26 live functions:
//   13 UIItemStaticText + 6 UIItemEditText + 7 UIItemDynamicText)
// PDB module: game/menu/UIItemText.obj (tr7.pdb delta -0x1830)
// ============================================================================

#include "game/menu/UIItemText.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr uintptr_t kAddr_StaticTextFnTable  = 0x00f16bac;
constexpr uintptr_t kAddr_EditTextFnTable    = 0x00f16be8;
constexpr uintptr_t kAddr_DynamicTextFnTable = 0x00f16c24;
constexpr uintptr_t kAddr_FadeGroupAlphas    = 0x011136f8; // float[]
constexpr uintptr_t kAddr_RegHeights         = 0x01113808; // float[24]
constexpr uintptr_t kAddr_MemMgrInitFlag     = 0x01159cf4; // uint8_t
constexpr uintptr_t kAddr_MemMgrInstance     = 0x01159cfc; // Allocator*

struct TextInitInfo {
    uint32_t field00;
    uint32_t field04;
    void*    textPtr;
};

struct TextDrawInfoHeader {
    float anchorX;
    float anchorY;
    float maxAnchorY;
};

struct TextPos4 {
    float x;
    float y;
    float z;
    float w;
};

inline bool Call_IsWidescreen()
{
    return reinterpret_cast<bool (*)()>(0x0040c6b0)();
}

inline void Call_FONT_SetScale(float sx, float sy)
{
    reinterpret_cast<void (*)(float, float)>(0x00431510)(sx, sy);
}

inline void Call_SetGameValue(int valueType, float value, bool apply)
{
    reinterpret_cast<void (*)(int, float, bool)>(0x00452570)(valueType, value, apply);
}

inline float Call_GetGameValue(int valueType)
{
    return reinterpret_cast<float (*)(int)>(0x004525b0)(valueType);
}

inline int16_t Call_GetGameTextID(int gameTextId)
{
    return reinterpret_cast<int16_t (*)(int)>(0x004525e0)(gameTextId);
}

inline const char* Call_localstr_get(int strId)
{
    return reinterpret_cast<const char* (*)(int)>(0x004e4050)(strId);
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

inline bool Call_UIAnimRun_HaveAnim(UIAnimRun* run)
{
    using Fn = bool (__thiscall*)(UIAnimRun*);
    return reinterpret_cast<Fn>(0x004e87e0)(run);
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

inline bool Call_UIItem_GetAnchor(UIItem* item, float* ioX, float* ioY, UIDrawInfo* drawInfo)
{
    using Fn = bool (__thiscall*)(UIItem*, float*, float*, UIDrawInfo*);
    return reinterpret_cast<Fn>(0x004ebb60)(item, ioX, ioY, drawInfo);
}

inline void* Call_UIMemoryManager_Alloc(int size, int alignMode)
{
    return reinterpret_cast<void* (*)(int, int)>(0x004f3520)(size, alignMode);
}

inline bool Call_UIMemoryManager_IsHeapAlloc(void* ptr)
{
    return reinterpret_cast<bool (*)(void*)>(0x004f35f0)(ptr);
}

inline float Call_UIScreen_GetBaseZ()
{
    return reinterpret_cast<float (*)()>(0x004f7030)();
}

inline int Call_UIScreen_GetState()
{
    return reinterpret_cast<int (*)()>(0x004f7140)();
}

inline void Call_UIScreen_RegisterData(int regId, void* dataPtr)
{
    reinterpret_cast<void (*)(int, void*)>(0x004f7570)(regId, dataPtr);
}

inline void* Call_UIScreen_GetRegData(int regId)
{
    return reinterpret_cast<void* (*)(int)>(0x004f7590)(regId);
}

inline void Call_SecondsToHoursMinsSecs(int totalSec, int* outH, int* outM, int* outS)
{
    reinterpret_cast<void (*)(int, int*, int*, int*)>(0x004f8a30)(totalSec, outH, outM, outS);
}

inline float Call_UIText_Draw(const char* text, const TextPos4* pos, const UIStyleText* style, bool wideScale)
{
    return reinterpret_cast<float (*)(const char*, const TextPos4*, const UIStyleText*, bool)>(0x004f8c70)(
        text, pos, style, wideScale);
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

inline UIAnimGroupSets* Call_ItemVtable_GetAnimGroupSets(UIItem* item)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    return reinterpret_cast<UIAnimGroupSets* (*)(UIItem*)>(vt[0x28 / 4])(item);
}

inline void DrawTextCommon(UIItemStaticText* self, UIDrawInfo* drawInfo, const char* textStr)
{
    float ax = self->anchorX;
    float ay = self->anchorY;
    float az = 17.0f; // 0x41880000
    float sx = 1.0f;
    float sy = 1.0f;
    float sz = 1.0f;

    if ((self->itemFlags & 0x0080u) == 0) {
        Call_UIDrawInfo_GetScaleXYZ(drawInfo, &sx, &sy, &sz);
        if (sx <= 0.0f || sy <= 0.0f) {
            return;
        }
    }

    Call_FONT_SetScale(sx, sy);

    bool usedDrawAnchor = Call_UIItem_GetAnchor(self, &ax, &ay, drawInfo);
    float rawAy = ay;

    if (Call_IsWidescreen()) {
        ax += self->wideXOffset;
    }

    if ((self->itemFlags & 0x0100u) == 0) {
        Call_UIDrawInfo_GetTransXYZ(drawInfo, &ax, &ay, &az);
    }

    az *= sz;

    bool isHeightConsumer = false;
    if (self->registerHeight >= 0 && (self->textFlags & 0x4000u) != 0) {
        isHeightConsumer = true;
        float* adj = reinterpret_cast<float*>(Call_UIScreen_GetRegData(self->registerHeight));
        if (adj != nullptr) {
            ay += *adj;
        }
    }

    float z = az + Call_UIScreen_GetBaseZ();
    TextPos4 pos = { ax, ay, z, 0.0f };
    UIStyleText styleCopy = *self->style;

    const float* fadeAlphas = reinterpret_cast<const float*>(kAddr_FadeGroupAlphas);
    float alpha = fadeAlphas[self->fadeGroupID];
    if (self->fadeGroupID2 != 0) {
        float a2 = fadeAlphas[self->fadeGroupID2];
        if (a2 > alpha) {
            alpha = a2;
        }
    }

    UIItemStaticTextRun* run = self->runText;
    if (run != nullptr) {
        alpha *= run->alphaMod;
    }

    bool applyColorAnim = ((self->itemFlags & 0x0200u) != 0x0200u);
    styleCopy.color = Call_UIDrawInfo_GetDrawColor(drawInfo, run->currColor, alpha, applyColorAnim);

    bool wideScale = ((self->textFlags & 0x8000u) == 0);
    float endY = Call_UIText_Draw(textStr, &pos, &styleCopy, wideScale);

    if (!isHeightConsumer && self->registerHeight >= 0 && self->registerHeight < 24) {
        float* regHeights = reinterpret_cast<float*>(kAddr_RegHeights);
        regHeights[self->registerHeight] = endY - ay;
        Call_UIScreen_RegisterData(self->registerHeight, &regHeights[self->registerHeight]);
    }

    if (usedDrawAnchor && (self->itemFlags & 0x0040u) != 0) {
        TextDrawInfoHeader* hdr = reinterpret_cast<TextDrawInfoHeader*>(drawInfo);
        float newMaxY = (endY - ay) + rawAy;
        if (newMaxY > hdr->maxAnchorY) {
            hdr->maxAnchorY = newMaxY;
        }
    }

    Call_FONT_SetScale(1.0f, 1.0f);
}

} // namespace

// ============================================================================
// UIItemStaticText
// ============================================================================

// Retail: 0x004f1170 | PDB: 0x004f29a0
bool UIItemStaticText_Init(UIItem* item, UIInitInfo* initInfo)
{
    (void)initInfo;
    UIItemStaticText* text = static_cast<UIItemStaticText*>(item);
    if (text->runText != nullptr) {
        ++text->runText->refCount;
        return true;
    }

    if (text->registerHeight >= 0 && text->registerHeight < 24) {
        float* regHeights = reinterpret_cast<float*>(kAddr_RegHeights);
        regHeights[text->registerHeight] = 0.0f;
        Call_UIScreen_RegisterData(text->registerHeight, &regHeights[text->registerHeight]);
    }

    UIAnimGroupSets* groupSets = Call_ItemVtable_GetAnimGroupSets(item);
    int maxSounds = (groupSets != nullptr) ? Call_UIAnimGroupSets_MaxPlayedSounds(groupSets) : 0;

    UIItemStaticTextRun* run = reinterpret_cast<UIItemStaticTextRun*>(
        Call_UIMemoryManager_Alloc(maxSounds * 4 + 0x1c, 2));
    text->runText = run;
    if (run == nullptr) {
        return false;
    }

    run->text = nullptr;
    text->runText->animRun.soundCount = maxSounds;
    Call_UIAnimRun_ClearAnimation(&text->runText->animRun);
    text->runText->alphaMod = 1.0f;
    text->runText->refCount = 1;

    if (text->style == nullptr) {
        return false;
    }

    text->runText->currColor = text->style->color;
    return true;
}

// Retail: 0x004f1230 | PDB: 0x004f2a60
void UIItemStaticText_Destroy(UIItem* item)
{
    UIItemStaticText* text = static_cast<UIItemStaticText*>(item);
    UIItemStaticTextRun* run = text->runText;
    if (run == nullptr) {
        return;
    }

    if (run->refCount > 0) {
        --run->refCount;
    }

    if (text->runText->refCount == 0) {
        if (Call_UIMemoryManager_IsHeapAlloc(text->runText)) {
            Call_MemMgr_Free(text->runText);
        }
        text->runText = nullptr;
    }
}

// Retail: 0x004f1290 | PDB: 0x004f2ac0
void UIItemStaticText_SetAlphaMod(UIItem* item, float alpha)
{
    UIItemStaticTextRun* run = static_cast<UIItemStaticText*>(item)->runText;
    if (run != nullptr) {
        run->alphaMod = alpha;
    }
}

// Retail: 0x004f12b0 | PDB: 0x004f2ae0
UIAnimRun* UIItemStaticText_GetAnimRun(UIItem* item)
{
    UIItemStaticTextRun* run = static_cast<UIItemStaticText*>(item)->runText;
    return (run != nullptr) ? &run->animRun : nullptr;
}

// Retail: 0x004f12d0 | PDB: 0x004f2b00
UIAnimGroupSets* UIItemStaticText_GetAnimGroupSets(UIItem* item)
{
    return static_cast<UIItemStaticText*>(item)->style->animGroup;
}

// Retail: 0x004f12e0 | PDB: 0x004f2b10
void UIItemStaticText::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_StaticTextFnTable);
}

// Retail: 0x004f12f0 | PDB: 0x004f2b20
void UIItemStaticText::SetColor(uint32_t color)
{
    if (runText != nullptr) {
        runText->currColor = color;
    }
}

// Retail: 0x004f1310 | PDB: 0x004f2b40
void UIItemStaticText::ResetColor()
{
    if (runText != nullptr) {
        runText->currColor = style->color;
    }
}

// Retail: 0x004f1330 | PDB: 0x004f2b60
void UIItemStaticText::DrawTextA(UIDrawInfo* drawInfo)
{
    const char* str = runText->text;
    if (str == nullptr) {
        str = Call_localstr_get(textID);
    }
    DrawTextCommon(this, drawInfo, str);
}

// Retail: 0x004f20f0 | PDB: 0x004f3920
void UIItemStaticText::NoDrawTextUpdateAnim(UIDrawInfo* drawInfo)
{
    if ((itemFlags & 0x8000u) == 0 && Call_UIAnimRun_HaveAnim(&runText->animRun)) {
        Call_UIAnimRun_PushToDrawInfo(&runText->animRun, drawInfo, 1);
        Call_UIAnimRun_PopFromDrawInfo(&runText->animRun, drawInfo);
    }
}

// Retail: 0x004f2130 | PDB: 0x004f3960
void UIItemStaticText_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemStaticText* text = static_cast<UIItemStaticText*>(item);
    if ((text->itemFlags & 0x8000u) != 0) {
        return;
    }

    Call_UIAnimRun_PushToDrawInfo(&text->runText->animRun, drawInfo, 1);
    text->DrawTextA(drawInfo);
    Call_UIAnimRun_PopFromDrawInfo(&text->runText->animRun, drawInfo);
}

// Retail: 0x004f2170 | PDB: 0x004f39a0
void UIItemStaticText_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) != 0) {
        return;
    }
    UIItemStaticTextRun* run = static_cast<UIItemStaticText*>(item)->runText;
    if (run != nullptr) {
        run->currColor = color;
    }
}

// Retail: 0x004f2190 | PDB: 0x004f39c0
void UIItemStaticText_ResetColor(UIItem* item)
{
    UIItemStaticText* text = static_cast<UIItemStaticText*>(item);
    if (text->runText != nullptr) {
        text->runText->currColor = text->style->color;
    }
}

// ============================================================================
// UIItemEditText
// ============================================================================

// Retail: 0x004f1600 | PDB: 0x004f2e30
void UIItemEditText::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_EditTextFnTable);
}

// Retail: 0x004f1610 | PDB: 0x004f2e40
void UIItemEditText::UpdateText()
{
    float val = Call_GetGameValue(gameValue);
    int32_t maxLen = allocTextSize;

    if ((editTextFlags & 0x2000u) != 0) {
        float range = maxValue - minValue;
        val -= minValue;
        if (range > 0.0f) {
            val = (val * 100.0f) / range;
        }
    }

    const char* fmt = runText->text;
    if (fmt == nullptr) {
        fmt = Call_localstr_get(textID);
    }

    char buf[400];
    if ((editTextFlags & 0x8000u) != 0) {
        int h = 0, m = 0, s = 0;
        Call_SecondsToHoursMinsSecs(static_cast<int>(val + 0.5f), &h, &m, &s);
        std::sprintf(buf, fmt, h, m, s);
    } else if ((editTextFlags & 0x4000u) != 0) {
        int h = 0, m = 0, s = 0;
        Call_SecondsToHoursMinsSecs(static_cast<int>(val + 0.5f), &h, &m, &s);
        std::sprintf(buf, fmt, m, s);
    } else {
        std::sprintf(buf, fmt, static_cast<double>(val));
    }

    if (static_cast<int32_t>(std::strlen(buf)) < maxLen) {
        std::strcpy(allocText, buf);
    } else if (maxLen != 0) {
        std::strncpy(allocText, "ERROR OOM", static_cast<size_t>(maxLen - 1));
        allocText[maxLen - 1] = '\0';
    }
}

// Retail: 0x004f1820 | PDB: 0x004f3050
void UIItemEditText::DrawTextA(UIDrawInfo* drawInfo)
{
    UpdateText();
    DrawTextCommon(this, drawInfo, allocText);
}

// Retail: 0x004f21b0 | PDB: 0x004f39e0
bool UIItemEditText_Init(UIItem* item, UIInitInfo* initInfo)
{
    UIItemEditText* text = static_cast<UIItemEditText*>(item);
    if (text->runText != nullptr) {
        ++text->runText->refCount;
        return true;
    }

    if (!UIItemStaticText_Init(item, initInfo)) {
        return false;
    }

    const char* fmt = text->runText->text;
    if (fmt == nullptr) {
        fmt = Call_localstr_get(text->textID);
    }

    int32_t len = static_cast<int32_t>(std::strlen(fmt)) + 16;
    if (len >= 0x190) {
        return false;
    }

    text->allocTextSize = len;
    text->allocText = reinterpret_cast<char*>(Call_UIMemoryManager_Alloc(len, 2));
    if (text->allocText == nullptr) {
        return false;
    }

    text->UpdateText();
    return true;
}

// Retail: 0x004f2230 | PDB: 0x004f3a60
int UIItemEditText_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    (void)menu;
    UIItemEditText* text = static_cast<UIItemEditText*>(item);
    if ((text->itemFlags & 0x2000u) == 0 && (ctrl == 3 || ctrl == 4)) {
        (void)Call_GetGameValue(text->gameValue);
        Call_SetGameValue(text->gameValue, text->maxValue, true);
        return ctrl;
    }
    return 0;
}

// Retail: 0x004f2280 | PDB: 0x004f3ab0
void UIItemEditText_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemEditText* text = static_cast<UIItemEditText*>(item);
    if ((text->itemFlags & 0x8000u) != 0) {
        return;
    }

    Call_UIAnimRun_PushToDrawInfo(&text->runText->animRun, drawInfo, 1);
    text->DrawTextA(drawInfo);
    Call_UIAnimRun_PopFromDrawInfo(&text->runText->animRun, drawInfo);
}

// ============================================================================
// UIItemDynamicText
// ============================================================================

// Retail: 0x004f1ae0 | PDB: 0x004f3310
bool UIItemDynamicText_Init(UIItem* item, UIInitInfo* initInfo)
{
    UIItemDynamicText* text = static_cast<UIItemDynamicText*>(item);
    if (text->runText != nullptr) {
        ++text->runText->refCount;
        return true;
    }

    if (!UIItemStaticText_Init(item, initInfo)) {
        return false;
    }

    const TextInitInfo* info = reinterpret_cast<const TextInitInfo*>(initInfo);

    if (text->dontFormatOrAllocate != 0) {
        text->allocTextSize = 0;
        text->usedAllocTextSize = 0;

        if (text->gameTextID != 0) {
            int16_t strId = Call_GetGameTextID(text->gameTextID);
            if (strId != 0) {
                text->allocText = const_cast<char*>(Call_localstr_get(Call_GetGameTextID(text->gameTextID)));
            } else {
                text->allocText = const_cast<char*>(Call_localstr_get(text->textID));
            }
            return true;
        }

        if (text->registeredDataID >= 0) {
            text->allocText = reinterpret_cast<char*>(Call_UIScreen_GetRegData(text->registeredDataID));
            return true;
        }

        const char* src = (info != nullptr && info->textPtr != nullptr)
            ? reinterpret_cast<const char*>(info->textPtr)
            : Call_localstr_get(text->textID);
        text->allocText = const_cast<char*>(src);
        return true;
    }

    const char* fmt = text->runText->text;
    if (fmt == nullptr) {
        fmt = Call_localstr_get(text->textID);
    }

    const char* src = nullptr;
    if (text->gameTextID != 0) {
        src = Call_localstr_get(Call_GetGameTextID(text->gameTextID));
    } else if (text->registeredDataID >= 0) {
        src = reinterpret_cast<const char*>(Call_UIScreen_GetRegData(text->registeredDataID));
    } else {
        src = reinterpret_cast<const char*>(info->textPtr);
    }

    char buf[256];
    std::sprintf(buf, fmt, src);
    int len = static_cast<int>(std::strlen(buf));

    if (text->allocTextSize == 0) {
        text->allocTextSize = static_cast<int16_t>(len + 1);
        text->usedAllocTextSize = 0;
    } else {
        text->usedAllocTextSize = 1;
    }

    if (text->allocTextSize >= 0x100) {
        return false;
    }

    text->allocText = reinterpret_cast<char*>(Call_UIMemoryManager_Alloc(text->allocTextSize, 2));
    if (text->allocText == nullptr) {
        text->allocTextSize = 0;
        text->allocText = nullptr;
        return false;
    }

    std::strcpy(text->allocText, buf);
    return true;
}

// Retail: 0x004f1cb0 | PDB: 0x004f34e0
void UIItemDynamicText_Destroy(UIItem* item)
{
    UIItemDynamicText* text = static_cast<UIItemDynamicText*>(item);
    UIItemStaticText_Destroy(item);

    if (text->usedAllocTextSize == 0) {
        text->allocTextSize = 0;
        return;
    }

    if (Call_UIMemoryManager_IsHeapAlloc(text->allocText)) {
        Call_MemMgr_Free(text->allocText);
        text->allocText = nullptr;
    }
}

// Retail: 0x004f1d10 | PDB: 0x004f3540
void UIItemDynamicText::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_DynamicTextFnTable);
}

// Retail: 0x004f1d20 | PDB: 0x004f3550
int UIItemDynamicText::ProcessText(UIMenu* menu, int ctrl)
{
    (void)menu;
    (void)ctrl;

    if (dontFormatOrAllocate != 0) {
        if (gameTextID != 0) {
            int16_t strId = Call_GetGameTextID(gameTextID);
            if (strId != 0) {
                allocText = const_cast<char*>(Call_localstr_get(strId));
            } else {
                allocText = const_cast<char*>(Call_localstr_get(textID));
            }
            return 0;
        }
        if (registeredDataID >= 0) {
            allocText = reinterpret_cast<char*>(Call_UIScreen_GetRegData(registeredDataID));
        }
        return 0;
    }

    const char* src = nullptr;
    if (gameTextID != 0) {
        src = Call_localstr_get(Call_GetGameTextID(gameTextID));
    } else if (registeredDataID >= 0) {
        src = reinterpret_cast<const char*>(Call_UIScreen_GetRegData(registeredDataID));
    } else {
        return 0;
    }

    const char* fmt = runText->text;
    if (fmt == nullptr) {
        fmt = Call_localstr_get(textID);
    }

    if (src != nullptr &&
        static_cast<int>(std::strlen(src) + std::strlen(fmt)) < static_cast<int>(allocTextSize)) {
        std::sprintf(allocText, fmt, src);
    }

    return 0;
}

// Retail: 0x004f1e30 | PDB: 0x004f3660
void UIItemDynamicText::DrawTextA(UIDrawInfo* drawInfo)
{
    DrawTextCommon(this, drawInfo, allocText);
}

// Retail: 0x004f20f0 (ICF with UIItemStaticText::NoDrawTextUpdateAnim) | PDB: 0x004f3920
void UIItemDynamicText::NoDrawTextUpdateAnim(UIDrawInfo* drawInfo)
{
    UIItemStaticText::NoDrawTextUpdateAnim(drawInfo);
}

// Retail: 0x004f22c0 | PDB: 0x004f3af0
int UIItemDynamicText_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    return static_cast<UIItemDynamicText*>(item)->ProcessText(menu, ctrl);
}

// Retail: 0x004f22e0 | PDB: 0x004f3b10
void UIItemDynamicText_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemDynamicText* text = static_cast<UIItemDynamicText*>(item);
    if ((text->itemFlags & 0x8000u) != 0) {
        return;
    }

    if (Call_UIScreen_GetState() == 2) {
        text->ProcessText(nullptr, 0);
    }

    if (text->allocText != nullptr) {
        Call_UIAnimRun_PushToDrawInfo(&text->runText->animRun, drawInfo, 1);
        text->DrawTextA(drawInfo);
        Call_UIAnimRun_PopFromDrawInfo(&text->runText->animRun, drawInfo);
    }
}
