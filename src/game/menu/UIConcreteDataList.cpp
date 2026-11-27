#include "game/menu/UIConcreteDataList.h"

#include "game/menu/UIButtonConfig.h"
#include "game/menu/UIDataList.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {

// Retail global singletons & functions
constexpr uintptr_t kGlobalGameDBAddr     = 0x010c0998; // GameDB*
constexpr uintptr_t kGlobalInputSysAddr   = 0x011015c0; // InputSystem*
constexpr uintptr_t kGlobalPlayerAddr     = 0x0111707c; // Player*

// Unlockables query: bool (__thiscall *)(void* unlockMgr, uint32_t unlockID)
bool Retail_UnlockMgr_IsUnlocked(void* unlockMgr, uint32_t unlockID)
{
    using Fn = bool(__thiscall*)(void*, uint32_t);
    return reinterpret_cast<Fn>(0x0046e700)(unlockMgr, unlockID);
}

// Dialogue helpers
char* Retail_SAVE_GetDialogueText(int index)
{
    using Fn = char*(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x005bfc60)(index);
}

int Retail_SAVE_GetDialogueCount()
{
    using Fn = int(__cdecl*)();
    return reinterpret_cast<Fn>(0x005bfca0)();
}

// Dialogue item process callback (0x0042ef20)
constexpr uintptr_t kUIDialogueProcessAddr = 0x0042ef20;

// Savegame manager singleton & methods
void* Retail_MSSavePtr()
{
    using Fn = void*(__cdecl*)();
    return reinterpret_cast<Fn>(0x005bb5c0)();
}

bool Retail_MSSave_IsUpdated(void* saveMgr)
{
    using Fn = bool(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x005bc010)(saveMgr);
}

bool Retail_MSSave_CanCreateNewSave(void* saveMgr)
{
    using Fn = bool(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x005bbfc0)(saveMgr);
}

int Retail_MSSave_GetSaveCount(void* saveMgr)
{
    using Fn = int(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x005bbc80)(saveMgr);
}

void* Retail_MSSave_GetSaveEntry(void* saveMgr, int index)
{
    using Fn = void*(__thiscall*)(void*, int);
    return reinterpret_cast<Fn>(0x005bbc90)(saveMgr, index);
}

void Retail_MSSave_SaveSlot(void* saveMgr, int index)
{
    using Fn = void(__thiscall*)(void*, int);
    reinterpret_cast<Fn>(0x005bc460)(saveMgr, index);
}

void Retail_MSSave_LoadSlot(void* saveMgr, int index)
{
    using Fn = void(__thiscall*)(void*, int);
    reinterpret_cast<Fn>(0x005bcbb0)(saveMgr, index);
}

void Retail_MSSave_DeleteSlot(void* saveMgr, int index)
{
    using Fn = void(__thiscall*)(void*, int);
    reinterpret_cast<Fn>(0x005bc4d0)(saveMgr, index);
}

// Screen management
void Retail_UIScreen_Pop()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004f7b10)();
}

void Retail_UIScreen_Push(int screenId, int param)
{
    using Fn = void(__cdecl*)(int, int);
    reinterpret_cast<Fn>(0x004f79d0)(screenId, param);
}

// Localization
int Retail_localstr_get_language()
{
    using Fn = int(__cdecl*)();
    return reinterpret_cast<Fn>(0x004e3f90)();
}

char* Retail_localstr_get(int strId)
{
    using Fn = char*(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004e4050)(strId);
}

// Input binding helpers
void* Retail_InputMgr_GetBinding(void* inputMgr, uint32_t actionId, int slot)
{
    using Fn = void*(__thiscall*)(void*, uint32_t, int);
    return reinterpret_cast<Fn>(0x004e1110)(inputMgr, actionId, slot);
}

void Retail_InputMgr_Unbind(void* inputMgr, uint32_t actionId, uint32_t keyCode)
{
    using Fn = void(__thiscall*)(void*, uint32_t, uint32_t);
    reinterpret_cast<Fn>(0x004e11d0)(inputMgr, actionId, keyCode);
}

void* Retail_InputMgr_GetKeyInfo(void* inputMgr, uint32_t keyCode)
{
    using Fn = void*(__thiscall*)(void*, uint32_t);
    void** vtable = *reinterpret_cast<void***>(inputMgr);
    return reinterpret_cast<Fn>(vtable[0x18 / 4])(inputMgr, keyCode);
}

