#pragma once

#ifndef GAME_EVENT_H
#define GAME_EVENT_H

#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

struct BGInstance;
struct BaseInstance;
struct Camera;
struct GameTracker;
struct Instance;
struct Intro;
struct Level;
struct MultiSpline;
struct Signal;
struct SoundInstanceData;
struct StreamUnit;
struct Terrain;
struct TerrainGroup;
struct VMObject;

// 0x72fc in PDB / size: 0x08 (with vtable +0x04 subtitle flag seen at 0x42c74c)
struct MultiplexStream {
    virtual float GetMediaTime() = 0;                       // +0x00
    virtual ~MultiplexStream() = default;                   // +0x04
    virtual void Slot08() = 0;                              // +0x08
    virtual void Skip() = 0;                                // +0x0c
    virtual void Play() = 0;                                // +0x10
    virtual bool IsPlaying() = 0;                           // +0x14
    virtual bool IsCueing() = 0;                            // +0x18
    virtual void Slot1c() = 0;                              // +0x1c
    virtual void Slot20() = 0;                              // +0x20
    virtual void Slot24() = 0;                              // +0x24
    virtual void Slot28() = 0;                              // +0x28
    virtual bool IsActuallyPlaying() = 0;                   // +0x2c
    virtual void SetCameraControl(bool enable) { (void)enable; }       // +0x30
    virtual void SetRestorePositions(bool restore) { (void)restore; }  // +0x34
    virtual void SetEndTriggerID(int triggerID) { (void)triggerID; }   // +0x38

    /* 0x004 */ bool forceSubtitle;

    // 0x00417cb0 (PDB: 0x00417160 / ?CreateSoundStream@MultiplexStream@@SAPAV1@PBDCC@Z)
    static MultiplexStream* CreateSoundStream(const char* name, int8_t priority, int8_t blockingID);
    // 0x00417d30 (PDB: 0x004171e0 / ?CreateCinematicStream@MultiplexStream@@SAPAV1@PBD@Z)
    static MultiplexStream* CreateCinematicStream(const char* name);
    // 0x00416a00 (PDB: 0x00415ea0 / ?Destroy@MultiplexStream@@SAXPAV1@@Z)
    static void Destroy(MultiplexStream* stream);
    // 0x00416a70 (PDB: PreBuffer / setup stream buffer)
    void PreBuffer(int bufferSize);
    // 0x00416aa0 (PDB: GetTotalMediaTime in frames)
    float GetTotalMediaTime();
    // 0x00417e50 (PDB: 0x00417300 / ?SetVolume@MultiplexStream@@QAEXHH@Z)
    void SetVolume(int leftVol, int rightVol);
    // 0x00417e60 (PDB: 0x00417310 / ?Set3DPosition@MultiplexStream@@QAEXPBVVector3@cdc@@HH@Z)
    void Set3DPosition(const cdc::Vector3* pos, int maxVol, int minVolDist);
};

namespace cdc {

// 0x1664 in PDB / size: 0x1c78 (7288 bytes)
struct RenderFSEffect {
    // 0x1310 bytes
    struct ColourDOFParams {
        /* 0x0000 */ uint8_t m_anBBRed[3][256];
        /* 0x0300 */ uint8_t m_anBBGreen[3][256];
        /* 0x0600 */ uint8_t m_anBBBlue[3][256];
        /* 0x0900 */ uint8_t m_anSBRed[3][256];
        /* 0x0c00 */ uint8_t m_anSBGreen[3][256];
        /* 0x0f00 */ uint8_t m_anSBBlue[3][256];
        /* 0x1200 */ uint8_t m_anDOFCurve[256];
        /* 0x1300 */ float m_vBlur;
        /* 0x1304 */ float m_vAlpha;
        /* 0x1308 */ unsigned int m_nColour;
        /* 0x130c */ bool m_isUseZBuffer;
        /* 0x130d */ bool m_isColourConvertBackBuffer;
        /* 0x130e */ bool m_isEnabled;
        /* 0x130f */ bool m_isPad;
    };

    // 0x0910 bytes
    struct FinishParams {
        /* 0x000 */ uint8_t m_anSBRed[3][256];
        /* 0x300 */ uint8_t m_anSBGreen[3][256];
        /* 0x600 */ uint8_t m_anSBBlue[3][256];
        /* 0x900 */ float m_vBlurStrength;
        /* 0x904 */ float m_vBright;
        /* 0x908 */ bool m_isColourConvert;
        /* 0x909 */ bool m_isEnabled;
        /* 0x90a */ uint16_t m_pad1;
        /* 0x90c */ unsigned int m_pad2;
    };

    // 0x0014 bytes
    struct NoiseParams {
        /* 0x000 */ unsigned int m_nColour;
        /* 0x004 */ unsigned int m_nMinAlpha;
        /* 0x008 */ unsigned int m_nMaxAlpha;
        /* 0x00c */ unsigned int m_nTexStep;
        /* 0x010 */ bool m_isEnabled;
        /* 0x011 */ uint8_t pad011[3];
    };

    // 0x000c bytes
    struct BloomParams {
        /* 0x000 */ float m_vBlurStrength;
        /* 0x004 */ float m_vBright;
        /* 0x008 */ bool m_isEnabled;
        /* 0x009 */ uint8_t pad009[3];
    };

    // 0x0024 bytes
    struct FeedbackParams {
        /* 0x000 */ float m_vFrontAlpha;
        /* 0x004 */ float m_vBackAlpha;
        /* 0x008 */ float m_vBlurStrength;
        /* 0x00c */ float m_vScaleX;
        /* 0x010 */ float m_vScaleY;
        /* 0x014 */ float m_vShearX;
        /* 0x018 */ float m_vShearY;
        /* 0x01c */ unsigned int m_nColour;
        /* 0x020 */ bool m_isEnabled;
        /* 0x021 */ uint8_t pad021[3];
    };

