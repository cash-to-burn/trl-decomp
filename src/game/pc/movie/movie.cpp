#include "game/pc/movie/movie.h"

#include <cstddef>
#include <cstring>
#include <new>

#include "cdc/cdcSys/Allocator.h"
#include "game/pc/MovieSubtitles.h"
#include "game/pc/mainvm.h"
#include "game/pc/pcmouse.h"
#include "game/pc/setup.h"
#include "game/subtitle.h"

#ifdef _WIN32
#include <windows.h>
#endif

// Partial RAD Bink struct layout matching retail trl.exe offsets
struct BinkHandle {
    /* 0x00 */ uint32_t Width;
    /* 0x04 */ uint32_t Height;
    /* 0x08 */ uint32_t Frames;
    /* 0x0c */ uint32_t FrameNum;
    /* 0x10 */ uint8_t pad10[0xec];
    /* 0xfc */ int32_t Paused;
};
static_assert(offsetof(BinkHandle, Width) == 0x00, "BinkHandle::Width offset mismatch");
static_assert(offsetof(BinkHandle, Height) == 0x04, "BinkHandle::Height offset mismatch");
static_assert(offsetof(BinkHandle, Frames) == 0x08, "BinkHandle::Frames offset mismatch");
static_assert(offsetof(BinkHandle, FrameNum) == 0x0c, "BinkHandle::FrameNum offset mismatch");
static_assert(offsetof(BinkHandle, Paused) == 0xfc, "BinkHandle::Paused offset mismatch");

struct MovieTexInfo {
    /* 0x00 */ uint32_t format;
    /* 0x04 */ uint32_t width;
    /* 0x08 */ uint32_t height;
};
static_assert(sizeof(MovieTexInfo) == 0x0c, "MovieTexInfo size mismatch");

struct MovieLockedRect {
    /* 0x00 */ int32_t pitch;
    /* 0x04 */ void* pBits;
};
static_assert(sizeof(MovieLockedRect) == 0x08, "MovieLockedRect size mismatch");

struct MovieQuadVertex {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0c */ uint32_t color;
    /* 0x10 */ float u;
    /* 0x14 */ float v;
    /* 0x18 */ uint32_t pad18[2];
};
static_assert(sizeof(MovieQuadVertex) == 0x20, "MovieQuadVertex size mismatch");

struct MovieSoundGroup {
    uint8_t pad00[0x0c];
    int groupId;
};

struct MovieSoundConfig {
    uint8_t pad00[0x1c];
    MovieSoundGroup* voiceGroup;
};

struct MovieInputController {
    uint8_t pad00[0xd8];
    uint8_t padStateA;       // 0xd8 (bit 0x10 = skip/confirm)
    uint8_t padD9[0x44f];
    uint8_t padStateB;       // 0x528 (bit 0x10 = skip/confirm)
};
static_assert(offsetof(MovieInputController, padStateA) == 0xd8, "MovieInputController::padStateA offset mismatch");
static_assert(offsetof(MovieInputController, padStateB) == 0x528, "MovieInputController::padStateB offset mismatch");

struct MovieInputSystem {
    uint8_t pad00[0x18];
    MovieInputController** controllers;
};

// External globals
extern char g_movieBasePath[260];                 // 0x00f11d48
extern MovieSoundConfig* g_movieSoundConfig;      // 0x0115073c
extern void* g_soundGroupManager;                 // 0x00f17878
extern MovieInputSystem* g_movieInputSystem;      // 0x011015c0

