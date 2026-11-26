#ifndef GAME_MENU_UIBUTTONCONFIG_H
#define GAME_MENU_UIBUTTONCONFIG_H

#include <cstddef>
#include <cstdint>

namespace UIButtonConfig {

// PDB TI: 0x9acc / size: 0x48 (72 bytes)
struct Button {
    uint32_t m_MappedButtonId;     // 0x00
    int16_t m_ButtonTextId;        // 0x04
    char m_MappedButtonsText[64];  // 0x06
    uint8_t pad46[2];              // 0x46
};
static_assert(sizeof(Button) == 0x48, "UIButtonConfig::Button size mismatch");
static_assert(offsetof(Button, m_MappedButtonId) == 0x00, "Button::m_MappedButtonId offset mismatch");
static_assert(offsetof(Button, m_ButtonTextId) == 0x04, "Button::m_ButtonTextId offset mismatch");
static_assert(offsetof(Button, m_MappedButtonsText) == 0x06, "Button::m_MappedButtonsText offset mismatch");

static const unsigned int NUM_BUTTONS = 22; // 0x16

extern bool m_IsInitialised;
extern bool m_IsUpdated;
extern unsigned int m_SelectedButtonIndex;
extern Button m_Buttons[NUM_BUTTONS];

void InitButtons();                                // 0x004e89a0 (PDB: 0x004e9f20)
unsigned int GetNumButtons();                      // 0x004e8d10 (PDB: 0x004ea270)
Button& GetButton(unsigned int index);             // 0x004e8d20 (PDB: 0x004ea280)
Button& GetSelectedButton();                       // 0x004e8d40 (PDB: 0x004ea2a0)
void SetSelectedButtonIndex(unsigned int index);   // 0x004e8d60 (PDB: 0x004ea2c0)
void SetUpdated(bool updated);                     // 0x004e8d70 (PDB: 0x004ea2d0)
bool IsUpdated();                                  // 0x004e8d80 (PDB: 0x004ea2e0)

} // namespace UIButtonConfig

#endif // GAME_MENU_UIBUTTONCONFIG_H
