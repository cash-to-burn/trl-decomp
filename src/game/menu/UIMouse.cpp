// ============================================================================
// game/menu/UIMouse.cpp — Retail-verified decompilation of
// game/menu/UIMouse.obj
// Retail trl.exe range: 0x004f5fc0..0x004f6dd5 (18 live functions + 1 /OPT:REF)
// PDB module: game/menu/UIMouse.obj (tr7.pdb delta -0x18f0)
// ============================================================================

#include "game/menu/UIMouse.h"

namespace UIMouse {

namespace {

// Retail global addresses in trl.exe (.bss)
constexpr uintptr_t kAddr_GetRegions        = 0x01114078; // uint8_t
constexpr uintptr_t kAddr_LastMouseY        = 0x0111407c; // float
constexpr uintptr_t kAddr_LastMouseX        = 0x01114080; // float
constexpr uintptr_t kAddr_Regions           = 0x01114088; // Region[128]
constexpr uintptr_t kAddr_NumRegions        = 0x0111608c; // int32_t
constexpr uintptr_t kAddr_RightArrowClicked = 0x01116090; // uint8_t
constexpr uintptr_t kAddr_LeftArrowClicked  = 0x01116091; // uint8_t
constexpr uintptr_t kAddr_LeftClick         = 0x01116092; // uint8_t

// Screen scale factors used in EndGetRegions (0x004f6d23..0x004f6dc6)
constexpr uintptr_t kAddr_ScreenScaleX      = 0x010fc860; // float
constexpr uintptr_t kAddr_ScreenScaleY      = 0x010fc864; // float

inline uint8_t& GetRegionsFlag()        { return *reinterpret_cast<uint8_t*>(kAddr_GetRegions); }
inline float&   LastMouseY()            { return *reinterpret_cast<float*>(kAddr_LastMouseY); }
inline float&   LastMouseX()            { return *reinterpret_cast<float*>(kAddr_LastMouseX); }
inline Region*  RegionsArray()          { return reinterpret_cast<Region*>(kAddr_Regions); }
inline int32_t& NumRegions()            { return *reinterpret_cast<int32_t*>(kAddr_NumRegions); }
inline uint8_t& RightArrowClickedFlag() { return *reinterpret_cast<uint8_t*>(kAddr_RightArrowClicked); }
inline uint8_t& LeftArrowClickedFlag()  { return *reinterpret_cast<uint8_t*>(kAddr_LeftArrowClicked); }
inline uint8_t& LeftClickFlag()         { return *reinterpret_cast<uint8_t*>(kAddr_LeftClick); }

// Retail helper calls
inline bool Call_PCMOUSE_IsCursorVisible()
{
    return reinterpret_cast<bool (*)()>(0x00405280)();
}

inline void Call_PCMOUSE_HideCursor()
{
    reinterpret_cast<void (*)()>(0x004052a0)();
}

inline void Call_PCMOUSE_ShowCursor()
{
    reinterpret_cast<void (*)()>(0x004052b0)();
}

inline int Call_PCMOUSE_GetPos(float* outX, float* outY)
{
    return reinterpret_cast<int (*)(float*, float*)>(0x004052d0)(outX, outY);
}

inline uint32_t Call_PCMOUSE_GetButtonState(int button)
{
    return reinterpret_cast<uint32_t (*)(int)>(0x00405450)(button);
}

inline void Call_SetGameValue(int gameValueId, float value, bool notify)
{
    reinterpret_cast<void (*)(int, float, bool)>(0x00452570)(gameValueId, value, notify);
}

inline bool Call_UIMenu_IsFocused(void* menu)
{
    using Fn = bool (__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x004e4160)(menu);
}

inline bool Call_UIDataItem_IsEnabled(void* item)
{
    using Fn = bool (__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x004e96e0)(item);
}

inline bool Call_UIDataItem_IsSelected(void* item)
{
    using Fn = bool (__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x004e9700)(item);
}

inline void Call_UIDataItem_Process(void* item, void* dataList, int action)
{
    using Fn = void (__thiscall*)(void*, void*, int);
    reinterpret_cast<Fn>(0x004e9af0)(item, dataList, action);
}

inline void Call_UIDataDefn_Process(void* defn, void* dataList, int action)
{
    using Fn = void (__thiscall*)(void*, void*, int);
    reinterpret_cast<Fn>(0x004e9c50)(defn, dataList, action);
}

inline void Call_UIDataList_SelectIndex(void* dataList, int index)
{
    using Fn = void (__thiscall*)(void*, int);
    reinterpret_cast<Fn>(0x004ea250)(dataList, index);
}

inline int Call_TextLogNode_CountLines(void* node)
{
    using Fn = int (__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x004f2340)(node);
}

inline void Call_TextLog_ScrollDown(void* textLog, int lines)
{
    using Fn = void (__thiscall*)(void*, int);
    reinterpret_cast<Fn>(0x004f23d0)(textLog, lines);
}

inline void Call_TextLog_PreScrollDown(void* textLog)
{
    using Fn = void (__thiscall*)(void*);
    reinterpret_cast<Fn>(0x004f2460)(textLog);
}

inline void Call_TextLog_ScrollUp(void* textLog, int lines)
{
    using Fn = void (__thiscall*)(void*, int);
    reinterpret_cast<Fn>(0x004f2490)(textLog, lines);
}

inline void Call_TextLog_PreScrollUp(void* textLog)
{
    using Fn = void (__thiscall*)(void*);
    reinterpret_cast<Fn>(0x004f2530)(textLog);
}

inline bool Call_UIMenuItem_IsEnabled(void* item)
{
    using Fn = bool (__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x004f3910)(item);
}

inline void Call_UIMenu_Focus(void* menu)
{
    using Fn = void (__thiscall*)(void*);
    reinterpret_cast<Fn>(0x004f3e40)(menu);
}

inline void Call_UIMenu_SelectItem(void* menu, int index, int flags)
{
    using Fn = void (__thiscall*)(void*, int, int);
    reinterpret_cast<Fn>(0x004f48c0)(menu, index, flags);
}

inline void Call_UIMenu_UpdateSubmenu(void* submenu)
{
    using Fn = void (__thiscall*)(void*);
    reinterpret_cast<Fn>(0x004f4a70)(submenu);
}

inline void Call_UIMenu_ProcessInput(void* menu, void* targetMenu, int action)
{
    using Fn = void (__thiscall*)(void*, void*, int);
    reinterpret_cast<Fn>(0x004f5280)(menu, targetMenu, action);
}

inline bool Call_UIScreen_IsMenuOpen()
{
    return reinterpret_cast<bool (*)()>(0x004f7040)();
}

inline bool Call_UIScreen_IsInputActive()
{
    return reinterpret_cast<bool (*)()>(0x004f7080)();
}

inline bool Call_UIScreen_IsTransitioning()
{
    return reinterpret_cast<bool (*)()>(0x004f70a0)();
}

inline int Call_UIScreen_GetActiveScreenID()
{
    return reinterpret_cast<int (*)()>(0x004f7140)();
}

inline uint8_t* BytePtr(void* p)
{
    return reinterpret_cast<uint8_t*>(p);
}

} // namespace

// Retail: 0x004f5fc0 | PDB: 0x004f78b0
void StartGetRegions()
{
    GetRegionsFlag() = 1;
    NumRegions() = 0;
}

// Retail: 0x004f5fe0 | PDB: 0x004f78d0
void AddRegion(float x1, float y1, float x2, float y2, RegionType type)
{
    if (GetRegionsFlag() == 0) {
        return;
    }

    int32_t idx = NumRegions();
    Region& r = RegionsArray()[idx];
    r.m_x1        = x1;
    r.m_y1        = y1;
    r.m_x2        = x2;
    r.m_y2        = y2;
    r.m_Type      = type;
    r.m_Menu      = nullptr;
    r.m_MenuItem  = nullptr;
    r.m_Meter     = nullptr;
    r.m_DataList  = nullptr;
    r.m_DataItem  = nullptr;
    r.m_DataDefn  = nullptr;
    r.m_Scrollbar = nullptr;
    r.m_TextLog   = nullptr;
    r.m_BarY      = 0.0f;
    r.m_BarHeight = 0.0f;

    NumRegions() = idx + 1;
}

// Retail: 0x004f6080 (SecuROM-virtualized) | PDB: 0x004f7970
void SetRegionTypeMenuItem(UIMenu* menu, UIMenuItem* menuItem)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    int32_t count = NumRegions();
    if (count <= 0) {
        return;
    }
    Region& r = RegionsArray()[count - 1];
    r.m_Type     = UI_REGION_MENUITEM;
    r.m_Menu     = menu;
    r.m_MenuItem = menuItem;
}

