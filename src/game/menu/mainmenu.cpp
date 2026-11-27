#include "game/menu/mainmenu.h"

#include <cstdint>
#include <cstring>

namespace {

struct OverlayVertex {
    float    x;       // +0x00
    float    y;       // +0x04
    float    z;       // +0x08
    uint32_t color;   // +0x0c
    uint32_t pad10[4]; // +0x10..+0x1f
};
static_assert(sizeof(OverlayVertex) == 0x20, "OverlayVertex size mismatch");

// Retail globals
constexpr uintptr_t kGlobalFontObjAddr          = 0x0107f5c0;
constexpr uintptr_t kGlobalFxSystemAddr         = 0x0107f5f8;
constexpr uintptr_t kGlobalFogNearAddr          = 0x01089d34;
constexpr uintptr_t kGlobalFogFarAddr           = 0x01089d38;
constexpr uintptr_t kGlobalFogDirtyAddr         = 0x01089d88;
constexpr uintptr_t kGlobalSoundBankIdAddr      = 0x010c092c;
constexpr uintptr_t kGlobalGameDBAddr           = 0x010c0998;
constexpr uintptr_t kGlobalLightStateAddr       = 0x010c09b0;
constexpr uintptr_t kGlobalAnimTimeAddr         = 0x010c59e4;
constexpr uintptr_t kGlobalGameTrackerAddr      = 0x010e52b0;
constexpr uintptr_t kGlobalMenuExitFlagAddr     = 0x010e52bc;
constexpr uintptr_t kGlobalGameFlags0Addr       = 0x010e5370;
constexpr uintptr_t kGlobalCurLevelAddr         = 0x010e5378;
constexpr uintptr_t kGlobalBaseAreaNameAddr     = 0x010e537c;
constexpr uintptr_t kGlobalCurStreamUnitIdAddr  = 0x010e5398;
constexpr uintptr_t kGlobalFrameTimeAddr        = 0x010e53d8;
constexpr uintptr_t kGlobalMusicVolFlagAddr     = 0x010e56d4;
constexpr uintptr_t kGlobalGameModeAddr         = 0x010e57a8;
constexpr uintptr_t kGlobalPauseFlagAddr        = 0x010e57b8;
constexpr uintptr_t kGlobalSkipIntroFlagAddr    = 0x010e57c0;
constexpr uintptr_t kGlobalMenuMusicHandleAddr  = 0x010e57f4;
constexpr uintptr_t kGlobalRenderFlagsAddr      = 0x010fa194;
constexpr uintptr_t kGlobalCameraAddr           = 0x010fc5a0;
constexpr uintptr_t kGlobalCameraTargetAddr     = 0x010fc5b0;
constexpr uintptr_t kGlobalCameraMatrixAddr     = 0x010fc6c0;
constexpr uintptr_t kGlobalCameraViewMatAddr    = 0x010fc740;
constexpr uintptr_t kGlobalCameraInvViewMatAddr = 0x010fc780;
constexpr uintptr_t kGlobalCameraRotAddr        = 0x010fc810;
constexpr uintptr_t kGlobalCameraRotZAddr       = 0x010fc818;
constexpr uintptr_t kGlobalCameraFarPlaneAddr   = 0x010fc850;
constexpr uintptr_t kGlobalUnitFadeAddr         = 0x00f1683c;
constexpr uintptr_t kGlobalMovieActiveAddr      = 0x00f17844;
constexpr uintptr_t kGlobalMenuProcessUIAddr    = 0x01113084;
constexpr uintptr_t kGlobalTitleAnimIdAddr      = 0x01113088;
constexpr uintptr_t kGlobalTitleUnitIndexAddr   = 0x0111308c;
constexpr uintptr_t kGlobalSkipInitialLoadAddr  = 0x01113090;
constexpr uintptr_t kGlobalTitleInstanceAddr    = 0x01113094;
constexpr uintptr_t kGlobalTitleObjectAddr      = 0x01113098;
constexpr uintptr_t kGlobalTitleStreamUnitAddr  = 0x0111309c;
constexpr uintptr_t kGlobalCurUnitInfoAddr      = 0x011130a0;
constexpr uintptr_t kGlobalNextUnitInfoAddr     = 0x011130a4;
constexpr uintptr_t kGlobalUnitSwitchStateAddr  = 0x011130a8;

// Retail functions
bool Retail_MainG2_UpdateLoop()
{
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x00401ab0)();
}

uint32_t Retail_WIN_TimeMS()
{
    using Fn = uint32_t(__cdecl*)();
    return reinterpret_cast<Fn>(0x004025f0)();
}

void Retail_MatrixInvert(void* dst, void* src)
{
    using Fn = void(__cdecl*)(void*, void*);
    reinterpret_cast<Fn>(0x00402da0)(dst, src);
}

void Retail_SETUP_SaveUserPreferences()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00404880)();
}

void Retail_SETUP_SaveRegistrySettings()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00404e00)();
}

void Retail_Light_Update(void* lightState, float dt)
{
    using Fn = void(__cdecl*)(void*, float);
    reinterpret_cast<Fn>(0x00406930)(lightState, dt);
}

void Retail_RND_DrawQuad(int primType, int flags, OverlayVertex* verts, int count)
{
    using Fn = void(__cdecl*)(int, int, OverlayVertex*, int);
    reinterpret_cast<Fn>(0x00406b10)(primType, flags, verts, count);
}

void Retail_RND_SetClearColor(float r, float g, float b)
{
    using Fn = void(__cdecl*)(float, float, float);
    reinterpret_cast<Fn>(0x0040c590)(r, g, b);
}