    // 0x0014 bytes
    struct WaterParams {
        /* 0x000 */ float m_vBlur;
        /* 0x004 */ float m_vAmplitude;
        /* 0x008 */ float m_vSpeed;
        /* 0x00c */ unsigned int m_nColour;
        /* 0x010 */ bool m_isEnabled;
        /* 0x011 */ uint8_t pad011[3];
    };

    /* 0x0000 */ ColourDOFParams sColourDOF;
    /* 0x1310 */ FinishParams sFinish;
    /* 0x1c20 */ NoiseParams sNoise;
    /* 0x1c34 */ BloomParams sBloom;
    /* 0x1c40 */ FeedbackParams sFeedback;
    /* 0x1c64 */ WaterParams sWater;

    // 0x0042b9d0 (PDB: 0x0042c7b0 / ?Reset@RenderFSEffect@cdc@@QAEXXZ)
    void Reset();
};

static_assert(sizeof(RenderFSEffect::ColourDOFParams) == 0x1310, "ColourDOFParams size mismatch");
static_assert(sizeof(RenderFSEffect::FinishParams) == 0x910, "FinishParams size mismatch");
static_assert(sizeof(RenderFSEffect::NoiseParams) == 0x14, "NoiseParams size mismatch");
static_assert(sizeof(RenderFSEffect::BloomParams) == 0x0c, "BloomParams size mismatch");
static_assert(sizeof(RenderFSEffect::FeedbackParams) == 0x24, "FeedbackParams size mismatch");
static_assert(sizeof(RenderFSEffect::WaterParams) == 0x14, "WaterParams size mismatch");
static_assert(offsetof(RenderFSEffect, sFinish) == 0x1310, "RenderFSEffect::sFinish offset mismatch");
static_assert(offsetof(RenderFSEffect, sNoise) == 0x1c20, "RenderFSEffect::sNoise offset mismatch");
static_assert(offsetof(RenderFSEffect, sBloom) == 0x1c34, "RenderFSEffect::sBloom offset mismatch");
static_assert(offsetof(RenderFSEffect, sFeedback) == 0x1c40, "RenderFSEffect::sFeedback offset mismatch");
static_assert(offsetof(RenderFSEffect, sWater) == 0x1c64, "RenderFSEffect::sWater offset mismatch");
static_assert(sizeof(RenderFSEffect) == 0x1c78, "RenderFSEffect size mismatch");

} // namespace cdc

// 0xc08a in PDB / size: 0x10 (16 bytes)
struct HintSystemStruct {
    /* 0x000 */ uint8_t flags;
    /* 0x001 */ uint8_t stringNumber;
    /* 0x002 */ uint8_t pad002[2];
    /* 0x004 */ int hintNumber;
    /* 0x008 */ float fadeTimer;
    /* 0x00c */ int spawningUnitID;
};
static_assert(offsetof(HintSystemStruct, hintNumber) == 0x04, "HintSystemStruct::hintNumber offset mismatch");
static_assert(offsetof(HintSystemStruct, fadeTimer) == 0x08, "HintSystemStruct::fadeTimer offset mismatch");
static_assert(offsetof(HintSystemStruct, spawningUnitID) == 0x0c, "HintSystemStruct::spawningUnitID offset mismatch");
static_assert(sizeof(HintSystemStruct) == 0x10, "HintSystemStruct size mismatch");

// 0xc09b in PDB / size: 0x14 (20 bytes)
struct EventSound {
    /* 0x000 */ unsigned int sound;
    /* 0x004 */ unsigned int eventhandle;
    /* 0x008 */ int streamUnitID;
    /* 0x00c */ Instance* instance;
    /* 0x010 */ int instanceID;
};
static_assert(sizeof(EventSound) == 0x14, "EventSound size mismatch");

// 0xc095 in PDB / size: 0x24 (36 bytes)
struct _WaterLevelProcess {
    /* 0x000 */ int flags;
    /* 0x004 */ TerrainGroup* terrainGroup;
    /* 0x008 */ StreamUnit* streamUnit;
    /* 0x00c */ float oldWaterZ;
    /* 0x010 */ float oldGlobalOffset;
    /* 0x014 */ float zValueFrom;
    /* 0x018 */ float zValueTo;
    /* 0x01c */ float maxSteps;
    /* 0x020 */ float curStep;
};
static_assert(sizeof(_WaterLevelProcess) == 0x24, "_WaterLevelProcess size mismatch");

// 0xc099 in PDB (debug size 0xb0 with short name[128]; retail release strips name -> size 0x30)
struct EventSoundStream {
    /* 0x000 */ cdc::Vector3 position;
    /* 0x010 */ MultiplexStream* soundstream;
    /* 0x014 */ int eventhandle;
    /* 0x018 */ int streamUnitID;
    /* 0x01c */ int maxVolume;
    /* 0x020 */ int minVolDist;
    /* 0x024 */ bool usePosition;
    /* 0x025 */ uint8_t pad025[3];
    /* 0x028 */ float timeToDie;
    /* 0x02c */ uint32_t pad02c;
};
static_assert(offsetof(EventSoundStream, soundstream) == 0x10, "EventSoundStream::soundstream offset mismatch");
static_assert(offsetof(EventSoundStream, usePosition) == 0x24, "EventSoundStream::usePosition offset mismatch");
static_assert(offsetof(EventSoundStream, timeToDie) == 0x28, "EventSoundStream::timeToDie offset mismatch");
static_assert(sizeof(EventSoundStream) == 0x30, "EventSoundStream retail size mismatch");

