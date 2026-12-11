#include "game/font.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "game/HUDMeter.h"

Font* g_mainFont = nullptr;

namespace {

static Font s_fontPool[8];
static Font::FontInfo s_fontInfoPool[8];
static int s_fontCount = 0;

static char s_mainFontName[64] = "main";
#ifdef TRL_USE_RETAIL_GLOBALS
#define s_cursorX (*reinterpret_cast<float*>(0x0107f5ccu))
#define s_cursorY (*reinterpret_cast<float*>(0x0107f5d0u))
#define s_cursorOffsetX (*reinterpret_cast<float*>(0x0107f5d4u))
#define s_cursorOffsetY (*reinterpret_cast<float*>(0x0107f5d8u))
#define s_scaleX (*reinterpret_cast<float*>(0x01077194u))
#define s_scaleY (*reinterpret_cast<float*>(0x0107f1a0u))
#define s_lineLeading (*reinterpret_cast<float*>(0x0107f5c8u))
#define s_forceWidth (*reinterpret_cast<float*>(0x0107f1b0u))
#define s_zSortValue (*reinterpret_cast<float*>(0x00f145b0u))
#define s_rgba (*reinterpret_cast<uint32_t*>(0x0107f1b4u))
#else
static float s_cursorX = 0.0f;          // 0x0107f5cc
static float s_cursorY = 0.0f;          // 0x0107f5d0
static float s_cursorOffsetX = 0.0f;    // 0x0107f5d4
static float s_cursorOffsetY = 0.0f;    // 0x0107f5d8
static float s_scaleX = 1.0f;           // 0x01077194
static float s_scaleY = 1.0f;           // 0x0107f1a0
static float s_lineLeading = 16.0f;     // 0x0107f5c8
static float s_forceWidth = 0.0f;       // 0x0107f1b0
static float s_zSortValue = 0.05f;      // 0x00f145b0
static uint32_t s_rgba = 0xFFFFFFFFu;   // 0x0107f1b4
#endif

static float s_backdropMinX = 0.0f;
static float s_backdropMinY = 0.0f;
static float s_backdropMaxX = 0.0f;
static float s_backdropMaxY = 0.0f;
static bool s_backdropActive = false;

static void DrawRect(float x, float y, float w, float h, uint32_t color)
{
    HUDMeter meter;
    meter.DrawRectARGB(x / 640.0f, y / 480.0f, w / 640.0f, h / 480.0f, color, nullptr, s_zSortValue);
}

} // anonymous namespace

// ============================================================================
// Font::FontInfo
// ============================================================================

// 0x004317e0 (PDB: 0x00432a70)
Font::FontInfo::FontInfo()
{
    std::memset(m_data, 0, sizeof(m_data));
}

// 0x00431400 (PDB: 0x00432690)
void Font::FontInfo::LoadTexture(const char* name)
{
    (void)name;
}

// 0x004318e0 (PDB: 0x00432b70)
const cdc::cdcFontCharData* Font::FontInfo::GetCharInfo(unsigned int ch) const
{
    (void)ch;
    return nullptr;
}

// ============================================================================
// Font static configuration
// ============================================================================

// 0x00431990 (PDB: 0x00432c20)
void Font::Init()
{
    s_fontCount = 0;
    s_cursorX = 0.0f;
    s_cursorY = 0.0f;
    s_cursorOffsetX = 0.0f;
    s_cursorOffsetY = 0.0f;
    s_scaleX = 1.0f;
    s_scaleY = 1.0f;
    s_lineLeading = 16.0f;
    s_forceWidth = 0.0f;
    s_rgba = 0xFFFFFFFFu;
    g_mainFont = Load(s_mainFontName);
}

// 0x00431560 (PDB: 0x004327f0)
Font* Font::Alloc()
{
    if (s_fontCount >= 8) {
        return nullptr;
    }
    Font* f = &s_fontPool[s_fontCount];
    f->m_info = &s_fontInfoPool[s_fontCount];
    ++s_fontCount;
    return f;
}

