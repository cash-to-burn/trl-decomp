#include "hooks_tier13_ui_core.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/menu/UIButtonConfig.h"
#include "game/menu/UICommandManager.h"
#include "game/menu/UIMemoryManager.h"
#include "game/menu/UIMouse.h"
#include "game/menu/UIText.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
// game/menu/UIText.cpp (3)
const uint8_t kPrologue_SecondsToHMS[5] = {
    0x8B, 0x4C, 0x24, 0x04, 0x56
};
const uint8_t kPrologue_UIText_GetEndOfLine[5] = {
    0x83, 0xEC, 0x18, 0x53, 0x55
};
const uint8_t kPrologue_UIText_Draw[6] = {
    0x81, 0xEC, 0x3C, 0x01, 0x00, 0x00
};

// game/menu/UIButtonConfig.cpp (7)
const uint8_t kPrologue_BtnCfg_InitButtons[8] = {
    0x83, 0xEC, 0x48, 0xA1, 0x98, 0x09, 0x0C, 0x01
};
const uint8_t kPrologue_BtnCfg_GetNumButtons[5] = {
    0xB8, 0x16, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_BtnCfg_LoadInitFlag[5] = {
    0xA0, 0xB0, 0x30, 0x11, 0x01
};
const uint8_t kPrologue_BtnCfg_SetSelectedIdx[9] = {
    0x8B, 0x44, 0x24, 0x04, 0xA3, 0xB4, 0x30, 0x11, 0x01
};
const uint8_t kPrologue_BtnCfg_SetUpdated[9] = {
    0x8A, 0x44, 0x24, 0x04, 0xA2, 0xB1, 0x30, 0x11, 0x01
};
const uint8_t kPrologue_BtnCfg_IsUpdated[5] = {
    0xA0, 0xB1, 0x30, 0x11, 0x01
};

// game/menu/UICommandManager.cpp (7)
const uint8_t kPrologue_Arg0TestEax[6] = {
    0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0
};
const uint8_t kPrologue_CmdMgr_LoadStackSize[5] = {
    0xA1, 0xE8, 0x36, 0x11, 0x01
};
const uint8_t kPrologue_CmdMgr_Init[7] = {
    0x6A, 0x08, 0xB9, 0xE8, 0x36, 0x11, 0x01
};
const uint8_t kPrologue_CmdMgr_PushCommand[7] = {
    0x83, 0xEC, 0x28, 0x8B, 0x44, 0x24, 0x2C
};

// game/menu/UIMemoryManager.cpp (12; DestroyHUD @ 0x004F3370 is SecuROM-wrapped)
const uint8_t kPrologue_LinearMem_Alloc[5] = {
    0x8B, 0x54, 0x24, 0x04, 0x56
};
const uint8_t kPrologue_MemMgr_LoadInit[5] = {
    0xA0, 0xF4, 0x9C, 0x15, 0x01
};
const uint8_t kPrologue_MemMgr_Destroy[6] = {
    0x8B, 0x0D, 0x1C, 0x6D, 0xF1, 0x00
};
const uint8_t kPrologue_MemMgr_SetMode[5] = {
    0x83, 0x7C, 0x24, 0x04, 0x01
};
const uint8_t kPrologue_MemMgr_SetHeapAlloc[6] = {
    0x8A, 0x44, 0x24, 0x04, 0x84, 0xC0
};
const uint8_t kPrologue_MemMgr_LoadUseMainPool[5] = {
    0xA0, 0xEC, 0x6C, 0xF1, 0x00
};
const uint8_t kPrologue_MemMgr_LoadUseLinear[5] = {
    0xA0, 0xED, 0x6C, 0xF1, 0x00
};

// game/menu/UIMouse.cpp (8; skips SecuROM-wrapped + rel-call-prologue funcs)
const uint8_t kPrologue_Mouse_StartGetRegions[7] = {
    0xC6, 0x05, 0x78, 0x40, 0x11, 0x01, 0x01
};
const uint8_t kPrologue_Mouse_LoadGetRegions[5] = {
    0xA0, 0x78, 0x40, 0x11, 0x01
};
const uint8_t kPrologue_Mouse_LeftArrow[5] = {
    0xA0, 0x91, 0x60, 0x11, 0x01
};
const uint8_t kPrologue_Mouse_RightArrow[5] = {
    0xA0, 0x90, 0x60, 0x11, 0x01
};
const uint8_t kPrologue_Mouse_LeftClick[5] = {
    0xA0, 0x92, 0x60, 0x11, 0x01
};

struct Tier13Entry {
    const char*    name;
    uintptr_t      retailAddr;
    void*          detourFn;
    const uint8_t* prologue;
    size_t         prologueLen;
    InlineDetour   hook;
    volatile LONG  hits;
};

static inline void LogMilestone(const char* name, LONG hit)
{
    if (hit == 1000 || hit == 100000 || hit == 1000000) {
        HookLog("MILESTONE [%s]: %ld hits", name, static_cast<long>(hit));
    }
}

enum Tier13Index {
    // UIText.cpp (3)
    T13_SECONDS_TO_HMS = 0,
    T13_UITEXT_GET_END_OF_LINE,
    T13_UITEXT_DRAW,
    // UIButtonConfig.cpp (7)
    T13_BTNCFG_INIT_BUTTONS,
    T13_BTNCFG_GET_NUM_BUTTONS,
    T13_BTNCFG_GET_BUTTON,
    T13_BTNCFG_GET_SELECTED_BUTTON,
    T13_BTNCFG_SET_SELECTED_INDEX,
    T13_BTNCFG_SET_UPDATED,
    T13_BTNCFG_IS_UPDATED,
    // UICommandManager.cpp (7)
    T13_CMD_CLOSE_SCREEN_FN,
    T13_CMD_POP_COMMAND,
    T13_CMD_EXEC_TOP_YES,
    T13_CMD_EXEC_TOP_NO,
    T13_CMD_PROCESS,
    T13_CMD_INIT,
    T13_CMD_PUSH_COMMAND,
    // UIMemoryManager.cpp (12)
    T13_MEM_LINEAR_ALLOC,
    T13_MEM_INIT,
    T13_MEM_INIT_HUD,
    T13_MEM_DESTROY,
    T13_MEM_SET_MEMORY_MODE,
    T13_MEM_SET_HEAP_ALLOC,
    T13_MEM_PUSH_MARK,
    T13_MEM_POP_MARK,
    T13_MEM_POP_ALL_MARKS,
    T13_MEM_ALLOC,
    T13_MEM_IS_HEAP_ALLOCED,
    T13_MEM_MEMORY_TOTAL,
    // UIMouse.cpp (8)
    T13_MOUSE_START_GET_REGIONS,
    T13_MOUSE_SET_REGION_METER,
    T13_MOUSE_SET_REGION_DATAITEM,
    T13_MOUSE_SET_REGION_DATADEFN,
    T13_MOUSE_SET_REGION_SCROLLBAR,
    T13_MOUSE_LEFT_ARROW_CLICKED,
    T13_MOUSE_RIGHT_ARROW_CLICKED,
    T13_MOUSE_LEFT_CLICK_SSUD,
    T13_COUNT
};

extern Tier13Entry g_tier13Hooks[T13_COUNT];

// ============================================================================
// UIText.cpp detours (3)
// ============================================================================

static void __cdecl Detour_SecondsToHoursMinsSecs(int totalSeconds, int* outHours, int* outMins, int* outSecs)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_SECONDS_TO_HMS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [SecondsToHoursMinsSecs]: totalSeconds=%d", totalSeconds);
    }
    LogMilestone("SecondsToHoursMinsSecs", hit);
    SecondsToHoursMinsSecs(totalSeconds, outHours, outMins, outSecs);
}

