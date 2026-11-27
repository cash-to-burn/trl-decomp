// ============================================================================
// game/menu/UIDataList.cpp — Retail-verified decompilation of
// game/menu/UIDataList.obj
// Retail trl.exe range: 0x004e96e0..0x004eacb8 (27 live functions:
//   9 UIDataItem + 4 UIDataDefn + 14 UIDataList)
// PDB module: game/menu/UIDataList.obj (tr7.pdb delta -0x14f0)
// ============================================================================

#include "game/menu/UIDataList.h"

#include <cstring>

namespace {

constexpr uintptr_t kAddr_DataListCreateFns = 0x00f16898; // bool (*[])(UIDataList*, UIMenu*)
constexpr uintptr_t kAddr_MemMgrInitFlag    = 0x01159cf4; // uint8_t
constexpr uintptr_t kAddr_MemMgrInstance    = 0x01159cfc; // Allocator*

constexpr float kUnsetAnchor = -999.0f; // 0xc479c000

struct DataListInitInfo {
    uint32_t field00;
    uint32_t field04;
    void*    textPtr;
};

static_assert(sizeof(DataListInitInfo) == 0x0c, "DataListInitInfo size mismatch");

struct DataListDrawInfoHeader {
    float   anchorX;
    float   anchorY;
    float   maxAnchorY;
    uint8_t rest[0xe0 - 0x0c];
};

static_assert(sizeof(DataListDrawInfoHeader) == 0xe0, "DataListDrawInfoHeader size mismatch");

using DataListCreateFn  = bool (*)(UIDataList*, UIMenu*);
using MenuCommandFn     = int  (*)(UIMenu*, UIMenuItem*, int32_t, char*, int);
using MenuProcessFn     = void*;

inline void Call_SetGameValue(int valueType, float value, bool apply)
{
    reinterpret_cast<void (*)(int, float, bool)>(0x00452570)(valueType, value, apply);
}

inline MenuCommandFn Call_GetMenuCommandFn(int id)
{
    return reinterpret_cast<MenuCommandFn (*)(int)>(0x004e5ce0)(id);
}

inline MenuProcessFn Call_GetMenuProcessFn(int id)
{
    return reinterpret_cast<MenuProcessFn (*)(int)>(0x004e5cf0)(id);
}

inline UIAnimSet* Call_UIAnimGroupSets_FindAnim(UIAnimGroupSets* groupSets, int16_t animType)
{
    using Fn = UIAnimSet* (__thiscall*)(UIAnimGroupSets*, int16_t);
    return reinterpret_cast<Fn>(0x004e8670)(groupSets, animType);
}

inline bool Call_UIAnimGroupSets_SetTransAnimData(UIAnimGroupSets* groupSets, int16_t animType,
                                                  int keyIdx, float x, float y, float z)
{
    using Fn = bool (__thiscall*)(UIAnimGroupSets*, int16_t, int, float, float, float);
    return reinterpret_cast<Fn>(0x004e86b0)(groupSets, animType, keyIdx, x, y, z);
}

inline void Call_UIAnimRun_StartAnimSet(UIAnimRun* run, UIAnimSet* set)
{
    using Fn = void (__thiscall*)(UIAnimRun*, UIAnimSet*);
    reinterpret_cast<Fn>(0x004e8790)(run, set);
}

inline void Call_UIItem_SetVirtualTable(UIItem* item)
{
    using Fn = void (__thiscall*)(UIItem*);
    reinterpret_cast<Fn>(0x004ebab0)(item);
}

inline void Call_UIItemRect_SetVirtualTable(UIItemRect* rect)
{
    using Fn = void (__thiscall*)(UIItemRect*);
    reinterpret_cast<Fn>(0x004eee30)(rect);
}

inline void Call_UIItemDynamicText_SetColor(UIItemDynamicText* text, uint32_t color)
{
    using Fn = void (__thiscall*)(UIItemDynamicText*, uint32_t);
    reinterpret_cast<Fn>(0x004f12f0)(text, color);
}

inline void Call_UIItemDynamicText_ResetColor(UIItemDynamicText* text)
{
    using Fn = void (__thiscall*)(UIItemDynamicText*);
    reinterpret_cast<Fn>(0x004f1310)(text);
}

inline void Call_UIItemDynamicText_SetVirtualTable(UIItemDynamicText* text)
{
    using Fn = void (__thiscall*)(UIItemDynamicText*);
    reinterpret_cast<Fn>(0x004f1d10)(text);
}

inline void Call_UIMemoryManager_SetHeapAlloc(bool useHeap)
{
    reinterpret_cast<void (*)(bool)>(0x004f3400)(useHeap);
}

inline void* Call_UIMemoryManager_Alloc(int size, int alignMode)
{
    return reinterpret_cast<void* (*)(int, int)>(0x004f3520)(size, alignMode);
}

inline bool Call_UIMemoryManager_IsHeapAlloc(void* ptr)
{
    return reinterpret_cast<bool (*)(void*)>(0x004f35f0)(ptr);
}

inline uint32_t Call_UIMenu_GetSelectColor(UIMenu* menu)
{
    using Fn = uint32_t (__thiscall*)(UIMenu*);
    return reinterpret_cast<Fn>(0x004f3f30)(menu);
}

inline uint32_t Call_UIMenu_GetDisableColor(UIMenu* menu)
{
    using Fn = uint32_t (__thiscall*)(UIMenu*);
    return reinterpret_cast<Fn>(0x004f3f50)(menu);
}

inline void Call_UIMenu_OnMoveSound(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3f90)(menu);
}

