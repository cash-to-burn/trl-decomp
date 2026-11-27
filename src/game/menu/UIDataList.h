#ifndef GAME_MENU_UIDATALIST_H
#define GAME_MENU_UIDATALIST_H

#include "game/menu/UIItem.h"
#include "game/menu/UIItemRect.h"
#include "game/menu/UIItemText.h"
#include "game/menu/UIScrollbar.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIMenu;
struct UIMenuItem;
struct UIDataList;
struct UIDataItem;

using UIDataItemProcessFn   = int   (*)(UIDataList* list, UIDataItem* item, int ctrl);
using UIDataItemGetTextFn   = void* (*)(void* gameData, int itemIndex, int textIndex);
using UIDataItemSetupRectFn = void  (*)(void* gameData, int itemIndex, int rectIndex, UIItemRect* rect);
using UIDataListRefreshFn   = bool  (*)(UIDataList* list);
using UIDataListUniqueIDFn  = void* (*)(UIDataItem* item);
using UIDataListMatchItemFn = bool  (*)(void* idA, void* idB);

// PDB TI: 0x99d4 / size: 0x14 (20 bytes)
struct UIDataItemRun {
    int8_t              isEnabled;    // +0x00
    int8_t              isSelected;   // +0x01
    uint16_t            index;        // +0x02
    float               drawAnchorX;  // +0x04
    float               drawAnchorY;  // +0x08
    void*               gameData;     // +0x0c
    UIDataItemProcessFn processFn;    // +0x10
};

static_assert(sizeof(UIDataItemRun) == 0x14, "UIDataItemRun size mismatch");
static_assert(offsetof(UIDataItemRun, isEnabled)   == 0x00, "UIDataItemRun::isEnabled offset mismatch");
static_assert(offsetof(UIDataItemRun, isSelected)  == 0x01, "UIDataItemRun::isSelected offset mismatch");
static_assert(offsetof(UIDataItemRun, index)       == 0x02, "UIDataItemRun::index offset mismatch");
static_assert(offsetof(UIDataItemRun, drawAnchorX) == 0x04, "UIDataItemRun::drawAnchorX offset mismatch");
static_assert(offsetof(UIDataItemRun, drawAnchorY) == 0x08, "UIDataItemRun::drawAnchorY offset mismatch");
static_assert(offsetof(UIDataItemRun, gameData)    == 0x0c, "UIDataItemRun::gameData offset mismatch");
static_assert(offsetof(UIDataItemRun, processFn)   == 0x10, "UIDataItemRun::processFn offset mismatch");

// PDB TI: 0x99bc / size: 0x04 (4 bytes + inline UIItemRect* rects[])
struct UIDataItemRects {
    int32_t rectCount; // +0x00

    UIItemRect** GetRects()
    {
        return reinterpret_cast<UIItemRect**>(this + 1);
    }
};

static_assert(sizeof(UIDataItemRects) == 0x04, "UIDataItemRects size mismatch");

// PDB TI: 0x9959 / size: 0x10 (16 bytes + inline UIItemDynamicText* textItems[])
struct UIDataItem {
    UIDataItemRun*   runDataItem;   // +0x00
    float            screenOffsetY; // +0x04
    UIDataItemRects* rectItems;     // +0x08
    int32_t          textItemCount; // +0x0c

    UIItemDynamicText** GetTextItems()
    {
        return reinterpret_cast<UIItemDynamicText**>(this + 1);
    }

    bool IsEnabled();                                                         // Retail: 0x004e96e0 | PDB: 0x004eabd0
    bool IsSelected();                                                        // Retail: 0x004e9700 | PDB: 0x004eabf0
    bool Init(int index, UIDataItemProcessFn processFn, void* gameData,
              UIDataItemGetTextFn getTextFn, UIDataItemSetupRectFn setupRectFn); // Retail: 0x004e9720 | PDB: 0x004eac10
    void Destroy();                                                           // Retail: 0x004e9910 | PDB: 0x004eae00
    void SetColor(uint32_t color);                                            // Retail: 0x004e9a40 | PDB: 0x004eaf30
    void Select(uint32_t color);                                              // Retail: 0x004e9a80 | PDB: 0x004eaf70
    void Deselect();                                                          // Retail: 0x004e9ab0 | PDB: 0x004eafa0
    int  Process(UIDataList* list, int ctrl);                                 // Retail: 0x004e9af0 | PDB: 0x004eafe0
    void Draw(UIDrawInfo* drawInfo);                                          // Retail: 0x004e9b20 | PDB: 0x004eb010
};

static_assert(sizeof(UIDataItem) == 0x10, "UIDataItem size mismatch");
static_assert(offsetof(UIDataItem, runDataItem)   == 0x00, "UIDataItem::runDataItem offset mismatch");
static_assert(offsetof(UIDataItem, screenOffsetY) == 0x04, "UIDataItem::screenOffsetY offset mismatch");
static_assert(offsetof(UIDataItem, rectItems)     == 0x08, "UIDataItem::rectItems offset mismatch");
static_assert(offsetof(UIDataItem, textItemCount) == 0x0c, "UIDataItem::textItemCount offset mismatch");

