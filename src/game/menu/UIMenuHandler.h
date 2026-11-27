#ifndef GAME_MENU_UIMENUHANDLER_H
#define GAME_MENU_UIMENUHANDLER_H

#include "game/menu/UIMenu.h"
#include "game/menu/menuutil.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

struct PCDisplayModeRefreshRateInfo {
    uint32_t unknown00;   // +0x00
    uint8_t  refreshRate; // +0x04
    uint8_t  pad05[3];    // +0x05
};

static_assert(sizeof(PCDisplayModeRefreshRateInfo) == 0x08, "PCDisplayModeRefreshRateInfo size mismatch");
static_assert(offsetof(PCDisplayModeRefreshRateInfo, refreshRate) == 0x04, "refreshRate offset mismatch");

struct PCDisplayModeRefreshRateArray {
    uint32_t                      count;    // +0x00
    uint32_t                      capacity; // +0x04
    PCDisplayModeRefreshRateInfo* data;     // +0x08
};

static_assert(sizeof(PCDisplayModeRefreshRateArray) == 0x0c, "PCDisplayModeRefreshRateArray size mismatch");

// PDB size: 0x10 (16 bytes)
struct PCDisplayModeEntry {
    uint16_t                      width;        // +0x00
    uint16_t                      height;       // +0x02
    PCDisplayModeRefreshRateArray refreshRates; // +0x04
};

static_assert(sizeof(PCDisplayModeEntry) == 0x10, "PCDisplayModeEntry size mismatch");
static_assert(offsetof(PCDisplayModeEntry, width)        == 0x00, "width offset mismatch");
static_assert(offsetof(PCDisplayModeEntry, height)       == 0x02, "height offset mismatch");
static_assert(offsetof(PCDisplayModeEntry, refreshRates) == 0x04, "refreshRates offset mismatch");

} // namespace cdc

// Retail: 0x004f5450 | PDB: 0x004f6cc0
int UIMenuDefaultInputHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f55a0 | PDB: 0x004f6e10
int UIHUDInventoryMenuHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: ICF 0x0042ef20 | PDB: 0x00412a80
int UINoMovementMenuHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f5830 | PDB: 0x004f70a0
int UICancelCloseMenuHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f5850 | PDB: 0x004f70c0
int UIOKMessageMenuHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f5870 | PDB: 0x004f70e0
int UIActionBtnMenuHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: ICF 0x0042ef20 | PDB: 0x00412a80
int UIXboxLiveSigninHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: ICF 0x0042ef20 | PDB: 0x00412a80
int UIXboxLivePasscodeHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f58c0 | PDB: 0x004f7130
int UIXboxLiveVoiceMessageHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f58c0 | PDB: 0x004f7130
int UIXboxLiveDownloadHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f58d0 (SecuROM-wrapped) | PDB: 0x004f7140
int GetCurrentDisplayModeIndex();

// Retail: 0x004f5920 (SecuROM-wrapped) | PDB: 0x004f7190
int GetPrevWidthModeIndex(int modeIndex);

// Retail: 0x004f5960 (SecuROM-wrapped) | PDB: 0x004f71d0
int GetNextWidthModeIndex(int modeIndex);

// Retail: 0x004f59a0 | PDB: 0x004f7210
int GetPrevHeightModeIndex(int modeIndex);

// Retail: 0x004f59f0 | PDB: 0x004f7260
int GetNextHeightModeIndex(int modeIndex);

// Retail: 0x004f5a50 | PDB: 0x004f72c0
int UITestDisplayModeHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f5ab0 | PDB: 0x004f7320
int UIApplyDisplaySettingsHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f5ac0 | PDB: 0x004f7330
int UIButtonConfigHandler(UIMenu* menu, menu_ctrl_t ctrl);

// Retail: 0x004f5ce0 | PDB: 0x004f7550
UIMenuHandlerFn LookupUIMenuHandler(int handlerID);

// Retail: 0x004f5d30 (SecuROM-wrapped) | PDB: 0x004f7560
int GetCurrentRefreshRateIndex(int modeIndex);

// Retail: 0x004f5d80 | PDB: 0x004f7670
void OrderDisplayModes();

// Retail: 0x004f5ea0 | PDB: 0x004f7790
int UIDisplayModeHandler(UIMenu* menu, menu_ctrl_t ctrl);

#endif // GAME_MENU_UIMENUHANDLER_H