inline void Call_UIMenu_OnBackSound(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f4010)(menu);
}

inline void Call_UIMenu_Back(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f4a70)(menu);
}

inline int Call_UIMenu_Process(UIMenu* menu, UIMenu* parentMenu, int ctrl)
{
    using Fn = int (__thiscall*)(UIMenu*, UIMenu*, int);
    return reinterpret_cast<Fn>(0x004f5280)(menu, parentMenu, ctrl);
}

inline void Call_UIMouse_SetRegionTypeDataItem(UIDataItem* item)
{
    reinterpret_cast<void (*)(UIDataItem*)>(0x004f61a0)(item);
}

inline void Call_UIMouse_UpdateRegionTypeDataItem(UIDataList* list)
{
    reinterpret_cast<void (*)(UIDataList*)>(0x004f61f0)(list);
}

inline void Call_UIMouse_SetRegionTypeDataDefn(UIDataDefn* defn)
{
    reinterpret_cast<void (*)(UIDataDefn*)>(0x004f6240)(defn);
}

inline void Call_UIMouse_UpdateRegionTypeDataDefn(UIDataList* list)
{
    reinterpret_cast<void (*)(UIDataList*)>(0x004f6290)(list);
}

inline void Call_UIMouse_UpdateRegionTypeScrollbar(UIDataList* list)
{
    reinterpret_cast<void (*)(UIDataList*)>(0x004f6340)(list);
}

inline void Call_UIScreen_SetProcessFn(MenuProcessFn fn, int32_t param)
{
    reinterpret_cast<void (*)(MenuProcessFn, int32_t)>(0x004f7170)(fn, param);
}

inline void Call_UIScrollbar_Draw(UIScrollbar* sb, UIDrawInfo* drawInfo, int firstVis, int lastVis, int total)
{
    using Fn = void (__thiscall*)(UIScrollbar*, UIDrawInfo*, int, int, int);
    reinterpret_cast<Fn>(0x004f8040)(sb, drawInfo, firstVis, lastVis, total);
}

inline void Call_MemMgr_Free(void* ptr)
{
    if (*reinterpret_cast<uint8_t*>(kAddr_MemMgrInitFlag) == 0) {
        reinterpret_cast<void (*)()>(0x005d9a00)();
    }
    void* mgr = *reinterpret_cast<void**>(kAddr_MemMgrInstance);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using FreeFn = void (__thiscall*)(void*, void*);
    reinterpret_cast<FreeFn>(vtable[0x38 / 4])(mgr, ptr);
}

inline bool Call_ItemVtable_Init(UIItem* item, void* initInfo)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    return reinterpret_cast<bool (*)(UIItem*, void*)>(vt[0x00 / 4])(item, initInfo);
}

inline void Call_ItemVtable_Destroy(UIItem* item)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*)>(vt[0x04 / 4])(item);
}

inline void Call_ItemVtable_DoFront(UIItem* item)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*)>(vt[0x08 / 4])(item);
}

inline void Call_ItemVtable_DoBack(UIItem* item, bool b)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*, bool)>(vt[0x0c / 4])(item, b);
}

inline void Call_ItemVtable_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*, UIDrawInfo*)>(vt[0x10 / 4])(item, drawInfo);
}

inline int Call_ItemVtable_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    return reinterpret_cast<int (*)(UIItem*, UIMenu*, int)>(vt[0x14 / 4])(item, menu, ctrl);
}

inline void Call_ItemVtable_SetColor(UIItem* item, uint32_t color)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*, uint32_t)>(vt[0x18 / 4])(item, color);
}

inline void Call_ItemVtable_ResetColor(UIItem* item)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*)>(vt[0x1c / 4])(item);
}

inline UIAnimRun* Call_ItemVtable_GetAnimRun(UIItem* item)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    return reinterpret_cast<UIAnimRun* (*)(UIItem*)>(vt[0x24 / 4])(item);
}

inline UIAnimGroupSets* Call_ItemVtable_GetAnimGroupSets(UIItem* item)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    return reinterpret_cast<UIAnimGroupSets* (*)(UIItem*)>(vt[0x28 / 4])(item);
}

inline void Call_ItemVtable_StartAnim(UIItem* item, int animType)
{
    void** vt = reinterpret_cast<void**>(item->fnTable);
    reinterpret_cast<void (*)(UIItem*, int)>(vt[0x2c / 4])(item, animType);
}

} // namespace

// ============================================================================
// UIDataItem
// ============================================================================

// Retail: 0x004e96e0 | PDB: 0x004eabd0
bool UIDataItem::IsEnabled()
{
    if (runDataItem != nullptr) {
        return runDataItem->isEnabled != 0;
    }
    return false;
}

// Retail: 0x004e9700 | PDB: 0x004eabf0
bool UIDataItem::IsSelected()
{
    if (runDataItem != nullptr) {
        return runDataItem->isSelected != 0;
    }
    return false;
}

