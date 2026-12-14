// ============================================================================
// game/menu/UIText.cpp — Retail-verified decompilation of game/menu/UIText.obj
// Retail trl.exe range: 0x004f8a30..0x004f90cf (3 functions, 1,678 B)
// PDB module: game/menu/UIText.obj (tr7.pdb stream 279, delta -0x1b30)
// ============================================================================

#include "game/menu/UIText.h"

#include <cstdint>

#include "game/font.h"

namespace {

constexpr uintptr_t kAddr_MainFont          = 0x0107f5c0; // Font*
constexpr uintptr_t kAddr_GlobalFadePercent = 0x010e5340; // float (0..100)
constexpr uintptr_t kAddr_WidescreenScaleX  = 0x010fc860; // float
constexpr uintptr_t kAddr_WidescreenScaleY  = 0x010fc864; // float

constexpr float kVirtualWidth  = 512.0f;
constexpr float kVirtualHeight = 448.0f;
constexpr float kInvVirtualW   = 1.0f / 512.0f; // 0x00efd574
constexpr float kInvVirtualH   = 1.0f / 448.0f; // 0x00efd570
constexpr float kInvAlpha128   = 1.0f / 128.0f; // 0x00efd9f8

inline bool IsWhitespace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

// 0x005dc1b0 (UTF8_GetCharByteCount)
inline void Call_UTF8_GetCharByteCount(int* outCount, uint32_t leadByte)
{
    reinterpret_cast<void (*)(int*, uint32_t)>(0x005dc1b0)(outCount, leadByte);
}

// 0x005dc220 (UTF8_DecodeChar)
inline void Call_UTF8_DecodeChar(uint32_t* outCodePoint, const char* src, int byteCount)
{
    reinterpret_cast<void (*)(uint32_t*, const char*, int)>(0x005dc220)(outCodePoint, src, byteCount);
}

// 0x00431a40 (Font::MeasureChar)
inline void Call_Font_MeasureChar(Font* font, float* outWidth, float* outHeight, uint32_t codePoint)
{
    using Fn = void (__thiscall*)(Font*, float*, float*, uint32_t);
    reinterpret_cast<Fn>(0x00431a40)(font, outWidth, outHeight, codePoint);
}

// 0x00431ad0 (Font::GetLineHeight)
inline float Call_Font_GetLineHeight(Font* font)
{
    using Fn = float (__thiscall*)(Font*);
    return reinterpret_cast<Fn>(0x00431ad0)(font);
}

// 0x00431b50 (Font::GetTextWidth)
inline float Call_Font_GetTextWidth(Font* font, const char* text)
{
    using Fn = float (__thiscall*)(Font*, const char*);
    return reinterpret_cast<Fn>(0x00431b50)(font, text);
}

inline Font* GetRetailMainFont()
{
    return *reinterpret_cast<Font**>(kAddr_MainFont);
}

// 0x00432080 (Font::PrintFormatted with shadow flag)
inline void Call_Font_PrintFormatted(Font* font, const char* text, bool shadow)
{
    using Fn = void (__thiscall*)(Font*, const char*, bool);
    reinterpret_cast<Fn>(0x00432080)(font, text, shadow);
}

// 0x004f5fe0 (UIMouse::AddRegion)
inline void Call_UIMouse_AddRegion(float x0, float y0, float x1, float y1, int flags)
{
    reinterpret_cast<void (*)(float, float, float, float, int)>(0x004f5fe0)(x0, y0, x1, y1, flags);
}

} // anonymous namespace

// 0x004f8a30 (PDB: 0x004fa560)
void SecondsToHoursMinsSecs(int totalSeconds, int* outHours, int* outMins, int* outSecs)
{
    int hours = 0;
    int mins = 0;
    if (totalSeconds > 3600) {
        hours = totalSeconds / 3600;
        totalSeconds -= hours * 3600;
    }
    if (totalSeconds > 60) {
        mins = totalSeconds / 60;
        totalSeconds -= mins * 60;
    }
    *outHours = hours;
    *outMins = mins;
    *outSecs = totalSeconds;
}

