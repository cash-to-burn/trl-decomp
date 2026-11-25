#ifndef GAME_MENU_UIMENU_H
#define GAME_MENU_UIMENU_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIDataList.h"
#include "game/menu/UIItem.h"
#include "game/menu/UIItemText.h"
#include "game/menu/UIItemTextSelector.h"
#include "game/menu/menuutil.h"

struct UIMenu;
typedef int (*UIMenuHandlerFn)(UIMenu*, menu_ctrl_t);

// PDB TI: 0x9a8c / size: 0x30 (48 bytes)
struct UIStyleMenu {
    uint16_t interItemSpace;    // 0x00
    uint16_t pad;               // 0x02
    unsigned int selectedColor; // 0x04
    unsigned int disabledColor; // 0x08
    int moveSoundID;            // 0x0c
    int toggleSoundID;          // 0x10
    int meterSoundID;           // 0x14
    int acceptSoundID;          // 0x18
    int failSoundID;            // 0x1c
    int cancelSoundID;          // 0x20
    int openSoundID;            // 0x24
    int closeSoundID;           // 0x28
    UIAnimGroupSets* animGroup; // 0x2c
};
static_assert(sizeof(UIStyleMenu) == 0x30, "UIStyleMenu size mismatch");

// PDB TI: 0x83a4 / size: 0x1c (28 bytes)
struct UIMenuRun {
    UIMenuHandlerFn menuHandlerFn; // 0x00
    int selectedIndex;             // 0x04
    int state;                     // 0x08
    bool isOpen;                   // 0x0c
    uint8_t pad0d[3];              // 0x0d
    UIAnimRun animRun;             // 0x10
};
static_assert(sizeof(UIMenuRun) == 0x1c, "UIMenuRun size mismatch");

// PDB TI: 0x8380 / size: 0x68 (104 bytes)
struct UIMenuItem {
    uint16_t menuItemID;            // 0x00
    uint16_t subMenuID;             // 0x02
    uint16_t hideFnID;              // 0x04
    uint16_t hideFnGameValue;       // 0x06
    uint16_t hideFnTextID;          // 0x08
    uint16_t hideFnGameTextID;      // 0x0a
    uint16_t disableFnID;           // 0x0c
    uint16_t disableFnGameValue;    // 0x0e
    uint16_t disableFnTextID;       // 0x10
    uint16_t disableFnGameTextID;   // 0x12
    uint16_t processFnID;           // 0x14
    uint16_t commandFnID;           // 0x16
    int commandParm;                // 0x18
    int hideParam;                  // 0x1c
    int disableParam;               // 0x20
    char commandTextParm[32];       // 0x24
    unsigned int flags;             // 0x44
    float drawAnchorX;              // 0x48
    float drawAnchorY;              // 0x4c
    UIItemStaticText* textItem;     // 0x50
    UIItem* drawItems;              // 0x54
    UIItem* selectedItems;          // 0x58
    UIItemTextSelector* textSelector; // 0x5c
    UIMenu* subMenu;                // 0x60
    UIDataList* dataList;           // 0x64
};
static_assert(sizeof(UIMenuItem) == 0x68, "UIMenuItem size mismatch");

// PDB TI: 0x83be / size: 0x28 (40 bytes)
struct UIMenu {
    uint16_t menuID;           // 0x00
    uint16_t handlerFnID;      // 0x02
    uint16_t menuFlags;        // 0x04
    uint16_t selectGameValue;  // 0x06
    float anchorX;             // 0x08
    float anchorY;             // 0x0c
    UIStyleMenu* menuStyle;    // 0x10
    UIMenuRun* runMenu;        // 0x14
    UIItem* selector;          // 0x18
    UIItem* closedItems;       // 0x1c
    UIItem* backgroundItems;   // 0x20
    int menuItemCount;         // 0x24

    UIMenuItem** GetMenuItems()
    {
        return reinterpret_cast<UIMenuItem**>(this + 1);
    }
    const UIMenuItem* const* GetMenuItems() const
    {
        return reinterpret_cast<const UIMenuItem* const*>(this + 1);
    }

    void SetVirtualTable();                  // PDB: 0x004f5230
    bool IsAnimDone() const;                 // PDB: 0x004f52e0
    UIMenuItem* GetCancelItem() const;       // PDB: 0x004f53c0
    UIMenuItem* GetSelectedItem() const;     // PDB: 0x004f5420
    int GetSelectedIndex() const;            // PDB: 0x004f5440
    void SelectFirst();                      // PDB: 0x004f5460
    void SelectFromGameValue();              // PDB: 0x004f5520
    void DoFront();                          // PDB: 0x004f55a0
    void DoBack();                           // PDB: 0x004f5650
    void Open();                             // PDB: 0x004f56b0
    bool IsSelectedItemOpen() const;         // PDB: 0x004f5750
    unsigned int GetSelectionColor() const;  // PDB: 0x004f57a0
    unsigned int GetDisabledColor() const;   // PDB: 0x004f57c0
    void PlayAcceptSound() const;            // PDB: 0x004f57e0
    void PlayMoveSound() const;              // PDB: 0x004f5800
    void Draw(float offX, float offY);       // PDB: 0x004f5d20
    void SelectItem(int index);              // PDB: 0x004f6130
    void Close();                            // PDB: 0x004f62e0
    int ProcessItems(menu_ctrl_t ctrl);      // PDB: 0x004f6350
    void Init();                             // PDB: 0x004f6930
    void Destroy();                          // PDB: 0x004f6a80
    int Process(menu_ctrl_t ctrl);           // PDB: 0x004f6c60
};
static_assert(sizeof(UIMenu) == 0x28, "UIMenu size mismatch");

#endif // GAME_MENU_UIMENU_H
