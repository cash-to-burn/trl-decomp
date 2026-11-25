#ifndef GAME_SUBTITLE_H
#define GAME_SUBTITLE_H

#include <cstddef>
#include <cstdint>

// PDB TI: 0xbc23 / size: 0x20c (524 bytes)
class Subtitle {
public:
    char m_lines[2][256];   // 0x000
    int m_lineWidth[2];     // 0x200
    float m_timer;          // 0x208

    Subtitle();
    void Clear();                               // 0x0046ae90 (PDB: 0x0046c840)
    void AdvanceLines();                        // 0x0046aed0 (PDB: 0x0046c880)
    void Add(const char* text, int duration);   // 0x0046af00 (PDB: 0x0046c8b0)
    void Draw();                                // 0x0046b010 (PDB: 0x0046c9c0)
};
static_assert(sizeof(Subtitle) == 0x20c, "Subtitle size mismatch");

extern Subtitle gSubtitleHandler; // 0x010f8fb8

// C bridge used by CinematicHandler.cpp
void Subtitle_Add(const char* text, int duration);

#endif // GAME_SUBTITLE_H
