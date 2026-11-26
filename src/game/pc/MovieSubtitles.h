#ifndef GAME_PC_MOVIESUBTITLES_H
#define GAME_PC_MOVIESUBTITLES_H

#include <cstddef>
#include <cstdint>

// PDB TI: 0xc440 / size: 0x18 (24 bytes)
class MovieSubtitles {
public:
    /* 0x00 */ char* mSubtitleData;
    /* 0x04 */ int mSubtitleSize;
    /* 0x08 */ char* mSubtitleStart;
    /* 0x0c */ char* mSubtitleEnd;
    /* 0x10 */ int mNextFrame;
    /* 0x14 */ int mCurrentChain;

    // 0x004020d0 (PDB: 0x00402640 / ??0MovieSubtitles@@QAE@XZ)
    MovieSubtitles();
    // 0x004020e0 (PDB: 0x00402650 / ??1MovieSubtitles@@QAE@XZ)
    ~MovieSubtitles();

    // 0x00402110 (PDB: 0x00402680 / ?Load@MovieSubtitles@@QAEXPBD@Z)
    void Load(const char* movieName);
    // 0x00402330 (PDB: 0x004028a0 / ?Process@MovieSubtitles@@QAEXH@Z)
    void Process(int frame);
};
static_assert(sizeof(MovieSubtitles) == 0x18, "MovieSubtitles size mismatch");
static_assert(offsetof(MovieSubtitles, mSubtitleData) == 0x00, "MovieSubtitles::mSubtitleData offset mismatch");
static_assert(offsetof(MovieSubtitles, mSubtitleSize) == 0x04, "MovieSubtitles::mSubtitleSize offset mismatch");
static_assert(offsetof(MovieSubtitles, mSubtitleStart) == 0x08, "MovieSubtitles::mSubtitleStart offset mismatch");
static_assert(offsetof(MovieSubtitles, mSubtitleEnd) == 0x0c, "MovieSubtitles::mSubtitleEnd offset mismatch");
static_assert(offsetof(MovieSubtitles, mNextFrame) == 0x10, "MovieSubtitles::mNextFrame offset mismatch");
static_assert(offsetof(MovieSubtitles, mCurrentChain) == 0x14, "MovieSubtitles::mCurrentChain offset mismatch");

#endif // GAME_PC_MOVIESUBTITLES_H
