#ifndef GAME_MENU_UIITEM_H
#define GAME_MENU_UIITEM_H

#include <cstddef>
#include <cstdint>

struct UIItem;
struct UIAnimRun;
struct UIAnimGroupSets;

enum UIItemType {
    UIITEM_GROUP = 0,
    UIITEM_RECT = 1,
    UIITEM_ROUNDED_RECT = 2,
    UIITEM_RRECT_OUTLINE = 3,
    UIITEM_STATIC_TEXT = 4,
    UIITEM_DYNAMIC_TEXT = 5,
    UIITEM_TEXT_LOG = 6,
    UIITEM_TEXT_SELECTOR = 7,
    UIITEM_GROUP_SELECTOR = 8,
    UIITEM_IMAGE = 9,
    UIITEM_MODEL = 10,
    UIITEM_METER = 11,
    UIITEM_SLIDER = 12,
    UIITEM_INVENTORY = 13
};

// PDB TI: 0x99f0 / size: 0x3c (60 bytes)
struct UIItemFnTable {
    void (*initFn)(UIItem*);                                 // 0x00
    void (*destroyFn)(UIItem*);                              // 0x04
    void (*doFrontFn)(UIItem*);                              // 0x08
    void (*doBackFn)(UIItem*);                               // 0x0c
    void (*drawFn)(UIItem*, float, float);                   // 0x10
    void (*procFn)(UIItem*, int);                            // 0x14
    void (*setColorFn)(UIItem*, unsigned int);               // 0x18
    void (*resetColorFn)(UIItem*);                           // 0x1c
    void (*setAlphaModFn)(UIItem*, float);                   // 0x20
    UIAnimRun* (*getAnimRunFn)(UIItem*);                     // 0x24
    UIAnimGroupSets* (*getAnimGroupSetsFn)(UIItem*);         // 0x28
    void (*startAnimFn)(UIItem*, int);                       // 0x2c
    void (*replaceAnimFn)(UIItem*, int);                     // 0x30
    bool (*isAnimDoneFn)(UIItem*);                           // 0x34
    void (*lastFn)(UIItem*);                                 // 0x38
};
static_assert(sizeof(UIItemFnTable) == 0x3c, "UIItemFnTable size mismatch");

// PDB TI: 0x99d2 / size: 0x08 (8 bytes)
struct UIItem {
    unsigned short itemFlags;   // 0x00
    unsigned short itemType;    // 0x02
    UIItemFnTable* fnTable;     // 0x04

    void SetVirtualTable();                        // PDB: 0x004ed2f0
    void GetAnchor(float* outX, float* outY) const;// PDB: 0x004ed3a0

    void Init() { if (fnTable && fnTable->initFn) fnTable->initFn(this); }
    void Destroy() { if (fnTable && fnTable->destroyFn) fnTable->destroyFn(this); }
    void Draw(float ox, float oy) { if (fnTable && fnTable->drawFn) fnTable->drawFn(this, ox, oy); }
    void Process(int ctrl) { if (fnTable && fnTable->procFn) fnTable->procFn(this, ctrl); }
    void SetColor(unsigned int c) { if (fnTable && fnTable->setColorFn) fnTable->setColorFn(this, c); }
    void ResetColor() { if (fnTable && fnTable->resetColorFn) fnTable->resetColorFn(this); }
    void SetAlphaMod(float a) { if (fnTable && fnTable->setAlphaModFn) fnTable->setAlphaModFn(this, a); }
};
static_assert(sizeof(UIItem) == 0x08, "UIItem size mismatch");

struct UIItemGroup : public UIItem {
    int itemCount;        // 0x08
    UIItem** items;       // 0x0c
};

#endif // GAME_MENU_UIITEM_H