// PDB TI: 0x99a5 / size: 0x44 (68 bytes)
struct UIDataDefn {
    int16_t  numberID;             // +0x00
    int16_t  textID;               // +0x02
    UIItem*  drawItems;            // +0x04
    UIItem*  disabledItems;        // +0x08
    UIItem*  selectedItems;        // +0x0c
    int8_t   isEnabled;            // +0x10
    int8_t   isSelected;           // +0x11
    uint8_t  pad12[2];             // +0x12
    float    drawAnchorX;          // +0x14
    float    drawAnchorY;          // +0x18
    int16_t  commandFnID;          // +0x1c
    int16_t  processFnID;          // +0x1e
    int32_t  commandParam;         // +0x20
    char     commandTextParam[32]; // +0x24

    void Select(uint32_t color);                  // Retail: 0x004e9bb0 | PDB: 0x004eb0a0
    void Deselect();                              // Retail: 0x004e9c10 | PDB: 0x004eb100
    int  Process(UIDataList* list, int ctrl);     // Retail: 0x004e9c50 | PDB: 0x004eb140
    void Draw(UIDrawInfo* drawInfo, bool isSel);  // Retail: 0x004e9d00 | PDB: 0x004eb1f0
};

static_assert(sizeof(UIDataDefn) == 0x44, "UIDataDefn size mismatch");
static_assert(offsetof(UIDataDefn, numberID)         == 0x00, "UIDataDefn::numberID offset mismatch");
static_assert(offsetof(UIDataDefn, textID)           == 0x02, "UIDataDefn::textID offset mismatch");
static_assert(offsetof(UIDataDefn, drawItems)        == 0x04, "UIDataDefn::drawItems offset mismatch");
static_assert(offsetof(UIDataDefn, disabledItems)    == 0x08, "UIDataDefn::disabledItems offset mismatch");
static_assert(offsetof(UIDataDefn, selectedItems)    == 0x0c, "UIDataDefn::selectedItems offset mismatch");
static_assert(offsetof(UIDataDefn, isEnabled)        == 0x10, "UIDataDefn::isEnabled offset mismatch");
static_assert(offsetof(UIDataDefn, isSelected)       == 0x11, "UIDataDefn::isSelected offset mismatch");
static_assert(offsetof(UIDataDefn, drawAnchorX)      == 0x14, "UIDataDefn::drawAnchorX offset mismatch");
static_assert(offsetof(UIDataDefn, drawAnchorY)      == 0x18, "UIDataDefn::drawAnchorY offset mismatch");
static_assert(offsetof(UIDataDefn, commandFnID)      == 0x1c, "UIDataDefn::commandFnID offset mismatch");
static_assert(offsetof(UIDataDefn, processFnID)      == 0x1e, "UIDataDefn::processFnID offset mismatch");
static_assert(offsetof(UIDataDefn, commandParam)     == 0x20, "UIDataDefn::commandParam offset mismatch");
static_assert(offsetof(UIDataDefn, commandTextParam) == 0x24, "UIDataDefn::commandTextParam offset mismatch");

// PDB TI: 0x99ab / size: 0x28 (40 bytes)
struct UIDataListRun {
    bool                  isOpen;           // +0x00
    uint8_t               pad01[3];         // +0x01
    UIMenu*               menu;             // +0x04
    UIDataListRefreshFn   refreshFn;        // +0x08
    UIDataListUniqueIDFn  uniqueIDFn;       // +0x0c
    UIDataListMatchItemFn matchItemFn;      // +0x10
    int32_t               startVisibleItem; // +0x14
    int32_t               selectedIndex;    // +0x18
    int32_t               maxItemCount;     // +0x1c
    int32_t               dataItemCount;    // +0x20
    union {
        UIDataDefn**      dataDefnItems;    // +0x24
        UIDataItem**      dataItems;        // +0x24
    };
};

static_assert(sizeof(UIDataListRun) == 0x28, "UIDataListRun size mismatch");
static_assert(offsetof(UIDataListRun, isOpen)           == 0x00, "UIDataListRun::isOpen offset mismatch");
static_assert(offsetof(UIDataListRun, menu)             == 0x04, "UIDataListRun::menu offset mismatch");
static_assert(offsetof(UIDataListRun, refreshFn)        == 0x08, "UIDataListRun::refreshFn offset mismatch");
static_assert(offsetof(UIDataListRun, uniqueIDFn)       == 0x0c, "UIDataListRun::uniqueIDFn offset mismatch");
static_assert(offsetof(UIDataListRun, matchItemFn)      == 0x10, "UIDataListRun::matchItemFn offset mismatch");
static_assert(offsetof(UIDataListRun, startVisibleItem) == 0x14, "UIDataListRun::startVisibleItem offset mismatch");
static_assert(offsetof(UIDataListRun, selectedIndex)    == 0x18, "UIDataListRun::selectedIndex offset mismatch");
static_assert(offsetof(UIDataListRun, maxItemCount)     == 0x1c, "UIDataListRun::maxItemCount offset mismatch");
static_assert(offsetof(UIDataListRun, dataItemCount)    == 0x20, "UIDataListRun::dataItemCount offset mismatch");
static_assert(offsetof(UIDataListRun, dataItems)        == 0x24, "UIDataListRun::dataItems offset mismatch");