// 0x82ab in PDB ("GlobalData") / size: 0x750 (1872 bytes)
// Interface block passed to loaded level event modules (EventMain).
struct EventGlobalData {
    /* 0x000 */ cdc::Matrix matrix0;
    /* 0x040 */ cdc::Matrix matrix1;
    /* 0x080 */ cdc::Vector3 vector0;
    /* 0x090 */ cdc::Vector3 vector1;
    /* 0x0a0 */ cdc::Vector3 vector2;
    /* 0x0b0 */ cdc::Vector3 vector3;
    /* 0x0c0 */ cdc::Euler rotation0;
    /* 0x0d0 */ cdc::Euler rotation1;
    /* 0x0e0 */ unsigned int versionNumber;
    /* 0x0e4 */ Camera* camera;
    /* 0x0e8 */ uint32_t* eventVars;
    /* 0x0ec */ void* funcs[407];
};
static_assert(offsetof(EventGlobalData, versionNumber) == 0x0e0, "EventGlobalData::versionNumber offset mismatch");
static_assert(offsetof(EventGlobalData, eventVars) == 0x0e8, "EventGlobalData::eventVars offset mismatch");
static_assert(offsetof(EventGlobalData, funcs) == 0x0ec, "EventGlobalData::funcs offset mismatch");
static_assert(sizeof(EventGlobalData) == 0x750, "EventGlobalData size mismatch");

// Globals defined in event.cpp
extern HintSystemStruct gHintSystem;                    // 0x010761d0 (PDB: 0x01076a10)
extern EventSound EventSounds[64];                      // 0x010761e0 (PDB: 0x01078a20)
extern char targetambientstreamname[64];                // 0x010766e0 (PDB: 0x01078f20)
extern char warpDestinationUnit[64];                    // 0x01076720 (PDB: 0x01078f60)
extern char warpUnit[64];                               // 0x01076760 (PDB: 0x01078fa0)
extern char ambientsavedstreamname[64];                 // 0x010767a0 (PDB: 0x01078fe0)
extern char ambientstreamname[64];                      // 0x010767e0 (PDB: 0x01079020)
extern int streamfadespeed;                             // 0x01076820 (PDB: 0x01079060)
extern char gMusicName[32];                             // 0x01076824 (PDB: 0x01079064)
extern int gHack;                                       // 0x0107684c (PDB: 0x01079180)
extern bool gSkipCinematic;                             // 0x01076850 (PDB: 0x01079184)
extern MultiplexStream* ambientstream;                  // 0x01076854 (PDB: 0x01079188)
extern int WaterInUse;                                  // 0x01076858 (PDB: 0x0107918c)
extern _WaterLevelProcess WaterLevelArray[2];           // 0x01076860 (PDB: 0x01079190)
extern int streammode;                                  // 0x010768a8 (PDB: 0x010791d8)
extern bool gDebugEnableKeyPad;                         // 0x010768ac (PDB: 0x010791dc)
extern bool bMoviePlaying;                              // 0x010768ad (PDB: 0x010791dd)
extern int eventHackyPaletteGroup;                      // 0x010768b0 (PDB: 0x010761e0)
extern int eventHackyPaletteParam;                      // 0x010768b4 (PDB: 0x010761e4)
extern uint32_t* g_eventVariables;                      // 0x010769a8
extern EventSoundStream EventSoundStreams[8];           // 0x01077010 (PDB: 0x01079940)
extern float streamfadeval;                             // 0x00f14520 (PDB: 0x00f16604)
extern uint16_t eventhandleCounter;                     // 0x00f14524 (PDB: 0x00f16608)
extern uint8_t currentSoundStreamEventHandle;           // 0x00f14528 (PDB: 0x00f1660c)
extern const char* prefixes[5];                         // 0x00f14554 (PDB: 0x00f16638)
extern int lastPlaying;                                 // 0x00f14568 (PDB: 0x00f1664c)

// Trackstream & Load wrappers
// 0x0042bd00 (PDB: 0x0042cae0)
void TRACKSTREAM_SetNextStreamSequence(const char* name);
// 0x0042bd10 (PDB: 0x0042caf0)
bool TRACKSTREAM_IsStreamSequence(const char* name);
// 0x0042bd20 (PDB: 0x0042cb00)
bool TRACKSTREAM_IsNextUnit(const char* name);
// 0x0042bd30 (PDB: 0x0042cb10)
int AreAnyLoadsPending();

// Hint system
// 0x0042bd40 (PDB: 0x0042cb20)
void HINT_StartHint(int p0, int p1, int p2, int p3);
// 0x0042bdc0 (PDB: 0x0042cba0)
void HINT_StartImportantHint(int p0, int p1, int p2, int p3);
// 0x0042be20 (PDB: 0x0042cc00)
void HINT_StartModalHint(int p0, int p1, int p2, int p3);
// 0x0042be80 (PDB: 0x0042cc60)
void HINT_StartQueryHint(int p0, int p1, int p2, int p3);
// 0x0042bee0 (PDB: 0x0042ccc0)
void HINT_KillSpecificHint(int p0, int p1, int p2, int p3);
// 0x0042bf30 (PDB: 0x0042cd10)
int HINT_GetCurrentHint();
// 0x0042bf40 (PDB: 0x0042cd20)
int HINT_GetQueryHintResult(int p0, int p1, int p2, int p3);
// 0x0042bf90 (PDB: 0x0042cd70)
bool HINT_CheckCurrentHint(int p0, int p1, int p2, int p3);

// Event initialization & main process
// 0x0042c010 (PDB: 0x0042cdf0)
void EVENT_Init();
// 0x0042ff40 (PDB: 0x00430fd0)
void EVENT_Process();
// 0x0042d540 (PDB: 0x0042e3e0)
void EVENT_ProcessUnitEventVariableStorage(StreamUnit* unit);