// Retail CRT _snprintf (0x00ee6195)
int Retail_snprintf_1(char* buf, size_t count, const char* fmt, const char* a)
{
    using Fn = int(__cdecl*)(char*, size_t, const char*, const char*);
    return reinterpret_cast<Fn>(0x00ee6195)(buf, count, fmt, a);
}

int Retail_snprintf_2(char* buf, size_t count, const char* fmt, const char* a, const char* b)
{
    using Fn = int(__cdecl*)(char*, size_t, const char*, const char*, const char*);
    return reinterpret_cast<Fn>(0x00ee6195)(buf, count, fmt, a, b);
}

} // namespace

// Retail: 0x004e9070 | PDB: 0x004ea5d0
void* UIDataItem_GetUniqueID(UIDataItem* item)
{
    return item->runDataItem->gameData;
}

// Retail: 0x004e9080 | PDB: 0x004ea5e0
bool UIDataItems_MatchID(void* idA, void* idB)
{
    return idA == idB;
}

// Retail: ICF-shared | PDB: 0x0061c550
bool UIDefaultDataListCreate(UIDataList* /*list*/, UIMenu* /*menu*/)
{
    return false;
}

// Retail: 0x004e9090 | PDB: 0x004ea5f0
bool UIUnlockablesDataListCreate(UIDataList* list, UIMenu* menu)
{
    int count = list->dataDefnCount;
    if (list->AllocateRunData(count, menu, nullptr, nullptr, nullptr)) {
        bool hideLocked = ((list->dataListFlags >> 11) & 1) != 0;
        UIDataDefn** defns = list->GetDataDefns();
        for (int i = 0; i < count; ++i) {
            UIDataDefn* defn = defns[i];
            uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
            void* unlockMgr = *reinterpret_cast<void**>(gameDB + 0x4c);
            uint16_t unlockId = static_cast<uint16_t>(defn->textID);
            bool unlocked = Retail_UnlockMgr_IsUnlocked(unlockMgr, unlockId);
            defn->isEnabled = unlocked ? 1 : 0;
            if (!hideLocked || unlocked) {
                if (!list->AddDataDefnItem(defn->textID, "Unlockables List")) {
                    return false;
                }
            }
        }
    }
    return true;
}

// Retail: 0x004e9130 | PDB: 0x004ea690
bool UIPlayerGearDataListCreate(UIDataList* list, UIMenu* menu)
{
    if (list->AllocateRunData(11, menu, nullptr, nullptr, nullptr)) {
        int id = 2;
        for (int off = 0x3f8; off < 0x440; off += 8, ++id) {
            uint8_t* player = *reinterpret_cast<uint8_t**>(kGlobalPlayerAddr);
            if (*reinterpret_cast<uint32_t*>(player + off) != 0) {
                if (!list->AddDataDefnItem(static_cast<int16_t>(id), "Gear Data List")) {
                    return false;
                }
            }
        }
    }
    return true;
}

// Retail: 0x004e91a0
void* UILevelDialogueGetText(void* /*gameData*/, int itemIndex, int /*textIndex*/)
{
    return Retail_SAVE_GetDialogueText(itemIndex);
}

// Retail: 0x004e91b0 | PDB: 0x004ea710
bool UILevelDialogueDataListCreate(UIDataList* list, UIMenu* menu)
{
    int count = Retail_SAVE_GetDialogueCount();
    if (list->AllocateRunData(count, menu, nullptr, nullptr, nullptr)) {
        auto processFn = reinterpret_cast<UIDataItemProcessFn>(kUIDialogueProcessAddr);
        for (int i = 0; i < count; ++i) {
            if (!list->AddItem(processFn, nullptr, UILevelDialogueGetText, nullptr, "Dialogue Data List")) {
                return false;
            }
        }
    }
    return true;
}

// Retail: 0x004e9210 | PDB: 0x004ea770
bool UISGSaveGamesIsUpdated(UIDataList* /*list*/)
{
    return Retail_MSSave_IsUpdated(Retail_MSSavePtr());
}

// Retail: 0x004e9220 | PDB: 0x004ea780
bool UISGLoadGamesIsUpdated(UIDataList* /*list*/)
{
    if (!Retail_MSSave_IsUpdated(Retail_MSSavePtr())) {
        return false;
    }
    if (Retail_MSSave_GetSaveCount(Retail_MSSavePtr()) == 0) {
        Retail_UIScreen_Pop();
        return false;
    }
    return true;
}

