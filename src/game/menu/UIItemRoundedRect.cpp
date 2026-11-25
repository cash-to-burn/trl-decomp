#include "game/menu/UIItemRoundedRect.h"

#include "game/HUDMeter.h"
#include "game/menu/UIFadeGroup.h"

static void RoundedRectDrawThunk(UIItem* item, float ox, float oy)
{
    static_cast<UIItemRoundedRect*>(item)->DrawRect(ox, oy);
}

static UIItemFnTable s_roundedRectFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    RoundedRectDrawThunk, nullptr,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004f0d10
void UIItemRoundedRect::SetVirtualTable()
{
    fnTable = &s_roundedRectFnTable;
}

// PDB: 0x004f0d20
void UIItemRoundedRect::DrawRoundedRect(float x, float y, float w, float h, unsigned int color)
{
    float z = static_cast<float>(anchorZ) * (1.0f / 255.0f);
    HUDMeter meter;
    meter.DrawRectARGB(x, y, w, h, color, nullptr, z);
}

// PDB: 0x004f0fb0
void UIItemRoundedRect::DrawRect(float offX, float offY)
{
    unsigned int color = style ? style->color : 0xFFFFFFFFu;
    float alpha = 1.0f;
    if (runRect) {
        color = static_cast<unsigned int>(runRect->currColor);
        alpha *= runRect->alphaMod;
    }
    if (fadeGroupID > 0) {
        alpha *= UIFadeGroupGetAlpha(static_cast<UIFadeGroupType>(fadeGroupID));
    }
    if (alpha <= 0.0f) {
        return;
    }

    unsigned int a = static_cast<unsigned int>(((color >> 24) & 0xFFu) * alpha);
    if (a > 255u) {
        a = 255u;
    }
    color = (color & 0x00FFFFFFu) | (a << 24);
    DrawRoundedRect(anchorX + offX, anchorY + offY, width, height, color);
}
