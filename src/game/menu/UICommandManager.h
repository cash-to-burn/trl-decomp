#ifndef GAME_MENU_UICOMMANDMANAGER_H
#define GAME_MENU_UICOMMANDMANAGER_H

#include <cstddef>
#include <cstdint>

typedef void (*UICommandCallback)(void*);
typedef int (*UICommandProcessFn)(int);

void UICommandCloseScreenFn(void* userData); // 0x004e8d90 (PDB: 0x004ea2f0)

namespace UICommandManager {

// PDB TI: 0x9c13 / size: 0x28 (40 bytes)
struct UICommandData {
    UICommandCallback yesFn;      // 0x00
    void* yesData;                // 0x04
    UICommandCallback noFn;       // 0x08
    void* noData;                 // 0x0c
    UICommandProcessFn processFn; // 0x10
    int processParam;             // 0x14
    void* titleText;              // 0x18
    void* bodyText;               // 0x1c
    void* yesText;                // 0x20
    void* noText;                 // 0x24
};
static_assert(sizeof(UICommandData) == 0x28, "UICommandData size mismatch");
static_assert(offsetof(UICommandData, yesFn) == 0x00, "UICommandData::yesFn offset mismatch");
static_assert(offsetof(UICommandData, yesData) == 0x04, "UICommandData::yesData offset mismatch");
static_assert(offsetof(UICommandData, noFn) == 0x08, "UICommandData::noFn offset mismatch");
static_assert(offsetof(UICommandData, noData) == 0x0c, "UICommandData::noData offset mismatch");
static_assert(offsetof(UICommandData, processFn) == 0x10, "UICommandData::processFn offset mismatch");
static_assert(offsetof(UICommandData, processParam) == 0x14, "UICommandData::processParam offset mismatch");
static_assert(offsetof(UICommandData, titleText) == 0x18, "UICommandData::titleText offset mismatch");
static_assert(offsetof(UICommandData, bodyText) == 0x1c, "UICommandData::bodyText offset mismatch");
static_assert(offsetof(UICommandData, yesText) == 0x20, "UICommandData::yesText offset mismatch");
static_assert(offsetof(UICommandData, noText) == 0x24, "UICommandData::noText offset mismatch");

void Init();                                                                 // 0x004e8fa0 (PDB: 0x004ea500)
void PushCommand(UICommandCallback yesFn, void* yesData,
                 UICommandCallback noFn, void* noData,
                 UICommandProcessFn processFn, int processParam);            // 0x004e8fb0 (PDB: 0x004ea510)
void PopCommand();                                                           // 0x004e8df0 (PDB: 0x004ea350)
void ExecuteTopYesFn();                                                      // 0x004e8e50 (PDB: 0x004ea3b0)
void ExecuteTopNoFn();                                                       // 0x004e8e80 (PDB: 0x004ea3e0)
void Process();                                                              // 0x004e8eb0 (PDB: 0x004ea410)

} // namespace UICommandManager

#endif // GAME_MENU_UICOMMANDMANAGER_H
