#ifndef GAME_MENU_UIITEM_H
#define GAME_MENU_UIITEM_H

#include <cstddef>
#include <cstdint>

struct UIItem;
struct UIAnimRun;
struct UIAnimGroupSets;
struct UIDrawInfo;
struct UIMenu;

struct UIInitInfo {
    uint32_t flags;   // +0x00
    UIMenu*  menu;    // +0x04
    uint32_t subData; // +0x08
};
static_assert(sizeof(UIInitInfo) == 0x0c, "UIInitInfo size mismatch");

enum UIItemType : uint16_t {
    UIITEM_BASE            = 0,
    UIITEM_GROUP           = 1,
    UIITEM_STATIC_TEXT     = 2,
    UIITEM_DYNAMIC_TEXT    = 3,
    UIITEM_TEXT_SELECTOR   = 4,
    UIITEM_EDIT_TEXT       = 5,
    UIITEM_MODEL           = 6,
    UIITEM_IMAGE           = 7,
    UIITEM_RECT            = 8,
    UIITEM_METER           = 9,
    UIITEM_GROUP_SELECTOR  = 10,
    UIITEM_INVENTORY       = 11,
    UIITEM_SLIDER          = 12,
    UIITEM_ROUNDED_RECT    = 13,
    UIITEM_RRECT_OUTLINE   = 14,
    UIITEM_TEXT_LOG        = 15
};

// PDB TI: 0x9932 / size: 0x14 (20 bytes)
struct UIColorDrawAnim {
    int16_t  colorDataKind; // +0x00 (-1 = none, 0 = mod, 1 = add, 2 = abs)
    uint16_t pad;           // +0x02
    float    a;             // +0x04
    float    r;             // +0x08
    float    g;             // +0x0c
    float    b;             // +0x10
};

static_assert(sizeof(UIColorDrawAnim) == 0x14, "UIColorDrawAnim size mismatch");
static_assert(offsetof(UIColorDrawAnim, colorDataKind) == 0x00, "UIColorDrawAnim::colorDataKind offset mismatch");
static_assert(offsetof(UIColorDrawAnim, a)             == 0x04, "UIColorDrawAnim::a offset mismatch");
static_assert(offsetof(UIColorDrawAnim, r)             == 0x08, "UIColorDrawAnim::r offset mismatch");
static_assert(offsetof(UIColorDrawAnim, g)             == 0x0c, "UIColorDrawAnim::g offset mismatch");
static_assert(offsetof(UIColorDrawAnim, b)             == 0x10, "UIColorDrawAnim::b offset mismatch");

// PDB TI: 0x995e / size: 0x10 (16 bytes)
struct UITransDrawAnim {
    int16_t  transDataKind; // +0x00 (-1 = none, 0 = mod, 1 = add, 2 = abs)
    uint16_t pad;           // +0x02
    float    x;             // +0x04
    float    y;             // +0x08
    float    z;             // +0x0c
};

static_assert(sizeof(UITransDrawAnim) == 0x10, "UITransDrawAnim size mismatch");
static_assert(offsetof(UITransDrawAnim, transDataKind) == 0x00, "UITransDrawAnim::transDataKind offset mismatch");
static_assert(offsetof(UITransDrawAnim, x)             == 0x04, "UITransDrawAnim::x offset mismatch");
static_assert(offsetof(UITransDrawAnim, y)             == 0x08, "UITransDrawAnim::y offset mismatch");
static_assert(offsetof(UITransDrawAnim, z)             == 0x0c, "UITransDrawAnim::z offset mismatch");

// PDB TI: 0x9937 / size: 0x10 (16 bytes)
struct UIScaleDrawAnim {
    int16_t  scaleDataKind; // +0x00 (-1 = none, 0 = mod, 1 = add, 2 = abs)
    uint16_t pad;           // +0x02
    float    x;             // +0x04
    float    y;             // +0x08
    float    z;             // +0x0c
};

