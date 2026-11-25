#include "game/subtitle.h"

#include <cstring>

#include "game/font.h"

extern uint8_t g_gameMode;          // 0x010e5393
extern int g_subtitlesEnabled;      // 0x010e57a8
extern float g_frameDelta;          // 0x010e53d8

Subtitle gSubtitleHandler;          // 0x010f8fb8

Subtitle::Subtitle()
{
    Clear();
    m_timer = 0.0f;
}

// 0x0046ae90 (PDB: 0x0046c840 / Subtitle::Clear)
void Subtitle::Clear()
{
    for (int i = 0; i < 2; ++i) {
        m_lines[i][0] = '\0';
        m_lineWidth[i] = 0;
    }
}

// 0x0046aed0 (PDB: 0x0046c880 / Subtitle::AdvanceLines)
void Subtitle::AdvanceLines()
{
    std::strcpy(m_lines[0], m_lines[1]);
    m_lineWidth[0] = m_lineWidth[1];
    m_lines[1][0] = '\0';
}

// 0x0046af00 (PDB: 0x0046c8b0 / Subtitle::Add)
void Subtitle::Add(const char* text, int duration)
{
    if (!text) {
        return;
    }
    if (g_gameMode == 6 || g_gameMode == 10) {
        return;
    }

    if (m_lines[1][0] != '\0') {
        AdvanceLines();
        m_timer = 0.0f;
    }

    size_t len = std::strlen(text);
    constexpr size_t kMaxLineChars = 255u;
    constexpr size_t kWrapChars = 72u;

    if (len <= kWrapChars) {
        size_t copyLen = (len < kMaxLineChars) ? len : kMaxLineChars;
        std::memcpy(m_lines[1], text, copyLen);
        m_lines[1][copyLen] = '\0';
        m_lineWidth[1] = static_cast<int>(copyLen);
    } else {
        size_t split = kWrapChars;
        while (split > 0 && text[split] != ' ') {
            --split;
        }
        if (split == 0) {
            split = kWrapChars;
        }
        std::memcpy(m_lines[1], text, split);
        m_lines[1][split] = '\0';
        m_lineWidth[1] = static_cast<int>(split);

        AdvanceLines();
        m_timer = 0.0f;

        const char* rest = text + split;
        while (*rest == ' ') {
            ++rest;
        }
        size_t restLen = std::strlen(rest);
        if (restLen > kMaxLineChars) {
            restLen = kMaxLineChars;
        }
        std::memcpy(m_lines[1], rest, restLen);
        m_lines[1][restLen] = '\0';
        m_lineWidth[1] = static_cast<int>(restLen);
    }

    float durF = static_cast<float>(duration);
    if (durF > m_timer) {
        m_timer = durF;
    }
}

// 0x0046b010 (PDB: 0x0046c9c0 / Subtitle::Draw)
void Subtitle::Draw()
{
    if (g_subtitlesEnabled == 2) {
        return;
    }
    if (m_timer <= 0.0f) {
        Clear();
        return;
    }

    float y = 410.0f;
    if (m_lines[0][0] != '\0') {
        FONT_PrintCentered(g_mainFont, m_lines[0], y, true);
        y += 22.0f;
    }
    if (m_lines[1][0] != '\0') {
        FONT_PrintCentered(g_mainFont, m_lines[1], y, true);
    }

    m_timer -= g_frameDelta * 30.0f;
    if (m_timer <= 0.0f) {
        m_timer = 0.0f;
        Clear();
    }
}

void Subtitle_Add(const char* text, int duration)
{
    gSubtitleHandler.Add(text, duration);
}
