#include "game/menu/UIItemTextLog.h"

#include "game/menu/UIText.h"
#include "game/menu/menuutil.h"

static void TextLogDrawThunk(UIItem* item, float ox, float oy)
{
    static_cast<UIItemTextLog*>(item)->DrawTextA(ox, oy);
}

static void TextLogProcThunk(UIItem* item, int ctrl)
{
    static_cast<UIItemTextLog*>(item)->ProcessText(ctrl);
}

static UIItemFnTable s_textLogFnTable = {
    nullptr, nullptr, nullptr, nullptr,
    TextLogDrawThunk, TextLogProcThunk,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr
};

// PDB: 0x004f3ba0
void UIItemTextLog::SetVirtualTable()
{
    fnTable = &s_textLogFnTable;
}

// PDB: 0x004f3bb0
void UIItemTextLog::RemoveVisibleLines()
{
    firstVisibleLine = 0;
    visibleLineCount = 0;
}

// PDB: 0x004f3be0
void UIItemTextLog::AdvanceVisibleLines(int count)
{
    if (count <= 0 || lineCount <= maxVisibleLines) {
        return;
    }
    firstVisibleLine += count;
    int maxStart = lineCount - maxVisibleLines;
    if (firstVisibleLine > maxStart) {
        firstVisibleLine = maxStart;
    }
}

// PDB: 0x004f3c70
void UIItemTextLog::RemoveFirstVisibleLine()
{
    if (visibleLineCount > 0) {
        ++firstVisibleLine;
        --visibleLineCount;
    }
}

// PDB: 0x004f3ca0
void UIItemTextLog::ReverseVisibleLines(int count)
{
    if (count <= 0) {
        return;
    }
    firstVisibleLine -= count;
    if (firstVisibleLine < 0) {
        firstVisibleLine = 0;
    }
}

// PDB: 0x004f3d40
void UIItemTextLog::RemoveLastVisibleLine()
{
    if (visibleLineCount > 0) {
        --visibleLineCount;
    }
}

// PDB: 0x004f3d90
void UIItemTextLog::DrawTextA(float offX, float offY)
{
    if (!lines || lineCount <= 0) {
        return;
    }
    float lineStep = style ? (16.0f + static_cast<float>(style->lineLeading)) : 18.0f;
    float y = anchorY + offY;
    int count = (maxVisibleLines > 0) ? maxVisibleLines : lineCount;
    for (int i = 0; i < count && (firstVisibleLine + i) < lineCount; ++i) {
        const char* line = lines[firstVisibleLine + i];
        if (line) {
            UIText::Draw(line, anchorX + offX, y, style);
        }
        y += lineStep;
    }

    if (scrollbar && lineCount > count && count > 0) {
        float scrollFrac = static_cast<float>(firstVisibleLine) / static_cast<float>(lineCount - count);
        float thumbFrac = static_cast<float>(count) / static_cast<float>(lineCount);
        scrollbar->Draw(scrollFrac, thumbFrac);
    }
}

// PDB: 0x004f40c0
void UIItemTextLog::ProcessText(int ctrl)
{
    if (ctrl == menu_ctrl_down) {
        AdvanceVisibleLines(1);
    } else if (ctrl == menu_ctrl_up) {
        ReverseVisibleLines(1);
    }
}

// PDB: 0x004f42d0
void UIItemTextLog::AppendText(const char* text)
{
    if (!text || !lines || lineCount >= maxLines) {
        return;
    }
    lines[lineCount++] = text;
    if (visibleLineCount < maxVisibleLines) {
        ++visibleLineCount;
    }
}
