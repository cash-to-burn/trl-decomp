#include "game/menu/UIItemText.h"

#include "game/menu/UIFadeGroup.h"
#include "game/menu/UIText.h"

static void StaticTextDrawThunk(UIItem* item, float ox, float oy)
{
    static_cast<UIItemStaticText*>(item)->DrawTextA(ox, oy);
}

static void StaticTextSetColorThunk(UIItem* item, unsigned int c)
{
    static_cast<UIItemStaticText*>(item)->SetColor(c);
}

static void StaticTextResetColorThunk(UIItem* item)
{
    static_cast<UIItemStaticText*>(item)->ResetColor();
}

static void DynamicTextDrawThunk(UIItem* item, float ox, float oy)
{
    static_cast<UIItemDynamicText*>(item)->DrawTextA(ox, oy);
}

static void DynamicTextProcThunk(UIItem* item, int ctrl)
{
    static_cast<UIItemDynamicText*>(item)->ProcessText(ctrl);
}

static UIItemFnTable s_staticTextFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    StaticTextDrawThunk, nullptr,
    StaticTextSetColorThunk, StaticTextResetColorThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

static UIItemFnTable s_dynamicTextFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    DynamicTextDrawThunk, DynamicTextProcThunk,
    StaticTextSetColorThunk, StaticTextResetColorThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004f2b10
void UIItemStaticText::SetVirtualTable()
{
    fnTable = &s_staticTextFnTable;
}

// PDB: 0x004f2b20
void UIItemStaticText::SetColor(unsigned int color)
{
    if (runText) {
        runText->currColor = color;
    }
}

// PDB: 0x004f2b40
void UIItemStaticText::ResetColor()
{
    if (runText) {
        runText->currColor = runText->resetColor;
    }
}

// PDB: 0x004f2b60
void UIItemStaticText::DrawTextA(float offX, float offY)
{
    float alpha = runText ? runText->alphaMod : 1.0f;
    if (fadeGroupID > 0) {
        alpha *= UIFadeGroupGetAlpha(static_cast<UIFadeGroupType>(fadeGroupID));
    }
    if (alpha <= 0.0f) {
        NoDrawTextUpdateAnim();
        return;
    }
    UIText::Draw("", anchorX + offX, anchorY + offY, style);
}

// PDB: 0x004f3920
void UIItemStaticText::NoDrawTextUpdateAnim()
{
    if (runText && runText->animRun.HaveAnim()) {
        runText->animRun.timer += 1.0f / 60.0f;
    }
}

// PDB: 0x004f3540
void UIItemDynamicText::SetVirtualTable()
{
    fnTable = &s_dynamicTextFnTable;
}

// PDB: 0x004f3550
void UIItemDynamicText::ProcessText(int ctrl)
{
    (void)ctrl;
    if (runText && runText->animRun.HaveAnim()) {
        runText->animRun.timer += 1.0f / 60.0f;
    }
}

// PDB: 0x004f3660
void UIItemDynamicText::DrawTextA(float offX, float offY)
{
    float alpha = runText ? runText->alphaMod : 1.0f;
    if (fadeGroupID > 0) {
        alpha *= UIFadeGroupGetAlpha(static_cast<UIFadeGroupType>(fadeGroupID));
    }
    if (alpha <= 0.0f) {
        NoDrawTextUpdateAnim();
        return;
    }
    const char* str = allocText ? allocText : "";
    UIText::Draw(str, anchorX + offX, anchorY + offY, style);
}

// PDB: 0x004f3920
void UIItemDynamicText::NoDrawTextUpdateAnim()
{
    UIItemStaticText::NoDrawTextUpdateAnim();
}
