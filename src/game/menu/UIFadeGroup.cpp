// ============================================================================
// game/menu/UIFadeGroup.cpp — Retail-verified decompilation of
// game/menu/UIFadeGroup.obj
// Retail trl.exe range: 0x004eacc0..0x004eb26f (8 functions, 1,384 B)
// PDB module: game/menu/UIFadeGroup.obj (tr7.pdb stream 302, delta -0x1840)
// ============================================================================

#include "game/menu/UIFadeGroup.h"

#include <cstring>

namespace {

constexpr uintptr_t kAddr_GameDB          = 0x010c0998; // GameDB*
constexpr uintptr_t kAddr_PlayerInstance  = 0x010e52bc; // Instance*
constexpr uintptr_t kAddr_FrameDelta      = 0x010e53d8; // float
constexpr uintptr_t kAddr_FadeGroupAlphas = 0x011136f8; // float[18]
constexpr uintptr_t kAddr_PlayerState     = 0x0111707c; // Player*

constexpr float kTicksPerSecond = 30.0f;
constexpr float kLowHealthRatio = 0.35f;

inline float* GetFadeGroupAlphas()
{
    return reinterpret_cast<float*>(kAddr_FadeGroupAlphas);
}

inline int32_t GetNumFadeGroups()
{
    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kAddr_GameDB);
    return *reinterpret_cast<int32_t*>(gameDB + 0x14);
}

inline UIFadeGroupData** GetFadeGroupTable()
{
    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kAddr_GameDB);
    return *reinterpret_cast<UIFadeGroupData***>(gameDB + 0x18);
}

inline UIFadeGroupData* FindFadeGroup(UIFadeGroupType group)
{
    int32_t count = GetNumFadeGroups();
    UIFadeGroupData** table = GetFadeGroupTable();
    int target = static_cast<int>(static_cast<int16_t>(group));
    for (int32_t i = 0; i < count; ++i) {
        if (static_cast<int>(table[i]->fadeGroupID) == target) {
            return table[i];
        }
    }
    return nullptr;
}

inline int32_t Call_DYNSFX_StartSfx(int32_t sfxId)
{
    return reinterpret_cast<int32_t (*)(int32_t)>(0x005c5530)(sfxId);
}

inline int Call_GAMELOOP_AreAnyScreenFadesOnOrStarting()
{
    return reinterpret_cast<int (*)()>(0x00450010)();
}

inline bool Call_UIScreen_IsMenuOpen()
{
    return reinterpret_cast<bool (*)()>(0x004f7040)();
}

inline bool Call_PLAYER_IsInCombatOrHUDRequested()
{
    return reinterpret_cast<bool (*)()>(0x005a4a20)();
}

inline float Call_PLAYER_GetMaxHealth()
{
    return reinterpret_cast<float (*)()>(0x00563170)();
}

inline float Call_GetGameValue(int id)
{
    return reinterpret_cast<float (*)(int)>(0x004525b0)(id);
}

inline void Call_UI_SetDynamicText(int slot, const char* text)
{
    reinterpret_cast<void (*)(int, const char*)>(0x004f7570)(slot, text);
}

} // anonymous namespace

// 0x004eacc0 (PDB: 0x004ec500)
void UIFadeGroupInit()
{
    float* alphas = GetFadeGroupAlphas();
    for (int i = 0; i < kFadeGroupCount; ++i) {
        alphas[i] = 1.0f;
    }

    int32_t count = GetNumFadeGroups();
    for (int32_t i = 0; i < count; ++i) {
        UIFadeGroupData* fg = GetFadeGroupTable()[i];
        fg->fadeTimer = fg->fadeOutTimeEnd * kTicksPerSecond;
        alphas[fg->fadeGroupID] = 0.0f;
    }
}

// 0x004eae10 (PDB: 0x004ec650)
bool UIFadeGroupIsOne(UIFadeGroupType group)
{
    return GetFadeGroupAlphas()[static_cast<int>(group)] == 1.0f;
}

// 0x004eae30 (PDB: 0x004ec670)
bool UIFadeGroupIsZero(UIFadeGroupType group)
{
    return GetFadeGroupAlphas()[static_cast<int>(group)] == 0.0f;
}

// 0x004eae60 (PDB: 0x004ec6a0)
void UIFadeGroupTrigger(UIFadeGroupType group)
{
    UIFadeGroupData* fg = FindFadeGroup(group);
    if (!fg) {
        GetFadeGroupAlphas()[static_cast<int>(group)] = 1.0f;
        return;
    }

    if (fg->fadeOutTimeEnd * kTicksPerSecond <= fg->fadeTimer) {
        fg->fadeTimer = 0.0f;
    } else {
        float fadeInTicks = fg->fadeInTimeEnd * kTicksPerSecond;
        if (fadeInTicks <= fg->fadeTimer) {
            fg->fadeTimer = fadeInTicks;
        }
    }
    Call_DYNSFX_StartSfx(fg->fadeInSoundID);
}

