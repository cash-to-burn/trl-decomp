#pragma once

#ifndef GAME_CDCCINE_H
#define GAME_CDCCINE_H

#include "cdc/runtime/cdcCine/CineEntity.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

struct Camera;
struct GameTracker;
struct Instance;
struct Level;
class CinematicCineCommand;

namespace cdc {
class CineData;
class CineSplineInstance;
} // namespace cdc

// Size: 0x0c bytes (TI: 0xc2dc)
struct CineToStart {
    /* 0x00 */ cdc::CineData* pCineData;
    /* 0x04 */ bool blocking;
    /* 0x05 */ bool loopFlag;
    /* 0x08 */ int failCount;
};
static_assert(sizeof(CineToStart) == 0x0c, "CineToStart size mismatch");

extern bool g_cdcCineInitialized;             // 0x00f12810
extern bool g_cdcCinePaused;                  // 0x00f12811
extern bool g_cdcCineCameraShakeEnabled;      // 0x00f12812
extern bool g_syncToCinematic;                // 0x00f12813
extern char g_currentCinematicName[52];       // 0x00f12818
extern int g_preloadedCinematicUnit;          // 0x00f1284c
extern float g_currentCinematicTotalTime;     // 0x00f12850
extern bool g_cineTriggerActive;              // 0x00f12854
extern int g_cineTriggerUnitID;               // 0x00f12858
extern int g_cineTriggerID;                   // 0x00f1285c
extern cdc::Array<CineToStart> g_cinesToStart; // 0x01035564
extern float g_prevCinematicTime;             // 0x01035570
extern bool g_usingCineCamera;                // 0x01035574

// 0x0041e550 (PDB: 0x0041d520)
void CDCCine_Init();
// 0x0041dc10 (PDB: 0x0041cbe0)
void CDCCine_DeInit();
// 0x0041dc20 (PDB: 0x0041cbf0)
bool CDCCinePaused();
// 0x0041dc30 (PDB: 0x0041cc00)
void SetSyncToCinematic(bool sync);
// 0x004702f0 (PDB: 0x004702f0)
void GAMELOOP_MainLoop_CDCCine();
// 0x0041dc40 (PDB: 0x0041cc10)
void CAMERA_CDCCineProcess(Camera* camera);

// 0x0041dd50 (PDB: 0x0041cd20)
void HideActor(int introUniqueID, bool hide);
// 0x0041dda0 (PDB: 0x0041cd70)
void DisplayString(const char* str, int time);
// 0x0041ddb0 (PDB: 0x0041cd80)
void CDCCine_Animate(Instance* instance, int mode, int animID, int startFrame, int fadeFrames, int section);
// 0x0041de20 (PDB: 0x0041cdf0)
void CDCCine_UpdateInstanceAnimationSpeed(Instance* instance, const cdc::Vector3& vel);
// 0x0041ded0 (PDB: 0x0041cea0)
void CDCCine_Sound(Instance* instance, int mode, int id);
// 0x0041df20 (PDB: 0x0041cef0)
void CDCCine_Sound2D(int mode, int id);
// 0x0041df40 (PDB: 0x0041cf10)
void CDCCine_CallTrigger(int unitID, int triggerID);
// 0x0041dfb0 (PDB: 0x0041cf80)
void CDCCine_CallCineTrigger(int unitID, const char* cineName);
// 0x0041e010 (PDB: 0x0041cfe0)
bool CDCCine_CineTriggerFinished();
// 0x0041e050 (PDB: 0x0041d020)
void CDCCine_CameraShake(int shake, int scale, bool doPadShock);
// 0x0041e0a0 (PDB: 0x0041d070)
void CDCCine_CameraShakeRamp(int fadeIn, int sustain, int fadeOut, int scale, bool doPadShock);
// 0x0041e110 (PDB: 0x0041d0e0)
void CDCCine_CameraShakeStop();
// 0x0041e140 (PDB: 0x0041d110)
void SwitchToCineCamera();
// 0x0041e180 (PDB: 0x0041d150)
void RestoreFromCineCamera();

