#ifndef GAME_FONT_H
#define GAME_FONT_H

#include <cstddef>
#include <cstdint>

namespace cdc {

// PDB TI: 0xc065 / size: 0x0c (12 bytes)
struct cdcFontCharData {
    unsigned int m_ch;      // 0x00
    short m_width;          // 0x04
    unsigned short m_x;     // 0x06
    unsigned short m_y;     // 0x08
    short m_texturePlane;   // 0x0a

    // 0x004312f0 (PDB: 0x00432580)
    static bool Sort(const cdcFontCharData& a, const cdcFontCharData& b)
    {
        return a.m_ch < b.m_ch;
    }
};
static_assert(sizeof(cdcFontCharData) == 0x0c, "cdc::cdcFontCharData size mismatch");

} // namespace cdc

// PDB TI: 0x6a40 / size: 0x04 (4 bytes)
class Font {
public:
    // PDB TI: 0xc07f / size: 0x444 (1092 bytes)
    struct FontInfo {
        uint8_t m_data[0x444];

        FontInfo();                                                       // 0x004317e0 (PDB: 0x00432a70)
        void LoadTexture(const char* name);                               // 0x00431400 (PDB: 0x00432690)
        const cdc::cdcFontCharData* GetCharInfo(unsigned int ch) const;   // 0x004318e0 (PDB: 0x00432b70)
    };
    static_assert(sizeof(FontInfo) == 0x444, "Font::FontInfo size mismatch");

    FontInfo* m_info; // 0x00

    Font() : m_info(nullptr) {}

    static void Init();                                                   // 0x00431990 (PDB: 0x00432c20)
    static Font* Load(const char* name);                                  // 0x00431480 (PDB: 0x00432710)
    static Font* Alloc();                                                 // 0x00431560 (PDB: 0x004327f0)
    static void SetMainFontName(const char* name);                        // 0x004313e0 (PDB: 0x00432670)
    static void SetLineLeading(float leading);                            // 0x00431310 (PDB: 0x004325a0)
    static void SetCursor(float x, float y);                              // 0x00431320 (PDB: 0x004325b0)
    static void GetCursor(float* x, float* y);                            // 0x00431340 (PDB: 0x004325d0)
    static void SetCursorOffset(float x, float y);                        // 0x00431370 (PDB: 0x00432600)
    static void GetCursorOffset(float* x, float* y);                      // 0x00431390 (PDB: 0x00432620)
    static void SetForceWidth(float width);                               // 0x004313c0 (PDB: 0x00432650)
    static float GetForceWidth();                                         // 0x004313d0 (PDB: 0x00432660)
    static void SetScale(float sx, float sy);                             // 0x00431510 (PDB: 0x004327a0)
    static void GetScale(float* sx, float* sy);                           // 0x00431530 (PDB: 0x004327c0)
    static void SetColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a);     // 0x004315d0 (PDB: 0x00432860)
    static void SetRGBA(uint32_t rgba);                                   // 0x00431600 (PDB: 0x00432890)
    static void SetAlpha(uint8_t a);                                      // 0x00431610 (PDB: 0x004328a0)
    static uint32_t GetRGBA();                                            // 0x00431630 (PDB: 0x004328c0)
    static void DrawBackdrop(float x, float y, float w, float h, uint32_t color); // 0x004316e0 (PDB: 0x00432970)
    static void ExpandBackdrop(float x, float y, float w, float h);       // 0x00431c90 (PDB: 0x00432f20)
    static void Flush();                                                  // 0x00432280 (PDB: 0x00433510)

    float MeasureChar(unsigned int ch) const;                             // 0x00431a70 (PDB: 0x00432d00)
    float GetHeight() const;                                              // 0x00431b00 (PDB: 0x00432d90)
    float GetTextWidth(const char* text) const;                           // 0x00431b80 (PDB: 0x00432e10)
    float GetCharWidthA(char ch) const;                                   // 0x00431c40 (PDB: 0x00432ed0)
    void DrawChar(unsigned int ch);                                       // 0x00431d50 (PDB: 0x00432fe0)
    void PrintFormatted(const char* text);                                // 0x004320b0 (PDB: 0x00433340)
    void Print(const char* fmt, ...);                                     // 0x00432250 (PDB: 0x004334e0)
    void PrintCentered(const char* text, float y, bool shadowed);         // 0x00432440 (PDB: 0x004336d0)
};
static_assert(sizeof(Font) == 0x04, "Font size mismatch");

extern Font* g_mainFont;

// Global C API
float FONT_SetZSortValue(float z);                                        // 0x004315c0 (PDB: 0x00432850)
void FONT_DebugPrint(const char* fmt, ...);                               // 0x00432570 (PDB: 0x00433800)
void FONT_Print(const char* fmt, ...);                                    // 0x004325c0 (PDB: 0x00433850)

// Compatibility wrappers referenced across game/*.cpp
void Font_SetCursor(float x, float y);
void Font_GetCursor(float* x, float* y);
void Font_SetCursorOffset(float x, float y);
void Font_GetCursorOffset(float* x, float* y);
void Font_SetScale(float sx, float sy);
void Font_GetScale(float* sx, float* sy);
void FONT_PrintCentered(Font* font, const char* text, float y, bool shadowed);

#endif // GAME_FONT_H