// 0x004eaf10 (PDB: 0x004ec750)
void UIFadeGroupTriggerFadeOut(UIFadeGroupType group)
{
    UIFadeGroupData* fg = FindFadeGroup(group);
    if (!fg) {
        GetFadeGroupAlphas()[static_cast<int>(group)] = 1.0f;
        return;
    }

    float holdEndTicks = fg->holdOnTimeEnd * kTicksPerSecond;
    if (holdEndTicks > fg->fadeTimer) {
        fg->fadeTimer = holdEndTicks;
    }
}

void UIFadeGroupTriggerFadeOut(int group)
{
    UIFadeGroupTriggerFadeOut(static_cast<UIFadeGroupType>(group));
}

// 0x004eaf80 (PDB: 0x004ec7c0)
void UIFadeGroupHide(UIFadeGroupType group)
{
    GetFadeGroupAlphas()[static_cast<int>(group)] = 0.0f;
    UIFadeGroupData* fg = FindFadeGroup(group);
    if (fg) {
        fg->fadeTimer = fg->fadeOutTimeEnd * kTicksPerSecond;
    }
}

// 0x004eafd0 (PDB: 0x004ec810)
void UpdateFadeGroup(UIFadeGroupData* data)
{
    float* alphas = GetFadeGroupAlphas();
    float fadeOutTicks = data->fadeOutTimeEnd * kTicksPerSecond;
    float alpha = 0.0f;

    if (data->fadeTimer < fadeOutTicks) {
        float t = data->fadeTimer + *reinterpret_cast<const float*>(kAddr_FrameDelta);
        data->fadeTimer = t;

        float fadeInTicks = data->fadeInTimeEnd * kTicksPerSecond;
        float holdOnTicks = data->holdOnTimeEnd * kTicksPerSecond;

        if (t <= fadeInTicks) {
            data->hFadeOutSound = 0;
            alphas[data->fadeGroupID] = t / fadeInTicks;
            return;
        }

        if (t <= holdOnTicks) {
            data->hFadeOutSound = 0;
            alphas[data->fadeGroupID] = 1.0f;
            return;
        }

        float fadeOutDur = fadeOutTicks - holdOnTicks;
        if (data->hFadeOutSound == 0) {
            data->hFadeOutSound = Call_DYNSFX_StartSfx(data->fadeOutSoundID);
        }
        if (fadeOutDur > 0.0f) {
            alpha = (fadeOutTicks - data->fadeTimer) / fadeOutDur;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
        }
    }

    alphas[data->fadeGroupID] = alpha;
}

// 0x004eb100 (PDB: 0x004ec940)
void UIUpdateFadeGroups()
{
    float* alphas = GetFadeGroupAlphas();
    if (Call_GAMELOOP_AreAnyScreenFadesOnOrStarting() != 0) {
        int32_t count = GetNumFadeGroups();
        if (count > 1) {
            std::memset(&alphas[1], 0, static_cast<size_t>(count - 1) * sizeof(float));
        }
        return;
    }

    if (Call_UIScreen_IsMenuOpen()) {
        return;
    }

    bool inCombat = Call_PLAYER_IsInCombatOrHUDRequested();
    uint8_t* playerState = *reinterpret_cast<uint8_t**>(kAddr_PlayerState);
    float health = *reinterpret_cast<const float*>(playerState + 0x5a0);
    float maxHealth = Call_PLAYER_GetMaxHealth();

    if (inCombat) {
        UIFadeGroupTrigger(kHUDHealthFadeGroup);
        UIFadeGroupTrigger(kHUDWeaponsFadeGroup);
        UIFadeGroupTrigger(kHUDGearFadeGroup);
        if (health > 0.0f && (health / maxHealth) <= kLowHealthRatio) {
            UIFadeGroupTrigger(kHUDHealthFadeGroup);
        }
    } else {
        uint8_t* playerInst = *reinterpret_cast<uint8_t**>(kAddr_PlayerInstance);
        uint8_t* extraData = *reinterpret_cast<uint8_t**>(playerInst + 0x1c0);
        float lowThreshold = *reinterpret_cast<const float*>(extraData + 0xa8);
        if (health > lowThreshold) {
            if (health > 0.0f && (health / maxHealth) <= kLowHealthRatio) {
                UIFadeGroupTrigger(kHUDHealthFadeGroup);
            }
        } else if (health > 0.0f) {
            UIFadeGroupTrigger(kHUDHealthFadeGroup);
            if (Call_GetGameValue(0x3e) > 0.0f && UIFadeGroupIsZero(kHUDLowHealthFadeGroup)) {
                UIFadeGroupTrigger(kHUDLowHealthFadeGroup);
            }
        }
    }

    int32_t count = GetNumFadeGroups();
    for (int32_t i = 0; i < count; ++i) {
        UpdateFadeGroup(GetFadeGroupTable()[i]);
    }

    if (alphas[kHUDNormalHintFadeGroup] == 0.0f) {
        Call_UI_SetDynamicText(0x16, nullptr);
    }
}

float UIFadeGroupGetAlpha(UIFadeGroupType group)
{
    int idx = static_cast<int>(group);
    if (idx < 0 || idx >= kFadeGroupCount) {
        return 0.0f;
    }
    return GetFadeGroupAlphas()[idx];
}
