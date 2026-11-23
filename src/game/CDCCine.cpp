#include "game/CDCCine.h"
#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcCine/CineCommand.h"
#include "cdc/runtime/cdcCine/CineController.h"
#include "cdc/runtime/cdcCine/CineLoader.h"
#include "cdc/runtime/cdcCine/CineManager.h"
#include "cdc/runtime/cdcCine/CineSpline.h"
#include "cdc/runtime/cdcCine/CineSplineInstance.h"
#include "game/GameCineCommand.h"
#include "game/GameCineEntity.h"
#include "game/ResidentCinematic.h"
#include "game/Stream/stream.h"
#include "game/anim/anim.h"
#include "game/camera/camera.h"
#include "game/camera/cameravv.h"
#include "game/event.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/signal.h"
#include "game/state.h"
#include <cmath>
#include <cstdio>
#include <cstring>

extern Camera theCamera; // 0x010fc5a0

extern void DYNSFX_StartSfx(unsigned int id);                                           // 0x005c5530
extern void SFXPROG_StartEventInstanceSound(SoundInstanceData* data, unsigned int id);  // 0x005c8560
extern void SFXPROG_StopEventInstanceSound(SoundInstanceData* data, unsigned int id);   // 0x005c8690
extern void PADSHOCK_Shock1(int time, int volume);                                      // 0x0054fb90
extern void CAMERA_UpdateZoomGameValue(float projDist, float minProjDist);              // 0x004210f0

bool g_cdcCineInitialized = true;            // 0x00f12810
bool g_cdcCinePaused = false;                // 0x00f12811
bool g_cdcCineCameraShakeEnabled = true;     // 0x00f12812
bool g_syncToCinematic = false;              // 0x00f12813
static int s_currentCinematicHandle = 0;     // 0x00f12814
char g_currentCinematicName[52] = {};        // 0x00f12818
int g_preloadedCinematicUnit = 0;            // 0x00f1284c
float g_currentCinematicTotalTime = 0.0f;    // 0x00f12850
bool g_cineTriggerActive = false;            // 0x00f12854
int g_cineTriggerUnitID = 0;                 // 0x00f12858
int g_cineTriggerID = 0;                     // 0x00f1285c
static char s_displayCineBuf[68] = {};       // 0x01035520
cdc::Array<CineToStart> g_cinesToStart;      // 0x01035564
float g_prevCinematicTime = 0.0f;            // 0x01035570
bool g_usingCineCamera = false;              // 0x01035574

// 0x0041df70 (PDB: 0x0041cf40 / ?TriggerExists@@YA_NHH@Z)
static bool TriggerExists(int unitID, int /*triggerID*/)
{
    return STREAM_GetLevelWithID(unitID) != nullptr;
}

// 0x0041e550 (PDB: 0x0041d520 / ?CDCCine_Init@@YAXXZ)
void CDCCine_Init()
{
    if (cdc::CineManager::s_pInstance == nullptr) {
        cdc::CineManager::Create();
        RegisterGameCineCommands();
        RegisterGameCineEntities();
        g_cinesToStart.reserve(4);
    }
}

// 0x0041dc10 (PDB: 0x0041cbe0 / ?CDCCine_DeInit@@YAXXZ)
void CDCCine_DeInit()
{
    cdc::CineController::Destroy();
    cdc::CineManager::Destroy();
}

// 0x0041dc20 (PDB: 0x0041cbf0 / ?CDCCinePaused@@YA_NXZ)
bool CDCCinePaused()
{
    return g_cdcCinePaused;
}

// 0x0041dc30 (PDB: 0x0041cc00 / ?SetSyncToCinematic@@YAX_N@Z)
void SetSyncToCinematic(bool sync)
{
    g_syncToCinematic = sync;
}

// 0x004702f0 (PDB: 0x004702f0 / ?GAMELOOP_MainLoop_CDCCine@@YAXXZ)
void GAMELOOP_MainLoop_CDCCine()
{
}

// 0x0041dc40 (PDB: 0x0041cc10 / ?CAMERA_CDCCineProcess@@YAXPAUCamera@@@Z)
void CAMERA_CDCCineProcess(Camera* camera)
{
    if (!g_cdcCineInitialized || cdc::CineController::s_pInstance == nullptr) {
        return;
    }

    cdc::CineCamera& cineCam = cdc::CineController::s_pInstance->GetCineCamera();
    camera->core.position = cineCam.GetPosition();
    camera->lagZ = cineCam.GetRotation().z;

    cdc::CineDataInstance* pBlocking = cdc::CineController::s_pInstance->GetBlockingCineDataInstance();
    if (pBlocking == nullptr || !pBlocking->m_blCineractive) {
        const cdc::Euler rot = cineCam.GetRotation();
        camera->core.Rotation.x = rot.x;
        camera->core.Rotation.y = rot.y;
        camera->core.Rotation.z = rot.z;
    }

    const float projDist = (17.5f / std::tan(cineCam.m_fov * 0.5f)) * 0.032074928283691406f * 512.0f;
    theCamera.core.newProjDistance = projDist;
    CAMERA_SetProjDistance(&theCamera.core, projDist);
    CAMERA_UpdateZoomGameValue(projDist, 150.0f);
}