// Sound groups, dynamic SFX & sound streams
// 0x0042c070 (PDB: 0x0042cf80)
void EVENT_SoundGroupSetVolume(int group, int volume, int timeMs);
// 0x0042c0a0 (PDB: 0x0042cfb0)
void EVENT_SoundGroupSetPitch(int group, int pitch, int timeMs);
// 0x0042c0d0 (PDB: 0x0042cfe0)
void EVENT_SoundGroupChangeVolume(int group, int volume, int timeMs);
// 0x0042c100 (PDB: 0x0042d010)
void EVENT_SoundGroupChangePitch(int group, int pitch, int timeMs);
// 0x0042c130 (PDB: 0x0042d040)
EventSound* EVENT_NewSound();
// 0x0042c180 (PDB: 0x0042d090)
void EVENT_ProcessSounds();
// 0x0042c250 (PDB: 0x0042d160)
unsigned int EVENT_CreateSound(unsigned int soundID, int streamUnitID);
// 0x0042c290 (PDB: 0x0042d400+ / 0x00430c80)
void EVENT_PlaySound(unsigned int handle, Instance* instance);
// 0x0042c300 (PDB: 0x00430cf0)
void EVENT_StopSound(unsigned int handle);
// 0x0042c350 (PDB: 0x00430d40)
int EVENT_IsSoundPlaying(unsigned int handle);
// 0x0042c390 (PDB: 0x0042d1a0)
EventSoundStream* _Impl_FindSoundStream(int handle);
// 0x0042c3d0 (PDB: 0x0042d230)
int EVENT_CreateSoundStreamWithPriority(const char* name, int streamUnitID, int8_t priority, int8_t blockingID);
// 0x0042c520 (PDB: 0x0042d3a0)
int EVENT_CreateSoundStream(const char* name, int streamUnitID);
// 0x0042c540 (PDB: 0x0042d3c0)
int EVENT_DumpSoundStream(int handle);
// 0x0042c580 (PDB: 0x0042d400)
void EVENT_PlaySoundStream(int handle);
// 0x0042c5a0 (PDB: 0x0042d420)
void EVENT_PositionSoundStream(int handle, cdc::Vector3* pos, int maxVol, int minVolDist);
// 0x0042c5f0 (PDB: 0x0042d470)
const char* EVENT_GetSoundStreamName(int handle);
// 0x0042c600 (PDB: 0x0042d490)
int EVENT_AnySoundStreamPlaying();
// 0x0042c620 (PDB: 0x0042d4b0)
int EVENT_IsSoundStreamPlaying(int handle);
// 0x0042c650 (PDB: 0x0042d4e0)
bool EVENT_IsCinematicActuallyPlaying(int handle);
// 0x0042c690 (PDB: 0x0042d520)
int EVENT_IsSoundStreamPastPosition(int handle, int pos);
// 0x0042c710 (PDB: 0x0042d7c0)
int EVENT_IsSoundStreamCueing(int handle);
int EVENT_IsCinematicCueing(int handle);
// 0x0042c730 (PDB: 0x0042d5a0)
void EVENT_SoundStreamForceSubtitle(int handle, bool force);
// 0x0042c760 (PDB: 0x0042d5d0)
void EVENT_CinematicForceSubtitle(bool force);
// 0x0042fcd0 (PDB: 0x00430d80)
void EVENT_ProcessSoundStreams();
// 0x0042f6f0 (PDB: 0x00430670)
MultiplexStream* EVENT_FindMultiplexStream(int handle);

// Cinematics
// 0x0042c790 (PDB: 0x0042d600)
int EVENT_StartBlockingCine(const char* name, bool flag);
// 0x0042c7a0 (PDB: 0x0042d610)
int EVENT_StartAmbientCine(const char* name, bool flag);
// 0x0042c7b0 (PDB: 0x0042d620)
int EVENT_StopCine(const char* name);
// 0x0042c7c0 (PDB: 0x0042d630)
int EVENT_StopAllCine();
// 0x0042c7d0 (PDB: 0x0042d640)
int EVENT_PreloadCine(const char* name);
// 0x0042c7e0 (PDB: 0x0042d650)
int EVENT_CreateCinematic(const char* name, int streamUnitID);
// 0x0042c8a0 (PDB: 0x0042d720)
int EVENT_IsCinematicPlaying(int handle);
// 0x0042c8d0 (PDB: 0x0042d750)
void EVENT_PlayCinematic(int handle);
// 0x0042c8f0 (PDB: 0x0042d770)
void EVENT_StopSoundStream(int handle);
void EVENT_StopCinematic(int handle);
// 0x0042c940 (PDB: 0x0042d7e0)
void EVENT_SetCinematicPosition(Instance* instance, int streamUnitID, int introUniqueID, float* offsetAndRot);
// 0x0042ca90 (PDB: 0x0042d930)
void EVENT_DetachActorFromCineSpline(const char* name, Instance* instance);
// 0x0042caa0 (PDB: 0x0042d940)
float GetCinematicTotalMediaTime(int handle);
// 0x0042cad0 (PDB: 0x0042d970)
float GetCinematicMediaTime(int handle);
// 0x0042edf0 (PDB: 0x0042fd30)
void EVENT_SkipCinematic();
// 0x0042f6c0 (PDB: 0x00430640)
int EVENT_IsCinePlaying(const char* name);
// 0x0042f6e0 (PDB: 0x00430660)
int EVENT_IsBlockingCinePlaying();

// Spawners
// 0x0042cc00 (PDB: 0x0042daa0)
void EVENT_SpawnMeatTurretGround(const char* objectName, int streamUnitID, int pmarkerID, int* outID);
// 0x0042cce0 (PDB: 0x0042db80)
bool EVENT_SpawnEnemyIsDead(int instanceID);
// 0x0042cef0 (PDB: 0x0042dd90)
void EVENT_SpawnHelicopter(Instance* splineInst, void* spawnData);
// 0x0042cfc0 (PDB: 0x0042de60)
void EVENT_SpawnBiker(Instance* splineInst, void* spawnData);
// 0x0042cff0 (PDB: 0x0042de90)
void EVENT_SpawnJeep(Instance* splineInst, void* spawnData, int* outGunnerID);
// 0x0042fe60 (PDB: 0x00430ef0)
void EVENT_SpawnMeatTurret(Instance* hostInst, void* spawnData, int* outID);