void Retail_RND_SetFogParams(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
{
    using Fn = void(__cdecl*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
    reinterpret_cast<Fn>(0x0040c600)(a, b, c, d, e);
}

void Retail_RND_BeginFrame(int flag)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x0040c6c0)(flag);
}

void Retail_RND_SetAmbientColor(const float* color4)
{
    using Fn = void(__cdecl*)(const float*);
    reinterpret_cast<Fn>(0x0040c820)(color4);
}

void Retail_RND_SetSkyColor(const float* color4)
{
    using Fn = void(__cdecl*)(const float*);
    reinterpret_cast<Fn>(0x0040c830)(color4);
}

void Retail_RND_EndFrame(int flag)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x0040c840)(flag);
}

bool Retail_D3D_IsLostOrMinimized()
{
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x00413990)();
}

void Retail_Music_SetVolume(void* musicHandle, int leftVol, int rightVol)
{
    using Fn = void(__thiscall*)(void*, int, int);
    reinterpret_cast<Fn>(0x00417e50)(musicHandle, leftVol, rightVol);
}

void Retail_Terrain_PrepareDraw(void* terrain, void* camera)
{
    using Fn = void(__cdecl*)(void*, void*);
    reinterpret_cast<Fn>(0x0041da60)(terrain, camera);
}

void Retail_FONT_SetCursor(float x, float y)
{
    using Fn = void(__cdecl*)(float, float);
    reinterpret_cast<Fn>(0x00431320)(x, y);
}

void Retail_FONT_SetColor(uint32_t color)
{
    using Fn = void(__cdecl*)(uint32_t);
    reinterpret_cast<Fn>(0x004315d0)(color);
}

float Retail_FONT_GetStringWidth(void* font, const char* text)
{
    using Fn = float(__thiscall*)(void*, const char*);
    return reinterpret_cast<Fn>(0x00431b50)(font, text);
}

void Retail_FONT_Flush()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00432220)();
}

void Retail_FONT_Print(const char* text)
{
    using Fn = void(__cdecl*)(const char*);
    reinterpret_cast<Fn>(0x00432510)(text);
}

void Retail_FX_Init(void* fxSys)
{
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x00435910)(fxSys);
}

void Retail_FX_Draw(void* fxSys, void* camMatrix)
{
    using Fn = void(__cdecl*)(void*, void*);
    reinterpret_cast<Fn>(0x004367f0)(fxSys, camMatrix);
}

void Retail_FX_Shutdown(void* fxSys)
{
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x00438c70)(fxSys);
}

void Retail_FX_Process(void* fxSys)
{
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x004438c0)(fxSys);
}

void Retail_Draw_PostFrame()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00447600)();
}

void Retail_GAMELOOP_Reset()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x0044fe00)();
}

void Retail_GAMELOOP_SetFade(int a, int b, int c)
{
    using Fn = void(__cdecl*)(int, int, int);
    reinterpret_cast<Fn>(0x00450040)(a, b, c);
}

void Retail_GAMELOOP_DrawFade()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004500a0)();
}

void Retail_GAMELOOP_UpdateTime()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00450af0)();
}

void Retail_GAMEVALUE_SetValue(int id, float val, int notify)
{
    using Fn = void(__cdecl*)(int, float, int);
    reinterpret_cast<Fn>(0x00452570)(id, val, notify);
}

void Retail_INSTANCE_Process(void* inst, void* gameTracker)
{
    using Fn = void(__cdecl*)(void*, void*);
    reinterpret_cast<Fn>(0x004531e0)(inst, gameTracker);
}

void Retail_INSTANCE_UpdateAll()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00454920)();
}

void Retail_INSTANCE_Kill(void* inst, int a, int b)
{
    using Fn = void(__cdecl*)(void*, int, int);
    reinterpret_cast<Fn>(0x00457220)(inst, a, b);
}

void Retail_MEMPACK_CleanUp()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x0045bb00)();
}

void Retail_MEMPACK_SetFlag(int flag)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x0045bfc0)(flag);
}

void* Retail_GetFileSystem()
{
    using Fn = void*(__cdecl*)();
    return reinterpret_cast<Fn>(0x0045c390)();
}

void Retail_FileSystem_WaitForAll()
{
    void* fs = Retail_GetFileSystem();
    void** vtable = *reinterpret_cast<void***>(fs);
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(vtable[0x20 / 4])(fs);
}

void* Retail_MDLVIEW_IntroduceInstance(const char* name)
{
    using Fn = void*(__cdecl*)(const char*);
    return reinterpret_cast<Fn>(0x00460680)(name);
}

void Retail_Draw_ClearBuckets()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00462a50)();
}

void Retail_Draw_Instances(StreamUnit* unit, void* gameTracker, void* camera)
{
    using Fn = void(__cdecl*)(StreamUnit*, void*, void*);
    reinterpret_cast<Fn>(0x00462f40)(unit, gameTracker, camera);
}

void Retail_Draw_SortAndFlush(void* gameTracker, void* camera)
{
    using Fn = void(__cdecl*)(void*, void*);
    reinterpret_cast<Fn>(0x00463090)(gameTracker, camera);
}

void Retail_SOUND_SetMainBank(int bankId)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x00465f30)(bankId);
}

void Retail_StreamUnit_PrepareDraw(StreamUnit* unit)
{
    using Fn = void(__cdecl*)(StreamUnit*);
    reinterpret_cast<Fn>(0x0046b4a0)(unit);
}

