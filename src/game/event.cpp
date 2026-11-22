#include "game/event.h"

#include "cdc/cdcFile/FileSystem.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/GameValue.h"
#include "game/Save/SaveInfo.h"
#include "game/Stream/stream.h"
#include "game/VehicleSection/TrackStream.h"
#include "game/camera/camera.h"
#include "game/camera/cameracollide.h"
#include "game/camera/camerastack.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/player/player.h"
#include "game/playercntrl.h"
#include "game/script.h"
#include "game/signal.h"
#include "game/sound/sound.h"
#include "game/spline.h"
#include "game/state.h"
#include "game/vm.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// ============================================================================
// External engine APIs and globals
// ============================================================================

namespace cdc {
bool MainG2_ErrorHandler(const char* msg); // 0x004020e0
}

class HintSystem {
public:
    void ShowHint(int hintID);                   // 0x00453d20
    void ShowImportantHint(int hintID);          // 0x00453d40
    void ShowModalHint(int hintID, bool flag);   // 0x00453d50
    void ShowQueryHint(int hintID, bool flag);   // 0x00453d70
    void HideCurrentHint();                      // 0x00453d90
    int GetCurrentHint() const;                  // 0x00453de0
    int GetQueryHintResult() const;              // 0x00453df0
};

class SoundGroupCollection {
public:
    void SetVolume(int group, float volume, float timeFrames);    // 0x005cab50
    void SetPitch(int group, float pitch, float timeFrames);      // 0x005cab80
    void ChangeVolume(int group, float volume, float timeFrames); // 0x005cabb0
    void ChangePitch(int group, float pitch, float timeFrames);   // 0x005cabd0
};

namespace hudLayer {
class Hud {
public:
    void ShowBinocularHUD();                     // 0x00453d40ish
    void ClearBinocularHUD();                    // 0x00453d70ish
};
extern Hud theHud;                               // 0x00f150e0
} // namespace hudLayer

struct GlobalSoundInfo;
struct GlobalSoundBufferInfo {
    uint8_t pad00[0x10];
    int streamBufferSize;                        // 0x10
    int cineBufferSize;                          // 0x14
};
struct GlobalSoundWrapper {
    uint8_t pad00[0x1c];
    GlobalSoundBufferInfo* bufferInfo;           // 0x1c
};

struct InputActionMapper;

extern GameTracker gameTrackerX;                 // 0x010e52b0 (PDB: 0x010e7ff0)
extern HintSystem theHintSystem;                 // 0x00f150bc (PDB: 0x00f153bc)
extern SoundGroupCollection gSoundGroups;        // 0x00f17878
extern GlobalSoundInfo* globalSoundInfo;         // 0x0115073c (PDB: 0x0115356c)
extern StreamUnit StreamUnitList[8];             // 0x01158238
extern cdc::RenderFSEffect masterRenderFSEffect; // 0x010c09b0
extern int nosound;                              // 0x010e57c8 (PDB: 0x010e8508)
extern unsigned int gRndSeed;                    // 0x010e591c (PDB: 0x010e865c)
extern bool g_demoPlaybackEnabled;               // 0x00f14530
extern int globalBendMode;                       // 0x010fc860
extern int16_t FX_Sun_Angle;                     // 0x00f405ac
extern float FX_Sun_Angle_Movement;              // 0x00f405b0
extern float FX_Sun_Angle_Speed;                 // 0x00f405b4
extern int16_t FX_Sun_Angle_Target;              // 0x00f405b8
extern float FX_Sun_Offset_X;                    // 0x00f405bc
extern float FX_Sun_Offset_Y;                    // 0x00f405c0
extern float FX_Sun_Offset_Z;                    // 0x00f405c4
extern int16_t FX_Sun_Rotation;                  // 0x00f405c8
extern bool gRenderSun;                          // 0x01075ae0
extern InputActionMapper* g_inputActionMapper;   // 0x01116000
extern int s_debugInputActionStates;             // 0x010e5920

extern void MainG2_ErrorHandler(const char* fmt, const char* arg);                                  // 0x00401c00
extern void* GetResolveFileSystem();                                                                 // 0x0045c390

// Dynamic SFX / Sound / Music
extern unsigned int DYNSFX_StartSfx(unsigned int sfxID);                                             // 0x005c5530
extern unsigned int DYNSFX_StopSfx(unsigned int handle);                                             // 0x005c4740
extern int DYNSFX_IsSfxPlaying(unsigned int handle);                                                 // 0x005c4990
extern unsigned int DYNSFX_Update3DSound(cdc::Vector3* pos, unsigned int handle);                    // 0x005c4b10
extern void SRMUSIC_LoadMusic(int slot, const char* name, int fadeOut, int fadeIn);                  // 0x005cab50
extern void SRMUSIC_CueMusic(int slot, const char* name, int fade);                                  // 0x005cab80
extern void SRMUSIC_StopMusic();                                                                     // 0x005caba0
extern void SOUND_PauseAllSound();                                                                   // 0x005cbcc0
extern void SOUND_SetMicDistance(int dist, int time);                                                // 0x005ca900

// CDC Cinematics
extern int CDCCine_StartBlockingCine(const char* name, bool flag);                                   // 0x0041ec10
extern int CDCCine_StartAmbientCine(const char* name, bool flag);                                    // 0x0041ecd0
extern int CDCCine_StopCine(const char* name);                                                       // 0x0041e350
extern int CDCCine_StopAllCine();                                                                    // 0x0041e390
extern void CDCCine_Preload(const char* name);                                                       // 0x0041ea60
extern void CDCCine_DetachActorFromCineSpline(const char* name, Instance* instance);                  // 0x0041e650
extern int CDCCine_IsCinePlaying(const char* name);                                                  // 0x0041f220
extern int CDCCine_IsBlockingCinePlaying();                                                          // 0x0041e4c0
extern int CDCCine_IsAnyPlaying();                                                                   // 0x0041e300

// Enemy spawn helpers
extern void ENEMY_CreateJeepDriverIntroData(void* outData);                                          // 0x004b1d50
extern void ENEMY_CreateJeepGunnerIntroData(void* outData);                                          // 0x004b1db0
extern void ENEMY_CreateMeatTurretIntroData(void* outData);                                          // 0x004b1e10
extern void ENEMY_CreateBikerIntroData(void* outData);                                               // 0x004b1e70
extern void ENEMY_SetParent(Instance* host, BaseInstance* parent, Instance* child);                  // 0x004b1ed0
extern void BirthSplineVehicle(const char* name, Instance* splineInst, void* spawnData);             // 0x0042cd10
extern int OBJ_CheckObjectFamily(Object* object, uint16_t family);                                   // 0x00531800

// Math3D & Streaming helpers
extern void MATH3D_AngleMoveTowardf(float* val, float target, float step);                           // 0x00460c40
extern void MATH3D_RelativePositionf(cdc::Matrix* mat, cdc::Vector3* v, cdc::Vector3* p, cdc::Vector3* out); // 0x00460c70
extern int MATH3D_ConeDetectf(cdc::Vector3* vec, float x, float y);                                  // 0x00460d10
extern bool STREAM_GetPMarkerPos(cdc::Vector3* outPos, int streamUnitID, int pmarkerID);             // 0x005cf6a0
extern bool STREAM_GetPMarkerRot(cdc::Euler* outRot, int streamUnitID, int pmarkerID);               // 0x005cf740
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);                 // 0x005d3740
extern void STREAM_SendMessageToAttackWaveInstances(Level* level, unsigned int waveID, int msg, int data); // 0x005d0330
extern StreamUnit* STREAM_LoadUnconnectedLevel(const char* name);                                    // 0x005d5870
extern StreamUnit* STREAM_GetStreamUnitWithName(const char* name);                                  // 0x005d4440
extern void STREAM_RemoveAllObjectsNotInUse(StreamUnit* unit);                                       // 0x005d4400

// UI / Dialog / Save / Player helpers
extern void GAMELOOP_DisplayFrame(GameTracker* gt);                                                  // 0x004514e0
extern void GAMELOOP_RequestLevelChangeByName(const char* name, GameTracker* gt, int mode);          // 0x00452570
extern void CAMERA_SetProjDistance(Camera* camera, float dist);                                      // 0x0048e210
extern void localstr_reload();                                                                       // 0x004e4050
extern const char* localstr_get(int stringID);                                                       // 0x004e4060
extern void UIFadeGroupTriggerFadeOut(int group);                                                    // 0x004eae60
extern bool UIScreenManager_IsTopScreenClosing();                                                    // 0x004f71a0
extern void UIScreenManager_PushScreen(int16_t screenID, bool flag);                                 // 0x004f79d0
extern bool UIScreenManager_PushOKDialog(const char* msg, void (*cb)(void*), void* param, bool flag);// 0x004f7e90
extern void SAVE_RememberDialogue(const char* name);                                                 // 0x005c0660
extern int SAVE_GetCurrentChapter();                                                                 // 0x005bd990
extern void SAVE_SetDeadDeadBit(int id, bool val);                                                   // 0x005bedb0
extern void TERRAIN_FSFXStack_Set_Primary(uint32_t dtpid, int streamUnitID, float dist);             // 0x0046b900

// Input / Movie / Effects / RigidBody / Player
extern void INPUT_SaveControllers();                                                                 // 0x004e0590
extern void INPUT_RestoreControllers();                                                              // 0x004e05c0
extern void MOVIE_CloseAndInit();                                                                    // 0x0040f810
extern int MOVIE_Play(const char* name);                                                             // 0x00416470
extern void MOVIE_EndPlay();                                                                         // 0x004dee60
extern int InputActionMapper_GetImageIndex(InputActionMapper* mapper, int action);                   // 0x004e0e00
extern void FX_StartWetDirty(int a, int b, int c, int d, int e);                                     // 0x0044bd90
extern void FX_WetDirty_Make_Wet(bool wet);                                                          // 0x0044cd60
extern void FX_Increase_Dirty(int a, int b, int c);                                                  // 0x0044cd80
extern void MULTIBODY_Explosion(Instance* inst, const cdc::Vector3& pos, float rad, float imp, float a, unsigned int b, unsigned int c); // 0x00554ce0
extern void MULTIBODY_Throw(Body* body, float speed);                                                // 0x00552f30
extern void PLAYERCNTRL_Enable();                                                                    // 0x00463b40
extern void PLAYERCNTRL_Disable();                                                                   // 0x00463b50
extern int PLAYER_GetNextHeavyWeapon();                                                              // 0x005a1740
extern uint16_t PLAYER_GetInvHeavyWeaponClipAmmo();                                                  // 0x005a1780
extern void PLAYER_SetInvHeavyWeaponClipAmmo(uint16_t ammo);                                         // 0x005a17b0
extern uint16_t PLAYER_GetInvHeavyWeaponBankAmmo();                                                  // 0x005a17d0
extern void PLAYER_SetInvHeavyWeaponBankAmmo(uint16_t ammo);                                         // 0x005a1810
extern void razSetPlayerEventHistory(unsigned int flags);                                            // 0x005a3cf0
extern void Reward_CollectBronze();                                                                  // 0x00464a10
extern void Reward_CollectSilver();                                                                  // 0x00464a90
extern void Reward_CollectGold();                                                                    // 0x00464b20
extern void DRAW_DrawTriangles2DForceSort_Shim(int type, int mode, int a, int b, float c);           // 0x00406b40
extern int PLAYER_QueryHeavyWeaponState(Instance* instance);

// ============================================================================
// Module Globals (game/event.obj)
// ============================================================================

HintSystemStruct gHintSystem = {};                                // 0x010761d0 (PDB: 0x01076a10)
EventSound EventSounds[64] = {};                                  // 0x010761e0 (PDB: 0x01078a20)
char targetambientstreamname[64] = {};                            // 0x010766e0 (PDB: 0x01078f20)
char warpDestinationUnit[64] = {};                                // 0x01076720 (PDB: 0x01078f60)
char warpUnit[64] = {};                                           // 0x01076760 (PDB: 0x01078fa0)
char ambientsavedstreamname[64] = {};                             // 0x010767a0 (PDB: 0x01078fe0)
char ambientstreamname[64] = {};                                  // 0x010767e0 (PDB: 0x01079020)
int streamfadespeed = 0;                                          // 0x01076820 (PDB: 0x01079060)
char gMusicName[32] = {};                                         // 0x01076824 (PDB: 0x01079064)
int gHack = 0;                                                    // 0x0107684c (PDB: 0x01079180)
bool gSkipCinematic = false;                                      // 0x01076850 (PDB: 0x01079184)
MultiplexStream* ambientstream = nullptr;                         // 0x01076854 (PDB: 0x01079188)
int WaterInUse = 0;                                               // 0x01076858 (PDB: 0x0107918c)
_WaterLevelProcess WaterLevelArray[2] = {};                       // 0x01076860 (PDB: 0x01079190)
int streammode = 0;                                               // 0x010768a8 (PDB: 0x010791d8)
bool gDebugEnableKeyPad = false;                                  // 0x010768ac (PDB: 0x010791dc)
bool bMoviePlaying = false;                                       // 0x010768ad (PDB: 0x010791dd)
int eventHackyPaletteGroup = 0;                                   // 0x010768b0 (PDB: 0x010761e0)
int eventHackyPaletteParam = 0;                                   // 0x010768b4 (PDB: 0x010761e4)
uint32_t* g_eventVariables = nullptr;                             // 0x010769a8
EventSoundStream EventSoundStreams[8] = {};                       // 0x01077010 (PDB: 0x01079940)
float streamfadeval = 0.0f;                                       // 0x00f14520 (PDB: 0x00f16604)
uint16_t eventhandleCounter = 1;                                  // 0x00f14524 (PDB: 0x00f16608)
uint8_t currentSoundStreamEventHandle = 2;                        // 0x00f14528 (PDB: 0x00f1660c)
const char* prefixes[5] = {                                       // 0x00f14554 (PDB: 0x00f16638)
    "",
    "event_triggered\\",
    "stingers\\",
    "montages\\",
    "animation\\"
};
int lastPlaying = 0;                                              // 0x00f14568 (PDB: 0x00f1664c)
EventGlobalData s_eventGlobalData = {};                           // 0x010768c0 (PDB: 0x01079200)