// 0x0041dd50 (PDB: 0x0041cd20 / ?HideActor@@YAXH_N@Z)
void HideActor(int introUniqueID, bool hide)
{
    if (!g_cdcCineInitialized || introUniqueID <= 0) {
        return;
    }
    if (Instance* inst = INSTANCE_Find(introUniqueID)) {
        if (hide) {
            inst->iflags |= 0x800;
        } else {
            inst->iflags &= ~0x800;
        }
    }
}

// 0x0041dda0 (PDB: 0x0041cd70 / ?DisplayString@@YAXPADH@Z)
void DisplayString(const char* str, int time)
{
    if (g_cdcCineInitialized) {
        EVENT_DisplayString(str, time);
    }
}

// 0x0041ddb0 (PDB: 0x0041cd80 / ?CDCCine_Animate@@YAXPAUInstance@@HHHHH@Z)
void CDCCine_Animate(Instance* instance, int mode, int animID, int startFrame, int fadeFrames, int /*section*/)
{
    if (!g_cdcCineInitialized) {
        return;
    }
    EventAnimInfo animInfo;
    animInfo.newAnim = animID;
    animInfo.newFrame = startFrame;
    animInfo.frames = fadeFrames;
    animInfo.speed = 1.0f;
    animInfo.mode = mode;
    INSTANCE_Post(instance, 0x40003, EvtSetActionPlayHostAnimationData(instance, instance, &animInfo));
    G2EmulationInstanceSetEventAnimPlaying(instance, 0);
}

// 0x0041de20 (PDB: 0x0041cdf0 / ?CDCCine_UpdateInstanceAnimationSpeed@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
void CDCCine_UpdateInstanceAnimationSpeed(Instance* instance, const cdc::Vector3& vel)
{
    if (instance == nullptr ||
        instance->animComponent == nullptr ||
        instance->animComponent->mAnimProcessor == nullptr ||
        instance->animComponent->mAnimProcessor->mSection == nullptr ||
        instance->animComponent->mAnimProcessor->mSection->mKeylist == nullptr) {
        return;
    }

    AnimFragment* keylist = instance->animComponent->mAnimProcessor->mSection->mKeylist;
    const float velLen = vel.Len3();
    const float animDuration =
        static_cast<float>(static_cast<int>(keylist->mTimePerKey) * static_cast<int>(keylist->mKeyCount)) *
        0.00033333332976326346f;
    const float transLen = keylist->GetTrans().Len3();
    float speed = velLen / (transLen / animDuration);
    if (speed == 0.0f) {
        speed = 1.0f;
    }
    G2EmulationInstanceSetAnimSpeed(instance, 0, speed);
}

// 0x0041ded0 (PDB: 0x0041cea0 / ?CDCCine_Sound@@YAXPAUInstance@@HH@Z)
void CDCCine_Sound(Instance* instance, int mode, int id)
{
    if (!g_cdcCineInitialized) {
        return;
    }
    if (mode == 0) {
        SFXPROG_StopEventInstanceSound(instance->soundInstances, static_cast<unsigned int>(id));
    } else if (mode == 1) {
        SFXPROG_StartEventInstanceSound(instance->soundInstances, static_cast<unsigned int>(id));
    }
}

// 0x0041df20 (PDB: 0x0041cef0 / ?CDCCine_Sound2D@@YAXHH@Z)
void CDCCine_Sound2D(int /*mode*/, int id)
{
    if (g_cdcCineInitialized) {
        DYNSFX_StartSfx(static_cast<unsigned int>(id));
    }
}

// 0x0041df40 (PDB: 0x0041cf10 / ?CDCCine_CallTrigger@@YAXHH@Z)
void CDCCine_CallTrigger(int unitID, int triggerID)
{
    if (!g_cdcCineInitialized || unitID <= 0 || triggerID <= 0) {
        return;
    }
    if (TriggerExists(unitID, triggerID)) {
        EVENT_CallTrigger(unitID, triggerID);
    }
}

// 0x0041dfb0 (PDB: 0x0041cf80 / ?CDCCine_CallCineTrigger@@YAXHPBD@Z)
void CDCCine_CallCineTrigger(int unitID, const char* cineName)
{
    cdc::CineData* pCineData = cdc::CineManager::s_pInstance->FindCineData(cineName);
    if (unitID <= 0 || pCineData == nullptr || pCineData->m_id <= 0) {
        return;
    }
    if (TriggerExists(unitID, pCineData->m_id)) {
        g_cineTriggerUnitID = unitID;
        g_cineTriggerID = pCineData->m_id;
        EVENT_CallTrigger(unitID, pCineData->m_id);
        g_cineTriggerActive = true;
    }
}

// 0x0041e010 (PDB: 0x0041cfe0 / ?CDCCine_CineTriggerFinished@@YA_NXZ)
bool CDCCine_CineTriggerFinished()
{
    if (g_cineTriggerActive) {
        if (!EVENT_IsTriggerActive(g_cineTriggerUnitID, g_cineTriggerID)) {
            g_cineTriggerActive = false;
            g_cineTriggerUnitID = 0;
            g_cineTriggerID = 0;
            return true;
        }
    }
    return false;
}

// 0x0041e050 (PDB: 0x0041d020 / ?CDCCine_CameraShake@@YAXHH_N@Z)
void CDCCine_CameraShake(int shake, int scale, bool doPadShock)
{
    if (!g_cdcCineInitialized) {
        return;
    }
    if (doPadShock) {
        CAMERA_SetShake(&theCamera, shake, scale);
    } else {
        CAMERA_SetShakeNoPadshock(&theCamera, shake, scale);
    }
}