// Ambient, Music, Water, Streaming & Triggers
// 0x0042d060 (PDB: 0x0042df00)
void EVENT_PlayAmbient(const char* name, int fadeTime);
// 0x0042d1b0 (PDB: 0x0042e050)
void EVENT_AmbientUpdate();
// 0x0042d320 (PDB: 0x0042e1c0)
void EVENT_DumpAmbient();
// 0x0042d390 (PDB: 0x0042e230)
void EVENT_ProcessMovingWater();
// 0x0042d880 (PDB: 0x0042e7c0)
void EVENT_StartWaterMove(TerrainGroup* terrainGroup, StreamUnit* streamUnit, int zValueTo, int maxSteps);
// 0x0042dbc0 (PDB: 0x0042eb00)
void EVENT_RelocateMovingWater(StreamUnit* unit, const cdc::Vector3& offset);
// 0x0042dc40 (PDB: 0x0042eb80)
void EVENT_CallTrigger(int unitID, int triggerID);
// 0x0042dc80 (PDB: 0x0042ebc0)
unsigned int EVENT_IsTriggerActive(int unitID, int triggerID);
// 0x0042e630 (PDB: 0x0042f570)
void EVENT_RestartMusic();
// 0x0042e670 (PDB: 0x0042f5b0)
void EVENT_SetMusic(const char* name);
// 0x0042e6d0 (PDB: 0x0042f610)
const char* EVENT_GetMusic();
// 0x0042e6e0 (PDB: 0x0042f620)
void EVENT_LoadMusic(int slot, const char* name, int fadeOut, int fadeIn);
// 0x0042e750 (PDB: 0x0042f690)
void EVENT_CueMusic(int slot, const char* name, int fade);
// 0x0042e7a0 (PDB: 0x0042f6e0)
void EVENT_SetTimeAdjustment(int percent, int duration);
// 0x0042e7e0 (PDB: 0x0042f720)
void EVENT_LoadLevel(const char* name);
// 0x0042e7f0 (PDB: 0x0042f730)
void EVENT_SetWarpUnit(const char* name);
// 0x0042e810 (PDB: 0x0042f750)
void EVENT_SetWarpDestinationUnit(const char* name);
// 0x0042e830 (PDB: 0x0042f770)
void EVENT_LoadWarpUnit();
// 0x0042e840 (PDB: 0x0042f780)
void EVENT_LoadWarpDestinationUnit();
// 0x0042e850 (PDB: 0x0042f790)
void EVENT_SetWarpUnitNoDump();
// 0x0042e870 (PDB: 0x0042f7b0)
void EVENT_ResetWarpUnitNoDump();
// 0x0042e890 (PDB: 0x0042f7d0)
void EVENT_SetWarpDestinationUnitNoDump();
// 0x0042e8b0 (PDB: 0x0042f7f0)
void EVENT_ResetWarpDestinationUnitNoDump();
// 0x0042e8d0 (PDB: 0x0042f810)
void EVENT_LoadAdjacentUnit(const char* name);
// 0x0042e900 (PDB: 0x0042f840)
void EVENT_ResetAdjacentUnit(const char* name);
// 0x0042e920 (PDB: 0x0042f860)
bool EVENT_IsAdjacentUnitLoaded(const char* name);
// 0x0042e940 (PDB: 0x0042f880)
void EVENT_MoveToUnit(const char* name);