// 0x00431480 (PDB: 0x00432710)
Font* Font::Load(const char* name)
{
    Font* f = Alloc();
    if (f && f->m_info) {
        f->m_info->LoadTexture(name);
    }
    return f;
}

// 0x004313e0 (PDB: 0x00432670)
void Font::SetMainFontName(const char* name)
{
    if (!name) {
        return;
    }
    std::strncpy(s_mainFontName, name, sizeof(s_mainFontName) - 1);
    s_mainFontName[sizeof(s_mainFontName) - 1] = '\0';
}

// 0x00431310 (PDB: 0x004325a0)
void Font::SetLineLeading(float leading)
{
    s_lineLeading = leading;
}

// 0x00431320 (PDB: 0x004325b0)
void Font::SetCursor(float x, float y)
{
    s_cursorX = x;
    s_cursorY = y;
}

// 0x00431340 (PDB: 0x004325d0)
void Font::GetCursor(float* x, float* y)
{
    if (x) {
        *x = s_cursorX;
    }
    if (y) {
        *y = s_cursorY;
    }
}

// 0x00431370 (PDB: 0x00432600)
void Font::SetCursorOffset(float x, float y)
{
    s_cursorOffsetX = x;
    s_cursorOffsetY = y;
}

// 0x00431390 (PDB: 0x00432620)
void Font::GetCursorOffset(float* x, float* y)
{
    if (x) {
        *x = s_cursorOffsetX;
    }
    if (y) {
        *y = s_cursorOffsetY;
    }
}

// 0x004313c0 (PDB: 0x00432650)
void Font::SetForceWidth(float width)
{
    s_forceWidth = width;
}

// 0x004313d0 (PDB: 0x00432660)
float Font::GetForceWidth()
{
    return s_forceWidth;
}

// 0x00431510 (PDB: 0x004327a0)
void Font::SetScale(float sx, float sy)
{
    s_scaleX = sx;
    s_scaleY = sy;
}

// 0x00431530 (PDB: 0x004327c0)
void Font::GetScale(float* sx, float* sy)
{
    if (sx) {
        *sx = s_scaleX;
    }
    if (sy) {
        *sy = s_scaleY;
    }
}

// 0x004315d0 (PDB: 0x00432860)
void Font::SetColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    s_rgba = (static_cast<uint32_t>(a) << 24) |
             (static_cast<uint32_t>(r) << 16) |
             (static_cast<uint32_t>(g) << 8) |
             static_cast<uint32_t>(b);
}

// 0x00431600 (PDB: 0x00432890)
void Font::SetRGBA(uint32_t rgba)
{
    s_rgba = rgba;
}

// 0x00431610 (PDB: 0x004328a0)
void Font::SetAlpha(uint8_t a)
{
    s_rgba = (s_rgba & 0x00FFFFFFu) | (static_cast<uint32_t>(a) << 24);
}

// 0x00431630 (PDB: 0x004328c0)
uint32_t Font::GetRGBA()
{
    return s_rgba;
}

// 0x004316e0 (PDB: 0x00432970)
void Font::DrawBackdrop(float x, float y, float w, float h, uint32_t color)
{
    DrawRect(x, y, w, h, color);
}

// 0x00431c90 (PDB: 0x00432f20)
void Font::ExpandBackdrop(float x, float y, float w, float h)
{
    if (!s_backdropActive) {
        s_backdropMinX = x;
        s_backdropMinY = y;
        s_backdropMaxX = x + w;
        s_backdropMaxY = y + h;
        s_backdropActive = true;
    } else {
        if (x < s_backdropMinX) {
            s_backdropMinX = x;
        }
        if (y < s_backdropMinY) {
            s_backdropMinY = y;
        }
        if (x + w > s_backdropMaxX) {
            s_backdropMaxX = x + w;
        }
        if (y + h > s_backdropMaxY) {
            s_backdropMaxY = y + h;
        }
    }
}

// 0x00432280 (PDB: 0x00433510)
void Font::Flush()
{
    if (s_backdropActive) {
        DrawBackdrop(
            s_backdropMinX,
            s_backdropMinY,
            s_backdropMaxX - s_backdropMinX,
            s_backdropMaxY - s_backdropMinY,
            0x80000000u);
        s_backdropActive = false;
    }
}

