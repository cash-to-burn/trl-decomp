#include "game/menu/UICommandManager.h"

#include <cstring>

// PDB: 0x004ea2f0
void UICommandCloseScreenFn(void* userData)
{
    (void)userData;
}

namespace UICommandManager {

static const int MAX_COMMAND_STACK = 16;
static UICommandData s_CommandStack[MAX_COMMAND_STACK];
static int s_CommandCount = 0;

// PDB: 0x004ea500
void Init()
{
    std::memset(s_CommandStack, 0, sizeof(s_CommandStack));
    s_CommandCount = 0;
}

// PDB: 0x004ea510
void PushCommand(const UICommandData& cmd)
{
    if (s_CommandCount < MAX_COMMAND_STACK) {
        s_CommandStack[s_CommandCount++] = cmd;
    }
}

// PDB: 0x004ea350
void PopCommand()
{
    if (s_CommandCount > 0) {
        --s_CommandCount;
    }
}

// PDB: 0x004ea3b0
void ExecuteTopYesFn()
{
    if (s_CommandCount <= 0) {
        return;
    }
    UICommandData top = s_CommandStack[s_CommandCount - 1];
    if (top.yesFn) {
        top.yesFn(top.yesData);
    }
}

// PDB: 0x004ea3e0
void ExecuteTopNoFn()
{
    if (s_CommandCount <= 0) {
        return;
    }
    UICommandData top = s_CommandStack[s_CommandCount - 1];
    if (top.noFn) {
        top.noFn(top.noData);
    }
}

// PDB: 0x004ea410
void Process()
{
    if (s_CommandCount <= 0) {
        return;
    }
    UICommandData& top = s_CommandStack[s_CommandCount - 1];
    if (top.updateFn) {
        top.updateFn(top.updateData);
    }
}

} // namespace UICommandManager
