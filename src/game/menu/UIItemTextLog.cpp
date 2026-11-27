// ============================================================================
// game/menu/UIItemTextLog.cpp — Retail-verified decompilation of
// game/menu/UIItemTextLog.obj
// Retail trl.exe range: 0x004f2340..0x004f2bef (15 live functions:
//   2 UITextLine + 13 UIItemTextLog)
// PDB module: game/menu/UIItemTextLog.obj (tr7.pdb delta -0x1810)
// ============================================================================

#include "game/menu/UIItemTextLog.h"

namespace {

constexpr uintptr_t kAddr_TextLogFillTable = 0x00f16c64; // bool (*[])(UIItemTextLog*)
constexpr uintptr_t kAddr_TextLogFnTable   = 0x00f16c6c;
constexpr uintptr_t kAddr_GlobalFont       = 0x0107f5c0; // Font*
constexpr uintptr_t kAddr_FrameDeltaUsec   = 0x010e53c0; // uint32_t

inline float Call_Font_GetLineHeight(void* font)
{
    using Fn = float (__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x00431ad0)(font);
}

inline char* Call_LOCALSTR_Get(int id)
{
    return reinterpret_cast<char* (*)(int)>(0x004e4050)(id);
}

inline uint32_t Call_UIDrawInfo_GetDrawColor(UIDrawInfo* info, uint32_t baseColor,
                                             float alpha, bool applyColorAnim)
{
    using Fn = uint32_t (__thiscall*)(UIDrawInfo*, uint32_t, float, bool);
    return reinterpret_cast<Fn>(0x004eb540)(info, baseColor, alpha, applyColorAnim);
}

inline void Call_UIDrawInfo_GetTransXYZ(UIDrawInfo* info, float* x, float* y, float* z)
{
    using Fn = void (__thiscall*)(UIDrawInfo*, float*, float*, float*);
    reinterpret_cast<Fn>(0x004eb8b0)(info, x, y, z);
}

inline void Call_UIItem_GetAnchor(UIItem* item, float* ioX, float* ioY, UIDrawInfo* drawInfo)
{
    using Fn = void (__thiscall*)(UIItem*, float*, float*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004ebb60)(item, ioX, ioY, drawInfo);
}

inline void* Call_UIMemoryManager_Alloc(int size, int alignMode)
{
    return reinterpret_cast<void* (*)(int, int)>(0x004f3520)(size, alignMode);
}

inline void Call_UIMenu_PlayAcceptSound(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3f70)(menu);
}

inline void Call_UIMenu_PlayMoveSound(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3f90)(menu);
}

inline void Call_UIMouse_UpdateRegionTypeScrollbarTextLog(UIItemTextLog* textLog)
{
    reinterpret_cast<void (*)(UIItemTextLog*)>(0x004f6360)(textLog);
}

inline float Call_UIScreen_GetBaseZ()
{
    return reinterpret_cast<float (*)()>(0x004f7030)();
}

inline void Call_UIScrollbar_Draw(UIScrollbar* scrollbar, UIDrawInfo* drawInfo,
                                  int firstVis, int lastVis, int total)
{
    using Fn = void (__thiscall*)(UIScrollbar*, UIDrawInfo*, int, int, int);
    reinterpret_cast<Fn>(0x004f8040)(scrollbar, drawInfo, firstVis, lastVis, total);
}

inline uint32_t Call_UIText_GetEndOfLine(const char* text, const UIStyleText* style, bool scaleWide)
{
    return reinterpret_cast<uint32_t (*)(const char*, const UIStyleText*, uint32_t)>(0x004f8aa0)(
        text, style, scaleWide ? 1u : 0u);
}

inline float Call_UIText_Draw(const char* text, const float* pos4, const UIStyleText* style, bool scaleWide)
{
    return reinterpret_cast<float (*)(const char*, const float*, const UIStyleText*, uint32_t)>(0x004f8c70)(
        text, pos4, style, scaleWide ? 1u : 0u);
}

} // namespace