static int __cdecl Detour_UIText_GetEndOfLine(const char* text, const UIStyleText* style, bool applyWidescreen)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_UITEXT_GET_END_OF_LINE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIText::GetEndOfLine]: style=%p ws=%d",
                static_cast<const void*>(style),
                applyWidescreen ? 1 : 0);
    }
    LogMilestone("UIText::GetEndOfLine", hit);
    return UIText::GetEndOfLine(text, style, applyWidescreen);
}

static float __cdecl Detour_UIText_Draw(const char* text, const cdc::Vector3* pos, const UIStyleText* style, bool applyWidescreen)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_UITEXT_DRAW].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIText::Draw]: pos=%p style=%p ws=%d",
                static_cast<const void*>(pos),
                static_cast<const void*>(style),
                applyWidescreen ? 1 : 0);
    }
    LogMilestone("UIText::Draw", hit);
    return UIText::Draw(text, pos, style, applyWidescreen);
}

// ============================================================================
// UIButtonConfig.cpp detours (7)
// ============================================================================

static void __cdecl Detour_UIButtonConfig_InitButtons()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_BTNCFG_INIT_BUTTONS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIButtonConfig::InitButtons]");
    }
    LogMilestone("UIButtonConfig::InitButtons", hit);
    UIButtonConfig::InitButtons();
}

