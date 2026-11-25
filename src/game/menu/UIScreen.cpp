#include "game/menu/UIScreen.h"

#include "game/menu/UIMemoryManager.h"

// PDB: 0x004f8900
void UIScreen::Destroy()
{
    if (mainMenu) {
        mainMenu->Destroy();
    }
    if (backgroundItems) {
        backgroundItems->Destroy();
    }
}

// PDB: 0x004f8970
void UIScreen::StartAnim(int animID)
{
    if (!screenRun || !animGroup) {
        return;
    }
    UIAnimSet* set = animGroup->FindAnim(animID);
    if (set) {
        screenRun->StartAnimSet(set);
    }
}

// PDB: 0x004f89d0
bool UIScreen::IsAnimDone() const
{
    if (screenRun && !screenRun->IsAnimDone()) {
        return false;
    }
    if (mainMenu && !mainMenu->IsAnimDone()) {
        return false;
    }
    return true;
}

// PDB: 0x004f8a30
void UIScreen::DoFront()
{
    if (mainMenu) {
        mainMenu->DoFront();
    }
}

// PDB: 0x004f8ab0
void UIScreen::DoBack()
{
    if (mainMenu) {
        mainMenu->DoBack();
    }
}

// PDB: 0x004f8ae0
void UIScreen::Draw()
{
    if (backgroundItems) {
        backgroundItems->Draw(0.0f, 0.0f);
    }
    if (mainMenu) {
        mainMenu->Draw(0.0f, 0.0f);
    }
}

// PDB: 0x004f9100
void UIScreen::Init()
{
    if (!screenRun) {
        screenRun = static_cast<UIAnimRun*>(UIMemoryManager::Alloc(sizeof(UIAnimRun)));
        if (screenRun) {
            screenRun->ClearAnimation();
        }
    }
    if (backgroundItems) {
        backgroundItems->SetVirtualTable();
        backgroundItems->Init();
    }
    if (mainMenu) {
        mainMenu->Init();
    }
}

// PDB: 0x004f9220
void UIScreen::Close()
{
    if (mainMenu) {
        mainMenu->Close();
    }
}

// PDB: 0x004f9270
bool UIScreen::IsCloseDone() const
{
    return IsAnimDone();
}

// PDB: 0x004f92c0
int UIScreen::Process(menu_ctrl_t ctrl)
{
    if (screenRun && screenRun->HaveAnim()) {
        screenRun->timer += 1.0f / 60.0f;
    }
    if (mainMenu) {
        return mainMenu->Process(ctrl);
    }
    return 0;
}