// Retail: 0x004f2340 | PDB: 0x004f3b50
int UITextLine::LineCount() const
{
    int count = 1;
    for (const UITextLine* cur = nextLine; cur != nullptr; cur = cur->nextLine) {
        ++count;
    }
    return count;
}

// Retail: 0x004f2360 | PDB: 0x004f3b70
void UITextLine::AppendLine(UITextLine* line)
{
    UITextLine* cur = this;
    while (cur->nextLine != nullptr) {
        cur = cur->nextLine;
    }
    cur->nextLine = line;
}

// Retail: 0x004f2390 | PDB: 0x004f3ba0
void UIItemTextLog::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_TextLogFnTable);
}

// Retail: 0x004f23a0 | PDB: 0x004f3bb0
void UIItemTextLog::RemoveVisibleLines(bool /*unused*/)
{
    if (visibleLines != nullptr) {
        if (prevLines != nullptr) {
            prevLines->AppendLine(visibleLines);
        } else {
            prevLines = visibleLines;
        }
        visibleLines = nullptr;
    }
}

// Retail: 0x004f23d0 | PDB: 0x004f3be0
void UIItemTextLog::AdvanceVisibleLines(bool singleLine)
{
    uint32_t visCount = (visibleLines != nullptr) ? static_cast<uint32_t>(visibleLines->LineCount()) : 0u;

    while (nextLines != nullptr && visCount < maxVisibleLines) {
        UITextLine* node = nextLines;
        nextLines = node->nextLine;
        node->nextLine = nullptr;

        if (visibleLines != nullptr) {
            visibleLines->AppendLine(node);
        } else {
            visibleLines = node;
        }

        ++visCount;
        if (singleLine) {
            break;
        }
    }
}

// Retail: 0x004f2460 | PDB: 0x004f3c70
void UIItemTextLog::RemoveFirstVisibleLine()
{
    if (visibleLines != nullptr && visibleLines->nextLine != nullptr) {
        UITextLine* first = visibleLines;
        visibleLines = first->nextLine;
        first->nextLine = nullptr;

        if (prevLines != nullptr) {
            prevLines->AppendLine(first);
        } else {
            prevLines = first;
        }
    }
}

// Retail: 0x004f2490 | PDB: 0x004f3ca0
void UIItemTextLog::ReverseVisibleLines(bool singleLine)
{
    uint32_t visCount = (visibleLines != nullptr) ? static_cast<uint32_t>(visibleLines->LineCount()) : 0u;

    while (prevLines != nullptr && visCount < maxVisibleLines) {
        UITextLine* head = prevLines;
        UITextLine* next = head->nextLine;
        if (next != nullptr) {
            UITextLine* prev = head;
            UITextLine* tail = next;
            while (tail->nextLine != nullptr) {
                prev = tail;
                tail = tail->nextLine;
            }
            prev->nextLine = nullptr;
            tail->nextLine = visibleLines;
            visibleLines = tail;
        } else {
            if (visibleLines != nullptr) {
                head->nextLine = visibleLines;
                prevLines = nullptr;
                visibleLines = head;
            }
        }

        ++visCount;
        if (singleLine) {
            break;
        }
    }
}

// Retail: 0x004f2530 | PDB: 0x004f3d40
void UIItemTextLog::RemoveLastVisibleLine()
{
    UITextLine* head = visibleLines;
    if (head == nullptr) {
        return;
    }

    UITextLine* cur = head->nextLine;
    if (cur == nullptr) {
        visibleLines = nullptr;
        head->nextLine = nextLines;
        nextLines = head;
        return;
    }

    UITextLine* prev = head;
    while (cur->nextLine != nullptr) {
        prev = cur;
        cur = cur->nextLine;
    }

    prev->nextLine = nullptr;
    cur->nextLine = nextLines;
    nextLines = cur;
}