static unsigned int __cdecl Detour_UIButtonConfig_GetNumButtons()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_BTNCFG_GET_NUM_BUTTONS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIButtonConfig::GetNumButtons]");
    }
    LogMilestone("UIButtonConfig::GetNumButtons", hit);
    return UIButtonConfig::GetNumButtons();
}

static UIButtonConfig::Button& __cdecl Detour_UIButtonConfig_GetButton(unsigned int index)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_BTNCFG_GET_BUTTON].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIButtonConfig::GetButton]: index=%u", index);
    }
    LogMilestone("UIButtonConfig::GetButton", hit);
    return UIButtonConfig::GetButton(index);
}

static UIButtonConfig::Button& __cdecl Detour_UIButtonConfig_GetSelectedButton()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_BTNCFG_GET_SELECTED_BUTTON].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIButtonConfig::GetSelectedButton]");
    }
    LogMilestone("UIButtonConfig::GetSelectedButton", hit);
    return UIButtonConfig::GetSelectedButton();
}

static void __cdecl Detour_UIButtonConfig_SetSelectedButtonIndex(unsigned int index)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_BTNCFG_SET_SELECTED_INDEX].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIButtonConfig::SetSelectedButtonIndex]: index=%u", index);
    }
    LogMilestone("UIButtonConfig::SetSelectedButtonIndex", hit);
    UIButtonConfig::SetSelectedButtonIndex(index);
}

static void __cdecl Detour_UIButtonConfig_SetUpdated(bool updated)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_BTNCFG_SET_UPDATED].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIButtonConfig::SetUpdated]: updated=%d", updated ? 1 : 0);
    }
    LogMilestone("UIButtonConfig::SetUpdated", hit);
    UIButtonConfig::SetUpdated(updated);
}

static bool __cdecl Detour_UIButtonConfig_IsUpdated()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_BTNCFG_IS_UPDATED].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIButtonConfig::IsUpdated]");
    }
    LogMilestone("UIButtonConfig::IsUpdated", hit);
    return UIButtonConfig::IsUpdated();
}

// ============================================================================
// UICommandManager.cpp detours (7)
// ============================================================================

static void __cdecl Detour_UICommandCloseScreenFn(void* userData)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_CMD_CLOSE_SCREEN_FN].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UICommandCloseScreenFn]: userData=%p", userData);
    }
    LogMilestone("UICommandCloseScreenFn", hit);
    UICommandCloseScreenFn(userData);
}

static void __cdecl Detour_UICommandManager_PopCommand()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_CMD_POP_COMMAND].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UICommandManager::PopCommand]");
    }
    LogMilestone("UICommandManager::PopCommand", hit);
    UICommandManager::PopCommand();
}

static void __cdecl Detour_UICommandManager_ExecuteTopYesFn()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_CMD_EXEC_TOP_YES].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UICommandManager::ExecuteTopYesFn]");
    }
    LogMilestone("UICommandManager::ExecuteTopYesFn", hit);
    UICommandManager::ExecuteTopYesFn();
}