// 0x0041e0a0 (PDB: 0x0041d070 / ?CDCCine_CameraShakeRamp@@YAXHHHH_N@Z)
void CDCCine_CameraShakeRamp(int fadeIn, int sustain, int fadeOut, int scale, bool doPadShock)
{
    if (!g_cdcCineInitialized) {
        return;
    }
    CAMERA_SetShakeRamp(fadeIn, sustain, fadeOut, scale);
    if (doPadShock) {
        int volume = static_cast<int>(theCamera.shakeScale * 2048.0f);
        if (volume > 0xff) {
            volume = 0xff;
        }
        int time = static_cast<int>(theCamera.shake);
        if (time < 0x4000) {
            time = 0x4000;
        }
        PADSHOCK_Shock1(volume, time);
    }
}

// 0x0041e110 (PDB: 0x0041d0e0 / ?CDCCine_CameraShakeStop@@YAXXZ)
void CDCCine_CameraShakeStop()
{
    if (!g_cdcCineInitialized) {
        return;
    }
    theCamera.shake = 0;
    theCamera.shakeFrame = 0;
    theCamera.shakeScale = 0.0f;
    theCamera.shakeFadeIn = 0;
    theCamera.shakeFadeOut = 0;
}

// 0x0041e140 (PDB: 0x0041d110 / ?SwitchToCineCamera@@YAXXZ)
void SwitchToCineCamera()
{
    if (g_cdcCineInitialized && !g_usingCineCamera && theCamera.mode != 0xb) {
        CAMERA_SetMode(&theCamera, 0xc);
        g_usingCineCamera = true;
    }
}

// 0x0041e180 (PDB: 0x0041d150 / ?RestoreFromCineCamera@@YAXXZ)
void RestoreFromCineCamera()
{
    if (g_cdcCineInitialized && g_usingCineCamera) {
        CAMERA_RestoreMode(&theCamera);
        g_usingCineCamera = false;
    }
}

// 0x0041e1b0 (PDB: 0x0041d180 / ?CDCCine_CreateCinematic@@YAXPBDH_N1H@Z)
void CDCCine_CreateCinematic(const char* cineName, int unitID, bool cameraControl, bool restorePositions, int endTriggerID)
{
    if (STREAM_GetStreamUnitWithID(unitID) == nullptr) {
        return;
    }
    s_currentCinematicHandle = EVENT_CreateCinematic(cineName, unitID);
    if (MultiplexStream* pStream = EVENT_FindMultiplexStream(s_currentCinematicHandle)) {
        pStream->SetCameraControl(cameraControl);
        pStream->SetRestorePositions(restorePositions);
        pStream->SetEndTriggerID(endTriggerID);
    }
    std::strcpy(g_currentCinematicName, cineName);
    g_currentCinematicTotalTime = GetCinematicTotalMediaTime(s_currentCinematicHandle);
}

// 0x0041e240 (PDB: 0x0041d210 / ?CDCCine_Preloading@@YA_NXZ)
bool CDCCine_Preloading()
{
    return s_currentCinematicHandle != 0 && EVENT_IsCinematicCueing(s_currentCinematicHandle) != 0;
}

// 0x0041e260 (PDB: 0x0041d230 / ?CDCCine_CinematicLoaded@@YAHPBD@Z)
int CDCCine_CinematicLoaded(const char* cineName)
{
    if (std::strcmp(g_currentCinematicName, cineName) == 0 &&
        (EVENT_IsCinematicPlaying(s_currentCinematicHandle) != 0 ||
         EVENT_IsCinematicCueing(s_currentCinematicHandle) != 0)) {
        return 1;
    }
    return 0;
}

// 0x0041e2b0 (PDB: 0x0041d280 / ?CDCCine_IsCinematicPlaying@@YA_NXZ)
bool CDCCine_IsCinematicPlaying()
{
    return EVENT_IsCinematicActuallyPlaying(s_currentCinematicHandle);
}

// 0x0041e2c0 (PDB: 0x0041d290 / ?CDCCine_PlayCinematic@@YAXXZ)
void CDCCine_PlayCinematic()
{
    EVENT_PlayCinematic(s_currentCinematicHandle);
    g_prevCinematicTime = 0.0f;
}

// 0x0041e2e0 (PDB: 0x0041d2b0 / ?CDCCine_StopCinematic@@YAXXZ)
void CDCCine_StopCinematic()
{
    EVENT_StopCinematic(s_currentCinematicHandle);
    s_currentCinematicHandle = 0;
    g_prevCinematicTime = 0.0f;
    g_syncToCinematic = false;
}

// 0x004702f0 (PDB: 0x004702f0 / ?CDCCine_ExitCinematic@@YAXXZ)
void CDCCine_ExitCinematic()
{
}

// 0x0041e300 (PDB: 0x0041d2d0 / ?CDCCine_ResetCinematicHandle@@YAXH@Z)
void CDCCine_ResetCinematicHandle(int handle)
{
    if (handle == s_currentCinematicHandle) {
        s_currentCinematicHandle = 0;
    }
}

// 0x0041e320 (PDB: 0x0041d2f0 / ?CDCCine_SkipBlockingCine@@YAHXZ)
int CDCCine_SkipBlockingCine()
{
    if (g_cdcCineInitialized && cdc::CineController::s_pInstance != nullptr) {
        cdc::CineController::s_pInstance->SkipBlockingCine();
        return 1;
    }
    return 0;
}