// Retail: 0x004f60c0 (SecuROM-virtualized) | PDB: 0x004f79b0
void SetRegionTypeMultiMenuItems(UIMenu* menu, UIMenuItem* menuItem)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    Region* regions = RegionsArray();
    for (int32_t i = NumRegions() - 1; i >= 0; --i) {
        if (regions[i].m_Type != UI_REGION_NONE) {
            break;
        }
        regions[i].m_Type     = UI_REGION_MENUITEM;
        regions[i].m_Menu     = menu;
        regions[i].m_MenuItem = menuItem;
    }
}

// Retail: 0x004f6110 | PDB: 0x004f7a00
void SetRegionTypeMeter(UIItemMeter* meter)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    int32_t count = NumRegions();
    if (count <= 0) {
        return;
    }
    Region& r = RegionsArray()[count - 1];
    r.m_Type     = UI_REGION_METER;
    r.m_Menu     = nullptr;
    r.m_MenuItem = nullptr;
    r.m_Meter    = meter;
}

// Retail: 0x004f6150 (SecuROM-virtualized) | PDB: 0x004f7a40
void UpdateRegionTypeMeter(UIMenu* menu, UIMenuItem* menuItem)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    Region* regions = RegionsArray();
    for (int32_t i = NumRegions() - 1; i >= 0; --i) {
        if (regions[i].m_Type == UI_REGION_METER && regions[i].m_Menu == nullptr) {
            regions[i].m_Menu     = menu;
            regions[i].m_MenuItem = menuItem;
        }
    }
}