// Retail: 0x004e9720 | PDB: 0x004eac10
bool UIDataItem::Init(int index, UIDataItemProcessFn processFn, void* gameData,
                      UIDataItemGetTextFn getTextFn, UIDataItemSetupRectFn setupRectFn)
{
    DataListInitInfo initInfo = {};

    runDataItem = reinterpret_cast<UIDataItemRun*>(Call_UIMemoryManager_Alloc(sizeof(UIDataItemRun), 2));
    if (runDataItem == nullptr) {
        return false;
    }

    runDataItem->isEnabled   = 1;
    runDataItem->isSelected  = 0;
    runDataItem->index       = static_cast<uint16_t>(index);
    runDataItem->drawAnchorY = kUnsetAnchor;
    runDataItem->drawAnchorX = kUnsetAnchor;
    runDataItem->gameData    = gameData;
    runDataItem->processFn   = processFn;

    UIItemDynamicText** textItems = GetTextItems();
    for (int i = 0; i < textItemCount; ++i) {
        void* mem = Call_UIMemoryManager_Alloc(0x30, 2);
        if (mem == nullptr) {
            return false;
        }
        std::memcpy(mem, textItems[i], 0x30);
        textItems[i] = reinterpret_cast<UIItemDynamicText*>(mem);

        initInfo.textPtr = getTextFn(gameData, index, i);
        Call_UIItemDynamicText_SetVirtualTable(textItems[i]);
        if (!Call_ItemVtable_Init(textItems[i], &initInfo)) {
            return false;
        }
    }

    if (setupRectFn == nullptr || rectItems == nullptr) {
        rectItems = nullptr;
        return true;
    }

    initInfo.textPtr = nullptr;
    int rectArrBytes = rectItems->rectCount * 4 + 4;
    void* rectArrMem = Call_UIMemoryManager_Alloc(rectArrBytes, 2);
    std::memcpy(rectArrMem, rectItems, static_cast<size_t>(rectArrBytes));
    rectItems = reinterpret_cast<UIDataItemRects*>(rectArrMem);

    for (int i = 0; i < rectItems->rectCount; ++i) {
        UIItemRect* tmpl = rectItems->GetRects()[i];
        int rectBytes = static_cast<int>(tmpl->textureListCount) * 4 + 0x50;
        void* rectMem = Call_UIMemoryManager_Alloc(rectBytes, 2);
        if (rectMem == nullptr) {
            return false;
        }
        std::memcpy(rectMem, rectItems->GetRects()[i], static_cast<size_t>(rectBytes));
        UIItemRect* cloned = reinterpret_cast<UIItemRect*>(rectMem);
        rectItems->GetRects()[i] = cloned;

        setupRectFn(gameData, index, i, cloned);
        Call_UIItemRect_SetVirtualTable(cloned);
        if (!Call_ItemVtable_Init(cloned, &initInfo)) {
            return false;
        }
    }

    return true;
}

// Retail: 0x004e9910 | PDB: 0x004eae00
void UIDataItem::Destroy()
{
    if (Call_UIMemoryManager_IsHeapAlloc(runDataItem)) {
        Call_MemMgr_Free(runDataItem);
    }
    runDataItem = nullptr;

    UIItemDynamicText** textItems = GetTextItems();
    for (int i = 0; i < textItemCount; ++i) {
        Call_ItemVtable_Destroy(textItems[i]);
        if (Call_UIMemoryManager_IsHeapAlloc(textItems[i])) {
            Call_MemMgr_Free(textItems[i]);
        }
        textItems[i] = nullptr;
    }

    if (rectItems != nullptr) {
        for (int i = 0; i < rectItems->rectCount; ++i) {
            Call_ItemVtable_Destroy(rectItems->GetRects()[i]);
            if (Call_UIMemoryManager_IsHeapAlloc(rectItems->GetRects()[i])) {
                Call_MemMgr_Free(rectItems->GetRects()[i]);
            }
            rectItems->GetRects()[i] = nullptr;
        }
        if (Call_UIMemoryManager_IsHeapAlloc(rectItems)) {
            Call_MemMgr_Free(rectItems);
        }
        rectItems = nullptr;
    }
}

// Retail: 0x004e9a40 | PDB: 0x004eaf30
void UIDataItem::SetColor(uint32_t color)
{
    if (runDataItem == nullptr) {
        return;
    }
    UIItemDynamicText** textItems = GetTextItems();
    for (int i = 0; i < textItemCount; ++i) {
        Call_UIItemDynamicText_SetColor(textItems[i], color);
    }
}

// Retail: 0x004e9a80 | PDB: 0x004eaf70
void UIDataItem::Select(uint32_t color)
{
    if (runDataItem != nullptr && runDataItem->isSelected == 0) {
        SetColor(color);
        runDataItem->isSelected = 1;
    }
}

// Retail: 0x004e9ab0 | PDB: 0x004eafa0
void UIDataItem::Deselect()
{
    if (runDataItem != nullptr && runDataItem->isSelected != 0) {
        UIItemDynamicText** textItems = GetTextItems();
        for (int i = 0; i < textItemCount; ++i) {
            Call_UIItemDynamicText_ResetColor(textItems[i]);
        }
        runDataItem->isSelected = 0;
    }
}