// ============================================================================
// Font measurement & drawing
// ============================================================================

// 0x00431a70 (PDB: 0x00432d00)
float Font::MeasureChar(unsigned int ch) const
{
    if (s_forceWidth > 0.0f) {
        return s_forceWidth * s_scaleX;
    }
    if (m_info) {
        const cdc::cdcFontCharData* ci = m_info->GetCharInfo(ch);
        if (ci) {
            return static_cast<float>(ci->m_width) * s_scaleX;
        }
    }
    return 8.0f * s_scaleX;
}

// 0x00431b00 (PDB: 0x00432d90)
float Font::GetHeight() const
{
    return s_lineLeading * s_scaleY;
}

// 0x00431b80 (PDB: 0x00432e10)
float Font::GetTextWidth(const char* text) const
{
    if (!text) {
        return 0.0f;
    }
    float total = 0.0f;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text); *p != '\0'; ++p) {
        total += MeasureChar(*p);
    }
    return total;
}

// 0x00431c40 (PDB: 0x00432ed0)
float Font::GetCharWidthA(char ch) const
{
    return MeasureChar(static_cast<unsigned char>(ch));
}

// 0x00431d50 (PDB: 0x00432fe0)
void Font::DrawChar(unsigned int ch)
{
    if (ch == '\n') {
        s_cursorX = 0.0f;
        s_cursorY += GetHeight();
        return;
    }
    s_cursorX += MeasureChar(ch);
}

// 0x004320b0 (PDB: 0x00433340)
void Font::PrintFormatted(const char* text)
{
    if (!text) {
        return;
    }
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text); *p != '\0'; ++p) {
        DrawChar(*p);
    }
}

// 0x00432250 (PDB: 0x004334e0)
void Font::Print(const char* fmt, ...)
{
    if (!fmt) {
        return;
    }
    char buf[512];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    PrintFormatted(buf);
}

// 0x00432440 (PDB: 0x004336d0)
void Font::PrintCentered(const char* text, float y, bool shadowed)
{
    if (!text) {
        return;
    }
    float width = GetTextWidth(text);
    float x = (640.0f - width) * 0.5f;
    if (shadowed) {
        uint32_t savedColor = GetRGBA();
        SetRGBA(0xFF000000u);
        SetCursor(x + 1.0f, y + 1.0f);
        PrintFormatted(text);
        SetRGBA(savedColor);
    }
    SetCursor(x, y);
    PrintFormatted(text);
}

// ============================================================================
// Global C API & Compatibility Wrappers
// ============================================================================

// 0x004315c0 (PDB: 0x00432850)
float FONT_SetZSortValue(float z)
{
    float prev = s_zSortValue;
    s_zSortValue = z;
    return prev;
}

// 0x00432570 (PDB: 0x00433800)
void FONT_DebugPrint(const char* fmt, ...)
{
    if (!fmt) {
        return;
    }
    char buf[512];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (g_mainFont) {
        g_mainFont->PrintFormatted(buf);
    }
}

// 0x004325c0 (PDB: 0x00433850)
void FONT_Print(const char* fmt, ...)
{
    if (!fmt) {
        return;
    }
    char buf[512];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (g_mainFont) {
        g_mainFont->PrintFormatted(buf);
    }
}

void Font_SetCursor(float x, float y) { Font::SetCursor(x, y); }
void Font_GetCursor(float* x, float* y) { Font::GetCursor(x, y); }
void Font_SetCursorOffset(float x, float y) { Font::SetCursorOffset(x, y); }
void Font_GetCursorOffset(float* x, float* y) { Font::GetCursorOffset(x, y); }
void Font_SetScale(float sx, float sy) { Font::SetScale(sx, sy); }
void Font_GetScale(float* sx, float* sy) { Font::GetScale(sx, sy); }

void FONT_PrintCentered(Font* font, const char* text, float y, bool shadowed)
{
    Font* target = font ? font : g_mainFont;
    if (target) {
        target->PrintCentered(text, y, shadowed);
    }
}
