#ifndef GAME_MENU_UIMOUSE_H
#define GAME_MENU_UIMOUSE_H

#include <cstddef>
#include <cstdint>

struct UIMenu;
struct UIMenuItem;
struct UIItemMeter;
struct UIDataList;
struct UIDataItem;
struct UIDataDefn;
struct UIScrollbar;
struct UIItemTextLog;

namespace UIMouse {

// PDB: UIMouse::RegionType (ti=0x99be)
enum RegionType : int32_t {
    UI_REGION_NONE         = 0,
    UI_REGION_MENUITEM     = 1,
    UI_REGION_METER        = 2,
    UI_REGION_DATAITEM     = 3,
    UI_REGION_DATADEFN     = 4,
    UI_REGION_SCROLLBAR    = 5,
    UI_REGION_SCROLLBAR_TL = 6,
    UI_REGION_ARROW_LEFT   = 7,
    UI_REGION_ARROW_RIGHT  = 8
};

// PDB: UIMouse::Region (ti=0x9aa0, size 0x40 = 64 bytes)
struct Region {
    float          m_x1;        // +0x00
    float          m_y1;        // +0x04
    float          m_x2;        // +0x08
    float          m_y2;        // +0x0c
    RegionType     m_Type;      // +0x10
    UIMenu*        m_Menu;      // +0x14
    UIMenuItem*    m_MenuItem;  // +0x18
    UIItemMeter*   m_Meter;     // +0x1c
    UIDataList*    m_DataList;  // +0x20
    UIDataItem*    m_DataItem;  // +0x24
    UIDataDefn*    m_DataDefn;  // +0x28
    UIScrollbar*   m_Scrollbar; // +0x2c
    UIItemTextLog* m_TextLog;   // +0x30
    float          m_BarY;      // +0x34
    float          m_BarHeight; // +0x38
    float          m_HoldY;     // +0x3c
};

static_assert(sizeof(Region) == 0x40, "UIMouse::Region size mismatch");
static_assert(offsetof(Region, m_x1)        == 0x00, "UIMouse::Region::m_x1 offset mismatch");
static_assert(offsetof(Region, m_y1)        == 0x04, "UIMouse::Region::m_y1 offset mismatch");
static_assert(offsetof(Region, m_x2)        == 0x08, "UIMouse::Region::m_x2 offset mismatch");
static_assert(offsetof(Region, m_y2)        == 0x0c, "UIMouse::Region::m_y2 offset mismatch");
static_assert(offsetof(Region, m_Type)      == 0x10, "UIMouse::Region::m_Type offset mismatch");
static_assert(offsetof(Region, m_Menu)      == 0x14, "UIMouse::Region::m_Menu offset mismatch");
static_assert(offsetof(Region, m_MenuItem)  == 0x18, "UIMouse::Region::m_MenuItem offset mismatch");
static_assert(offsetof(Region, m_Meter)     == 0x1c, "UIMouse::Region::m_Meter offset mismatch");
static_assert(offsetof(Region, m_DataList)  == 0x20, "UIMouse::Region::m_DataList offset mismatch");
static_assert(offsetof(Region, m_DataItem)  == 0x24, "UIMouse::Region::m_DataItem offset mismatch");
static_assert(offsetof(Region, m_DataDefn)  == 0x28, "UIMouse::Region::m_DataDefn offset mismatch");
static_assert(offsetof(Region, m_Scrollbar) == 0x2c, "UIMouse::Region::m_Scrollbar offset mismatch");
static_assert(offsetof(Region, m_TextLog)   == 0x30, "UIMouse::Region::m_TextLog offset mismatch");
static_assert(offsetof(Region, m_BarY)      == 0x34, "UIMouse::Region::m_BarY offset mismatch");
static_assert(offsetof(Region, m_BarHeight) == 0x38, "UIMouse::Region::m_BarHeight offset mismatch");
static_assert(offsetof(Region, m_HoldY)     == 0x3c, "UIMouse::Region::m_HoldY offset mismatch");

static const int MAX_REGIONS = 128; // 128 * 0x40 = 0x2000 bytes (0x01114088..0x01116088)

void StartGetRegions();                                                                  // Retail: 0x004f5fc0 | PDB: 0x004f78b0
void AddRegion(float x1, float y1, float x2, float y2, RegionType type);                 // Retail: 0x004f5fe0 | PDB: 0x004f78d0
void SetRegionTypeMenuItem(UIMenu* menu, UIMenuItem* menuItem);                          // Retail: 0x004f6080 | PDB: 0x004f7970
void SetRegionTypeMultiMenuItems(UIMenu* menu, UIMenuItem* menuItem);                    // Retail: 0x004f60c0 | PDB: 0x004f79b0
void SetRegionTypeMeter(UIItemMeter* meter);                                             // Retail: 0x004f6110 | PDB: 0x004f7a00
void UpdateRegionTypeMeter(UIMenu* menu, UIMenuItem* menuItem);                          // Retail: 0x004f6150 | PDB: 0x004f7a40
void SetRegionTypeDataItem(UIDataItem* dataItem);                                        // Retail: 0x004f61a0 | PDB: 0x004f7a90
void UpdateRegionTypeDataItem(UIDataList* dataList);                                     // Retail: 0x004f61f0 | PDB: 0x004f7ae0
void SetRegionTypeDataDefn(UIDataDefn* dataDefn);                                        // Retail: 0x004f6240 | PDB: 0x004f7b30
void UpdateRegionTypeDataDefn(UIDataList* dataList);                                     // Retail: 0x004f6290 | PDB: 0x004f7b80
void SetRegionTypeScrollbar(UIScrollbar* scrollbar, float barY, float barHeight);        // Retail: 0x004f62e0 | PDB: 0x004f7bd0
void UpdateRegionTypeScrollbar(UIDataList* dataList);                                    // Retail: 0x004f6340 | PDB: 0x004f7c30
void UpdateRegionTypeScrollbarTextLog(UIItemTextLog* textLog);                           // Retail: 0x004f6360 | PDB: 0x004f7c50
void ProcessHit();                                                                       // Retail: 0x004f6390 | PDB: 0x004f7c80
bool LeftArrowClicked();                                                                 // Retail: 0x004f6ca0 | PDB: 0x004f8560
bool RightArrowClicked();                                                                // Retail: 0x004f6cc0 | PDB: 0x004f8580
bool LeftClickSuperSpecialUltraDeluxe();                                                 // Retail: 0x004f6ce0 | PDB: 0x004f85a0
void DrawRegions();                                                                      // /OPT:REF stripped  | PDB: 0x004f85c0
void EndGetRegions();                                                                    // Retail: 0x004f6d00 | PDB: 0x004f8820

} // namespace UIMouse

#endif // GAME_MENU_UIMOUSE_H
