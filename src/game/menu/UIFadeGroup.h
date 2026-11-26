#ifndef GAME_MENU_UIFADEGROUP_H
#define GAME_MENU_UIFADEGROUP_H

#include <cstddef>
#include <cstdint>

// PDB TI: 0x82d3
enum UIFadeGroupType : int {
    kNoFadeGroup = 0,
    kHUDHealthFadeGroup = 1,
    kHUDBreathFadeGroup = 2,
    kHUDWeaponsFadeGroup = 3,
    kHUDGearFadeGroup = 4,
    kHUDInvSelectFadeGroup = 5,
    kHUDParachuteFadeGroup = 6,
    kHUDNormalHintFadeGroup = 7,
    kHUDModalHintFadeGroup = 8,
    kHUDPickupHealthFadeGroup = 9,
    kHUDPickupGrenadeFadeGroup = 10,
    kHUDPickupAmmoFadeGroup = 11,
    kHUDCheckpointFadeGroup = 12,
    kHUDSuperActionFadeGroup = 13,
    kHUDInvPLSFadeGroup = 14,
    kHUDLowHealthFadeGroup = 15,
    kHUDBinocsFadeGroup = 16,
    kHUDControllerFadeGroup = 17,
    kFadeGroupCount = 18
};

// PDB TI: 0x82b9 / size: 0x20 (32 bytes)
struct UIFadeGroupData {
    uint8_t fadeGroupID;  // 0x00
    int8_t padc;          // 0x01
    int16_t pad;          // 0x02
    float fadeInTimeEnd;  // 0x04
    float holdOnTimeEnd;  // 0x08
    float fadeOutTimeEnd; // 0x0c
    float fadeTimer;      // 0x10
    int32_t fadeInSoundID;  // 0x14
    int32_t fadeOutSoundID; // 0x18
    int32_t hFadeOutSound;  // 0x1c
};
static_assert(sizeof(UIFadeGroupData) == 0x20, "UIFadeGroupData size mismatch");
static_assert(offsetof(UIFadeGroupData, fadeGroupID) == 0x00, "UIFadeGroupData::fadeGroupID offset mismatch");
static_assert(offsetof(UIFadeGroupData, fadeInTimeEnd) == 0x04, "UIFadeGroupData::fadeInTimeEnd offset mismatch");
static_assert(offsetof(UIFadeGroupData, holdOnTimeEnd) == 0x08, "UIFadeGroupData::holdOnTimeEnd offset mismatch");
static_assert(offsetof(UIFadeGroupData, fadeOutTimeEnd) == 0x0c, "UIFadeGroupData::fadeOutTimeEnd offset mismatch");
static_assert(offsetof(UIFadeGroupData, fadeTimer) == 0x10, "UIFadeGroupData::fadeTimer offset mismatch");
static_assert(offsetof(UIFadeGroupData, fadeInSoundID) == 0x14, "UIFadeGroupData::fadeInSoundID offset mismatch");
static_assert(offsetof(UIFadeGroupData, fadeOutSoundID) == 0x18, "UIFadeGroupData::fadeOutSoundID offset mismatch");
static_assert(offsetof(UIFadeGroupData, hFadeOutSound) == 0x1c, "UIFadeGroupData::hFadeOutSound offset mismatch");

void UIFadeGroupInit();                                // 0x004eacc0 (PDB: 0x004ec500)
bool UIFadeGroupIsOne(UIFadeGroupType group);          // 0x004eae10 (PDB: 0x004ec650)
bool UIFadeGroupIsZero(UIFadeGroupType group);         // 0x004eae30 (PDB: 0x004ec670)
void UIFadeGroupTrigger(UIFadeGroupType group);        // 0x004eae60 (PDB: 0x004ec6a0)
void UIFadeGroupTriggerFadeOut(UIFadeGroupType group); // 0x004eaf10 (PDB: 0x004ec750)
void UIFadeGroupTriggerFadeOut(int group);             // Compatibility overload for event.cpp
void UIFadeGroupHide(UIFadeGroupType group);           // 0x004eaf80 (PDB: 0x004ec7c0)
void UpdateFadeGroup(UIFadeGroupData* data);           // 0x004eafd0 (PDB: 0x004ec810)
void UIUpdateFadeGroups();                             // 0x004eb100 (PDB: 0x004ec940)
float UIFadeGroupGetAlpha(UIFadeGroupType group);      // Inline accessor for g_fadeGroupAlpha[]

#endif // GAME_MENU_UIFADEGROUP_H
