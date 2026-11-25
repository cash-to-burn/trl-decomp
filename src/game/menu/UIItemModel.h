#ifndef GAME_MENU_UIITEMMODEL_H
#define GAME_MENU_UIITEMMODEL_H

#include "game/menu/UIItem.h"

struct Instance;

// PDB TI: 0x9b62 / size: 0x04 (4 bytes)
struct UIStyleModel {
    unsigned int color; // 0x00
};
static_assert(sizeof(UIStyleModel) == 0x04, "UIStyleModel size mismatch");

// PDB TI: 0x9b55 / size: 0x110 (272 bytes)
struct UIItemModelRun {
    int refCount;             // 0x000
    uint8_t colorRed;         // 0x004
    uint8_t colorBlue;        // 0x005
    uint8_t colorGreen;       // 0x006
    uint8_t colorAlpha;       // 0x007
    Instance* instance;       // 0x008
    uint8_t drawInfo[0xe0];   // 0x00c
    int modelRunFlags;        // 0x0ec
    float modelRotZ;          // 0x0f0
    uint8_t introData[0x1c];  // 0x0f4
};
static_assert(sizeof(UIItemModelRun) == 0x110, "UIItemModelRun size mismatch");

// PDB TI: 0x9b60 / size: 0x4c (76 bytes)
struct UIItemModel : public UIItem {
    uint8_t fadeGroupID;            // 0x08
    uint8_t modelIndex;             // 0x09
    uint16_t modelFlags;            // 0x0a
    uint16_t defaultAnimBlendIndex; // 0x0c
    uint16_t anchorZ;               // 0x0e
    float anchorX;                  // 0x10
    float anchorY;                  // 0x14
    float scaleX;                   // 0x18
    float scaleY;                   // 0x1c
    float rotZStickSpeed;           // 0x20
    char name[32];                  // 0x24
    UIStyleModel* style;            // 0x44
    UIItemModelRun* runModel;       // 0x48

    void SetVirtualTable();                               // PDB: 0x004efa20
    void RemoveInstance();                                // PDB: 0x004efab0
    bool LoadInstance();                                  // PDB: 0x004efc50
    void PositionObjectForCamera(float offX, float offY); // PDB: 0x004efea0
};
static_assert(sizeof(UIItemModel) == 0x4c, "UIItemModel size mismatch");

#endif // GAME_MENU_UIITEMMODEL_H
