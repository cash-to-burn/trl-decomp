#ifndef GAME_PC_MOVIESUBTITLES_H
#define GAME_PC_MOVIESUBTITLES_H

#include <cstddef>
#include <cstdint>

struct MovieSubtitleEntry {
    float m_startTime;
    float m_endTime;
    int m_stringID;
    const char* m_text;
};

// PDB TI: 0xc440 / size: 0x18 (24 bytes)
class MovieSubtitles {
public:
    MovieSubtitleEntry* m_entries;  // 0x00
    int m_count;                    // 0x04
    int m_currentIndex;             // 0x08
    float m_elapsedTime;            // 0x0c
    void* m_rawBuffer;              // 0x10
    bool m_loaded;                  // 0x14
    uint8_t m_pad15[3];             // 0x15

    MovieSubtitles();               // PDB: 0x00402640
    ~MovieSubtitles();              // PDB: 0x00402650

    bool Load(const char* movieName); // PDB: 0x00402680
    void Process(float timeSec);      // PDB: 0x004028a0
};
static_assert(sizeof(MovieSubtitles) == 0x18, "MovieSubtitles size mismatch");

#endif // GAME_PC_MOVIESUBTITLES_H
