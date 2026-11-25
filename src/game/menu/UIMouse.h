#ifndef GAME_MENU_UIMOUSE_H
#define GAME_MENU_UIMOUSE_H

#include <cstdint>

struct UIMenu;
struct UIMenuItem;
struct UIItemMeter;
struct UIItemDataList;
struct UIItemTextLog;
struct UIScrollbar;

namespace UIMouse {

enum RegionType {
    REGION_NONE = 0,
    REGION_MENU_ITEM,
    REGION_MULTI_MENU_ITEMS,
    REGION_METER,
    REGION_DATA_ITEM,
    REGION_DATA_DEFN,
    REGION_SCROLLBAR,
    REGION_SCROLLBAR_TEXTLOG
};

struct Region {
    RegionType type;
    float x0;
    float y0;
    float x1;
    float y1;
    void* target;
    int index;
    int aux;
};

static const int MAX_REGIONS = 256;

extern bool m_DrawRegions;
extern Region m_Regions[MAX_REGIONS];
extern int m_NumRegions;
extern bool m_GetRegions;
extern float m_LastMouseX;
extern float m_LastMouseY;
extern bool m_RightArrowClicked;
extern bool m_LeftArrowClicked;
extern bool m_LeftClick;

void StartGetRegions();                                                                  // PDB: 0x004f78b0
int AddRegion(float x0, float y0, float x1, float y1);                                   // PDB: 0x004f78d0
void SetRegionTypeMenuItem(int regionIdx, UIMenu* menu, int itemIndex);                  // PDB: 0x004f7970
void SetRegionTypeMultiMenuItems(int regionIdx, UIMenu* menu, int startIdx, int count);  // PDB: 0x004f79b0
void SetRegionTypeMeter(int regionIdx, UIItemMeter* meter);                              // PDB: 0x004f7a00
void UpdateRegionTypeMeter(int regionIdx, float x0, float y0, float x1, float y1);       // PDB: 0x004f7a40
void SetRegionTypeDataItem(int regionIdx, UIItemDataList* list, int itemIndex);          // PDB: 0x004f7a90
void UpdateRegionTypeDataItem(int regionIdx, float x0, float y0, float x1, float y1);    // PDB: 0x004f7ae0
void SetRegionTypeDataDefn(int regionIdx, UIItemDataList* list, int defnIndex);          // PDB: 0x004f7b30
void UpdateRegionTypeDataDefn(int regionIdx, float x0, float y0, float x1, float y1);    // PDB: 0x004f7b80
void SetRegionTypeScrollbar(int regionIdx, UIScrollbar* scrollbar, void* owner);         // PDB: 0x004f7bd0
void UpdateRegionTypeScrollbar(int regionIdx, float x0, float y0, float x1, float y1);   // PDB: 0x004f7c30
void UpdateRegionTypeScrollbarTextLog(int regionIdx, UIItemTextLog* textLog);            // PDB: 0x004f7c50
int ProcessHit(float mouseX, float mouseY, bool clicked);                                // PDB: 0x004f7c80
bool LeftArrowClicked();                                                                 // PDB: 0x004f8560
bool RightArrowClicked();                                                                // PDB: 0x004f8580
bool LeftClickSuperSpecialUltraDeluxe();                                                 // PDB: 0x004f85a0
void DrawRegions();                                                                      // PDB: 0x004f85c0
void EndGetRegions();                                                                    // PDB: 0x004f8820

} // namespace UIMouse

#endif // GAME_MENU_UIMOUSE_H