// Retail: 0x004e9250 | PDB: 0x004ea7f0
int UISGSaveGameSelectProcess(UIDataList* /*list*/, UIDataItem* item, int ctrl)
{
    if (ctrl == 5) {
        int slot = static_cast<int16_t>(item->runDataItem->index);
        Retail_MSSave_SaveSlot(Retail_MSSavePtr(), slot);
    } else if (ctrl == 10) {
        int slot = static_cast<int16_t>(item->runDataItem->index);
        Retail_MSSave_DeleteSlot(Retail_MSSavePtr(), slot);
    }
    return 0;
}

// Retail: 0x004e92a0 | PDB: 0x004ea840
int UISGLoadGameSelectProcess(UIDataList* /*list*/, UIDataItem* item, int ctrl)
{
    if (ctrl == 5) {
        int slot = static_cast<int16_t>(item->runDataItem->index);
        Retail_MSSave_LoadSlot(Retail_MSSavePtr(), slot);
    } else if (ctrl == 10) {
        int slot = static_cast<int16_t>(item->runDataItem->index);
        Retail_MSSave_DeleteSlot(Retail_MSSavePtr(), slot);
    }
    return 0;
}

// Retail: 0x004e92f0 | PDB: 0x004ea980
bool UIControllerConfigIsUpdated(UIDataList* /*list*/)
{
    if (UIButtonConfig::IsUpdated()) {
        UIButtonConfig::SetUpdated(false);
        return true;
    }
    return false;
}

// Retail: 0x004e9310 | PDB: 0x004ea9a0
int UIControllerConfigSelectProcess(UIDataList* /*list*/, UIDataItem* item, int ctrl)
{
    if (ctrl == 5) {
        unsigned int index = static_cast<unsigned int>(static_cast<int16_t>(item->runDataItem->index));
        UIButtonConfig::SetSelectedButtonIndex(index);
        Retail_UIScreen_Push(0x18, 0);
    } else if (ctrl == 10) {
        unsigned int index = static_cast<unsigned int>(static_cast<int16_t>(item->runDataItem->index));
        UIButtonConfig::Button& btn = UIButtonConfig::GetButton(index);
        uint8_t* inputSys = *reinterpret_cast<uint8_t**>(kGlobalInputSysAddr);
        void* inputMgr = *reinterpret_cast<void**>(inputSys + 0x08);
        for (int i = 0; i < 3; ++i) {
            uint8_t* binding = static_cast<uint8_t*>(
                Retail_InputMgr_GetBinding(inputMgr, btn.m_MappedButtonId, 2 - i));
            if (binding != nullptr && binding[2] == 0) {
                uint16_t keyCode = *reinterpret_cast<uint16_t*>(binding);
                Retail_InputMgr_Unbind(inputMgr, btn.m_MappedButtonId, keyCode);
                break;
            }
        }
        UIButtonConfig::SetSelectedButtonIndex(index);
        UIButtonConfig::SetUpdated(true);
    }
    return 0;
}

// Retail: 0x004e93c0
void* UISGGetSaveText(void* /*gameData*/, int itemIndex, int /*textIndex*/)
{
    void* saveMgr = Retail_MSSavePtr();
    if (itemIndex >= Retail_MSSave_GetSaveCount(saveMgr)) {
        uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
        uint8_t* uiData = *reinterpret_cast<uint8_t**>(gameDB + 0x10);
        int16_t strId = *reinterpret_cast<int16_t*>(uiData + 0x1d8);
        return Retail_localstr_get(strId);
    }
    uint8_t* entry = static_cast<uint8_t*>(Retail_MSSave_GetSaveEntry(Retail_MSSavePtr(), itemIndex));
    return *reinterpret_cast<char**>(entry + 0x0c);
}

