#ifndef GAME_MENU_UISCREEN_H
#define GAME_MENU_UISCREEN_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIItem.h"
#include "game/menu/UIMenu.h"
#include "game/menu/menuutil.h"

struct UIExtraScreenData;
struct UIDynMenuScreenData;

// PDB TI: 0x83df / size: 0x20 (32 bytes)
struct UIScreen {
    uint16_t screenID;                 // 0x00
    uint16_t mainMenuID;               // 0x02
    unsigned int screenFlags;          // 0x04
    UIMenu* mainMenu;                  // 0x08
    UIItemGroup* backgroundItems;      // 0x0c
    UIExtraScreenData* extraData;      // 0x10
    UIDynMenuScreenData* dynMenuData;  // 0x14
    UIAnimRun* screenRun;              // 0x18
    UIAnimGroupSets* animGroup;        // 0x1c

    void Destroy();                 // PDB: 0x004f8900
    void StartAnim(int animID);     // PDB: 0x004f8970
    bool IsAnimDone() const;        // PDB: 0x004f89d0
    void DoFront();                 // PDB: 0x004f8a30
    void DoBack();                  // PDB: 0x004f8ab0
    void Draw();                    // PDB: 0x004f8ae0
    void Init();                    // PDB: 0x004f9100
    void Close();                   // PDB: 0x004f9220
    bool IsCloseDone() const;       // PDB: 0x004f9270
    int Process(menu_ctrl_t ctrl);  // PDB: 0x004f92c0
};
static_assert(sizeof(UIScreen) == 0x20, "UIScreen size mismatch");

#endif // GAME_MENU_UISCREEN_H
