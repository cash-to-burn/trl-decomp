#include "game/menu/UIItemModel.h"

#include "game/instance.h"

static void ModelDestroyThunk(UIItem* item)
{
    static_cast<UIItemModel*>(item)->RemoveInstance();
}

static UIItemFnTable s_modelFnTable = {
    nullptr, ModelDestroyThunk, nullptr, nullptr,
    nullptr, nullptr,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004efa20
void UIItemModel::SetVirtualTable()
{
    fnTable = &s_modelFnTable;
}

// PDB: 0x004efab0
void UIItemModel::RemoveInstance()
{
    if (runModel) {
        runModel->instance = nullptr;
        runModel->modelRunFlags = 0;
    }
}

// PDB: 0x004efc50
bool UIItemModel::LoadInstance()
{
    if (!runModel || !name[0]) {
        return false;
    }
    return runModel->instance != nullptr;
}

// PDB: 0x004efea0
void UIItemModel::PositionObjectForCamera(float offX, float offY)
{
    if (!runModel || !runModel->instance) {
        return;
    }
    (void)offX;
    (void)offY;
    runModel->modelRotZ += rotZStickSpeed * (1.0f / 60.0f);
}