// External Bink DLL imports (binkw32.dll)
extern "C" {
void __stdcall BinkSetSoundSystem(void* openFunc, uint32_t param);  // IAT 0x00efd2b0
void __stdcall BinkOpenDirectSound(uint32_t param);                 // IAT 0x00efd2ac
BinkHandle* __stdcall BinkOpen(const char* name, uint32_t flags);   // IAT 0x00efd2b4
void __stdcall BinkClose(BinkHandle* bink);                         // IAT 0x00efd2bc
int __stdcall BinkWait(BinkHandle* bink);                           // IAT 0x00efd2c0
int __stdcall BinkDoFrame(BinkHandle* bink);                        // IAT 0x00efd2c4
int __stdcall BinkCopyToBuffer(
    BinkHandle* bink,
    void* dest,
    int32_t destPitch,
    uint32_t destHeight,
    uint32_t destX,
    uint32_t destY,
    uint32_t flags);                                                // IAT 0x00efd2c8
void __stdcall BinkNextFrame(BinkHandle* bink);                     // IAT 0x00efd2cc
void __stdcall BinkSetVolume(BinkHandle* bink, uint32_t trackID, int32_t volume); // IAT 0x00efd2a8
int __stdcall BinkPause(BinkHandle* bink, int pause);               // IAT 0x00efd2b8
}

// External engine render / sound / input / window helpers
extern int Sound_GetDriverType();                                   // 0x00ed8b70
extern uint32_t Sound_GetDirectSoundObject();                       // 0x00ed8b90
extern float* Sound_GetGroupVolume(void* mgr, int groupId);         // 0x005c9d90
extern void* D3DTEX_AllocTexture();                                 // 0x0040e220
extern void D3DTEX_CreateTexture(
    void* tex, uint32_t w, uint32_t h, uint32_t fmt, int a, int b, int c); // 0x0040e2a0
extern MovieTexInfo* D3DTEX_GetInfo(MovieTexInfo* outInfo, void* tex);     // 0x0040e110
extern int D3DTEX_Lock(void* tex, MovieLockedRect* rect, int a, int b);    // 0x0040e140
extern void D3DTEX_Unlock(void* tex);                                      // 0x0040ec80
extern void D3DTEX_Release(void* tex, int flags);                          // 0x0040ed80
extern bool GAMEWINDOW_IsMinimized();                                      // 0x00413990
extern bool RND_IsWidescreen();                                            // 0x0040c6b0
extern void RND_SetClearColor(int r, int g, int b);                        // 0x0040c590
extern void RND_SetFog(int r, int g, int b, float fogNear, float fogFar);  // 0x0040c600
extern void RND_BeginFrame(bool clear);                                    // 0x0040c6c0
extern void RND_EndFrame(bool flip);                                       // 0x0040c840
extern void RND_DrawQuad(int flags, void* tex, const MovieQuadVertex* verts, int count); // 0x00406ae0
extern void INPUT_Update();                                                // 0x004e0320
extern void FONT_Flush();                                                  // 0x00432220

namespace {

static MovieTexInfo s_movieTexInfo;                 // 0x010024b0
static BinkHandle* s_bink = nullptr;                // 0x010024bc
static float s_movieVolumeScale = 1.0f;             // 0x010024c0
static MovieSubtitles* s_movieSubtitles = nullptr;  // 0x010024c4
static float s_movieMaxU = 0.0f;                    // 0x010024c8
static float s_movieMaxV = 0.0f;                    // 0x010024cc
static void* s_movieTexture = nullptr;              // 0x010024d0

// 0x00415f30 (PDB: 0x004153d0 / ?BinkFormatFromD3DFORMAT@@YAKW4_D3DFORMAT@@@Z)
static uint32_t BinkFormatFromD3DFORMAT(uint32_t d3dFormat)
{
    switch (d3dFormat) {
    case 20u: // D3DFMT_R8G8B8
        return 1u;  // BINKSURFACE24
    case 21u: // D3DFMT_A8R8G8B8
        return 5u;  // BINKSURFACE32A
    case 22u: // D3DFMT_X8R8G8B8
        return 3u;  // BINKSURFACE32
    case 23u: // D3DFMT_R5G6B5
        return 10u; // BINKSURFACE565
    case 24u: // D3DFMT_X1R5G5B5
    case 25u: // D3DFMT_A1R5G5B5
        return 9u;  // BINKSURFACE555
    case 26u: // D3DFMT_A4R4G4B4
    case 30u: // D3DFMT_X4R4G4B4
        return 7u;  // BINKSURFACE4444
    default:
        return 0u;
    }
}

// 0x00415fa0 (PDB: 0x00415440 / ?MOVIE_GetMoviePath@@YAXPADPBD@Z)
static void MOVIE_GetMoviePath(char* outPath, const char* name)
{
    if (g_fullInstall != 0) {
        outPath[0] = '\0';
    } else {
        std::strcpy(outPath, g_movieBasePath);
        int len = static_cast<int>(std::strlen(outPath));
        if (len > 0 && outPath[len - 1] != '\\' && outPath[len - 1] != '/') {
            std::strcat(outPath, "\\");
        }
    }
    std::strcat(outPath, name);
    std::strcat(outPath, ".bik");
}

} // namespace