// Retail: 0x004f61a0 | PDB: 0x004f7a90
void SetRegionTypeDataItem(UIDataItem* dataItem)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    int32_t count = NumRegions();
    if (count <= 0) {
        return;
    }
    Region& r = RegionsArray()[count - 1];
    r.m_Type     = UI_REGION_DATAITEM;
    r.m_Menu     = nullptr;
    r.m_MenuItem = nullptr;
    r.m_Meter    = nullptr;
    r.m_DataList = nullptr;
    r.m_DataItem = dataItem;
}

// Retail: 0x004f61f0 (SecuROM-virtualized) | PDB: 0x004f7ae0
void UpdateRegionTypeDataItem(UIDataList* dataList)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    Region* regions = RegionsArray();
    for (int32_t i = NumRegions() - 1; i >= 0; --i) {
        if (regions[i].m_Type == UI_REGION_DATAITEM && regions[i].m_DataList == nullptr) {
            regions[i].m_DataList = dataList;
        }
    }
}

// Retail: 0x004f6240 | PDB: 0x004f7b30
void SetRegionTypeDataDefn(UIDataDefn* dataDefn)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    int32_t count = NumRegions();
    if (count <= 0) {
        return;
    }
    Region& r = RegionsArray()[count - 1];
    r.m_Type     = UI_REGION_DATADEFN;
    r.m_Menu     = nullptr;
    r.m_MenuItem = nullptr;
    r.m_Meter    = nullptr;
    r.m_DataList = nullptr;
    r.m_DataItem = nullptr;
    r.m_DataDefn = dataDefn;
}

// Retail: 0x004f6290 (SecuROM-virtualized) | PDB: 0x004f7b80
void UpdateRegionTypeDataDefn(UIDataList* dataList)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    Region* regions = RegionsArray();
    for (int32_t i = NumRegions() - 1; i >= 0; --i) {
        if (regions[i].m_Type == UI_REGION_DATADEFN && regions[i].m_DataList == nullptr) {
            regions[i].m_DataList = dataList;
        }
    }
}

