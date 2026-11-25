#include "game/menu/UIItemRRectOutline.h"

#include "game/HUDMeter.h"
#include "game/menu/UIFadeGroup.h"

static void RRectOutlineDrawThunk(UIItem* item, float ox, float oy)
{
    static_cast<UIItemRRectOutline*>(item)->DrawRect(ox, oy);
}

static UIItemFnTable s_rrectOutlineFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    RRectOutlineDrawThunk, nullptr,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004f18b0
void UIItemRRectOutline::SetVirtualTable()
{
    fnTable = &s_rrectOutlineFnTable;
}

// PDB: 0x004f18c0
void UIItemRRectOutline::DrawRoundedRect(float x, float y, float w, float h, unsigned int color)
{
    float z = static_cast<float>(anchorZ) * (1.0f / 255.0f);
    float t = (thickness > 0.0f) ? thickness : 2.0f;
    HUDMeter meter;
    meter.DrawRectARGB(x, y, w, t, color, nullptr, z);
    meter.DrawRectARGB(x, y + h - t, w, t, color, nullptr, z);
    meter.DrawRectARGB(x, y, t, h, color, nullptr, z);
    meter.DrawRectARGB(x + w - t, y, t, h, color, nullptr, z);
}

// PDB: 0x004f1c70
void UIItemRRectOutline::DrawRect(float offX, float offY)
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