static void __cdecl Detour_UICommandManager_ExecuteTopNoFn()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_CMD_EXEC_TOP_NO].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UICommandManager::ExecuteTopNoFn]");
    }
    LogMilestone("UICommandManager::ExecuteTopNoFn", hit);
    UICommandManager::ExecuteTopNoFn();
}

static void __cdecl Detour_UICommandManager_Process()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_CMD_PROCESS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UICommandManager::Process]");
    }
    LogMilestone("UICommandManager::Process", hit);
    UICommandManager::Process();
}

static void __cdecl Detour_UICommandManager_Init()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_CMD_INIT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UICommandManager::Init]");
    }
    LogMilestone("UICommandManager::Init", hit);
    UICommandManager::Init();
}

static void __cdecl Detour_UICommandManager_PushCommand(
    UICommandCallback yesFn,
    void* yesData,
    UICommandCallback noFn,
    void* noData,
    UICommandProcessFn processFn,
    int processParam)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_CMD_PUSH_COMMAND].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UICommandManager::PushCommand]: yesFn=%p noFn=%p procFn=%p",
                reinterpret_cast<void*>(yesFn),
                reinterpret_cast<void*>(noFn),
                reinterpret_cast<void*>(processFn));
    }
    LogMilestone("UICommandManager::PushCommand", hit);
    UICommandManager::PushCommand(yesFn, yesData, noFn, noData, processFn, processParam);
}

// ============================================================================
// UIMemoryManager.cpp detours (12)
// ============================================================================

static void* __thiscall Detour_LinearMemoryManager_Alloc(
    UIMemoryManager::LinearMemoryManager* self,
    int size,
    int alignMode)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_LINEAR_ALLOC].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [LinearMemoryManager::Alloc]: self=%p size=%d alignMode=%d",
                static_cast<void*>(self), size, alignMode);
    }
    LogMilestone("LinearMemoryManager::Alloc", hit);
    return self->Alloc(size, alignMode);
}

static void __cdecl Detour_UIMemoryManager_Init(int totalBytes)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_INIT].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::Init]: totalBytes=%d", totalBytes);
    }
    LogMilestone("UIMemoryManager::Init", hit);
    UIMemoryManager::Init(totalBytes);
}

static void __cdecl Detour_UIMemoryManager_InitHUD(int totalBytes)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_INIT_HUD].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::InitHUD]: totalBytes=%d", totalBytes);
    }
    LogMilestone("UIMemoryManager::InitHUD", hit);
    UIMemoryManager::InitHUD(totalBytes);
}

static void __cdecl Detour_UIMemoryManager_Destroy()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_DESTROY].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::Destroy]");
    }
    LogMilestone("UIMemoryManager::Destroy", hit);
    UIMemoryManager::Destroy();
}

static void __cdecl Detour_UIMemoryManager_SetMemoryMode(int mode)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_SET_MEMORY_MODE].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::SetMemoryMode]: mode=%d", mode);
    }
    LogMilestone("UIMemoryManager::SetMemoryMode", hit);
    UIMemoryManager::SetMemoryMode(mode);
}

static void __cdecl Detour_UIMemoryManager_SetHeapAlloc(bool useHeap)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_SET_HEAP_ALLOC].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::SetHeapAlloc]: useHeap=%d", useHeap ? 1 : 0);
    }
    LogMilestone("UIMemoryManager::SetHeapAlloc", hit);
    UIMemoryManager::SetHeapAlloc(useHeap);
}

static void __cdecl Detour_UIMemoryManager_PushMark()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_PUSH_MARK].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::PushMark]");
    }
    LogMilestone("UIMemoryManager::PushMark", hit);
    UIMemoryManager::PushMark();
}

static void __cdecl Detour_UIMemoryManager_PopMark()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_POP_MARK].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::PopMark]");
    }
    LogMilestone("UIMemoryManager::PopMark", hit);
    UIMemoryManager::PopMark();
}

static void __cdecl Detour_UIMemoryManager_PopAllMarks()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_POP_ALL_MARKS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::PopAllMarks]");
    }
    LogMilestone("UIMemoryManager::PopAllMarks", hit);
    UIMemoryManager::PopAllMarks();
}