namespace {

constexpr float kFrameRate = 30.0f;
constexpr float kInvFrameRate = 1.0f / 30.0f;
constexpr float kPi = 3.14159274f;
constexpr float kTwoPi = 6.28318548f;
constexpr float kInvTwoPi = 0.159154937f;
constexpr float kRadToDeg = 57.2957764f;
constexpr float kDegToRad = 0.0174532924f;
constexpr float kTimeToDieDefault = 450.0f;

int s_currentSubtitleStreamHandle = 0; // 0x00f12814
int gNoBarks = 0;                      // 0x010768b8 (tracked in event module bss)

int ResolveHintByControllerConfig(int p0, int p1, int p2, int p3)
{
    switch (static_cast<int>(GetGameValue(kControllerConfigValue))) {
    case 1: return p1;
    case 2: return p2;
    case 3: return p3;
    default: return p0;
    }
}

EventSound* ResolveEventSound(unsigned int handle)
{
    if ((handle & 0x10000u) == 0) {
        return nullptr;
    }
    const unsigned int idx = handle & 0xffffu;
    if (idx >= 64u) {
        return nullptr;
    }
    EventSound& slot = EventSounds[idx];
    if (slot.sound != 0 && slot.eventhandle == handle) {
        return &slot;
    }
    return nullptr;
}

void CopyBoundedString(char* dst, const char* src, size_t dstSize)
{
    if (dstSize == 0) {
        return;
    }
    if (src == nullptr) {
        dst[0] = '\0';
        return;
    }
    std::strncpy(dst, src, dstSize - 1);
    dst[dstSize - 1] = '\0';
}

bool TryCreateMultiplexStream(MultiplexStream*& outStream, const char* name, int8_t priority, int8_t blockingID)
{
    char fullName[256];
    for (int i = 0; i < 5; ++i) {
        std::snprintf(fullName, sizeof(fullName), "%s%s", prefixes[i], name);
        outStream = MultiplexStream::CreateSoundStream(fullName, priority, blockingID);
        if (outStream != nullptr) {
            return true;
        }
    }
    MainG2_ErrorHandler("Unable to create soundstream: %s", name);
    return false;
}

float WrapRadians2Pi(float turns)
{
    const float cycles = turns * kTwoPi * kInvTwoPi;
    return (cycles - std::floor(cycles)) * kTwoPi;
}

Instance* SpawnEnemyInstance(
    const char* objectName,
    float zRotDeg,
    float xRotDeg,
    cdc::Vector3* pos,
    cdc::Vector3* vel,
    int streamUnitID,
    IntroData* introData,
    int* outUniqueID)
{
    const int objID = OBTABLE_GetObjectID(const_cast<char*>(objectName));
    if (objID == 0) {
        if (outUniqueID != nullptr) {
            *outUniqueID = 0;
        }
        return nullptr;
    }

    Object* obj = OBTABLE_FindObject(objID);
    if (obj == nullptr) {
        return nullptr;
    }

    cdc::Euler rot;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = vel != nullptr ? MATH3D_AngleFromVector(vel) : zRotDeg * kDegToRad;
    (void)xRotDeg;

    Instance* spawned = INSTANCE_BirthObjectNoParent(
        static_cast<unsigned int>(streamUnitID),
        pos,
        &rot,
        introData,
        obj,
        0,
        1);
    if (outUniqueID != nullptr && spawned != nullptr) {
        *outUniqueID = spawned->introUniqueID;
    }
    return spawned;
}

void ApplyWaterStep(_WaterLevelProcess& water, float dt)
{
    water.curStep += dt;
    if (water.curStep > water.maxSteps) {
        water.curStep = water.maxSteps;
    }

    const float delta = (water.zValueTo - water.zValueFrom) * (water.curStep / water.maxSteps);
    water.terrainGroup->globalOffset.z = water.oldGlobalOffset + delta;
    water.terrainGroup->localOffset.z = water.zValueFrom + delta;

    if ((water.flags & 0x2) != 0) {
        water.streamUnit->level->waterZLevel = water.oldWaterZ + delta;
        water.streamUnit->level->terrain->UnitChangeFlags |= 0x1;
    }

    if (water.curStep >= water.maxSteps) {
        water.flags = 0;
    }
}

void SetWarpNoDumpFlag(const char* unitName, bool noDump)
{
    if (unitName[0] == '\0') {
        return;
    }
    StreamUnit* unit = STREAM_GetStreamUnitWithName(unitName);
    if (unit != nullptr) {
        if (noDump) {
            unit->unitFlags |= 0x1;
        } else {
            unit->unitFlags &= ~0x1;
        }
    }
}

void SetGoalTextAndRemember(GameTextIDType field, int textID)
{
    if (SAVE_GetCurrentChapter() >= 0) {
        SAVE_SetDeadDeadBit(0, true);
    }
    SetGameTextID(field, static_cast<int16_t>(textID));
    const char* text = localstr_get(textID);
    if (text != nullptr && text[0] != '\0') {
        SAVE_RememberDialogue(text);
    }
}

void SetGoalBitCompleted(uint32_t mask, bool completed)
{
    const int chapter = SAVE_GetCurrentChapter();
    if (chapter < 0) {
        return;
    }
    SAVE_SetDeadDeadBit(0, true);
    SaveGameFlow* flow = SAVE_GetSaveFlow(chapter);
    if (flow == nullptr) {
        return;
    }
    if (completed) {
        flow->goalCompletedFlags |= mask;
    } else {
        flow->goalCompletedFlags &= ~mask;
    }
}

bool SegmentVsBoxCheck(const cdc::Vector3& delta, int halfX, int halfY, int halfZ)
{
    const float hx = static_cast<float>(halfX / 2);
    const float hy = static_cast<float>(halfY / 2);
    const float hz = static_cast<float>(halfZ / 2);
    return delta.x <= hx && delta.x >= -hx &&
           delta.y <= hy && delta.y >= -hy &&
           delta.z <= hz && delta.z >= -hz;
}

cdc::Vector3 CalcUnitMarkerForceVector(const cdc::Euler& rot, int magnitude)
{
    cdc::Matrix mat;
    mat.Build_XYZOrder(rot);
    cdc::Vector3 dir = cdc::Vector3::Make(mat.col1.x, mat.col1.y, mat.col1.z);
    const float len = dir.Len3();
    const float scale = static_cast<float>(magnitude) / len;
    return cdc::Vector3::Make(dir.x * scale, dir.y * scale, dir.z * scale);
}

cdc::Vector3 CalcModelMarkerForceVector(Instance* instance, int markerID, int magnitude)
{
    cdc::Matrix mat;
    if (COLLIDE_GetHMarkerTransformFromID(instance, markerID, &mat, false) == 0) {
        mat.Identity();
    }
    cdc::Vector3 dir = cdc::Vector3::Make(mat.col1.x, mat.col1.y, mat.col1.z);
    const float len = dir.Len3();
    const float scale = static_cast<float>(magnitude) / len;
    return cdc::Vector3::Make(dir.x * scale, dir.y * scale, dir.z * scale);
}

void GetMarkerPositionOrOrigin(cdc::Vector3& outPos, Instance* instance, int markerID)
{
    cdc::Matrix mat;
    if (COLLIDE_GetHMarkerTransformFromID(instance, markerID, &mat, false) == 0) {
        mat.Identity();
    }
    outPos = cdc::Vector3::Make(mat.col3.x, mat.col3.y, mat.col3.z, mat.col3.w);
}

void DispatchForceMessage(
    Instance* instance,
    const cdc::Vector3* force,
    const cdc::Vector3* torque,
    const cdc::Vector3* point,
    const cdc::Vector3* impulse,
    BaseInstance* atom)
{
    int forceData = SetExternalForceData(11, nullptr, force, torque, point, impulse, atom);
    INSTANCE_Post(instance, 0x800083, forceData);
}

BaseInstance* QueryInstanceAtom(Instance* instance, int atomIdx)
{
    const int numAtoms = static_cast<int>(INSTANCE_Query(instance, 0x130));
    if (atomIdx >= numAtoms) {
        return nullptr;
    }
    auto** atoms = reinterpret_cast<BaseInstance**>(INSTANCE_Query(instance, 0x131));
    return atoms[atomIdx];
}

int WrapAngleDegFromDelta(float angleRad)
{
    const float turns = angleRad * kInvTwoPi;
    float wrapped = (turns - std::floor(turns)) * kTwoPi;
    if (wrapped > kPi) {
        wrapped -= kTwoPi;
    }
    return static_cast<int>(wrapped * kRadToDeg);
}

int CalcRelativeAngleToInstance(Instance* from, Instance* to, bool vertical)
{
    cdc::Matrix mat;
    mat.Build(from->rotation);
    cdc::Matrix invMat;
    cdc::OrthonormalInverse3x3(&invMat, mat);
    cdc::Vector3 delta = cdc::Vector3::Make(
        to->position.x - from->position.x,
        to->position.y - from->position.y,
        to->position.z - from->position.z);
    cdc::Vector3 localDelta = cdc::Mul3x4(invMat, delta);
    const float angle = vertical ? MATH3D_ElevationFromVector(&localDelta)
                                 : MATH3D_AngleFromVector(&localDelta);
    return WrapAngleDegFromDelta(angle);
}

uint32_t PackPostFilterColor(int r, int g, int b, bool setHighBit)
{
    uint32_t high = setHighBit ? (static_cast<uint32_t>(b) | 0xffff8000u) : static_cast<uint32_t>(b);
    return (((high << 8) | static_cast<uint32_t>(g)) << 8) | static_cast<uint32_t>(r);
}

} // namespace

// ============================================================================
// MultiSpline & cdc::RenderFSEffect methods owned by game/event.obj
// ============================================================================

// 0x0042b8d0 (PDB: 0x0042c6b0)
cdc::Vector3 MultiSpline::GetPoint() const
{
    if (positional == nullptr) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }
    return positional->GetPoint(curPositional);
}

// 0x0042b950 (PDB: 0x0042c730)
cdc::Vector3 MultiSpline::GetVelocity() const
{
    if (positional == nullptr) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    }
    return positional->GetVelocity(curPositional);
}

// 0x0042b9d0 (PDB: 0x0042c7b0)
void cdc::RenderFSEffect::Reset()
{
    for (int i = 0; i < 256; ++i) {
        const uint8_t val = static_cast<uint8_t>(i);
        sColourDOF.m_anBBRed[0][i] = val;
        sColourDOF.m_anBBRed[1][i] = 0;
        sColourDOF.m_anBBRed[2][i] = 0;
        sColourDOF.m_anBBGreen[0][i] = 0;
        sColourDOF.m_anBBGreen[1][i] = val;
        sColourDOF.m_anBBGreen[2][i] = 0;
        sColourDOF.m_anBBBlue[0][i] = 0;
        sColourDOF.m_anBBBlue[1][i] = 0;
        sColourDOF.m_anBBBlue[2][i] = val;

        sColourDOF.m_anSBRed[0][i] = val;
        sColourDOF.m_anSBRed[1][i] = 0;
        sColourDOF.m_anSBRed[2][i] = 0;
        sColourDOF.m_anSBGreen[0][i] = 0;
        sColourDOF.m_anSBGreen[1][i] = val;
        sColourDOF.m_anSBGreen[2][i] = 0;
        sColourDOF.m_anSBBlue[0][i] = 0;
        sColourDOF.m_anSBBlue[1][i] = 0;
        sColourDOF.m_anSBBlue[2][i] = val;

        sColourDOF.m_anDOFCurve[i] = 0xff;

        sFinish.m_anSBRed[0][i] = val;
        sFinish.m_anSBRed[1][i] = 0;
        sFinish.m_anSBRed[2][i] = 0;
        sFinish.m_anSBGreen[0][i] = 0;
        sFinish.m_anSBGreen[1][i] = val;
        sFinish.m_anSBGreen[2][i] = 0;
        sFinish.m_anSBBlue[0][i] = 0;
        sFinish.m_anSBBlue[1][i] = 0;
        sFinish.m_anSBBlue[2][i] = val;
    }

    sColourDOF.m_vBlur = 0.0f;
    sColourDOF.m_vAlpha = 0.0f;
    sColourDOF.m_nColour = 0x00ffffffu;
    sColourDOF.m_isUseZBuffer = false;
    sColourDOF.m_isColourConvertBackBuffer = false;
    sColourDOF.m_isEnabled = false;

    sFinish.m_vBlurStrength = 0.0f;
    sFinish.m_vBright = 0.0f;
    sFinish.m_isColourConvert = false;
    sFinish.m_isEnabled = false;

    sNoise.m_nColour = 0;
    sNoise.m_nMinAlpha = 0;
    sNoise.m_nMaxAlpha = 64;
    sNoise.m_nTexStep = 0;
    sNoise.m_isEnabled = false;

    sBloom.m_vBlurStrength = 0.0f;
    sBloom.m_vBright = 0.0f;
    sBloom.m_isEnabled = false;

    sFeedback.m_vFrontAlpha = 0.0f;
    sFeedback.m_vBackAlpha = 1.0f;
    sFeedback.m_vBlurStrength = 0.0f;
    sFeedback.m_vScaleX = 1.0f;
    sFeedback.m_vScaleY = 1.0f;
    sFeedback.m_vShearX = 0.0f;
    sFeedback.m_vShearY = 0.0f;
    sFeedback.m_nColour = 0x00ffffffu;
    sFeedback.m_isEnabled = false;

    sWater.m_vBlur = 0.0f;
    sWater.m_vAmplitude = 0.0f;
    sWater.m_vSpeed = 0.0f;
    sWater.m_nColour = 0x00ffffffu;
    sWater.m_isEnabled = false;
}

// ============================================================================
// Trackstream, Loads & Hints
// ============================================================================

// 0x0042bd00 (PDB: 0x0042cae0)
void TRACKSTREAM_SetNextStreamSequence(const char* name)
{
    TrackStream::SetNextSequence(name);
}

// 0x0042bd10 (PDB: 0x0042caf0)
bool TRACKSTREAM_IsStreamSequence(const char* name)
{
    return TrackStream::IsCurrSequence(name);
}

// 0x0042bd20 (PDB: 0x0042cb00)
bool TRACKSTREAM_IsNextUnit(const char* name)
{
    return TrackStream::IsNextComponent(name);
}

// 0x0042bd30 (PDB: 0x0042cb10)
int AreAnyLoadsPending()
{
    void* fs = GetResolveFileSystem();
    if (fs == nullptr) {
        return 0;
    }
    void* const* vt = *reinterpret_cast<void* const**>(fs);
    using StatusFn = int(__thiscall*)(void*);
    StatusFn fn = reinterpret_cast<StatusFn>(vt[0x18 / sizeof(void*)]);
    return fn(fs);
}

// 0x0042bd40 (PDB: 0x0042cb20)
void HINT_StartHint(int p0, int p1, int p2, int p3)
{
    const int hintID = ResolveHintByControllerConfig(p0, p1, p2, p3);
    theHintSystem.ShowHint(hintID);

    if ((GlobalSave->header.flags & 0x1u) == 0 && !g_demoPlaybackEnabled) {
        gHintSystem.flags = 3;
        gHintSystem.stringNumber = 0;
        gHintSystem.hintNumber = hintID;
        gHintSystem.fadeTimer = 15.0f;
        if (gameTrackerX.playerInstance != nullptr) {
            gHintSystem.spawningUnitID = static_cast<Instance*>(gameTrackerX.playerInstance)->currentStreamUnitID;
        }
    }
}

// 0x0042bdc0 (PDB: 0x0042cba0)
void HINT_StartImportantHint(int p0, int p1, int p2, int p3)
{
    theHintSystem.ShowImportantHint(ResolveHintByControllerConfig(p0, p1, p2, p3));
}

// 0x0042be20 (PDB: 0x0042cc00)
void HINT_StartModalHint(int p0, int p1, int p2, int p3)
{
    theHintSystem.ShowModalHint(ResolveHintByControllerConfig(p0, p1, p2, p3), false);
}

// 0x0042be80 (PDB: 0x0042cc60)
void HINT_StartQueryHint(int p0, int p1, int p2, int p3)
{
    theHintSystem.ShowQueryHint(ResolveHintByControllerConfig(p0, p1, p2, p3), false);
}

// 0x0042bee0 (PDB: 0x0042ccc0)
void HINT_KillSpecificHint(int p0, int p1, int p2, int p3)
{
    const int hintID = ResolveHintByControllerConfig(p0, p1, p2, p3);
    if (theHintSystem.GetCurrentHint() == hintID) {
        theHintSystem.HideCurrentHint();
    }
}

// 0x0042bf30 (PDB: 0x0042cd10)
int HINT_GetCurrentHint()
{
    return theHintSystem.GetCurrentHint();
}

// 0x0042bf40 (PDB: 0x0042cd20)
int HINT_GetQueryHintResult(int p0, int p1, int p2, int p3)
{
    const int hintID = ResolveHintByControllerConfig(p0, p1, p2, p3);
    if (theHintSystem.GetCurrentHint() == hintID) {
        return theHintSystem.GetQueryHintResult();
    }
    return 0;
}

// 0x0042bf90 (PDB: 0x0042cd70)
bool HINT_CheckCurrentHint(int p0, int p1, int p2, int p3)
{
    return theHintSystem.GetCurrentHint() == ResolveHintByControllerConfig(p0, p1, p2, p3);
}

// ============================================================================
// Event Init, Sound Groups & Dynamic SFX
// ============================================================================

// 0x0042c010 (PDB: 0x0042cdf0)
void EVENT_Init()
{
    std::memset(&gHintSystem, 0, sizeof(gHintSystem));
    WaterInUse = 0;
    s_eventGlobalData.camera = &theCamera;
    globalBendMode = 0;
    ambientstream = nullptr;
    ambientstreamname[0] = '\0';
    targetambientstreamname[0] = '\0';
    ambientsavedstreamname[0] = '\0';
    streamfadeval = 4096.0f;
}

