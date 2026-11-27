#ifndef GAME_MENU_UIITEMTEXTLOG_H
#define GAME_MENU_UIITEMTEXTLOG_H

#include "game/menu/UIItem.h"
#include "game/menu/UIScrollbar.h"
#include "game/menu/UIStyle.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIMenu;

// PDB TI: 0x9a09 / size: 0x10 (16 bytes)
struct UITextLine {
    char*        text;     // +0x00
    UIStyleText* style;    // +0x04
    int32_t      textLen;  // +0x08
    UITextLine*  nextLine; // +0x0c

    int  LineCount() const;             // Retail: 0x004f2340 | PDB: 0x004f3b50
    void AppendLine(UITextLine* line);  // Retail: 0x004f2360 | PDB: 0x004f3b70
};

static_assert(sizeof(UITextLine) == 0x10, "UITextLine size mismatch");
static_assert(offsetof(UITextLine, text)     == 0x00, "UITextLine::text offset mismatch");
static_assert(offsetof(UITextLine, style)    == 0x04, "UITextLine::style offset mismatch");
static_assert(offsetof(UITextLine, textLen)  == 0x08, "UITextLine::textLen offset mismatch");
static_assert(offsetof(UITextLine, nextLine) == 0x0c, "UITextLine::nextLine offset mismatch");

struct UITextLogStaticEntry {
    int16_t      localStrId; // +0x00
    int16_t      pad;        // +0x02
    UIStyleText* style;      // +0x04
};

static_assert(sizeof(UITextLogStaticEntry) == 0x08, "UITextLogStaticEntry size mismatch");

// PDB TI: 0x9a00 / size: 0x3c (60 bytes) + trailing UITextLogStaticEntry[staticLineCount]
struct UIItemTextLog : public UIItem {
    int16_t      fillFnID;        // +0x08
    uint16_t     maxVisibleLines; // +0x0a
    uint16_t     textLogFlags;    // +0x0c (bit 14 = 0x4000 disable engage page, bit 15 = 0x8000 disable wide)
    int16_t      anchorZ;         // +0x0e
    float        anchorX;         // +0x10
    float        anchorY;         // +0x14
    float        scrollSpeed;     // +0x18
    float        scrollTimer;     // +0x1c
    float        scrollDelay;     // +0x20
    UIStyleText* defaultStyle;    // +0x24
    UIScrollbar* scrollbar;       // +0x28
    UITextLine*  prevLines;       // +0x2c
    UITextLine*  visibleLines;    // +0x30
    UITextLine*  nextLines;       // +0x34
    int32_t      staticLineCount; // +0x38

    const UITextLogStaticEntry* StaticEntries() const
    {
        return reinterpret_cast<const UITextLogStaticEntry*>(
            reinterpret_cast<const uint8_t*>(this) + 0x3c);
    }

    void SetVirtualTable();                                 // Retail: 0x004f2390 | PDB: 0x004f3ba0
    void RemoveVisibleLines(bool unused);                   // Retail: 0x004f23a0 | PDB: 0x004f3bb0
    void AdvanceVisibleLines(bool singleLine);              // Retail: 0x004f23d0 | PDB: 0x004f3be0
    void RemoveFirstVisibleLine();                          // Retail: 0x004f2460 | PDB: 0x004f3c70
    void ReverseVisibleLines(bool singleLine);              // Retail: 0x004f2490 | PDB: 0x004f3ca0
    void RemoveLastVisibleLine();                           // Retail: 0x004f2530 | PDB: 0x004f3d40
    void DrawTextA(UIDrawInfo* drawInfo);                   // Retail: 0x004f2580 | PDB: 0x004f3d90
    int  ProcessText(UIMenu* menu, int ctrl);               // Retail: 0x004f28b0 | PDB: 0x004f40c0
    void AppendText(char* text, UIStyleText* style);        // Retail: 0x004f2ac0 | PDB: 0x004f42d0
};

static_assert(sizeof(UIItemTextLog) == 0x3c, "UIItemTextLog size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemTextLog, fillFnID)        == 0x08, "UIItemTextLog::fillFnID offset mismatch");
static_assert(offsetof(UIItemTextLog, maxVisibleLines) == 0x0a, "UIItemTextLog::maxVisibleLines offset mismatch");
static_assert(offsetof(UIItemTextLog, textLogFlags)    == 0x0c, "UIItemTextLog::textLogFlags offset mismatch");
static_assert(offsetof(UIItemTextLog, anchorZ)         == 0x0e, "UIItemTextLog::anchorZ offset mismatch");
static_assert(offsetof(UIItemTextLog, anchorX)         == 0x10, "UIItemTextLog::anchorX offset mismatch");
static_assert(offsetof(UIItemTextLog, anchorY)         == 0x14, "UIItemTextLog::anchorY offset mismatch");
static_assert(offsetof(UIItemTextLog, scrollSpeed)     == 0x18, "UIItemTextLog::scrollSpeed offset mismatch");
static_assert(offsetof(UIItemTextLog, scrollTimer)     == 0x1c, "UIItemTextLog::scrollTimer offset mismatch");
static_assert(offsetof(UIItemTextLog, scrollDelay)     == 0x20, "UIItemTextLog::scrollDelay offset mismatch");
static_assert(offsetof(UIItemTextLog, defaultStyle)    == 0x24, "UIItemTextLog::defaultStyle offset mismatch");
static_assert(offsetof(UIItemTextLog, scrollbar)       == 0x28, "UIItemTextLog::scrollbar offset mismatch");
static_assert(offsetof(UIItemTextLog, prevLines)       == 0x2c, "UIItemTextLog::prevLines offset mismatch");
static_assert(offsetof(UIItemTextLog, visibleLines)    == 0x30, "UIItemTextLog::visibleLines offset mismatch");
static_assert(offsetof(UIItemTextLog, nextLines)       == 0x34, "UIItemTextLog::nextLines offset mismatch");
static_assert(offsetof(UIItemTextLog, staticLineCount) == 0x38, "UIItemTextLog::staticLineCount offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

void UIItemTextLog_Destroy(UIItem* item);                                 // Retail: 0x004f2a80 | PDB: 0x004f4290
void UIItemTextLog_Draw(UIItem* item, UIDrawInfo* drawInfo);              // Retail: 0x004f2a90 | PDB: 0x004f42a0
int  UIItemTextLog_Process(UIItem* item, UIMenu* menu, int ctrl);         // Retail: 0x004f2aa0 | PDB: 0x004f42b0
bool UIItemTextLog_Init(UIItem* item);                                    // Retail: 0x004f2b90 | PDB: 0x004f43a0

#endif // GAME_MENU_UIITEMTEXTLOG_H
