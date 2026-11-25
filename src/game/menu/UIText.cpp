#include "game/menu/UIText.h"

#include <cstring>

#include "game/font.h"

// PDB: 0x004fa560
void SecondsToHoursMinsSecs(int totalSeconds, int* outHours, int* outMins, int* outSecs)
{
    if (totalSeconds < 0) {
        totalSeconds = 0;
    }
    int hours = totalSeconds / 3600;
    int rem = totalSeconds % 3600;
    int mins = rem / 60;
    int secs = rem % 60;
    if (outHours) {
        *outHours = hours;
    }
    if (outMins) {
        *outMins = mins;
    }
    if (outSecs) {
        *outSecs = secs;
    }
}

namespace UIText {

// PDB: 0x004fa5d0
int GetEndOfLine(const char* text, const UIStyleText* style, float maxWidth)
{
    if (!text || text[0] == '\0') {
        return 0;
    }
    float scaleX = style ? style->scaleX : 1.0f;
    float charW = 8.0f * scaleX;
    if (charW <= 0.0f) {
        charW = 8.0f;
    }

    int lastSpace = -1;
    float curW = 0.0f;
    int i = 0;
    while (text[i] != '\0') {
        if (text[i] == '\n') {
            return i;
        }
        if (text[i] == ' ') {
            lastSpace = i;
        }
        curW += charW;
        if (maxWidth > 0.0f && curW > maxWidth) {
            return (lastSpace > 0) ? lastSpace : i;
        }
        ++i;
    }
    return i;
}

// PDB: 0x004fa7a0
void Draw(const char* text, float x, float y, const UIStyleText* style)
{
    if (!text || !g_mainFont) {
        return;
    }
    if (style) {
        Font::SetRGBA(style->color);
        Font::SetScale(style->scaleX, style->scaleY);
        if (style->lineLeading > 0) {
            Font::SetLineLeading(static_cast<float>(style->lineLeading));
        }
    }
    Font::SetCursor(x, y);
    g_mainFont->PrintFormatted(text);
}

} // namespace UIText
