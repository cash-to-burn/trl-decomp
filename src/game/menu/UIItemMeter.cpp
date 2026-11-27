// ============================================================================
// game/menu/UIItemMeter.cpp — Retail-verified decompilation of
// game/menu/UIItemMeter.obj
// Retail trl.exe range: 0x004ed360..0x004ee154 (12 live functions:
//   UIMeterChangeAnim::Update + 11 UIItemMeter functions)
// PDB module: game/menu/UIItemMeter.obj (tr7.pdb delta -0x1840)
// ============================================================================

#include "game/menu/UIItemMeter.h"

#include <cstring>
#include <utility>

namespace {

constexpr uintptr_t kAddr_MeterFnTable     = 0x00f16a24;
constexpr uintptr_t kAddr_FrameDeltaUsec   = 0x010e53c0; // uint32_t
constexpr uintptr_t kAddr_ScreenScaleX     = 0x010fc860; // float
constexpr uintptr_t kAddr_ScreenScaleY     = 0x010fc864; // float
constexpr uintptr_t kAddr_FadeGroupAlphas  = 0x011136f8; // float[]

struct MeterQuadVertex {
    float    x;
    float    y;
    float    z;
    uint32_t color;
    float    u;
    float    v;
    uint32_t pad0;
    uint32_t pad1;
};

static_assert(sizeof(MeterQuadVertex) == 0x20, "MeterQuadVertex size mismatch");

struct MeterDrawInfoCopy {
    float    anchorX;
    float    anchorY;
    float    maxAnchorY;
    uint8_t  rest[0xe0 - 0x0c];
};

static_assert(sizeof(MeterDrawInfoCopy) == 0xe0, "MeterDrawInfoCopy size mismatch");

inline void Call_RND_DrawQuad(uint32_t flags, int32_t textureID, const MeterQuadVertex* verts, int count)
{
    reinterpret_cast<void (*)(uint32_t, int32_t, const MeterQuadVertex*, int)>(0x00406ae0)(
        flags, textureID, verts, count);
}

inline bool Call_IsWidescreen()
{
    return reinterpret_cast<bool (*)()>(0x0040c6b0)();
}

inline void Call_SetGameValue(int valueType, float value, bool apply)
{
    reinterpret_cast<void (*)(int, float, bool)>(0x00452570)(valueType, value, apply);
}

inline float Call_GetGameValue(int valueType)
{
    return reinterpret_cast<float (*)(int)>(0x004525b0)(valueType);
}

inline void Call_UIFadeGroupTrigger(int group)
{
    reinterpret_cast<void (*)(int)>(0x004eae60)(group);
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

inline void Call_UIItem_SetVirtualTable(UIItem* item)
{
    using Fn = void (__thiscall*)(UIItem*);
    reinterpret_cast<Fn>(0x004ebab0)(item);
}

inline void Call_UIItem_GetAnchor(UIItem* item, float* ioX, float* ioY, UIDrawInfo* drawInfo)
{
    using Fn = void (__thiscall*)(UIItem*, float*, float*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004ebb60)(item, ioX, ioY, drawInfo);
}

inline void Call_UIMenu_OnMeterChange(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3fd0)(menu);
}

inline void Call_UIMouse_AddRegion(float x1, float y1, float x2, float y2, int regionType)
{
    reinterpret_cast<void (*)(float, float, float, float, int)>(0x004f5fe0)(x1, y1, x2, y2, regionType);
}

inline void Call_UIMouse_SetRegionTypeMeter(UIItemMeter* meter)
{
    reinterpret_cast<void (*)(UIItemMeter*)>(0x004f6110)(meter);
}

inline float Call_UIScreen_GetBaseZ()
{
    return reinterpret_cast<float (*)()>(0x004f7030)();
}

inline void Call_DYNSFX_StartSfx(int32_t sfxId)
{
    reinterpret_cast<void (*)(int32_t)>(0x005c5530)(sfxId);
}

inline float GetFrameDeltaSeconds()
{
    return static_cast<float>(*reinterpret_cast<uint32_t*>(kAddr_FrameDeltaUsec)) * 1.0e-6f;
}

inline bool Call_ItemVtable_Init(UIItem* item, UIInitInfo* initInfo)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    return reinterpret_cast<bool (*)(UIItem*, UIInitInfo*)>(vt[0x00 / 4])(item, initInfo);
}

