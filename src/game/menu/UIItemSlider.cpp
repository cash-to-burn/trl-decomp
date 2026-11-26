// ============================================================================
// game/menu/UIItemSlider.cpp — Retail-verified decompilation of
// game/menu/UIItemSlider.obj
// Retail trl.exe range: 0x004f0de0..0x004f1163 (14 live functions)
// PDB module: game/menu/UIItemSlider.obj (tr7.pdb delta -0x1830)
// ============================================================================

#include "game/menu/UIItemSlider.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace {

// PDB: UIDrawInfo (ti=0x9970, size 0xe0 = 224 bytes)
struct LocalUIDrawInfo {
    float anchorX;             // +0x00
    float anchorY;             // +0x04
    float maxAnchorY;          // +0x08
    int32_t drawAnimCount;     // +0x0c
    uint8_t drawAnimStack[208];// +0x10
};

static_assert(sizeof(LocalUIDrawInfo) == 0xe0, "UIDrawInfo size mismatch");
static_assert(offsetof(LocalUIDrawInfo, anchorX) == 0x00, "UIDrawInfo::anchorX offset mismatch");
static_assert(offsetof(LocalUIDrawInfo, anchorY) == 0x04, "UIDrawInfo::anchorY offset mismatch");

constexpr uintptr_t kAddr_SliderFnTable = 0x00f16b6c;

inline void Call_SetGameValue(int gameValueId, float value, bool notify)
{
    reinterpret_cast<void (*)(int, float, bool)>(0x00452570)(gameValueId, value, notify);
}

inline float Call_GetGameValue(int gameValueId)
{
    return reinterpret_cast<float (*)(int)>(0x004525b0)(gameValueId);
}

inline void Call_UIDrawInfo_Clear(LocalUIDrawInfo* info)
{
    using Fn = void (__thiscall*)(LocalUIDrawInfo*);
    reinterpret_cast<Fn>(0x004eb270)(info);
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

inline void** FnSlots(UIItem* item)
{
    return reinterpret_cast<void**>(item->fnTable);
}

} // namespace

// Retail: 0x004f0de0 | PDB: 0x004f2610
bool UIItemSlider_Init(UIItem* item)
{
    UIItemSlider* slider = static_cast<UIItemSlider*>(item);
    UIItem* child = slider->sliderItem;
    if (child == item) {
        return false;
    }
    using InitFn = bool (*)(UIItem*);
    return reinterpret_cast<InitFn>(FnSlots(child)[0x00 / 4])(child);
}

// Retail: 0x004f0e00 | PDB: 0x004f2630
void UIItemSlider_Destroy(UIItem* item)
{
    UIItem* child = static_cast<UIItemSlider*>(item)->sliderItem;
    using DestroyFn = void (*)(UIItem*);
    reinterpret_cast<DestroyFn>(FnSlots(child)[0x04 / 4])(child);
}

// Retail: 0x004f0e20 | PDB: 0x004f2650
void UIItemSlider_DoFront(UIItem* item)
{
    UIItem* child = static_cast<UIItemSlider*>(item)->sliderItem;
    using DoFrontFn = void (*)(UIItem*);
    reinterpret_cast<DoFrontFn>(FnSlots(child)[0x08 / 4])(child);
}

// Retail: 0x004f0e40 | PDB: 0x004f2670
void UIItemSlider_DoBack(UIItem* item)
{
    UIItem* child = static_cast<UIItemSlider*>(item)->sliderItem;
    using DoBackFn = void (*)(UIItem*);
    reinterpret_cast<DoBackFn>(FnSlots(child)[0x0c / 4])(child);
}

// Retail: 0x004f0e60 | PDB: 0x004f2690
void UIItemSlider_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) != 0) {
        return;
    }
    UIItem* child = static_cast<UIItemSlider*>(item)->sliderItem;
    using SetColorFn = void (*)(UIItem*, uint32_t);
    reinterpret_cast<SetColorFn>(FnSlots(child)[0x18 / 4])(child, color);
}

// Retail: 0x004f0e80 | PDB: 0x004f26b0
void UIItemSlider_ResetColor(UIItem* item)
{
    UIItem* child = static_cast<UIItemSlider*>(item)->sliderItem;
    using ResetColorFn = void (*)(UIItem*);
    reinterpret_cast<ResetColorFn>(FnSlots(child)[0x1c / 4])(child);
}