// Retail: 0x004f2580 | PDB: 0x004f3d90
void UIItemTextLog::DrawTextA(UIDrawInfo* drawInfo)
{
    float ax = anchorX;
    float ay = anchorY;
    float az = static_cast<float>(anchorZ);
    Call_UIItem_GetAnchor(this, &ax, &ay, drawInfo);

    if ((itemFlags & 0x0100u) == 0) {
        Call_UIDrawInfo_GetTransXYZ(drawInfo, &ax, &ay, &az);
    }

    int visCount  = (visibleLines != nullptr) ? visibleLines->LineCount() : 0;
    int prevCount = (prevLines    != nullptr) ? prevLines->LineCount()    : 0;
    int nextCount = (nextLines    != nullptr) ? nextLines->LineCount()    : 0;
    int totalCount = prevCount + visCount + nextCount;

    if (totalCount != 0 && scrollbar != nullptr) {
        float* infoAnchor = reinterpret_cast<float*>(drawInfo);
        float savedX = infoAnchor[0];
        float savedY = infoAnchor[1];
        infoAnchor[0] = ax;
        infoAnchor[1] = ay;
        Call_UIScrollbar_Draw(scrollbar, drawInfo, prevCount, prevCount + visCount, totalCount);
        infoAnchor[0] = savedX;
        infoAnchor[1] = savedY;
    }

    Call_UIMouse_UpdateRegionTypeScrollbarTextLog(this);

    bool useFade = false;
    float fadeAlpha = 1.0f;
    bool scaleWide = ((textLogFlags >> 15) & 1u) == 0;

    UITextLine* line = visibleLines;
    if (scrollSpeed > 0.0f) {
        float frac = scrollTimer * scrollSpeed;
        if (frac > 0.0f && frac <= 1.0f) {
            float lineScale = (line != nullptr) ? line->style->scaleY : defaultStyle->scaleY;
            void* font = *reinterpret_cast<void**>(kAddr_GlobalFont);
            float lineH = Call_Font_GetLineHeight(font) * lineScale * (1.0f / 448.0f);
            ay -= lineH * frac;
            fadeAlpha = 1.0f - frac;
            useFade = true;
        }
    }

    bool applyColorAnim = ((itemFlags & 0x0200u) != 0x0200u);
    float* maxAnchorYPtr = reinterpret_cast<float*>(drawInfo) + 2;

    while (line != nullptr) {
        float z = az + Call_UIScreen_GetBaseZ();
        float pos[4] = { ax, ay, z, 0.0f };

        char* textPtr = line->text;
        int32_t len = line->textLen;
        char savedCh = textPtr[len];
        textPtr[len] = '\0';

        UIStyleText localStyle = *line->style;
        float lineAlpha = useFade ? fadeAlpha : 1.0f;
        localStyle.color = Call_UIDrawInfo_GetDrawColor(
            drawInfo, line->style->color, lineAlpha, applyColorAnim);
        useFade = false;

        float endY = Call_UIText_Draw(textPtr, pos, &localStyle, scaleWide);
        textPtr[len] = savedCh;

        ay = endY;
        if (endY > *maxAnchorYPtr) {
            *maxAnchorYPtr = endY;
        }

        line = line->nextLine;
        if (nextLines != nullptr && scrollSpeed > 0.0f &&
            line != nullptr && line->nextLine == nullptr) {
            fadeAlpha = 1.0f - fadeAlpha;
            useFade = true;
        }
    }
}