// 0x00416050 (PDB: 0x004154f0 / ?MOVIE_StartPlay@@YAHPBD@Z)
int MOVIE_StartPlay(const char* name)
{
    char path[320];
    MOVIE_GetMoviePath(path, name);

    s_movieVolumeScale = 1.0f;
    gSubtitleHandler.Clear();

    if (Sound_GetDriverType() == 2) {
        BinkSetSoundSystem(reinterpret_cast<void*>(&BinkOpenDirectSound), Sound_GetDirectSoundObject());
    } else {
        BinkSetSoundSystem(reinterpret_cast<void*>(&BinkOpenDirectSound), 0u);
    }

    s_bink = BinkOpen(path, 0u);
    if (s_bink == nullptr) {
        return 0;
    }

    uint32_t binkW = s_bink->Width;
    uint32_t binkH = s_bink->Height;

    s_movieTexture = D3DTEX_AllocTexture();
    D3DTEX_CreateTexture(s_movieTexture, binkW, binkH, 21u, 0, 0, 1);

    MovieTexInfo tmpInfo;
    MovieTexInfo* info = D3DTEX_GetInfo(&tmpInfo, s_movieTexture);
    s_movieTexInfo = *info;

    s_movieMaxU = static_cast<float>(binkW) / static_cast<float>(s_movieTexInfo.width);
    s_movieMaxV = static_cast<float>(binkH) / static_cast<float>(s_movieTexInfo.height);

    void* subMem = cdc::Alloc::Default()->Alloc(sizeof(MovieSubtitles), cdc::kMemTagDefault);
    if (subMem != nullptr) {
        s_movieSubtitles = new (subMem) MovieSubtitles();
    } else {
        s_movieSubtitles = nullptr;
    }
    s_movieSubtitles->Load(name);

    return 1;
}

// 0x004161b0 (PDB: 0x00415650 / ?MOVIE_NextFrame@@YAHXZ)
int MOVIE_NextFrame()
{
    if (GAMEWINDOW_IsMinimized()) {
        return 1;
    }

    while (BinkWait(s_bink) != 0) {
#ifdef _WIN32
        Sleep(0);
#endif
    }

    float* groupVol = Sound_GetGroupVolume(
        &g_soundGroupManager,
        g_movieSoundConfig->voiceGroup->groupId);
    int32_t volume = static_cast<int32_t>(*groupVol * s_movieVolumeScale * 32768.0f);
    BinkSetVolume(s_bink, 0u, volume);

    if (BinkDoFrame(s_bink) == 0) {
        uint32_t binkFmt = BinkFormatFromD3DFORMAT(s_movieTexInfo.format);
        MovieLockedRect locked;
        if (D3DTEX_Lock(s_movieTexture, &locked, 0, 0) != 0) {
            BinkCopyToBuffer(
                s_bink,
                locked.pBits,
                locked.pitch,
                s_bink->Height,
                0u,
                0u,
                binkFmt | 0x80000000u);
            D3DTEX_Unlock(s_movieTexture);
        }
    }

    BinkNextFrame(s_bink);
    return 1;
}

