#ifndef GAME_MENU_UIFADEGROUP_H
#define GAME_MENU_UIFADEGROUP_H

#include <cstddef>
#include <cstdint>

enum UIFadeGroupType {
    UIFADEGROUP_NONE = 0,
    UIFADEGROUP_HEALTH = 1,
    UIFADEGROUP_WEAPON = 2,
    UIFADEGROUP_OBJECTIVE = 3,
    UIFADEGROUP_SUBTITLE = 4,
    UIFADEGROUP_HINT = 5,
    UIFADEGROUP_INTERACT = 6,
    UIFADEGROUP_COMPASS = 7,
    UIFADEGROUP_AMMO = 8,
    UIFADEGROUP_GRAPPLE = 9,
    UIFADEGROUP_PDA = 10,
    UIFADEGROUP_BINOCULARS = 11,
    UIFADEGROUP_SAVE = 12,
    UIFADEGROUP_COUNT = 16
};

// PDB TI: 0x82b9 / size: 0x20 (32 bytes)
struct UIFadeGroupData {
    short fadeGroupID;      // 0x00
    signed char padc;       // 0x02 (note: PDB lists padc/pad around 0x02..0x03)
    unsigned char pad;      // 0x03
    float fadeInTimeEnd;    // 0x04
    float holdOnTimeEnd;    // 0x08
    float fadeOutTimeEnd;   // 0x0c
    float fadeTimer;        // 0x10
    int fadeInSoundID;      // 0x14
    int fadeOutSoundID;     // 0x18
    int hFadeOutSound;      // 0x1c
};
static_assert(sizeof(UIFadeGroupData) == 0x20, "UIFadeGroupData size mismatch");

void UIFadeGroupInit();                                      // PDB: 0x004ec500
bool UIFadeGroupIsOne(UIFadeGroupType group);                // PDB: 0x004ec650
bool UIFadeGroupIsZero(UIFadeGroupType group);               // PDB: 0x004ec670
void UIFadeGroupTrigger(UIFadeGroupType group);              // PDB: 0x004ec6a0
void UIFadeGroupTriggerFadeOut(UIFadeGroupType group);       // PDB: 0x004ec750
void UIFadeGroupTriggerFadeOut(int group);                   // Compatibility overload for event.cpp
void UIFadeGroupHide(UIFadeGroupType group);                 // PDB: 0x004ec7c0
void UpdateFadeGroup(UIFadeGroupData* data);                 // PDB: 0x004ec810
void UIUpdateFadeGroups();                                   // PDB: 0x004ec940
float UIFadeGroupGetAlpha(UIFadeGroupType group);

#endif // GAME_MENU_UIFADEGROUP_H
