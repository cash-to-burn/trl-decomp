#ifndef GAME_MENU_UIMENU_H
#define GAME_MENU_UIMENU_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIDataList.h"
#include "game/menu/UIItem.h"
#include "game/menu/UIItemText.h"
#include "game/menu/UIItemTextSelector.h"
#include "game/menu/menuutil.h"

#include <cstddef>
#include <cstdint>

struct UIMenu;
typedef int (*UIMenuHandlerFn)(UIMenu*, menu_ctrl_t);

// Retail: 0x004f36b0 | PDB: 0x004f4f20
UIMenu* UIMenuLookup(int menuID);

// PDB TI: 0x9a8c / size: 0x30 (48 bytes)
struct UIStyleMenu {
    int16_t          interItemSpace; // +0x00
    uint16_t         pad;            // +0x02
    uint32_t         selectedColor;  // +0x04
    uint32_t         disabledColor;  // +0x08
    int32_t          moveSoundID;    // +0x0c
    int32_t          toggleSoundID;  // +0x10
    int32_t          meterSoundID;   // +0x14
    int32_t          acceptSoundID;  // +0x18
    int32_t          failSoundID;    // +0x1c
    int32_t          cancelSoundID;  // +0x20
    int32_t          openSoundID;    // +0x24
    int32_t          closeSoundID;   // +0x28
    UIAnimGroupSets* animGroup;      // +0x2c
};
static_assert(sizeof(UIStyleMenu) == 0x30, "UIStyleMenu size mismatch");
static_assert(offsetof(UIStyleMenu, interItemSpace) == 0x00, "UIStyleMenu::interItemSpace offset mismatch");
static_assert(offsetof(UIStyleMenu, selectedColor)  == 0x04, "UIStyleMenu::selectedColor offset mismatch");
static_assert(offsetof(UIStyleMenu, disabledColor)  == 0x08, "UIStyleMenu::disabledColor offset mismatch");
static_assert(offsetof(UIStyleMenu, moveSoundID)    == 0x0c, "UIStyleMenu::moveSoundID offset mismatch");
static_assert(offsetof(UIStyleMenu, toggleSoundID)  == 0x10, "UIStyleMenu::toggleSoundID offset mismatch");
static_assert(offsetof(UIStyleMenu, meterSoundID)   == 0x14, "UIStyleMenu::meterSoundID offset mismatch");
static_assert(offsetof(UIStyleMenu, acceptSoundID)  == 0x18, "UIStyleMenu::acceptSoundID offset mismatch");
static_assert(offsetof(UIStyleMenu, failSoundID)    == 0x1c, "UIStyleMenu::failSoundID offset mismatch");
static_assert(offsetof(UIStyleMenu, cancelSoundID)  == 0x20, "UIStyleMenu::cancelSoundID offset mismatch");
static_assert(offsetof(UIStyleMenu, openSoundID)    == 0x24, "UIStyleMenu::openSoundID offset mismatch");
static_assert(offsetof(UIStyleMenu, closeSoundID)   == 0x28, "UIStyleMenu::closeSoundID offset mismatch");
static_assert(offsetof(UIStyleMenu, animGroup)      == 0x2c, "UIStyleMenu::animGroup offset mismatch");

// PDB TI: 0x83a4 / size: 0x1c (28 bytes)
struct UIMenuRun {
    UIMenuHandlerFn menuHandlerFn; // +0x00
    int32_t         selectedIndex; // +0x04
    int32_t         state;         // +0x08
    bool            isOpen;        // +0x0c
    uint8_t         pad0d[3];      // +0x0d
    UIAnimRun       animRun;       // +0x10
};
static_assert(sizeof(UIMenuRun) == 0x1c, "UIMenuRun size mismatch");
static_assert(offsetof(UIMenuRun, menuHandlerFn) == 0x00, "UIMenuRun::menuHandlerFn offset mismatch");
static_assert(offsetof(UIMenuRun, selectedIndex) == 0x04, "UIMenuRun::selectedIndex offset mismatch");
static_assert(offsetof(UIMenuRun, state)         == 0x08, "UIMenuRun::state offset mismatch");
static_assert(offsetof(UIMenuRun, isOpen)        == 0x0c, "UIMenuRun::isOpen offset mismatch");
static_assert(offsetof(UIMenuRun, animRun)       == 0x10, "UIMenuRun::animRun offset mismatch");

