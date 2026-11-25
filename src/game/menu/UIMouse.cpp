#include "game/menu/UIMouse.h"

#include "game/HUDMeter.h"

#include <cstring>

namespace UIMouse {

bool m_DrawRegions = false;
Region m_Regions[MAX_REGIONS];
int m_NumRegions = 0;
bool m_GetRegions = false;
float m_LastMouseX = 0.0f;
float m_LastMouseY = 0.0f;
bool m_RightArrowClicked = false;
bool m_LeftArrowClicked = false;
bool m_LeftClick = false;

static bool IsValidRegion(int idx)
{
    return idx >= 0 && idx < m_NumRegions && idx < MAX_REGIONS;
}

// PDB: 0x004f78b0
void StartGetRegions()
{
    m_NumRegions = 0;
    m_GetRegions = true;
}

// PDB: 0x004f78d0
int AddRegion(float x0, float y0, float x1, float y1)
{
    if (!m_GetRegions || m_NumRegions >= MAX_REGIONS) {
        return -1;
    }
    int idx = m_NumRegions++;
    Region& r = m_Regions[idx];
    std::memset(&r, 0, sizeof(r));
    r.type = REGION_NONE;
    r.x0 = x0;
    r.y0 = y0;
    r.x1 = x1;
    r.y1 = y1;
    return idx;
}

// PDB: 0x004f7970
void SetRegionTypeMenuItem(int regionIdx, UIMenu* menu, int itemIndex)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].type = REGION_MENU_ITEM;
    m_Regions[regionIdx].target = menu;
    m_Regions[regionIdx].index = itemIndex;
}

// PDB: 0x004f79b0
void SetRegionTypeMultiMenuItems(int regionIdx, UIMenu* menu, int startIdx, int count)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].type = REGION_MULTI_MENU_ITEMS;
    m_Regions[regionIdx].target = menu;
    m_Regions[regionIdx].index = startIdx;
    m_Regions[regionIdx].aux = count;
}

// PDB: 0x004f7a00
void SetRegionTypeMeter(int regionIdx, UIItemMeter* meter)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].type = REGION_METER;
    m_Regions[regionIdx].target = meter;
}

// PDB: 0x004f7a40
void UpdateRegionTypeMeter(int regionIdx, float x0, float y0, float x1, float y1)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].x0 = x0;
    m_Regions[regionIdx].y0 = y0;
    m_Regions[regionIdx].x1 = x1;
    m_Regions[regionIdx].y1 = y1;
}

// PDB: 0x004f7a90
void SetRegionTypeDataItem(int regionIdx, UIItemDataList* list, int itemIndex)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].type = REGION_DATA_ITEM;
    m_Regions[regionIdx].target = list;
    m_Regions[regionIdx].index = itemIndex;
}

// PDB: 0x004f7ae0
void UpdateRegionTypeDataItem(int regionIdx, float x0, float y0, float x1, float y1)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].x0 = x0;
    m_Regions[regionIdx].y0 = y0;
    m_Regions[regionIdx].x1 = x1;
    m_Regions[regionIdx].y1 = y1;
}

// PDB: 0x004f7b30
void SetRegionTypeDataDefn(int regionIdx, UIItemDataList* list, int defnIndex)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].type = REGION_DATA_DEFN;
    m_Regions[regionIdx].target = list;
    m_Regions[regionIdx].index = defnIndex;
}

// PDB: 0x004f7b80
void UpdateRegionTypeDataDefn(int regionIdx, float x0, float y0, float x1, float y1)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].x0 = x0;
    m_Regions[regionIdx].y0 = y0;
    m_Regions[regionIdx].x1 = x1;
    m_Regions[regionIdx].y1 = y1;
}

// PDB: 0x004f7bd0
void SetRegionTypeScrollbar(int regionIdx, UIScrollbar* scrollbar, void* owner)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].type = REGION_SCROLLBAR;
    m_Regions[regionIdx].target = scrollbar;
    m_Regions[regionIdx].aux = static_cast<int>(reinterpret_cast<uintptr_t>(owner));
}

// PDB: 0x004f7c30
void UpdateRegionTypeScrollbar(int regionIdx, float x0, float y0, float x1, float y1)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].x0 = x0;
    m_Regions[regionIdx].y0 = y0;
    m_Regions[regionIdx].x1 = x1;
    m_Regions[regionIdx].y1 = y1;
}

// PDB: 0x004f7c50
void UpdateRegionTypeScrollbarTextLog(int regionIdx, UIItemTextLog* textLog)
{
    if (!IsValidRegion(regionIdx)) {
        return;
    }
    m_Regions[regionIdx].type = REGION_SCROLLBAR_TEXTLOG;
    m_Regions[regionIdx].target = textLog;
}

// PDB: 0x004f7c80
int ProcessHit(float mouseX, float mouseY, bool clicked)
{
    m_LastMouseX = mouseX;
    m_LastMouseY = mouseY;
    m_LeftClick = clicked;
    m_LeftArrowClicked = false;
    m_RightArrowClicked = false;

    for (int i = m_NumRegions - 1; i >= 0; --i) {
        const Region& r = m_Regions[i];
        if (mouseX >= r.x0 && mouseX <= r.x1 && mouseY >= r.y0 && mouseY <= r.y1) {
            if (clicked && r.type == REGION_METER) {
                float midX = 0.5f * (r.x0 + r.x1);
                if (mouseX < midX) {
                    m_LeftArrowClicked = true;
                } else {
                    m_RightArrowClicked = true;
                }
            }
            return i;
        }
    }
    return -1;
}

// PDB: 0x004f8560
bool LeftArrowClicked()
{
    bool v = m_LeftArrowClicked;
    m_LeftArrowClicked = false;
    return v;
}

// PDB: 0x004f8580
bool RightArrowClicked()
{
    bool v = m_RightArrowClicked;
    m_RightArrowClicked = false;
    return v;
}

// PDB: 0x004f85a0
bool LeftClickSuperSpecialUltraDeluxe()
{
    bool v = m_LeftClick;
    m_LeftClick = false;
    return v;
}

// PDB: 0x004f85c0
void DrawRegions()
{
    if (!m_DrawRegions) {
        return;
    }
    HUDMeter meter;
    for (int i = 0; i < m_NumRegions; ++i) {
        const Region& r = m_Regions[i];
        meter.DrawRectARGB(r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0, 0x4000FFFFu, nullptr, 0.0f);
    }
}

// PDB: 0x004f8820
void EndGetRegions()
{
    m_GetRegions = false;
}

} // namespace UIMouse
