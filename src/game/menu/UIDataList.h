#ifndef GAME_MENU_UIDATALIST_H
#define GAME_MENU_UIDATALIST_H

#include "game/menu/UIItem.h"
#include "game/menu/UIItemText.h"
#include "game/menu/UIScrollbar.h"

struct UIDataItemRun {
    int index;
    bool isEnabled;
    bool isSelected;
    int commandParam;
};

struct UIDataItemRects {
    int rectCount;
    UIItem** rects;
};

// PDB TI: 0x9959 / size: 0x10 (16 bytes)
struct UIDataItem {
    UIDataItemRun* runDataItem;  // 0x00
    float screenOffsetY;         // 0x04
    UIDataItemRects* rectItems;  // 0x08
    int textItemCount;           // 0x0c

    UIItemDynamicText** GetTextItems()
    {
        return reinterpret_cast<UIItemDynamicText**>(this + 1);
    }
};
static_assert(sizeof(UIDataItem) == 0x10, "UIDataItem size mismatch");

// PDB TI: 0x99a5 / size: 0x44 (68 bytes)
struct UIDataDefn {
    uint16_t numberID;          // 0x00
    uint16_t textID;            // 0x02
    UIItem* drawItems;          // 0x04
    UIItem* disabledItems;      // 0x08
    UIItem* selectedItems;      // 0x0c
    signed char isEnabled;      // 0x10
    signed char isSelected;     // 0x11
    uint8_t pad12[2];           // 0x12
    float drawAnchorX;          // 0x14
    float drawAnchorY;          // 0x18
    uint16_t commandFnID;       // 0x1c
    uint16_t processFnID;       // 0x1e
    int commandParam;           // 0x20
    char commandTextParam[32];  // 0x24
};
static_assert(sizeof(UIDataDefn) == 0x44, "UIDataDefn size mismatch");

struct UIDataListRun {
    UIDataItem** dynItems;
    int dynItemCount;
    int dynItemCapacity;
    int selectedIndex;
    int firstVisibleIndex;
    bool isOpen;
};

// PDB TI: 0x9996 / size: 0x2c (44 bytes)
struct UIDataList {
    uint16_t dataListType;        // 0x00
    uint16_t interItemSpace;      // 0x02
    uint16_t dataListFlags;       // 0x04
    uint16_t maxDisplayedItems;   // 0x06
    float anchorX;                // 0x08
    float anchorY;                // 0x0c
    UIDataItem* itemTemplate;     // 0x10
    UIItem* selector;             // 0x14
    UIItem* closedItems;          // 0x18
    UIScrollbar* scrollbar;       // 0x1c
    UIItem* backgroundItems;      // 0x20
    UIDataListRun* runDataList;   // 0x24
    int dataDefnCount;            // 0x28

    UIDataDefn** GetDataDefns()
    {
        return reinterpret_cast<UIDataDefn**>(this + 1);
    }

    void Init();                                    // PDB: 0x004eb270
    void DestroyDynItems();                         // PDB: 0x004eb3a0
    void AllocateRunData();                         // PDB: 0x004eb460
    UIDataItem* AddItem();                          // PDB: 0x004eb520
    UIDataItem* AddDataDefnItem(UIDataDefn* defn);  // PDB: 0x004eb5f0
    void StartAnim(int animID);                     // PDB: 0x004eb6b0
    void SelectItem(int index);                     // PDB: 0x004eb740
    void RefreshItems();                            // PDB: 0x004eb960
    void Draw(float offX, float offY);              // PDB: 0x004eba50
    void Destroy();                                 // PDB: 0x004ebdc0
    void Close();                                   // PDB: 0x004ebe50
    void SelectFirst();                             // PDB: 0x004ebe80
    void Process(int ctrl);                         // PDB: 0x004ebf00
    void Open();                                    // PDB: 0x004ec180
};
static_assert(sizeof(UIDataList) == 0x2c, "UIDataList size mismatch");

#endif // GAME_MENU_UIDATALIST_H
