#ifndef GAME_MENU_UIITEMIMAGE_H
#define GAME_MENU_UIITEMIMAGE_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIItem.h"

// PDB TI: 0x9a80 / size: 0x10 (16 bytes)
struct UIItemImageRunData {
    int refCount;       // 0x00
    UIAnimRun animRun;  // 0x04
};
static_assert(sizeof(UIItemImageRunData) == 0x10, "UIItemImageRunData size mismatch");

// PDB TI: 0x9a7e / size: 0x84 (132 bytes)
struct UIItemImage : public UIItem {
    signed char alignHorz;          // 0x08
    signed char alignVert;          // 0x09
    uint16_t imageFlag;             // 0x0a
    float anchorX;                  // 0x0c
    float anchorY;                  // 0x10
    float anchorZ;                  // 0x14
    float width;                    // 0x18
    float height;                   // 0x1c
    float r;                        // 0x20
    float g;                        // 0x24
    float b;                        // 0x28
    float a;                        // 0x2c
    char filename[32];              // 0x30
    char widename[32];              // 0x50
    unsigned int bufferSize;        // 0x70
    void* image;                    // 0x74
    UIAnimGroupSets* animGroup;     // 0x78
    UIItemImageRunData* runImage;   // 0x7c
    uint16_t currentImage;          // 0x80
    uint16_t imageListCount;        // 0x82

    void SetVirtualTable();                 // PDB: 0x004ee5d0
    const char* GetCurrentImageName() const;// PDB: 0x004ee160
    void ProcessImage(int ctrl);            // PDB: 0x004ee1e0
};
static_assert(sizeof(UIItemImage) == 0x84, "UIItemImage size mismatch");

#endif // GAME_MENU_UIITEMIMAGE_H