// Retail: 0x004e9af0 | PDB: 0x004eafe0
int UIDataItem::Process(UIDataList* list, int ctrl)
{
    if (runDataItem != nullptr && runDataItem->processFn != nullptr) {
        return runDataItem->processFn(list, this, ctrl);
    }
    return 0;
}

// Retail: 0x004e9b20 | PDB: 0x004eb010
void UIDataItem::Draw(UIDrawInfo* drawInfo)
{
    if (runDataItem == nullptr) {
        return;
    }

    DataListDrawInfoHeader* hdr = reinterpret_cast<DataListDrawInfoHeader*>(drawInfo);
    float prevMaxY = hdr->maxAnchorY;

    UIItemDynamicText** textItems = GetTextItems();
    for (int i = 0; i < textItemCount; ++i) {
        Call_ItemVtable_Draw(textItems[i], drawInfo);
        Call_UIMouse_SetRegionTypeDataItem(this);
    }

    if (rectItems != nullptr) {
        for (int i = 0; i < rectItems->rectCount; ++i) {
            Call_ItemVtable_Draw(rectItems->GetRects()[i], drawInfo);
        }
    }

    if (static_cast<double>(screenOffsetY) != 0.0) {
        hdr->maxAnchorY = prevMaxY + screenOffsetY;
    }
}

// ============================================================================
// UIDataDefn
// ============================================================================

// Retail: 0x004e9bb0 | PDB: 0x004eb0a0
void UIDataDefn::Select(uint32_t color)
{
    isSelected = 1;
    if (drawItems != nullptr) {
        Call_ItemVtable_SetColor(drawItems, color);
    }
    if (selectedItems != nullptr) {
        Call_ItemVtable_DoFront(selectedItems);
    }
    if (selectedItems != nullptr) {
        Call_ItemVtable_StartAnim(selectedItems, 7);
    }
    if (drawItems != nullptr) {
        Call_ItemVtable_StartAnim(drawItems, 7);
    }
}

// Retail: 0x004e9c10 | PDB: 0x004eb100
void UIDataDefn::Deselect()
{
    isSelected = 0;
    if (drawItems != nullptr) {
        Call_ItemVtable_ResetColor(drawItems);
    }
    if (selectedItems != nullptr) {
        Call_ItemVtable_DoBack(selectedItems, true);
    }
    if (drawItems != nullptr) {
        Call_ItemVtable_StartAnim(drawItems, 8);
    }
}

// Retail: 0x004e9c50 | PDB: 0x004eb140
int UIDataDefn::Process(UIDataList* list, int ctrl)
{
    if (isSelected != 0 && selectedItems != nullptr) {
        Call_ItemVtable_Process(selectedItems, list->runDataList->menu, 0);
    }
    if (drawItems != nullptr) {
        Call_ItemVtable_Process(drawItems, list->runDataList->menu, 0);
    }

    MenuCommandFn cmdFn = Call_GetMenuCommandFn(commandFnID);
    if (cmdFn != nullptr && list->runDataList != nullptr) {
        MenuProcessFn procFn = Call_GetMenuProcessFn(processFnID);
        int res = cmdFn(list->runDataList->menu, nullptr, commandParam, commandTextParam, ctrl);
        if (res != 0 && procFn != nullptr) {
            Call_UIScreen_SetProcessFn(procFn, commandParam);
        }
        return res;
    }

    return 0;
}

// Retail: 0x004e9d00 | PDB: 0x004eb1f0
void UIDataDefn::Draw(UIDrawInfo* drawInfo, bool isSel)
{
    if (isSel && selectedItems != nullptr) {
        DataListDrawInfoHeader copy;
        std::memcpy(&copy, drawInfo, sizeof(copy));
        Call_ItemVtable_Draw(selectedItems, reinterpret_cast<UIDrawInfo*>(&copy));
    }

    UIItem* toDraw = nullptr;
    if (isEnabled == 0 && disabledItems != nullptr) {
        toDraw = disabledItems;
    } else {
        toDraw = drawItems;
    }

    if (toDraw != nullptr) {
        Call_ItemVtable_Draw(toDraw, drawInfo);
    }

    Call_UIMouse_SetRegionTypeDataDefn(this);
}

// ============================================================================
// UIDataList
// ============================================================================

