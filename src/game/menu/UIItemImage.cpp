#include "game/menu/UIItemImage.h"

static void ImageProcThunk(UIItem* item, int ctrl)
{
    static_cast<UIItemImage*>(item)->ProcessImage(ctrl);
}

static UIItemFnTable s_imageFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    nullptr, ImageProcThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004ee5d0
void UIItemImage::SetVirtualTable()
{
    fnTable = &s_imageFnTable;
}

// PDB: 0x004ee160
const char* UIItemImage::GetCurrentImageName() const
{
    return filename[0] ? filename : widename;
}

// PDB: 0x004ee1e0
void UIItemImage::ProcessImage(int ctrl)
{
    (void)ctrl;
    if (runImage && runImage->animRun.HaveAnim()) {
        runImage->animRun.timer += 1.0f / 60.0f;
    }
}