// 0x0041e350 (PDB: 0x0041d320 / ?CDCCine_StopCine@@YAHPAD@Z)
int CDCCine_StopCine(const char* name)
{
    if (g_cdcCineInitialized &&
        cdc::CineManager::s_pInstance != nullptr &&
        cdc::CineController::s_pInstance != nullptr) {
        if (cdc::CineData* pCineData = cdc::CineManager::s_pInstance->FindCineData(name)) {
            cdc::CineController::s_pInstance->StopCine(pCineData);
            return 1;
        }
    }
    return 0;
}

// 0x0041e390 (PDB: 0x0041d360 / ?CDCCine_StopAllCine@@YAHXZ)
int CDCCine_StopAllCine()
{
    if (g_cdcCineInitialized &&
        cdc::CineManager::s_pInstance != nullptr &&
        cdc::CineController::s_pInstance != nullptr) {
        cdc::CineController::s_pInstance->StopAllCine();
        StopResidentCinematic();
        return 1;
    }
    return 0;
}

// 0x0041e400 (PDB: 0x0041d3d0 / ?DisplayCineName@@YAXPBDM@Z)
void DisplayCineName(const char* cineName, float time)
{
    if (time >= 2.0f && time <= 4.0f) {
        if (s_currentCinematicHandle != 0) {
            std::sprintf(s_displayCineBuf, "Cine %s\nMaya %s", cineName, g_currentCinematicName);
        } else {
            std::sprintf(s_displayCineBuf, "Cine %s", cineName);
        }
        EVENT_DisplayString(s_displayCineBuf, 1);
    }
}

// 0x0041e490 (PDB: 0x0041d460 / ?FindCineToStart@@YAPAUCineToStart@@PAVCineData@cdc@@@Z)
CineToStart* FindCineToStart(cdc::CineData* pCineData)
{
    for (uint32_t i = 0; i < g_cinesToStart.size; ++i) {
        if (g_cinesToStart[i].pCineData == pCineData) {
            return &g_cinesToStart[i];
        }
    }
    return nullptr;
}

// 0x0041e4c0 (PDB: 0x0041d490 / ?CDCCine_IsBlockingCinePlaying@@YA_NXZ)
bool CDCCine_IsBlockingCinePlaying()
{
    if (EVENT_IsCinematicActuallyPlaying(s_currentCinematicHandle)) {
        return true;
    }
    for (uint32_t i = 0; i < g_cinesToStart.size; ++i) {
        if (g_cinesToStart[i].blocking) {
            return true;
        }
    }
    if (cdc::CineController::s_pInstance != nullptr) {
        if (cdc::CineDataInstance* pBlocking = cdc::CineController::s_pInstance->GetBlockingCineDataInstance()) {
            return pBlocking->m_playing;
        }
    }
    return false;
}

// 0x0041e520 (PDB: 0x0041d4f0 / ?CDCCine_GetBlockingCineName@@YAPBDXZ)
const char* CDCCine_GetBlockingCineName()
{
    if (cdc::CineController::s_pInstance != nullptr) {
        if (cdc::CineDataInstance* pBlocking = cdc::CineController::s_pInstance->GetBlockingCineDataInstance()) {
            if (cdc::CineData* pCineData = pBlocking->GetCineData()) {
                return pCineData->GetName();
            }
        }
    }
    return nullptr;
}

// 0x0041e580 (PDB: 0x0041d550 / ?STREAM_FinishLoad_CDCCine@@YAXPAULevel@@@Z)
void STREAM_FinishLoad_CDCCine(Level* level)
{
    if (!g_cdcCineInitialized) {
        return;
    }
    CDCCine_Init();

    dtp::UnitData* pUnitData = level->pUnitData;
    const uint32_t numCines = pUnitData->m_numCines;
    const uint8_t* const* ppCines = reinterpret_cast<const uint8_t* const*>(pUnitData->m_pCines);
    for (uint32_t i = 0; i < numCines; ++i) {
        const uint8_t* pRawCine = ppCines[i];
        if (pRawCine != nullptr) {
            if (cdc::CineData* pCineData = cdc::CineLoader::LoadFromBuffer(pRawCine, false)) {
                pCineData->m_streamUnitID = level->streamUnitID;
            }
        }
    }
}

static GameCineEntity* GetGameCineEntity(cdc::CineSplineInstance* pSpline, cdc::CineThreeDSplineInstance** ppOut3d = nullptr)
{
    cdc::CineThreeDSplineInstance* p3d = (pSpline != nullptr) ? pSpline->AsCineThreeDSplineInstance() : nullptr;
    if (ppOut3d != nullptr) {
        *ppOut3d = p3d;
    }
    if (p3d == nullptr) {
        return nullptr;
    }
    cdc::CineEntity* pEntity = p3d->GetEntity();
    if (pEntity != nullptr && std::strcmp(pEntity->GetName(), cdc::CineEntityCreator<GameCineEntity>::s_name) == 0) {
        return static_cast<GameCineEntity*>(pEntity);
    }
    return nullptr;
}

// 0x0041e600 (PDB: 0x0041d5d0 / ?CDCCine_ProcessCineEntities@@YAXPAV?$Array@PAVCineSplineInstance@cdc@@@cdc@@M@Z)
void CDCCine_ProcessCineEntities(cdc::Array<cdc::CineSplineInstance*>* splines, float dt)
{
    for (uint32_t i = 0; i < splines->size; ++i) {
        if (GameCineEntity* pGameEntity = GetGameCineEntity((*splines)[i])) {
            if (pGameEntity->m_animationControlled) {
                pGameEntity->m_timeSinceAnimUpdate += dt;
            }
        }
    }
}