static_assert(sizeof(UIScaleDrawAnim) == 0x10, "UIScaleDrawAnim size mismatch");
static_assert(offsetof(UIScaleDrawAnim, scaleDataKind) == 0x00, "UIScaleDrawAnim::scaleDataKind offset mismatch");
static_assert(offsetof(UIScaleDrawAnim, x)             == 0x04, "UIScaleDrawAnim::x offset mismatch");
static_assert(offsetof(UIScaleDrawAnim, y)             == 0x08, "UIScaleDrawAnim::y offset mismatch");
static_assert(offsetof(UIScaleDrawAnim, z)             == 0x0c, "UIScaleDrawAnim::z offset mismatch");

// PDB TI: 0x9972 / size: 0x34 (52 bytes)
struct UIDrawAnim {
    UIColorDrawAnim colorAnim; // +0x00
    UITransDrawAnim transAnim; // +0x14
    UIScaleDrawAnim scaleAnim; // +0x24
};

static_assert(sizeof(UIDrawAnim) == 0x34, "UIDrawAnim size mismatch");
static_assert(offsetof(UIDrawAnim, colorAnim) == 0x00, "UIDrawAnim::colorAnim offset mismatch");
static_assert(offsetof(UIDrawAnim, transAnim) == 0x14, "UIDrawAnim::transAnim offset mismatch");
static_assert(offsetof(UIDrawAnim, scaleAnim) == 0x24, "UIDrawAnim::scaleAnim offset mismatch");

// PDB TI: 0x9970 / size: 0xe0 (224 bytes)
struct UIDrawInfo {
    float      anchorX;          // +0x00
    float      anchorY;          // +0x04
    float      maxAnchorY;       // +0x08
    int32_t    drawAnimCount;    // +0x0c
    UIDrawAnim drawAnimStack[4]; // +0x10

    void     Clear();                                                                         // Retail: 0x004eb270 | PDB: 0x004ecab0
    void     PopAnimStack();                                                                  // Retail: 0x004eb380 | PDB: 0x004ecbc0
    void     ApplyColorAnim(int idx, float* a, float* r, float* g, float* b);                 // Retail: 0x004eb3f0 | PDB: 0x004ecc30
    uint32_t GetDrawColor(uint32_t baseColor, float alpha, bool applyColorAnim);              // Retail: 0x004eb540 | PDB: 0x004ecd80
    void     GetDrawColor8(float* a, uint8_t* r, uint8_t* g, uint8_t* b,
                           float alpha, bool applyColorAnim);                                 // Retail: 0x004eb670 | PDB: 0x004eceb0
    void     GetDrawColorF(float* a, float* r, float* g, float* b,
                           float alpha, bool applyColorAnim);                                 // Retail: 0x004eb760 | PDB: 0x004ecfa0
    void     ApplyTransAnim(int idx, float* x, float* y, float* z);                           // Retail: 0x004eb830 | PDB: 0x004ed070
    void     GetTransXYZ(float* x, float* y, float* z);                                       // Retail: 0x004eb8b0 | PDB: 0x004ed0f0
    void     ApplyScaleAnim(int idx, float* x, float* y, float* z);                           // Retail: 0x004eb900 | PDB: 0x004ed140
    void     GetScaleXYZ(float* x, float* y, float* z);                                       // Retail: 0x004eb980 | PDB: 0x004ed1c0
};

static_assert(sizeof(UIDrawInfo) == 0xe0, "UIDrawInfo size mismatch");
static_assert(offsetof(UIDrawInfo, anchorX)       == 0x00, "UIDrawInfo::anchorX offset mismatch");
static_assert(offsetof(UIDrawInfo, anchorY)       == 0x04, "UIDrawInfo::anchorY offset mismatch");
static_assert(offsetof(UIDrawInfo, maxAnchorY)    == 0x08, "UIDrawInfo::maxAnchorY offset mismatch");
static_assert(offsetof(UIDrawInfo, drawAnimCount) == 0x0c, "UIDrawInfo::drawAnimCount offset mismatch");
static_assert(offsetof(UIDrawInfo, drawAnimStack) == 0x10, "UIDrawInfo::drawAnimStack offset mismatch");

