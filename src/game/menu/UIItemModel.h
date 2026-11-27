#ifndef GAME_MENU_UIITEMMODEL_H
#define GAME_MENU_UIITEMMODEL_H

#include "game/menu/UIItem.h"

#include <cstddef>
#include <cstdint>

struct Instance;
struct UIDrawInfo;
struct UIMenu;

// PDB TI: 0x9b62 / size: 0x04 (4 bytes)
struct UIStyleModel {
    uint32_t color; // +0x00
};

static_assert(sizeof(UIStyleModel) == 0x04, "UIStyleModel size mismatch");

// PDB TI: 0x9b55 / size: 0x110 (272 bytes)
struct UIItemModelRun {
    int32_t   refCount;         // +0x000
    uint8_t   colorRed;         // +0x004
    uint8_t   colorBlue;        // +0x005
    uint8_t   colorGreen;       // +0x006
    uint8_t   colorAlpha;       // +0x007
    Instance* instance;         // +0x008
    uint8_t   drawInfo[0xe0];   // +0x00c (embedded UIDrawInfo)
    int32_t   modelRunFlags;    // +0x0ec
    float     modelRotZ;        // +0x0f0
    uint8_t   introData[0x1c];  // +0x0f4
};

static_assert(sizeof(UIItemModelRun) == 0x110, "UIItemModelRun size mismatch");
static_assert(offsetof(UIItemModelRun, refCount)      == 0x000, "UIItemModelRun::refCount offset mismatch");
static_assert(offsetof(UIItemModelRun, colorRed)      == 0x004, "UIItemModelRun::colorRed offset mismatch");
static_assert(offsetof(UIItemModelRun, colorBlue)     == 0x005, "UIItemModelRun::colorBlue offset mismatch");
static_assert(offsetof(UIItemModelRun, colorGreen)    == 0x006, "UIItemModelRun::colorGreen offset mismatch");
static_assert(offsetof(UIItemModelRun, colorAlpha)    == 0x007, "UIItemModelRun::colorAlpha offset mismatch");
static_assert(offsetof(UIItemModelRun, instance)      == 0x008, "UIItemModelRun::instance offset mismatch");
static_assert(offsetof(UIItemModelRun, drawInfo)      == 0x00c, "UIItemModelRun::drawInfo offset mismatch");
static_assert(offsetof(UIItemModelRun, modelRunFlags) == 0x0ec, "UIItemModelRun::modelRunFlags offset mismatch");
static_assert(offsetof(UIItemModelRun, modelRotZ)     == 0x0f0, "UIItemModelRun::modelRotZ offset mismatch");
static_assert(offsetof(UIItemModelRun, introData)     == 0x0f4, "UIItemModelRun::introData offset mismatch");

// PDB TI: 0x9b60 / size: 0x4c (76 bytes)
struct UIItemModel : public UIItem {
    uint8_t         fadeGroupID;           // +0x08
    uint8_t         modelIndex;            // +0x09
    uint16_t        modelFlags;            // +0x0a (bit 15 = 0x8000 add PI/2 Z rotation)
    int16_t         defaultAnimBlendIndex; // +0x0c
    int16_t         anchorZ;               // +0x0e
    float           anchorX;               // +0x10
    float           anchorY;               // +0x14
    float           scaleX;                // +0x18
    float           scaleY;                // +0x1c
    float           rotZStickSpeed;        // +0x20
    char            name[32];              // +0x24
    UIStyleModel*   style;                 // +0x44
    UIItemModelRun* runModel;              // +0x48

    void SetVirtualTable();         // Retail: 0x004ee1e0 | PDB: 0x004efa20
    void RemoveInstance();          // Retail: 0x004ee270 | PDB: 0x004efab0
    bool LoadInstance();            // Retail: 0x004ee410 | PDB: 0x004efc50
    void PositionObjectForCamera(); // Retail: 0x004ee670 | PDB: 0x004efea0
};

static_assert(sizeof(UIItemModel) == 0x4c, "UIItemModel size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemModel, fadeGroupID)           == 0x08, "UIItemModel::fadeGroupID offset mismatch");
static_assert(offsetof(UIItemModel, modelIndex)            == 0x09, "UIItemModel::modelIndex offset mismatch");
static_assert(offsetof(UIItemModel, modelFlags)            == 0x0a, "UIItemModel::modelFlags offset mismatch");
static_assert(offsetof(UIItemModel, defaultAnimBlendIndex) == 0x0c, "UIItemModel::defaultAnimBlendIndex offset mismatch");
static_assert(offsetof(UIItemModel, anchorZ)               == 0x0e, "UIItemModel::anchorZ offset mismatch");
static_assert(offsetof(UIItemModel, anchorX)               == 0x10, "UIItemModel::anchorX offset mismatch");
static_assert(offsetof(UIItemModel, anchorY)               == 0x14, "UIItemModel::anchorY offset mismatch");
static_assert(offsetof(UIItemModel, scaleX)                == 0x18, "UIItemModel::scaleX offset mismatch");
static_assert(offsetof(UIItemModel, scaleY)                == 0x1c, "UIItemModel::scaleY offset mismatch");
static_assert(offsetof(UIItemModel, rotZStickSpeed)        == 0x20, "UIItemModel::rotZStickSpeed offset mismatch");
static_assert(offsetof(UIItemModel, name)                  == 0x24, "UIItemModel::name offset mismatch");
static_assert(offsetof(UIItemModel, style)                 == 0x44, "UIItemModel::style offset mismatch");
static_assert(offsetof(UIItemModel, runModel)              == 0x48, "UIItemModel::runModel offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

void UIItemModel_SetColor(UIItem* item, uint32_t color);                  // Retail: 0x004ee160 | PDB: 0x004ef9a0
void UIItemModel_ResetColor(UIItem* item);                                // Retail: 0x004ee1a0 | PDB: 0x004ef9e0
bool UIItemModel_Init(UIItem* item);                                      // Retail: 0x004ee2d0 | PDB: 0x004efb10
void UIItemModel_Destroy(UIItem* item);                                   // Retail: 0x004ee350 | PDB: 0x004efb90
void UIItemModel_DoBack(UIItem* item, bool forceRemove);                  // Retail: 0x004ee380 | PDB: 0x004efbc0
void UIItemModel_Draw(UIItem* item, UIDrawInfo* drawInfo);                // Retail: 0x004ee3d0 | PDB: 0x004efc10
void UIItemModel_DoFront(UIItem* item);                                   // Retail: 0x004eec00 | PDB: 0x004f0430
int  UIItemModel_Process(UIItem* item, UIMenu* menu, int ctrl);           // Retail: 0x004eecc0 | PDB: 0x004f04f0

#endif // GAME_MENU_UIITEMMODEL_H