// Retail: 0x004f28b0 | PDB: 0x004f40c0
int UIItemTextLog::ProcessText(UIMenu* menu, int ctrl)
{
    if ((textLogFlags & 0x4000u) == 0 && ctrl == 5) {
        if (menu != nullptr) {
            Call_UIMenu_PlayAcceptSound(menu);
        }
        if (nextLines != nullptr) {
            RemoveVisibleLines(false);
        }
        AdvanceVisibleLines(false);
        return 5;
    }

    if (ctrl == 2) {
        if (menu != nullptr) {
            Call_UIMenu_PlayMoveSound(menu);
        }
        if (nextLines != nullptr) {
            RemoveFirstVisibleLine();
            AdvanceVisibleLines(true);
        }
        return 2;
    }

    if (ctrl == 1) {
        if (menu != nullptr) {
            Call_UIMenu_PlayMoveSound(menu);
        }
        if (prevLines != nullptr) {
            if (visibleLines->LineCount() == static_cast<int>(maxVisibleLines)) {
                RemoveLastVisibleLine();
            }
            ReverseVisibleLines(true);
        }
        return 1;
    }

    if (scrollSpeed > 0.0f) {
        uint32_t deltaUsec = *reinterpret_cast<uint32_t*>(kAddr_FrameDeltaUsec);
        scrollTimer += static_cast<float>(deltaUsec) * 1.0e-6f;
        if (scrollTimer * scrollSpeed >= 1.0f) {
            RemoveFirstVisibleLine();
            AdvanceVisibleLines(true);
            scrollTimer = 0.0f;

            if (visibleLines != nullptr && visibleLines->LineCount() <= 1) {
                while (prevLines != nullptr) {
                    if (prevLines->LineCount() <= 0) {
                        break;
                    }
                    if (visibleLines->LineCount() == static_cast<int>(maxVisibleLines)) {
                        RemoveLastVisibleLine();
                    }
                    ReverseVisibleLines(true);
                }
                scrollTimer = -scrollDelay;
            }
        }
    }

    return 0;
}

// Retail: 0x004f2a80 | PDB: 0x004f4290
void UIItemTextLog_Destroy(UIItem* item)
{
    UIItemTextLog* log = static_cast<UIItemTextLog*>(item);
    log->prevLines    = nullptr;
    log->visibleLines = nullptr;
    log->nextLines    = nullptr;
}

// Retail: 0x004f2a90 | PDB: 0x004f42a0
void UIItemTextLog_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    static_cast<UIItemTextLog*>(item)->DrawTextA(drawInfo);
}

// Retail: 0x004f2aa0 | PDB: 0x004f42b0
int UIItemTextLog_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    return static_cast<UIItemTextLog*>(item)->ProcessText(menu, ctrl);
}

// Retail: 0x004f2ac0 | PDB: 0x004f42d0
void UIItemTextLog::AppendText(char* text, UIStyleText* style)
{
    bool scaleWide = ((textLogFlags >> 15) & 1u) == 0;
    if (style == nullptr) {
        style = defaultStyle;
    }

    bool afterFirst = false;
    char* cur = text;
    while (*cur != '\0') {
        if (afterFirst) {
            while (*cur == ' ') {
                ++cur;
            }
        }

        uint32_t len = Call_UIText_GetEndOfLine(cur, style, scaleWide);
        if (len > 0) {
            UITextLine* node = reinterpret_cast<UITextLine*>(Call_UIMemoryManager_Alloc(0x10, 2));
            if (node != nullptr) {
                node->text     = cur;
                node->style    = style;
                node->textLen  = static_cast<int32_t>(len);
                node->nextLine = nullptr;

                if (nextLines != nullptr) {
                    nextLines->AppendLine(node);
                } else {
                    nextLines = node;
                }
            }
        }

        cur += len;
        afterFirst = true;
    }

    AdvanceVisibleLines(false);
}

// Retail: 0x004f2b90 | PDB: 0x004f43a0
bool UIItemTextLog_Init(UIItem* item)
{
    UIItemTextLog* log = static_cast<UIItemTextLog*>(item);
    int32_t count = log->staticLineCount;

    if (count != 0) {
        if (count > 0) {
            const UITextLogStaticEntry* entries = log->StaticEntries();
            for (int32_t i = 0; i < count; ++i) {
                char* str = Call_LOCALSTR_Get(entries[i].localStrId);
                log->AppendText(str, entries[i].style);
            }
        }
    } else {
        using FillFn = bool (*)(UIItemTextLog*);
        FillFn* fillTable = reinterpret_cast<FillFn*>(kAddr_TextLogFillTable);
        fillTable[log->fillFnID](log);
    }

    if (log->scrollSpeed > 0.0f) {
        log->scrollTimer = -log->scrollDelay;
    }
    return true;
}