// Terrain, BGInstance, Instance & Spline helpers
// 0x0042d530 (PDB: 0x0042e3d0)
void EVENT_InstanceSplineSet(Instance* instance, int frame);
void EVENT_InstanceSetFrame(Instance* instance, int frame);
// 0x0042d5b0 (PDB: 0x0042e450)
void EVENT_LinkInstanceToBSP(Instance* instance);
// 0x0042d610 (PDB: 0x0042e4b0)
void EVENT_TextureMorph(TerrainGroup* terrainGroup, int enable, int speed);
// 0x0042d6a0 (PDB: 0x0042e540)
void EVENT_HideTerrainGroup(TerrainGroup* terrainGroup, int hide);
// 0x0042d6c0 (PDB: 0x0042e560)
void EVENT_NoCollideTerrainGroup(TerrainGroup* terrainGroup, int disable);
// 0x0042d6e0 (PDB: 0x0042e580)
void EVENT_NoDrawTerrainGroup(TerrainGroup* terrainGroup, int disable);
// 0x0042d7c0 (PDB: 0x0042e700)
void EVENT_ClearAlarm(Instance* instance, unsigned int section, unsigned int mask);
// 0x0042d7f0 (PDB: 0x0042e730)
void EVENT_SetAlarm(Instance* instance, unsigned int section, unsigned int mask);
// 0x0042d920 (PDB: 0x0042e860)
int EVENT_LinkToParent(BaseInstance* child, int parentID, int node);
// 0x0042d9a0 (PDB: 0x0042e8e0)
int EVENT_DynamicLinkToParent(BaseInstance* child, int parentID, int node);
// 0x0042da00 (PDB: 0x0042e940)
int EVENT_BGLinkToParent(BGInstance* child, int parentID, int node);
// 0x0042da40 (PDB: 0x0042e980)
int EVENT_BGDynamicLinkToParent(BGInstance* child, int parentID, int node);
// 0x0042daf0 (PDB: 0x0042ea30)
int EVENT_AttachStartSound(SoundInstanceData* unused, unsigned int unused2, int instanceID, int data);
// 0x0042db40 (PDB: 0x0042ea80)
int EVENT_AttachEndSound(SoundInstanceData* unused, unsigned int unused2, int instanceID, int data);
// 0x0042db90 (PDB: 0x0042ead0)
void EVENT_SetScale(Instance* instance, int xPercent, int yPercent, int zPercent);
// 0x0042dcc0 (PDB: 0x0042ec00)
void EVENT_BgInstanceSetDirection(BGInstance* bgInstance, int dir);
// 0x0042dcf0 (PDB: 0x0042ec30)
void EVENT_BgInstanceSetFrame(BGInstance* bgInstance, int frame);
// 0x0042dd00 (PDB: 0x0042ec40)
unsigned int EVENT_BgInstanceGetMaxFrames(BGInstance* bgInstance);
// 0x0042dd20 (PDB: 0x0042ec60)
void EVENT_BgInstanceSetMode(BGInstance* bgInstance, int mode);
// 0x0042de60 (PDB: 0x0042eda0)
void EVENT_BgInstanceStart(BGInstance* bgInstance, int start);
// 0x0042de90 (PDB: 0x0042edd0)
void EVENT_BgInstancePlayTo(BGInstance* bgInstance, int frame);
// 0x0042df10 (PDB: 0x0042ee50)
void EVENT_BgInstancePlayToForceDirection(BGInstance* bgInstance, int frame, int dir);
// 0x0042dfb0 (PDB: 0x0042eef0)
void EVENT_BgInstanceSetClip(BGInstance* bgInstance, int beg, int end);
// 0x0042dff0 (PDB: 0x0042ef30)
BGInstance* EVENT_FindBgInstance(Terrain* terrain, unsigned int id);
// 0x0042e1c0 (PDB: 0x0042f100)
void EVENT_InstanceSetPiece(Instance* instance, int data);
// 0x0042e1e0 (PDB: 0x0042f120)
void EVENT_AttackWaveSetPiece(Level* level, unsigned int waveID, int data);
// 0x0042e200 (PDB: 0x0042f140)
void EVENT_InstanceSetDirection(Instance* instance, int dir);
// 0x0042e240 (PDB: 0x0042f180)
unsigned int EVENT_InstanceGetMaxFrames(Instance* instance);
// 0x0042e260 (PDB: 0x0042f1a0)
void EVENT_InstanceSetMode(Instance* instance, int mode);
// 0x0042e370 (PDB: 0x0042f2b0)
void EVENT_InstanceStart(Instance* instance, int start);
// 0x0042e3b0 (PDB: 0x0042f2f0)
void EVENT_InstancePlayTo(Instance* instance, int frame);
// 0x0042e470 (PDB: 0x0042f3b0)
void EVENT_InstancePlayToForceDirection(Instance* instance, int frame, int dir);
// 0x0042e520 (PDB: 0x0042f460)
void EVENT_InstanceSetClip(Instance* instance, int beg, int end);
// 0x0042ee90 (PDB: 0x0042fdd0)
VMObject* EVENT_FindVMObject(Instance* instance, int uniqueID);
// 0x0042eed0 (PDB: 0x0042fe10)
int EVENT_GetVMObjectIndex(VMObject* vmo);
// 0x0042f640 (PDB: 0x004305c0)
int EVENT_G2EmulationInstanceEventAnimPlaying(Instance* instance, int section);
// 0x0042fc00 (PDB: 0x00430b80)
void EVENT_HideUnhideDrawGroup(Instance* instance, int group, int hide);