void Retail_StreamUnit_GetFog(StreamUnit* unit, uint32_t* a, uint32_t* b, uint32_t* c, uint32_t* d, uint32_t* e, uint32_t* f)
{
    using Fn = void(__cdecl*)(StreamUnit*, uint32_t*, uint32_t*, uint32_t*, uint32_t*, uint32_t*, uint32_t*);
    reinterpret_cast<Fn>(0x0046b5d0)(unit, a, b, c, d, e, f);
}

void Retail_StreamUnit_UpdateEnv(StreamUnit* unit, float dt)
{
    using Fn = void(__cdecl*)(StreamUnit*, float);
    reinterpret_cast<Fn>(0x0046b820)(unit, dt);
}

void Retail_Draw_PreScene()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x0046cfa0)();
}

void Retail_Level_PrepareLights(void* level, void* camera)
{
    using Fn = void(__cdecl*)(void*, void*);
    reinterpret_cast<Fn>(0x0046e9b0)(level, camera);
}

void Retail_Anim_Update(void* animObj)
{
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x0046ff80)(animObj);
}

void Retail_Anim_InitController(void* animCtrl)
{
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x00474790)(animCtrl);
}

void Retail_CAMERA_Init(void* camera)
{
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x0047c030)(camera);
}

void Retail_CAMERA_CalcPosition(void* camera)
{
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x0048ddd0)(camera);
}

void Retail_CAMERA_CalcViewMatrix(void* camera)
{
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x0048e120)(camera);
}

void Retail_CAMERA_SetProjDistance(void* camera, uint32_t fov)
{
    using Fn = void(__cdecl*)(void*, uint32_t);
    reinterpret_cast<Fn>(0x0048e150)(camera, fov);
}

void Retail_Draw_FlushState()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004dee60)();
}

void Retail_Anim_StepGlobal(uint32_t dt)
{
    using Fn = void(__cdecl*)(uint32_t);
    reinterpret_cast<Fn>(0x004dff60)(dt);
}

void Retail_INPUT_Update()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004e0320)();
}

bool Retail_UIScreenManager_WantsRenderScene()
{
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x004f7080)();
}

void Retail_UIScreenManager_Draw()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004f72a0)();
}

void Retail_UIScreenManager_Process()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x004f7c70)();
}

void Retail_Physics_Shutdown()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00552f00)();
}

void Retail_Physics_Init()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00554150)();
}

void* Retail_MSSavePtr()
{
    using Fn = void*(__cdecl*)();
    return reinterpret_cast<Fn>(0x005bb5c0)();
}

void Retail_MSSave_InitLoad(void* saveMgr)
{
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x005bbe40)(saveMgr);
}

void Retail_Movie_Draw(int flag)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x005c3820)(flag);
}

void Retail_Movie_Update()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005c3c40)();
}

int Retail_Music_GetVolume()
{
    using Fn = int(__cdecl*)();
    return reinterpret_cast<Fn>(0x005c92c0)();
}

void Retail_Music_Init(int a, int b)
{
    using Fn = void(__cdecl*)(int, int);
    reinterpret_cast<Fn>(0x005c95a0)(a, b);
}

void Retail_Music_Shutdown()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005c9610)();
}

void Retail_SOUND_StopAll(int a, const char* name, int b, int c)
{
    using Fn = void(__cdecl*)(int, const char*, int, int);
    reinterpret_cast<Fn>(0x005cab80)(a, name, b, c);
}

void* Retail_STREAM_LoadObject(const char* name, int flags)
{
    using Fn = void*(__cdecl*)(const char*, int);
    return reinterpret_cast<Fn>(0x005d3e00)(name, flags);
}

void Retail_STREAM_ReleaseObject(void* obj)
{
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x005d3f10)(obj);
}

void Retail_STREAM_FinishCleanup(int flag)
{
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x005d4050)(flag);
}

StreamUnit* Retail_STREAM_GetStreamUnitWithName(const char* name)
{
    using Fn = StreamUnit*(__cdecl*)(const char*);
    return reinterpret_cast<Fn>(0x005d4440)(name);
}

void Retail_STREAM_DumpAllLevels(int a, int b)
{
    using Fn = void(__cdecl*)(int, int);
    reinterpret_cast<Fn>(0x005d4b00)(a, b);
}

void Retail_STREAM_PollLoadQueue()
{
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005d4d50)();
}

void Retail_STREAM_LoadLevel(const char* name, int a, int b)
{
    using Fn = void(__cdecl*)(const char*, int, int);
    reinterpret_cast<Fn>(0x005d56f0)(name, a, b);
}

void DrawFullscreenBlackQuad(uint32_t argbColor)
{
    OverlayVertex verts[4];
    for (int i = 0; i < 4; ++i) {
        verts[i].z = 16.0f;
        verts[i].color = argbColor;
    }
    verts[0].x = -1.01f; verts[0].y = -1.01f;
    verts[1].x =  1.01f; verts[1].y = -1.01f;
    verts[2].x = -1.01f; verts[2].y =  1.01f;
    verts[3].x =  1.01f; verts[3].y =  1.01f;
    Retail_RND_DrawQuad(2, 0, verts, 1);
}

} // namespace

// Retail: ICF 0x004702f0 | PDB: 0x004702f0
void ReserveMovieMemory() {}
void ReleaseMovieMemory() {}
void PAUSEMENU_Init() {}
void PAUSEMENU_Close() {}