inline void Call_ItemVtable_Destroy(UIItem* item)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*)>(vt[0x04 / 4])(item);
}

inline void Call_ItemVtable_DoFront(UIItem* item)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*)>(vt[0x08 / 4])(item);
}

inline void Call_ItemVtable_DoBack(UIItem* item, bool b)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*, bool)>(vt[0x0c / 4])(item, b);
}

inline void Call_ItemVtable_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*, UIDrawInfo*)>(vt[0x10 / 4])(item, drawInfo);
}

inline void Call_ItemVtable_SetAlphaMod(UIItem* item, float alpha)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*, float)>(vt[0x20 / 4])(item, alpha);
}

} // namespace

// Retail: 0x004ed360 | PDB: 0x004eeba0
void UIMeterChangeAnim::Update(float newVal)
{
    if (newVal < gameValue) {
        bool wasEqual = (oldValue == gameValue);
        gameValue = newVal;
        timerDelay = wasEqual ? initialDecDelay : interruptDecDelay;
        return;
    }

    if (newVal > gameValue) {
        gameValue = newVal;
        return;
    }

    if (timerDelay > 0.0f) {
        timerDelay -= GetFrameDeltaSeconds();
        if (timerDelay < 0.0f) {
            timerDelay = 0.0f;
        }
    }

    if (timerDelay == 0.0f) {
        oldValue -= GetFrameDeltaSeconds() * decRate;
        if (oldValue < gameValue) {
            oldValue = gameValue;
        }
    }
}

// Retail: 0x004ed440 | PDB: 0x004eec80
bool UIItemMeter_Init(UIItem* item, UIInitInfo* initInfo)
{
    UIItemMeter* meter = static_cast<UIItemMeter*>(item);
    meter->resetColor = meter->color;

    if (meter->backgroundItems != nullptr) {
        if (meter->backgroundItems == item) {
            return false;
        }
        return Call_ItemVtable_Init(meter->backgroundItems, initInfo);
    }

    if (meter->changeAnim != nullptr) {
        float val = Call_GetGameValue(meter->gameValue);
        meter->changeAnim->gameValue  = val;
        meter->changeAnim->timerDelay = 0.0f;
        meter->changeAnim->oldValue   = val;
    }

    return true;
}

// Retail: 0x004ed490 | PDB: 0x004eecd0
void UIItemMeter_Destroy(UIItem* item)
{
    UIItem* bg = static_cast<UIItemMeter*>(item)->backgroundItems;
    if (bg != nullptr) {
        Call_ItemVtable_Destroy(bg);
    }
}

// Retail: 0x004ed4b0 | PDB: 0x004eecf0
void UIItemMeter_DoFront(UIItem* item)
{
    UIItem* bg = static_cast<UIItemMeter*>(item)->backgroundItems;
    if (bg != nullptr) {
        Call_ItemVtable_DoFront(bg);
    }
}

// Retail: 0x004ed4d0 | PDB: 0x004eed10
void UIItemMeter_DoBack(UIItem* item, bool b)
{
    UIItem* bg = static_cast<UIItemMeter*>(item)->backgroundItems;
    if (bg != nullptr) {
        Call_ItemVtable_DoBack(bg, b);
    }
}

// Retail: 0x004ed4f0 | PDB: 0x004eed30
void UIItemMeter_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) == 0) {
        static_cast<UIItemMeter*>(item)->color = color;
    }
}

// Retail: 0x004ed510 | PDB: 0x004eed50
void UIItemMeter_ResetColor(UIItem* item)
{
    UIItemMeter* meter = static_cast<UIItemMeter*>(item);
    meter->color = meter->resetColor;
}