// 0x0041e1b0 (PDB: 0x0041d180)
void CDCCine_CreateCinematic(const char* cineName, int unitID, bool cameraControl, bool restorePositions, int endTriggerID);
// 0x0041e240 (PDB: 0x0041d210)
bool CDCCine_Preloading();
// 0x0041e260 (PDB: 0x0041d230)
int CDCCine_CinematicLoaded(const char* cineName);
// 0x0041e2b0 (PDB: 0x0041d280)
bool CDCCine_IsCinematicPlaying();
// 0x0041e2c0 (PDB: 0x0041d290)
void CDCCine_PlayCinematic();
// 0x0041e2e0 (PDB: 0x0041d2b0)
void CDCCine_StopCinematic();
// 0x004702f0 (PDB: 0x004702f0)
void CDCCine_ExitCinematic();
// 0x0041e300 (PDB: 0x0041d2d0)
void CDCCine_ResetCinematicHandle(int handle);

// 0x0041e320 (PDB: 0x0041d2f0)
int CDCCine_SkipBlockingCine();
// 0x0041e350 (PDB: 0x0041d320)
int CDCCine_StopCine(const char* name);
// 0x0041e390 (PDB: 0x0041d360)
int CDCCine_StopAllCine();
// 0x0041e400 (PDB: 0x0041d3d0)
void DisplayCineName(const char* cineName, float time);
// 0x0041e490 (PDB: 0x0041d460)
CineToStart* FindCineToStart(cdc::CineData* pCineData);
// 0x0041e4c0 (PDB: 0x0041d490)
bool CDCCine_IsBlockingCinePlaying();
// 0x0041e520 (PDB: 0x0041d4f0)
const char* CDCCine_GetBlockingCineName();

// 0x0041e580 (PDB: 0x0041d550)
void STREAM_FinishLoad_CDCCine(Level* level);
// 0x0041e600 (PDB: 0x0041d5d0)
void CDCCine_ProcessCineEntities(cdc::Array<cdc::CineSplineInstance*>* splines, float dt);
// 0x0041e650 (PDB: 0x0041d620)
void CDCCine_DetachActorFromCineSpline(const char* cineName, Instance* instance);
// 0x0041e710 (PDB: 0x0041d6e0)
void STREAM_DumpUnit_CDCCine(Level* level);
// 0x0041e820 (PDB: 0x0041d7f0)
void CDCCine_Relocate(Level* level, const cdc::Vector3& offset);

// 0x0041e940 (PDB: 0x0041d910)
const CinematicCineCommand* GetCinematicCineCommand(const cdc::CineData* pCineData, float startTime, float* pOutTime);
// 0x0041ea30 (PDB: 0x0041da00)
bool IncludesCinematicCineCommand(const char* cineName);
// 0x0041ea60 (PDB: 0x0041da30)
void CDCCine_Preload(const char* cineName);
// 0x0041eb00 (PDB: 0x0041dad0)
void CDCCine_IntroduceInstances(cdc::CineData* pCineData);
// 0x0041eb70 (PDB: 0x0041db40)
bool CDCCine_InstancesReady(cdc::CineData* pCineData, int* pMissingActorID);
// 0x0041ec10 (PDB: 0x0041dbe0)
int CDCCine_StartBlockingCine(const char* cineName, bool loopFlag);
// 0x0041ecd0 (PDB: 0x0041dca0)
int CDCCine_StartAmbientCine(const char* cineName, bool loopFlag);
// 0x0041ed70 (PDB: 0x0041dd40)
void CDCCine_StartCines();
// 0x0041ee90 (PDB: 0x0041de60)
void CDCCine_DetachActorFromAllCineSplines(Instance* instance);
// 0x0041efe0 (PDB: 0x0041dfb0)
void GAMELOOP_Process_CDCCine(GameTracker* gameTracker);
// 0x0041f220 (PDB: 0x0041e1f0)
bool CDCCine_IsCinePlaying(const char* cineName);

#endif // GAME_CDCCINE_H