// Retail: 0x004e6620 | PDB: 0x004e7ba0
void MAINMENU_SetTitleUnitForChapter(int chapter)
{
    const char* key = nullptr;
    switch (chapter) {
    case 0:
    case 1:
        key = "bolivia";
        break;
    case 3:
        key = "flashback";
        break;
    case 4:
    case 5:
        key = "tokyo";
        break;
    case 6:
        key = "amahlin";
        break;
    case 8:
        key = "russia";
        break;
    case 9:
        key = "grave";
        break;
    case 10:
    case 11:
        key = "himal";
        break;
    case 12:
        key = "boliviaredux";
        break;
    default:
        *reinterpret_cast<int32_t*>(kGlobalTitleUnitIndexAddr) = 0;
        return;
    }

    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
    uint8_t* titleMenu = *reinterpret_cast<uint8_t**>(gameDB + 0x40);
    int32_t count = *reinterpret_cast<int32_t*>(titleMenu + 0x14);
    for (int32_t i = 0; i < count; ++i) {
        uint8_t* units = *reinterpret_cast<uint8_t**>(titleMenu + 0x18);
        const char* unitName = reinterpret_cast<const char*>(units + i * 0x78 + 0x0c);
        if (std::strstr(unitName, key) != nullptr) {
            *reinterpret_cast<int32_t*>(kGlobalTitleUnitIndexAddr) = i;
            return;
        }
        gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
        titleMenu = *reinterpret_cast<uint8_t**>(gameDB + 0x40);
        count = *reinterpret_cast<int32_t*>(titleMenu + 0x14);
    }
}

// Retail: 0x004e67b0 | PDB: 0x004e7d30
void MAINMENU_WaitForLoadCompletion()
{
    for (int i = 0; i < 2; ++i) {
        Retail_FONT_Print(" ");
        Retail_RND_BeginFrame(0);
        Retail_FONT_Flush();
        Retail_RND_EndFrame(0);
    }
    Retail_FileSystem_WaitForAll();
}

// Retail: 0x004e67f0 | PDB: 0x004e7d70
void MAINMENU_PollUnitSwitch()
{
    int32_t& state = *reinterpret_cast<int32_t*>(kGlobalUnitSwitchStateAddr);
    float& unitFade = *reinterpret_cast<float*>(kGlobalUnitFadeAddr);

    switch (state) {
    case 1: {
        unitFade -= (*reinterpret_cast<float*>(kGlobalFrameTimeAddr)) * (1.0f / 30.0f);
        if (unitFade > 0.0f) {
            return;
        }
        unitFade = 0.0f;

        void*& inst = *reinterpret_cast<void**>(kGlobalTitleInstanceAddr);
        if (inst != nullptr) {
            Retail_INSTANCE_Kill(inst, 0, 0);
            inst = nullptr;
            *reinterpret_cast<void**>(kGlobalCurUnitInfoAddr) = nullptr;
        }

        Retail_STREAM_ReleaseObject(*reinterpret_cast<void**>(kGlobalTitleObjectAddr));
        *reinterpret_cast<void**>(kGlobalTitleObjectAddr) = nullptr;
        *reinterpret_cast<void**>(kGlobalTitleStreamUnitAddr) = nullptr;
        *reinterpret_cast<uint32_t*>(kGlobalTitleAnimIdAddr) = 0;

        Retail_SOUND_StopAll(0, "", 0x1e, 0);
        Retail_STREAM_DumpAllLevels(0, 0);

        uint8_t* nextInfo = *reinterpret_cast<uint8_t**>(kGlobalNextUnitInfoAddr);
        *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr) = nextInfo;
        *reinterpret_cast<uint8_t**>(kGlobalNextUnitInfoAddr) = nullptr;
        Retail_STREAM_LoadLevel(reinterpret_cast<const char*>(nextInfo + 0x0c), 0, 0);
        state = 2;
        return;
    }

    case 2: {
        uint8_t* curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
        uint8_t* obj = static_cast<uint8_t*>(
            Retail_STREAM_LoadObject(reinterpret_cast<const char*>(curInfo + 0x1c), -1));
        while (*reinterpret_cast<int16_t*>(obj + 0x0e) != 2) {
            MAINMENU_WaitForLoadCompletion();
        }
        state = 3;
    }
    /* fallthrough */
    case 3: {
        uint8_t* curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
        StreamUnit* unit = Retail_STREAM_GetStreamUnitWithName(reinterpret_cast<const char*>(curInfo + 0x0c));
        *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr) = unit;
        if (*reinterpret_cast<uint8_t*>(reinterpret_cast<uint8_t*>(unit) + 0x04) != 2) {
            state = 2;
            *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr) = nullptr;
            return;
        }

        curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
        if (curInfo[0x1c] != '\0') {
            uint8_t* obj = static_cast<uint8_t*>(
                Retail_STREAM_LoadObject(reinterpret_cast<const char*>(curInfo + 0x1c), -1));
            *reinterpret_cast<void**>(kGlobalTitleObjectAddr) = obj;
            if (*reinterpret_cast<int16_t*>(obj + 0x0e) != 2) {
                state = 2;
                *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr) = nullptr;
                *reinterpret_cast<void**>(kGlobalTitleObjectAddr) = nullptr;
                return;
            }
            curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
        }

        int32_t fogFar = (static_cast<int32_t>(*reinterpret_cast<uint16_t*>(curInfo + 0x70)) << 10) / 100;
        int32_t fogNear = (static_cast<int32_t>(*reinterpret_cast<uint16_t*>(curInfo + 0x72)) << 10) / 100;
        *reinterpret_cast<int32_t*>(kGlobalFogFarAddr) = fogFar;
        *reinterpret_cast<int32_t*>(kGlobalFogNearAddr) = fogNear;
        *reinterpret_cast<int32_t*>(kGlobalFogDirtyAddr) = 1;
        *reinterpret_cast<uint32_t*>(kGlobalTitleAnimIdAddr) = *reinterpret_cast<uint32_t*>(curInfo + 0x74);
        state = 4;
        return;
    }

    case 4: {
        unitFade += (*reinterpret_cast<float*>(kGlobalFrameTimeAddr)) * (1.0f / 30.0f);
        if (unitFade >= 1.0f) {
            unitFade = 1.0f;
            state = 0;
        }
        return;
    }

    default:
        return;
    }
}