// Retail: 0x004ed520 | PDB: 0x004eed60
void UIItemMeter::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_MeterFnTable);
    if (backgroundItems != nullptr && backgroundItems != this) {
        Call_UIItem_SetVirtualTable(backgroundItems);
    }
}

// Retail: 0x004ed540 | PDB: 0x004eed80
int UIItemMeter::ProcessMeter(UIMenu* menu, int ctrl)
{
    bool isVertical = ((meterFlags >> 15) & 1u) != 0;
    bool isInverted = ((meterFlags >> 13) & 1u) != 0;

    bool doInc = false;
    bool doDec = false;
    if (isVertical) {
        if (isInverted) {
            doInc = (ctrl == 1);
            doDec = (ctrl == 2);
        } else {
            doInc = (ctrl == 2);
            doDec = (ctrl == 1);
        }
    } else {
        if (isInverted) {
            doInc = (ctrl == 3);
            doDec = (ctrl == 4);
        } else {
            doInc = (ctrl == 4);
            doDec = (ctrl == 3);
        }
    }

    if (!doInc && !doDec) {
        return 0;
    }

    float val  = Call_GetGameValue(gameValue);
    float maxV = (maxGameValue != 0) ? Call_GetGameValue(maxGameValue) : maxValue;
    float prevVal = val;

    if (doInc) {
        val += increment;
        if (val > maxV) {
            val = maxV;
        }
    } else if (doDec) {
        val -= increment;
        if (val < minValue) {
            val = minValue;
        }
    }

    Call_SetGameValue(gameValue, val, true);
    if (menu != nullptr) {
        Call_UIMenu_OnMeterChange(menu);
    }
    if (val != prevVal) {
        Call_DYNSFX_StartSfx(editValueSoundID);
    }

    return ctrl;
}