// Retail: 0x004f0ea0 | PDB: 0x004f26d0
void UIItemSlider_StartAnim(UIItem* item, int animId)
{
    UIItem* child = static_cast<UIItemSlider*>(item)->sliderItem;
    using StartAnimFn = void (*)(UIItem*, int);
    reinterpret_cast<StartAnimFn>(FnSlots(child)[0x2c / 4])(child, animId);
}

// Retail: 0x004f0ec0 | PDB: 0x004f26f0
void UIItemSlider_ReplaceAnim(UIItem* item, int animId)
{
    UIItem* child = static_cast<UIItemSlider*>(item)->sliderItem;
    using ReplaceAnimFn = void (*)(UIItem*, int);
    reinterpret_cast<ReplaceAnimFn>(FnSlots(child)[0x30 / 4])(child, animId);
}

// Retail: 0x004f0ee0 | PDB: 0x004f2710
bool UIItemSlider_IsAnimDone(UIItem* item)
{
    UIItem* child = static_cast<UIItemSlider*>(item)->sliderItem;
    using IsAnimDoneFn = bool (*)(UIItem*);
    return reinterpret_cast<IsAnimDoneFn>(FnSlots(child)[0x34 / 4])(child);
}

// Retail: 0x004f0f00 | PDB: 0x004f2730
void UIItemSlider::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_SliderFnTable);
    if (sliderItem != this) {
        Call_UIItem_SetVirtualTable(sliderItem);
    }
}

// Retail: 0x004f0f20 | PDB: 0x004f2750
void UIItemSlider::DrawSlider(UIDrawInfo* drawInfo)
{
    float sx = startAnchorX;
    float sy = startAnchorY;
    Call_UIItem_GetAnchor(this, &sx, &sy, drawInfo);

    float ex = endAnchorX;
    float ey = endAnchorY;
    Call_UIItem_GetAnchor(this, &ex, &ey, drawInfo);

    float val = Call_GetGameValue(static_cast<int>(gameValue));
    float t = (val - minValue) / (maxValue - minValue);

    sx = sx + (ex - sx) * t;
    sy = sy + (ey - sy) * t;

    LocalUIDrawInfo childDrawInfo;
    Call_UIDrawInfo_Clear(&childDrawInfo);
    childDrawInfo.anchorX = sx;
    childDrawInfo.anchorY = sy;

    UIItem* child = sliderItem;
    using DrawFn = void (*)(UIItem*, LocalUIDrawInfo*);
    reinterpret_cast<DrawFn>(FnSlots(child)[0x10 / 4])(child, &childDrawInfo);
}

// Retail: 0x004f0ff0 | PDB: 0x004f2820
void UIItemSlider_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    if ((item->itemFlags & 0x8000u) == 0) {
        static_cast<UIItemSlider*>(item)->DrawSlider(drawInfo);
    }
}

// Retail: 0x004f1010 | PDB: 0x004f2840
int UIItemSlider::ProcessSlider(UIMenu* /*menu*/, int ctrl)
{
    float dx = endAnchorX - startAnchorX;
    float dy = endAnchorY - startAnchorY;

    float absDy = (dy < 0.0f) ? -dy : dy;
    float absDx = (dx < 0.0f) ? -dx : dx;

    bool doInc = false;
    bool doDec = false;

    if (absDy > absDx) {
        if (dy >= 0.0f) {
            doInc = (ctrl == 2); // menu_ctrl_down
            doDec = (ctrl == 1); // menu_ctrl_up
        } else {
            doInc = (ctrl == 1); // menu_ctrl_up
            doDec = (ctrl == 2); // menu_ctrl_down
        }
    } else {
        if (dx >= 0.0f) {
            doInc = (ctrl == 4); // menu_ctrl_right
            doDec = (ctrl == 3); // menu_ctrl_left
        } else {
            doInc = (ctrl == 3); // menu_ctrl_left
            doDec = (ctrl == 4); // menu_ctrl_right
        }
    }

    if (!doInc && !doDec) {
        return 0;
    }

    float val = Call_GetGameValue(static_cast<int>(gameValue));
    if (doInc) {
        val += increment;
        if (val > maxValue) {
            val = maxValue;
        }
    } else if (doDec) {
        val -= increment;
        if (val < minValue) {
            val = minValue;
        }
    }

    Call_SetGameValue(static_cast<int>(gameValue), val, true);
    return ctrl;
}

// Retail: 0x004f1150 | PDB: 0x004f2980
int UIItemSlider_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    return static_cast<UIItemSlider*>(item)->ProcessSlider(menu, ctrl);
}