// 0x0042c070 (PDB: 0x0042cf80)
void EVENT_SoundGroupSetVolume(int group, int volume, int timeMs)
{
    gSoundGroups.SetVolume(group, static_cast<float>(volume) * 0.01f, static_cast<float>(timeMs) * kInvFrameRate);
}

// 0x0042c0a0 (PDB: 0x0042cfb0)
void EVENT_SoundGroupSetPitch(int group, int pitch, int timeMs)
{
    gSoundGroups.SetPitch(group, static_cast<float>(pitch), static_cast<float>(timeMs) * kInvFrameRate);
}

// 0x0042c0d0 (PDB: 0x0042cfe0)
void EVENT_SoundGroupChangeVolume(int group, int volume, int timeMs)
{
    gSoundGroups.ChangeVolume(group, static_cast<float>(volume) * 0.01f, static_cast<float>(timeMs) * kInvFrameRate);
}

// 0x0042c100 (PDB: 0x0042d010)
void EVENT_SoundGroupChangePitch(int group, int pitch, int timeMs)
{
    gSoundGroups.ChangePitch(group, static_cast<float>(pitch), static_cast<float>(timeMs) * kInvFrameRate);
}

// 0x0042c130 (PDB: 0x0042d040)
EventSound* EVENT_NewSound()
{
    for (int i = 0; i < 64; ++i) {
        if (EventSounds[i].sound == 0) {
            EventSounds[i].eventhandle = (static_cast<unsigned int>(eventhandleCounter) << 16) | static_cast<unsigned int>(i);
            eventhandleCounter = static_cast<uint16_t>(eventhandleCounter + 2);
            return &EventSounds[i];
        }
    }
    return nullptr;
}

// 0x0042c180 (PDB: 0x0042d090)
void EVENT_ProcessSounds()
{
    for (int i = 0; i < 64; ++i) {
        EventSound& s = EventSounds[i];
        if (s.sound == 0) {
            continue;
        }
        if (DYNSFX_IsSfxPlaying(s.sound) == 0) {
            s.sound = 0;
            s.instance = nullptr;
            s.eventhandle = 0;
            continue;
        }
        if (s.streamUnitID != 0 && STREAM_GetStreamUnitWithID(s.streamUnitID) == nullptr) {
            DYNSFX_StopSfx(s.sound);
            s.sound = 0;
            s.instance = nullptr;
            s.eventhandle = 0;
            continue;
        }
        if (s.instance != nullptr) {
            if (s.instance->instanceID != s.instanceID) {
                DYNSFX_StopSfx(s.sound);
                s.sound = 0;
                s.instance = nullptr;
                s.eventhandle = 0;
            } else {
                DYNSFX_Update3DSound(&s.instance->position, s.sound);
            }
        }
    }
}

// 0x0042c250 (PDB: 0x0042d160)
unsigned int EVENT_CreateSound(unsigned int soundID, int streamUnitID)
{
    if (nosound != 0) {
        return 0;
    }
    EventSound* slot = EVENT_NewSound();
    if (slot == nullptr) {
        return 0;
    }
    slot->sound = DYNSFX_StartSfx(soundID);
    slot->streamUnitID = streamUnitID;
    slot->instance = nullptr;
    if (slot->sound == 0) {
        slot->eventhandle = 0;
    }
    return slot->eventhandle;
}

// 0x0042c290 (PDB: 0x0042d400+ / 0x00430c80)
void EVENT_PlaySound(unsigned int handle, Instance* instance)
{
    EventSound* slot = ResolveEventSound(handle);
    if (slot == nullptr || instance == nullptr) {
        return;
    }
    slot->instance = instance;
    slot->instanceID = instance->instanceID;
    DYNSFX_Update3DSound(&instance->position, slot->sound);
}

// 0x0042c300 (PDB: 0x00430cf0)
void EVENT_StopSound(unsigned int handle)
{
    EventSound* slot = ResolveEventSound(handle);
    if (slot == nullptr) {
        return;
    }
    DYNSFX_StopSfx(slot->sound);
    slot->sound = 0;
    slot->eventhandle = 0;
}

// 0x0042c350 (PDB: 0x00430d40)
int EVENT_IsSoundPlaying(unsigned int handle)
{
    EventSound* slot = ResolveEventSound(handle);
    if (slot == nullptr) {
        return 0;
    }
    return DYNSFX_IsSfxPlaying(slot->sound) != 0 ? 1 : 0;
}

// ============================================================================
// EventSoundStreams & Cinematics
// ============================================================================

// 0x0042c390 (PDB: 0x0042d1a0)
EventSoundStream* _Impl_FindSoundStream(int handle)
{
    if (handle == 0) {
        return nullptr;
    }
    for (int i = 0; i < 8; ++i) {
        if (EventSoundStreams[i].eventhandle == handle && EventSoundStreams[i].soundstream != nullptr) {
            return &EventSoundStreams[i];
        }
    }
    return nullptr;
}

// 0x0042c3d0 (PDB: 0x0042d230)
int EVENT_CreateSoundStreamWithPriority(const char* name, int streamUnitID, int8_t priority, int8_t blockingID)
{
    if (nosound != 0) {
        return 0;
    }
    int slotIdx = -1;
    for (int i = 0; i < 8; ++i) {
        if (EventSoundStreams[i].soundstream == nullptr) {
            slotIdx = i;
            break;
        }
    }
    if (slotIdx < 0) {
        return 0;
    }

    EventSoundStream& slot = EventSoundStreams[slotIdx];
    slot.streamUnitID = streamUnitID;
    TryCreateMultiplexStream(slot.soundstream, name, priority, blockingID);
    const auto* soundWrap = reinterpret_cast<const GlobalSoundWrapper*>(globalSoundInfo);
    if (slot.soundstream != nullptr && soundWrap != nullptr && soundWrap->bufferInfo != nullptr) {
        slot.soundstream->PreBuffer(soundWrap->bufferInfo->streamBufferSize);
    }

    slot.eventhandle = static_cast<int8_t>(currentSoundStreamEventHandle);
    currentSoundStreamEventHandle = static_cast<uint8_t>(currentSoundStreamEventHandle + 2);
    slot.maxVolume = -1;
    slot.minVolDist = -1;
    slot.usePosition = false;
    slot.timeToDie = kTimeToDieDefault;
    return slot.eventhandle;
}

// 0x0042c520 (PDB: 0x0042d3a0)
int EVENT_CreateSoundStream(const char* name, int streamUnitID)
{
    return EVENT_CreateSoundStreamWithPriority(name, streamUnitID, 0, -1);
}

// 0x0042c540 (PDB: 0x0042d3c0)
int EVENT_DumpSoundStream(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr) {
        return 0;
    }
    MultiplexStream::Destroy(slot->soundstream);
    slot->soundstream = nullptr;
    slot->eventhandle = 0;
    return 1;
}

// 0x0042c580 (PDB: 0x0042d400)
void EVENT_PlaySoundStream(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot != nullptr) {
        slot->soundstream->Play();
    }
}

// 0x0042c5a0 (PDB: 0x0042d420)
void EVENT_PositionSoundStream(int handle, cdc::Vector3* pos, int maxVol, int minVolDist)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot != nullptr && pos != nullptr) {
        slot->usePosition = true;
        slot->position = *pos;
        slot->minVolDist = (maxVol == -1) ? 127 : maxVol;
        slot->maxVolume = minVolDist;
    }
}

// 0x0042c5f0 (PDB: 0x0042d470)
const char* EVENT_GetSoundStreamName(int handle)
{
    (void)handle;
    return "";
}

// 0x0042c600 (PDB: 0x0042d490)
int EVENT_AnySoundStreamPlaying()
{
    for (int i = 0; i < 8; ++i) {
        if (EventSoundStreams[i].soundstream != nullptr) {
            return 1;
        }
    }
    return 0;
}

// 0x0042c620 (PDB: 0x0042d4b0)
int EVENT_IsSoundStreamPlaying(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr) {
        return 0;
    }
    slot->timeToDie = kTimeToDieDefault;
    return slot->soundstream->IsPlaying() ? 1 : 0;
}

// 0x0042c650 (PDB: 0x0042d4e0)
bool EVENT_IsCinematicActuallyPlaying(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr) {
        return false;
    }
    slot->timeToDie = kTimeToDieDefault;
    return slot->soundstream != nullptr && slot->soundstream->IsActuallyPlaying();
}

// 0x0042c690 (PDB: 0x0042d520)
int EVENT_IsSoundStreamPastPosition(int handle, int pos)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr) {
        return 0;
    }
    if (pos > 0) {
        if (static_cast<float>(pos) >= slot->soundstream->GetMediaTime()) {
            return 0;
        }
        return 1;
    }
    const float remaining = slot->soundstream->GetTotalMediaTime() - slot->soundstream->GetMediaTime();
    return (static_cast<float>(-pos) <= remaining) ? 0 : 1;
}

// 0x0042c710 (PDB: 0x0042d7c0)
int EVENT_IsSoundStreamCueing(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr) {
        return 0;
    }
    return slot->soundstream->IsCueing() ? 1 : 0;
}

// 0x0042c710 (PDB ICF)
int EVENT_IsCinematicCueing(int handle)
{
    return EVENT_IsSoundStreamCueing(handle);
}

// 0x0042c730 (PDB: 0x0042d5a0)
void EVENT_SoundStreamForceSubtitle(int handle, bool force)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot != nullptr) {
        slot->soundstream->forceSubtitle = force;
    }
}

// 0x0042c760 (PDB: 0x0042d5d0)
void EVENT_CinematicForceSubtitle(bool force)
{
    EVENT_SoundStreamForceSubtitle(s_currentSubtitleStreamHandle, force);
}

// 0x0042c790 (PDB: 0x0042d600)
int EVENT_StartBlockingCine(const char* name, bool flag)
{
    return CDCCine_StartBlockingCine(name, flag);
}

// 0x0042c7a0 (PDB: 0x0042d610)
int EVENT_StartAmbientCine(const char* name, bool flag)
{
    return CDCCine_StartAmbientCine(name, flag);
}

// 0x0042c7b0 (PDB: 0x0042d620)
int EVENT_StopCine(const char* name)
{
    return CDCCine_StopCine(name);
}

// 0x0042c7c0 (PDB: 0x0042d630)
int EVENT_StopAllCine()
{
    return CDCCine_StopAllCine();
}

// 0x0042c7d0 (PDB: 0x0042d640)
int EVENT_PreloadCine(const char* name)
{
    CDCCine_Preload(name);
    return 0;
}

// 0x0042c7e0 (PDB: 0x0042d650)
int EVENT_CreateCinematic(const char* name, int streamUnitID)
{
    if (nosound != 0) {
        return 0;
    }
    int slotIdx = -1;
    for (int i = 0; i < 8; ++i) {
        if (EventSoundStreams[i].soundstream == nullptr) {
            slotIdx = i;
            break;
        }
    }
    if (slotIdx < 0) {
        return 0;
    }

    EventSoundStream& slot = EventSoundStreams[slotIdx];
    slot.streamUnitID = streamUnitID;
    slot.soundstream = MultiplexStream::CreateCinematicStream(name);
    if (slot.soundstream == nullptr) {
        MainG2_ErrorHandler("Unable to create cinstream: %s", name);
    }
    const auto* soundWrap = reinterpret_cast<const GlobalSoundWrapper*>(globalSoundInfo);
    if (slot.soundstream != nullptr && soundWrap != nullptr && soundWrap->bufferInfo != nullptr) {
        slot.soundstream->PreBuffer(soundWrap->bufferInfo->cineBufferSize);
    }

    slot.eventhandle = static_cast<int8_t>(currentSoundStreamEventHandle);
    currentSoundStreamEventHandle = static_cast<uint8_t>(currentSoundStreamEventHandle + 2);
    slot.maxVolume = -1;
    slot.minVolDist = -1;
    slot.usePosition = false;
    slot.timeToDie = kTimeToDieDefault;
    return slot.eventhandle;
}

// 0x0042c8a0 (PDB: 0x0042d720)
int EVENT_IsCinematicPlaying(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr) {
        return 0;
    }
    slot->timeToDie = kTimeToDieDefault;
    return slot->soundstream->IsPlaying() ? 1 : 0;
}

// 0x0042c8d0 (PDB: 0x0042d750)
void EVENT_PlayCinematic(int handle)
{
    gHack = handle;
    EVENT_PlaySoundStream(handle);
}

// 0x0042c8f0 (PDB: 0x0042d770)
void EVENT_StopSoundStream(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr) {
        return;
    }
    if (gHack == slot->eventhandle) {
        gHack = 0;
    }
    MultiplexStream::Destroy(slot->soundstream);
    slot->soundstream = nullptr;
    slot->eventhandle = 0;
}

// 0x0042c8f0 (PDB ICF)
void EVENT_StopCinematic(int handle)
{
    EVENT_StopSoundStream(handle);
}

// 0x0042c940 (PDB: 0x0042d7e0)
void EVENT_SetCinematicPosition(Instance* instance, int streamUnitID, int introUniqueID, float* offsetAndRot)
{
    if (instance == nullptr) {
        std::printf("ERROR!!! Tried to set the position of a non-existent instance!\n");
        return;
    }

    Intro* anchor = INSTANCE_FindIntro(streamUnitID, introUniqueID);
    if (anchor == nullptr) {
        std::printf("ERROR!!! Can't find anchor (id=%d) in EVENT_SetCinematicPosition\n", introUniqueID);
        return;
    }

    cdc::Vector3 pos = cdc::Vector3::Make(
        anchor->position.x + offsetAndRot[0],
        anchor->position.y + offsetAndRot[1],
        anchor->position.z + offsetAndRot[2]);
    STREAM_SetInstancePosition(instance, pos);
    INSTANCE_SetCurrentStreamUnitID(instance, streamUnitID);

    cdc::Euler rot;
    rot.x = WrapRadians2Pi(offsetAndRot[3]);
    rot.y = WrapRadians2Pi(offsetAndRot[4]);
    rot.z = WrapRadians2Pi(offsetAndRot[5]);
    INSTANCE_SetRotation(instance, rot);
}

// 0x0042ca90 (PDB: 0x0042d930)
void EVENT_DetachActorFromCineSpline(const char* name, Instance* instance)
{
    CDCCine_DetachActorFromCineSpline(name, instance);
}

// 0x0042caa0 (PDB: 0x0042d940)
float GetCinematicTotalMediaTime(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr || slot->soundstream == nullptr) {
        return 0.0f;
    }
    return slot->soundstream->GetTotalMediaTime() * kInvFrameRate;
}

// 0x0042cad0 (PDB: 0x0042d970)
float GetCinematicMediaTime(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    if (slot == nullptr || slot->soundstream == nullptr) {
        return 0.0f;
    }
    return slot->soundstream->GetMediaTime() * kInvFrameRate;
}

// 0x0042f6f0 (PDB: 0x00430670)
MultiplexStream* EVENT_FindMultiplexStream(int handle)
{
    EventSoundStream* slot = _Impl_FindSoundStream(handle);
    return slot != nullptr ? slot->soundstream : nullptr;
}

// 0x0042fcd0 (PDB: 0x00430d80)
void EVENT_ProcessSoundStreams()
{
    if (gSkipCinematic) {
        gSkipCinematic = false;
        if (gameTrackerX.activeCinematic != nullptr) {
            reinterpret_cast<MultiplexStream*>(gameTrackerX.activeCinematic)->Skip();
        }
    }

    for (int i = 0; i < 8; ++i) {
        EventSoundStream& slot = EventSoundStreams[i];
        if (slot.soundstream == nullptr) {
            continue;
        }

        if (slot.soundstream->IsCueing()) {
            slot.timeToDie -= gameTrackerX.timeMult;
            if (slot.timeToDie <= 0.0f) {
                MultiplexStream::Destroy(slot.soundstream);
                slot.soundstream = nullptr;
                slot.eventhandle = 0;
                continue;
            }
        }

        if (slot.streamUnitID != 0 && STREAM_GetStreamUnitWithID(slot.streamUnitID) == nullptr) {
            if (gHack == slot.eventhandle) {
                gHack = 0;
                EVENT_RestartMusic();
            }
            MultiplexStream::Destroy(slot.soundstream);
            slot.soundstream = nullptr;
            slot.eventhandle = 0;
            continue;
        }

        if (!slot.soundstream->IsPlaying()) {
            if (gHack == slot.eventhandle) {
                gHack = 0;
                if (gMusicName[0] != '\0') {
                    SRMUSIC_LoadMusic(0, gMusicName, 60, 60);
                }
            }
            MultiplexStream::Destroy(slot.soundstream);
            slot.soundstream = nullptr;
            slot.eventhandle = 0;
            continue;
        }

        if (slot.usePosition) {
            slot.soundstream->Set3DPosition(&slot.position, slot.maxVolume, slot.minVolDist);
        } else {
            const int vol = (slot.maxVolume == -1) ? 0x8000 : (slot.maxVolume << 8);
            slot.soundstream->SetVolume(vol, vol);
        }
    }
}