// Retail: 0x004e9d80 | PDB: 0x004eb270
bool UIDataList::Init(UIMenu* menu)
{
    if (selector != nullptr) {
        Call_UIItem_SetVirtualTable(selector);
        if (!Call_ItemVtable_Init(selector, nullptr)) {
            return false;
        }
    }

    if (closedItems != nullptr) {
        Call_UIItem_SetVirtualTable(closedItems);
        if (!Call_ItemVtable_Init(closedItems, nullptr)) {
            return false;
        }
    }

    UIDataDefn** defns = GetDataDefns();
    for (int i = 0; i < dataDefnCount; ++i) {
        UIDataDefn* defn = defns[i];
        if (defn->drawItems != nullptr) {
            Call_UIItem_SetVirtualTable(defn->drawItems);
        }
        if (defn->disabledItems != nullptr) {
            Call_UIItem_SetVirtualTable(defn->disabledItems);
        }
        if (defn->selectedItems != nullptr) {
            Call_UIItem_SetVirtualTable(defn->selectedItems);
        }

        if (defn->drawItems != nullptr && !Call_ItemVtable_Init(defn->drawItems, nullptr)) {
            return false;
        }
        if (defn->disabledItems != nullptr && !Call_ItemVtable_Init(defn->disabledItems, nullptr)) {
            return false;
        }
        if (defn->selectedItems != nullptr && !Call_ItemVtable_Init(defn->selectedItems, nullptr)) {
            return false;
        }
        if (defn->selectedItems != nullptr) {
            Call_ItemVtable_DoBack(defn->selectedItems, true);
        }
    }

    if (backgroundItems != nullptr) {
        Call_UIItem_SetVirtualTable(backgroundItems);
        if (!Call_ItemVtable_Init(backgroundItems, nullptr)) {
            return false;
        }
    }

    DataListCreateFn* createFns = reinterpret_cast<DataListCreateFn*>(kAddr_DataListCreateFns);
    return createFns[dataListType](this, menu);
}

// Retail: 0x004e9eb0 | PDB: 0x004eb3a0
void UIDataList::DestroyDynItems()
{
    if (runDataList != nullptr && itemTemplate != nullptr) {
        for (int i = 0; i < runDataList->dataItemCount; ++i) {
            runDataList->dataItems[i]->Destroy();
            if (Call_UIMemoryManager_IsHeapAlloc(runDataList->dataItems[i])) {
                Call_MemMgr_Free(runDataList->dataItems[i]);
            }
            runDataList->dataItems[i] = nullptr;
        }
    }

    if (Call_UIMemoryManager_IsHeapAlloc(runDataList)) {
        Call_MemMgr_Free(runDataList);
    }
    runDataList = nullptr;
}

// Retail: 0x004e9f70 | PDB: 0x004eb460
bool UIDataList::AllocateRunData(int maxItems, UIMenu* menu,
                                 UIDataListUniqueIDFn uniqueIDFn,
                                 UIDataListMatchItemFn matchItemFn,
                                 UIDataListRefreshFn refreshFn)
{
    if (runDataList != nullptr) {
        return false;
    }

    Call_UIMemoryManager_SetHeapAlloc(itemTemplate != nullptr);
    int allocSize = maxItems * 4 + static_cast<int>(sizeof(UIDataListRun));
    void* mem = Call_UIMemoryManager_Alloc(allocSize, 2);
    runDataList = reinterpret_cast<UIDataListRun*>(mem);
    if (runDataList == nullptr) {
        Call_UIMemoryManager_SetHeapAlloc(false);
        return false;
    }

    std::memset(runDataList, 0, static_cast<size_t>(allocSize));
    runDataList->menu          = menu;
    runDataList->refreshFn     = refreshFn;
    runDataList->uniqueIDFn    = uniqueIDFn;
    runDataList->matchItemFn   = matchItemFn;
    runDataList->maxItemCount  = maxItems;
    runDataList->selectedIndex = -1;
    runDataList->dataItems     = reinterpret_cast<UIDataItem**>(runDataList + 1);

    Call_UIMemoryManager_SetHeapAlloc(false);
    return true;
}

// Retail: 0x004ea030 | PDB: 0x004eb520
bool UIDataList::AddItem(UIDataItemProcessFn processFn, void* gameData,
                         UIDataItemGetTextFn getTextFn,
                         UIDataItemSetupRectFn setupRectFn,
                         const char* unusedName)
{
    (void)unusedName;
    if (runDataList == nullptr || runDataList->dataItemCount + 1 > runDataList->maxItemCount) {
        return false;
    }

    int itemBytes = itemTemplate->textItemCount * 4 + static_cast<int>(sizeof(UIDataItem));
    Call_UIMemoryManager_SetHeapAlloc(true);
    void* mem = Call_UIMemoryManager_Alloc(itemBytes, 2);
    UIDataItem* item = reinterpret_cast<UIDataItem*>(mem);
    if (item == nullptr) {
        Call_UIMemoryManager_SetHeapAlloc(false);
        return false;
    }

    std::memcpy(item, itemTemplate, static_cast<size_t>(itemBytes));
    if (!item->Init(runDataList->dataItemCount, processFn, gameData, getTextFn, setupRectFn)) {
        Call_UIMemoryManager_SetHeapAlloc(false);
        return false;
    }

    runDataList->dataItems[runDataList->dataItemCount] = item;
    ++runDataList->dataItemCount;
    Call_UIMemoryManager_SetHeapAlloc(false);
    return true;
}

// Retail: 0x004ea100 | PDB: 0x004eb5f0
bool UIDataList::AddDataDefnItem(int16_t id, const char* unusedName)
{
    (void)unusedName;
    if (runDataList == nullptr || runDataList->dataItemCount + 1 > runDataList->maxItemCount) {
        return false;
    }

    UIDataDefn** defns = GetDataDefns();
    for (int i = 0; i < dataDefnCount; ++i) {
        if (defns[i]->numberID == id || defns[i]->textID == id) {
            runDataList->dataDefnItems[runDataList->dataItemCount] = defns[i];
            ++runDataList->dataItemCount;

            if (defns[i]->isEnabled == 0) {
                uint32_t disColor = Call_UIMenu_GetDisableColor(runDataList->menu);
                if (defns[i]->drawItems != nullptr) {
                    Call_ItemVtable_SetColor(defns[i]->drawItems, disColor);
                }
                if (defns[i]->disabledItems != nullptr) {
                    Call_ItemVtable_SetColor(defns[i]->disabledItems, disColor);
                }
            }
            return true;
        }
    }

    return true;
}