// 0x0041e650 (PDB: 0x0041d620 / ?CDCCine_DetachActorFromCineSpline@@YAXPBDPAUInstance@@@Z)
void CDCCine_DetachActorFromCineSpline(const char* cineName, Instance* instance)
{
    if (!g_cdcCineInitialized ||
        cdc::CineManager::s_pInstance == nullptr ||
        cdc::CineController::s_pInstance == nullptr) {
        return;
    }

    cdc::CineData* pCineData = cdc::CineManager::s_pInstance->FindCineData(cineName);
    if (pCineData == nullptr) {
        return;
    }

    cdc::CineController* pController = cdc::CineController::s_pInstance;
    const cdc::SList<cdc::CineDataInstance*>& ambients = pController->GetAmbientCines();
    for (cdc::SList<cdc::CineDataInstance*>::const_iterator it = ambients.begin(); it != ambients.end(); ++it) {
        cdc::CineDataInstance* pInst = *it;
        const cdc::Array<cdc::CineSplineInstance*>& splines = pInst->GetSplines();
        for (uint32_t i = 0; i < splines.size; ++i) {
            cdc::CineThreeDSplineInstance* p3d = nullptr;
            if (GameCineEntity* pGameEntity = GetGameCineEntity(splines[i], &p3d)) {
                if (pGameEntity->m_pInstance == instance) {
                    p3d->KillEntity();
                    break;
                }
            }
        }
    }
}

// 0x0041e710 (PDB: 0x0041d6e0 / ?STREAM_DumpUnit_CDCCine@@YAXPAULevel@@@Z)
void STREAM_DumpUnit_CDCCine(Level* level)
{
    if (!g_cdcCineInitialized) {
        return;
    }
    StopResidentCinematicForUnit(level->streamUnitID);

    cdc::CineController* pController = cdc::CineController::s_pInstance;
    cdc::CineManager* pManager = cdc::CineManager::s_pInstance;
    if (pController == nullptr || pManager == nullptr) {
        return;
    }

    if (cdc::CineDataInstance* pBlocking = pController->GetBlockingCineDataInstance()) {
        if (cdc::CineData* pCineData = pBlocking->GetCineData()) {
            if (pCineData->m_streamUnitID == level->streamUnitID) {
                pController->StopCine(pCineData);
                pController->ClearBlockingCinInstance();
            }
        }
    }

    const cdc::SList<cdc::CineDataInstance*>& ambients = pController->GetAmbientCines();
    for (cdc::SList<cdc::CineDataInstance*>::const_iterator it = ambients.begin(); it != ambients.end(); ++it) {
        cdc::CineDataInstance* pInst = *it;
        if (cdc::CineData* pCineData = pInst->GetCineData()) {
            if (pCineData->m_streamUnitID == level->streamUnitID) {
                pController->StopCine(pCineData);
            }
        }
    }

    dtp::UnitData* pUnitData = level->pUnitData;
    const uint32_t numCines = pUnitData->m_numCines;
    const uint8_t* const* ppCines = reinterpret_cast<const uint8_t* const*>(pUnitData->m_pCines);
    for (uint32_t i = 0; i < numCines; ++i) {
        const uint8_t* pRawCine = ppCines[i];
        if (pRawCine != nullptr) {
            const char* name = cdc::CineLoader::GetCineName(pRawCine);
            if (cdc::CineData* pCineData = pManager->FindCineData(name)) {
                pManager->RemoveCineData(pCineData);
            }
        }
    }

    g_cinesToStart.size = 0;
}

// 0x0041e820 (PDB: 0x0041d7f0 / ?CDCCine_Relocate@@YAXPAULevel@@ABVVector3@cdc@@@Z)
void CDCCine_Relocate(Level* level, const cdc::Vector3& offset)
{
    if (!g_cdcCineInitialized) {
        return;
    }
    cdc::CineController* pController = cdc::CineController::s_pInstance;
    cdc::CineManager* pManager = cdc::CineManager::s_pInstance;
    if (pController == nullptr || pManager == nullptr) {
        return;
    }

    for (uint32_t i = 0; i < pManager->GetCineDataCount(); ++i) {
        cdc::CineData* pCineData = pManager->GetCineData(i);
        if (pCineData->m_streamUnitID == level->streamUnitID) {
            pCineData->m_matSpawningOffset.col3.x += offset.x;
            pCineData->m_matSpawningOffset.col3.y += offset.y;
            pCineData->m_matSpawningOffset.col3.z += offset.z;
        }
    }

    if (cdc::CineDataInstance* pBlocking = pController->GetBlockingCineDataInstance()) {
        if (cdc::CineData* pCineData = pBlocking->GetCineData()) {
            if (pCineData->m_streamUnitID == level->streamUnitID) {
                pBlocking->m_playbackOriginMat.col3.x += offset.x;
                pBlocking->m_playbackOriginMat.col3.y += offset.y;
                pBlocking->m_playbackOriginMat.col3.z += offset.z;
            }
        }
    }

    const cdc::SList<cdc::CineDataInstance*>& ambients = pController->GetAmbientCines();
    for (cdc::SList<cdc::CineDataInstance*>::const_iterator it = ambients.begin(); it != ambients.end(); ++it) {
        cdc::CineDataInstance* pInst = *it;
        if (cdc::CineData* pCineData = pInst->GetCineData()) {
            if (pCineData->m_streamUnitID == level->streamUnitID) {
                pInst->m_playbackOriginMat.col3.x += offset.x;
                pInst->m_playbackOriginMat.col3.y += offset.y;
                pInst->m_playbackOriginMat.col3.z += offset.z;
            }
        }
    }
}

