#include "game/pc/movie/movie.h"

#include <cstdio>
#include <cstring>

#include "game/pc/MovieSubtitles.h"

namespace {

static bool s_moviePlaying = false;
static bool s_movieLoaded = false;
static cdc::FileSystem* s_movieFS = nullptr;
static MovieSubtitles s_movieSubtitles;
static float s_movieTime = 0.0f;

} // anonymous namespace

// PDB: 0x004153d0
uint32_t BinkFormatFromD3DFORMAT(uint32_t d3dFormat)
{
    switch (d3dFormat) {
        case 21u: // D3DFMT_A8R8G8B8
        case 22u: // D3DFMT_X8R8G8B8
            return 3u; // BINKSURFACE32
        case 23u: // D3DFMT_R5G6B5
            return 10u; // BINKSURFACE565
        case 25u: // D3DFMT_X1R5G5B5
            return 9u; // BINKSURFACE555
        default:
            return 3u;
    }
}

// PDB: 0x00415440
bool MOVIE_GetMoviePath(const char* name, char* outPath, int outSize)
{
    if (!name || !outPath || outSize <= 0) {
        return false;
    }
    std::snprintf(outPath, static_cast<size_t>(outSize), "movies\\%s.bik", name);
    return true;
}

// PDB: 0x004154f0
bool MOVIE_StartPlay(const char* name)
{
    if (!name || name[0] == '\0') {
        return false;
    }
    char path[260];
    if (!MOVIE_GetMoviePath(name, path, static_cast<int>(sizeof(path)))) {
        return false;
    }
    s_movieSubtitles.Load(name);
    s_movieTime = 0.0f;
    s_moviePlaying = true;
    s_movieLoaded = true;
    return true;
}

// PDB: 0x00415650
bool MOVIE_NextFrame()
{
    if (!s_moviePlaying) {
        return false;
    }
    s_movieTime += (1.0f / 30.0f);
    s_movieSubtitles.Process(s_movieTime);
    return false;
}

// PDB: 0x00415760
void MOVIE_DisplayFrame()
{
    if (!s_moviePlaying) {
        return;
    }
}

// PDB: 0x00415890
void MOVIE_StopPlay()
{
    s_moviePlaying = false;
    s_movieLoaded = false;
    s_movieTime = 0.0f;
}

// PDB: 0x00415910
int MOVIE_Play(const char* name)
{
    if (!MOVIE_StartPlay(name)) {
        return 0;
    }
    while (MOVIE_NextFrame()) {
        MOVIE_DisplayFrame();
    }
    MOVIE_StopPlay();
    return 1;
}

// PDB: 0x004702f0
void MOVIE_Close()
{
    MOVIE_StopPlay();
}

// PDB: 0x004702f0
void MOVIE_SetFileSystem(cdc::FileSystem* fs)
{
    s_movieFS = fs;
}

// PDB: 0x005e6180
bool MOVIE_Loaded()
{
    return s_movieLoaded;
}

// PDB: 0x005e6180
bool MOVIE_Open(const char* name)
{
    return MOVIE_StartPlay(name);
}