// Retail: 0x004ea1c0 | PDB: 0x004eb6b0
void UIDataList::StartAnim(int animType)
{
    if (backgroundItems != nullptr) {
        Call_ItemVtable_StartAnim(backgroundItems, animType);
    }

    for (int i = 0; i < runDataList->dataItemCount; ++i) {
        if (itemTemplate == nullptr && dataDefnCount != 0) {
            UIDataDefn* defn = runDataList->dataDefnItems[i];
            if (defn->drawItems != nullptr) {
                Call_ItemVtable_StartAnim(defn->drawItems, animType);
            }
            if (defn->disabledItems != nullptr) {
                Call_ItemVtable_StartAnim(defn->disabledItems, animType);
            }
            if (defn->selectedItems != nullptr && defn->isSelected != 0) {
                Call_ItemVtable_StartAnim(defn->selectedItems, animType);
            }
        }
    }
}

// Retail: 0x004ea250 | PDB: 0x004eb740
void UIDataList::SelectItem(int index)
{
    if (runDataList == nullptr) {
        return;
    }

    int oldIdx = runDataList->selectedIndex;
    if (index == oldIdx) {
        return;
    }

    bool isDyn = (itemTemplate != nullptr);
    float deltaX = 0.0f;
    float deltaY = 0.0f;
    bool hadPrev = false;

    if (oldIdx >= 0 && oldIdx < runDataList->dataItemCount) {
        hadPrev = true;
        if (isDyn) {
            UIDataItem* prevItem = runDataList->dataItems[oldIdx];
            deltaX = prevItem->runDataItem->drawAnchorX;
            deltaY = prevItem->runDataItem->drawAnchorY;
            prevItem->Deselect();
        } else {
            UIDataDefn* prevDefn = runDataList->dataDefnItems[oldIdx];
            deltaX = prevDefn->drawAnchorX;
            deltaY = prevDefn->drawAnchorY;
            prevDefn->Deselect();
        }
    }

    runDataList->selectedIndex = index;

    if (index >= 0 && index < runDataList->dataItemCount) {
        bool beforeVis = (index < runDataList->startVisibleItem);
        bool afterVis  = (index >= runDataList->startVisibleItem + maxDisplayedItems);

        if (isDyn) {
            UIDataItem* newItem = runDataList->dataItems[index];
            if (!beforeVis && !afterVis && newItem->runDataItem->drawAnchorX != kUnsetAnchor) {
                deltaX -= newItem->runDataItem->drawAnchorX;
                deltaY -= newItem->runDataItem->drawAnchorY;
            } else {
                deltaX = 0.0f;
                deltaY = 0.0f;
            }
            uint32_t selColor = Call_UIMenu_GetSelectColor(runDataList->menu);
            newItem->Select(selColor);
        } else {
            UIDataDefn* newDefn = runDataList->dataDefnItems[index];
            if (!beforeVis && !afterVis && newDefn->drawAnchorX != kUnsetAnchor) {
                deltaX -= newDefn->drawAnchorX;
                deltaY -= newDefn->drawAnchorY;
            } else {
                deltaX = 0.0f;
                deltaY = 0.0f;
            }
            uint32_t selColor = Call_UIMenu_GetSelectColor(runDataList->menu);
            newDefn->Select(selColor);
        }

        if (hadPrev && selector != nullptr) {
            UIAnimGroupSets* groupSets = Call_ItemVtable_GetAnimGroupSets(selector);
            if (groupSets != nullptr) {
                if (Call_UIAnimGroupSets_SetTransAnimData(groupSets, 10, 0, deltaX, deltaY, 0.0f)) {
                    UIAnimRun* animRun = Call_ItemVtable_GetAnimRun(selector);
                    if (animRun != nullptr) {
                        UIAnimSet* animSet = Call_UIAnimGroupSets_FindAnim(groupSets, 10);
                        Call_UIAnimRun_StartAnimSet(animRun, animSet);
                    }
                }
            }
        }
    }

    if (index >= 0 && index < runDataList->startVisibleItem) {
        runDataList->startVisibleItem = index;
    }
    while (index >= runDataList->startVisibleItem + maxDisplayedItems) {
        ++runDataList->startVisibleItem;
    }
}

