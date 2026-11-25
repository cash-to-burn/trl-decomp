#include "game/menu/UIFadeGroup.h"

#include <cstring>

static UIFadeGroupData s_fadeGroups[UIFADEGROUP_COUNT];
static float s_fadeGroupAlpha[UIFADEGROUP_COUNT];

// PDB: 0x004ec500
void UIFadeGroupInit()
{
    std::memset(s_fadeGroups, 0, sizeof(s_fadeGroups));
    for (int i = 0; i < UIFADEGROUP_COUNT; ++i) {
        s_fadeGroups[i].fadeGroupID = static_cast<short>(i);
        s_fadeGroups[i].fadeInTimeEnd = 0.25f;
        s_fadeGroups[i].holdOnTimeEnd = 2.25f;
        s_fadeGroups[i].fadeOutTimeEnd = 2.75f;
        s_fadeGroups[i].fadeTimer = s_fadeGroups[i].fadeOutTimeEnd;
        s_fadeGroups[i].fadeInSoundID = -1;
        s_fadeGroups[i].fadeOutSoundID = -1;
        s_fadeGroups[i].hFadeOutSound = 0;
        s_fadeGroupAlpha[i] = 0.0f;
    }
}

// PDB: 0x004ec650
bool UIFadeGroupIsOne(UIFadeGroupType group)
{
    int idx = static_cast<int>(group);
    if (idx < 0 || idx >= UIFADEGROUP_COUNT) {
        return false;
    }
    return s_fadeGroupAlpha[idx] >= 1.0f;
}

// PDB: 0x004ec670
bool UIFadeGroupIsZero(UIFadeGroupType group)
{
    int idx = static_cast<int>(group);
    if (idx < 0 || idx >= UIFADEGROUP_COUNT) {
        return true;
    }
    return s_fadeGroupAlpha[idx] <= 0.0f;
}

// PDB: 0x004ec6a0
void UIFadeGroupTrigger(UIFadeGroupType group)
{
    int idx = static_cast<int>(group);
    if (idx < 0 || idx >= UIFADEGROUP_COUNT) {
        return;
    }
    UIFadeGroupData& fg = s_fadeGroups[idx];
    if (fg.fadeTimer >= fg.fadeOutTimeEnd) {
        fg.fadeTimer = 0.0f;
    } else if (fg.fadeTimer >= fg.fadeInTimeEnd && fg.fadeTimer < fg.holdOnTimeEnd) {
        fg.fadeTimer = fg.fadeInTimeEnd;
    } else if (fg.fadeTimer >= fg.holdOnTimeEnd) {
        float fadeOutDur = fg.fadeOutTimeEnd - fg.holdOnTimeEnd;
        float frac = (fadeOutDur > 0.0f) ? (1.0f - (fg.fadeTimer - fg.holdOnTimeEnd) / fadeOutDur) : 1.0f;
        if (frac < 0.0f) {
            frac = 0.0f;
        }
        fg.fadeTimer = frac * fg.fadeInTimeEnd;
    }
}

// PDB: 0x004ec750
void UIFadeGroupTriggerFadeOut(UIFadeGroupType group)
{
    int idx = static_cast<int>(group);
    if (idx < 0 || idx >= UIFADEGROUP_COUNT) {
        return;
    }
    UIFadeGroupData& fg = s_fadeGroups[idx];
    if (fg.fadeTimer < fg.holdOnTimeEnd) {
        if (fg.fadeTimer < fg.fadeInTimeEnd && fg.fadeInTimeEnd > 0.0f) {
            float frac = fg.fadeTimer / fg.fadeInTimeEnd;
            fg.fadeTimer = fg.holdOnTimeEnd + (1.0f - frac) * (fg.fadeOutTimeEnd - fg.holdOnTimeEnd);
        } else {
            fg.fadeTimer = fg.holdOnTimeEnd;
        }
    }
}

void UIFadeGroupTriggerFadeOut(int group)
{
    UIFadeGroupTriggerFadeOut(static_cast<UIFadeGroupType>(group));
}

// PDB: 0x004ec7c0
void UIFadeGroupHide(UIFadeGroupType group)
{
    int idx = static_cast<int>(group);
    if (idx < 0 || idx >= UIFADEGROUP_COUNT) {
        return;
    }
    s_fadeGroups[idx].fadeTimer = s_fadeGroups[idx].fadeOutTimeEnd;
    s_fadeGroupAlpha[idx] = 0.0f;
}

// PDB: 0x004ec810
void UpdateFadeGroup(UIFadeGroupData* data)
{
    if (!data) {
        return;
    }
    const float dt = 1.0f / 60.0f;
    if (data->fadeTimer < data->fadeOutTimeEnd) {
        data->fadeTimer += dt;
        if (data->fadeTimer > data->fadeOutTimeEnd) {
            data->fadeTimer = data->fadeOutTimeEnd;
        }
    }

    float alpha = 0.0f;
    if (data->fadeTimer < data->fadeInTimeEnd) {
        alpha = (data->fadeInTimeEnd > 0.0f) ? (data->fadeTimer / data->fadeInTimeEnd) : 1.0f;
    } else if (data->fadeTimer < data->holdOnTimeEnd) {
        alpha = 1.0f;
    } else if (data->fadeTimer < data->fadeOutTimeEnd) {
        float dur = data->fadeOutTimeEnd - data->holdOnTimeEnd;
        alpha = (dur > 0.0f) ? (1.0f - (data->fadeTimer - data->holdOnTimeEnd) / dur) : 0.0f;
    } else {
        alpha = 0.0f;
    }

    if (alpha < 0.0f) {
        alpha = 0.0f;
    } else if (alpha > 1.0f) {
        alpha = 1.0f;
    }

    if (data->fadeGroupID >= 0 && data->fadeGroupID < UIFADEGROUP_COUNT) {
        s_fadeGroupAlpha[data->fadeGroupID] = alpha;
    }
}

// PDB: 0x004ec940
void UIUpdateFadeGroups()
{
    for (int i = 0; i < UIFADEGROUP_COUNT; ++i) {
        UpdateFadeGroup(&s_fadeGroups[i]);
    }
}

float UIFadeGroupGetAlpha(UIFadeGroupType group)
{
    int idx = static_cast<int>(group);
    if (idx < 0 || idx >= UIFADEGROUP_COUNT) {
        return 0.0f;
    }
    return s_fadeGroupAlpha[idx];
}
