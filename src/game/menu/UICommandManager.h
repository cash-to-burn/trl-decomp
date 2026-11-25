#ifndef GAME_MENU_UICOMMANDMANAGER_H
#define GAME_MENU_UICOMMANDMANAGER_H

#include <cstdint>

typedef void (*UICommandCallback)(void*);

void UICommandCloseScreenFn(void* userData); // PDB: 0x004ea2f0

namespace UICommandManager {

struct UICommandData {
    UICommandCallback yesFn;    // 0x00
    void* yesData;              // 0x04
    UICommandCallback noFn;     // 0x08
    void* noData;               // 0x0c
    UICommandCallback updateFn; // 0x10
    void* updateData;           // 0x14
};

void Init();                                                      // PDB: 0x004ea500
void PushCommand(const UICommandData& cmd);                       // PDB: 0x004ea510
void PopCommand();                                                // PDB: 0x004ea350
void ExecuteTopYesFn();                                           // PDB: 0x004ea3b0
void ExecuteTopNoFn();                                            // PDB: 0x004ea3e0
void Process();                                                   // PDB: 0x004ea410

} // namespace UICommandManager

#endif // GAME_MENU_UICOMMANDMANAGER_H