// 0x0041e940 (PDB: 0x0041d910 / ?GetCinematicCineCommand@@YAPBUCinematicCineCommand@@PBVCineData@cdc@@MPAM@Z)
const CinematicCineCommand* GetCinematicCineCommand(const cdc::CineData* pCineData, float startTime, float* pOutTime)
{
    if (pCineData == nullptr) {
        return nullptr;
    }

    for (uint32_t s = 0; s < pCineData->m_splines.size; ++s) {
        cdc::MasterCommandSpline* pCmdSpline = pCineData->m_splines[s]->AsMasterCommandSpline();
        if (pCmdSpline == nullptr) {
            continue;
        }
        const cdc::Array<cdc::CommandNode*>& nodes = pCmdSpline->m_nodes;
        for (uint32_t n = 0; n < nodes.size; ++n) {
            cdc::CommandNode* pNode = nodes[n];
            if (pNode->m_time < startTime) {
                continue;
            }
            const cdc::Array<cdc::CineCommandBase*>& cmds = pNode->m_commands.m_cineCommands;
            for (uint32_t c = 0; c < cmds.size; ++c) {
                cdc::RuntimeCineCommand* pRuntime = cmds[c]->AsRuntime();
                if (pRuntime != nullptr && std::strcmp(pRuntime->GetName(), "Cinematic") == 0) {
                    *pOutTime = pNode->m_time;
                    return static_cast<const CinematicCineCommand*>(pRuntime);
                }
            }
        }
    }
    return nullptr;
}

// 0x0041ea30 (PDB: 0x0041da00 / ?IncludesCinematicCineCommand@@YA_NPBD@Z)
bool IncludesCinematicCineCommand(const char* cineName)
{
    cdc::CineData* pCineData = cdc::CineManager::s_pInstance->FindCineData(cineName);
    if (pCineData == nullptr) {
        return false;
    }
    float cmdTime = 0.0f;
    return GetCinematicCineCommand(pCineData, 0.0f, &cmdTime) != nullptr;
}

// 0x0041ea60 (PDB: 0x0041da30 / ?CDCCine_Preload@@YAXPBD@Z)
void CDCCine_Preload(const char* cineName)
{
    if (!g_cdcCineInitialized || cdc::CineManager::s_pInstance == nullptr) {
        return;
    }
    if (s_currentCinematicHandle != 0 &&
        (EVENT_IsCinematicPlaying(s_currentCinematicHandle) != 0 ||
         EVENT_IsCinematicCueing(s_currentCinematicHandle) != 0)) {
        return;
    }

    cdc::CineData* pCineData = cdc::CineManager::s_pInstance->FindCineData(cineName);
    float cmdTime = 0.0f;
    const CinematicCineCommand* pCmd = GetCinematicCineCommand(pCineData, 0.0f, &cmdTime);
    if (pCmd != nullptr && pCmd->m_load == 0) {
        CDCCine_CreateCinematic(
            pCmd->m_pCinematic,
            pCmd->m_unitID,
            pCmd->m_cameraControl != 0,
            pCmd->m_positionsAfterPlayback == 0,
            pCmd->m_endTriggerID);
        g_preloadedCinematicUnit = pCmd->m_unitID;
    }
}

// 0x0041eb00 (PDB: 0x0041dad0 / ?CDCCine_IntroduceInstances@@YAXPAVCineData@cdc@@@Z)
void CDCCine_IntroduceInstances(cdc::CineData* pCineData)
{
    for (uint32_t i = 0; i < pCineData->m_splines.size; ++i) {
        if (cdc::CineThreeDSpline* p3d = pCineData->m_splines[i]->AsCineThreeDSpline()) {
            const cdc::CineActor& actor = p3d->GetActorClass();
            if (actor.m_id > 0 && INSTANCE_Find(actor.m_id) == nullptr) {
                if (Intro* pIntro = INSTANCE_FindIntroUniqueID(actor.m_id, nullptr)) {
                    INSTANCE_IntroduceInstance(pIntro, static_cast<short>(pCineData->m_streamUnitID), true);
                }
            }
        }
    }
}