// PDB TI: 0x99f0 / size: 0x3c (60 bytes)
struct UIItemFnTable {
    bool             (*initFn)(UIItem*, UIInitInfo*);          // +0x00
    void             (*destroyFn)(UIItem*);                    // +0x04
    void             (*doFrontFn)(UIItem*);                    // +0x08
    void             (*doBackFn)(UIItem*, bool);               // +0x0c
    void             (*drawFn)(UIItem*, UIDrawInfo*);          // +0x10
    int              (*procFn)(UIItem*, UIMenu*, int);         // +0x14
    void             (*setColorFn)(UIItem*, uint32_t);         // +0x18
    void             (*resetColorFn)(UIItem*);                 // +0x1c
    void             (*setAlphaModFn)(UIItem*, float);         // +0x20
    UIAnimRun*       (*getAnimRunFn)(UIItem*);                 // +0x24
    UIAnimGroupSets* (*getAnimGroupSetsFn)(UIItem*);           // +0x28
    void             (*startAnimFn)(UIItem*, int);             // +0x2c
    void             (*replaceAnimFn)(UIItem*, int, int);      // +0x30
    bool             (*isAnimDoneFn)(UIItem*, int);            // +0x34
    void             (*lastFn)(UIItem*);                       // +0x38
};

static_assert(sizeof(UIItemFnTable) == 0x3c, "UIItemFnTable size mismatch");

// PDB TI: 0x99d2 / size: 0x08 (8 bytes)
struct UIItem {
    uint16_t       itemFlags; // +0x00
    uint16_t       itemType;  // +0x02
    UIItemFnTable* fnTable;   // +0x04

    void SetVirtualTable();                                           // Retail: 0x004ebab0 | PDB: 0x004ed2f0
    bool GetAnchor(float* ioX, float* ioY, UIDrawInfo* drawInfo);     // Retail: 0x004ebb60 | PDB: 0x004ed3a0

    bool Init(UIInitInfo* info = nullptr) { return (fnTable && fnTable->initFn) ? fnTable->initFn(this, info) : true; }
    void Destroy() { if (fnTable && fnTable->destroyFn) fnTable->destroyFn(this); }
    void Draw(UIDrawInfo* drawInfo) { if (fnTable && fnTable->drawFn) fnTable->drawFn(this, drawInfo); }
    int  Process(UIMenu* menu, int ctrl) { return (fnTable && fnTable->procFn) ? fnTable->procFn(this, menu, ctrl) : 0; }
    void SetColor(uint32_t c) { if (fnTable && fnTable->setColorFn) fnTable->setColorFn(this, c); }
    void ResetColor() { if (fnTable && fnTable->resetColorFn) fnTable->resetColorFn(this); }
    void SetAlphaMod(float a) { if (fnTable && fnTable->setAlphaModFn) fnTable->setAlphaModFn(this, a); }
};

static_assert(sizeof(UIItem) == 0x08, "UIItem size mismatch");
static_assert(offsetof(UIItem, itemFlags) == 0x00, "UIItem::itemFlags offset mismatch");
static_assert(offsetof(UIItem, itemType)  == 0x02, "UIItem::itemType offset mismatch");
static_assert(offsetof(UIItem, fnTable)   == 0x04, "UIItem::fnTable offset mismatch");

// PDB TI: 0x99b5 / size: 0x24 (36 bytes + inline UIItem* items[])
struct UIItemGroup : public UIItem {
    int16_t  hideFnID;        // +0x08
    int16_t  hideFnGameValue; // +0x0a
    int32_t  hideFnParam;     // +0x0c
    uint16_t wasHidden;       // +0x10
    int16_t  onVisStartAnim;  // +0x12
    float    anchorX;         // +0x14
    float    anchorY;         // +0x18
    float    wideXOffset;     // +0x1c
    int32_t  itemCount;       // +0x20

    UIItem** GetItems()
    {
        return reinterpret_cast<UIItem**>(this + 1);
    }