// ============================================================================
// Enemy / Vehicle Spawners
// ============================================================================

struct TurretGroundSpawnData {
    const char* objectName;
    int flags;
    int zRotDeg;
    int xRotDeg;
};

struct SplineVehicleSpawnData {
    const char* vehicleObjectName;
    const char* driverObjectName;
    uint8_t pad08[8];
    int param0;
    int param1;
    int param2;
    int param3;
};

struct HelicopterSpawnData {
    const char* heliObjectName;
    uint8_t pad04[8];
    const char* gunnerObjectName;
};

struct JeepSpawnData {
    const char* driverObjectName;
    uint8_t pad04[4];
    const char* gunnerObjectName;
    uint8_t pad0c[0x14];
    int gunnerParam0;
    int gunnerParam1;
};

// 0x0042cc00 (PDB: 0x0042daa0)
void EVENT_SpawnMeatTurretGround(const char* objectName, int streamUnitID, int pmarkerID, int* outID)
{
    cdc::Vector3 pos;
    cdc::Euler rot;
    STREAM_GetPMarkerPos(&pos, streamUnitID, pmarkerID);
    STREAM_GetPMarkerRot(&rot, streamUnitID, pmarkerID);
    cdc::Vector3 forward = MATH3D_ConvertAngleToVector(rot.z);

    uint8_t introBuf[0x34];
    ENEMY_CreateMeatTurretIntroData(introBuf);
    Instance* spawned = SpawnEnemyInstance(
        objectName,
        0.0f,
        0.0f,
        &pos,
        &forward,
        streamUnitID,
        reinterpret_cast<IntroData*>(introBuf),
        outID);
    if (spawned != nullptr) {
        spawned->introData = nullptr;
    }
}

// 0x0042cce0 (PDB: 0x0042db80)
bool EVENT_SpawnEnemyIsDead(int instanceID)
{
    Instance* inst = INSTANCE_Find(instanceID);
    return inst != nullptr && (inst->iflags & 0x800000) != 0;
}

// 0x0042cef0 (PDB: 0x0042dd90)
void EVENT_SpawnHelicopter(Instance* splineInst, void* spawnData)
{
    const auto* data = static_cast<const HelicopterSpawnData*>(spawnData);
    Instance* heli = reinterpret_cast<Instance*>(const_cast<HelicopterSpawnData*>(data));
    BirthSplineVehicle(data->heliObjectName, splineInst, const_cast<void*>(spawnData));

    if (data->gunnerObjectName == nullptr) {
        return;
    }
    const int objID = OBTABLE_GetObjectID(const_cast<char*>(data->gunnerObjectName));
    if (objID == 0) {
        return;
    }
    Object* gunnerObj = OBTABLE_FindObject(objID);
    if (gunnerObj == nullptr) {
        return;
    }

    cdc::Vector3 zeroVec = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Euler zeroRot;
    zeroRot.SetZero();
    Instance* gunner = INSTANCE_BirthObjectNoParent(
        static_cast<unsigned int>(splineInst->currentStreamUnitID),
        &zeroVec,
        &zeroRot,
        nullptr,
        gunnerObj,
        0,
        1);
    if (gunner != nullptr) {
        INSTANCE_Post(heli, 0x8000bf, reinterpret_cast<int>(gunner));
    }
}

// 0x0042cfc0 (PDB: 0x0042de60)
void EVENT_SpawnBiker(Instance* splineInst, void* spawnData)
{
    uint8_t introBuf[0x4c];
    ENEMY_CreateBikerIntroData(introBuf);
    const auto* data = static_cast<const SplineVehicleSpawnData*>(spawnData);
    BirthSplineVehicle(data->vehicleObjectName, splineInst, introBuf);
}

// 0x0042cff0 (PDB: 0x0042de90)
void EVENT_SpawnJeep(Instance* splineInst, void* spawnData, int* outGunnerID)
{
    uint8_t driverBuf[0x4c];
    ENEMY_CreateJeepDriverIntroData(driverBuf);
    const auto* data = static_cast<const JeepSpawnData*>(spawnData);
    BirthSplineVehicle(data->driverObjectName, splineInst, driverBuf);

    if (data->gunnerObjectName == nullptr || data->gunnerObjectName[0] == '\0') {
        return;
    }

    uint8_t gunnerBuf[0x4c];
    ENEMY_CreateJeepGunnerIntroData(gunnerBuf);

    Instance* gunner = SpawnEnemyInstance(
        data->gunnerObjectName,
        static_cast<float>(data->gunnerParam0),
        static_cast<float>(data->gunnerParam1),
        nullptr,
        nullptr,
        splineInst->currentStreamUnitID,
        reinterpret_cast<IntroData*>(gunnerBuf),
        outGunnerID);
    if (gunner != nullptr) {
        gunner->introData = nullptr;
    }
    INSTANCE_Post(splineInst, 0x2010009, reinterpret_cast<int>(gunner));
}

// 0x0042fe60 (PDB: 0x00430ef0)
void EVENT_SpawnMeatTurret(Instance* hostInst, void* spawnData, int* outID)
{
    const auto* data = static_cast<const TurretGroundSpawnData*>(spawnData);
    cdc::Matrix markerMat;
    BaseInstance* markerInst = hostInst;
    COLLIDE_GetHMarkerTransformFromID(&markerInst, hostInst, data->flags, &markerMat, false);

    uint8_t introBuf[0x34];
    ENEMY_CreateMeatTurretIntroData(introBuf);

    cdc::Vector3 markerPos = cdc::Vector3::Make(markerMat.col3.x, markerMat.col3.y, markerMat.col3.z, markerMat.col3.w);
    Instance* turret = SpawnEnemyInstance(
        data->objectName,
        static_cast<float>(data->zRotDeg),
        static_cast<float>(data->xRotDeg),
        &markerPos,
        nullptr,
        hostInst->currentStreamUnitID,
        reinterpret_cast<IntroData*>(introBuf),
        outID);
    if (turret != nullptr) {
        turret->introData = nullptr;
        ENEMY_SetParent(hostInst, markerInst, turret);
    }
}

// ============================================================================
// Ambient Audio, Moving Water & Event Variable Storage
// ============================================================================

// 0x0042d060 (PDB: 0x0042df00)
void EVENT_PlayAmbient(const char* name, int fadeTime)
{
    if (nosound != 0) {
        return;
    }

    const int minFade = (fadeTime < 15) ? 15 : fadeTime;

    if (streammode == 0) {
        if (std::strcmp(ambientstreamname, name) == 0) {
            return;
        }
        CopyBoundedString(targetambientstreamname, name, sizeof(targetambientstreamname));
        if (ambientstream == nullptr) {
            streammode = 2;
            return;
        }
        streamfadespeed = 0x8000 / minFade;
        streammode = 1;
        return;
    }

    if (streammode == 3) {
        if (std::strcmp(ambientstreamname, name) == 0) {
            return;
        }
        CopyBoundedString(targetambientstreamname, name, sizeof(targetambientstreamname));
        streamfadespeed = 0x8000 / minFade;
        streammode = 1;
        return;
    }

    if (streammode == 1) {
        if (std::strcmp(ambientstreamname, name) == 0) {
            targetambientstreamname[0] = '\0';
            streammode = 3;
        } else {
            CopyBoundedString(targetambientstreamname, name, sizeof(targetambientstreamname));
        }
        return;
    }

    if (streammode == 2) {
        if (std::strlen(name) > 2) {
            CopyBoundedString(targetambientstreamname, name, sizeof(targetambientstreamname));
        } else {
            streammode = 0;
        }
    }
}

// 0x0042d1b0 (PDB: 0x0042e050)
void EVENT_AmbientUpdate()
{
    if (ambientstream != nullptr) {
        const int vol = static_cast<int>(streamfadeval);
        ambientstream->SetVolume(vol, vol);
    }

    if (streammode == 1) {
        streamfadeval -= static_cast<float>(streamfadespeed) * gameTrackerX.timeMult;
        if (streamfadeval <= 0.0f) {
            streamfadeval = 0.0f;
            if (ambientstream != nullptr) {
                MultiplexStream::Destroy(ambientstream);
                ambientstreamname[0] = '\0';
                ambientstream = nullptr;
            }
            streammode = (std::strlen(targetambientstreamname) >= 2) ? 2 : 0;
        }
        return;
    }

    if (streammode == 3) {
        streamfadeval += static_cast<float>(streamfadespeed) * gameTrackerX.timeMult;
        if (streamfadeval >= 32767.0f) {
            streammode = 0;
            streamfadeval = 32767.0f;
        }
        return;
    }

    if (streammode == 2) {
        ambientstream = MultiplexStream::CreateSoundStream(targetambientstreamname, 70, -1);
        if (ambientstream == nullptr) {
            MainG2_ErrorHandler("Unable to create soundstream: %s", targetambientstreamname);
        }
        const auto* soundWrap = reinterpret_cast<const GlobalSoundWrapper*>(globalSoundInfo);
        if (ambientstream != nullptr && soundWrap != nullptr && soundWrap->bufferInfo != nullptr) {
            ambientstream->PreBuffer(soundWrap->bufferInfo->streamBufferSize);
            ambientstream->Play();
        }
        streamfadeval = 32767.0f;
        CopyBoundedString(ambientstreamname, targetambientstreamname, sizeof(ambientstreamname));
        targetambientstreamname[0] = '\0';
        streammode = 0;
    }
}

// 0x0042d320 (PDB: 0x0042e1c0)
void EVENT_DumpAmbient()
{
    gHack = 0;
    for (int i = 0; i < 8; ++i) {
        if (EventSoundStreams[i].soundstream != nullptr) {
            MultiplexStream::Destroy(EventSoundStreams[i].soundstream);
            EventSoundStreams[i].soundstream = nullptr;
            EventSoundStreams[i].eventhandle = 0;
        }
    }
    if (ambientstream != nullptr) {
        MultiplexStream::Destroy(ambientstream);
        ambientstream = nullptr;
        streammode = 0;
        streamfadeval = 4096.0f;
        ambientstreamname[0] = '\0';
        targetambientstreamname[0] = '\0';
    }
}

// 0x0042d390 (PDB: 0x0042e230)
void EVENT_ProcessMovingWater()
{
    if (WaterInUse == 0) {
        return;
    }

    bool anyActive = false;
    for (int i = 0; i < 2; ++i) {
        if ((WaterLevelArray[i].flags & 0x1) != 0) {
            anyActive = true;
            ApplyWaterStep(WaterLevelArray[i], gameTrackerX.timeMult);
        }
    }
    if (!anyActive) {
        WaterInUse = 0;
    }
}

// 0x0042d880 (PDB: 0x0042e7c0)
void EVENT_StartWaterMove(TerrainGroup* terrainGroup, StreamUnit* streamUnit, int zValueTo, int maxSteps)
{
    for (int i = 0; i < 2; ++i) {
        if ((WaterLevelArray[i].flags & 0x1) != 0 && WaterLevelArray[i].terrainGroup == terrainGroup) {
            WaterLevelArray[i].flags &= ~0x1;
        }
    }

    for (int i = 0; i < 2; ++i) {
        if ((WaterLevelArray[i].flags & 0x1) == 0) {
            _WaterLevelProcess& slot = WaterLevelArray[i];
            slot.terrainGroup = terrainGroup;
            slot.streamUnit = streamUnit;
            slot.oldWaterZ = streamUnit->level->waterZLevel;
            slot.oldGlobalOffset = terrainGroup->globalOffset.z;
            slot.zValueFrom = terrainGroup->localOffset.z;
            slot.zValueTo = static_cast<float>(zValueTo);
            slot.maxSteps = static_cast<float>(maxSteps);
            slot.curStep = 0.0f;
            WaterInUse = 1;
            slot.flags = 3;
            return;
        }
    }
}

// 0x0042dbc0 (PDB: 0x0042eb00)
void EVENT_RelocateMovingWater(StreamUnit* unit, const cdc::Vector3& offset)
{
    for (int i = 0; i < 2; ++i) {
        if ((WaterLevelArray[i].flags & 0x1) != 0 && WaterLevelArray[i].streamUnit == unit) {
            WaterLevelArray[i].oldWaterZ += offset.z;
            WaterLevelArray[i].oldGlobalOffset += offset.z;
        }
    }
}

// 0x0042d540 (PDB: 0x0042e3e0)
void EVENT_ProcessUnitEventVariableStorage(StreamUnit* unit)
{
    struct EventVarStorageEntry {
        uint16_t varIndex;
        uint16_t pad;
        int defaultVal;
        int easyVal;
        int hardVal;
    };

    dtp::UnitData* unitData = unit->level->pUnitData;
    const int difficulty = static_cast<int>(GetGameValue(kGameDifficultyValue));
    if (unitData == nullptr || unitData->m_numEventVariableStorage == 0) {
        return;
    }

    const auto* entries = static_cast<const EventVarStorageEntry*>(unitData->m_pEventVariableStorage);
    for (uint32_t i = 0; i < unitData->m_numEventVariableStorage; ++i) {
        int val = entries[i].defaultVal;
        if (difficulty == 0 && entries[i].easyVal != 0) {
            val = entries[i].easyVal;
        } else if (difficulty == 2 && entries[i].hardVal != 0) {
            val = entries[i].hardVal;
        }
        g_eventVariables[entries[i].varIndex] = static_cast<uint32_t>(val);
    }
}

// ============================================================================
// Terrain, Splines, Parenting, Triggers & Instances
// ============================================================================

// 0x0042d530 (PDB: 0x0042e3d0)
void EVENT_InstanceSplineSet(Instance* instance, int frame)
{
    SCRIPT_InstanceSplineSet(instance, static_cast<float>(frame));
}

void EVENT_InstanceSetFrame(Instance* instance, int frame)
{
    EVENT_InstanceSplineSet(instance, frame);
}

// 0x0042d5b0 (PDB: 0x0042e450)
void EVENT_LinkInstanceToBSP(Instance* instance)
{
    if (instance == nullptr) {
        return;
    }
    Intro* intro = instance->intro;
    if (intro != nullptr && intro->attachedVMO != nullptr) {
        instance->LinkParent = nullptr;
        instance->ParentLinkNode = 0;
    }
}

// 0x0042d610 (PDB: 0x0042e4b0)
void EVENT_TextureMorph(TerrainGroup* terrainGroup, int enable, int speed)
{
    if (terrainGroup == nullptr) {
        return;
    }
    if (enable != 0) {
        terrainGroup->flags |= 0x2000;
        terrainGroup->textureMorphStep = static_cast<float>(speed) * 0.001f;
    } else {
        terrainGroup->flags &= ~0x2000;
        terrainGroup->textureMorphValue = 0.0f;
    }
}

static void SetTerrainGroupFlagBit(TerrainGroup* terrainGroup, int mask, int enable)
{
    if (terrainGroup == nullptr) {
        return;
    }
    if (enable != 0) {
        terrainGroup->flags |= mask;
    } else {
        terrainGroup->flags &= ~mask;
    }
}

// 0x0042d6a0 (PDB: 0x0042e540)
void EVENT_HideTerrainGroup(TerrainGroup* terrainGroup, int hide)
{
    SetTerrainGroupFlagBit(terrainGroup, 0x1000, hide);
}