// Retail: 0x004ea470 | PDB: 0x004eb960
void UIDataList::RefreshItems()
{
    bool isDyn = (itemTemplate != nullptr);
    int oldIdx = runDataList->selectedIndex;
    bool wasOpen = runDataList->isOpen;
    UIMenu* menu = runDataList->menu;
    void* prevUniqueID = nullptr;

    if (isDyn && runDataList->uniqueIDFn != nullptr && oldIdx >= 0 && oldIdx < runDataList->dataItemCount) {
        prevUniqueID = runDataList->uniqueIDFn(runDataList->dataItems[oldIdx]);
    }

    DestroyDynItems();

    DataListCreateFn* createFns = reinterpret_cast<DataListCreateFn*>(kAddr_DataListCreateFns);
    createFns[dataListType](this, menu);

    runDataList->isOpen = wasOpen;

    int newIdx = oldIdx;
    if (isDyn && runDataList->uniqueIDFn != nullptr && runDataList->matchItemFn != nullptr) {
        for (int i = 0; i < runDataList->dataItemCount; ++i) {
            void* curID = runDataList->uniqueIDFn(runDataList->dataItems[i]);
            if (runDataList->matchItemFn(prevUniqueID, curID)) {
                newIdx = i;
                SelectItem(newIdx);
                return;
            }
        }
    }

    if (newIdx >= 0) {
        if (isDyn && newIdx >= runDataList->dataItemCount) {
            newIdx = runDataList->dataItemCount - 1;
        }
        SelectItem(newIdx);
    }
}

// Retail: 0x004ea560 | PDB: 0x004eba50
void UIDataList::Draw(UIDrawInfo* drawInfo)
{
    if (runDataList == nullptr) {
        return;
    }

    DataListDrawInfoHeader* hdr = reinterpret_cast<DataListDrawInfoHeader*>(drawInfo);
    bool relativeAnchor = ((dataListFlags >> 15) & 1u) != 0;

    if (relativeAnchor) {
        hdr->anchorX += anchorX;
        hdr->anchorY += anchorY;
    } else {
        if (anchorX != 0.0f) {
            hdr->anchorX = anchorX;
        }
        if (anchorY != 0.0f) {
            hdr->anchorY = anchorY;
        }
    }

    if (closedItems != nullptr && (runDataList == nullptr || !runDataList->isOpen)) {
        Call_ItemVtable_Draw(closedItems, drawInfo);
        if (relativeAnchor) {
            hdr->anchorX -= anchorX;
        }
        return;
    }

    bool hideScrollbarIfAllFit = ((dataListFlags >> 14) & 1u) != 0;
    int endIdx = runDataList->startVisibleItem + maxDisplayedItems;
    bool allFit = false;
    if (endIdx >= runDataList->dataItemCount) {
        endIdx = runDataList->dataItemCount;
        allFit = (runDataList->startVisibleItem == 0);
    }

    if (backgroundItems != nullptr) {
        DataListDrawInfoHeader bgCopy;
        std::memcpy(&bgCopy, drawInfo, sizeof(bgCopy));
        Call_ItemVtable_Draw(backgroundItems, reinterpret_cast<UIDrawInfo*>(&bgCopy));
    }

    if (scrollbar != nullptr && runDataList->startVisibleItem < endIdx && endIdx != 0) {
        if (!hideScrollbarIfAllFit || !allFit) {
            Call_UIScrollbar_Draw(scrollbar, drawInfo, runDataList->startVisibleItem, endIdx - 1, runDataList->dataItemCount);
        }
    }

    Call_UIMouse_UpdateRegionTypeScrollbar(this);

    float itemSpaceNorm = static_cast<float>(interItemSpace) * (1.0f / 448.0f);
    bool isDyn = (itemTemplate != nullptr);
    int selIdx = runDataList->selectedIndex;

    for (int i = runDataList->startVisibleItem; i < endIdx; ++i) {
        if (selector != nullptr && selIdx == i) {
            Call_ItemVtable_Draw(selector, drawInfo);
        }

        if (isDyn) {
            UIDataItem* item = runDataList->dataItems[i];
            item->runDataItem->drawAnchorX = hdr->anchorX;
            item->runDataItem->drawAnchorY = hdr->anchorY;
            item->Draw(drawInfo);
            Call_UIMouse_UpdateRegionTypeDataItem(this);
        } else {
            UIDataDefn* defn = runDataList->dataDefnItems[i];
            defn->drawAnchorX = hdr->anchorX;
            defn->drawAnchorY = hdr->anchorY;
            defn->Draw(drawInfo, selIdx == i);
            Call_UIMouse_UpdateRegionTypeDataDefn(this);
        }

        hdr->anchorY = hdr->maxAnchorY + itemSpaceNorm;
    }

    Call_SetGameValue(0x112, static_cast<float>(runDataList->dataItemCount), true);

    float enabledCount = 0.0f;
    for (int i = 0; i < runDataList->dataItemCount; ++i) {
        if (isDyn) {
            if (runDataList->dataItems[i]->IsEnabled()) {
                enabledCount += 1.0f;
            }
        } else {
            if (runDataList->dataDefnItems[i]->isEnabled != 0) {
                enabledCount += 1.0f;
            }
        }
    }
    Call_SetGameValue(0x111, enabledCount, true);

    if (relativeAnchor) {
        hdr->anchorX -= anchorX;
    }
}

// Retail: 0x004ea8d0 | PDB: 0x004ebdc0
void UIDataList::Destroy()
{
    if (selector != nullptr) {
        Call_ItemVtable_Destroy(selector);
    }
    if (closedItems != nullptr) {
        Call_ItemVtable_Destroy(closedItems);
    }
    if (backgroundItems != nullptr) {
        Call_ItemVtable_Destroy(backgroundItems);
    }

    UIDataDefn** defns = GetDataDefns();
    for (int i = 0; i < dataDefnCount; ++i) {
        UIDataDefn* defn = defns[i];
        if (defn->drawItems != nullptr) {
            Call_ItemVtable_Destroy(defn->drawItems);
        }
        if (defn->disabledItems != nullptr) {
            Call_ItemVtable_Destroy(defn->disabledItems);
        }
        if (defn->selectedItems != nullptr) {
            Call_ItemVtable_Destroy(defn->selectedItems);
        }
    }

    DestroyDynItems();
}

