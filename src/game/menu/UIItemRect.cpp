#include "game/menu/UIItemRect.h"

#include "game/HUDMeter.h"
#include "game/menu/UIFadeGroup.h"

static void RectDrawThunk(UIItem* item, float ox, float oy)
{
    static_cast<UIItemRect*>(item)->DrawRect(ox, oy);
}

static void RectProcThunk(UIItem* item, int ctrl)
{
    static_cast<UIItemRect*>(item)->ProcessRect(ctrl);
}

static UIItemFnTable s_rectFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    RectDrawThunk, RectProcThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004f0640
void UIItemRect::SetVirtualTable()
{
    fnTable = &s_rectFnTable;
}

// PDB: 0x004f0650
void UIItemRect::ProcessRect(int ctrl)
{
    (void)ctrl;
    if (runRect && textureAnimSpeed > 0.0f && textureListCount > 1) {
        runRect->frameTimeRemaining -= (1.0f / 60.0f);
        if (runRect->frameTimeRemaining <= 0.0f) {
            runRect->frameTimeRemaining = 1.0f / textureAnimSpeed;
            textureIndex = static_cast<signed char>((textureIndex + 1) % textureListCount);
        }
    }
}

// PDB: 0x004f06c0
void UIItemRect::DrawRect(float offX, float offY)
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

    float x = anchorX + offX;
    float y = anchorY + offY;
    float z = static_cast<float>(anchorZ) * (1.0f / 255.0f);

    HUDMeter meter;
    meter.DrawRectARGB(x, y, width, height, color, nullptr, z);
}