// 0x0042d6c0 (PDB: 0x0042e560)
void EVENT_NoCollideTerrainGroup(TerrainGroup* terrainGroup, int disable)
{
    SetTerrainGroupFlagBit(terrainGroup, 0x100, disable);
}

// 0x0042d6e0 (PDB: 0x0042e580)
void EVENT_NoDrawTerrainGroup(TerrainGroup* terrainGroup, int disable)
{
    SetTerrainGroupFlagBit(terrainGroup, 0x200, disable);
}

// 0x0042d7c0 (PDB: 0x0042e700)
void EVENT_ClearAlarm(Instance* instance, unsigned int section, unsigned int mask)
{
    (void)section;
    if (instance != nullptr && instance->animComponent != nullptr) {
        G2EmulationSetControllerAlpha(instance, 0, 0, static_cast<int>(mask));
    }
}

// 0x0042d7f0 (PDB: 0x0042e730)
void EVENT_SetAlarm(Instance* instance, unsigned int section, unsigned int mask)
{
    (void)section;
    if (instance != nullptr && instance->animComponent != nullptr) {
        G2EmulationSetControllerAlpha(instance, 0, 1, static_cast<int>(mask));
    }
}

// 0x0042d920 (PDB: 0x0042e860)
int EVENT_LinkToParent(BaseInstance* child, int parentID, int node)
{
    if (child == nullptr) {
        return 0;
    }
    Instance* parent = INSTANCE_Find(parentID);
    if (parent == nullptr) {
        return 0;
    }
    INSTANCE_LinkToParent(static_cast<Instance*>(child), parent, node);
    return 1;
}

// 0x0042d9a0 (PDB: 0x0042e8e0)
int EVENT_DynamicLinkToParent(BaseInstance* child, int parentID, int node)
{
    if (child == nullptr) {
        return 0;
    }
    Instance* parent = INSTANCE_Find(parentID);
    if (parent == nullptr) {
        return 0;
    }
    INSTANCE_LinkToParentMarker(static_cast<Instance*>(child), parent, node);
    return 1;
}

// 0x0042da00 (PDB: 0x0042e940)
int EVENT_BGLinkToParent(BGInstance* child, int parentID, int node)
{
    return EVENT_LinkToParent(reinterpret_cast<BaseInstance*>(child), parentID, node);
}

// 0x0042da40 (PDB: 0x0042e980)
int EVENT_BGDynamicLinkToParent(BGInstance* child, int parentID, int node)
{
    return EVENT_DynamicLinkToParent(reinterpret_cast<BaseInstance*>(child), parentID, node);
}

// 0x0042daf0 (PDB: 0x0042ea30)
int EVENT_AttachStartSound(SoundInstanceData* unused, unsigned int unused2, int instanceID, int data)
{
    (void)unused;
    (void)unused2;
    Instance* inst = INSTANCE_Find(instanceID);
    if (inst != nullptr) {
        INSTANCE_Post(inst, 0x8000b1, data);
        return 1;
    }
    return 0;
}

// 0x0042db40 (PDB: 0x0042ea80)
int EVENT_AttachEndSound(SoundInstanceData* unused, unsigned int unused2, int instanceID, int data)
{
    (void)unused;
    (void)unused2;
    Instance* inst = INSTANCE_Find(instanceID);
    if (inst != nullptr) {
        INSTANCE_Post(inst, 0x8000b2, data);
        return 1;
    }
    return 0;
}

// 0x0042db90 (PDB: 0x0042ead0)
void EVENT_SetScale(Instance* instance, int xPercent, int yPercent, int zPercent)
{
    if (instance != nullptr) {
        instance->scale.x = static_cast<float>(xPercent) * 0.01f;
        instance->scale.y = static_cast<float>(yPercent) * 0.01f;
        instance->scale.z = static_cast<float>(zPercent) * 0.01f;
    }
}

// 0x0042dc40 (PDB: 0x0042eb80)
void EVENT_CallTrigger(int unitID, int triggerID)
{
    StreamUnit* unit = STREAM_GetStreamUnitWithID(unitID);
    if (unit != nullptr && unit->level != nullptr) {
        Signal* signal = SIGNAL_FindSignalEvent(unit->level, triggerID);
        if (signal != nullptr && gameTrackerX.playerInstance != nullptr) {
            SIGNAL_HandleSignal(static_cast<Instance*>(gameTrackerX.playerInstance), unit->level, signal, triggerID);
        }
    }
}

// 0x0042dc80 (PDB: 0x0042ebc0)
unsigned int EVENT_IsTriggerActive(int unitID, int triggerID)
{
    StreamUnit* unit = STREAM_GetStreamUnitWithID(unitID);
    if (unit != nullptr && unit->level != nullptr) {
        Signal* signal = SIGNAL_FindSignalEvent(unit->level, triggerID);
        if (signal != nullptr) {
            return (signal->flags & 0x400u) != 0 ? 1u : 0u;
        }
    }
    return 0;
}

// 0x0042dcc0 (PDB: 0x0042ec00)
void EVENT_BgInstanceSetDirection(BGInstance* bgInstance, int dir)
{
    if (bgInstance == nullptr) {
        return;
    }
    if (dir > 0) {
        bgInstance->flags &= ~0x80u;
    } else if (dir < 0) {
        bgInstance->flags |= 0x80u;
    }
}

// 0x0042dcf0 (PDB: 0x0042ec30)
void EVENT_BgInstanceSetFrame(BGInstance* bgInstance, int frame)
{
    SCRIPT_BgInstanceSplineSet(bgInstance, frame);
}

// 0x0042dd00 (PDB: 0x0042ec40)
unsigned int EVENT_BgInstanceGetMaxFrames(BGInstance* bgInstance)
{
    if (bgInstance == nullptr) {
        return 0;
    }
    return SCRIPT_CountFramesInSpline(bgInstance->multiSpline);
}

// 0x0042dd20 (PDB: 0x0042ec60)
void EVENT_BgInstanceSetMode(BGInstance* bgInstance, int mode)
{
    if (bgInstance == nullptr) {
        return;
    }
    bgInstance->flags &= ~0x70u;
    switch (mode) {
    case 0: break;
    case 1: bgInstance->flags |= 0x10u; break;
    case 2: bgInstance->flags |= 0x20u; break;
    case 3: bgInstance->flags |= 0x40u; break;
    default: break;
    }
}

// 0x0042de60 (PDB: 0x0042eda0)
void EVENT_BgInstanceStart(BGInstance* bgInstance, int start)
{
    if (bgInstance == nullptr) {
        return;
    }
    if (start != 0) {
        bgInstance->flags |= 0x1u;
    } else {
        bgInstance->flags &= ~0x1u;
    }
}

// 0x0042de90 (PDB: 0x0042edd0)
void EVENT_BgInstancePlayTo(BGInstance* bgInstance, int frame)
{
    if (bgInstance == nullptr || bgInstance->multiSpline == nullptr) {
        return;
    }
    const float curFrame = SCRIPT_GetSplineFrameNumber(bgInstance->multiSpline);
    if (static_cast<float>(frame) < curFrame) {
        bgInstance->flags |= 0x80u;
    } else {
        bgInstance->flags &= ~0x80u;
    }
    bgInstance->flags |= 0x9u;
    bgInstance->targetFrame = static_cast<uint8_t>(frame);
    SCRIPT_BgInstanceSplineSet(bgInstance, static_cast<int>(curFrame));
}

// 0x0042df10 (PDB: 0x0042ee50)
void EVENT_BgInstancePlayToForceDirection(BGInstance* bgInstance, int frame, int dir)
{
    if (bgInstance == nullptr) {
        return;
    }
    bgInstance->flags |= 0x9u;
    if (dir < 0) {
        bgInstance->flags |= 0x80u;
    } else {
        bgInstance->flags &= ~0x80u;
    }
    bgInstance->targetFrame = static_cast<uint8_t>(frame);
}

// 0x0042dfb0 (PDB: 0x0042eef0)
void EVENT_BgInstanceSetClip(BGInstance* bgInstance, int beg, int end)
{
    if (bgInstance != nullptr) {
        bgInstance->flags |= 0x2u;
        bgInstance->clipBeg = static_cast<uint8_t>(beg);
        bgInstance->clipEnd = static_cast<uint8_t>(end);
    }
}

// 0x0042dff0 (PDB: 0x0042ef30)
BGInstance* EVENT_FindBgInstance(Terrain* terrain, unsigned int id)
{
    if (terrain == nullptr || terrain->numBGInstances <= 0) {
        return nullptr;
    }
    for (int i = 0; i < terrain->numBGInstances; ++i) {
        if (terrain->BGInstanceList[i].id == id) {
            return &terrain->BGInstanceList[i];
        }
    }
    return nullptr;
}

// 0x0042e1c0 (PDB: 0x0042f100)
void EVENT_InstanceSetPiece(Instance* instance, int data)
{
    INSTANCE_Post(instance, 0x8000b5, data);
}

// 0x0042e1e0 (PDB: 0x0042f120)
void EVENT_AttackWaveSetPiece(Level* level, unsigned int waveID, int data)
{
    STREAM_SendMessageToAttackWaveInstances(level, waveID, 0x8000b5, data);
}

// 0x0042e200 (PDB: 0x0042f140)
void EVENT_InstanceSetDirection(Instance* instance, int dir)
{
    if (instance == nullptr) {
        return;
    }
    if (dir > 0) {
        instance->splineFlags &= ~0x80u;
    } else if (dir < 0) {
        instance->splineFlags |= 0x80u;
    }
}

// 0x0042e240 (PDB: 0x0042f180)
unsigned int EVENT_InstanceGetMaxFrames(Instance* instance)
{
    MultiSpline* ms = SCRIPT_GetMultiSpline(instance);
    return SCRIPT_CountFramesInSpline(ms);
}

// 0x0042e260 (PDB: 0x0042f1a0)
void EVENT_InstanceSetMode(Instance* instance, int mode)
{
    MultiSpline* ms = SCRIPT_GetMultiSpline(instance);
    if (instance == nullptr || ms == nullptr) {
        return;
    }
    instance->splineFlags &= ~0x70u;
    switch (mode) {
    case 0: break;
    case 1: instance->splineFlags |= 0x10u; break;
    case 2: instance->splineFlags |= 0x20u; break;
    case 3: instance->splineFlags |= 0x40u; break;
    default: break;
    }
}

// 0x0042e370 (PDB: 0x0042f2b0)
void EVENT_InstanceStart(Instance* instance, int start)
{
    if (instance == nullptr) {
        return;
    }
    if (start != 0) {
        instance->splineFlags |= 0x1u;
    } else {
        instance->splineFlags &= ~0x1u;
    }
}

// 0x0042e3b0 (PDB: 0x0042f2f0)
void EVENT_InstancePlayTo(Instance* instance, int frame)
{
    MultiSpline* ms = SCRIPT_GetMultiSpline(instance);
    if (instance == nullptr || ms == nullptr) {
        return;
    }
    const float curFrame = SCRIPT_GetSplineFrameNumber(ms);
    if (static_cast<float>(frame) < curFrame) {
        instance->splineFlags |= 0x80u;
    } else {
        instance->splineFlags &= ~0x80u;
    }
    instance->splineFlags |= 0x9u;
    instance->targetFrame = static_cast<int16_t>(frame);
    SCRIPT_InstanceSplineSet(instance, curFrame);
}

// 0x0042e470 (PDB: 0x0042f3b0)
void EVENT_InstancePlayToForceDirection(Instance* instance, int frame, int dir)
{
    MultiSpline* ms = SCRIPT_GetMultiSpline(instance);
    if (instance == nullptr || ms == nullptr) {
        return;
    }
    instance->splineFlags |= 0x9u;
    if (dir < 0) {
        instance->splineFlags |= 0x80u;
    } else {
        instance->splineFlags &= ~0x80u;
    }
    instance->targetFrame = static_cast<int16_t>(frame);
}

// 0x0042e520 (PDB: 0x0042f460)
void EVENT_InstanceSetClip(Instance* instance, int beg, int end)
{
    if (instance != nullptr && SCRIPT_GetMultiSpline(instance) != nullptr) {
        instance->splineFlags |= 0x2u;
        instance->clipBeg = static_cast<int16_t>(beg);
        instance->clipEnd = static_cast<int16_t>(end);
    }
}

// 0x0042ee90 (PDB: 0x0042fdd0)
VMObject* EVENT_FindVMObject(Instance* instance, int uniqueID)
{
    if (instance == nullptr || instance->intro == nullptr) {
        return nullptr;
    }
    StreamUnit* unit = STREAM_GetStreamUnitWithID(instance->currentStreamUnitID);
    if (unit == nullptr || unit->level == nullptr || unit->level->terrain == nullptr ||
        unit->level->terrain->numVMObjects <= 0) {
        return nullptr;
    }
    for (int i = 0; i < unit->level->terrain->numVMObjects; ++i) {
        VMObject* vmo = &unit->level->terrain->vmobjectList[i];
        if (vmo->uniqueID == uniqueID) {
            return vmo;
        }
    }
    return nullptr;
}

// 0x0042eed0 (PDB: 0x0042fe10)
int EVENT_GetVMObjectIndex(VMObject* vmo)
{
    return (vmo != nullptr) ? vmo->currentIdx : -1;
}

// 0x0042f640 (PDB: 0x004305c0)
int EVENT_G2EmulationInstanceEventAnimPlaying(Instance* instance, int section)
{
    if (instance == nullptr || instance->object == nullptr) {
        return 0;
    }
    if ((instance->object->oflags2 & 0x100000u) != 0) {
        if (INSTANCE_Query(instance, 0x144) != 0) {
            return 1;
        }
    }
    return G2EmulationInstanceEventAnimPlaying(instance, section);
}

// 0x0042fc00 (PDB: 0x00430b80)
void EVENT_HideUnhideDrawGroup(Instance* instance, int group, int hide)
{
    INSTANCE_HideUnhideDrawGroup(instance, group - 1, hide);
    if (hide != 0) {
        INSTANCE_HideUnhideFXDrawGroup(instance, group - 1, hide);
    }
}

// ============================================================================
// Input, Sun, Character, Music, Level / Warp Streaming
// ============================================================================

// 0x0042e040 (PDB: 0x0042ef80)
int EVENT_InputActionOn(int action)
{
    (void)action;
    return 0;
}

// 0x0042e060 (PDB: 0x0042efa0)
int EVENT_InputActionPressed(int action)
{
    (void)action;
    return 0;
}

// 0x0042e080 (PDB: 0x0042efc0)
int EVENT_DebugInputActionOn(int action)
{
    return (s_debugInputActionStates & (1 << action)) != 0 ? 1 : 0;
}

// 0x0042e0b0 (PDB: 0x0042eff0)
int EVENT_DebugInputActionPressed(int action)
{
    return (s_debugInputActionStates & (1 << action)) != 0 ? 1 : 0;
}

// 0x0042e0e0 (PDB: 0x0042f020)
int EVENT_InputActionImageIndex(int action)
{
    if (g_inputActionMapper != nullptr) {
        return InputActionMapper_GetImageIndex(g_inputActionMapper, action);
    }
    return 0;
}

// 0x0042e100 (PDB: 0x0042f040)
void EVENT_SetSunPosition(int rotDeg, int angleDeg)
{
    FX_Sun_Angle = static_cast<int16_t>(angleDeg);
    FX_Sun_Rotation = static_cast<int16_t>(rotDeg);
    gRenderSun = true;
}

// 0x0042e180 (PDB: 0x0042f0c0)
void EVENT_SetSunShadowIntensity(int intensity)
{
    (void)intensity;
}

// 0x0042e190 (PDB: 0x0042f0d0)
void EVENT_MoveSunPosition(int unused, int targetDeg, int frames)
{
    (void)unused;
    FX_Sun_Angle_Target = static_cast<int16_t>(targetDeg);
    FX_Sun_Angle_Movement = static_cast<float>(targetDeg - FX_Sun_Angle);
    FX_Sun_Angle_Speed = (frames > 0) ? (FX_Sun_Angle_Movement / static_cast<float>(frames)) : 0.0f;
}

