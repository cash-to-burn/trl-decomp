#ifndef GAME_MENU_UIBUTTONCONFIG_H
#define GAME_MENU_UIBUTTONCONFIG_H

#include <cstdint>

namespace UIButtonConfig {

struct Button {
    int actionID;       // 0x00
    int labelStringID;  // 0x04
    int keyCode;        // 0x08
    int altKeyCode;     // 0x0c
    int padButton;      // 0x10
};

static const unsigned int MAX_BUTTONS = 32;

extern bool m_IsInitialised;
extern bool m_IsUpdated;
extern unsigned int m_SelectedButtonIndex;
extern Button m_Buttons[MAX_BUTTONS];

void InitButtons();                                   // PDB: 0x004e9f20
unsigned int GetNumButtons();                         // PDB: 0x004ea270
Button& GetButton(unsigned int index);                // PDB: 0x004ea280
Button& GetSelectedButton();                          // PDB: 0x004ea2a0
void SetSelectedButtonIndex(unsigned int index);      // PDB: 0x004ea2c0
void SetUpdated(bool updated);                        // PDB: 0x004ea2d0
bool IsUpdated();                                     // PDB: 0x004ea2e0

} // namespace UIButtonConfig

#endif // GAME_MENU_UIBUTTONCONFIG_H