// PDB TI: 0x8380 / size: 0x68 (104 bytes)
struct UIMenuItem {
    uint16_t            menuItemID;          // +0x00
    int16_t             subMenuID;           // +0x02
    int16_t             hideFnID;            // +0x04
    uint16_t            hideFnGameValue;     // +0x06
    uint16_t            hideFnTextID;        // +0x08
    uint16_t            hideFnGameTextID;    // +0x0a
    int16_t             disableFnID;         // +0x0c
    int16_t             disableFnGameValue;  // +0x0e
    int16_t             disableFnTextID;     // +0x10
    int16_t             disableFnGameTextID; // +0x12
    int16_t             processFnID;         // +0x14
    int16_t             commandFnID;         // +0x16
    int32_t             commandParm;         // +0x18
    int32_t             hideParam;           // +0x1c
    int32_t             disableParam;        // +0x20
    char                commandTextParm[32]; // +0x24
    uint32_t            flags;               // +0x44
    float               drawAnchorX;         // +0x48
    float               drawAnchorY;         // +0x4c
    UIItemStaticText*   textItem;            // +0x50
    UIItem*             drawItems;           // +0x54
    UIItem*             selectedItems;       // +0x58
    UIItemTextSelector* textSelector;        // +0x5c
    UIMenu*             subMenu;             // +0x60
    UIDataList*         dataList;            // +0x64

    bool Init(UIInitInfo* initInfo);                      // Retail: 0x004f36d0 | PDB: 0x004f4f40
    void Destroy();                                       // Retail: 0x004f3760 | PDB: 0x004f4fd0
    void DoBack(bool isPushing);                          // Retail: 0x004f37d0 | PDB: 0x004f5040
    void ReplaceAnim(int oldAnim, int newAnim);           // Retail: 0x004f3840 | PDB: 0x004f50b0
    bool IsAnimDone(int animType);                        // Retail: 0x004f38b0 | PDB: 0x004f5120
    bool CanSelect() const;                               // Retail: 0x004f3910 | PDB: 0x004f5180
    void SetColor(uint32_t color);                        // Retail: 0x004f3940 | PDB: 0x004f51b0
    void ResetColor();                                    // Retail: 0x004f3990 | PDB: 0x004f5200
    void StartAnim(int animType);                         // Retail: 0x004f4030 | PDB: 0x004f58a0
    bool Draw(UIMenu* menu, UIDrawInfo* drawInfo);        // Retail: 0x004f40c0 | PDB: 0x004f5930
    void Select(UIMenu* menu, bool selected);             // Retail: 0x004f4770 | PDB: 0x004f5fe0
    int  Process(UIMenu* menu, menu_ctrl_t ctrl);         // Retail: 0x004f4eb0 | PDB: 0x004f6720
};
static_assert(sizeof(UIMenuItem) == 0x68, "UIMenuItem size mismatch");
static_assert(offsetof(UIMenuItem, commandTextParm) == 0x24, "UIMenuItem::commandTextParm offset mismatch");
static_assert(offsetof(UIMenuItem, flags)           == 0x44, "UIMenuItem::flags offset mismatch");
static_assert(offsetof(UIMenuItem, textItem)        == 0x50, "UIMenuItem::textItem offset mismatch");
static_assert(offsetof(UIMenuItem, subMenu)         == 0x60, "UIMenuItem::subMenu offset mismatch");
static_assert(offsetof(UIMenuItem, dataList)        == 0x64, "UIMenuItem::dataList offset mismatch");

// PDB TI: 0x83be / size: 0x28 (40 bytes)
struct UIMenu {
    uint16_t     menuID;          // +0x00
    int16_t      handlerFnID;     // +0x02
    uint16_t     menuFlags;       // +0x04
    int16_t      selectGameValue; // +0x06
    float        anchorX;         // +0x08
    float        anchorY;         // +0x0c
    UIStyleMenu* menuStyle;       // +0x10
    UIMenuRun*   runMenu;         // +0x14
    UIItem*      selector;        // +0x18
    UIItem*      closedItems;     // +0x1c
    UIItem*      backgroundItems; // +0x20
    int32_t      menuItemCount;   // +0x24

    UIMenuItem** GetMenuItems()
    {
        return reinterpret_cast<UIMenuItem**>(this + 1);
    }
    const UIMenuItem* const* GetMenuItems() const
    {
        return reinterpret_cast<const UIMenuItem* const*>(this + 1);
    }