// 0x0042e560 (PDB: 0x0042f4a0)
void EVENT_SwitchPlayerCharacter(const char* name)
{
    const int objID = OBTABLE_GetObjectID(const_cast<char*>(name));
    if (objID != gameTrackerX.currentPlayerObjectID) {
        SAVE_RememberDialogue(nullptr);
        gameTrackerX.altPlayerObjectID = objID;
        razSetPlayerEventHistory(0);
    }
}

// 0x0042e5a0 (PDB: 0x0042f4e0)
void EVENT_RestorePlayerCharacter(const char* name)
{
    if (GlobalSave != nullptr && GlobalSave->header.replayChapter != 0) {
        SAVE_RememberDialogue(nullptr);
        const int savedObjID = gameTrackerX.currentPlayerObjectID;
        const int costume = static_cast<int>(GetGameValue(kPlayerCostumeValue));
        SetGameValue(kPlayerCostumeValue, static_cast<float>(costume), true);
        if (savedObjID != gameTrackerX.currentPlayerObjectID) {
            gameTrackerX.altPlayerObjectID = gameTrackerX.currentPlayerObjectID;
            gameTrackerX.currentPlayerObjectID = savedObjID;
            razSetPlayerEventHistory(0);
        }
        return;
    }

    EVENT_SwitchPlayerCharacter(name);
}

// 0x0042e630 (PDB: 0x0042f570)
void EVENT_RestartMusic()
{
    if (gMusicName[0] != '\0') {
        SRMUSIC_CueMusic(0, gMusicName, 60);
    } else {
        SRMUSIC_StopMusic();
    }
}

// 0x0042e670 (PDB: 0x0042f5b0)
void EVENT_SetMusic(const char* name)
{
    if (name == nullptr) {
        gMusicName[0] = '\0';
        return;
    }
    CopyBoundedString(gMusicName, name, sizeof(gMusicName));
    if (gMusicName[0] != '\0') {
        SRMUSIC_CueMusic(0, gMusicName, 60);
    } else {
        SRMUSIC_StopMusic();
    }
}

// 0x0042e6d0 (PDB: 0x0042f610)
const char* EVENT_GetMusic()
{
    return gMusicName;
}

// 0x0042e6e0 (PDB: 0x0042f620)
void EVENT_LoadMusic(int slot, const char* name, int fadeOut, int fadeIn)
{
    CopyBoundedString(gMusicName, name, sizeof(gMusicName));
    if (name[0] == '\0') {
        SRMUSIC_StopMusic();
    } else {
        SRMUSIC_LoadMusic(slot, name, fadeOut, fadeIn);
    }
}

// 0x0042e750 (PDB: 0x0042f690)
void EVENT_CueMusic(int slot, const char* name, int fade)
{
    CopyBoundedString(gMusicName, name, sizeof(gMusicName));
    SRMUSIC_CueMusic(slot, name, fade);
}

// 0x0042e7a0 (PDB: 0x0042f6e0)
void EVENT_SetTimeAdjustment(int percent, int duration)
{
    (void)duration;
    gameTrackerX.targetSpeedMultiplier = static_cast<float>(percent) * 0.01f;
    gameTrackerX.targetSpeedMultiplierInterpSpeed = 1.0f;
}

// 0x0042e7e0 (PDB: 0x0042f720)
void EVENT_LoadLevel(const char* name)
{
    STREAM_LoadUnconnectedLevel(name);
}

// 0x0042e7f0 (PDB: 0x0042f730)
void EVENT_SetWarpUnit(const char* name)
{
    CopyBoundedString(warpUnit, name, sizeof(warpUnit));
}

// 0x0042e810 (PDB: 0x0042f750)
void EVENT_SetWarpDestinationUnit(const char* name)
{
    CopyBoundedString(warpDestinationUnit, name, sizeof(warpDestinationUnit));
}

// 0x0042e830 (PDB: 0x0042f770)
void EVENT_LoadWarpUnit()
{
    STREAM_LoadUnconnectedLevel(warpUnit);
}

// 0x0042e840 (PDB: 0x0042f780)
void EVENT_LoadWarpDestinationUnit()
{
    STREAM_LoadUnconnectedLevel(warpDestinationUnit);
}

// 0x0042e850 (PDB: 0x0042f790)
void EVENT_SetWarpUnitNoDump()
{
    SetWarpNoDumpFlag(warpUnit, true);
}

// 0x0042e870 (PDB: 0x0042f7b0)
void EVENT_ResetWarpUnitNoDump()
{
    SetWarpNoDumpFlag(warpUnit, false);
}

// 0x0042e890 (PDB: 0x0042f7d0)
void EVENT_SetWarpDestinationUnitNoDump()
{
    SetWarpNoDumpFlag(warpDestinationUnit, true);
}

// 0x0042e8b0 (PDB: 0x0042f7f0)
void EVENT_ResetWarpDestinationUnitNoDump()
{
    SetWarpNoDumpFlag(warpDestinationUnit, false);
}

// 0x0042e8d0 (PDB: 0x0042f810)
void EVENT_LoadAdjacentUnit(const char* name)
{
    if (STREAM_GetStreamUnitWithName(name) == nullptr) {
        STREAM_LoadUnconnectedLevel(name);
    }
}

// 0x0042e900 (PDB: 0x0042f840)
void EVENT_ResetAdjacentUnit(const char* name)
{
    StreamUnit* unit = STREAM_GetStreamUnitWithName(name);
    if (unit != nullptr) {
        STREAM_RemoveAllObjectsNotInUse(unit);
    }
}

// 0x0042e920 (PDB: 0x0042f860)
bool EVENT_IsAdjacentUnitLoaded(const char* name)
{
    StreamUnit* unit = STREAM_GetStreamUnitWithName(name);
    return unit != nullptr && unit->used == 2;
}

// 0x0042e940 (PDB: 0x0042f880)
void EVENT_MoveToUnit(const char* name)
{
    StreamUnit* target = STREAM_GetStreamUnitWithName(name);
    for (int i = 0; i < 8; ++i) {
        if (&StreamUnitList[i] != target) {
            StreamUnitList[i].unitFlags &= ~0x1;
        }
    }

    if (target == nullptr || target->used != 2 || target->level == nullptr || target->level->terrain == nullptr) {
        return;
    }

    const int playerMarkerID = gameTrackerX.playerMarkerObjectID;
    for (int i = 0; i < target->level->terrain->numIntros; ++i) {
        Intro* intro = &target->level->terrain->introList[i];
        if (intro->objectID == playerMarkerID) {
            auto* player = static_cast<Instance*>(gameTrackerX.playerInstance);
            STREAM_SetInstancePosition(player, intro->position);
            INSTANCE_SetCurrentStreamUnitID(player, target->StreamUnitID);
            break;
        }
    }
}

// ============================================================================
// Dialogs, Goals, UI, Movies, PostFilterFX, Player & Costumes
// ============================================================================

// 0x0042ea40 (PDB: 0x0042f980)
void PopMsgDialogAndKillPlayer(void* param)
{
    (void)param;
    if (!UIScreenManager_IsTopScreenClosing()) {
        GAMELOOP_DisplayFrame(&gameTrackerX);
    }
}

// 0x0042ea60 (PDB: 0x0042f9a0)
void EVENT_PostDialogKillPlayer(int stringId)
{
    const char* msg = localstr_get(stringId);
    UIScreenManager_PushOKDialog(msg, PopMsgDialogAndKillPlayer, nullptr, false);
}

// 0x0042ea80..0x0042eba0 (PDB: 0x0042f9c0..0x0042fae0)
void EVENT_SetGoal(int textID)     { SetGoalTextAndRemember(static_cast<GameTextIDType>(0), textID); }
void EVENT_SetSubGoal1(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(1), textID); }
void EVENT_SetSubGoal2(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(2), textID); }
void EVENT_SetSubGoal3(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(3), textID); }
void EVENT_SetSubGoal4(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(4), textID); }
void EVENT_SetSubGoal5(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(5), textID); }
void EVENT_SetSubGoal6(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(6), textID); }
void EVENT_SetSubGoal7(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(7), textID); }
void EVENT_SetSubGoal8(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(8), textID); }
void EVENT_SetSubGoal9(int textID) { SetGoalTextAndRemember(static_cast<GameTextIDType>(9), textID); }

// 0x0042ebc0 (PDB: 0x0042fb00)
void EVENT_TrackDialog(int stringId)
{
    const char* text = localstr_get(stringId);
    if (text != nullptr && text[0] != '\0') {
        SAVE_RememberDialogue(text);
    }
}

// 0x0042ebe0..0x0042ed00 (PDB: 0x0042fb20..0x0042fc40)
void EVENT_SetGoalCompleted(bool c)     { SetGoalBitCompleted(0x001u, c); }
void EVENT_SetSubGoal1Completed(bool c) { SetGoalBitCompleted(0x002u, c); }
void EVENT_SetSubGoal2Completed(bool c) { SetGoalBitCompleted(0x004u, c); }
void EVENT_SetSubGoal3Completed(bool c) { SetGoalBitCompleted(0x008u, c); }
void EVENT_SetSubGoal4Completed(bool c) { SetGoalBitCompleted(0x010u, c); }
void EVENT_SetSubGoal5Completed(bool c) { SetGoalBitCompleted(0x020u, c); }
void EVENT_SetSubGoal6Completed(bool c) { SetGoalBitCompleted(0x040u, c); }
void EVENT_SetSubGoal7Completed(bool c) { SetGoalBitCompleted(0x080u, c); }
void EVENT_SetSubGoal8Completed(bool c) { SetGoalBitCompleted(0x100u, c); }
void EVENT_SetSubGoal9Completed(bool c) { SetGoalBitCompleted(0x200u, c); }

// 0x0042ed20 (PDB: 0x0042fc60)
void EVENT_OpenUIScreen(const char* name)
{
    if (std::strcmp(name, "unlocks") == 0) {
        UIScreenManager_PushScreen(0x1b5a, true);
    } else if (std::strcmp(name, "computer") == 0) {
        UIScreenManager_PushScreen(0x1b59, true);
    } else if (std::strcmp(name, "costume") == 0) {
        UIScreenManager_PushScreen(0x1b5c, true);
    }
}

// 0x0042eda0 (PDB: 0x0042fce0)
void EVENT_SetMapRoomNumber(int room)
{
    SetGameValue(kMapRoomNumberValue, static_cast<float>(room), true);
}

// 0x0042edc0 (PDB: 0x0042fd00)
void EVENT_PlayMovie(const char* name)
{
    SOUND_PauseAllSound();
    INPUT_SaveControllers();
    MOVIE_CloseAndInit();
    MOVIE_Play(name);
    MOVIE_EndPlay();
    INPUT_RestoreControllers();
}

// 0x0042edf0 (PDB: 0x0042fd30)
void EVENT_SkipCinematic()
{
    gSkipCinematic = true;
}

// 0x0042eee0 (PDB: 0x0042fe80)
void EVENT_ShowHudDrawGroup(int group)
{
    (void)group;
}

// 0x0042ef00 (PDB: 0x0042fea0)
void EVENT_HideHudDrawGroup(int group)
{
    (void)group;
}

// 0x0042ef20 (PDB: 0x00412a80)
int EVENT_NumBonusPackages(int unused)
{
    (void)unused;
    return 0;
}

// 0x0042ef30 (PDB: 0x00450380)
bool EVENT_BonusPackageJustPickedUp(int unused)
{
    (void)unused;
    return false;
}

// 0x0042ef40 (PDB: 0x0042fec0)
void EVENT_SetPostFilterFXParam(int group, int param, int value)
{
    const float fval = static_cast<float>(value) * 0.001f;
    const bool bval = (value != 0);

    switch (group) {
    case 0:
        switch (param) {
        case 0:  masterRenderFSEffect.sColourDOF.m_isEnabled = bval; break;
        case 1:  masterRenderFSEffect.sColourDOF.m_isUseZBuffer = bval; break;
        case 2:  masterRenderFSEffect.sColourDOF.m_vBlur = fval; break;
        case 3:  masterRenderFSEffect.sColourDOF.m_vAlpha = fval; break;
        case 17: masterRenderFSEffect.sColourDOF.m_isColourConvertBackBuffer = bval; break;
        default: break;
        }
        break;
    case 1:
        switch (param) {
        case 0: masterRenderFSEffect.sBloom.m_isEnabled = bval; break;
        case 1: masterRenderFSEffect.sBloom.m_vBlurStrength = fval; break;
        case 2: masterRenderFSEffect.sBloom.m_vBright = fval; break;
        case 5: masterRenderFSEffect.sFinish.m_isColourConvert = bval; break;
        default: break;
        }
        break;
    case 2:
        switch (param) {
        case 0:  masterRenderFSEffect.sFeedback.m_isEnabled = bval; break;
        case 8:  masterRenderFSEffect.sFeedback.m_vBackAlpha = fval; break;
        case 9:  masterRenderFSEffect.sFeedback.m_vFrontAlpha = fval; break;
        case 10: masterRenderFSEffect.sFeedback.m_vBlurStrength = fval; break;
        case 11: masterRenderFSEffect.sFeedback.m_vScaleX = fval; break;
        case 12: masterRenderFSEffect.sFeedback.m_vScaleY = fval; break;
        case 13: masterRenderFSEffect.sFeedback.m_vShearX = fval; break;
        case 14: masterRenderFSEffect.sFeedback.m_vShearY = fval; break;
        default: break;
        }
        break;
    case 3:
        switch (param) {
        case 0: masterRenderFSEffect.sNoise.m_isEnabled = bval; break;
        case 1: masterRenderFSEffect.sNoise.m_nMinAlpha = static_cast<unsigned int>(value); break;
        case 2: masterRenderFSEffect.sNoise.m_nMaxAlpha = static_cast<unsigned int>(value); break;
        case 3: masterRenderFSEffect.sNoise.m_nTexStep = static_cast<unsigned int>(value); break;
        default: break;
        }
        break;
    case 4:
        switch (param) {
        case 0: masterRenderFSEffect.sWater.m_isEnabled = bval; break;
        case 1: masterRenderFSEffect.sWater.m_vAmplitude = fval; break;
        case 5: masterRenderFSEffect.sWater.m_vSpeed = fval; break;
        default: break;
        }
        break;
    default:
        break;
    }
}

// 0x0042f1f0 (PDB: 0x00430170)
void EVENT_SpecifyPostFilterFXPalette(int group, int param)
{
    eventHackyPaletteGroup = group;
    eventHackyPaletteParam = param;
}

// 0x0042f210 (PDB: 0x00430190)
void EVENT_SetPostFilterFXPalette(int startIdx, int endIdx, int startVal, int endVal)
{
    uint8_t* lut = nullptr;
    if (eventHackyPaletteGroup == 0) {
        const int idx = eventHackyPaletteParam - 18;
        if (idx >= 0 && idx <= 20) {
            if (idx == 0) {
                lut = masterRenderFSEffect.sColourDOF.m_anDOFCurve;
            } else {
                const int lutIdx = idx - 1;
                lut = &masterRenderFSEffect.sColourDOF.m_anBBRed[0][0] + lutIdx * 256;
            }
        }
    } else if (eventHackyPaletteGroup == 1) {
        const int idx = eventHackyPaletteParam - 28;
        if (idx >= 0 && idx <= 8) {
            lut = &masterRenderFSEffect.sFinish.m_anSBRed[0][0] + idx * 256;
        }
    }

    if (lut == nullptr) {
        return;
    }

    int lo = (startIdx < 0) ? 0 : (startIdx > 255 ? 255 : startIdx);
    int hi = (endIdx < 0 || endIdx > 255) ? 0 : endIdx;
    int v0 = startVal;
    int v1 = endVal;
    if (lo > hi) {
        const int tmpIdx = lo;
        lo = hi;
        hi = tmpIdx;
        v0 = endVal;
        v1 = startVal;
    }

    if (lo == hi) {
        lut[hi] = static_cast<uint8_t>(v1);
        return;
    }

    const int span = hi - lo;
    const int diff = v1 - v0;
    for (int i = lo, step = 0; i <= hi; ++i, step += diff) {
        lut[i] = static_cast<uint8_t>(v0 + static_cast<int>(static_cast<float>(step) / static_cast<float>(span) + 0.5f));
    }
}