// PDB TI: 0x9996 / size: 0x2c (44 bytes + inline UIDataDefn* dataDefns[])
struct UIDataList {
    int16_t        dataListType;      // +0x00
    int16_t        interItemSpace;    // +0x02
    uint16_t       dataListFlags;     // +0x04 (bit 12=noWrap, bit 13=closeOnUp, bit 14=hideScrollbarIfAllFit, bit 15=relativeAnchor)
    int16_t        maxDisplayedItems; // +0x06
    float          anchorX;           // +0x08
    float          anchorY;           // +0x0c
    UIDataItem*    itemTemplate;      // +0x10
    UIItem*        selector;          // +0x14
    UIItem*        closedItems;       // +0x18
    UIScrollbar*   scrollbar;         // +0x1c
    UIItem*        backgroundItems;   // +0x20
    UIDataListRun* runDataList;       // +0x24
    int32_t        dataDefnCount;     // +0x28

    UIDataDefn** GetDataDefns()
    {
        return reinterpret_cast<UIDataDefn**>(this + 1);
    }

    bool Init(UIMenu* menu);                                          // Retail: 0x004e9d80 | PDB: 0x004eb270
    void DestroyDynItems();                                           // Retail: 0x004e9eb0 | PDB: 0x004eb3a0
    bool AllocateRunData(int maxItems, UIMenu* menu,
                         UIDataListUniqueIDFn uniqueIDFn,
                         UIDataListMatchItemFn matchItemFn,
                         UIDataListRefreshFn refreshFn);              // Retail: 0x004e9f70 | PDB: 0x004eb460
    bool AddItem(UIDataItemProcessFn processFn, void* gameData,
                 UIDataItemGetTextFn getTextFn,
                 UIDataItemSetupRectFn setupRectFn,
                 const char* unusedName);                             // Retail: 0x004ea030 | PDB: 0x004eb520
    bool AddDataDefnItem(int16_t id, const char* unusedName);         // Retail: 0x004ea100 | PDB: 0x004eb5f0
    void StartAnim(int animType);                                     // Retail: 0x004ea1c0 | PDB: 0x004eb6b0
    void SelectItem(int index);                                       // Retail: 0x004ea250 | PDB: 0x004eb740
    void RefreshItems();                                              // Retail: 0x004ea470 | PDB: 0x004eb960
    void Draw(UIDrawInfo* drawInfo);                                  // Retail: 0x004ea560 | PDB: 0x004eba50
    void Destroy();                                                   // Retail: 0x004ea8d0 | PDB: 0x004ebdc0
    void Close();                                                     // Retail: 0x004ea960 | PDB: 0x004ebe50
    void SelectFirst();                                               // Retail: 0x004ea990 | PDB: 0x004ebe80
    int  Process(UIMenu* menu, UIMenuItem* menuItem, int ctrl);       // Retail: 0x004eaa10 | PDB: 0x004ebf00
    void Open();                                                      // Retail: 0x004eac90 | PDB: 0x004ec180
};

static_assert(sizeof(UIDataList) == 0x2c, "UIDataList size mismatch");
static_assert(offsetof(UIDataList, dataListType)      == 0x00, "UIDataList::dataListType offset mismatch");
static_assert(offsetof(UIDataList, interItemSpace)    == 0x02, "UIDataList::interItemSpace offset mismatch");
static_assert(offsetof(UIDataList, dataListFlags)     == 0x04, "UIDataList::dataListFlags offset mismatch");
static_assert(offsetof(UIDataList, maxDisplayedItems) == 0x06, "UIDataList::maxDisplayedItems offset mismatch");
static_assert(offsetof(UIDataList, anchorX)           == 0x08, "UIDataList::anchorX offset mismatch");
static_assert(offsetof(UIDataList, anchorY)           == 0x0c, "UIDataList::anchorY offset mismatch");
static_assert(offsetof(UIDataList, itemTemplate)      == 0x10, "UIDataList::itemTemplate offset mismatch");
static_assert(offsetof(UIDataList, selector)          == 0x14, "UIDataList::selector offset mismatch");
static_assert(offsetof(UIDataList, closedItems)       == 0x18, "UIDataList::closedItems offset mismatch");
static_assert(offsetof(UIDataList, scrollbar)         == 0x1c, "UIDataList::scrollbar offset mismatch");
static_assert(offsetof(UIDataList, backgroundItems)   == 0x20, "UIDataList::backgroundItems offset mismatch");
static_assert(offsetof(UIDataList, runDataList)       == 0x24, "UIDataList::runDataList offset mismatch");
static_assert(offsetof(UIDataList, dataDefnCount)     == 0x28, "UIDataList::dataDefnCount offset mismatch");

#endif // GAME_MENU_UIDATALIST_H