// Goals, UI, Input, Camera, Sun, PostFilterFX, Player & Costumes
// 0x0042e040 (PDB: 0x0042ef80)
int EVENT_InputActionOn(int action);
// 0x0042e060 (PDB: 0x0042efa0)
int EVENT_InputActionPressed(int action);
// 0x0042e080 (PDB: 0x0042efc0)
int EVENT_DebugInputActionOn(int action);
// 0x0042e0b0 (PDB: 0x0042eff0)
int EVENT_DebugInputActionPressed(int action);
// 0x0042e0e0 (PDB: 0x0042f020)
int EVENT_InputActionImageIndex(int action);
// 0x0042e100 (PDB: 0x0042f040)
void EVENT_SetSunPosition(int rotDeg, int angleDeg);
// 0x0042e180 (PDB: 0x0042f0c0)
void EVENT_SetSunShadowIntensity(int intensity);
// 0x0042e190 (PDB: 0x0042f0d0)
void EVENT_MoveSunPosition(int unused, int targetDeg, int frames);
// 0x0042e560 (PDB: 0x0042f4a0)
void EVENT_SwitchPlayerCharacter(const char* name);
// 0x0042e5a0 (PDB: 0x0042f4e0)
void EVENT_RestorePlayerCharacter(const char* name);
// 0x0042ea40 (PDB: 0x0042f980)
void PopMsgDialogAndKillPlayer(void* param);
// 0x0042ea60 (PDB: 0x0042f9a0)
void EVENT_PostDialogKillPlayer(int stringId);
// 0x0042ea80..0x0042eba0 (PDB: 0x0042f9c0..0x0042fae0)
void EVENT_SetGoal(int textID);
void EVENT_SetSubGoal1(int textID);
void EVENT_SetSubGoal2(int textID);
void EVENT_SetSubGoal3(int textID);
void EVENT_SetSubGoal4(int textID);
void EVENT_SetSubGoal5(int textID);
void EVENT_SetSubGoal6(int textID);
void EVENT_SetSubGoal7(int textID);
void EVENT_SetSubGoal8(int textID);
void EVENT_SetSubGoal9(int textID);
// 0x0042ebc0 (PDB: 0x0042fb00)
void EVENT_TrackDialog(int stringId);
// 0x0042ebe0..0x0042ed00 (PDB: 0x0042fb20..0x0042fc40)
void EVENT_SetGoalCompleted(bool completed);
void EVENT_SetSubGoal1Completed(bool completed);
void EVENT_SetSubGoal2Completed(bool completed);
void EVENT_SetSubGoal3Completed(bool completed);
void EVENT_SetSubGoal4Completed(bool completed);
void EVENT_SetSubGoal5Completed(bool completed);
void EVENT_SetSubGoal6Completed(bool completed);
void EVENT_SetSubGoal7Completed(bool completed);
void EVENT_SetSubGoal8Completed(bool completed);
void EVENT_SetSubGoal9Completed(bool completed);
// 0x0042ed20 (PDB: 0x0042fc60)
void EVENT_OpenUIScreen(const char* name);
// 0x0042eda0 (PDB: 0x0042fce0)
void EVENT_SetMapRoomNumber(int room);
// 0x0042edc0 (PDB: 0x0042fd00)
void EVENT_PlayMovie(const char* name);
// 0x0042eee0 (PDB: 0x0042fe80)
void EVENT_ShowHudDrawGroup(int group);
// 0x0042ef00 (PDB: 0x0042fea0)
void EVENT_HideHudDrawGroup(int group);
// 0x0042ef20 (PDB: 0x00412a80)
int EVENT_NumBonusPackages(int unused);
// 0x0042ef30 (PDB: 0x00450380)
bool EVENT_BonusPackageJustPickedUp(int unused);
// 0x0042ef40 (PDB: 0x0042fec0)
void EVENT_SetPostFilterFXParam(int group, int param, int value);
// 0x0042f1f0 (PDB: 0x00430170)
void EVENT_SpecifyPostFilterFXPalette(int group, int param);
// 0x0042f210 (PDB: 0x00430190)
void EVENT_SetPostFilterFXPalette(int startIdx, int endIdx, int startVal, int endVal);
// 0x0042f460 (PDB: 0x004303e0)
void EVENT_SetPostFilterFXColorParam(int group, int r, int g, int b);
// 0x0042f510 (PDB: 0x00430490)
void EVENT_ResetPostFilterFX();
// 0x0042f530 (PDB: 0x004304b0)
void EVENT_ClearCameraStack();
// 0x0042f540 (PDB: 0x004304c0)
void EVENT_SignalAction(Signal* signal, Level* level, int action, int param);
// 0x0042da80 (PDB: 0x0042e9c0)
void EVENT_SetCameraProjDistance(int fovOrUnit, int frames);
// 0x0042d860 (PDB: 0x0042e7a0)
void EVENT_SetBendMode(int unused, int mode);
// 0x0042f670 (PDB: 0x004305f0)
void EVENT_NoBarks(int enable);
// 0x0042f6a0 (PDB: 0x00430620)
void EVENT_StartTimeTrialTimer(float value);
// 0x0042f6b0 (PDB: 0x00430630)
float EVENT_TimeTrialTime();
// 0x0042f710 (PDB: 0x00430690)
void EVENT_EnableBinocularsHUD(int enable);
// 0x0042f8d0 (PDB: 0x00430850)
void EVENT_WetDirtyCommand(int cmd, int unused);
// 0x0042f910 (PDB: 0x00430890)
void EVENT_DoDamageWithType(int damage, int hitType);
// 0x0042f960 (PDB: 0x004308e0)
void EVENT_Reward(int tier);
// 0x0042f980 (PDB: 0x00430900)
void EVENT_UIFadeGroupTrigger(int group);
// 0x0042f9d0 (PDB: 0x00430950)
int EVENT_QueryPlayerEvent(int bit);
// 0x0042fa00 (PDB: 0x00430980)
int EVENT_QueryPlayerEventHistory(int bit);
// 0x0042fa30 (PDB: 0x004309b0)
int EVENT_PlayerBulletHitPosVsIntroSphereCheck(int radius, int introPtrOrID);
// 0x0042faa0 (PDB: 0x00430a20)
void EVENT_PlayerCopyToBackupInventory();
// 0x0042fb30 (PDB: 0x00430ab0)
void EVENT_PlayerCopyFromBackupInventory();
// 0x0042fc30 (PDB: 0x00430bb0)
void EVENT_PlayerEnableControl();
// 0x0042fc40 (PDB: 0x00430bc0)
void EVENT_PlayerDisableControl();
// 0x0042fc50 (PDB: 0x00430bd0)
void EVENT_PlayerEnableDeathScream(bool enable);
// 0x0042fc70 (PDB: 0x00430bf0)
int EVENT_PlayerStateID();
// 0x0042fc80 (PDB: 0x00430c00)
bool EVENT_PlayerInDeathState();
// 0x0042fca0 (PDB: 0x00430c20)
bool EVENT_IsReplayingLevel();
// 0x0042fcc0 (PDB: 0x00430c40)
void EVENT_InSuperActionCine(bool inCine);