// 0x0042f460 (PDB: 0x004303e0)
void EVENT_SetPostFilterFXColorParam(int group, int r, int g, int b)
{
    switch (group) {
    case 0: masterRenderFSEffect.sColourDOF.m_nColour = PackPostFilterColor(r, g, b, true); break;
    case 1: masterRenderFSEffect.sFeedback.m_nColour = PackPostFilterColor(r, g, b, true); break;
    case 2: masterRenderFSEffect.sNoise.m_nColour = PackPostFilterColor(r, g, b, false); break;
    case 3: masterRenderFSEffect.sWater.m_nColour = PackPostFilterColor(r, g, b, true); break;
    default: break;
    }
}

// 0x0042f510 (PDB: 0x00430490)
void EVENT_ResetPostFilterFX()
{
    masterRenderFSEffect.Reset();
}

// 0x0042f530 (PDB: 0x004304b0)
void EVENT_ClearCameraStack()
{
    CameraStackClear();
}

// 0x0042f540 (PDB: 0x004304c0)
void EVENT_SignalAction(Signal* signal, Level* level, int action, int param)
{
    const ptrdiff_t signalIndex = signal - level->SignalListStart;
    const int signalID = static_cast<const int16_t*>(level->SignalIDList)[signalIndex];

    switch (action) {
    case 0: {
        const int slot = static_cast<int8_t>(signal->CameraStackFlags) >> 4;
        CameraStackAddCameraDTPID(
            signal->DTPCameraID[slot],
            signalID,
            signal->CameraStackType,
            signal->CameraStackSignalFlags[slot]);
        break;
    }
    case 1:
        TERRAIN_FSFXStack_Set_Primary(static_cast<uint32_t>(signal->FSFXInDTPID), level->streamUnitID, -1.0f);
        break;
    case 2: {
        const int oldSlot = static_cast<int8_t>(signal->CameraStackFlags) >> 4;
        const int removed = CameraStackRemoveCameraDTPID(signal->DTPCameraID[oldSlot], signalID, signal->CameraStackType);
        const int newSlot = (param <= 1) ? 0 : 1;
        signal->CameraStackFlags = static_cast<uint8_t>((signal->CameraStackFlags & 0x0fu) | (newSlot << 4));
        if (removed != 0) {
            const int updatedSlot = static_cast<int8_t>(signal->CameraStackFlags) >> 4;
            CameraStackAddCameraDTPID(
                signal->DTPCameraID[updatedSlot],
                signalID,
                signal->CameraStackType,
                signal->CameraStackSignalFlags[updatedSlot]);
        }
        break;
    }
    default:
        break;
    }
}

// 0x0042da80 (PDB: 0x0042e9c0)
void EVENT_SetCameraProjDistance(int fovOrUnit, int frames)
{
    if (frames != 0) {
        theCamera.core.newProjDistance = static_cast<float>(fovOrUnit);
        theCamera.core.projDistanceSpd = (theCamera.core.newProjDistance - theCamera.core.projDistance) / static_cast<float>(frames);
    } else {
        CAMERA_SetProjDistance(&theCamera, static_cast<float>(fovOrUnit));
    }
}

// 0x0042d860 (PDB: 0x0042e7a0)
void EVENT_SetBendMode(int unused, int mode)
{
    (void)unused;
    globalBendMode = mode;
}

// 0x0042f670 (PDB: 0x004305f0)
void EVENT_NoBarks(int enable)
{
    gNoBarks = enable;
}

// 0x0042f6a0 (PDB: 0x00430620)
void EVENT_StartTimeTrialTimer(float value)
{
    StartTimeTrialTimerGameValue(value);
}

// 0x0042f6b0 (PDB: 0x00430630)
float EVENT_TimeTrialTime()
{
    return GetGameValue(kTimeTrialTimerValue);
}

// 0x0042f710 (PDB: 0x00430690)
void EVENT_EnableBinocularsHUD(int enable)
{
    if (enable != 0) {
        hudLayer::theHud.ShowBinocularHUD();
    } else {
        hudLayer::theHud.ClearBinocularHUD();
    }
}

// 0x0042f8d0 (PDB: 0x00430850)
void EVENT_WetDirtyCommand(int cmd, int unused)
{
    (void)unused;
    switch (cmd) {
    case 0: FX_StartWetDirty(0, 0, 0, 0, 0); break;
    case 1: FX_WetDirty_Make_Wet(true); break;
    case 2: FX_Increase_Dirty(10, 0, 0); break;
    default: break;
    }
}

// 0x0042f910 (PDB: 0x00430890)
void EVENT_DoDamageWithType(int damage, int hitType)
{
    if (gameTrackerX.playerInstance == nullptr) {
        return;
    }
    auto* player = static_cast<Instance*>(gameTrackerX.playerInstance);
    const int hitData = SetMonsterHitData(
        player,
        nullptr,
        nullptr,
        static_cast<float>(damage),
        0,
        0,
        nullptr,
        0,
        hitType,
        0,
        0,
        0,
        nullptr,
        nullptr,
        -1,
        -1,
        DamageCategory_Unknown,
        nullptr,
        false);
    INSTANCE_Post(player, 0x1000000, hitData);
}

// 0x0042f960 (PDB: 0x004308e0)
void EVENT_Reward(int tier)
{
    switch (tier) {
    case 0: Reward_CollectBronze(); break;
    case 1: Reward_CollectSilver(); break;
    case 2: Reward_CollectGold(); break;
    default: break;
    }
}

// 0x0042f980 (PDB: 0x00430900)
void EVENT_UIFadeGroupTrigger(int group)
{
    UIFadeGroupTriggerFadeOut(group);
}

// 0x0042f9d0 (PDB: 0x00430950)
int EVENT_QueryPlayerEvent(int bit)
{
    return (gPlayer != nullptr && (gPlayer->playerEvent & (1u << bit)) != 0) ? 1 : 0;
}

// 0x0042fa00 (PDB: 0x00430980)
int EVENT_QueryPlayerEventHistory(int bit)
{
    return (gPlayer != nullptr && (gPlayer->playerEventHistory & (1u << bit)) != 0) ? 1 : 0;
}

// 0x0042fa30 (PDB: 0x004309b0)
int EVENT_PlayerBulletHitPosVsIntroSphereCheck(int radius, int introPtrOrID)
{
    if (gPlayer == nullptr) {
        return 0;
    }
    const auto* intro = reinterpret_cast<const Intro*>(introPtrOrID);
    const cdc::Vector3 delta = gPlayer->lastBulletHitPos - intro->position;
    const float rad = static_cast<float>(radius);
    return (delta.Len3Squared() <= rad * rad) ? 1 : 0;
}

// 0x0042faa0 (PDB: 0x00430a20)
void EVENT_PlayerCopyToBackupInventory()
{
    PlayerInventory& inv = GlobalSave->playerSaveData.inventory;
    PlayerInventory& backup = GlobalSave->playerSaveData.backupInventory;
    backup = inv;
    backup.iInvHandguns = static_cast<int8_t>(GetGameValue(kPlayerHandgunsValue));
    backup.iInvHeavyWeapon = static_cast<int8_t>(GetGameValue(kPlayerHeavyWeaponValue));
    backup.holdingHeavyWeapon = (backup.iInvHeavyWeapon == PLAYER_GetNextHeavyWeapon()) ? 1 : 0;
    backup.heavyWeaponClipAmmo = PLAYER_GetInvHeavyWeaponClipAmmo();
    backup.heavyWeaponBankAmmo = PLAYER_GetInvHeavyWeaponBankAmmo();
    backup.uInvGrenades = static_cast<uint8_t>(GetGameValue(kPlayerGearGrenades));
    backup.uInvHealthpacks = static_cast<uint8_t>(GetGameValue(kPlayerGearHealthPacks));
}

// 0x0042fb30 (PDB: 0x00430ab0)
void EVENT_PlayerCopyFromBackupInventory()
{
    PlayerInventory& inv = GlobalSave->playerSaveData.inventory;
    PlayerInventory& backup = GlobalSave->playerSaveData.backupInventory;
    inv = backup;
    SetGameValue(kPlayerHandgunsValue, static_cast<float>(backup.iInvHandguns), true);
    SetGameValue(kPlayerHeavyWeaponValue, static_cast<float>(backup.iInvHeavyWeapon), true);
    inv.holdingHeavyWeapon = (backup.iInvHeavyWeapon >= 0) ? 1 : 0;
    PLAYER_SetInvHeavyWeaponClipAmmo(backup.heavyWeaponClipAmmo);
    PLAYER_SetInvHeavyWeaponBankAmmo(backup.heavyWeaponBankAmmo);
    SetGameValue(kPlayerGearGrenades, static_cast<float>(backup.uInvGrenades), true);
    SetGameValue(kPlayerGearHealthPacks, static_cast<float>(backup.uInvHealthpacks), true);
}

// 0x0042fc30 (PDB: 0x00430bb0)
void EVENT_PlayerEnableControl()
{
    PLAYERCNTRL_Enable();
}

// 0x0042fc40 (PDB: 0x00430bc0)
void EVENT_PlayerDisableControl()
{
    PLAYERCNTRL_Disable();
}

// 0x0042fc50 (PDB: 0x00430bd0)
void EVENT_PlayerEnableDeathScream(bool enable)
{
    gPlayer->enableDeathScream = enable;
}

// 0x0042fc70 (PDB: 0x00430bf0)
int EVENT_PlayerStateID()
{
    return gPlayerSM->m_pState->state->m_stateID;
}

// 0x0042fc80 (PDB: 0x00430c00)
bool EVENT_PlayerInDeathState()
{
    return gPlayerSM->m_pState->state->m_topState->m_stateID == 0x10;
}

// 0x0042fca0 (PDB: 0x00430c20)
bool EVENT_IsReplayingLevel()
{
    return GlobalSave != nullptr && GlobalSave->header.replayChapter != 0;
}

// 0x0042fcc0 (PDB: 0x00430c40)
void EVENT_InSuperActionCine(bool inCine)
{
    gameTrackerX.inSuperActionCine = inCine ? 1 : 0;
}

// ============================================================================
// Float Comparisons, Math, Queries, Forces & Geometry
// ============================================================================

// 0x0042d700..0x0042d7a0 (PDB: 0x0042e5a0..0x0042e640)
int EVENT_FP_GreaterThan(float a, float b)  { return (a > b) ? 1 : 0; }
int EVENT_FP_LessThan(float a, float b)     { return (a < b) ? 1 : 0; }
int EVENT_FP_GreaterEqual(float a, float b) { return (a >= b) ? 1 : 0; }
int EVENT_FP_LessEqual(float a, float b)    { return (a <= b) ? 1 : 0; }
int EVENT_FP_Equal(float a, float b)        { return (a == b) ? 1 : 0; }
int EVENT_FP_NotEqual(float a, float b)     { return (a != b) ? 1 : 0; }

// 0x0042d820 (PDB: 0x0042e760)
int EVENT_Random(int minVal, int maxVal)
{
    gRndSeed = gRndSeed * 0x41c64e6du + 0x3039u;
    return static_cast<int>((gRndSeed >> 16) & 0x7fffu) % (maxVal - minVal) + minVal;
}

// 0x0042f730 (PDB: 0x004306b0)
bool EVENT_GetPMarkerPos(cdc::Vector3* outPos, int streamUnitID, int pmarkerID)
{
    return STREAM_GetPMarkerPos(outPos, streamUnitID, pmarkerID);
}

// 0x0042f770 (PDB: 0x004306f0)
int PlayerVsPlane(Instance* instance, int angleDeg)
{
    if (instance == nullptr || gameTrackerX.playerInstance == nullptr) {
        return 0;
    }
    const auto* player = static_cast<const Instance*>(gameTrackerX.playerInstance);
    const cdc::Vector3 forward = MATH3D_ConvertAngleToVector(static_cast<float>(angleDeg) * kDegToRad);
    const cdc::Vector3 diff = player->position - instance->position;
    const float dot = diff.x * forward.x + diff.y * forward.y + diff.z * forward.z;
    return (dot >= 0.0f) ? 1 : 0;
}

// 0x0042f7f0 (PDB: 0x00430770)
int EVENT_Sqrt(int value)
{
    return static_cast<int>(std::sqrt(static_cast<double>(value)));
}

// 0x0042f800 (PDB: 0x00430780)
int EVENT_Dist3(cdc::Vector3* a, cdc::Vector3* b)
{
    if (a == nullptr || b == nullptr) {
        return 0;
    }
    const cdc::Vector3 delta = cdc::Vector3::Make(a->x - b->x, a->y - b->y, a->z - b->z);
    return static_cast<int>(delta.Len3());
}

// 0x0042f860 (PDB: 0x004307e0)
int EVENT_GetDistancePPToPP(Instance* a, Instance* b)
{
    if (a == nullptr || b == nullptr) {
        return 0;
    }
    return EVENT_Dist3(&a->position, &b->position);
}

// 0x0042f8c0 (PDB: 0x00430840)
int EVENT_FP_to_Int32(float value)
{
    return static_cast<int>(value);
}

// 0x0042f990 (PDB: 0x00430910)
int EVENT_GetInstanceZRotation(Instance* instance)
{
    const float turns = instance->rotation.z * kInvTwoPi;
    const float wrapped = (turns - std::floor(turns)) * kTwoPi;
    return static_cast<int>(wrapped * kRadToDeg);
}

// 0x0042ee00 (PDB: 0x0042fd40)
void EVENT_RigidBodyImpulseExplosion(Instance* instance, int radius, int impulse)
{
    if (instance != nullptr) {
        MULTIBODY_Explosion(instance, instance->position, static_cast<float>(radius), static_cast<float>(impulse), 0.0f, 0, 1);
    }
}

// 0x0042ee30 (PDB: 0x0042fd70)
void EVENT_RigidBodyThrow(Instance* instance, int speed)
{
    if (instance == nullptr) {
        return;
    }
    Body* body = instance->body;
    if (body == nullptr) {
        const int numAtoms = static_cast<int>(INSTANCE_Query(instance, 0x130));
        auto** atoms = reinterpret_cast<BaseInstance**>(INSTANCE_Query(instance, 0x131));
        if (numAtoms == 0 || atoms == nullptr) {
            return;
        }
        body = atoms[0]->body;
        if (body == nullptr) {
            return;
        }
    }
    MULTIBODY_Throw(body, static_cast<float>(speed));
}

// 0x0042f520 (PDB: 0x004304a0)
int EVENT_RigidBodyQuery(Instance* instance, unsigned int query, unsigned int data)
{
    return static_cast<int>(INSTANCE_Query(instance, query, data));
}

// 0x0042ffa0 (PDB: 0x00431230)
int EVENT_SegmentVsSegmentSphereCheck(int args[])
{
    auto* instA = reinterpret_cast<Instance*>(args[0]);
    const int segA = args[1];
    auto* introB = reinterpret_cast<Intro*>(args[2]);
    const int segB = args[3];
    const float radius = static_cast<float>(args[4]);

    Instance* instB = INSTANCE_Find(introB->UniqueID);
    const cdc::Vector& posA = instA->matrix[segA].col3;
    const cdc::Vector& posB = (instB != nullptr) ? static_cast<const cdc::Vector&>(instB->matrix[segB].col3)
                                                 : static_cast<const cdc::Vector&>(introB->position);
    const cdc::Vector3 delta = posA - posB;
    return (delta.Len3Squared() < radius * radius) ? 1 : 0;
}

// 0x00430060 (PDB: 0x004312f0)
int EVENT_SegmentVsSegmentBoxCheck(int args[])
{
    auto* instA = reinterpret_cast<Instance*>(args[0]);
    const int segA = args[1];
    auto* introB = reinterpret_cast<Intro*>(args[2]);
    const int segB = args[3];

    Instance* instB = INSTANCE_Find(introB->UniqueID);
    const cdc::Vector& posA = instA->matrix[segA].col3;
    const cdc::Vector& posB = (instB != nullptr) ? static_cast<const cdc::Vector&>(instB->matrix[segB].col3)
                                                 : static_cast<const cdc::Vector&>(introB->position);
    return SegmentVsBoxCheck(posB - posA, args[4], args[5], args[6]) ? 1 : 0;
}

