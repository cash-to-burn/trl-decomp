#include "game/menu/UIItemMeter.h"

#include "game/GameValue.h"
#include "game/HUDMeter.h"
#include "game/menu/UIFadeGroup.h"
#include "game/menu/menuutil.h"

static void MeterDrawThunk(UIItem* item, float ox, float oy) { static_cast<UIItemMeter*>(item)->DrawMeter(ox, oy); }
static void MeterProcThunk(UIItem* item, int ctrl) { static_cast<UIItemMeter*>(item)->ProcessMeter(ctrl); }

static UIItemFnTable s_meterFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    MeterDrawThunk, MeterProcThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004eed60
void UIItemMeter::SetVirtualTable()
{
    fnTable = &s_meterFnTable;
    if (backgroundItems) {
        backgroundItems->SetVirtualTable();
    }
}

// PDB: 0x004eed80
void UIItemMeter::ProcessMeter(int ctrl)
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
    if (backgroundItems) {
        backgroundItems->Process(ctrl);
    }
}

// PDB: 0x004eeec0
void UIItemMeter::DrawMeter(float offX, float offY)
{
    float alpha = 1.0f;
    if (fadeGroupID > 0) {
        alpha *= UIFadeGroupGetAlpha(static_cast<UIFadeGroupType>(fadeGroupID));
    }
    if (alpha <= 0.0f) {
        return;
    }

    if (backgroundItems) {
        backgroundItems->Draw(offX, offY);
    }

    float val = GetGameValue(static_cast<GameValueType>(gameValue));
    float maxVal = (maxGameValue > 0) ? GetGameValue(static_cast<GameValueType>(maxGameValue)) : maxValue;
    float denom = maxVal - minValue;
    float frac = (denom > 0.0f) ? ((val - minValue) / denom) : 0.0f;
    if (frac < 0.0f) {
        frac = 0.0f;
    } else if (frac > 1.0f) {
        frac = 1.0f;
    }

    unsigned int drawColor = color;
    UIMeterColorRange** ranges = GetColorRanges();
    for (int i = 0; i < colorRangeCount; ++i) {
        if (ranges[i] && frac <= ranges[i]->lessEqualPercent) {
            drawColor = ranges[i]->color;
            break;
        }
    }

    unsigned int a = static_cast<unsigned int>(((drawColor >> 24) & 0xFFu) * alpha);
    if (a > 255u) {
        a = 255u;
    }
    drawColor = (drawColor & 0x00FFFFFFu) | (a << 24);

    float z = static_cast<float>(anchorZ) * (1.0f / 255.0f);
    HUDMeter meter;
    meter.DrawRectARGB(anchorX + offX, anchorY + offY, length * frac, thickness, drawColor, nullptr, z);
}