namespace UIText {

// 0x004f8aa0 (PDB: 0x004fa5d0)
int GetEndOfLine(const char* text, const UIStyleText* style, bool applyWidescreen)
{
    float wrapWidth = style->wrapWidth;
    float savedScaleX = 1.0f;
    float savedScaleY = 1.0f;
    Font::GetScale(&savedScaleX, &savedScaleY);
    Font::SetScale(savedScaleX * style->scaleX, savedScaleY * style->scaleY);

    float wsScaleX = *reinterpret_cast<const float*>(kAddr_WidescreenScaleX);
    if (applyWidescreen) {
        wrapWidth *= wsScaleX;
    } else {
        wrapWidth /= wsScaleX;
    }

    int pos = 0;
    int lastBreak = -1;
    float pixelWidth = 0.0f;
    float normWidth = 0.0f;

    while (text[pos] != '\n' && text[pos] != '\0') {
        if (wrapWidth != 0.0f && normWidth > wrapWidth) {
            break;
        }

        if (IsWhitespace(text[pos])) {
            lastBreak = pos;
        }

        int charBytes = 1;
        uint32_t codePoint = 0;
        Call_UTF8_GetCharByteCount(&charBytes, static_cast<uint8_t>(text[pos]));
        Call_UTF8_DecodeChar(&codePoint, &text[pos], charBytes);

        float charW = 0.0f;
        Call_Font_MeasureChar(GetRetailMainFont(), &charW, nullptr, codePoint);
        pixelWidth += charW;
        normWidth = pixelWidth * kInvVirtualW;
        if (applyWidescreen) {
            normWidth *= wsScaleX;
        }

        if (wrapWidth == 0.0f || normWidth <= wrapWidth) {
            pos += charBytes;
        }
    }

    if (text[pos] == '\n') {
        if (pos == 0 || text[pos - 1] != '\n') {
            ++pos;
        }
    }

    Font::SetScale(savedScaleX, savedScaleY);

    if (wrapWidth > 0.0f && normWidth > wrapWidth && lastBreak > 0) {
        return lastBreak;
    }
    return pos;
}

// 0x004f8c70 (PDB: 0x004fa7a0)
float Draw(const char* text, const cdc::Vector3* pos, const UIStyleText* style, bool applyWidescreen)
{
    Font::SetRGBA(style->color);

    float fadePct = *reinterpret_cast<const float*>(kAddr_GlobalFadePercent);
    uint8_t styleAlpha = static_cast<uint8_t>((style->color >> 24) & 0xffu);
    float alpha = (1.0f - fadePct * 0.01f) * (static_cast<float>(styleAlpha) * kInvAlpha128);
    Font::SetAlpha(static_cast<uint8_t>(static_cast<int>(alpha * 128.0f)));

    float savedScaleX = 1.0f;
    float savedScaleY = 1.0f;
    Font::GetScale(&savedScaleX, &savedScaleY);
    Font::SetScale(savedScaleX * style->scaleX, savedScaleY * style->scaleY);
    Font::SetLineLeading(static_cast<float>(style->lineLeading));

    int textAlign = static_cast<int>(style->textAlign);
    float baseX = pos->x;
    float curY  = pos->y;
    float savedZ = FONT_SetZSortValue(pos->z);

    float lineH = Call_Font_GetLineHeight(GetRetailMainFont()) * kInvVirtualH;
    float wrapWidth = style->wrapWidth;

    float wsScaleX = *reinterpret_cast<const float*>(kAddr_WidescreenScaleX);
    float wsScaleY = *reinterpret_cast<const float*>(kAddr_WidescreenScaleY);
    if (wsScaleX != 0.0f) {
        if (applyWidescreen) {
            baseX = (baseX - 0.5f) * wsScaleX + 0.5f;
            curY  = (curY  - 0.5f) * wsScaleY + 0.5f;
            wrapWidth *= wsScaleX;
        } else {
            wrapWidth /= wsScaleX;
        }
        lineH *= wsScaleY;
    }

    bool wrappedPrevLine = false;
    int srcPos = 0;
    float pixelWidth = 0.0f;
    char lineBuf[256];

    while (text[srcPos] != '\0') {
        int lastBreak = -1;
        int dstPos = 0;
        float normWidth = 0.0f;

        if (wrappedPrevLine) {
            while (text[srcPos] == ' ') {
                ++srcPos;
            }
        }

        while (text[srcPos] != '\n' && text[srcPos] != '\0' && dstPos < 255) {
            if (wrapWidth != 0.0f && normWidth > wrapWidth) {
                break;
            }

            int charBytes = 1;
            uint32_t codePoint = 0;
            Call_UTF8_GetCharByteCount(&charBytes, static_cast<uint8_t>(text[srcPos]));
            Call_UTF8_DecodeChar(&codePoint, &text[srcPos], charBytes);

            for (int k = 0; k < charBytes; ++k) {
                lineBuf[dstPos + k] = text[srcPos + k];
            }

            float charW = 0.0f;
            Call_Font_MeasureChar(GetRetailMainFont(), &charW, nullptr, codePoint);
            pixelWidth += charW;
            normWidth = pixelWidth * kInvVirtualW;
            if (applyWidescreen) {
                normWidth *= wsScaleX;
            }

            if (IsWhitespace(lineBuf[dstPos])) {
                lastBreak = dstPos;
            }

            if (wrapWidth == 0.0f || normWidth <= wrapWidth) {
                dstPos += charBytes;
                srcPos += charBytes;
            }
        }

        lineBuf[dstPos] = '\0';

        if (wrapWidth > 0.0f && normWidth > wrapWidth && lastBreak > 0) {
            int rewind = dstPos - lastBreak;
            dstPos -= rewind;
            srcPos -= rewind;
            lineBuf[dstPos] = '\0';
            ++dstPos;
            wrappedPrevLine = true;
        }

        if (text[srcPos] == '\n') {
            ++srcPos;
        }

        while (dstPos > 0 && IsWhitespace(lineBuf[dstPos])) {
            --dstPos;
            lineBuf[dstPos] = '\0';
        }

        if (dstPos > 0) {
            float lineW = Call_Font_GetTextWidth(GetRetailMainFont(), lineBuf) * kInvVirtualW * wsScaleX;
            float drawX = baseX;
            if (textAlign == kTextAlignCenter) {
                drawX = baseX - lineW * 0.5f;
            } else if (textAlign == kTextAlignRight) {
                drawX = baseX - lineW;
            }

            Call_UIMouse_AddRegion(drawX, curY, drawX + lineW, curY + lineH, 0);
            Font::SetCursor(drawX * kVirtualWidth, curY * kVirtualHeight);
            if (alpha > 0.0f) {
                Call_Font_PrintFormatted(GetRetailMainFont(), lineBuf, false);
            }
        }

        curY += lineH;
        pixelWidth = 0.0f;
    }

    Font::SetRGBA(0x80808080u);
    Font::SetLineLeading(0.0f);
    Font::SetScale(savedScaleX, savedScaleY);
    (void)FONT_SetZSortValue(savedZ);
    return curY;
}

} // namespace UIText