// Retail: 0x004f62e0 | PDB: 0x004f7bd0
void SetRegionTypeScrollbar(UIScrollbar* scrollbar, float barY, float barHeight)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    int32_t count = NumRegions();
    if (count <= 0) {
        return;
    }
    Region& r = RegionsArray()[count - 1];
    r.m_Type      = UI_REGION_SCROLLBAR;
    r.m_Menu      = nullptr;
    r.m_MenuItem  = nullptr;
    r.m_Meter     = nullptr;
    r.m_DataList  = nullptr;
    r.m_DataItem  = nullptr;
    r.m_Scrollbar = scrollbar;
    r.m_BarY      = barY;
    r.m_BarHeight = barHeight;
}

// Retail: 0x004f6340 (SecuROM-virtualized) | PDB: 0x004f7c30
void UpdateRegionTypeScrollbar(UIDataList* dataList)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    int32_t count = NumRegions();
    if (count <= 0) {
        return;
    }
    Region& r = RegionsArray()[count - 1];
    if (r.m_Type == UI_REGION_SCROLLBAR) {
        r.m_DataList = dataList;
    }
}

// Retail: 0x004f6360 (SecuROM-virtualized) | PDB: 0x004f7c50
void UpdateRegionTypeScrollbarTextLog(UIItemTextLog* textLog)
{
    if (GetRegionsFlag() == 0) {
        return;
    }
    int32_t count = NumRegions();
    if (count <= 0) {
        return;
    }
    Region& r = RegionsArray()[count - 1];
    r.m_Type    = UI_REGION_SCROLLBAR_TL;
    r.m_TextLog = textLog;
}