// Retail: 0x004ea960 | PDB: 0x004ebe50
void UIDataList::Close()
{
    if (runDataList != nullptr && runDataList->isOpen) {
        runDataList->isOpen = false;
        SelectItem(-1);
        StartAnim(6);
    }
}

// Retail: 0x004ea990 | PDB: 0x004ebe80
void UIDataList::SelectFirst()
{
    if (runDataList == nullptr) {
        return;
    }

    int count = runDataList->dataItemCount;
    for (int i = 0; i < count; ++i) {
        bool enabled = false;
        if (itemTemplate != nullptr) {
            enabled = runDataList->dataItems[i]->IsEnabled();
        } else if (dataDefnCount != 0) {
            enabled = (runDataList->dataDefnItems[i]->isEnabled != 0);
        }
        if (enabled) {
            SelectItem(i);
            return;
        }
    }

    if (runDataList->isOpen) {
        runDataList->isOpen = false;
        SelectItem(-1);
        StartAnim(6);
    }
}

// Retail: 0x004eaa10 | PDB: 0x004ebf00
int UIDataList::Process(UIMenu* menu, UIMenuItem* menuItem, int ctrl)
{
    if (runDataList != nullptr && runDataList->refreshFn != nullptr) {
        if (runDataList->refreshFn(this)) {
            RefreshItems();
        }
    }

    if (runDataList == nullptr || runDataList->dataItemCount <= 0) {
        return 0;
    }

    bool isDyn = (itemTemplate != nullptr);
    if (selector != nullptr) {
        Call_ItemVtable_Process(selector, menu, 0);
    }

    if (ctrl == 1) {
        int cur = runDataList->selectedIndex;
        int idx = cur;
        bool wrapped = false;
        for (;;) {
            --idx;
            if (idx < 0) {
                if ((dataListFlags & 0x2000u) != 0) {
                    Close();
                    return Call_UIMenu_Process(menu, menu, 1);
                }
                idx = runDataList->dataItemCount - 1;
                wrapped = true;
            }
            bool enabled = isDyn ? runDataList->dataItems[idx]->IsEnabled()
                                 : (runDataList->dataDefnItems[idx]->isEnabled != 0);
            if (idx == cur) {
                return 1;
            }
            if (enabled) {
                if (!wrapped || ((dataListFlags >> 12) & 1u) == 0) {
                    SelectItem(idx);
                }
                Call_UIMenu_OnMoveSound(runDataList->menu);
                return 1;
            }
        }
    }

    if (ctrl == 2) {
        int cur = runDataList->selectedIndex;
        int count = runDataList->dataItemCount;
        int idx = cur;
        bool wrapped = false;
        for (;;) {
            ++idx;
            if (idx >= count) {
                idx = 0;
                wrapped = true;
            }
            bool enabled = isDyn ? runDataList->dataItems[idx]->IsEnabled()
                                 : (runDataList->dataDefnItems[idx]->isEnabled != 0);
            if (idx == cur) {
                return 2;
            }
            if (enabled) {
                if (!wrapped || ((dataListFlags >> 12) & 1u) == 0) {
                    SelectItem(idx);
                }
                Call_UIMenu_OnMoveSound(runDataList->menu);
                return 2;
            }
        }
    }

    if (ctrl == 7) {
        if (runDataList != nullptr && runDataList->isOpen && menu != nullptr) {
            Call_UIMenu_OnBackSound(menu);
            if (menuItem != nullptr &&
                (*reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(menuItem) + 0x44) & 0x00200000u) != 0) {
                Call_UIMenu_Back(menu);
                return 7;
            }
            Close();
        }
        return 7;
    }

    int selIdx = runDataList->selectedIndex;
    if (selIdx >= 0 && selIdx < runDataList->dataItemCount) {
        if (isDyn) {
            runDataList->dataItems[selIdx]->Process(this, ctrl);
        } else {
            runDataList->dataDefnItems[selIdx]->Process(this, ctrl);
        }
    }

    if (isDyn) {
        for (int i = 0; i < runDataList->dataItemCount; ++i) {
            if (i != selIdx) {
                // Retail quirk (0x004eaad7): dispatches to dataItems[selIdx] rather than dataItems[i]
                runDataList->dataItems[selIdx]->Process(this, 0);
            }
        }
    } else {
        for (int i = 0; i < runDataList->dataItemCount; ++i) {
            if (i != selIdx) {
                runDataList->dataDefnItems[i]->Process(this, 0);
            }
        }
    }

    return 0;
}

// Retail: 0x004eac90 | PDB: 0x004ec180
void UIDataList::Open()
{
    if (runDataList != nullptr && !runDataList->isOpen) {
        runDataList->isOpen = true;
        StartAnim(5);
        SelectFirst();
    }
}
