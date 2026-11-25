#include "game/menu/UIItemSlider.h"

#include "game/GameValue.h"
#include "game/menu/menuutil.h"

static void SliderDrawThunk(UIItem* item, float ox, float oy) { static_cast<UIItemSlider*>(item)->DrawSlider(ox, oy); }
static void SliderProcThunk(UIItem* item, int ctrl) { static_cast<UIItemSlider*>(item)->ProcessSlider(ctrl); }

static UIItemFnTable s_sliderFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    SliderDrawThunk, SliderProcThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004f2730
void UIItemSlider::SetVirtualTable()
{
    fnTable = &s_sliderFnTable;
    if (sliderItem) {
        sliderItem->SetVirtualTable();
    }
}

// PDB: 0x004f2750
void UIItemSlider::DrawSlider(float offX, float offY)
{
    if (!sliderItem) {
        return;
    }
    float val = GetGameValue(static_cast<GameValueType>(gameValue));
    float range = maxValue - minValue;
    float t = (range > 0.0f) ? ((val - minValue) / range) : 0.0f;
    if (t < 0.0f) {
        t = 0.0f;
    } else if (t > 1.0f) {
        t = 1.0f;
    }
    float x = startAnchorX + (endAnchorX - startAnchorX) * t + offX;
    float y = startAnchorY + (endAnchorY - startAnchorY) * t + offY;
    sliderItem->Draw(x, y);
}

// PDB: 0x004f2840
void UIItemSlider::ProcessSlider(int ctrl)
{
    if (increment > 0.0f && (ctrl == menu_ctrl_left || ctrl == menu_ctrl_right)) {
        float val = GetGameValue(static_cast<GameValueType>(gameValue));
        val += (ctrl == menu_ctrl_right) ? increment : -increment;
        if (val < minValue) {
            val = minValue;
        }
        if (val > maxValue) {
            val = maxValue;
        }
        SetGameValue(static_cast<GameValueType>(gameValue), val, true);
    }
    if (sliderItem) {
        sliderItem->Process(ctrl);
    }
}