// 0x004302b0 (PDB: 0x00431540)
void EVENT_GetPosFromModelMarker(cdc::Vector3* outPos, Instance* instance, int markerID)
{
    GetMarkerPositionOrOrigin(*outPos, instance, markerID);
}

// 0x00430300 (PDB: 0x00431590)
void EVENT_ApplyForceFromUnitMarker(Instance* instance, Intro* markerIntro, int magnitude)
{
    const cdc::Vector3 f = CalcUnitMarkerForceVector(markerIntro->rotation, magnitude);
    DispatchForceMessage(instance, &f, nullptr, nullptr, nullptr, nullptr);
}

// 0x00430350 (PDB: 0x004315e0)
void EVENT_ApplyForceFromModelMarker(Instance* instance, int markerID, int magnitude)
{
    const cdc::Vector3 f = CalcModelMarkerForceVector(instance, markerID, magnitude);
    DispatchForceMessage(instance, &f, nullptr, nullptr, nullptr, nullptr);
}

// 0x004303a0 (PDB: 0x00431630)
void EVENT_ApplyTorqueFromUnitMarker(Instance* instance, Intro* markerIntro, int magnitude)
{
    const cdc::Vector3 t = CalcUnitMarkerForceVector(markerIntro->rotation, magnitude);
    DispatchForceMessage(instance, nullptr, nullptr, nullptr, &t, nullptr);
}

// 0x004303f0 (PDB: 0x00431680)
void EVENT_ApplyTorqueFromModelMarker(Instance* instance, int markerID, int magnitude)
{
    const cdc::Vector3 t = CalcModelMarkerForceVector(instance, markerID, magnitude);
    DispatchForceMessage(instance, nullptr, nullptr, nullptr, &t, nullptr);
}

// 0x00430440 (PDB: 0x004316d0)
void EVENT_ApplyForceFromUnitMarkerToModelMarker(Instance* instance, Intro* markerIntro, int magnitude, int targetMarkerID)
{
    const cdc::Vector3 f = CalcUnitMarkerForceVector(markerIntro->rotation, magnitude);
    cdc::Vector3 p;
    GetMarkerPositionOrOrigin(p, instance, targetMarkerID);
    DispatchForceMessage(instance, &f, &p, nullptr, nullptr, nullptr);
}

// 0x004304c0 (PDB: 0x00431750)
void EVENT_ApplyForceFromModelMarkerToModelMarker(Instance* instance, int dirMarkerID, int magnitude, int targetMarkerID)
{
    const cdc::Vector3 f = CalcModelMarkerForceVector(instance, dirMarkerID, magnitude);
    cdc::Vector3 p;
    GetMarkerPositionOrOrigin(p, instance, targetMarkerID);
    DispatchForceMessage(instance, &f, &p, nullptr, nullptr, nullptr);
}

// 0x00430540 (PDB: 0x004317d0)
void EVENT_ApplyImpulseFromUnitMarker(Instance* instance, Intro* markerIntro, int magnitude)
{
    const cdc::Vector3 imp = CalcUnitMarkerForceVector(markerIntro->rotation, magnitude);
    DispatchForceMessage(instance, nullptr, nullptr, &imp, nullptr, nullptr);
}

// 0x00430590 (PDB: 0x00431820)
void EVENT_ApplyImpulseFromModelMarker(Instance* instance, int markerID, int magnitude)
{
    const cdc::Vector3 imp = CalcModelMarkerForceVector(instance, markerID, magnitude);
    DispatchForceMessage(instance, nullptr, nullptr, &imp, nullptr, nullptr);
}

// 0x004305e0 (PDB: 0x00431870)
void EVENT_ApplyImpulseFromUnitMarkerToModelMarker(Instance* instance, Intro* markerIntro, int magnitude, int targetMarkerID)
{
    const cdc::Vector3 imp = CalcUnitMarkerForceVector(markerIntro->rotation, magnitude);
    cdc::Vector3 p;
    GetMarkerPositionOrOrigin(p, instance, targetMarkerID);
    DispatchForceMessage(instance, nullptr, &p, &imp, nullptr, nullptr);
}

// 0x00430660 (PDB: 0x004318f0)
void EVENT_ApplyImpulseFromModelMarkerToModelMarker(Instance* instance, int dirMarkerID, int magnitude, int targetMarkerID)
{
    const cdc::Vector3 imp = CalcModelMarkerForceVector(instance, dirMarkerID, magnitude);
    cdc::Vector3 p;
    GetMarkerPositionOrOrigin(p, instance, targetMarkerID);
    DispatchForceMessage(instance, nullptr, &p, &imp, nullptr, nullptr);
}

// 0x004306e0 (PDB: 0x00431970)
void EVENT_AtomApplyForceFromUnitMarker(Instance* instance, int atomIdx, Intro* markerIntro, int magnitude)
{
    const cdc::Vector3 f = CalcUnitMarkerForceVector(markerIntro->rotation, magnitude);
    DispatchForceMessage(instance, &f, nullptr, nullptr, nullptr, QueryInstanceAtom(instance, atomIdx));
}

// 0x00430760 (PDB: 0x004319f0)
void EVENT_AtomApplyForceFromModelMarker(Instance* instance, int atomIdx, int markerID, int magnitude)
{
    const cdc::Vector3 f = CalcModelMarkerForceVector(instance, markerID, magnitude);
    DispatchForceMessage(instance, &f, nullptr, nullptr, nullptr, QueryInstanceAtom(instance, atomIdx));
}

// 0x004307e0 (PDB: 0x00431a70)
void EVENT_AtomApplyTorqueFromUnitMarker(Instance* instance, int atomIdx, Intro* markerIntro, int magnitude)
{
    const cdc::Vector3 t = CalcUnitMarkerForceVector(markerIntro->rotation, magnitude);
    DispatchForceMessage(instance, nullptr, nullptr, nullptr, &t, QueryInstanceAtom(instance, atomIdx));
}

// 0x00430860 (PDB: 0x00431af0)
void EVENT_AtomApplyTorqueFromModelMarker(Instance* instance, int atomIdx, int markerID, int magnitude)
{
    const cdc::Vector3 t = CalcModelMarkerForceVector(instance, markerID, magnitude);
    DispatchForceMessage(instance, nullptr, nullptr, nullptr, &t, QueryInstanceAtom(instance, atomIdx));
}

// 0x004308e0 (PDB: 0x00431b70)
void EVENT_AtomApplyForceFromUnitMarkerToModelMarker(int args[])
{
    auto* instance = reinterpret_cast<Instance*>(args[0]);
    const int atomIdx = args[1];
    const auto* markerIntro = reinterpret_cast<Intro*>(args[2]);
    const int targetMarkerID = args[4];
    const cdc::Vector3 force = CalcUnitMarkerForceVector(markerIntro->rotation, args[3]);
    cdc::Vector3 p;
    GetMarkerPositionOrOrigin(p, instance, targetMarkerID);
    DispatchForceMessage(instance, &force, &p, nullptr, nullptr, QueryInstanceAtom(instance, atomIdx));
}

// 0x00430990 (PDB: 0x00431c20)
void EVENT_AtomApplyForceFromModelMarkerToModelMarker(int args[])
{
    auto* instance = reinterpret_cast<Instance*>(args[0]);
    const cdc::Vector3 force = CalcModelMarkerForceVector(instance, args[2], args[3]);
    cdc::Vector3 p;
    GetMarkerPositionOrOrigin(p, instance, args[4]);
    DispatchForceMessage(instance, &force, &p, nullptr, nullptr, QueryInstanceAtom(instance, args[1]));
}

// 0x00430a40 (PDB: 0x00431cd0)
void EVENT_AtomApplyImpulseFromUnitMarker(Instance* instance, int atomIdx, Intro* markerIntro, int magnitude)
{
    const cdc::Vector3 imp = CalcUnitMarkerForceVector(markerIntro->rotation, magnitude);
    DispatchForceMessage(instance, nullptr, nullptr, &imp, nullptr, QueryInstanceAtom(instance, atomIdx));
}

// 0x00430ac0 (PDB: 0x00431d50)
void EVENT_AtomApplyImpulseFromModelMarker(Instance* instance, int atomIdx, int markerID, int magnitude)
{
    const cdc::Vector3 imp = CalcModelMarkerForceVector(instance, markerID, magnitude);
    DispatchForceMessage(instance, nullptr, nullptr, &imp, nullptr, QueryInstanceAtom(instance, atomIdx));
}

// 0x00430b40 (PDB: 0x00431dd0)
void EVENT_AtomApplyImpulseFromUnitMarkerToModelMarker(int args[])
{
    auto* instance = reinterpret_cast<Instance*>(args[0]);
    const auto* um = reinterpret_cast<Intro*>(args[2]);
    const cdc::Vector3 imp = CalcUnitMarkerForceVector(um->rotation, args[3]);
    cdc::Vector3 p;
    GetMarkerPositionOrOrigin(p, instance, args[4]);
    DispatchForceMessage(instance, nullptr, &p, &imp, nullptr, QueryInstanceAtom(instance, args[1]));
}

// 0x00430bf0 (PDB: 0x00431e80)
void EVENT_AtomApplyImpulseFromModelMarkerToModelMarker(int args[])
{
    auto* instance = reinterpret_cast<Instance*>(args[0]);
    const cdc::Vector3 imp = CalcModelMarkerForceVector(instance, args[2], args[3]);
    cdc::Vector3 p;
    GetMarkerPositionOrOrigin(p, instance, args[4]);
    DispatchForceMessage(instance, nullptr, &p, &imp, nullptr, QueryInstanceAtom(instance, args[1]));
}

// 0x00430ca0 (PDB: 0x00431f30)
void EVENT_ApplyCentralForceTowardsModelMarker(int args[])
{
    auto* fromInst = reinterpret_cast<Instance*>(args[0]);
    const int fromMarker = args[1];
    auto* toInst = reinterpret_cast<Instance*>(args[2]);
    const int toMarker = args[3];
    const int magnitude = args[4];

    cdc::Vector3 fromPos;
    cdc::Vector3 toPos;
    GetMarkerPositionOrOrigin(fromPos, fromInst, fromMarker);
    GetMarkerPositionOrOrigin(toPos, toInst, toMarker);

    cdc::Vector3 dir = toPos - fromPos;
    if (!dir.IsZero3()) {
        dir.Normalize3();
        const float mag = static_cast<float>(magnitude);
        const cdc::Vector3 scaled = cdc::Vector3::Make(dir.x * mag, dir.y * mag, dir.z * mag);
        DispatchForceMessage(fromInst, &scaled, nullptr, &fromPos, nullptr, nullptr);
    }
}

// 0x00430d80 (PDB: 0x00432010)
int EVENT_SegmentVsModelmarkerSphereCheck(int args[])
{
    auto* segInst = reinterpret_cast<Instance*>(args[0]);
    const int segIdx = args[1];
    auto* markerInst = reinterpret_cast<Instance*>(args[2]);
    const int markerID = args[3];
    const float radius = static_cast<float>(args[4]);

    cdc::Matrix mat;
    if (segInst == nullptr || markerInst == nullptr ||
        COLLIDE_GetHMarkerTransformFromID(markerInst, markerID, &mat, false) == 0) {
        return 0;
    }

    const cdc::Vector& segPos = segInst->matrix[segIdx].col3;
    const cdc::Vector3 delta = segPos - mat.col3;
    return (delta.Len3Squared() < radius * radius) ? 1 : 0;
}

// 0x00430e20 (PDB: 0x004320b0)
int EVENT_segmentVsModelmarkerBoxCheck(int args[])
{
    auto* segInst = reinterpret_cast<Instance*>(args[0]);
    const int segIdx = args[1];
    auto* markerInst = reinterpret_cast<Instance*>(args[2]);
    const int markerID = args[3];

    if (segInst == nullptr || markerInst == nullptr) {
        return 0;
    }
    const cdc::Vector& segPos = segInst->matrix[segIdx].col3;
    cdc::Matrix mat;
    if (COLLIDE_GetHMarkerTransformFromID(markerInst, markerID, &mat, false) == 0) {
        return 0;
    }
    return SegmentVsBoxCheck(mat.col3 - segPos, args[4], args[5], args[6]) ? 1 : 0;
}

// 0x00430f60 (PDB: 0x004321f0)
int EVENT_GetDistanceMMToMM(int args[])
{
    cdc::Vector3 posA;
    cdc::Vector3 posB;
    GetMarkerPositionOrOrigin(posA, reinterpret_cast<Instance*>(args[0]), args[1]);
    GetMarkerPositionOrOrigin(posB, reinterpret_cast<Instance*>(args[2]), args[3]);
    return EVENT_Dist3(&posA, &posB);
}

// 0x00431010 (PDB: 0x004322a0)
int EVENT_GetDistancePPToMM(Instance* a, Instance* b, int markerID)
{
    cdc::Vector3 markerPos;
    GetMarkerPositionOrOrigin(markerPos, b, markerID);
    return EVENT_Dist3(&a->position, &markerPos);
}

// 0x00431010 (PDB ICF — Intro* +0x10 == position, same layout offset as Instance::position)
int EVENT_GetDistancePPiToMM(Intro* a, Instance* b, int markerID)
{
    cdc::Vector3 markerPos;
    GetMarkerPositionOrOrigin(markerPos, b, markerID);
    return EVENT_Dist3(&a->position, &markerPos);
}

// 0x00431090 (PDB: 0x00432320)
int EVENT_GetRelativeZRotFromInstanceToInstance(Instance* from, Instance* to)
{
    return CalcRelativeAngleToInstance(from, to, false);
}

// 0x004311c0 (PDB: 0x00432450)
int EVENT_GetRelativeXRotFromInstanceToInstance(Instance* from, Instance* to)
{
    return CalcRelativeAngleToInstance(from, to, true);
}

// ============================================================================
// Main Process Loop
// ============================================================================

typedef void (*UnitEventMainFunc)(GameTracker*, StreamUnit*, EventGlobalData*);

// 0x0042ff40 (PDB: 0x00430fd0)
void EVENT_Process()
{
    EVENT_ProcessMovingWater();
    EVENT_ProcessSoundStreams();
    EVENT_ProcessSounds();

    for (int i = 0; i < 8; ++i) {
        StreamUnit& unit = StreamUnitList[i];
        if (unit.used == 2 && unit.level != nullptr && unit.level->relocModule != nullptr && unit.EventMain != nullptr) {
            EVENT_ProcessUnitEventVariableStorage(&unit);
            reinterpret_cast<UnitEventMainFunc>(unit.EventMain)(&gameTrackerX, &unit, &s_eventGlobalData);
        }
    }
}

// ============================================================================
// Retail ICF / Debug No-ops (0x004702f0)
// ============================================================================

void EVENT_Dummy() {}
void EVENT_DisplayString(const char* str, int time) { (void)str; (void)time; }
void EVENT_DisplayStringXY(const char* str, int x, int y, int time) { (void)str; (void)x; (void)y; (void)time; }
void EVENT_Trace(const char* str, int p1) { (void)str; (void)p1; }
void EVENT_GUILineTrace(unsigned int a, unsigned int b) { (void)a; (void)b; }
void EVENT_GUIVarTrace(unsigned int a, unsigned int b) { (void)a; (void)b; }
void EVENT_GUIBlockTrace(unsigned int a, unsigned int b, unsigned int c, unsigned int d) { (void)a; (void)b; (void)c; (void)d; }
void EVENT_AddArtifact(int artifact) { (void)artifact; }
void EVENT_RigidBodyReset() {}
void EVENT_RigidBodyThrowRandom() {}
void EVENT_PrintScalarExpression(int a, int b) { (void)a; (void)b; }
void EVENT_TestCommand1(Instance* inst, int a) { (void)inst; (void)a; }
void EVENT_TestCommand2(Instance* a, Instance* b) { (void)a; (void)b; }