// Retail: 0x004e9400 | PDB: 0x004ea890
bool UISGSaveGamesDataList(UIDataList* list, UIMenu* menu)
{
    unsigned int extra = Retail_MSSave_CanCreateNewSave(Retail_MSSavePtr()) ? 1u : 0u;
    unsigned int count = extra + static_cast<unsigned int>(Retail_MSSave_GetSaveCount(Retail_MSSavePtr()));
    if (list->AllocateRunData(static_cast<int>(count), menu,
                              UIDataItem_GetUniqueID, UIDataItems_MatchID,
                              UISGSaveGamesIsUpdated)) {
        for (unsigned int i = 0; i < count; ++i) {
            if (!list->AddItem(UISGSaveGameSelectProcess,
                               reinterpret_cast<void*>(static_cast<uintptr_t>(i)),
                               UISGGetSaveText, nullptr, "")) {
                return false;
            }
        }
    }
    return true;
}

// Retail: 0x004e9480 | PDB: 0x004ea910
bool UISGLoadGamesDataList(UIDataList* list, UIMenu* menu)
{
    unsigned int count = static_cast<unsigned int>(Retail_MSSave_GetSaveCount(Retail_MSSavePtr()));
    if (list->AllocateRunData(static_cast<int>(count), menu,
                              UIDataItem_GetUniqueID, UIDataItems_MatchID,
                              UISGLoadGamesIsUpdated)) {
        for (unsigned int i = 0; i < count; ++i) {
            if (!list->AddItem(UISGLoadGameSelectProcess,
                               reinterpret_cast<void*>(static_cast<uintptr_t>(i)),
                               UISGGetSaveText, nullptr, "")) {
                return false;
            }
        }
    }
    return true;
}

// Retail: 0x004e94f0
void* UIControllerConfigGetText(void* /*gameData*/, int itemIndex, int textIndex)
{
    UIButtonConfig::Button& btn = UIButtonConfig::GetButton(static_cast<unsigned int>(itemIndex));
    if (textIndex == 0) {
        if (btn.m_ButtonTextId != -1) {
            return Retail_localstr_get(btn.m_ButtonTextId);
        }
        switch (Retail_localstr_get_language()) {
        case 1:
            return const_cast<char*>("Marcher");
        case 2:
            return const_cast<char*>("Gehen");
        case 3:
            return const_cast<char*>("Cammina");
        case 4:
            return const_cast<char*>("Caminar");
        case 7:
            return const_cast<char*>("Marsz");
        case 9:
            return const_cast<char*>("\xd0\x98\xd0\xb4\xd1\x82\xd0\xb8");
        default:
            return const_cast<char*>("Walk");
        }
    }

    uint8_t* inputSys = *reinterpret_cast<uint8_t**>(kGlobalInputSysAddr);
    void* inputMgr = *reinterpret_cast<void**>(inputSys + 0x08);
    std::memset(btn.m_MappedButtonsText, 0, sizeof(btn.m_MappedButtonsText));

    int count = 0;
    for (int i = 0; i < 3; ++i) {
        uint8_t* binding = static_cast<uint8_t*>(
            Retail_InputMgr_GetBinding(inputMgr, btn.m_MappedButtonId, i));
        if (binding == nullptr) {
            continue;
        }
        uint16_t keyCode = *reinterpret_cast<uint16_t*>(binding);
        uint8_t* keyInfo = static_cast<uint8_t*>(Retail_InputMgr_GetKeyInfo(inputMgr, keyCode));
        if (keyInfo == nullptr || binding[2] != 0) {
            continue;
        }
        const char* keyName = *reinterpret_cast<const char**>(keyInfo + 0x0c);
        if (count == 0) {
            Retail_snprintf_1(btn.m_MappedButtonsText, 63, "%s", keyName);
        } else {
            Retail_snprintf_2(btn.m_MappedButtonsText, 63, "%s/%s", btn.m_MappedButtonsText, keyName);
        }
        ++count;
    }

    return btn.m_MappedButtonsText;
}

// Retail: 0x004e9630 | PDB: 0x004eab20
bool UIControllerConfigDataList(UIDataList* list, UIMenu* menu)
{
    unsigned int count = UIButtonConfig::GetNumButtons();
    if (list->AllocateRunData(static_cast<int>(count), menu,
                              UIDataItem_GetUniqueID, UIDataItems_MatchID,
                              UIControllerConfigIsUpdated)) {
        for (unsigned int i = 0; i < count; ++i) {
            if (!list->AddItem(UIControllerConfigSelectProcess,
                               reinterpret_cast<void*>(static_cast<uintptr_t>(i)),
                               UIControllerConfigGetText, nullptr, "")) {
                return false;
            }
        }
    }
    return true;
}