// Retail: 0x004e6a10 | PDB: 0x004e7f90
bool MAINMENU_LoadBgUnit()
{
    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
    uint8_t* titleMenu = *reinterpret_cast<uint8_t**>(gameDB + 0x40);
    int32_t idx = *reinterpret_cast<int32_t*>(kGlobalTitleUnitIndexAddr);
    uint8_t* unitInfo = *reinterpret_cast<uint8_t**>(titleMenu + 0x18) + idx * 0x78;
    if (unitInfo == nullptr || unitInfo == *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr)) {
        return false;
    }
    *reinterpret_cast<uint8_t**>(kGlobalNextUnitInfoAddr) = unitInfo;
    *reinterpret_cast<int32_t*>(kGlobalUnitSwitchStateAddr) = 1;
    return true;
}

// Retail: 0x004e6a50 | PDB: 0x004e7fd0
bool MAINMENU_IsBgUnitLoaded()
{
    return *reinterpret_cast<int32_t*>(kGlobalUnitSwitchStateAddr) == 0;
}

// Retail: 0x004e6a60 | PDB: 0x004e7fe0
void MAINMENU_SetupTitleCamera(TitleUnitInfo* unitInfo, StreamUnit* streamUnit, float farPlane)
{
    uint8_t* rawInfo = reinterpret_cast<uint8_t*>(unitInfo);
    uint8_t* rawUnit = reinterpret_cast<uint8_t*>(streamUnit);
    uint8_t* level = *reinterpret_cast<uint8_t**>(rawUnit + 0x08);
    const float* levelOffset = reinterpret_cast<const float*>(level + 0x110);

    *reinterpret_cast<float*>(kGlobalCameraFarPlaneAddr) = farPlane;

    float* camPos = reinterpret_cast<float*>(kGlobalCameraAddr);
    float* camTarget = reinterpret_cast<float*>(kGlobalCameraTargetAddr);
    const float* infoPos = reinterpret_cast<const float*>(rawInfo);

    camPos[0] = infoPos[1] + levelOffset[0];
    camPos[1] = infoPos[2] + levelOffset[1];
    camPos[2] = infoPos[0] + levelOffset[2];
    camPos[3] += levelOffset[3];

    camTarget[0] = infoPos[1] + levelOffset[0];
    camTarget[1] = infoPos[2] + levelOffset[1];
    camTarget[2] = infoPos[0] + levelOffset[2];
    camTarget[3] += levelOffset[3];

    float* camRot = reinterpret_cast<float*>(kGlobalCameraRotAddr);
    camRot[0] = *reinterpret_cast<const float*>(rawInfo + 0x54);
    camRot[1] = *reinterpret_cast<const float*>(rawInfo + 0x58);
    camRot[2] = *reinterpret_cast<const float*>(rawInfo + 0x5c);
    camRot[3] = 0.0f;

    uint32_t fov = *reinterpret_cast<uint32_t*>(rawInfo + 0x6c);
    Retail_CAMERA_SetProjDistance(reinterpret_cast<void*>(kGlobalCameraAddr), fov);
    Retail_CAMERA_CalcPosition(reinterpret_cast<void*>(kGlobalCameraAddr));
    Retail_CAMERA_CalcViewMatrix(reinterpret_cast<void*>(kGlobalCameraAddr));
    Retail_MatrixInvert(reinterpret_cast<void*>(kGlobalCameraInvViewMatAddr),
                        reinterpret_cast<void*>(kGlobalCameraViewMatAddr));
}

// Retail: 0x004e6b70 | PDB: 0x004e80f0
void MAINMENU_Draw(StreamUnit* streamUnit)
{
    uint8_t* rawUnit = reinterpret_cast<uint8_t*>(streamUnit);
    uint8_t* level = *reinterpret_cast<uint8_t**>(rawUnit + 0x08);
    *reinterpret_cast<void**>(kGlobalCurLevelAddr) = level;

    Retail_Draw_FlushState();
    Retail_Light_Update(reinterpret_cast<void*>(kGlobalLightStateAddr), 1.0f);
    Retail_StreamUnit_UpdateEnv(streamUnit, 1.0f);

    uint8_t* envData = *reinterpret_cast<uint8_t**>(level + 0xfc);
    float scale = *reinterpret_cast<float*>(envData + 0x1b8);
    alignas(16) float ambient[4] = {
        static_cast<float>(envData[0x1b4]) * scale,
        static_cast<float>(envData[0x1b5]) * scale,
        static_cast<float>(envData[0x1b6]) * scale,
        0.0f
    };
    float skyVal = *reinterpret_cast<float*>(envData + 0x1b0);
    alignas(16) float sky[4] = { skyVal, skyVal, skyVal, 0.0f };

    Retail_RND_SetSkyColor(sky);
    Retail_RND_SetAmbientColor(ambient);

    *reinterpret_cast<uint32_t*>(kGlobalRenderFlagsAddr) = 8;
    Retail_Draw_PreScene();
    *reinterpret_cast<uint32_t*>(kGlobalRenderFlagsAddr) = 0;

    if (*reinterpret_cast<uint8_t*>(kGlobalMovieActiveAddr) != 0) {
        Retail_Movie_Update();
        if (*reinterpret_cast<uint8_t*>(kGlobalMovieActiveAddr) != 0) {
            Retail_Movie_Draw(0);
            Retail_Draw_PostFrame();
            return;
        }
    }

    *reinterpret_cast<uint16_t*>(rawUnit + 0x3c) = 0;
    *reinterpret_cast<uint16_t*>(rawUnit + 0x3e) = 0;
    *reinterpret_cast<uint16_t*>(rawUnit + 0x40) = 0x200;
    *reinterpret_cast<uint16_t*>(rawUnit + 0x42) = 0x1c0;
    *reinterpret_cast<uint32_t*>(rawUnit + 0x44) = 1;

    Retail_StreamUnit_PrepareDraw(streamUnit);
    Retail_Draw_ClearBuckets();
    Retail_Draw_Instances(streamUnit,
                          reinterpret_cast<void*>(kGlobalGameTrackerAddr),
                          reinterpret_cast<void*>(kGlobalCameraAddr));
    Retail_Draw_SortAndFlush(reinterpret_cast<void*>(kGlobalGameTrackerAddr),
                             reinterpret_cast<void*>(kGlobalCameraAddr));
    Retail_Draw_PostFrame();
}