// Retail: 0x004f6390 | PDB: 0x004f7c80
void ProcessHit()
{
    if (!Call_UIScreen_IsMenuOpen() ||
        !Call_UIScreen_IsInputActive() ||
        Call_UIScreen_GetActiveScreenID() == 0x18) {
        Call_PCMOUSE_HideCursor();
        return;
    }

    if (Call_UIScreen_IsTransitioning()) {
        return;
    }

    bool clicked = ((Call_PCMOUSE_GetButtonState(0) >> 1) & 1u) != 0;
    bool held    = ((Call_PCMOUSE_GetButtonState(0) >> 3) & 1u) != 0;

    float mx = 0.0f;
    float my = 0.0f;
    bool moved = (Call_PCMOUSE_GetPos(&mx, &my) != 0);

    if (Call_UIScreen_GetActiveScreenID() == 0x0d && clicked) {
        LeftClickFlag() = 1;
    }

    if (!Call_PCMOUSE_IsCursorVisible()) {
        if (moved) {
            Call_PCMOUSE_ShowCursor();
        }
        return;
    }

    LastMouseY() = my;
    LastMouseX() = mx;

    Region* regions = RegionsArray();
    for (uint32_t i = 0; i < static_cast<uint32_t>(NumRegions()); ++i) {
        Region& r = regions[i];
        float x1 = r.m_x1;
        float y1 = r.m_y1;
        float x2 = r.m_x2;
        float y2 = r.m_y2;

        Call_PCMOUSE_GetPos(&mx, &my);

        switch (r.m_Type) {
        case UI_REGION_MENUITEM: {
            if (mx < x1 || mx > x2 || my < y1 || my > y2) {
                break;
            }
            void* menu = r.m_Menu;
            void* item = r.m_MenuItem;
            void* runtime = *reinterpret_cast<void**>(BytePtr(menu) + 0x14);
            if (runtime == nullptr) {
                break;
            }
            uint32_t itemCount = *reinterpret_cast<uint32_t*>(BytePtr(menu) + 0x24);
            void** items = reinterpret_cast<void**>(BytePtr(menu) + 0x28);
            for (uint32_t idx = 0; idx < itemCount; ++idx) {
                if (items[idx] == item && Call_UIMenuItem_IsEnabled(item)) {
                    void* curRuntime = *reinterpret_cast<void**>(BytePtr(menu) + 0x14);
                    if (*reinterpret_cast<uint32_t*>(BytePtr(curRuntime) + 0x04) != idx) {
                        Call_UIMenu_SelectItem(menu, static_cast<int>(idx), 0);
                    }
                    void* submenu = *reinterpret_cast<void**>(BytePtr(item) + 0x60);
                    if (submenu != nullptr) {
                        Call_UIMenu_UpdateSubmenu(submenu);
                    }
                    if (!Call_UIMenu_IsFocused(menu)) {
                        Call_UIMenu_Focus(menu);
                    }
                    if (clicked && *reinterpret_cast<int16_t*>(BytePtr(item) + 0x16) != 2) {
                        Call_UIMenu_ProcessInput(menu, menu, 5);
                    }
                    break;
                }
            }
            break;
        }

        case UI_REGION_METER: {
            void* menu = r.m_Menu;
            void* item = r.m_MenuItem;
            if (menu == nullptr || item == nullptr) {
                break;
            }
            if (x1 - 0.01f > mx || x2 + 0.01f < mx || y1 - 0.01f > my || y2 + 0.01f < my) {
                break;
            }
            uint32_t itemCount = *reinterpret_cast<uint32_t*>(BytePtr(menu) + 0x24);
            void** items = reinterpret_cast<void**>(BytePtr(menu) + 0x28);
            for (uint32_t idx = 0; idx < itemCount; ++idx) {
                if (items[idx] == item && Call_UIMenuItem_IsEnabled(item)) {
                    void* curRuntime = *reinterpret_cast<void**>(BytePtr(menu) + 0x14);
                    if (*reinterpret_cast<uint32_t*>(BytePtr(curRuntime) + 0x04) != idx) {
                        Call_UIMenu_SelectItem(menu, static_cast<int>(idx), 0);
                    }
                    void* submenu = *reinterpret_cast<void**>(BytePtr(item) + 0x60);
                    if (submenu != nullptr) {
                        Call_UIMenu_UpdateSubmenu(submenu);
                    }
                    if (!Call_UIMenu_IsFocused(menu)) {
                        Call_UIMenu_Focus(menu);
                    }
                    break;
                }
            }
            if (held) {
                float t = (mx - r.m_x1) / (r.m_x2 - r.m_x1);
                if (t < 0.0f) {
                    t = 0.0f;
                } else if (t > 1.0f) {
                    t = 1.0f;
                }
                void* meter = r.m_Meter;
                float minVal = *reinterpret_cast<float*>(BytePtr(meter) + 0x34);
                float maxVal = *reinterpret_cast<float*>(BytePtr(meter) + 0x38);
                int16_t gameValueId = *reinterpret_cast<int16_t*>(BytePtr(meter) + 0x0c);
                Call_SetGameValue(gameValueId, minVal + (maxVal - minVal) * t, true);
            }
            break;
        }

        case UI_REGION_DATAITEM: {
            if (mx < x1 || mx > x2 || my < y1 || my > y2) {
                break;
            }
            void* list = r.m_DataList;
            void* dataItem = r.m_DataItem;
            if (list == nullptr) {
                break;
            }
            void* run = *reinterpret_cast<void**>(BytePtr(list) + 0x24);
            if (run == nullptr || *reinterpret_cast<void**>(BytePtr(run) + 0x04) == nullptr || dataItem == nullptr) {
                break;
            }
            for (uint32_t idx = 0; idx < *reinterpret_cast<uint32_t*>(BytePtr(run) + 0x20); ++idx) {
                void** items = *reinterpret_cast<void***>(BytePtr(run) + 0x24);
                if (items[idx] == dataItem) {
                    void* ownerMenu = *reinterpret_cast<void**>(BytePtr(run) + 0x04);
                    if (!Call_UIMenu_IsFocused(ownerMenu)) {
                        Call_UIMenu_Focus(ownerMenu);
                    }
                    if (Call_UIDataItem_IsEnabled(dataItem)) {
                        if (!Call_UIDataItem_IsSelected(dataItem)) {
                            Call_UIDataList_SelectIndex(list, static_cast<int>(idx));
                        }
                        if (clicked) {
                            Call_UIDataItem_Process(dataItem, list, 5);
                        }
                    }
                }
                run = *reinterpret_cast<void**>(BytePtr(list) + 0x24);
            }
            break;
        }

        case UI_REGION_DATADEFN: {
            if (mx < x1 || mx > x2 || my < y1 || my > y2) {
                break;
            }
            void* list = r.m_DataList;
            void* defn = r.m_DataDefn;
            void* run = *reinterpret_cast<void**>(BytePtr(list) + 0x24);
            for (uint32_t idx = 0; idx < *reinterpret_cast<uint32_t*>(BytePtr(run) + 0x20); ++idx) {
                void** items = *reinterpret_cast<void***>(BytePtr(run) + 0x24);
                if (items[idx] == defn) {
                    void* ownerMenu = *reinterpret_cast<void**>(BytePtr(run) + 0x04);
                    if (!Call_UIMenu_IsFocused(ownerMenu)) {
                        Call_UIMenu_Focus(ownerMenu);
                    }
                    if (*reinterpret_cast<uint8_t*>(BytePtr(defn) + 0x10) != 0) {
                        if (*reinterpret_cast<uint8_t*>(BytePtr(defn) + 0x11) == 0) {
                            Call_UIDataList_SelectIndex(list, static_cast<int>(idx));
                        }
                        if (clicked) {
                            Call_UIDataDefn_Process(defn, list, 5);
                        }
                    }
                }
                run = *reinterpret_cast<void**>(BytePtr(list) + 0x24);
            }
            break;
        }

        case UI_REGION_SCROLLBAR: {
            if (x1 - 0.01f > mx || x2 + 0.01f < mx || y1 - 0.02f > my || y2 + 0.01f < my) {
                break;
            }
            if (clicked) {
                if (my >= r.m_BarY && my <= r.m_BarY + r.m_BarHeight) {
                    r.m_HoldY = (my - r.m_BarY) + 1.0e-6f;
                } else {
                    r.m_HoldY = 0.0f;
                }
            }
            if (!held || r.m_HoldY == 0.0f) {
                r.m_HoldY = 0.0f;
                break;
            }
            void* list = r.m_DataList;
            if (list == nullptr) {
                break;
            }
            float adjY = my - r.m_HoldY;
            void* run = *reinterpret_cast<void**>(BytePtr(list) + 0x24);
            int32_t maxVis = *reinterpret_cast<int16_t*>(BytePtr(list) + 0x06);
            int32_t total = *reinterpret_cast<int32_t*>(BytePtr(run) + 0x1c);
            if (total <= maxVis) {
                break;
            }
            int32_t maxTop = total - maxVis;
            int32_t topIdx = static_cast<int32_t>(
                ((adjY - r.m_y1) / (r.m_y2 - r.m_y1 - r.m_BarHeight)) * static_cast<float>(maxTop) + 1.0f);
            if (topIdx < 0) {
                topIdx = 0;
            } else if (topIdx >= maxTop) {
                topIdx = maxTop;
            }

            run = *reinterpret_cast<void**>(BytePtr(list) + 0x24);
            int32_t curSel = *reinterpret_cast<int32_t*>(BytePtr(run) + 0x18);
            if (curSel < topIdx) {
                if (*reinterpret_cast<void**>(BytePtr(list) + 0x10) != nullptr) {
                    void** items = *reinterpret_cast<void***>(BytePtr(run) + 0x24);
                    void* item = items[topIdx];
                    if (Call_UIDataItem_IsEnabled(item) || *reinterpret_cast<uint8_t*>(BytePtr(item) + 0x10) != 0) {
                        Call_UIDataList_SelectIndex(list, topIdx);
                    }
                }
            } else {
                int32_t lastVis = topIdx + maxVis - 1;
                if (curSel >= lastVis && *reinterpret_cast<void**>(BytePtr(list) + 0x10) != nullptr) {
                    void** items = *reinterpret_cast<void***>(BytePtr(run) + 0x24);
                    void* item = items[lastVis];
                    if (Call_UIDataItem_IsEnabled(item) || *reinterpret_cast<uint8_t*>(BytePtr(item) + 0x10) != 0) {
                        Call_UIDataList_SelectIndex(list, lastVis);
                    }
                }
            }
            void* updatedRun = *reinterpret_cast<void**>(BytePtr(list) + 0x24);
            *reinterpret_cast<int32_t*>(BytePtr(updatedRun) + 0x14) = topIdx;
            break;
        }

        case UI_REGION_SCROLLBAR_TL: {
            if (x1 - 0.01f > mx || x2 + 0.01f < mx || y1 - 0.02f > my || y2 + 0.01f < my) {
                break;
            }
            if (clicked) {
                if (my >= r.m_BarY && my <= r.m_BarY + r.m_BarHeight) {
                    r.m_HoldY = (my - r.m_BarY) + 1.0e-6f;
                } else {
                    r.m_HoldY = 0.0f;
                }
            }
            if (!held || r.m_HoldY == 0.0f) {
                r.m_HoldY = 0.0f;
                break;
            }
            void* textLog = r.m_TextLog;
            float adjY = my - r.m_HoldY;
            float frac = (adjY - r.m_y1) / (r.m_y2 - r.m_y1 - r.m_BarHeight);
            if (textLog == nullptr) {
                break;
            }
            void* visNode   = *reinterpret_cast<void**>(BytePtr(textLog) + 0x30);
            void* aboveNode = *reinterpret_cast<void**>(BytePtr(textLog) + 0x2c);
            void* belowNode = *reinterpret_cast<void**>(BytePtr(textLog) + 0x34);
            int32_t visLines   = (visNode   != nullptr) ? Call_TextLogNode_CountLines(visNode)   : 0;
            int32_t aboveLines = (aboveNode != nullptr) ? Call_TextLogNode_CountLines(aboveNode) : 0;
            int32_t belowLines = (belowNode != nullptr) ? Call_TextLogNode_CountLines(belowNode) : 0;

            int32_t scrollable = aboveLines + belowLines;
            int32_t totalLines = scrollable + visLines;
            int32_t target = static_cast<int32_t>(static_cast<float>(scrollable) * frac + 1.0f);
            if (target < 0) {
                target = 0;
            } else if (target > totalLines - visLines) {
                target = totalLines - visLines;
            }

            if (target < aboveLines) {
                Call_TextLog_PreScrollUp(textLog);
                Call_TextLog_ScrollUp(textLog, 1);
            } else if (target > aboveLines) {
                Call_TextLog_PreScrollDown(textLog);
                Call_TextLog_ScrollDown(textLog, 1);
            }
            break;
        }

        case UI_REGION_ARROW_LEFT: {
            if (mx >= x1 && mx <= x2 && my >= y1 && my <= y2) {
                LeftArrowClickedFlag() = clicked ? 1 : 0;
            }
            break;
        }

        case UI_REGION_ARROW_RIGHT: {
            if (mx >= x1 && mx <= x2 && my >= y1 && my <= y2) {
                RightArrowClickedFlag() = clicked ? 1 : 0;
            }
            break;
        }

        default:
            break;
        }
    }
}

