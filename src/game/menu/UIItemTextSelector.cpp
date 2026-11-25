#include "game/menu/UIItemTextSelector.h"

#include "game/GameValue.h"

#include <cmath>

static void TextSelInitThunk(UIItem* item) { static_cast<UIItemTextSelector*>(item)->Init(); }
static void TextSelDrawThunk(UIItem* item, float ox, float oy) { static_cast<UIItemTextSelector*>(item)->DrawTextA(ox, oy); }
static void TextSelProcThunk(UIItem* item, int ctrl) { static_cast<UIItemTextSelector*>(item)->ProcessText(ctrl); }
static void TextSelSetColorThunk(UIItem* item, unsigned int c) { static_cast<UIItemTextSelector*>(item)->SetColor(c); }
static void TextSelResetColorThunk(UIItem* item) { static_cast<UIItemTextSelector*>(item)->ResetColor(); }
static void TextSelSetAlphaThunk(UIItem* item, float a) { static_cast<UIItemTextSelector*>(item)->SetAlphaMod(a); }

static UIItemFnTable s_textSelFnTable = {
    TextSelInitThunk, nullptr, nullptr, nullptr,
    TextSelDrawThunk, TextSelProcThunk,
    TextSelSetColorThunk, TextSelResetColorThunk, TextSelSetAlphaThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004f4560
void UIItemTextSelector::SetVirtualTable()
{
    fnTable = &s_textSelFnTable;
    UITextItemSelector** sels = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        if (sels[i]) {
            if (sels[i]->text) {
                sels[i]->text->SetVirtualTable();
            }
            if (sels[i]->dynText) {
                sels[i]->dynText->SetVirtualTable();
            }
        }
    }
}

// PDB: 0x004f45b0
void UIItemTextSelector::Init()
{
    UITextItemSelector** sels = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        if (sels[i]) {
            if (sels[i]->text) {
                sels[i]->text->Init();
            }
            if (sels[i]->dynText) {
                sels[i]->dynText->Init();
            }
        }
    }
}

// PDB: 0x004f4620
void UIItemTextSelector::SetColor(unsigned int color)
{
    UITextItemSelector** sels = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        if (sels[i]) {
            if (sels[i]->text) {
                sels[i]->text->SetColor(color);
            }
            if (sels[i]->dynText) {
                sels[i]->dynText->SetColor(color);
            }
        }
    }
}

// PDB: 0x004f4660
void UIItemTextSelector::ResetColor()
{
    UITextItemSelector** sels = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        if (sels[i]) {
            if (sels[i]->text) {
                sels[i]->text->ResetColor();
            }
            if (sels[i]->dynText) {
                sels[i]->dynText->ResetColor();
            }
        }
    }
}

// PDB: 0x004f4690
void UIItemTextSelector::SetAlphaMod(float alpha)
{
    UITextItemSelector** sels = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        if (sels[i]) {
            if (sels[i]->text && sels[i]->text->runText) {
                sels[i]->text->runText->alphaMod = alpha;
            }
            if (sels[i]->dynText && sels[i]->dynText->runText) {
                sels[i]->dynText->runText->alphaMod = alpha;
            }
        }
    }
}

// PDB: 0x004f46d0
UITextItemSelector* UIItemTextSelector::GetItemForValue(float val) const
{
    const UITextItemSelector* const* sels = GetSelectors();
    for (int i = 0; i < selectorItemCount; ++i) {
        if (sels[i] && std::fabs(sels[i]->value - val) < 0.001f) {
            return const_cast<UITextItemSelector*>(sels[i]);
        }
    }
    return nullptr;
}

// PDB: 0x004f4710
void UIItemTextSelector::DrawTextA(float offX, float offY)
{
    float val = GetGameValue(static_cast<GameValueType>(gameValue));
    UITextItemSelector* sel = GetItemForValue(val);
    if (!sel) {
        return;
    }
    if (sel->text) {
        sel->text->DrawTextA(anchorX + offX, anchorY + offY);
    }
    if (sel->dynText) {
        sel->dynText->DrawTextA(anchorX + offX, anchorY + offY);
    }
}

// PDB: 0x004f48d0
void UIItemTextSelector::ProcessText(int ctrl)
{
    float val = GetGameValue(static_cast<GameValueType>(gameValue));
    UITextItemSelector* sel = GetItemForValue(val);
    if (sel && sel->dynText) {
        sel->dynText->ProcessText(ctrl);
    }
}