// 0x0041eb70 (PDB: 0x0041db40 / ?CDCCine_InstancesReady@@YA_NPAVCineData@cdc@@PAH@Z)
bool CDCCine_InstancesReady(cdc::CineData* pCineData, int* pMissingActorID)
{
    if (g_cineTriggerActive) {
        return false;
    }
    for (uint32_t i = 0; i < pCineData->m_splines.size; ++i) {
        if (cdc::CineThreeDSpline* p3d = pCineData->m_splines[i]->AsCineThreeDSpline()) {
            const cdc::CineActor& actor = p3d->GetActorClass();
            if (actor.m_id > 0 && INSTANCE_Find(actor.m_id) == nullptr) {
                if (Intro* pIntro = INSTANCE_FindIntroUniqueID(actor.m_id, nullptr)) {
                    if (INSTANCE_IntroduceInstance(pIntro, static_cast<short>(pCineData->m_streamUnitID), true) == nullptr) {
                        *pMissingActorID = actor.m_id;
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

// 0x0041ec10 (PDB: 0x0041dbe0 / ?CDCCine_StartBlockingCine@@YAHPAD_N@Z)
int CDCCine_StartBlockingCine(const char* cineName, bool loopFlag)
{
    if (!g_cdcCineInitialized) {
        EVENT_DisplayString("EVENT_StartBlockingCine()", 60);
        EVENT_DisplayString("Entire CDCCine Disabled", 60);
        return 0;
    }
    if (cdc::CineManager::s_pInstance == nullptr || cdc::CineController::s_pInstance == nullptr) {
        return 0;
    }

    cdc::CineData* pCineData = cdc::CineManager::s_pInstance->FindCineData(cineName);
    if (pCineData == nullptr) {
        return 0;
    }

    StopResidentCinematic();
    if (EVENT_IsCinematicPlaying(s_currentCinematicHandle) != 0) {
        EVENT_StopCinematic(s_currentCinematicHandle);
        s_currentCinematicHandle = 0;
    }
    CDCCine_IntroduceInstances(pCineData);

    CineToStart* pEntry = FindCineToStart(pCineData);
    if (pEntry == nullptr) {
        CineToStart entry;
        entry.pCineData = pCineData;
        entry.blocking = true;
        entry.loopFlag = loopFlag;
        entry.failCount = 0;
        g_cinesToStart.push_back(entry);
    } else {
        pEntry->blocking = true;
        pEntry->loopFlag = loopFlag;
        pEntry->failCount = 0;
    }
    return 1;
}

// 0x0041ecd0 (PDB: 0x0041dca0 / ?CDCCine_StartAmbientCine@@YAHPAD_N@Z)
int CDCCine_StartAmbientCine(const char* cineName, bool loopFlag)
{
    if (!g_cdcCineInitialized ||
        cdc::CineManager::s_pInstance == nullptr ||
        cdc::CineController::s_pInstance == nullptr) {
        return 0;
    }

    cdc::CineData* pCineData = cdc::CineManager::s_pInstance->FindCineData(cineName);
    if (pCineData == nullptr) {
        return 0;
    }

    CDCCine_IntroduceInstances(pCineData);

    CineToStart* pEntry = FindCineToStart(pCineData);
    if (pEntry == nullptr) {
        CineToStart entry;
        entry.pCineData = pCineData;
        entry.blocking = false;
        entry.loopFlag = loopFlag;
        entry.failCount = 0;
        g_cinesToStart.push_back(entry);
    } else {
        pEntry->blocking = false;
        pEntry->loopFlag = loopFlag;
        pEntry->failCount = 0;
    }
    return 1;
}

// 0x0041ed70 (PDB: 0x0041dd40 / ?CDCCine_StartCines@@YAXXZ)
void CDCCine_StartCines()
{
    for (uint32_t i = 0; i < g_cinesToStart.size;) {
        CineToStart& entry = g_cinesToStart[i];
        int missingActorID = 0;
        if (!CDCCine_InstancesReady(entry.pCineData, &missingActorID)) {
            ++i;
            continue;
        }

        cdc::Matrix originMat = cdc::CineController::s_defaultOriginMat;
        if (Level* level = STREAM_GetLevelWithID(entry.pCineData->m_streamUnitID)) {
            originMat.col3.x = entry.pCineData->m_matSpawningOffset.col3.x - level->sceneCenterOffset.x;
            originMat.col3.y = entry.pCineData->m_matSpawningOffset.col3.y - level->sceneCenterOffset.y;
            originMat.col3.z = entry.pCineData->m_matSpawningOffset.col3.z - level->sceneCenterOffset.z;
            originMat.col3.w = 1.0f;
        }

        if (entry.blocking) {
            cdc::CineController::s_pInstance->StartBlockingCine(
                entry.pCineData,
                entry.loopFlag,
                &originMat,
                true,
                false);
        } else {
            cdc::CineController::s_pInstance->StartAmbientCine(
                entry.pCineData,
                entry.loopFlag,
                &originMat);
        }

        g_cinesToStart.erase(&g_cinesToStart[i], &g_cinesToStart[i + 1]);
    }
}

// 0x0041ee90 (PDB: 0x0041de60 / ?CDCCine_DetachActorFromAllCineSplines@@YAXPAUInstance@@@Z)
void CDCCine_DetachActorFromAllCineSplines(Instance* instance)
{
    if (!g_cdcCineInitialized) {
        return;
    }
    cdc::CineController* pController = cdc::CineController::s_pInstance;
    if (pController == nullptr) {
        return;
    }

    cdc::Array<cdc::CineDataInstance*> cines;
    if (cdc::CineDataInstance* pBlocking = pController->GetBlockingCineDataInstance()) {
        cines.push_back(pBlocking);
    }

    const cdc::SList<cdc::CineDataInstance*>& ambients = pController->GetAmbientCines();
    for (cdc::SList<cdc::CineDataInstance*>::const_iterator it = ambients.begin(); it != ambients.end(); ++it) {
        cines.push_back(*it);
    }

    for (uint32_t c = 0; c < cines.size; ++c) {
        const cdc::Array<cdc::CineSplineInstance*>& splines = cines[c]->GetSplines();
        for (uint32_t s = 0; s < splines.size; ++s) {
            cdc::CineThreeDSplineInstance* p3d = nullptr;
            if (GameCineEntity* pGameEntity = GetGameCineEntity(splines[s], &p3d)) {
                if (pGameEntity->m_pInstance == instance) {
                    p3d->KillEntity();
                    break;
                }
            }
        }
    }
}

// 0x0041efe0 (PDB: 0x0041dfb0 / ?GAMELOOP_Process_CDCCine@@YAXPAUGameTracker@@@Z)
void GAMELOOP_Process_CDCCine(GameTracker* gameTracker)
{
    if (!g_cdcCineInitialized || g_cdcCinePaused) {
        return;
    }

    CDCCine_StartCines();

    cdc::CineController* pController = cdc::CineController::s_pInstance;
    if (pController == nullptr) {
        return;
    }

    float dt = g_syncToCinematic ? 0.0f : (gameTracker->timeMult * 0.03333333507180214f);
    const float cineTime = GetCinematicMediaTime(s_currentCinematicHandle);
    if (cineTime > 0.0f) {
        dt = cineTime - g_prevCinematicTime;
        g_prevCinematicTime = cineTime;
    }

    pController->Simulate(dt);

    cdc::CineDataInstance* pBlocking = pController->GetBlockingCineDataInstance();
    if (pBlocking != nullptr) {
        const cdc::Array<cdc::CineSplineInstance*>& splines = pBlocking->GetSplines();
        cdc::MasterCommandSpline* pCmdSpline =
            (splines.size > 2 && splines[2] != nullptr && splines[2]->GetSpline() != nullptr)
                ? splines[2]->GetSpline()->AsMasterCommandSpline()
                : nullptr;
        if (pCmdSpline != nullptr) {
            const cdc::Array<cdc::CommandNode*>& nodes = pCmdSpline->m_nodes;
            for (uint32_t n = 0; n < nodes.size; ++n) {
                const cdc::Array<cdc::CineCommandBase*>& cmds = nodes[n]->m_commands.m_cineCommands;
                for (uint32_t c = 0; c < cmds.size; ++c) {
                    cdc::RuntimeCineCommand* pRuntime = cmds[c]->AsRuntime();
                    if (pRuntime == nullptr) {
                        continue;
                    }
                    if (std::strcmp(pRuntime->GetName(), "FSFX") == 0) {
                        FSFXCineCommand* pFsfxCmd = static_cast<FSFXCineCommand*>(pRuntime);
                        if (StreamUnit* unit = STREAM_GetStreamUnitWithID(pFsfxCmd->m_unitID)) {
                            if (unit->level != nullptr && unit->level->pUnitData != nullptr) {
                                dtp::UnitData* pUnitData = unit->level->pUnitData;
                                for (uint32_t f = 0; f < pUnitData->m_numFSFX; ++f) {
                                    if (pUnitData->m_pFSFX[f].ID == pFsfxCmd->m_fsfxID) {
                                        pFsfxCmd->UpdateFSFXFromCineCommand(&pUnitData->m_pFSFX[f], dt);
                                    }
                                }
                            }
                        }
                    } else if (std::strcmp(pRuntime->GetName(), "Timescale") == 0) {
                        TimescaleCineCommand* pTsCmd = static_cast<TimescaleCineCommand*>(pRuntime);
                        if (pTsCmd->m_bRampActive) {
                            const float unscaledDt =
                                (gameTracker->actualTimeMult / gameTracker->speedMultiplier) * 0.03333333507180214f;
                            pTsCmd->UpdateTimescale(unscaledDt);
                        }
                    }
                }
            }
        }
    }

    pBlocking = pController->GetBlockingCineDataInstance();
    if (pBlocking != nullptr) {
        CDCCine_ProcessCineEntities(&const_cast<cdc::Array<cdc::CineSplineInstance*>&>(pBlocking->GetSplines()), dt);
    }

    const cdc::SList<cdc::CineDataInstance*>& ambients = pController->GetAmbientCines();
    for (cdc::SList<cdc::CineDataInstance*>::const_iterator it = ambients.begin(); it != ambients.end(); ++it) {
        cdc::CineDataInstance* pAmb = *it;
        CDCCine_ProcessCineEntities(&const_cast<cdc::Array<cdc::CineSplineInstance*>&>(pAmb->GetSplines()), dt);
    }
}

// 0x0041f220 (PDB: 0x0041e1f0 / ?CDCCine_IsCinePlaying@@YA_NPBD@Z)
bool CDCCine_IsCinePlaying(const char* cineName)
{
    if (cdc::CineData* pCineData = cdc::CineManager::s_pInstance->FindCineData(cineName)) {
        if (FindCineToStart(pCineData) != nullptr) {
            return true;
        }
    }

    cdc::CineController* pController = cdc::CineController::s_pInstance;
    if (pController == nullptr) {
        return false;
    }

    if (cdc::CineDataInstance* pBlocking = pController->GetBlockingCineDataInstance()) {
        if (std::strcmp(cineName, pBlocking->GetCineData()->GetName()) == 0) {
            return pBlocking->m_playing;
        }
    }

    const cdc::SList<cdc::CineDataInstance*>& ambients = pController->GetAmbientCines();
    for (cdc::SList<cdc::CineDataInstance*>::const_iterator it = ambients.begin(); it != ambients.end(); ++it) {
        cdc::CineDataInstance* pAmb = *it;
        if (pAmb != nullptr && std::strcmp(cineName, pAmb->GetCineData()->GetName()) == 0) {
            return pAmb->m_playing;
        }
    }

    return false;
}
