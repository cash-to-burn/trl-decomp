#include "game/menu/UIStyle.h"

// PDB: 0x004f9eb0 (UIStyleText::SetDefault)
void UIStyleText::SetDefault()
{
    textAlign = 0;
    pad01 = 0;
    lineLeading = 0;
    pad03 = 0;
    wrapWidth = 0.0f;
    color = 0xFFFFFFFFu;
    scaleX = 1.0f;
    scaleY = 1.0f;
    animGroup = nullptr;
}