// 0x004162c0 (PDB: 0x00415760 / ?MOVIE_DisplayFrame@@YAXMM@Z)
void MOVIE_DisplayFrame(float brightness, float z)
{
    int c = static_cast<int>(brightness * 128.0f);
    uint32_t uc = static_cast<uint32_t>(c);
    uint32_t color = ((((uc | 0xffff8000u) << 8) | uc) << 8) | uc;

    s_movieSubtitles->Process(static_cast<int>(s_bink->FrameNum));

    float xMin = RND_IsWidescreen() ? -0.75f : -1.0f;
    float xMax = RND_IsWidescreen() ? 0.75f : 1.0f;

    MovieQuadVertex verts[4] = {};
    verts[0].x = xMin;
    verts[0].y = -1.0f;
    verts[0].z = z;
    verts[0].color = color;
    verts[0].u = 0.0f;
    verts[0].v = 0.0f;

    verts[1].x = xMax;
    verts[1].y = -1.0f;
    verts[1].z = z;
    verts[1].color = color;
    verts[1].u = s_movieMaxU;
    verts[1].v = 0.0f;

    verts[2].x = xMin;
    verts[2].y = 1.0f;
    verts[2].z = z;
    verts[2].color = color;
    verts[2].u = 0.0f;
    verts[2].v = s_movieMaxV;

    verts[3].x = xMax;
    verts[3].y = 1.0f;
    verts[3].z = z;
    verts[3].color = color;
    verts[3].u = s_movieMaxU;
    verts[3].v = s_movieMaxV;

    RND_DrawQuad(0x2000, s_movieTexture, verts, 1);
}

// 0x004163f0 (PDB: 0x00415890 / ?MOVIE_StopPlay@@YAXXZ)
void MOVIE_StopPlay()
{
    D3DTEX_Release(s_movieTexture, 0);
    BinkClose(s_bink);
    s_movieTexture = nullptr;
    s_bink = nullptr;

    if (s_movieSubtitles != nullptr) {
        s_movieSubtitles->~MovieSubtitles();
        cdc::Alloc::Default()->Free(s_movieSubtitles);
    }
    s_movieSubtitles = nullptr;

    gSubtitleHandler.Clear();
}

// 0x00416470 (PDB: 0x00415910 / ?MOVIE_Play@@YAHPBD@Z)
int MOVIE_Play(const char* name)
{
    int skipped = 0;
    if (MOVIE_StartPlay(name) == 0) {
        return 0;
    }

    RND_SetClearColor(0, 0, 0);
    RND_SetFog(0, 0, 0, 9000.0f, 10000.0f);

    while (s_bink->FrameNum != s_bink->Frames) {
        if (!MainG2_UpdateLoop() || skipped != 0) {
            break;
        }

        RND_BeginFrame(false);

        if (GAMEWINDOW_IsMinimized()) {
            if (s_bink->Paused == 0) {
                BinkPause(s_bink, 1);
            }
        } else {
            if (s_bink->Paused != 0) {
                BinkPause(s_bink, 0);
            }
        }

        if (!GAMEWINDOW_IsMinimized()) {
            while (MOVIE_NextFrame() == 0) {
            }
        } else {
#ifdef _WIN32
            Sleep(100);
#endif
        }

        INPUT_Update();

        MovieInputController* ctrl = g_movieInputSystem->controllers[0];
        if ((ctrl->padStateA & 0x10u) != 0u ||
            (ctrl->padStateB & 0x10u) != 0u ||
            (PCMOUSE_GetButtonState(0) & 2u) != 0u) {
            skipped = 1;
        }

        MOVIE_DisplayFrame(1.0f, 20.0f);
        FONT_Flush();
        RND_EndFrame(false);
    }

    MOVIE_StopPlay();
    RND_BeginFrame(false);
    RND_EndFrame(false);
    MainG2_UpdateLoop();

    return skipped;
}

// PDB: 0x004702f0 (ICF no-op ret)
void MOVIE_Close()
{
}

// PDB: 0x004702f0 (ICF no-op ret)
void MOVIE_SetFileSystem(cdc::FileSystem* /*fs*/)
{
}

// PDB: 0x005e6180 (ICF returns true)
bool MOVIE_Loaded()
{
    return true;
}

// PDB: 0x005e6180 (ICF returns true)
bool MOVIE_Open(const char* /*name*/)
{
    return true;
}