// Float comparisons, Math, Queries, Forces & Geometry
// 0x0042d700..0x0042d7a0 (PDB: 0x0042e5a0..0x0042e640)
int EVENT_FP_GreaterThan(float a, float b);
int EVENT_FP_LessThan(float a, float b);
int EVENT_FP_GreaterEqual(float a, float b);
int EVENT_FP_LessEqual(float a, float b);
int EVENT_FP_Equal(float a, float b);
int EVENT_FP_NotEqual(float a, float b);
// 0x0042d820 (PDB: 0x0042e760)
int EVENT_Random(int minVal, int maxVal);
// 0x0042f730 (PDB: 0x004306b0)
bool EVENT_GetPMarkerPos(cdc::Vector3* outPos, int streamUnitID, int pmarkerID);
// 0x0042f770 (PDB: 0x004306f0)
int PlayerVsPlane(Instance* instance, int angleDeg);
// 0x0042f7f0 (PDB: 0x00430770)
int EVENT_Sqrt(int value);
// 0x0042f800 (PDB: 0x00430780)
int EVENT_Dist3(cdc::Vector3* a, cdc::Vector3* b);
// 0x0042f860 (PDB: 0x004307e0)
int EVENT_GetDistancePPToPP(Instance* a, Instance* b);
// 0x0042f8c0 (PDB: 0x00430840)
int EVENT_FP_to_Int32(float value);
// 0x0042f990 (PDB: 0x00430910)
int EVENT_GetInstanceZRotation(Instance* instance);
// 0x0042ee00 (PDB: 0x0042fd40)
void EVENT_RigidBodyImpulseExplosion(Instance* instance, int radius, int impulse);
// 0x0042ee30 (PDB: 0x0042fd70)
void EVENT_RigidBodyThrow(Instance* instance, int speed);
// 0x0042f520 (PDB: 0x004304a0)
int EVENT_RigidBodyQuery(Instance* instance, unsigned int query, unsigned int data);
// 0x0042ffa0 (PDB: 0x00431230)
int EVENT_SegmentVsSegmentSphereCheck(int args[]);
// 0x00430060 (PDB: 0x004312f0)
int EVENT_SegmentVsSegmentBoxCheck(int args[]);
// 0x004302b0 (PDB: 0x00431540)
void EVENT_GetPosFromModelMarker(cdc::Vector3* outPos, Instance* instance, int markerID);
// 0x00430300 (PDB: 0x00431590)
void EVENT_ApplyForceFromUnitMarker(Instance* instance, Intro* markerIntro, int magnitude);
// 0x00430350 (PDB: 0x004315e0)
void EVENT_ApplyForceFromModelMarker(Instance* instance, int markerID, int magnitude);
// 0x004303a0 (PDB: 0x00431630)
void EVENT_ApplyTorqueFromUnitMarker(Instance* instance, Intro* markerIntro, int magnitude);
// 0x004303f0 (PDB: 0x00431680)
void EVENT_ApplyTorqueFromModelMarker(Instance* instance, int markerID, int magnitude);
// 0x00430440 (PDB: 0x004316d0)
void EVENT_ApplyForceFromUnitMarkerToModelMarker(Instance* instance, Intro* markerIntro, int magnitude, int targetMarkerID);
// 0x004304c0 (PDB: 0x00431750)
void EVENT_ApplyForceFromModelMarkerToModelMarker(Instance* instance, int dirMarkerID, int magnitude, int targetMarkerID);
// 0x00430540 (PDB: 0x004317d0)
void EVENT_ApplyImpulseFromUnitMarker(Instance* instance, Intro* markerIntro, int magnitude);
// 0x00430590 (PDB: 0x00431820)
void EVENT_ApplyImpulseFromModelMarker(Instance* instance, int markerID, int magnitude);
// 0x004305e0 (PDB: 0x00431870)
void EVENT_ApplyImpulseFromUnitMarkerToModelMarker(Instance* instance, Intro* markerIntro, int magnitude, int targetMarkerID);
// 0x00430660 (PDB: 0x004318f0)
void EVENT_ApplyImpulseFromModelMarkerToModelMarker(Instance* instance, int dirMarkerID, int magnitude, int targetMarkerID);
// 0x004306e0 (PDB: 0x00431970)
void EVENT_AtomApplyForceFromUnitMarker(Instance* instance, int atomIdx, Intro* markerIntro, int magnitude);
// 0x00430760 (PDB: 0x004319f0)
void EVENT_AtomApplyForceFromModelMarker(Instance* instance, int atomIdx, int markerID, int magnitude);
// 0x004307e0 (PDB: 0x00431a70)
void EVENT_AtomApplyTorqueFromUnitMarker(Instance* instance, int atomIdx, Intro* markerIntro, int magnitude);
// 0x00430860 (PDB: 0x00431af0)
void EVENT_AtomApplyTorqueFromModelMarker(Instance* instance, int atomIdx, int markerID, int magnitude);
// 0x004308e0 (PDB: 0x00431b70)
void EVENT_AtomApplyForceFromUnitMarkerToModelMarker(int args[]);
// 0x00430990 (PDB: 0x00431c20)
void EVENT_AtomApplyForceFromModelMarkerToModelMarker(int args[]);
// 0x00430a40 (PDB: 0x00431cd0)
void EVENT_AtomApplyImpulseFromUnitMarker(Instance* instance, int atomIdx, Intro* markerIntro, int magnitude);
// 0x00430ac0 (PDB: 0x00431d50)
void EVENT_AtomApplyImpulseFromModelMarker(Instance* instance, int atomIdx, int markerID, int magnitude);
// 0x00430b40 (PDB: 0x00431dd0)
void EVENT_AtomApplyImpulseFromUnitMarkerToModelMarker(int args[]);
// 0x00430bf0 (PDB: 0x00431e80)
void EVENT_AtomApplyImpulseFromModelMarkerToModelMarker(int args[]);
// 0x00430ca0 (PDB: 0x00431f30)
void EVENT_ApplyCentralForceTowardsModelMarker(int args[]);
// 0x00430d80 (PDB: 0x00432010)
int EVENT_SegmentVsModelmarkerSphereCheck(int args[]);
// 0x00430e20 (PDB: 0x004320b0)
int EVENT_segmentVsModelmarkerBoxCheck(int args[]);
// 0x00430f60 (PDB: 0x004321f0)
int EVENT_GetDistanceMMToMM(int args[]);
// 0x00431010 (PDB: 0x004322a0)
int EVENT_GetDistancePPToMM(Instance* a, Instance* b, int markerID);
int EVENT_GetDistancePPiToMM(Intro* a, Instance* b, int markerID);
// 0x00431090 (PDB: 0x00432320)
int EVENT_GetRelativeZRotFromInstanceToInstance(Instance* from, Instance* to);
// 0x004311c0 (PDB: 0x00432450)
int EVENT_GetRelativeXRotFromInstanceToInstance(Instance* from, Instance* to);

// Retail ICF / debug no-ops (0x004702f0 in PDB)
void EVENT_Dummy();
void EVENT_DisplayString(const char* str, int time);
void EVENT_DisplayStringXY(const char* str, int x, int y, int time);
void EVENT_Trace(const char* str, int p1);
void EVENT_GUILineTrace(unsigned int a, unsigned int b);
void EVENT_GUIVarTrace(unsigned int a, unsigned int b);
void EVENT_GUIBlockTrace(unsigned int a, unsigned int b, unsigned int c, unsigned int d);
void EVENT_AddArtifact(int artifact);
void EVENT_RigidBodyReset();
void EVENT_RigidBodyThrowRandom();
void EVENT_PrintScalarExpression(int a, int b);
void EVENT_TestCommand1(Instance* inst, int a);
void EVENT_TestCommand2(Instance* a, Instance* b);

#endif // GAME_EVENT_H