// Retail: 0x004ed680 | PDB: 0x004eeec0
void UIItemMeter::DrawMeter(UIDrawInfo* drawInfo)
{
    const float* fadeAlphas = reinterpret_cast<const float*>(kAddr_FadeGroupAlphas);
    float alpha = fadeAlphas[fadeGroupID];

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
    float rawAx = ax;
    float rawAy = ay;

    if ((itemFlags & 0x0100u) == 0) {
        Call_UIDrawInfo_GetTransXYZ(drawInfo, &ax, &ay, &az);
    }

    float z = az * sz + Call_UIScreen_GetBaseZ();
    float x = ax;
    float y = ay;

    float val = Call_GetGameValue(gameValue);
    float maxV = (maxGameValue != 0) ? Call_GetGameValue(maxGameValue) : maxValue;
    float rawVal = val;
    bool isVertical = ((meterFlags >> 15) & 1u) != 0;

    if (val > maxV) {
        val = maxV;
        rawVal = maxV;
    }
    if (val < minValue) {
        val = minValue;
    }

    if (changeAnim != nullptr) {
        changeAnim->Update(val);
    }

    if (alpha <= 0.0f && colorRangeCount == 0) {
        return;
    }

    float frac = (val - minValue) / (maxV - minValue);

    if (backgroundItems != nullptr) {
        bool hideBgWhenEmpty = ((meterFlags >> 9) & 1u) != 0;
        if (!hideBgWhenEmpty || frac > 0.0f) {
            MeterDrawInfoCopy bgInfo;
            std::memcpy(&bgInfo, drawInfo, sizeof(bgInfo));
            bgInfo.anchorX    = rawAx;
            bgInfo.anchorY    = rawAy;
            bgInfo.maxAnchorY = ay;
            Call_ItemVtable_SetAlphaMod(backgroundItems, alpha);
            Call_ItemVtable_Draw(backgroundItems, reinterpret_cast<UIDrawInfo*>(&bgInfo));
        }
    }

    float len = length;
    if (len > 1.4f) {
        len *= (1.0f / 512.0f);
    }
    float thick = thickness;
    if (thick > 1.4f) {
        thick *= (1.0f / 448.0f);
    }
    len   *= sx;
    thick *= sy;

    if (Call_IsWidescreen()) {
        if ((meterFlags & 0x0800u) == 0) {
            float scaleX = *reinterpret_cast<float*>(kAddr_ScreenScaleX);
            float scaleY = *reinterpret_cast<float*>(kAddr_ScreenScaleY);
            if ((meterFlags & 0x0400u) == 0) {
                x = (x - 0.5f) * scaleX + 0.5f;
                y = (y - 0.5f) * scaleY + 0.5f;
            }
            if (isVertical) {
                len   *= scaleY;
                thick *= scaleX;
            } else {
                len   *= scaleX;
                thick *= scaleY;
            }
        }
        if (isVertical) {
            y += wideXOffset;
        } else {
            x += wideXOffset;
        }
    }

    if ((meterFlags & 0x4000u) != 0) {
        if (isVertical) {
            y += len;
        } else {
            x -= len;
        }
    }

    float fillX = x + len * frac;
    float fillY = y - len * frac;
    float animX = fillX;
    float animY = fillY;
    float animFrac = frac;
    bool drawChangeAnim = false;

    if (changeAnim != nullptr && changeAnim->oldValue > rawVal) {
        drawChangeAnim = true;
        float oldClamped = (changeAnim->oldValue > maxV) ? maxV : changeAnim->oldValue;
        animFrac = (oldClamped - minValue) / (maxV - minValue);
        animX = x + len * animFrac;
        animY = y - len * animFrac;
    }

    float regionTop = y - thickness * 0.5f;
    Call_UIMouse_AddRegion(x, regionTop, x + len, regionTop + thickness, 0);
    Call_UIMouse_SetRegionTypeMeter(this);

    if (!drawChangeAnim && frac <= 0.0f) {
        return;
    }

    if ((meterFlags & 0x2000u) != 0) {
        float shift = (1.0f - frac) * len;
        if (isVertical) {
            y     -= shift;
            fillY -= shift;
            animY -= shift;
        } else {
            x     += shift;
            fillX += shift;
            animX += shift;
        }
    }

    x     = x     * 2.0f - 1.0f;
    y     = y     * 2.0f - 1.0f;
    fillX = fillX * 2.0f - 1.0f;
    fillY = fillY * 2.0f - 1.0f;
    animX = animX * 2.0f - 1.0f;
    animY = animY * 2.0f - 1.0f;

    uint32_t baseColor = color;
    if (colorRangeCount != 0) {
        float pct = frac * 100.0f;
        UIMeterColorRange** ranges = GetColorRanges();
        for (int i = colorRangeCount - 1; i >= 0; --i) {
            if (pct <= ranges[i]->lessEqualPercent) {
                if (ranges[i]->triggerFadeGroup != 0) {
                    Call_UIFadeGroupTrigger(ranges[i]->triggerFadeGroup);
                }
                ranges[i]->currFlashTime -= GetFrameDeltaSeconds();
                if (ranges[i]->currFlashTime <= 0.0f) {
                    ranges[i]->currFlashTime = ranges[i]->flashTime;
                }
                if (ranges[i]->flashTime * 0.5f >= ranges[i]->currFlashTime) {
                    baseColor  = ranges[i]->color;
                    resetColor = baseColor;
                }
                break;
            }
        }
    }

    bool applyColorAnim = ((itemFlags & 0x0200u) != 0x0200u);
    uint32_t mainCol = Call_UIDrawInfo_GetDrawColor(drawInfo, baseColor, alpha, applyColorAnim);
    uint32_t animCol = mainCol;

    MeterQuadVertex animVerts[4] = {};
    if (drawChangeAnim) {
        animCol = Call_UIDrawInfo_GetDrawColor(drawInfo, changeAnim->color, alpha, applyColorAnim);
        for (int i = 0; i < 4; ++i) {
            animVerts[i].z     = z;
            animVerts[i].color = animCol;
        }
    }

    MeterQuadVertex mainVerts[4] = {};
    for (int i = 0; i < 4; ++i) {
        mainVerts[i].z     = z;
        mainVerts[i].color = mainCol;
    }

    float thick2 = thick * 2.0f;
    if (isVertical) {
        mainVerts[0].x = x - thick;
        mainVerts[0].y = y;
        mainVerts[0].u = 0.0f;
        mainVerts[0].v = 0.0f;

        mainVerts[1].x = mainVerts[0].x + thick2;
        mainVerts[1].y = y;
        mainVerts[1].u = tileU;
        mainVerts[1].v = 0.0f;

        mainVerts[2].x = mainVerts[0].x;
        mainVerts[2].y = fillY;
        mainVerts[2].u = 0.0f;
        mainVerts[2].v = frac * tileV;

        mainVerts[3].x = mainVerts[1].x;
        mainVerts[3].y = fillY;
        mainVerts[3].u = tileU;
        mainVerts[3].v = frac * tileV;

        if (drawChangeAnim) {
            animVerts[0].x = fillX - thick;
            animVerts[0].y = fillY;
            animVerts[0].u = 0.0f;
            animVerts[0].v = 0.0f;

            animVerts[1].x = animVerts[0].x + thick2;
            animVerts[1].y = fillY;
            animVerts[1].u = tileU;
            animVerts[1].v = 0.0f;

            animVerts[2].x = animVerts[0].x;
            animVerts[2].y = animY;
            animVerts[2].u = 0.0f;
            animVerts[2].v = animFrac * tileV;

            animVerts[3].x = animVerts[2].x + thick2;
            animVerts[3].y = animY;
            animVerts[3].u = tileU;
            animVerts[3].v = animFrac * tileV;
        }
    } else {
        mainVerts[0].x = x;
        mainVerts[0].y = y - thick;
        mainVerts[0].u = 0.0f;
        mainVerts[0].v = 0.0f;

        mainVerts[1].x = fillX;
        mainVerts[1].y = mainVerts[0].y;
        mainVerts[1].u = frac * tileU;
        mainVerts[1].v = 0.0f;

        mainVerts[2].x = x;
        mainVerts[2].y = mainVerts[0].y + thick2;
        mainVerts[2].u = 0.0f;
        mainVerts[2].v = tileV;

        mainVerts[3].x = fillX;
        mainVerts[3].y = mainVerts[2].y;
        mainVerts[3].u = frac * tileU;
        mainVerts[3].v = tileV;

        if (drawChangeAnim) {
            animVerts[0].x = fillX;
            animVerts[0].y = y - thick;
            animVerts[0].u = 0.0f;
            animVerts[0].v = 0.0f;

            animVerts[1].x = animX;
            animVerts[1].y = animVerts[0].y;
            animVerts[1].u = animFrac * tileU;
            animVerts[1].v = 0.0f;

            animVerts[2].x = fillX;
            animVerts[2].y = animVerts[0].y + thick2;
            animVerts[2].u = 0.0f;
            animVerts[2].v = tileV;

            animVerts[3].x = animX;
            animVerts[3].y = animVerts[2].y;
            animVerts[3].u = animFrac * tileU;
            animVerts[3].v = tileV;
        }
    }

    if ((meterFlags & 0x1000u) != 0) {
        for (int i = 0; i < 4; ++i) {
            std::swap(mainVerts[i].u, mainVerts[i].v);
        }
        if (drawChangeAnim) {
            for (int i = 0; i < 4; ++i) {
                std::swap(animVerts[i].u, animVerts[i].v);
            }
        }
    }

    if ((mainCol & 0xff000000u) != 0) {
        Call_RND_DrawQuad(0x0402u, textureID, mainVerts, 1);
    }
    if (drawChangeAnim && (animCol & 0xff000000u) != 0) {
        Call_RND_DrawQuad(0x0402u, textureID, animVerts, 1);
    }
}

// Retail: 0x004ee120 | PDB: 0x004ef960
int UIItemMeter_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    return static_cast<UIItemMeter*>(item)->ProcessMeter(menu, ctrl);
}

// Retail: 0x004ee140 | PDB: 0x004ef980
void UIItemMeter_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    if ((item->itemFlags & 0x8000u) == 0) {
        static_cast<UIItemMeter*>(item)->DrawMeter(drawInfo);
    }
}