// Retail: 0x004e6d40 | PDB: 0x004e82c0
void MAINMENU_Run()
{
    uint8_t* saveMgr = static_cast<uint8_t*>(Retail_MSSavePtr());
    if (saveMgr[0x9884] == 0) {
        Retail_MSSave_InitLoad(Retail_MSSavePtr());
        while (static_cast<uint8_t*>(Retail_MSSavePtr())[0x9884] == 0) {
            Retail_GAMELOOP_UpdateTime();
            Retail_INPUT_Update();
            Retail_UIScreenManager_Process();
            if (Retail_UIScreenManager_WantsRenderScene()) {
                Retail_RND_SetClearColor(64.0f, 64.0f, 64.0f);
            } else {
                Retail_RND_SetClearColor(0.0f, 0.0f, 0.0f);
            }
            Retail_RND_BeginFrame(0);
            Retail_UIScreenManager_Draw();
            Retail_FONT_Flush();
            Retail_RND_EndFrame(0);
            if (!Retail_MainG2_UpdateLoop()) {
                return;
            }
        }
    }

    *reinterpret_cast<int32_t*>(kGlobalUnitSwitchStateAddr) = 0;
    float farPlane = 1000.0f;
    float screenFade = 1.0f;

    uint8_t* gameDB = *reinterpret_cast<uint8_t**>(kGlobalGameDBAddr);
    uint8_t* titleMenu = *reinterpret_cast<uint8_t**>(gameDB + 0x40);
    int32_t titleIdx = *reinterpret_cast<int32_t*>(kGlobalTitleUnitIndexAddr);
    uint8_t* curInfo = *reinterpret_cast<uint8_t**>(titleMenu + 0x18) + titleIdx * 0x78;
    *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr) = curInfo;
    *reinterpret_cast<uint32_t*>(kGlobalTitleAnimIdAddr) = *reinterpret_cast<uint32_t*>(curInfo + 0x74);

    float musicFade = (*reinterpret_cast<uint32_t*>(kGlobalMusicVolFlagAddr) > 0) ? 1.0f : 0.0f;

    Retail_Music_Init(0, 0);
    *reinterpret_cast<uint32_t*>(kGlobalMenuExitFlagAddr) = 0;
    *reinterpret_cast<uint32_t*>(kGlobalGameFlags0Addr) &= 0xeffffffeu;

    if (*reinterpret_cast<uint8_t*>(kGlobalSkipIntroFlagAddr) == 0) {
        Retail_GAMEVALUE_SetValue(0x4b, 0.0f, 1);
    }
    *reinterpret_cast<uint8_t*>(kGlobalSkipIntroFlagAddr) = 0;

    Retail_Draw_FlushState();
    Retail_RND_BeginFrame(0);
    Retail_RND_EndFrame(0);

    if (*reinterpret_cast<uint8_t*>(kGlobalSkipInitialLoadAddr) == 0) {
        Retail_Physics_Init();
        Retail_FX_Init(reinterpret_cast<void*>(kGlobalFxSystemAddr));
        Retail_GAMELOOP_Reset();
        Retail_CAMERA_Init(reinterpret_cast<void*>(kGlobalCameraAddr));

        char savedAreaName[256];
        std::strcpy(savedAreaName, reinterpret_cast<const char*>(kGlobalBaseAreaNameAddr));

        curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
        Retail_STREAM_LoadLevel(reinterpret_cast<const char*>(curInfo + 0x0c), 0, 0);

        curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
        if (curInfo[0x1c] != '\0') {
            *reinterpret_cast<void**>(kGlobalTitleObjectAddr) =
                Retail_STREAM_LoadObject(reinterpret_cast<const char*>(curInfo + 0x1c), -1);
        } else {
            *reinterpret_cast<void**>(kGlobalTitleObjectAddr) = nullptr;
        }

        MAINMENU_WaitForLoadCompletion();
        std::strcpy(reinterpret_cast<char*>(kGlobalBaseAreaNameAddr), savedAreaName);
    } else {
        *reinterpret_cast<uint8_t*>(kGlobalSkipInitialLoadAddr) = 0;
    }

    curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
    *reinterpret_cast<int32_t*>(kGlobalFogFarAddr) =
        (static_cast<int32_t>(*reinterpret_cast<uint16_t*>(curInfo + 0x70)) << 10) / 100;
    *reinterpret_cast<int32_t*>(kGlobalFogNearAddr) =
        (static_cast<int32_t>(*reinterpret_cast<uint16_t*>(curInfo + 0x72)) << 10) / 100;
    *reinterpret_cast<int32_t*>(kGlobalFogDirtyAddr) = 1;

    Retail_SOUND_SetMainBank(*reinterpret_cast<int32_t*>(kGlobalSoundBankIdAddr));
    Retail_GAMELOOP_SetFade(9, 0, 10);

    void* musicHandle = *reinterpret_cast<void**>(kGlobalMenuMusicHandleAddr);
    if (musicHandle != nullptr) {
        int vol = static_cast<int>(musicFade * 32768.0f);
        Retail_Music_SetVolume(musicHandle, vol, vol);
    }

    curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
    *reinterpret_cast<uint32_t*>(kGlobalPauseFlagAddr) = 0;
    StreamUnit* unit = Retail_STREAM_GetStreamUnitWithName(reinterpret_cast<const char*>(curInfo + 0x0c));
    *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr) = unit;
    *reinterpret_cast<uint32_t*>(kGlobalCurStreamUnitIdAddr) = *reinterpret_cast<uint32_t*>(unit);

    (void)Retail_WIN_TimeMS();
    *reinterpret_cast<uint32_t*>(kGlobalCameraRotZAddr) = 0;
    *reinterpret_cast<uint8_t*>(kGlobalMenuProcessUIAddr) = 1;
    *reinterpret_cast<void**>(kGlobalTitleInstanceAddr) = nullptr;

    while (Retail_MainG2_UpdateLoop()) {
        Retail_STREAM_PollLoadQueue();
        MAINMENU_PollUnitSwitch();
        Retail_INPUT_Update();

        if (*reinterpret_cast<void**>(kGlobalTitleObjectAddr) != nullptr &&
            *reinterpret_cast<void**>(kGlobalTitleInstanceAddr) == nullptr) {
            curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
            uint8_t* inst = static_cast<uint8_t*>(
                Retail_MDLVIEW_IntroduceInstance(reinterpret_cast<const char*>(curInfo + 0x1c)));
            *reinterpret_cast<void**>(kGlobalTitleInstanceAddr) = inst;
            uint8_t* animData = *reinterpret_cast<uint8_t**>(inst + 0xf4);
            uint8_t* animObj = *reinterpret_cast<uint8_t**>(animData + 0x04);
            void* animCtrl = *reinterpret_cast<void**>(animObj + 0x120);
            Retail_Anim_InitController(animCtrl);
        }

        unit = *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr);
        if (unit != nullptr) {
            curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);
            MAINMENU_SetupTitleCamera(reinterpret_cast<TitleUnitInfo*>(curInfo), unit, farPlane);

            uint8_t* inst = *reinterpret_cast<uint8_t**>(kGlobalTitleInstanceAddr);
            if (inst != nullptr) {
                uint8_t* rawUnit = reinterpret_cast<uint8_t*>(*reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr));
                uint8_t* level = *reinterpret_cast<uint8_t**>(rawUnit + 0x08);
                const float* levelOff = reinterpret_cast<const float*>(level + 0x110);
                curInfo = *reinterpret_cast<uint8_t**>(kGlobalCurUnitInfoAddr);

                float* instPos = reinterpret_cast<float*>(inst + 0x10);
                instPos[0] = *reinterpret_cast<const float*>(curInfo + 0x3c) + levelOff[0];
                instPos[1] = *reinterpret_cast<const float*>(curInfo + 0x40) + levelOff[1];
                instPos[2] = *reinterpret_cast<const float*>(curInfo + 0x44) + levelOff[2];
                instPos[3] = levelOff[3];

                constexpr float kDegToRad = 0.01745329238474369f;
                *reinterpret_cast<float*>(inst + 0x38) = *reinterpret_cast<const float*>(curInfo + 0x48) * kDegToRad;
                *reinterpret_cast<float*>(inst + 0x30) = *reinterpret_cast<const float*>(curInfo + 0x4c) * kDegToRad;
                *reinterpret_cast<float*>(inst + 0x34) = *reinterpret_cast<const float*>(curInfo + 0x50) * kDegToRad;

                Retail_INSTANCE_Process(inst, reinterpret_cast<void*>(kGlobalGameTrackerAddr));

                inst = *reinterpret_cast<uint8_t**>(kGlobalTitleInstanceAddr);
                uint8_t* animData = *reinterpret_cast<uint8_t**>(inst + 0xf4);
                void* animObj = *reinterpret_cast<void**>(animData + 0x04);
                Retail_Anim_Update(animObj);
                Retail_Anim_StepGlobal(*reinterpret_cast<uint32_t*>(kGlobalAnimTimeAddr));
                Retail_Anim_Update(animObj);
            }

            Retail_FX_Process(reinterpret_cast<void*>(kGlobalFxSystemAddr));
            unit = *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr);
        }

        StreamUnit* prevUnit = unit;
        if (*reinterpret_cast<uint8_t*>(kGlobalMenuProcessUIAddr) != 0) {
            Retail_UIScreenManager_Process();
            unit = *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr);
        }

        if (prevUnit != nullptr) {
            uint8_t* level = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(prevUnit) + 0x08);
            Retail_Level_PrepareLights(level, reinterpret_cast<void*>(kGlobalCameraAddr));
            unit = *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr);
        }

        if (unit != nullptr) {
            uint8_t* level = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(unit) + 0x08);
            void* terrain = *reinterpret_cast<void**>(level);
            Retail_Terrain_PrepareDraw(terrain, reinterpret_cast<void*>(kGlobalCameraAddr));
        }

        Retail_INSTANCE_UpdateAll();
        Retail_RND_BeginFrame(0);
        Retail_RND_SetClearColor(0.0f, 0.0f, 0.0f);

        unit = *reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr);
        if (unit != nullptr) {
            uint32_t fogA = 0, fogB = 0, fogC = 0, fogD = 0, fogE = 0, fogF = 0;
            Retail_StreamUnit_GetFog(unit, &fogA, &fogB, &fogC, &fogD, &fogE, &fogF);
            Retail_RND_SetFogParams(fogA, fogB, fogC, fogD, fogE);
            MAINMENU_Draw(*reinterpret_cast<StreamUnit**>(kGlobalTitleStreamUnitAddr));
            Retail_FX_Draw(reinterpret_cast<void*>(kGlobalFxSystemAddr),
                           reinterpret_cast<void*>(kGlobalCameraMatrixAddr));
        }

        Retail_FONT_SetColor(0x80006060u);
        void* font = *reinterpret_cast<void**>(kGlobalFontObjAddr);
        float textW = Retail_FONT_GetStringWidth(font, "1.2 May 10 2006");
        Retail_FONT_SetCursor((512.0f - textW) - 5.0f, 430.0f);
        Retail_FONT_Print("1.2 May 10 2006");
        Retail_FONT_SetColor(0x80808080u);

        float unitFade = *reinterpret_cast<float*>(kGlobalUnitFadeAddr);
        if (unitFade < 1.0f) {
            uint32_t alpha = static_cast<uint32_t>(static_cast<int>(255.0f - unitFade * 255.0f)) << 24;
            DrawFullscreenBlackQuad(alpha);
        }

        float frameTime = *reinterpret_cast<float*>(kGlobalFrameTimeAddr);
        if (*reinterpret_cast<int32_t*>(kGlobalGameModeAddr) != 6) {
            screenFade -= frameTime * 4.0f;
            if (screenFade <= 0.0f) {
                screenFade = 0.0f;
            }
            *reinterpret_cast<uint8_t*>(kGlobalMenuProcessUIAddr) = 0;
        } else {
            screenFade += frameTime * 4.0f;
            if (screenFade >= 128.0f) {
                screenFade = 128.0f;
            }
            *reinterpret_cast<uint8_t*>(kGlobalMenuProcessUIAddr) = 1;
            Retail_UIScreenManager_Draw();
        }

        float musicVol = static_cast<float>(Retail_Music_GetVolume());
        float musicStep = (*reinterpret_cast<float*>(kGlobalFrameTimeAddr)) * 0.1f;
        if (musicVol >= 0.01f) {
            musicFade += musicStep;
            if (musicFade >= 1.0f) {
                musicFade = 1.0f;
            }
        } else {
            musicFade -= musicStep;
            if (musicFade <= 0.0f) {
                musicFade = 0.0f;
            }
        }

        if (Retail_D3D_IsLostOrMinimized()) {
            void* mh = *reinterpret_cast<void**>(kGlobalMenuMusicHandleAddr);
            if (mh != nullptr) {
                Retail_Music_SetVolume(mh, 0, 0);
            }
        } else {
            float effVol = (*reinterpret_cast<int32_t*>(kGlobalGameModeAddr) != 6)
                               ? (screenFade * 0.0078125f * musicFade)
                               : musicFade;
            void* mh = *reinterpret_cast<void**>(kGlobalMenuMusicHandleAddr);
            if (mh != nullptr) {
                int vol = static_cast<int>(effVol * 32768.0f);
                Retail_Music_SetVolume(mh, vol, vol);
            }
        }

        if (screenFade != 128.0f) {
            uint32_t alpha = static_cast<uint32_t>(static_cast<int>(-128) - static_cast<int>(screenFade)) << 24;
            DrawFullscreenBlackQuad(alpha);
        }

        Retail_GAMELOOP_DrawFade();
        Retail_FONT_Flush();
        Retail_RND_EndFrame(0);
        Retail_GAMELOOP_UpdateTime();

        if (screenFade <= 0.0f) {
            break;
        }
    }

    Retail_MEMPACK_SetFlag(0);
    Retail_RND_SetClearColor(0.0f, 0.0f, 0.0f);
    Retail_Draw_FlushState();
    Retail_RND_BeginFrame(0);
    Retail_FONT_Flush();
    Retail_RND_EndFrame(0);
    Retail_FileSystem_WaitForAll();

    void* inst = *reinterpret_cast<void**>(kGlobalTitleInstanceAddr);
    if (inst != nullptr) {
        Retail_INSTANCE_Kill(inst, 0, 0);
    }

    Retail_SOUND_StopAll(0, "", 0x1e, 0);
    Retail_STREAM_DumpAllLevels(0, 0);
    *reinterpret_cast<void**>(kGlobalTitleInstanceAddr) = nullptr;
    *reinterpret_cast<void**>(kGlobalTitleStreamUnitAddr) = nullptr;
    *reinterpret_cast<void**>(kGlobalCurUnitInfoAddr) = nullptr;

    Retail_Music_Shutdown();
    Retail_Physics_Shutdown();
    Retail_FX_Shutdown(reinterpret_cast<void*>(kGlobalFxSystemAddr));
    *reinterpret_cast<uint32_t*>(kGlobalTitleAnimIdAddr) = 0;
    Retail_STREAM_FinishCleanup(0);
    Retail_SETUP_SaveRegistrySettings();
    Retail_SETUP_SaveUserPreferences();
    Retail_MEMPACK_CleanUp();
}