static void* __cdecl Detour_UIMemoryManager_Alloc(int size, int alignMode)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_ALLOC].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::Alloc]: size=%d alignMode=%d", size, alignMode);
    }
    LogMilestone("UIMemoryManager::Alloc", hit);
    return UIMemoryManager::Alloc(size, alignMode);
}

static bool __cdecl Detour_UIMemoryManager_IsHeapAlloced(const void* ptr)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_IS_HEAP_ALLOCED].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::IsHeapAlloced]: ptr=%p", ptr);
    }
    LogMilestone("UIMemoryManager::IsHeapAlloced", hit);
    return UIMemoryManager::IsHeapAlloced(ptr);
}

static int __cdecl Detour_UIMemoryManager_MemoryTotal()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MEM_MEMORY_TOTAL].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMemoryManager::MemoryTotal]");
    }
    LogMilestone("UIMemoryManager::MemoryTotal", hit);
    return UIMemoryManager::MemoryTotal();
}

// ============================================================================
// UIMouse.cpp detours (8)
// ============================================================================

static void __cdecl Detour_UIMouse_StartGetRegions()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MOUSE_START_GET_REGIONS].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMouse::StartGetRegions]");
    }
    LogMilestone("UIMouse::StartGetRegions", hit);
    UIMouse::StartGetRegions();
}

static void __cdecl Detour_UIMouse_SetRegionTypeMeter(UIItemMeter* meter)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MOUSE_SET_REGION_METER].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMouse::SetRegionTypeMeter]: meter=%p", static_cast<void*>(meter));
    }
    LogMilestone("UIMouse::SetRegionTypeMeter", hit);
    UIMouse::SetRegionTypeMeter(meter);
}

static void __cdecl Detour_UIMouse_SetRegionTypeDataItem(UIDataItem* dataItem)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MOUSE_SET_REGION_DATAITEM].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMouse::SetRegionTypeDataItem]: dataItem=%p", static_cast<void*>(dataItem));
    }
    LogMilestone("UIMouse::SetRegionTypeDataItem", hit);
    UIMouse::SetRegionTypeDataItem(dataItem);
}

static void __cdecl Detour_UIMouse_SetRegionTypeDataDefn(UIDataDefn* dataDefn)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MOUSE_SET_REGION_DATADEFN].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMouse::SetRegionTypeDataDefn]: dataDefn=%p", static_cast<void*>(dataDefn));
    }
    LogMilestone("UIMouse::SetRegionTypeDataDefn", hit);
    UIMouse::SetRegionTypeDataDefn(dataDefn);
}

static void __cdecl Detour_UIMouse_SetRegionTypeScrollbar(UIScrollbar* scrollbar, float barY, float barHeight)
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MOUSE_SET_REGION_SCROLLBAR].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMouse::SetRegionTypeScrollbar]: scrollbar=%p", static_cast<void*>(scrollbar));
    }
    LogMilestone("UIMouse::SetRegionTypeScrollbar", hit);
    UIMouse::SetRegionTypeScrollbar(scrollbar, barY, barHeight);
}

static bool __cdecl Detour_UIMouse_LeftArrowClicked()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MOUSE_LEFT_ARROW_CLICKED].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMouse::LeftArrowClicked]");
    }
    LogMilestone("UIMouse::LeftArrowClicked", hit);
    return UIMouse::LeftArrowClicked();
}

static bool __cdecl Detour_UIMouse_RightArrowClicked()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MOUSE_RIGHT_ARROW_CLICKED].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMouse::RightArrowClicked]");
    }
    LogMilestone("UIMouse::RightArrowClicked", hit);
    return UIMouse::RightArrowClicked();
}

static bool __cdecl Detour_UIMouse_LeftClickSuperSpecialUltraDeluxe()
{
    LONG hit = InterlockedIncrement(&g_tier13Hooks[T13_MOUSE_LEFT_CLICK_SSUD].hits);
    if (hit == 1) {
        HookLog("FIRST HIT [UIMouse::LeftClickSuperSpecialUltraDeluxe]");
    }
    LogMilestone("UIMouse::LeftClickSuperSpecialUltraDeluxe", hit);
    return UIMouse::LeftClickSuperSpecialUltraDeluxe();
}