    bool CheckGroupLoop(UIItemGroup* ancestor); // Retail: 0x004ebd20 | PDB: 0x004ed560
    void SetVirtualTable();                     // Retail: 0x004ec1e0 | PDB: 0x004eda20
};

static_assert(sizeof(UIItemGroup) == 0x24, "UIItemGroup size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemGroup, hideFnID)        == 0x08, "UIItemGroup::hideFnID offset mismatch");
static_assert(offsetof(UIItemGroup, hideFnGameValue) == 0x0a, "UIItemGroup::hideFnGameValue offset mismatch");
static_assert(offsetof(UIItemGroup, hideFnParam)     == 0x0c, "UIItemGroup::hideFnParam offset mismatch");
static_assert(offsetof(UIItemGroup, wasHidden)       == 0x10, "UIItemGroup::wasHidden offset mismatch");
static_assert(offsetof(UIItemGroup, onVisStartAnim)  == 0x12, "UIItemGroup::onVisStartAnim offset mismatch");
static_assert(offsetof(UIItemGroup, anchorX)         == 0x14, "UIItemGroup::anchorX offset mismatch");
static_assert(offsetof(UIItemGroup, anchorY)         == 0x18, "UIItemGroup::anchorY offset mismatch");
static_assert(offsetof(UIItemGroup, wideXOffset)     == 0x1c, "UIItemGroup::wideXOffset offset mismatch");
static_assert(offsetof(UIItemGroup, itemCount)       == 0x20, "UIItemGroup::itemCount offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

void UIItem_StartAnim(UIItem* item, int animType);                           // Retail: 0x004eb9c0 | PDB: 0x004ed200
void UIItem_ReplaceAnim(UIItem* item, int oldAnimType, int newAnimType);     // Retail: 0x004eba10 | PDB: 0x004ed250
bool UIItem_IsAnimDone(UIItem* item, int animType);                          // Retail: 0x004eba70 | PDB: 0x004ed2b0

bool UIApplyHideFunction(int16_t hideFnID, int16_t gameValue, int32_t param,
                         bool invertFlag, int16_t arg4, int16_t arg5);       // Retail: 0x004ebd90 | PDB: 0x004ed5d0

bool UIItemGroup_Init(UIItem* item, UIInitInfo* initInfo);                   // Retail: 0x004ebe20 | PDB: 0x004ed660
void UIItemGroup_Destroy(UIItem* item);                                      // Retail: 0x004ebbd0 | PDB: 0x004ed410
void UIItemGroup_DoFront(UIItem* item);                                      // Retail: 0x004ebe80 | PDB: 0x004ed6c0
void UIItemGroup_DoBack(UIItem* item, bool b);                               // Retail: 0x004ebc00 | PDB: 0x004ed440
void UIItemGroup_Draw(UIItem* item, UIDrawInfo* drawInfo);                   // Retail: 0x004ebef0 | PDB: 0x004ed730
int  UIItemGroup_Process(UIItem* item, UIMenu* menu, int ctrl);              // Retail: 0x004ebc30 | PDB: 0x004ed470
void UIItemGroup_SetColor(UIItem* item, uint32_t color);                     // Retail: 0x004ebc80 | PDB: 0x004ed4c0
void UIItemGroup_ResetColor(UIItem* item);                                   // Retail: 0x004ebcc0 | PDB: 0x004ed500
void UIItemGroup_SetAlphaMod(UIItem* item, float alpha);                     // Retail: 0x004ebcf0 | PDB: 0x004ed530
void UIItemGroup_StartAnim(UIItem* item, int animType);                      // Retail: 0x004ec050 | PDB: 0x004ed890
void UIItemGroup_ReplaceAnim(UIItem* item, int oldAnimType, int newAnimType);// Retail: 0x004ec0d0 | PDB: 0x004ed910
bool UIItemGroup_IsAnimDone(UIItem* item, int animType);                     // Retail: 0x004ec150 | PDB: 0x004ed990

#endif // GAME_MENU_UIITEM_H
