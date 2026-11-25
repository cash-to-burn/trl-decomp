#include "game/menu/UIButtonConfig.h"

#include <cstring>

namespace UIButtonConfig {

bool m_IsInitialised = false;
bool m_IsUpdated = false;
unsigned int m_SelectedButtonIndex = 0;
Button m_Buttons[MAX_BUTTONS];
static unsigned int s_NumButtons = 0;

// PDB: 0x004e9f20
void InitButtons()
{
    if (m_IsInitialised) {
        return;
    }
    std::memset(m_Buttons, 0, sizeof(m_Buttons));
    s_NumButtons = 20;
    for (unsigned int i = 0; i < s_NumButtons; ++i) {
        m_Buttons[i].actionID = static_cast<int>(i);
        m_Buttons[i].labelStringID = static_cast<int>(i);
        m_Buttons[i].keyCode = -1;
        m_Buttons[i].altKeyCode = -1;
        m_Buttons[i].padButton = -1;
    }
    m_SelectedButtonIndex = 0;
    m_IsUpdated = false;
    m_IsInitialised = true;
}

// PDB: 0x004ea270
unsigned int GetNumButtons()
{
    return s_NumButtons;
}

// PDB: 0x004ea280
Button& GetButton(unsigned int index)
{
    if (index >= MAX_BUTTONS) {
        index = 0;
    }
    return m_Buttons[index];
}

// PDB: 0x004ea2a0
Button& GetSelectedButton()
{
    return GetButton(m_SelectedButtonIndex);
}

// PDB: 0x004ea2c0
void SetSelectedButtonIndex(unsigned int index)
{
    m_SelectedButtonIndex = (index < s_NumButtons) ? index : 0;
}

// PDB: 0x004ea2d0
void SetUpdated(bool updated)
{
    m_IsUpdated = updated;
}

// PDB: 0x004ea2e0
bool IsUpdated()
{
    return m_IsUpdated;
}

} // namespace UIButtonConfig