Tier13Entry g_tier13Hooks[T13_COUNT] = {
    // UIText.cpp (3)
    { "SecondsToHoursMinsSecs",                    0x004F8A30, reinterpret_cast<void*>(&Detour_SecondsToHoursMinsSecs),                    kPrologue_SecondsToHMS,           sizeof(kPrologue_SecondsToHMS),           {}, 0 },
    { "UIText::GetEndOfLine",                      0x004F8AA0, reinterpret_cast<void*>(&Detour_UIText_GetEndOfLine),                       kPrologue_UIText_GetEndOfLine,    sizeof(kPrologue_UIText_GetEndOfLine),    {}, 0 },
    { "UIText::Draw",                              0x004F8C70, reinterpret_cast<void*>(&Detour_UIText_Draw),                               kPrologue_UIText_Draw,            sizeof(kPrologue_UIText_Draw),            {}, 0 },
    // UIButtonConfig.cpp (7)
    { "UIButtonConfig::InitButtons",               0x004E89A0, reinterpret_cast<void*>(&Detour_UIButtonConfig_InitButtons),                kPrologue_BtnCfg_InitButtons,     sizeof(kPrologue_BtnCfg_InitButtons),     {}, 0 },
    { "UIButtonConfig::GetNumButtons",             0x004E8D10, reinterpret_cast<void*>(&Detour_UIButtonConfig_GetNumButtons),              kPrologue_BtnCfg_GetNumButtons,   sizeof(kPrologue_BtnCfg_GetNumButtons),   {}, 0 },
    { "UIButtonConfig::GetButton",                 0x004E8D20, reinterpret_cast<void*>(&Detour_UIButtonConfig_GetButton),                  kPrologue_BtnCfg_LoadInitFlag,    sizeof(kPrologue_BtnCfg_LoadInitFlag),    {}, 0 },
    { "UIButtonConfig::GetSelectedButton",         0x004E8D40, reinterpret_cast<void*>(&Detour_UIButtonConfig_GetSelectedButton),          kPrologue_BtnCfg_LoadInitFlag,    sizeof(kPrologue_BtnCfg_LoadInitFlag),    {}, 0 },
    { "UIButtonConfig::SetSelectedButtonIndex",    0x004E8D60, reinterpret_cast<void*>(&Detour_UIButtonConfig_SetSelectedButtonIndex),     kPrologue_BtnCfg_SetSelectedIdx,  sizeof(kPrologue_BtnCfg_SetSelectedIdx),  {}, 0 },
    { "UIButtonConfig::SetUpdated",                0x004E8D70, reinterpret_cast<void*>(&Detour_UIButtonConfig_SetUpdated),                 kPrologue_BtnCfg_SetUpdated,      sizeof(kPrologue_BtnCfg_SetUpdated),      {}, 0 },
    { "UIButtonConfig::IsUpdated",                 0x004E8D80, reinterpret_cast<void*>(&Detour_UIButtonConfig_IsUpdated),                  kPrologue_BtnCfg_IsUpdated,       sizeof(kPrologue_BtnCfg_IsUpdated),       {}, 0 },
    // UICommandManager.cpp (7)
    { "UICommandCloseScreenFn",                    0x004E8D90, reinterpret_cast<void*>(&Detour_UICommandCloseScreenFn),                    kPrologue_Arg0TestEax,            sizeof(kPrologue_Arg0TestEax),            {}, 0 },
    { "UICommandManager::PopCommand",              0x004E8DF0, reinterpret_cast<void*>(&Detour_UICommandManager_PopCommand),               kPrologue_CmdMgr_LoadStackSize,   sizeof(kPrologue_CmdMgr_LoadStackSize),   {}, 0 },
    { "UICommandManager::ExecuteTopYesFn",         0x004E8E50, reinterpret_cast<void*>(&Detour_UICommandManager_ExecuteTopYesFn),          kPrologue_CmdMgr_LoadStackSize,   sizeof(kPrologue_CmdMgr_LoadStackSize),   {}, 0 },
    { "UICommandManager::ExecuteTopNoFn",          0x004E8E80, reinterpret_cast<void*>(&Detour_UICommandManager_ExecuteTopNoFn),           kPrologue_CmdMgr_LoadStackSize,   sizeof(kPrologue_CmdMgr_LoadStackSize),   {}, 0 },
    { "UICommandManager::Process",                 0x004E8EB0, reinterpret_cast<void*>(&Detour_UICommandManager_Process),                  kPrologue_CmdMgr_LoadStackSize,   sizeof(kPrologue_CmdMgr_LoadStackSize),   {}, 0 },
    { "UICommandManager::Init",                    0x004E8FA0, reinterpret_cast<void*>(&Detour_UICommandManager_Init),                     kPrologue_CmdMgr_Init,            sizeof(kPrologue_CmdMgr_Init),            {}, 0 },
    { "UICommandManager::PushCommand",             0x004E8FB0, reinterpret_cast<void*>(&Detour_UICommandManager_PushCommand),              kPrologue_CmdMgr_PushCommand,     sizeof(kPrologue_CmdMgr_PushCommand),     {}, 0 },
    // UIMemoryManager.cpp (12)
    { "LinearMemoryManager::Alloc",                0x004F3220, reinterpret_cast<void*>(&Detour_LinearMemoryManager_Alloc),                 kPrologue_LinearMem_Alloc,        sizeof(kPrologue_LinearMem_Alloc),        {}, 0 },
    { "UIMemoryManager::Init",                     0x004F3270, reinterpret_cast<void*>(&Detour_UIMemoryManager_Init),                      kPrologue_MemMgr_LoadInit,        sizeof(kPrologue_MemMgr_LoadInit),        {}, 0 },
    { "UIMemoryManager::InitHUD",                  0x004F32C0, reinterpret_cast<void*>(&Detour_UIMemoryManager_InitHUD),                   kPrologue_MemMgr_LoadInit,        sizeof(kPrologue_MemMgr_LoadInit),        {}, 0 },
    { "UIMemoryManager::Destroy",                  0x004F3310, reinterpret_cast<void*>(&Detour_UIMemoryManager_Destroy),                   kPrologue_MemMgr_Destroy,         sizeof(kPrologue_MemMgr_Destroy),         {}, 0 },
    { "UIMemoryManager::SetMemoryMode",            0x004F33F0, reinterpret_cast<void*>(&Detour_UIMemoryManager_SetMemoryMode),             kPrologue_MemMgr_SetMode,         sizeof(kPrologue_MemMgr_SetMode),         {}, 0 },
    { "UIMemoryManager::SetHeapAlloc",             0x004F3400, reinterpret_cast<void*>(&Detour_UIMemoryManager_SetHeapAlloc),              kPrologue_MemMgr_SetHeapAlloc,    sizeof(kPrologue_MemMgr_SetHeapAlloc),    {}, 0 },
    { "UIMemoryManager::PushMark",                 0x004F3410, reinterpret_cast<void*>(&Detour_UIMemoryManager_PushMark),                  kPrologue_MemMgr_LoadUseMainPool, sizeof(kPrologue_MemMgr_LoadUseMainPool), {}, 0 },
    { "UIMemoryManager::PopMark",                  0x004F3460, reinterpret_cast<void*>(&Detour_UIMemoryManager_PopMark),                   kPrologue_MemMgr_LoadUseMainPool, sizeof(kPrologue_MemMgr_LoadUseMainPool), {}, 0 },
    { "UIMemoryManager::PopAllMarks",              0x004F34C0, reinterpret_cast<void*>(&Detour_UIMemoryManager_PopAllMarks),               kPrologue_MemMgr_LoadUseMainPool, sizeof(kPrologue_MemMgr_LoadUseMainPool), {}, 0 },
    { "UIMemoryManager::Alloc",                    0x004F3520, reinterpret_cast<void*>(&Detour_UIMemoryManager_Alloc),                     kPrologue_MemMgr_LoadUseLinear,   sizeof(kPrologue_MemMgr_LoadUseLinear),   {}, 0 },
    { "UIMemoryManager::IsHeapAlloced",            0x004F35F0, reinterpret_cast<void*>(&Detour_UIMemoryManager_IsHeapAlloced),             kPrologue_Arg0TestEax,            sizeof(kPrologue_Arg0TestEax),            {}, 0 },
    { "UIMemoryManager::MemoryTotal",              0x004F3670, reinterpret_cast<void*>(&Detour_UIMemoryManager_MemoryTotal),               kPrologue_MemMgr_LoadUseMainPool, sizeof(kPrologue_MemMgr_LoadUseMainPool), {}, 0 },
    // UIMouse.cpp (8)
    { "UIMouse::StartGetRegions",                  0x004F5FC0, reinterpret_cast<void*>(&Detour_UIMouse_StartGetRegions),                   kPrologue_Mouse_StartGetRegions,  sizeof(kPrologue_Mouse_StartGetRegions),  {}, 0 },
    { "UIMouse::SetRegionTypeMeter",               0x004F6110, reinterpret_cast<void*>(&Detour_UIMouse_SetRegionTypeMeter),                kPrologue_Mouse_LoadGetRegions,   sizeof(kPrologue_Mouse_LoadGetRegions),   {}, 0 },
    { "UIMouse::SetRegionTypeDataItem",            0x004F61A0, reinterpret_cast<void*>(&Detour_UIMouse_SetRegionTypeDataItem),             kPrologue_Mouse_LoadGetRegions,   sizeof(kPrologue_Mouse_LoadGetRegions),   {}, 0 },
    { "UIMouse::SetRegionTypeDataDefn",            0x004F6240, reinterpret_cast<void*>(&Detour_UIMouse_SetRegionTypeDataDefn),             kPrologue_Mouse_LoadGetRegions,   sizeof(kPrologue_Mouse_LoadGetRegions),   {}, 0 },
    { "UIMouse::SetRegionTypeScrollbar",           0x004F62E0, reinterpret_cast<void*>(&Detour_UIMouse_SetRegionTypeScrollbar),            kPrologue_Mouse_LoadGetRegions,   sizeof(kPrologue_Mouse_LoadGetRegions),   {}, 0 },
    { "UIMouse::LeftArrowClicked",                 0x004F6CA0, reinterpret_cast<void*>(&Detour_UIMouse_LeftArrowClicked),                  kPrologue_Mouse_LeftArrow,        sizeof(kPrologue_Mouse_LeftArrow),        {}, 0 },
    { "UIMouse::RightArrowClicked",                0x004F6CC0, reinterpret_cast<void*>(&Detour_UIMouse_RightArrowClicked),                 kPrologue_Mouse_RightArrow,       sizeof(kPrologue_Mouse_RightArrow),       {}, 0 },
    { "UIMouse::LeftClickSuperSpecialUltraDeluxe", 0x004F6CE0, reinterpret_cast<void*>(&Detour_UIMouse_LeftClickSuperSpecialUltraDeluxe),  kPrologue_Mouse_LeftClick,        sizeof(kPrologue_Mouse_LeftClick),        {}, 0 },
};

} // namespace

void HooksTier13_Install()
{
    HookLog("--- Installing Tier 13 Core UI (Text/BtnCfg/CmdMgr/MemMgr/Mouse) Hooks ---");
    int installed = 0;
    for (int i = 0; i < T13_COUNT; ++i) {
        Tier13Entry& e = g_tier13Hooks[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("--- Tier 13 Hook Install Complete: %d / %d active ---", installed, T13_COUNT);
}

void HooksTier13_Remove()
{
    for (int i = T13_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier13Hooks[i].hook);
    }
}

void HooksTier13_LogSummary()
{
    HookLog("=== Tier 13 Core UI (Text/BtnCfg/CmdMgr/MemMgr/Mouse) Summary ===");
    for (int i = 0; i < T13_COUNT; ++i) {
        const Tier13Entry& e = g_tier13Hooks[i];
        HookLog("  %-42s @ 0x%08lX [%s]: %8ld hits",
                e.name,
                static_cast<unsigned long>(e.retailAddr),
                e.hook.installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(e.hits));
    }
}
