#include "game/menu/UIItemGroupSelector.h"

#include "game/GameValue.h"

#include <cmath>

static void GroupSelInitThunk(UIItem* item) { static_cast<UIItemGroupSelector*>(item)->Init(); }
static void GroupSelDrawThunk(UIItem* item, float ox, float oy) { static_cast<UIItemGroupSelector*>(item)->DrawSelector(ox, oy); }
static void GroupSelProcThunk(UIItem* item, int ctrl) { static_cast<UIItemGroupSelector*>(item)->ProcessSelector(ctrl); }
static void GroupSelSetColorThunk(UIItem* item, unsigned int c) { static_cast<UIItemGroupSelector*>(item)->SetColor(c); }
static void GroupSelSetAlphaThunk(UIItem* item, float a) { static_cast<UIItemGroupSelector*>(item)->SetAlphaMod(a); }

static UIItemFnTable s_groupSelFnTable = {
    GroupSelInitThunk, nullptr, nullptr, nullptr,
    GroupSelDrawThunk, GroupSelProcThunk,
    GroupSelSetColorThunk, nullptr, GroupSelSetAlphaThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004edb70
void UIItemGroupSelector::SetVirtualTable()
{
    fnTable = &s_groupSelFnTable;
    UIGroupItemSelector** sels = GetSelectors();
    for (unsigned int i = 0; i < selectorItemCount; ++i) {
        if (sels[i] && sels[i]->group) {
            sels[i]->group->SetVirtualTable();
        }
    }
}

// PDB: 0x004edba0
void UIItemGroupSelector::Init()
{
    selectedItem = nullptr;
    UIGroupItemSelector** sels = GetSelectors();
    for (unsigned int i = 0; i < selectorItemCount; ++i) {
        if (sels[i] && sels[i]->group) {
            sels[i]->group->Init();
        }
    }
}

// PDB: 0x004edbf0
void UIItemGroupSelector::SetColor(unsigned int color)
{
    UIGroupItemSelector** sels = GetSelectors();
    for (unsigned int i = 0; i < selectorItemCount; ++i) {
        if (sels[i] && sels[i]->group) {
            sels[i]->group->SetColor(color);
        }
    }
}

// PDB: 0x004edc30
void UIItemGroupSelector::SetAlphaMod(float alpha)
{
    UIGroupItemSelector** sels = GetSelectors();
    for (unsigned int i = 0; i < selectorItemCount; ++i) {
        if (sels[i] && sels[i]->group) {
            sels[i]->group->SetAlphaMod(alpha);
        }
    }
}

// PDB: 0x004edc70
UIGroupItemSelector* UIItemGroupSelector::GetItemForValue(float val) const
{
    const UIGroupItemSelector* const* sels = GetSelectors();
    UIGroupItemSelector* fallback = nullptr;
    for (unsigned int i = 0; i < selectorItemCount; ++i) {
        if (!sels[i]) {
            continue;
        }
        if (std::fabs(sels[i]->value - val) < 0.001f) {
            return const_cast<UIGroupItemSelector*>(sels[i]);
        }
        if (std::fabs(sels[i]->value - elseValue) < 0.001f) {
            fallback = const_cast<UIGroupItemSelector*>(sels[i]);
        }
    }
    return fallback;
}

// PDB: 0x004edce0
void UIItemGroupSelector::ProcessSelector(int ctrl)
{
    float val = GetGameValue(static_cast<GameValueType>(gameValue));
    selectedItem = GetItemForValue(val);
    if (selectedItem && selectedItem->group) {
        selectedItem->group->Process(ctrl);
    }
}

// PDB: 0x004eddb0
void UIItemGroupSelector::DrawSelector(float offX, float offY)
{
    float val = GetGameValue(static_cast<GameValueType>(gameValue));
    selectedItem = GetItemForValue(val);
    if (selectedItem && selectedItem->group) {
        selectedItem->group->Draw(anchorX + offX, anchorY + offY);
    }
}