// Retail: 0x004f6ca0 | PDB: 0x004f8560
bool LeftArrowClicked()
{
    if (LeftArrowClickedFlag() != 0) {
        LeftArrowClickedFlag() = 0;
        return true;
    }
    return false;
}

// Retail: 0x004f6cc0 | PDB: 0x004f8580
bool RightArrowClicked()
{
    if (RightArrowClickedFlag() != 0) {
        RightArrowClickedFlag() = 0;
        return true;
    }
    return false;
}

// Retail: 0x004f6ce0 | PDB: 0x004f85a0
bool LeftClickSuperSpecialUltraDeluxe()
{
    if (LeftClickFlag() != 0) {
        LeftClickFlag() = 0;
        return true;
    }
    return false;
}

// Retail: /OPT:REF dead-stripped (0 bytes between 0x004f6cf5 and 0x004f6d00) | PDB: 0x004f85c0
void DrawRegions()
{
}

// Retail: 0x004f6d00 | PDB: 0x004f8820
void EndGetRegions()
{
    int screenId = Call_UIScreen_GetActiveScreenID();
    if (screenId >= 0x1bee && Call_UIScreen_GetActiveScreenID() <= 0x1bf5) {
        float scaleX = *reinterpret_cast<float*>(kAddr_ScreenScaleX);
        float scaleY = *reinterpret_cast<float*>(kAddr_ScreenScaleY);

        float y1 = scaleY * (-0.048f) + 0.5f;
        float y2 = scaleY * 0.047f + 0.5f;

        AddRegion(scaleX * (-0.436f) + 0.5f, y1, scaleX * (-0.384f) + 0.5f, y2, UI_REGION_ARROW_LEFT);
        AddRegion(scaleX * 0.384f + 0.5f, y1, scaleX * 0.436f + 0.5f, y2, UI_REGION_ARROW_RIGHT);
    }

    GetRegionsFlag() = 0;
}

} // namespace UIMouse
