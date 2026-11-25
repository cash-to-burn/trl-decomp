#ifndef GAME_MENU_UIITEMTEXTLOG_H
#define GAME_MENU_UIITEMTEXTLOG_H

#include "game/menu/UIItem.h"
#include "game/menu/UIScrollbar.h"
#include "game/menu/UIStyle.h"

// PDB TI: 0x9a00 / size: 0x3c (60 bytes)
struct UIItemTextLog : public UIItem {
    float anchorX;           // 0x08
    float anchorY;           // 0x0c
    float width;             // 0x10
    float height;            // 0x14
    UIStyleText* style;      // 0x18
    UIScrollbar* scrollbar;  // 0x1c
    const char** lines;      // 0x20
    int lineCount;           // 0x24
    int maxLines;            // 0x28
    int firstVisibleLine;    // 0x2c
    int visibleLineCount;    // 0x30
    int maxVisibleLines;     // 0x34
    int fillFnID;            // 0x38

    void SetVirtualTable();                  // PDB: 0x004f3ba0
    void RemoveVisibleLines();               // PDB: 0x004f3bb0
    void AdvanceVisibleLines(int count);     // PDB: 0x004f3be0
    void RemoveFirstVisibleLine();           // PDB: 0x004f3c70
    void ReverseVisibleLines(int count);     // PDB: 0x004f3ca0
    void RemoveLastVisibleLine();            // PDB: 0x004f3d40
    void DrawTextA(float offX, float offY);  // PDB: 0x004f3d90
    void ProcessText(int ctrl);              // PDB: 0x004f40c0
    void AppendText(const char* text);       // PDB: 0x004f42d0
};
static_assert(sizeof(UIItemTextLog) == 0x3c, "UIItemTextLog size mismatch");

#endif // GAME_MENU_UIITEMTEXTLOG_H
