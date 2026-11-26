// ============================================================================
// game/menu/UIStyle.cpp — Retail-verified decompilation of game/menu/UIStyle.obj
// Retail trl.exe range: 0x004f8380..0x004f83a1 (1 function, 34 B)
// PDB module: game/menu/UIStyle.obj (tr7.pdb stream 282, delta -0x1b30)
// ============================================================================

#include "game/menu/UIStyle.h"

// 0x004f8380 (PDB: 0x004f9eb0)
void UIStyleText::SetDefault()
{
    textAlign = kTextAlignLeft;
    lineLeading = 0;
    wrapWidth = 0.0f;
    color = 0x80808080u;
    scaleY = 1.0f;
    scaleX = 1.0f;
    animGroup = nullptr;
}
