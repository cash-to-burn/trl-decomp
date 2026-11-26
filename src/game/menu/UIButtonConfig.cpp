// ============================================================================
// game/menu/UIButtonConfig.cpp — Retail-verified decompilation of
// game/menu/UIButtonConfig.obj
// Retail trl.exe range: 0x004e89a0..0x004e8d85 (7 functions, 965 B)
// PDB module: game/menu/UIButtonConfig.obj (tr7.pdb stream 308, delta -0x1580)
// ============================================================================

#include "game/menu/UIButtonConfig.h"

namespace UIButtonConfig {

namespace {

constexpr uintptr_t kAddr_GameDB             = 0x010c0998; // GameDB*
constexpr uintptr_t kAddr_IsInitialised      = 0x011130b0; // uint8_t
constexpr uintptr_t kAddr_IsUpdated          = 0x011130b1; // uint8_t
constexpr uintptr_t kAddr_SelectedButtonIdx  = 0x011130b4; // uint32_t
constexpr uintptr_t kAddr_ButtonsArray       = 0x011130b8; // Button[22]

struct ButtonInitSpec {
    uint32_t mappedButtonId;
    uint16_t textTableOffset; // 0xFFFF = no lookup (-1)
};

constexpr ButtonInitSpec kButtonSpecs[NUM_BUTTONS] = {
    { 0x13u, 0x202u },
    { 0x12u, 0x204u },
    { 0x11u, 0x206u },
    { 0x10u, 0x208u },
    { 0x03u, 0x1fau },
    { 0x02u, 0x1f8u },
    { 0x01u, 0x1fcu },
    { 0x00u, 0x1f6u },
    { 0x05u, 0x1f4u },
    { 0x04u, 0x1e6u },
    { 0x06u, 0x1e4u },
    { 0x07u, 0x1f2u },
    { 0x08u, 0x20au },
    { 0x09u, 0x1feu },
    { 0x0au, 0x1f0u },
    { 0x0bu, 0x1e2u },
    { 0x0cu, 0x1e8u },
    { 0x0du, 0x1ecu },
    { 0x0eu, 0x1eau },
    { 0x0fu, 0x1eeu },
    { 0x14u, 0x20cu },
    { 0x15u, 0xffffu }
};

inline Button* GetRetailButtons()
{
    return reinterpret_cast<Button*>(kAddr_ButtonsArray);
}

} // anonymous namespace

bool m_IsInitialised = false;
bool m_IsUpdated = false;
unsigned int m_SelectedButtonIndex = 0;
Button m_Buttons[NUM_BUTTONS];

// 0x004e89a0 (PDB: 0x004e9f20)
void InitButtons()
{
    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kAddr_GameDB);
    Button* buttons = GetRetailButtons();

    for (unsigned int i = 0; i < NUM_BUTTONS; ++i) {
        Button entry{};
        entry.m_MappedButtonId = kButtonSpecs[i].mappedButtonId;
        if (kButtonSpecs[i].textTableOffset != 0xffffu) {
            const uint8_t* textTable = *reinterpret_cast<const uint8_t* const*>(gameDB + 0x10);
            entry.m_ButtonTextId = *reinterpret_cast<const int16_t*>(textTable + kButtonSpecs[i].textTableOffset);
        } else {
            entry.m_ButtonTextId = -1;
        }
        buttons[i] = entry;
    }

    *reinterpret_cast<uint8_t*>(kAddr_IsInitialised) = 1;
}

// 0x004e8d10 (PDB: 0x004ea270)
unsigned int GetNumButtons()
{
    return NUM_BUTTONS;
}

// 0x004e8d20 (PDB: 0x004ea280)
Button& GetButton(unsigned int index)
{
    if (*reinterpret_cast<uint8_t*>(kAddr_IsInitialised) == 0) {
        InitButtons();
    }
    return GetRetailButtons()[index];
}

// 0x004e8d40 (PDB: 0x004ea2a0)
Button& GetSelectedButton()
{
    if (*reinterpret_cast<uint8_t*>(kAddr_IsInitialised) == 0) {
        InitButtons();
    }
    unsigned int idx = *reinterpret_cast<unsigned int*>(kAddr_SelectedButtonIdx);
    return GetRetailButtons()[idx];
}

// 0x004e8d60 (PDB: 0x004ea2c0)
void SetSelectedButtonIndex(unsigned int index)
{
    *reinterpret_cast<unsigned int*>(kAddr_SelectedButtonIdx) = index;
}

// 0x004e8d70 (PDB: 0x004ea2d0)
void SetUpdated(bool updated)
{
    *reinterpret_cast<uint8_t*>(kAddr_IsUpdated) = updated ? 1 : 0;
}

// 0x004e8d80 (PDB: 0x004ea2e0)
bool IsUpdated()
{
    return *reinterpret_cast<uint8_t*>(kAddr_IsUpdated) != 0;
}

} // namespace UIButtonConfig