    void        SetVirtualTable();                              // Retail: 0x004f39c0 | PDB: 0x004f5230
    bool        IsAnimDone(int animType, bool recursive);       // Retail: 0x004f3a70 | PDB: 0x004f52e0
    UIMenuItem* GetCancelItem() const;                          // Retail: 0x004f3b50 | PDB: 0x004f53c0
    UIMenuItem* GetSelectedItem() const;                        // Retail: 0x004f3bb0 | PDB: 0x004f5420
    int         GetSelectedIndex() const;                       // Retail: 0x004f3bd0 (SecuROM) | PDB: 0x004f5440
    void        SelectFirst();                                  // Retail: 0x004f3bf0 (SecuROM) | PDB: 0x004f5460
    bool        SelectFromGameValue(int value);                 // Retail: 0x004f3cb0 (SecuROM) | PDB: 0x004f5520
    void        DoFront();                                      // Retail: 0x004f3d30 | PDB: 0x004f55a0
    void        DoBack(bool isPushing);                         // Retail: 0x004f3de0 | PDB: 0x004f5650
    void        Open();                                         // Retail: 0x004f3e40 | PDB: 0x004f56b0
    bool        IsSelectedItemOpen() const;                     // Retail: 0x004f3ee0 | PDB: 0x004f5750
    uint32_t    GetSelectionColor() const;                      // Retail: 0x004f3f30 (SecuROM) | PDB: 0x004f57a0
    uint32_t    GetDisabledColor() const;                       // Retail: 0x004f3f50 (SecuROM) | PDB: 0x004f57c0
    void        PlayAcceptSound() const;                        // Retail: 0x004f3f70 (SecuROM) | PDB: 0x004f57e0
    void        PlayMoveSound() const;                          // Retail: 0x004f3f90 (SecuROM) | PDB: 0x004f5800
    void        PlayToggleSound() const;                        // Retail: 0x004f3fb0 (SecuROM) | PDB: 0x004f5820
    void        PlayMeterSound() const;                         // Retail: 0x004f3fd0 (SecuROM) | PDB: 0x004f5840
    void        PlayFailSound() const;                          // Retail: 0x004f3ff0 (SecuROM) | PDB: 0x004f5860
    void        PlayCancelSound() const;                        // Retail: 0x004f4010 (SecuROM) | PDB: 0x004f5880
    void        StartAnim(int animType, bool recursive);        // Retail: 0x004f42e0 | PDB: 0x004f5b50
    void        StartPressAnim();                               // Retail: 0x004f43e0 | PDB: 0x004f5c50
    void        CancelPressAnim();                              // Retail: 0x004f4470 | PDB: 0x004f5ce0
    void        Draw(UIDrawInfo* drawInfo);                     // Retail: 0x004f44b0 | PDB: 0x004f5d20
    void        SelectItem(int index, bool playAnim);           // Retail: 0x004f48c0 | PDB: 0x004f6130
    void        FinishClose();                                  // Retail: 0x004f49c0 | PDB: 0x004f6230
    void        Close();                                        // Retail: 0x004f4a70 | PDB: 0x004f62e0
    bool        IsOpen() const;                                 // Retail: 0x004e4160 | PDB: 0x004e5ae0
    void        ProcessItems(bool allowSelectFirst);            // Retail: 0x004f4ae0 | PDB: 0x004f6350
    bool        HandleStateChange();                            // Retail: 0x004f4df0 | PDB: 0x004f6660
    bool        Init(UIInitInfo* initInfo);                     // Retail: 0x004f50c0 | PDB: 0x004f6930
    void        Destroy();                                      // Retail: 0x004f5210 | PDB: 0x004f6a80
    int         SubProcess(UIMenu* parent, menu_ctrl_t ctrl);   // Retail: 0x004f5280 | PDB: 0x004f6af0
    void        Process(bool ignoreInput);                      // Retail: 0x004f53f0 (SecuROM) | PDB: 0x004f6c60
};
static_assert(sizeof(UIMenu) == 0x28, "UIMenu size mismatch");
static_assert(offsetof(UIMenu, menuStyle)       == 0x10, "UIMenu::menuStyle offset mismatch");
static_assert(offsetof(UIMenu, runMenu)         == 0x14, "UIMenu::runMenu offset mismatch");
static_assert(offsetof(UIMenu, selector)        == 0x18, "UIMenu::selector offset mismatch");
static_assert(offsetof(UIMenu, closedItems)     == 0x1c, "UIMenu::closedItems offset mismatch");
static_assert(offsetof(UIMenu, backgroundItems) == 0x20, "UIMenu::backgroundItems offset mismatch");
static_assert(offsetof(UIMenu, menuItemCount)   == 0x24, "UIMenu::menuItemCount offset mismatch");

#endif // GAME_MENU_UIMENU_H
