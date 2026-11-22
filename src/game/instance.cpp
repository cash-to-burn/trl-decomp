#include "game/instance.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/List.h"
#include "game/Objects/objects.h"
#include "game/Save/SaveInfo.h"
#include "game/Stream/stream.h"
#include "game/anim/anim.h"
#include "game/anim/footlockcontroller.h"
#include "game/camera/camera.h"
#include "game/collide.h"
#include "game/globalinfo.h"
#include "game/main.h"
#include "game/markup.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/player/player.h"
#include "game/ragdoll.h"
#include "game/spline.h"
#include <cmath>
#include <cstring>
#include <new>

#if defined(_MSC_VER)
#define INSTANCE_STRICMP _stricmp
#else
#include <strings.h>
#define INSTANCE_STRICMP strcasecmp
#endif

// Forward declarations for minimal external subsystems not yet exposed as full headers
struct Cloth;
struct RigidBodyProp;
class CSenseManager;

namespace cdc {
class ISceneCell;
class ISceneEntity {
public:
    virtual ~ISceneEntity() = default;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual void Slot3() = 0;
    virtual void Slot4() = 0;
    virtual void Slot5() = 0;
    virtual void Slot6() = 0;
    virtual void Slot7() = 0;
    virtual void Slot8() = 0;
    virtual void SetCell(ISceneCell* cell) = 0; // vtable +0x24
};
} // namespace cdc

struct CellGroup {
    virtual void Slot0() = 0;
    virtual void Slot1() = 0;
    virtual void Slot2() = 0;
    virtual cdc::ISceneCell* GetCell(int idx) = 0; // vtable +0x0c
};

struct LightInstance {
    uint8_t pad00[0x1c];
    BaseInstance* lightInstance; // 0x1c
    uint8_t pad20[0x64 - 0x20];
};
static_assert(sizeof(LightInstance) == 0x64, "LightInstance size mismatch");
static_assert(offsetof(LightInstance, lightInstance) == 0x1c, "LightInstance::lightInstance offset mismatch");

struct AnimFxRandSfx {
    int16_t flags;          // 0x00
    int8_t weight0;         // 0x02
    int8_t weight1;         // 0x03
    int8_t weight2;         // 0x04
    int8_t volMin0;         // 0x05
    int8_t volMin1;         // 0x06
    int8_t volMin2;         // 0x07
    int8_t volMax0;         // 0x08
    int8_t volMax1;         // 0x09
    int8_t volMax2;         // 0x0a
    int8_t pad0b;           // 0x0b
    int sfxID0;             // 0x0c
    int sfxID1;             // 0x10
    int sfxID2;             // 0x14
    float pitchMin0;        // 0x18
    float pitchMin1;        // 0x1c
    float pitchMin2;        // 0x20
    float pitchMax0;        // 0x24
    float pitchMax1;        // 0x28
    float pitchMax2;        // 0x2c
    int timeout;            // 0x30
};
static_assert(sizeof(AnimFxRandSfx) == 0x34, "AnimFxRandSfx size mismatch");

struct AnimFxSingleSfx {
    uint8_t isStreamFlag;   // 0x00 (0 => AnimSoundStreamData)
    uint8_t pad01[3];       // 0x01
    int16_t flags;          // 0x04
    int8_t volMin;          // 0x06
    int8_t volMax;          // 0x07
    int sfxID;              // 0x08
    float pitchMin;         // 0x0c
    float pitchMax;         // 0x10
    float delayMin;         // 0x14
    float delayMax;         // 0x18
    int timeout;            // 0x1c
};
static_assert(sizeof(AnimFxSingleSfx) == 0x20, "AnimFxSingleSfx size mismatch");

struct AnimFxScriptSfx {
    int16_t command;        // 0x00
    int8_t paramA;          // 0x02
    int8_t paramB;          // 0x03
    int paramC;             // 0x04
    int paramD;             // 0x08
};
static_assert(sizeof(AnimFxScriptSfx) == 0x0c, "AnimFxScriptSfx size mismatch");

struct ModelTargetEntry {
    int16_t segment;        // 0x00
    int16_t pad02;          // 0x02
    float x;                // 0x04
    float y;                // 0x08
    float z;                // 0x0c
    uint32_t pad10[3];      // 0x10
    uint32_t id;            // 0x1c
};
static_assert(sizeof(ModelTargetEntry) == 0x20, "ModelTargetEntry size mismatch");

struct RelativePosScratchEntry {
    cdc::Matrix invMat;     // 0x00
    Instance* instance;     // 0x40
    uint8_t pad44[12];      // 0x44
};
static_assert(sizeof(RelativePosScratchEntry) == 0x50, "RelativePosScratchEntry size mismatch");

// External engine globals
struct MainTracker {
    int mainState;
    int previousState;
    int movieNum;
    int done;
};
extern MainTracker mainTrackerX;                    // 0x010e5910 (done at 0x010e591c)
extern GameTracker gameTrackerX;                    // 0x010e52b0 (PDB: 0x010e7ff0)
extern Player* gPlayer;                             // 0x0111707c
extern CSenseManager* gSenseManager;                // 0x01117490
extern int FX_GeneralEffectsToDelete;               // 0x01089d34
extern LightInstance gLightInstances[16];           // 0x010e4c60

// Global instance definitions
InstanceList gInstanceList{};                       // 0x010c59e0
Instance gInstancePool[207]{};                      // 0x010c5e50
short gInstanceIntroUniqueIDs[207]{};               // 0x010c5b00
short gInstanceCurrentStreamUnitIDs[207]{};         // 0x010c5ca0
unsigned int INSTANCE_QueryArg = 0;                 // 0x010c5e40
int gInstanceNumberOfBirths = 0;                    // 0x010c5e44 (active birth ID / pool reference)

// External engine routines
extern "C" {
void* getScratchAddr(int size);                                                                      // 0x004019c0
void freeScratchAddr(int size);                                                                      // 0x004019f0
}

// IntroData dispatch table at 0x00f15148
using IntroDataHandler = void (*)(Instance*, void*);
extern IntroDataHandler gIntroDataHandlers[];       // 0x00f15148

// External C++ subsystem routines
extern int COLLIDE_InsertDynamicMarker(BaseInstance* instance, HMarker* marker);                     // 0x00424680
extern int COLLIDE_GetHMarkerTransformFromID(BaseInstance* instance, int markerID, cdc::Matrix* mat, bool useOldMatrix); // 0x00425720

extern void EVENT_SoundGroupSetVolume(int group, int volume, int timeMs);                            // 0x0042c070
extern void EVENT_SoundGroupSetPitch(int group, int pitch, int timeMs);                              // 0x0042c0a0
extern int EVENT_IsSoundStreamPlaying(int handle);                                                   // 0x0042c3d0
extern int EVENT_CreateSoundStream(const char* name, int blockingID);                                // 0x0042c540
extern void EVENT_PositionSoundStream(int handle, cdc::Vector3* pos, int minDist, int maxVol);       // 0x0042c580
extern void EVENT_PlaySoundStream(int handle);                                                       // 0x0042c5a0
extern int EVENT_IsSoundStreamCueing(int handle);                                                    // 0x0042c620
extern int EVENT_AnySoundStreamPlaying();                                                            // 0x0042c710
extern void EVENT_StopSoundStream(int handle);                                                       // 0x0042c8f0

extern void EVENT_InstanceSplineSet(Instance* instance, int frame);                                  // 0x0042d530
extern void EVENT_LinkInstanceToBSP(Instance* instance);                                             // 0x0042d5b0
extern void EVENT_InstanceSetDirection(Instance* instance, int dir);                                 // 0x0042e200
extern void EVENT_InstanceSetMode(Instance* instance, int mode);                                     // 0x0042e260
extern void EVENT_InstanceStart(Instance* instance, int start);                                      // 0x0042e370
extern void EVENT_InstancePlayTo(Instance* instance, int frame);                                     // 0x0042e3b0
extern void EVENT_InstanceSetClip(Instance* instance, int beg, int end);                             // 0x0042e520
extern bool EVENT_RemoveInstanceFromBSP(Instance* instance, int flag);                               // 0x0042ef30

extern void FONT_DebugPrint(const char* fmt, ...);                                                   // 0x00432510
extern unsigned int CLOTH_SetupCloth(Instance* instance, ClothSetup* setup, int flag, Cloth* cloth); // 0x00432cd0
extern void CLOTH_CleanUpCloth(Cloth* cloth);                                                        // 0x00432e10
extern void CLOTH_TurnOnCloth(Cloth* cloth);                                                         // 0x004342e0
extern void FX_EndFXInstanceEffects(BaseInstance* instance, int graceful);                           // 0x00436290
extern void FX_StopAllGlowEffects(BaseInstance* instance, int a, int b);                             // 0x004382e0 (Wait: 0x4572fd passes -1, inst -> 0x4382e0)
extern void FX_StartFXInstanceEffect(Instance* instance, AnimFxHeader* header, Model* host, int a, int b, uint8_t c); // 0x004455e0
extern void FX_StartInstanceEffect(Instance* instance, ObjectEffectData* effectData, void* unused, int one); // 0x00445ef0

extern void LIGHT_KillAllDynamicLights(BaseInstance* instance);                                      // 0x0045aaa0
extern void OBTABLE_InstanceInit(Instance* instance);                                                // 0x00461c60
extern void OBTABLE_GetInstanceCollideFunc(Instance* instance);                                      // 0x00461d00
extern void OBTABLE_GetInstanceAdditionalCollideFunc(Instance* instance);                            // 0x00461d30
extern void OBTABLE_GetInstanceProcessFunc(Instance* instance);                                      // 0x00461d60
extern void OBTABLE_GetInstanceQueryFunc(Instance* instance);                                        // 0x00461d90
extern void OBTABLE_GetInstanceMessageFunc(Instance* instance);                                      // 0x00461dc0
extern Object* OBTABLE_FindObject(int objectID);                                                     // 0x00461f40

extern unsigned int SCRIPT_CountFramesInSpline(const MultiSpline* spline);                           // 0x004652f0
extern unsigned int SCRIPT_GetSplineFrameNumber(const MultiSpline* spline);                          // 0x00465320
extern MultiSpline* SCRIPT_GetMultiSpline(Instance* instance);                                       // 0x00465330
extern void SCRIPT_InstanceSplineSet(Instance* instance, int frame);                                 // 0x00465420
extern bool SCRIPT_InstanceSplineProcess(Instance* instance, MultiSpline* spline, float step);       // 0x00465550
extern void* CIRC_Alloc(int size);                                                                   // 0x00469460

extern void CAMERA_Control(Camera* camera, Instance* playerInstance);                                // 0x0047eff0
extern void ENEMY_MoveInstanceTracker(Instance* instance);                                           // 0x004bb040
extern void ENEMY_RemoveFromInstanceTracker(Instance* instance);                                     // 0x004bb080
extern bool ENEMY_AddToInstanceTracker(Instance* instance);                                          // 0x004bbba0
extern void ENEMY_HandleNavigationBlocker(Instance* instance);                                       // 0x004bd500
extern void ENEMY_RemoveNavigationBlocker(Instance* instance);                                       // 0x004bd580

extern AnimFragment* G2Instance_GetKeylist(BaseInstance* instance, int animIdx);                     // 0x004dee70
extern void G2Instance_BuildClothTransforms(Instance* instance);                                     // 0x004deed0
extern void G2Instance_BuildVirtualTransforms(Instance* instance);                                   // 0x004deef0
extern void G2Instance_SetTransformsToIdentity(BaseInstance* instance);                              // 0x004df4b0

extern void FLAMMABLE_Process(Instance* instance, GameTracker* gt);                                  // 0x0052c410
extern int OBJ_CheckFamily(Instance* instance, uint16_t family);                                     // 0x005317d0
extern void MULTIBODY_RemoveInstanceFromRigidBodySystem(BaseInstance* instance);                     // 0x00553550
extern void MULTIBODY_CreateAnimatedGeomsFromModel(BaseInstance* instance, int modelNum, const RigidBodyProp* prop); // 0x00555260
extern bool MULTIBODY_LineProbe(unsigned int mask, const cdc::Vector3& start, const cdc::Vector3& end, void* outResult, BaseInstance* ignore); // 0x00556060
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);                 // 0x005d3740

extern void DYNSFX_SetSfxTimeOut(unsigned int handle, float timeout);                                // 0x005c46c0
extern unsigned int DYNSFX_PlayDelayed3DSound(cdc::Vector3* pos, unsigned int sfxID, float pitch, int minVol, int maxVol, float delay); // 0x005c5610
extern void SFXPROG_StartInstancePeriodicSound(SoundInstanceData* data, unsigned int id);            // 0x005c8530
extern void SFXPROG_StartEventInstanceSound(SoundInstanceData* data, unsigned int id);               // 0x005c8560
extern void SFXPROG_StartEventInstancePadshock(SoundInstanceData* data, unsigned int id);            // 0x005c8600
extern void SFXPROG_StopInstancePeriodicSound(SoundInstanceData* data, unsigned int id);             // 0x005c8630
extern void SFXPROG_StopEventInstanceSound(SoundInstanceData* data, unsigned int id);                // 0x005c8690
extern void SFXPROG_StopEventInstancePadshock(SoundInstanceData* data, unsigned int id);             // 0x005c86f0
extern SoundInstanceData* SFXPROG_AllocInstanceData(SFXData* sfxData);                               // 0x005c87a0
extern void SFXPROG_ProcessInstanceSounds(SoundInstanceData* data, cdc::Vector3* pos, bool silent, BaseInstance* inst); // 0x005c8900
extern void SFXPROG_EndInstanceSounds(SoundInstanceData* data);                                      // 0x005c7b70
extern void SFXPROG_FreeInstanceData(SoundInstanceData* data);                                       // 0x005c7aa0
extern int SOUND_GetSfxVolume();                                                                     // 0x005c9340
extern int SOUND_RandomVolume(int minVol, int maxVol);                                               // 0x005c96a0
extern float SOUND_RandomPitch(float minPitch, float maxPitch);                                      // 0x005c96f0
extern float SOUND_RandomDelay(float minDelay, float maxDelay);                                      // 0x005c9770
extern void SRMUSIC_SetMusicVariable(int var, int value);                                            // 0x005ca3c0
extern int SRMUSIC_GetMusicVariable(int var);                                                        // 0x005ca3d0

class SceneLayer {
public:
    static void RemoveInstance(BaseInstance* instance);                                              // 0x005c1d80
};

class CSenseManager {
public:
    void AddInstance(Instance* instance);                                                            // 0x00599140
};

// Ragdoll dtor helper matching inlined 0x004560c0 / 0x0051d120
struct RagdollDestroyHelper {
    static void Destroy(Ragdoll* ragdoll)
    {
        if (ragdoll != nullptr) {
            ragdoll->~Ragdoll();
            cdc::Alloc::Default()->Free(ragdoll);
        }
    }
};

namespace {

inline SoundStreamHolder* GetSoundStreamHolders()
{
    return reinterpret_cast<SoundStreamHolder*>(&gameTrackerX.pad170[0]);
}

inline int& GetCurrentPlayerObjectID()
{
    return *reinterpret_cast<int*>(&gameTrackerX.pad430[4]);
}

inline cdc::Matrix* GetMatrixFromPool(cdc::Matrix* poolBase, int segIndex)
{
    return poolBase + segIndex;
}

inline cdc::Vector3 ToVec3(const cdc::Vector& v)
{
    return cdc::Vector3::Make(v.x, v.y, v.z, 1.0f);
}

inline cdc::Euler MakeEuler(float x, float y, float z)
{
    cdc::Euler e{};
    e.x = x;
    e.y = y;
    e.z = z;
    return e;
}

inline float VecLength(const cdc::Vector& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

inline float VecLengthSq(const cdc::Vector& v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

inline uint8_t ComputeCollisionNodeMask(uint32_t oflags)
{
    uint8_t mask = 0;
    if (oflags & 0x20u) {
        mask |= 0x01;
    }
    if (oflags & 0x08u) {
        mask |= 0x02;
    }
    if (oflags & 0x10u) {
        mask |= 0x04;
    }
    if (oflags & 0x04u) {
        mask |= 0x10;
    }
    if (oflags & 0x01u) {
        mask |= 0x08;
    }
    return mask;
}

void ApplyInstanceFlagsAndPostActivation(Instance* instance)
{
    if ((instance->iflags & 0x40000) != 0) {
        instance->iflags2 |= 0x20000000;
    } else {
        instance->iflags2 &= ~0x20000000;
    }
    instance->iflags &= ~0x40000;
}

// 0x004544c0 (PDB: 0x00455ac0 / ?INSTANCE_Deactivate@@YAXPAUInstance@@@Z)
void INSTANCE_Deactivate(Instance* instance)
{
    if (gameTrackerX.gameMode == 6) {
        return;
    }

    instance->iflags2 |= 0x01;
    if ((instance->object->oflags2 & 0x4000000) != 0) {
        return;
    }

    instance->iflags |= 0x40000;
    instance->iflags2 |= 0x20000000;

    if (instance->animComponent != nullptr) {
        const cdc::Vector3& scale = instance->object->modelList[instance->currentRenderModel]->modelScale;
        const cdc::Vector3 pos = instance->position;
        cdc::Matrix* matrix = instance->matrix;
        matrix->Build_XYZOrder(instance->rotation);
        matrix->Scale(scale);
        matrix->SetTrans(pos);
        *instance->oldMatrix = *instance->matrix;
    }

    if (instance->messageFunc != nullptr) {
        INSTANCE_Reactivate(instance);
        instance->messageFunc(instance, 0x40026, 0);
    }
}

// 0x00454720 (PDB: 0x00455d60 / ?INSTANCE_Introduced@@YAHPAUIntro@@@Z)
int INSTANCE_Introduced(Intro* intro)
{
    for (Instance* inst = gInstanceList.first; inst != nullptr; inst = inst->next) {
        if (inst->introUniqueID == intro->UniqueID) {
            return 1;
        }
    }
    if (SAVE_HasSavedIntro(intro->UniqueID) != nullptr) {
        return 1;
    }
    if ((intro->introFlags & 0x80000000u) != 0 || SAVE_IsIntroDeadDead(intro) != 0) {
        return 1;
    }
    return 0;
}

// 0x004549a0 (PDB: 0x00455fe0 / ?INSTANCE_SplineUpdate@@YAXPAUInstance@@PAUMultiSpline@@@Z)
void INSTANCE_SplineUpdate(Instance* instance, MultiSpline* multiSpline)
{
    int direction = 0;
    if ((instance->iflags & 0x2000000) != 0) {
        direction = ((instance->iflags & 0x1000000) != 0) ? -1 : 1;
    }

    const int prevFrame = static_cast<int>(SCRIPT_GetSplineFrameNumber(multiSpline));
    const float timeStep = static_cast<float>(direction) * gameTrackerX.timeMult * (1.0f / 4096.0f);
    const bool finished = SCRIPT_InstanceSplineProcess(instance, multiSpline, timeStep);

    if (instance->splineFlags == 0) {
        if (finished && (instance->object->oflags & 0x4000) == 0) {
            instance->iflags &= ~0x02000000;
        }
        return;
    }

    const int curFrame = static_cast<int>(SCRIPT_GetSplineFrameNumber(multiSpline));
    const int numFrames = static_cast<int>(SCRIPT_CountFramesInSpline(multiSpline));

    if ((instance->splineFlags & 0x01) != 0) {
        const int target = instance->targetFrame;
        if (direction > 0) {
            int clampCur = (curFrame > numFrames) ? numFrames : curFrame;
            if ((prevFrame >= target && clampCur <= target) ||
                (prevFrame < clampCur && prevFrame <= target && clampCur + numFrames >= target)) {
                instance->iflags &= ~0x02000000;
                SCRIPT_InstanceSplineSet(instance, target);
                instance->splineFlags &= ~0x01;
                return;
            }
        } else {
            if ((prevFrame <= target && curFrame >= target) ||
                ((prevFrame > target || curFrame < prevFrame) && curFrame + numFrames >= target)) {
                instance->iflags &= ~0x02000000;
                SCRIPT_InstanceSplineSet(instance, target);
                instance->splineFlags &= ~0x01;
                return;
            }
        }
    }

    if ((instance->splineFlags & 0x02) != 0) {
        const int clipBeg = instance->clipBeg;
        const int clipEnd = instance->clipEnd;
        const uint32_t frameNow = SCRIPT_GetSplineFrameNumber(multiSpline);
        const char* name = instance->object->name;
        FONT_DebugPrint("Spline %s%d : clip(%d,%d) prevFrame=%d, frame=%d\n",
            name, instance->introNum, clipBeg, clipEnd, prevFrame, frameNow);

        bool wrapped = false;
        if (direction > 0) {
            if (curFrame >= clipEnd || prevFrame > curFrame) {
                if ((instance->splineFlags & 0x80) != 0) {
                    instance->iflags ^= 0x01000000;
                } else {
                    SCRIPT_InstanceSplineSet(instance, clipBeg);
                }
                if ((instance->object->oflags & 0x4000) == 0 &&
                    (instance->splineFlags & 0x40) != 0) {
                    instance->iflags &= ~0x02000000;
                }
                wrapped = true;
            }
        } else {
            if (curFrame <= clipBeg || prevFrame < curFrame) {
                if ((instance->splineFlags & 0x80) != 0) {
                    instance->iflags ^= 0x01000000;
                } else {
                    SCRIPT_InstanceSplineSet(instance, clipEnd);
                }
                if ((instance->object->oflags & 0x4000) == 0 &&
                    (instance->splineFlags & 0x40) != 0) {
                    instance->iflags &= ~0x02000000;
                }
                wrapped = true;
            }
        }
        (void)wrapped;
        return;
    }

    if (finished) {
        FONT_DebugPrint("Spline %s%d prevFrame=%d, frame=%d\n",
            instance->object->name, instance->introNum, prevFrame, SCRIPT_GetSplineFrameNumber(multiSpline));
        if ((instance->object->oflags & 0x4000) != 0) {
            instance->iflags &= ~0x02000000;
        }
        if ((instance->splineFlags & 0x80) != 0) {
            instance->iflags ^= 0x01000000;
        } else {
            EVENT_InstanceStart(instance, 0);
        }
    }
}

// 0x00454ce0 (PDB: 0x00456320 / ?INSTANCE_IntroduceSplineInfo@@YAXPAUInstance@@@Z)
void INSTANCE_IntroduceSplineInfo(Instance* instance)
{
    MultiSpline* spline = SCRIPT_GetMultiSpline(instance);
    if (spline == nullptr || (instance->object->oflags2 & 0x200000) != 0) {
        instance->iflags &= 0xFFFFFFFFu;
        return;
    }

    SavedIntroSpline* saved = SAVE_GetIntroSpline(instance);
    if (saved != nullptr) {
        SCRIPT_InstanceSplineSet(instance, saved->splineKeyFrame);
        instance->oldPos = instance->position;
        instance->splineFlags = saved->splineFlags;
        instance->clipBeg = static_cast<int16_t>(saved->splineClipBeg);
        instance->clipEnd = static_cast<int16_t>(saved->splineClipEnd);
        if ((saved->splineFlags & 0x100) != 0) {
            instance->iflags |= 0x01000000;
        }
        if ((saved->splineFlags & 0x200) != 0) {
            instance->iflags |= 0x02000000;
        }
        if ((saved->splineFlags & 0x10) != 0) {
            if (spline->positional != nullptr) {
                spline->positional->flags |= 0x01;
            }
            if (spline->rotational != nullptr) {
                spline->rotational->flags |= 0x01;
            }
            if (spline->scaling != nullptr) {
                spline->scaling->flags |= 0x01;
            }
        }
        return;
    }

    instance->splineFlags = 0;
    EVENT_InstanceSplineSet(instance, 0);

    Intro* intro = instance->intro;
    const uint32_t flags = intro->introFlags;
    EVENT_InstanceStart(instance, (flags & 0x200) != 0 ? 1 : 0);
    EVENT_InstanceSetDirection(instance, (flags & 0x100) != 0 ? 1 : 0);

    if ((flags & 0x01) != 0) {
        EVENT_InstancePlayTo(instance, intro->endFrame);
    }
    if ((flags & 0x02) != 0) {
        EVENT_InstanceSetClip(instance, intro->startFrame, intro->endFrame);
    }
    if ((flags & 0x10) != 0) {
        EVENT_InstanceSetMode(instance, 1);
    }
    if ((flags & 0x20) != 0) {
        EVENT_InstanceSetMode(instance, 2);
    }
    if ((flags & 0x40) != 0) {
        EVENT_InstanceSetMode(instance, 3);
    }
    if ((flags & 0x80) != 0) {
        EVENT_InstanceSetMode(instance, 4);
    }
}

// 0x00455750 (PDB: 0x00456d90 / ?FindStreamHolderWithID@@YAPAUSoundStreamHolder@@H@Z)
SoundStreamHolder* FindStreamHolderWithID(int blockingID)
{
    SoundStreamHolder* holders = GetSoundStreamHolders();
    for (int i = 0; i < 2; ++i) {
        if (holders[i].blockingID == blockingID) {
            return &holders[i];
        }
    }
    return nullptr;
}

// 0x00455940 (PDB: 0x00456f80 / ?CheckSoundStreamMusicVariables@@YA_NPAUObjectStreamSound@@@Z)
bool CheckSoundStreamMusicVariables(ObjectStreamSound* stream)
{
    for (int i = 0; i < 4; ++i) {
        if (stream->musicVars[i] != 0) {
            if (SRMUSIC_GetMusicVariable(static_cast<unsigned char>(stream->musicVars[i])) == 0) {
                return false;
            }
        }
    }
    return true;
}

// 0x00455980 (PDB: 0x00456fc0 / ?ChooseStream@@YAPAUObjectStreamSound@@PAUInstance@@PAUAnimSoundStreamData@@@Z)
ObjectStreamSound* ChooseStream(Instance* instance, AnimSoundStreamData* data)
{
    ObjectStreamSound** streamList = instance->object->soundData->streamList;
    int validMask = 0;
    int totalWeight = 0;

    for (int i = 0; i < 8; ++i) {
        const signed char streamIdx = data->idx[i];
        if (streamIdx >= 0) {
            ObjectStreamSound* stream = streamList[streamIdx];
            if (CheckSoundStreamMusicVariables(stream)) {
                totalWeight += stream->chooseChance;
                validMask |= (1 << i);
            }
        }
    }

    if (totalWeight <= 0) {
        return nullptr;
    }

    int roll = MATH3D_rand() % totalWeight;
    for (int i = 0; i < 8; ++i) {
        if ((validMask & (1 << i)) != 0) {
            ObjectStreamSound* stream = streamList[data->idx[i]];
            roll -= stream->chooseChance;
            if (roll <= 0) {
                if ((MATH3D_rand() % 100) < stream->playChance) {
                    return stream;
                }
            }
        }
    }
    return nullptr;
}

// 0x00456030 (PDB: 0x004576b0 / ?INSTANCE_RADInit@@YAXPAUInstance@@@Z)
void INSTANCE_RADInit(Instance* instance)
{
    ObjectDTPData* dtp = instance->object->objectDTPData;
    if (dtp == nullptr) {
        return;
    }
    const ObjectDTPData::ObjectHeader& hdr = dtp->Header;
    if (hdr.RAD_Icon_Movable) {
        instance->iflags3 |= 0x40000;
    }
    if (hdr.RAD_Icon_Technical) {
        instance->iflags3 |= 0x200000;
    }
    if (hdr.RAD_Icon_PhysUnstable) {
        instance->iflags3 |= 0x400000;
    }
    if (hdr.RAD_Icon_ChemUnstable) {
        instance->iflags3 |= 0x1000000;
    }
}

// 0x00456400 (PDB: 0x00457a80 / ?INSTANCE_IntroduceCommon1@@YAXPAUInstance@@@Z)
void INSTANCE_IntroduceCommon1(Instance* instance)
{
    const uint8_t nodeMask = ComputeCollisionNodeMask(static_cast<uint32_t>(instance->object->oflags));
    instance->collisionFlags = static_cast<signed char>(nodeMask);
    LIST_InsertFunc(&gInstanceList.group[nodeMask], &instance->node);

    OBTABLE_GetInstanceCollideFunc(instance);
    OBTABLE_GetInstanceProcessFunc(instance);
    OBTABLE_GetInstanceQueryFunc(instance);
    OBTABLE_GetInstanceMessageFunc(instance);
    OBTABLE_GetInstanceAdditionalCollideFunc(instance);
    MULTIBODY_CreateAnimatedGeomsFromModel(instance, 0, nullptr);
    INSTANCE_RADInit(instance);
    OBTABLE_InstanceInit(instance);
}

// 0x00456490 (PDB: 0x00457b10 / ?INSTANCE_IntroduceCommon2@@YAXPAUInstance@@@Z)
void INSTANCE_IntroduceCommon2(Instance* instance)
{
    EVENT_LinkInstanceToBSP(instance);
    INSTANCE_InitEffects(instance, instance->object, false);

    if (instance->fadeValue < 0.0f || instance->fadeValue >= 1.0f) {
        instance->fadeValue = 0.0f;
    }

    Model* baseModel = instance->object->modelList[instance->currentBaseModel];
    if (baseModel->markUpList != nullptr) {
        if (OBJ_CheckFamily(instance, 0x22) == 0 && OBJ_CheckFamily(instance, 0x1e) == 0) {
            gMarkUpDetector->AddInstanceMarkup(instance, 0xFFFFFFFFu);
        }
    }

    if (instance->object->maxCheckeeDistance != 0.0f) {
        instance->maxCheckeeDistance = instance->object->maxCheckeeDistance;
    }

    if (gSenseManager != nullptr &&
        instance != gameTrackerX.playerInstance &&
        instance->parent != gameTrackerX.playerInstance) {
        gSenseManager->AddInstance(instance);
    }

    if (instance->intro != nullptr) {
        if (EVENT_RemoveInstanceFromBSP(instance, 1)) {
            instance->iflags3 |= 0x20;
        }
    }
}

// 0x004565e0 (PDB: 0x00457c60 / ?INSTANCE_BirthCommon@@YAXPAUInstance@@_N@Z)
void INSTANCE_BirthCommon(Instance* instance, bool runEffects)
{
    instance->oldPos = instance->position;
    instance->initialPos = instance->position;
    instance->oldRotation = instance->rotation;

    MultiSpline* spline = SCRIPT_GetMultiSpline(instance);
    if (spline == nullptr || (instance->object->oflags2 & 0x200000) != 0) {
        instance->iflags |= 0x100000;
    }

    INSTANCE_IntroduceCommon1(instance);

    if (runEffects) {
        INSTANCE_InitEffects(instance, instance->object, false);
    }

    Model* baseModel = instance->object->modelList[instance->currentBaseModel];
    if (baseModel->markUpList != nullptr) {
        if (OBJ_CheckFamily(instance, 0x22) == 0 && OBJ_CheckFamily(instance, 0x1e) == 0) {
            gMarkUpDetector->AddInstanceMarkup(instance, 0xFFFFFFFFu);
        }
    }

    if (instance->object->maxCheckeeDistance != 0.0f) {
        instance->maxCheckeeDistance = instance->object->maxCheckeeDistance;
    }

    if (gSenseManager != nullptr &&
        instance != gameTrackerX.playerInstance &&
        instance->parent != gameTrackerX.playerInstance) {
        gSenseManager->AddInstance(instance);
    }
}

} // namespace

// 0x00454480 (PDB: 0x00455a80 / ?INSTANCE_SwapMatrixPools@@YAXPAUInstance@@H@Z)
void INSTANCE_SwapMatrixPools(Instance* instance, int pool)
{
    Object* obj = instance->object;
    const int numSegs = obj->modelList[instance->currentRenderModel]->numSegments;
    const int offset = ((obj->oflags2 & 0x80) == 0) ? 1 : 0;

    if (pool == 0) {
        instance->matrix = instance->matrixPool[0] + offset;
        instance->oldMatrix = instance->matrixPool[1] + offset;
    } else {
        instance->matrix = instance->matrixPool[1] + offset;
        instance->oldMatrix = instance->matrixPool[0] + offset;
    }
    (void)numSegs;
}

// 0x00454540 (PDB: 0x00455b70 / ?INSTANCE_Reactivate@@YAXPAUInstance@@@Z)
void INSTANCE_Reactivate(Instance* instance)
{
    if (instance->iflags2 & 0x01) {
        instance->iflags2 &= ~0x01;
        if ((instance->object->oflags2 & 0x4000000) == 0) {
            if ((instance->iflags & 0x40000) != 0) {
                instance->iflags2 |= 0x20000000;
            } else {
                instance->iflags2 &= ~0x20000000;
            }
            instance->iflags &= ~0x40000;
            if (instance->messageFunc != nullptr) {
                instance->messageFunc(instance, 0x40026, 1);
            }
        }
    }
}

// 0x004545b0 (PDB: 0x00455be0 / ?INSTANCE_InitInstanceList@@YAXXZ)
void INSTANCE_InitInstanceList(void)
{
    gInstanceList.numInstances = 0;
    gInstanceList.first = nullptr;
    gInstanceList.instance = gInstancePool;
    gInstanceList.first_free = gInstancePool;
    gInstanceList.nextInstanceID = 1;

    for (int i = 0; i < 206; ++i) {
        gInstancePool[i].next = &gInstancePool[i + 1];
    }
    gInstancePool[206].next = nullptr;

    for (int i = 0; i < 32; ++i) {
        gInstanceList.group[i].next = nullptr;
        gInstanceList.group[i].prev = nullptr;
    }

    INSTANCE_ClearAllSoundStreamHolders();
}

// 0x00454670 (PDB: 0x00455ca0 / ?INSTANCE_NewInstance@@YAPAUInstance@@XZ)
Instance* INSTANCE_NewInstance(void)
{
    Instance* instance = gInstanceList.first_free;
    if (instance == nullptr) {
        return nullptr;
    }

    gInstanceList.first_free = instance->next;
    ++gInstanceList.numInstances;

    Instance* head = gInstanceList.first;
    instance->next = head;
    if (head != nullptr) {
        head->prev = instance;
    }
    instance->prev = nullptr;
    gInstanceList.first = instance;

    instance->instanceID = gInstanceList.nextInstanceID++;
    return instance;
}

// 0x004546d0 (PDB: 0x00455d10 / ?INSTANCE_InsertInstanceGroup@@YAXPAUInstance@@@Z)
void INSTANCE_InsertInstanceGroup(Instance* instance)
{
    const uint8_t mask = ComputeCollisionNodeMask(static_cast<uint32_t>(instance->object->oflags));
    instance->collisionFlags = static_cast<signed char>(mask);
    LIST_InsertFunc(&gInstanceList.group[mask], &instance->node);
}

// 0x00454770 (PDB: 0x00455db0 / ?INSTANCE_ProcessIntro@@YAXPAUInstance@@@Z)
void INSTANCE_ProcessIntro(Instance* instance)
{
    IntroData* introData = instance->introData;
    if (introData != nullptr) {
        IntroDataHandler fn = gIntroDataHandlers[introData->type];
        if (fn != nullptr) {
            fn(instance, introData + 1);
        }
    }
}

// 0x00454790 (PDB: 0x00455dd0 / ?INSTANCE_InitEffects@@YAXPAUInstance@@PAUObject@@_N@Z)
void INSTANCE_InitEffects(Instance* instance, Object* obj, bool reset)
{
    if ((obj->oflags & 0x800000) != 0 && !reset) {
        return;
    }
    if (obj->numberOfEffects == 0) {
        return;
    }

    ObjectEffectFXA* fx = obj->effectList;
    uint16_t info = fx->effectHeader.info;
    while (info != 0xffffu) {
        const uint8_t lo = static_cast<uint8_t>(info & 0xffu);
        if ((lo & 0x04u) == 0 && (lo & 0x03u) == 0x01u && fx->effectHeader.fxID == 0) {
            FX_StartInstanceEffect(instance, &fx->effectData, nullptr, 1);
        }
        const uint32_t advanceDwords = static_cast<uint32_t>(info >> 12);
        fx = reinterpret_cast<ObjectEffectFXA*>(reinterpret_cast<uint32_t*>(fx) + advanceDwords);
        info = fx->effectHeader.info;
    }
}

// 0x00454810 (PDB: 0x00455e50 / ?INSTANCE_EventIntroduceInstance@@YAXPAUIntro@@@Z)
void INSTANCE_EventIntroduceInstance(Intro* intro)
{
    if (intro != nullptr) {
        SAVE_SetDeadDeadBit(intro->UniqueID, false);
        intro->introFlags &= 0x7fffffffu;
    }
}

// 0x00454840 (PDB: 0x00455e80 / ?INSTANCE_AdditionalCollideFunctions@@YAXXZ)
void INSTANCE_AdditionalCollideFunctions(void)
{
    for (Instance* inst = gInstanceList.first; inst != nullptr; inst = inst->next) {
        if (gameTrackerX.gameMode == 6 && (inst->object->oflags & 0x40000) == 0) {
            continue;
        }
        if ((gameTrackerX.streamFlags & 0x1000) != 0) {
            continue;
        }
        if (inst->additionalCollideFunc != nullptr) {
            if ((inst->iflags2 & 0x24000000) == 0 || (inst->iflags2 & 0x08000000) != 0) {
                gameTrackerX.timeMult = gameTrackerX.globalTimeMult;
                gameTrackerX.oldtimeMult = gameTrackerX.globalTimeMult * 4096.0f;
                inst->additionalCollideFunc(inst, &gameTrackerX);
            }
        }
        if ((inst->iflags3 & 0x10) != 0) {
            ENEMY_HandleNavigationBlocker(inst);
        }
        if ((inst->object->oflags & 0x100000) != 0 || inst == gameTrackerX.playerInstance) {
            ENEMY_MoveInstanceTracker(inst);
        }
    }

    gameTrackerX.timeMult = gameTrackerX.globalTimeMult;
    gameTrackerX.oldtimeMult = gameTrackerX.globalTimeMult * 4096.0f;
}

// 0x00454920 (PDB: 0x00455f60 / ?INSTANCE_AdditionalAnimationFunctions@@YAXXZ)
void INSTANCE_AdditionalAnimationFunctions(void)
{
    for (Instance* inst = gInstanceList.first; inst != nullptr; inst = inst->next) {
        const bool skipPause = (gameTrackerX.gameMode == 6 && (inst->object->oflags & 0x40000) == 0) ||
            (gameTrackerX.streamFlags & 0x1000) != 0;
        if (!skipPause && (inst->iflags & 0x4000) == 0) {
            continue;
        }
        if (inst == gameTrackerX.playerInstance) {
            gPlayer->footLockControllerLeft->Apply();
            gPlayer->footLockControllerRight->Apply();
        }
        G2Instance_BuildClothTransforms(inst);
        G2Instance_BuildVirtualTransforms(inst);
    }
}

// 0x00454c70 (PDB: 0x004562b0 / ?INSTANCE_StartFade@@YAXPAUInstance@@@Z)
void INSTANCE_StartFade(Instance* instance)
{
    if (instance->fadeFrames == 0) {
        instance->fadeFrames = 1;
    }
    instance->iflags = (instance->iflags & ~0x800) | 0x40000000;
    instance->fadeType = 0;
    const float end = static_cast<float>(instance->targetFade) * (1.0f / 4096.0f);
    instance->fadeEnd = end;
    instance->fadeStep = (end - instance->fadeValue) / static_cast<float>(instance->fadeFrames);
}

// 0x00454ef0 (PDB: 0x00456530 / ?INSTANCE_SetupHModelList@@YAXPAUBaseInstance@@PAUObject@@@Z)
void INSTANCE_SetupHModelList(BaseInstance* baseInstance, Object* obj)
{
    const int numModels = static_cast<int>(obj->numModels);
    int totalPrims = 0;

    for (int m = 0; m < numModels; ++m) {
        Model* model = obj->modelList[m];
        const int numSegs = model->numSegments;
        for (int s = 0; s < numSegs; ++s) {
            const Segment& seg = model->segmentList[s];
            const HInfo* hinfo = static_cast<const HInfo*>(seg.hInfo);
            if (hinfo != nullptr && (seg.flags & 0x08) == 0) {
                totalPrims += hinfo->numHSpheres + hinfo->numHBoxes + hinfo->numHMarkers + hinfo->numHCapsules;
            }
        }
    }

    if (totalPrims == 0) {
        baseInstance->hModelList = nullptr;
        baseInstance->iflags2 |= 0x40000;
        return;
    }

    const size_t allocBytes = static_cast<size_t>(totalPrims + numModels * 2) * sizeof(HPrim);
    HModel* hModelList = static_cast<HModel*>(cdc::Alloc::Default()->Alloc(allocBytes, cdc::kMemTagDefault));
    baseInstance->hModelList = hModelList;
    HPrim* primCursor = reinterpret_cast<HPrim*>(hModelList + numModels);

    for (int m = 0; m < numModels; ++m) {
        Model* model = obj->modelList[m];
        HModel& hModel = hModelList[m];
        hModel.hPrimList = primCursor;
        hModel.numHPrims = 0;
        hModel.dynamicHMarkerList = nullptr;
        hModel.numDynamicHMarkers = 0;

        const int numSegs = model->numSegments;
        for (int s = 0; s < numSegs; ++s) {
            const Segment& seg = model->segmentList[s];
            const HInfo* hinfo = static_cast<const HInfo*>(seg.hInfo);
            if (hinfo == nullptr || (seg.flags & 0x08) != 0) {
                continue;
            }

            hModel.numHPrims += hinfo->numHSpheres + hinfo->numHBoxes + hinfo->numHMarkers + hinfo->numHCapsules;

            for (int i = 0; i < hinfo->numHSpheres; ++i) {
                primCursor->hpFlags = 0x2f;
                primCursor->withFlags = 0x76;
                primCursor->type = 1;
                primCursor->segment = static_cast<uint8_t>(s);
                primCursor->data.hsphere = &hinfo->hsphereList[i];
                ++primCursor;
            }
            for (int i = 0; i < hinfo->numHBoxes; ++i) {
                primCursor->hpFlags = 0x1d;
                primCursor->withFlags = 0x24;
                primCursor->type = 5;
                primCursor->segment = static_cast<uint8_t>(s);
                primCursor->data.hbox = &hinfo->hboxList[i];
                ++primCursor;
            }
            for (int i = 0; i < hinfo->numHMarkers; ++i) {
                primCursor->hpFlags = 0x81;
                primCursor->withFlags = 0x00;
                primCursor->type = 8;
                primCursor->segment = static_cast<uint8_t>(s);
                primCursor->data.hmarker = &hinfo->hmarkerList[i];
                ++primCursor;
            }
            for (int i = 0; i < hinfo->numHCapsules; ++i) {
                primCursor->hpFlags = 0x2f;
                primCursor->withFlags = 0x76;
                primCursor->type = 10;
                primCursor->segment = static_cast<uint8_t>(s);
                primCursor->data.hcapsule = &hinfo->hcapsuleList[i];
                ++primCursor;
            }
        }
    }
}

// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
unsigned int INSTANCE_Query(Instance* instance, unsigned int query)
{
    if (instance->queryFunc == nullptr) {
        return 0;
    }
    return instance->queryFunc(instance, query);
}

// 0x00455150 (PDB: 0x00456790 / ?INSTANCE_Query@@YAIPAUInstance@@II@Z)
unsigned int INSTANCE_Query(Instance* instance, unsigned int query, unsigned int arg)
{
    INSTANCE_QueryArg = arg;
    if (instance->queryFunc == nullptr) {
        return 0;
    }
    return instance->queryFunc(instance, query);
}

// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
void INSTANCE_Post(Instance* instance, int message, int data)
{
    if (instance->messageFunc != nullptr) {
        INSTANCE_Reactivate(instance);
        instance->messageFunc(instance, message, data);
    }
}

// 0x004551b0 (PDB: 0x004567f0 / ?INSTANCE_Broadcast@@YAXPAUInstance@@HHH@Z)
void INSTANCE_Broadcast(Instance* sender, int filter, int message, int data)
{
    for (Instance* inst = gInstanceList.first; inst != nullptr; inst = inst->next) {
        if (inst == sender) {
            continue;
        }
        const unsigned int q = INSTANCE_Query(inst, 1);
        if ((q & static_cast<unsigned int>(filter)) != 0 && inst->messageFunc != nullptr) {
            INSTANCE_Reactivate(inst);
            inst->messageFunc(inst, message, data);
        }
    }
}

// 0x00455210 (PDB: 0x00456850 / ?INSTANCE_FindWithName@@YAPAUInstance@@HPADPAU1@@Z)
Instance* INSTANCE_FindWithName(int birthUnitID, const char* objName, Instance* startAfter)
{
    Instance* inst = (startAfter != nullptr) ? startAfter->next : gInstanceList.first;
    while (inst != nullptr) {
        if ((birthUnitID == 0 || inst->birthStreamUnitID == birthUnitID) &&
            INSTANCE_STRICMP(inst->object->name, objName) == 0) {
            return inst;
        }
        inst = inst->next;
    }
    return nullptr;
}

// 0x004552c0 (PDB: 0x00456900 / ?INSTANCE_FindIntroWithObjectIDFromLevel@@YAPAUIntro@@PAULevel@@FF@Z)
Intro* INSTANCE_FindIntroWithObjectIDFromLevel(Level* level, short objectID, short introNum)
{
    if (level == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < level->numIntros; ++i) {
        if (level->introList[i].objectID == objectID && level->introList[i].intronum == introNum) {
            return &level->introList[i];
        }
    }
    return nullptr;
}

// 0x00455310 (PDB: 0x00456950 / ?INSTANCE_FindIntro@@YAPAUIntro@@HH@Z)
Intro* INSTANCE_FindIntro(int streamUnitID, int uniqueID)
{
    Level* level = STREAM_GetLevelWithID(streamUnitID);
    if (level == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < level->numIntros; ++i) {
        if (level->introList[i].UniqueID == uniqueID) {
            return &level->introList[i];
        }
    }
    return nullptr;
}

// 0x00455370 (PDB: 0x004569b0 / ?INSTANCE_FindIntroUniqueID@@YAPAUIntro@@HPAH@Z)
Intro* INSTANCE_FindIntroUniqueID(int uniqueID, int* outStreamUnitID)
{
    for (int i = 0; i < 8; ++i) {
        if (StreamUnitList[i].used == 2) {
            Level* level = StreamUnitList[i].level;
            for (int j = 0; j < level->numIntros; ++j) {
                if (level->introList[j].UniqueID == uniqueID) {
                    if (outStreamUnitID != nullptr) {
                        *outStreamUnitID = StreamUnitList[i].StreamUnitID;
                    }
                    return &level->introList[j];
                }
            }
        }
    }
    return nullptr;
}

// 0x004553f0 (PDB: 0x00456a30 / ?INSTANCE_Find@@YAPAUInstance@@H@Z)
Instance* INSTANCE_Find(int instanceID)
{
    for (Instance* inst = gInstanceList.first; inst != nullptr; inst = inst->next) {
        if (inst->introUniqueID == instanceID) {
            return inst;
        }
    }
    return nullptr;
}

// 0x00455430 (PDB: 0x00456a70 / ?INSTANCE_GetFromHandle@@YAPAUBaseInstance@@PAUInstanceHandle@@@Z)
BaseInstance* INSTANCE_GetFromHandle(InstanceHandle* handle)
{
    if (handle->instance != nullptr && handle->instance->instanceID == handle->instanceID) {
        return handle->instance;
    }
    return nullptr;
}

// 0x00455450 (PDB: 0x00456a90 / ?INSTANCE_SetHandle@@YAXPAUInstanceHandle@@PAUBaseInstance@@@Z)
void INSTANCE_SetHandle(InstanceHandle* handle, BaseInstance* instance)
{
    handle->instance = instance;
    handle->instanceID = (instance != nullptr) ? instance->instanceID : 0;
}

// 0x00455470 (PDB: 0x00456ab0 / ?INSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
void INSTANCE_UnlinkFromParent(BaseInstance* baseInstance)
{
    Instance* instance = INSTANCE_GetFromBaseInstance(baseInstance);
    if (instance == nullptr || instance->LinkParent == nullptr) {
        return;
    }

    Instance* linkParent = instance->LinkParent;
    INSTANCE_Post(linkParent, 0x100013, reinterpret_cast<int>(instance));

    cdc::Euler localRot;
    if (linkParent->matrix != nullptr) {
        if (instance->linkMarkerIndex != 0) {
            cdc::Matrix markerMat;
            cdc::Matrix relMat = instance->relativeMatrix;
            if (COLLIDE_GetHMarkerTransformFromID(linkParent, instance->linkMarkerIndex, &markerMat, false) != 0) {
                cdc::Matrix combined = markerMat * relMat;
                instance->rotation = cdc::Euler(combined);
            } else {
                instance->rotation = localRot;
            }
        } else {
            cdc::Matrix combined = linkParent->matrix[instance->ParentLinkNode] * instance->relativeMatrix;
            instance->rotation = cdc::Euler(combined);
        }
    }

    if (linkParent->LinkChild == instance) {
        linkParent->LinkChild = instance->LinkSibling;
    } else {
        Instance* child = linkParent->LinkChild;
        while (child != nullptr && child->LinkSibling != instance) {
            child = child->LinkSibling;
        }
        if (child != nullptr) {
            child->LinkSibling = instance->LinkSibling;
        }
    }

    instance->LinkParent = nullptr;
    instance->LinkSibling = nullptr;
    instance->ParentLinkNode = 0;
    instance->linkMarkerIndex = 0;
    if (linkParent->LinkChild == nullptr) {
        linkParent->iflags2 &= ~0x80;
    }
}

// 0x004555f0 (PDB: 0x00456c30 / ?INSTANCE_UnlinkChildren@@YAXPAUInstance@@@Z)
void INSTANCE_UnlinkChildren(Instance* instance)
{
    Instance* child = instance->LinkChild;
    while (child != nullptr) {
        Instance* nextSibling = child->LinkSibling;
        INSTANCE_Post(instance, 0x100013, reinterpret_cast<int>(child));
        child->LinkParent = nullptr;
        child->LinkSibling = nullptr;
        child->ParentLinkNode = 0;
        child = nextSibling;
    }
    instance->LinkChild = nullptr;
    instance->iflags2 &= ~0x80;
}

// 0x00455670 (PDB: 0x00456cb0 / ?INSTANCE_Linked@@YAHPAUBaseInstance@@0@Z)
int INSTANCE_Linked(BaseInstance* inst0, BaseInstance* inst1)
{
    for (BaseInstance* cur = inst0; cur->LinkParent != nullptr; cur = cur->LinkParent) {
        if (cur->LinkParent == inst1) {
            return 1;
        }
    }
    for (BaseInstance* cur = inst1; cur->LinkParent != nullptr; cur = cur->LinkParent) {
        if (cur->LinkParent == inst0) {
            return 1;
        }
    }
    return 0;
}

// 0x004556c0 (PDB: 0x00456d00 / ?INSTANCE_GetFadeValue@@YAMPAUBaseInstance@@@Z)
float INSTANCE_GetFadeValue(BaseInstance* instance)
{
    return instance->fadeValue;
}

// 0x004556d0 (PDB: 0x00456d10 / ?INSTANCE_ClearSoundStream@@YAXPAUSoundStreamHolder@@@Z)
void INSTANCE_ClearSoundStream(SoundStreamHolder* holder)
{
    holder->instance = nullptr;
    holder->instanceID = 0;
    holder->streamHandle = 0;
    holder->minVolumeDist = 0;
    holder->maxVolume = 0;
    holder->blockingID = 0;
    holder->play = false;
    holder->stop = false;
    holder->name[0] = '\0';
}

// 0x004556f0 (PDB: 0x00456d30 / ?INSTANCE_ClearAllSoundStreamHolders@@YAXXZ)
void INSTANCE_ClearAllSoundStreamHolders(void)
{
    SoundStreamHolder* holders = GetSoundStreamHolders();
    for (int i = 0; i < 2; ++i) {
        if (holders[i].streamHandle != 0) {
            EVENT_StopSoundStream(holders[i].streamHandle);
        }
        INSTANCE_ClearSoundStream(&holders[i]);
    }
}

// 0x00455780 (PDB: 0x00456dc0 / ?INSTANCE_ReadySoundStream@@YAPAUSoundStreamHolder@@PAUInstance@@PBDHHH@Z)
SoundStreamHolder* INSTANCE_ReadySoundStream(Instance* instance, const char* name, int minVolumeDist, int maxVolume, int blockingID)
{
    SoundStreamHolder* holders = GetSoundStreamHolders();
    for (int i = 0; i < 2; ++i) {
        if (holders[i].instance == instance) {
            return nullptr;
        }
    }

    if (FindStreamHolderWithID(blockingID) != nullptr) {
        return nullptr;
    }

    SoundStreamHolder* freeSlot = nullptr;
    for (int i = 0; i < 2; ++i) {
        if (holders[i].instance == nullptr) {
            freeSlot = &holders[i];
            break;
        }
    }

    if (freeSlot == nullptr) {
        return nullptr;
    }

    freeSlot->instance = instance;
    freeSlot->instanceID = instance->instanceID;
    freeSlot->minVolumeDist = static_cast<int16_t>(minVolumeDist);
    freeSlot->maxVolume = static_cast<int16_t>(maxVolume);
    freeSlot->blockingID = blockingID;
    std::memcpy(freeSlot->name, name, sizeof(freeSlot->name));
    return freeSlot;
}

// 0x00455810 (PDB: 0x00456e50 / ?INSTANCE_UpdateSoundStream@@YAXXZ)
void INSTANCE_UpdateSoundStream(void)
{
    if (SOUND_GetSfxVolume() == 0) {
        return;
    }

    bool startedStream = false;
    SoundStreamHolder* holders = GetSoundStreamHolders();
    for (int i = 0; i < 2; ++i) {
        SoundStreamHolder* holder = &holders[i];
        Instance* inst = holder->instance;
        if (inst == nullptr) {
            continue;
        }

        if (holder->streamHandle == 0) {
            if (!startedStream && mainTrackerX.done == 0 && holder->play) {
                holder->streamHandle = EVENT_CreateSoundStream(holder->name, holder->blockingID);
                startedStream = true;
                if (holder->streamHandle == 0) {
                    FONT_DebugPrint("Trying to play non-created sound stream");
                    INSTANCE_ClearSoundStream(holder);
                    continue;
                }
                EVENT_PositionSoundStream(holder->streamHandle, &inst->position, holder->minVolumeDist, holder->maxVolume);
                EVENT_PlaySoundStream(holder->streamHandle);
            }
        } else {
            if (!holder->stop && inst->instanceID == holder->instanceID) {
                if (holder->play) {
                    if (EVENT_AnySoundStreamPlaying() != 0 || EVENT_IsSoundStreamCueing(holder->streamHandle) != 0) {
                        EVENT_PositionSoundStream(holder->streamHandle, &inst->position, holder->minVolumeDist, holder->maxVolume);
                        EVENT_PlaySoundStream(holder->streamHandle);
                        continue;
                    }
                    holder->stop = true;
                }
            }
            if (EVENT_IsSoundStreamPlaying(holder->streamHandle) == 0) {
                INSTANCE_ClearSoundStream(holder);
            } else {
                EVENT_StopSoundStream(holder->streamHandle);
                INSTANCE_ClearSoundStream(holder);
            }
        }
    }
}

// 0x00455ac0 (PDB: 0x00457100 / ?INSTANCE_PlaySoundStreamFromCallback@@YAXPAUInstance@@PAUAnimSoundStreamData@@@Z)
void INSTANCE_PlaySoundStreamFromCallback(Instance* instance, AnimSoundStreamData* data)
{
    if (SOUND_GetSfxVolume() == 0) {
        return;
    }

    if (data->turnOnOff == 0) {
        SoundStreamHolder* holder = FindStreamHolderWithID(data->blockingID);
        if (holder != nullptr) {
            holder->stop = true;
        }
        return;
    }

    if (data->isVarSound != 0) {
        return;
    }

    ObjectStreamSound* stream = ChooseStream(instance, data);
    if (stream == nullptr) {
        return;
    }

    SoundStreamHolder* holder = INSTANCE_ReadySoundStream(instance, stream->name, stream->minVolumeDist, stream->maxVolume, data->blockingID);
    if (holder != nullptr) {
        holder->play = true;
    }
}

// 0x00455b20 (PDB: 0x00457160 / ?INSTANCE_PlaySoundStreamFromEvent@@YAXPAUInstance@@HHH@Z)
void INSTANCE_PlaySoundStreamFromEvent(Instance* instance, int streamIdx, int unused, int blockingID)
{
    (void)unused;
    if (instance == nullptr || instance->object == nullptr || instance->object->soundData == nullptr) {
        return;
    }

    SFXData* sfx = instance->object->soundData;
    if (static_cast<unsigned int>(streamIdx) >= sfx->numStream) {
        return;
    }

    ObjectStreamSound* stream = sfx->streamList[streamIdx];
    SoundStreamHolder* holder = INSTANCE_ReadySoundStream(instance, stream->name, stream->minVolumeDist, stream->maxVolume, blockingID);
    if (holder != nullptr) {
        holder->play = true;
        if (mainTrackerX.done == 0) {
            holder->streamHandle = EVENT_CreateSoundStream(holder->name, holder->blockingID);
            if (holder->streamHandle != 0) {
                EVENT_PositionSoundStream(holder->streamHandle, &instance->position, holder->minVolumeDist, holder->maxVolume);
                EVENT_PlaySoundStream(holder->streamHandle);
            } else {
                EVENT_CreateSoundStream(holder->name, holder->blockingID);
            }
        }
    }
}

// 0x00455ba0 (PDB: 0x004571e0 / ?INSTANCE_DefaultEmptyAnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
int INSTANCE_DefaultEmptyAnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData)
{
    (void)ap;
    (void)segment;
    (void)msg;
    (void)dataA;
    (void)dataB;
    return reinterpret_cast<int>(callbackData);
}

// 0x00455bb0 (PDB: 0x004571f0 / ?INSTANCE_SetModel@@YAXPAUInstance@@H@Z)
void INSTANCE_SetModel(Instance* instance, int modelNum)
{
    Object* obj = instance->object;
    Model* model = obj->modelList[modelNum];
    const int numSegs = ((obj->oflags2 & 0x80) == 0)
        ? (model->numVirtSegments + model->numSegments + 1)
        : model->numSegments;

    if (instance->matrixPool[0] == nullptr) {
        const size_t poolBytes = static_cast<size_t>(numSegs) * 2u * sizeof(cdc::Matrix);
        cdc::Matrix* pool = static_cast<cdc::Matrix*>(cdc::Alloc::Default()->Alloc(poolBytes, cdc::kMemTagDefault));
        instance->matrixPool[0] = pool;
        instance->matrixPool[1] = pool + numSegs;
        instance->currentBaseModel = static_cast<signed char>(modelNum);
        instance->currentRenderModel = static_cast<signed char>(modelNum);
        instance->oldMatrix = nullptr;
        instance->matrix = ((obj->oflags2 & 0x80) == 0) ? (pool + 1) : pool;
        instance->curMatrixPool = 0;

        G2Instance_SetTransformsToIdentity(instance);

        if ((obj->oflags2 & 0x80) == 0) {
            AnimProcessor* ap = instance->animComponent->mAnimProcessor;
            void* cbData = ap->mSection[0].mCallbackData;
            AnimCallbackFn cb = ap->mSection[0].mCallback;
            ap->SetModel(model);
            ap->SetCallback(cb, cbData);
            AnimFragment* keylist = G2Instance_GetKeylist(instance, 0);
            ap->SwitchToKeylist(keylist, 0, obj, obj->animFXList[0]);
        }
    } else {
        Model* prevModel = obj->modelList[instance->currentRenderModel];
        const int prevNumSegs = ((obj->oflags2 & 0x80) == 0)
            ? (prevModel->numVirtSegments + prevModel->numSegments + 1)
            : prevModel->numSegments;

        instance->currentBaseModel = static_cast<signed char>(modelNum);
        instance->currentRenderModel = static_cast<signed char>(modelNum);

        if (prevNumSegs != numSegs) {
            cdc::Alloc::Default()->Free(instance->matrixPool[0]);
            const size_t poolBytes = static_cast<size_t>(numSegs) * 2u * sizeof(cdc::Matrix);
            cdc::Matrix* pool = static_cast<cdc::Matrix*>(cdc::Alloc::Default()->Alloc(poolBytes, cdc::kMemTagDefault));
            instance->matrixPool[0] = pool;
            instance->matrixPool[1] = pool + numSegs;
            instance->oldMatrix = nullptr;
            instance->matrix = ((obj->oflags2 & 0x80) == 0) ? (pool + 1) : pool;
            instance->curMatrixPool = 0;

            G2Instance_SetTransformsToIdentity(instance);

            if ((obj->oflags2 & 0x80) == 0) {
                AnimProcessor* ap = instance->animComponent->mAnimProcessor;
                void* cbData = ap->mSection[0].mCallbackData;
                AnimCallbackFn cb = ap->mSection[0].mCallback;
                ap->SetModel(model);
                ap->SetCallback(cb, cbData);
                AnimFragment* keylist = G2Instance_GetKeylist(instance, 0);
                ap->SwitchToKeylist(keylist, 0, obj, obj->animFXList[0]);
            }
        }
    }

    instance->rootMatrix = 0;
}

// 0x00455db0 (PDB: 0x00457430 / ?INSTANCE_SetCurrentStreamUnitID@@YAXPAUInstance@@H@Z)
void INSTANCE_SetCurrentStreamUnitID(Instance* instance, int streamUnitID)
{
    instance->currentStreamUnitID = static_cast<int16_t>(streamUnitID);

    int poolIdx = static_cast<int>(instance - gInstancePool);
    if (poolIdx >= 0 && poolIdx < 207) {
        gInstanceCurrentStreamUnitIDs[poolIdx] = static_cast<short>(streamUnitID);
    }

    if ((instance->object->oflags & 0x400000) == 0 && instance->body == nullptr) {
        if ((instance->iflags2 & 0x800000) == 0 && instance->pEntity != nullptr) {
            StreamUnit* unit = STREAM_GetStreamUnitWithID(streamUnitID);
            if (unit != nullptr && unit->pCellGroup != nullptr) {
                cdc::ISceneCell* cell = unit->pCellGroup->GetCell(0);
                instance->pEntity->SetCell(cell);
            }
        }
    }
}

// 0x00455e60 (PDB: 0x004574e0 / ?INSTANCE_HideAllDrawGroups@@YAXPAUInstance@@@Z)
void INSTANCE_HideAllDrawGroups(Instance* instance)
{
    instance->noDrawGroups = 0xffffffffu;
}

// 0x00455e70 (PDB: 0x004574f0 / ?INSTANCE_UnhideAllDrawGroups@@YAXPAUInstance@@@Z)
void INSTANCE_UnhideAllDrawGroups(Instance* instance)
{
    instance->noDrawGroups = 0;
}

// 0x00455e80 (PDB: 0x00457500 / ?INSTANCE_HideAllFXDrawGroups@@YAXPAUInstance@@@Z)
void INSTANCE_HideAllFXDrawGroups(Instance* instance)
{
    instance->fxNoDrawGroups = 0xffffffffu;
}

// 0x00455e90 (PDB: 0x00457510 / ?INSTANCE_UnhideAllFXDrawGroups@@YAXPAUInstance@@@Z)
void INSTANCE_UnhideAllFXDrawGroups(Instance* instance)
{
    instance->fxNoDrawGroups = 0;
}

// 0x00455ea0 (PDB: 0x00457520 / ?INSTANCE_HideUnhideDrawGroup@@YAXPAUInstance@@HH@Z)
void INSTANCE_HideUnhideDrawGroup(Instance* instance, int group, int hide)
{
    const unsigned int mask = 1u << group;
    if (hide != 0) {
        instance->noDrawGroups &= ~mask;
    } else {
        instance->noDrawGroups |= mask;
    }
}

// 0x00455ee0 (PDB: 0x00457560 / ?INSTANCE_HideUnhideFXDrawGroup@@YAXPAUInstance@@HH@Z)
void INSTANCE_HideUnhideFXDrawGroup(Instance* instance, int group, int hide)
{
    const unsigned int mask = 1u << group;
    if (hide != 0) {
        instance->fxNoDrawGroups &= ~mask;
    } else {
        instance->fxNoDrawGroups |= mask;
    }
}

// 0x00455f20 (PDB: 0x004575a0 / ?INSTANCE_GetPosFromSegment@@YAIPAUInstance@@HAAVVector3@cdc@@@Z)
unsigned int INSTANCE_GetPosFromSegment(Instance* instance, int seg, cdc::Vector3* outPos)
{
    if (seg >= 0) {
        const cdc::Matrix& mat = instance->matrix[seg];
        *outPos = ToVec3(mat.col3);
        return 1;
    }

    cdc::Matrix markerMat;
    if (COLLIDE_GetHMarkerTransformFromID(instance, -seg, &markerMat, false) == 0) {
        return 0;
    }
    *outPos = ToVec3(markerMat.col3);
    return 1;
}

// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot)
{
    instance->rotation = rot;
    instance->oldRotation = rot;
    if (instance->matrix != nullptr) {
        const cdc::Vector3& scale = instance->object->modelList[instance->currentRenderModel]->modelScale;
        cdc::Matrix* mat = instance->matrix;
        mat->Build_XYZOrder(rot);
        mat->Scale(scale);
        mat->SetTrans(instance->position);
        if (instance->oldMatrix != nullptr) {
            *instance->oldMatrix = *instance->matrix;
        }
    }
}

// 0x004560a0 (PDB: 0x00457720 / ?INSTANCE_GetFromBaseInstance@@YAPAUInstance@@PAUBaseInstance@@@Z)
Instance* INSTANCE_GetFromBaseInstance(BaseInstance* baseInstance)
{
    if (baseInstance >= gInstancePool && baseInstance < gInstancePool + 207) {
        return static_cast<Instance*>(baseInstance);
    }
    return nullptr;
}

// 0x00456110 (PDB: 0x00457790 / ?INSTANCE_DeactivateFarInstances@@YAXPAUGameTracker@@@Z)
void INSTANCE_DeactivateFarInstances(GameTracker* gameTracker)
{
    Instance* inst = gInstanceList.first;
    while (inst != nullptr) {
        Instance* next = inst->next;
        if (static_cast<signed char>(inst->iflags2) >= 0 && (inst->object->oflags & 0x200) == 0) {
            if (INSTANCE_Query(inst, 0x21) == 0 && INSTANCE_Query(inst, 0x2b) == 0 && inst->LinkParent == nullptr) {
                if (inst->matrix != nullptr) {
                    const float removeDist = static_cast<float>((inst->iflags & 0x200) != 0 ? inst->vvRemoveDist : inst->removeDist);
                    if (inst->distance_to_camera_sq > removeDist * removeDist) {
                        INSTANCE_Deactivate(inst);
                    } else {
                        INSTANCE_Reactivate(inst);
                    }
                }
            }
        }
        if ((inst->iflags & 0x100) != 0) {
            if (globalInfo != nullptr && inst->position.z < globalInfo->automaticInstanceRemovalFloor) {
                INSTANCE_ReallyRemoveInstance(inst, 0x10, true);
            }
        }
        inst = next;
    }
    (void)gameTracker;
}

// 0x004562a0 (PDB: 0x00457920 / ?INSTANCE_DoFade@@YAXPAUInstance@@@Z)
void INSTANCE_DoFade(Instance* instance)
{
    if (instance->burnType != 0) {
        return;
    }

    if ((instance->iflags & 0x800) != 0) {
        if (instance == gameTrackerX.playerInstance) {
            return;
        }
        instance->iflags &= ~0x40000000;
        instance->fadeEnd = 1.0f;
        instance->fadeStep = 0.0f;
        instance->fadeValue = 0.0f;
        return;
    }

    const uint8_t fadeType = static_cast<uint8_t>(instance->fadeType);
    const bool isDrawgroupFade = (fadeType & 0x80u) != 0;
    const float delta = gameTrackerX.timeMult * instance->fadeStep;
    float cur = (isDrawgroupFade ? instance->drawgroupFadeValue : instance->fadeValue) + delta;

    bool finished = false;
    if ((delta >= 0.0f && cur >= instance->fadeEnd) ||
        (delta < 0.0f && cur <= instance->fadeEnd) ||
        instance->fadeStep == 0.0f) {
        finished = true;
    }

    if (finished) {
        if (isDrawgroupFade) {
            if (cur >= 1.0f) {
                const int group = static_cast<int>(fadeType) - 0x80;
                instance->fxNoDrawGroups |= (1u << group);
            }
            cur = 0.0f;
            instance->fadeType = 0;
        } else {
            cur = instance->fadeEnd;
        }
        instance->iflags &= ~0x40000000;
    }

    if (isDrawgroupFade) {
        instance->drawgroupFadeValue = cur;
    } else {
        instance->fadeValue = cur;
        for (Instance* child = instance->LinkChild; child != nullptr; child = child->LinkSibling) {
            child->fadeValue = cur;
        }
    }
}

// 0x00456770 (PDB: 0x00457df0 / ?INSTANCE_PlainDeath@@YAXPAUInstance@@@Z)
void INSTANCE_PlainDeath(Instance* instance)
{
    instance->iflags &= ~0x400;
    instance->fadeFrames = 0;
    instance->targetFade = 4096;
    INSTANCE_StartFade(instance);
    if (instance->soundInstances != nullptr) {
        SFXPROG_EndInstanceSounds(instance->soundInstances);
    }
    instance->iflags2 |= 0x400;
}

// 0x004567c0 (PDB: 0x00457e40 / ?INSTANCE_KillInstance@@YAXPAUInstance@@@Z)
void INSTANCE_KillInstance(Instance* instance)
{
    if ((instance->iflags & 0x20) == 0) {
        instance->iflags |= 0x20;
    }
}

// 0x004567e0 (PDB: 0x00457e60 / ?INSTANCE_SetStatsData@@YAHPAUInstance@@0PAVVector3@cdc@@PAUevCollideInstanceStatsData@@PAVMatrix@3@@Z)
int INSTANCE_SetStatsData(Instance* inst0, Instance* inst1, cdc::Vector3* pos, evCollideInstanceStatsData* stats, cdc::Matrix* mat)
{
    const cdc::Vector3 diff = inst0->position - *pos;
    const float dist = VecLength(diff);
    if (dist > inst0->maxCheckDistance) {
        return 0;
    }

    const cdc::Vector3 relInput = *pos - inst0->position;
    stats->relativePosition = cdc::Mul3x3(*mat, relInput);
    stats->absolutePosition = *pos;
    stats->instance = inst1;
    stats->distance = dist;
    stats->xyDistance = std::sqrt(relInput.x * relInput.x + relInput.y * relInput.y);
    stats->zDelta = relInput.z;
    return 1;
}

// 0x00456900 (PDB: 0x00457f80 / ?INSTANCE_RelativePositionInstance@@YAXPAUInstance@@PAVVector3@cdc@@1@Z)
void INSTANCE_RelativePositionInstance(Instance* instance, cdc::Vector3* targetPos, cdc::Vector3* outPos)
{
    cdc::Matrix mat;
    cdc::Matrix invMat;
    mat.Build_XYZOrder(instance->rotation);
    cdc::OrthonormalInverse3x3(&invMat, mat);
    const cdc::Vector3 delta = *targetPos - instance->position;
    *outPos = cdc::Mul3x3(invMat, delta);
}

// 0x00456980 (PDB: 0x00458000 / ?INSTANCE_RelativePositionIntro@@YAXPAUIntro@@PAVVector3@cdc@@1@Z)
void INSTANCE_RelativePositionIntro(Intro* intro, cdc::Vector3* targetPos, cdc::Vector3* outPos)
{
    cdc::Matrix mat;
    cdc::Matrix invMat;
    mat.Build_XYZOrder(intro->rotation);
    cdc::OrthonormalInverse3x3(&invMat, mat);
    const cdc::Vector3 delta = *targetPos - intro->position;
    *outPos = cdc::Mul3x3(invMat, delta);
}

// 0x00456a10 (PDB: 0x00458090 / ?INSTANCE_LinkToParent@@YAXPAUInstance@@0H@Z)
void INSTANCE_LinkToParent(Instance* child, Instance* parent, int node)
{
    child->LinkParent = parent;
    child->ParentLinkNode = static_cast<int16_t>(node);
    child->LinkSibling = parent->LinkChild;
    parent->LinkChild = child;

    if (parent->matrix != nullptr && child->matrix != nullptr && node >= 0) {
        cdc::Matrix* parentMat = &parent->matrix[node];
        cdc::Matrix invParent;
        cdc::OrthonormalInverse3x4(&invParent, *parentMat);
        child->relativeMatrix = invParent * (*child->matrix);
    }

    INSTANCE_Reactivate(parent);
    parent->iflags2 |= 0x80;
    ApplyInstanceFlagsAndPostActivation(parent);
    if (parent->messageFunc != nullptr) {
        parent->messageFunc(parent, 0x100012, reinterpret_cast<int>(child));
    }
}

// 0x00456ad0 (PDB: 0x00458150 / ?INSTANCE_LinkToParentMarker@@YAXPAUInstance@@0H@Z)
void INSTANCE_LinkToParentMarker(Instance* child, Instance* parent, int marker)
{
    INSTANCE_LinkToParent(child, parent, -1);
    child->linkMarkerIndex = static_cast<int16_t>(marker);
    if (parent->messageFunc != nullptr) {
        INSTANCE_Reactivate(parent);
        parent->messageFunc(parent, 0x100012, reinterpret_cast<int>(child));
    }
}

// 0x00456b20 (PDB: 0x004581a0 / ?INSTANCE_DynamicLinkToParentMarker@@YAXPAUInstance@@0H@Z)
void INSTANCE_DynamicLinkToParentMarker(Instance* child, Instance* parent, int markerID)
{
    cdc::Matrix childMat;
    childMat.Build_XYZOrder(child->rotation);
    childMat.Scale(child->scale);
    childMat.SetTrans(child->position);

    cdc::Matrix* parentMat = &parent->matrix[markerID];
    cdc::Matrix invParent;
    cdc::OrthonormalInverse3x4(&invParent, *parentMat);
    cdc::Matrix relMat = invParent * childMat;

    HMarker hmarker;
    hmarker.segment = markerID;
    hmarker.index = 0;
    hmarker.px = relMat.col3.x;
    hmarker.py = relMat.col3.y;
    hmarker.pz = relMat.col3.z;

    const cdc::Euler relEuler(relMat);
    hmarker.rx = relEuler.x;
    hmarker.ry = relEuler.y;
    hmarker.rz = relEuler.z;

    const int dynamicIdx = COLLIDE_InsertDynamicMarker(parent, &hmarker);
    INSTANCE_LinkToParent(child, parent, -1);
    child->linkMarkerIndex = static_cast<int16_t>(dynamicIdx);

    if (parent->messageFunc != nullptr) {
        INSTANCE_Reactivate(parent);
        parent->messageFunc(parent, 0x100012, reinterpret_cast<int>(child));
    }
}

// 0x00456c20 (PDB: 0x004582a0 / ?INSTANCE_ChangeLinkNode@@YAXPAUInstance@@HH@Z)
void INSTANCE_ChangeLinkNode(Instance* instance, int node, int newLinkNode)
{
    Instance* child = instance->LinkChild;
    while (child != nullptr) {
        if (node < 0) {
            if (child->linkMarkerIndex == -node) {
                break;
            }
        } else {
            if (child->ParentLinkNode == node) {
                break;
            }
        }
        child = child->LinkSibling;
    }

    if (child == nullptr) {
        return;
    }

    INSTANCE_UnlinkFromParent(child);
    if (newLinkNode < 0) {
        INSTANCE_LinkToParent(child, instance, -1);
        child->linkMarkerIndex = static_cast<int16_t>(-newLinkNode);
        if (instance->messageFunc != nullptr) {
            INSTANCE_Reactivate(instance);
            instance->messageFunc(instance, 0x100012, reinterpret_cast<int>(child));
        }
    } else {
        INSTANCE_LinkToParent(child, instance, newLinkNode);
    }
}

// 0x00456cc0 (PDB: 0x00458340 / ?INSTANCE_DefaultAnimCallback@@YAHPAVAnimProcessor@@HW4G2AnimCallbackMsg@@HHPAX@Z)
int INSTANCE_DefaultAnimCallback(AnimProcessor* ap, int segment, G2AnimCallbackMsg msg, int dataA, int dataB, void* callbackData)
{
    Instance* instance = static_cast<Instance*>(callbackData);

    if (msg == G2ANIM_MSG_PLAYEFFECT) {
        if (dataB == 0) {
            return dataA;
        }

        const unsigned int filterVal = INSTANCE_Query(instance, 0x2d) & 0xffu;
        const int targetMat = static_cast<int>((static_cast<unsigned int>(dataA) >> 16) & 0xffu);
        int matMode = static_cast<int>(filterVal);
        if (targetMat != 0 && targetMat != matMode) {
            return dataA;
        }

        const unsigned int fxType = static_cast<unsigned int>(dataA) & 0x0fu;
        switch (fxType) {
        case 0: {
            AnimFxSingleSfx* sfx = reinterpret_cast<AnimFxSingleSfx*>(static_cast<uintptr_t>(dataB));
            if (sfx->isStreamFlag == 0) {
                if ((instance->iflags & 0x400000) == 0) {
                    INSTANCE_PlaySoundStreamFromCallback(instance, reinterpret_cast<AnimSoundStreamData*>(sfx));
                }
                return dataA;
            }
            if (matMode == 0) {
                matMode = instance->fxMaterialMode;
            }
            const int vol = SOUND_RandomVolume(sfx->volMin, sfx->volMax);
            const float pitch = SOUND_RandomPitch(sfx->pitchMin, sfx->pitchMax);
            const float delay = SOUND_RandomDelay(sfx->delayMin, sfx->delayMax);
            const unsigned int handle = DYNSFX_PlayDelayed3DSound(
                &instance->position, static_cast<unsigned int>(sfx->sfxID), pitch, vol, sfx->flags, delay);
            DYNSFX_SetSfxTimeOut(handle, static_cast<float>(sfx->timeout));
            return dataA;
        }
        case 1: {
            if ((static_cast<unsigned int>(dataA) & 0xff000000u) == 0xfa000000u && FX_GeneralEffectsToDelete == 0) {
                return dataA;
            }
            Object* host = (segment == 7)
                ? instance->object
                : static_cast<Object*>(instance->animComponent->mAnimProcessor[segment].mSection[0].mFxListHost);
            if (host == nullptr) {
                host = instance->object;
            }
            const uint8_t sub = static_cast<uint8_t>((static_cast<unsigned int>(dataA) >> 16) & 0xffu);
            FX_StartFXInstanceEffect(
                instance,
                reinterpret_cast<AnimFxHeader*>(static_cast<uintptr_t>(dataB)),
                host->modelList ? reinterpret_cast<Model*>(host) : nullptr,
                0,
                0,
                sub);
            return dataA;
        }
        case 2: {
            AnimFxScriptSfx* script = reinterpret_cast<AnimFxScriptSfx*>(static_cast<uintptr_t>(dataB));
            switch (script->command) {
            case 19:
                SRMUSIC_SetMusicVariable(script->paramA, script->paramB);
                break;
            case 20:
                if (static_cast<uint8_t>(script->paramA) != 0xffu) {
                    if (script->paramB != 0) {
                        SFXPROG_StartEventInstanceSound(instance->soundInstances, static_cast<unsigned int>(script->paramA));
                    } else {
                        SFXPROG_StopEventInstanceSound(instance->soundInstances, static_cast<unsigned int>(script->paramA));
                    }
                }
                break;
            case 22:
                if (static_cast<uint8_t>(script->paramA) != 0xffu) {
                    if (script->paramB != 0) {
                        SFXPROG_StartEventInstancePadshock(instance->soundInstances, static_cast<unsigned int>(script->paramA));
                    } else {
                        SFXPROG_StopEventInstancePadshock(instance->soundInstances, static_cast<unsigned int>(script->paramA));
                    }
                }
                break;
            case 47:
                if (static_cast<uint8_t>(script->paramA) != 0xffu) {
                    if (script->paramB != 0) {
                        SFXPROG_StartInstancePeriodicSound(instance->soundInstances, static_cast<unsigned int>(script->paramA));
                    } else {
                        SFXPROG_StopInstancePeriodicSound(instance->soundInstances, static_cast<unsigned int>(script->paramA));
                    }
                }
                break;
            case 55:
                EVENT_SoundGroupSetVolume(script->paramD, script->paramC, script->paramA);
                break;
            case 56:
                EVENT_SoundGroupSetPitch(script->paramD, script->paramC, script->paramA);
                break;
            default:
                break;
            }
            return dataA;
        }
        case 3: {
            AnimFxRandSfx* rsfx = reinterpret_cast<AnimFxRandSfx*>(static_cast<uintptr_t>(dataB));
            if (rsfx == nullptr) {
                return dataA;
            }
            if (matMode == 0) {
                matMode = instance->fxMaterialMode;
            }
            const int totalWeight = rsfx->weight0 + rsfx->weight1 + rsfx->weight2;
            if (totalWeight == 0) {
                return dataA;
            }
            const int roll = MATH3D_rand() % totalWeight;
            int vol = 0;
            float pitch = 1.0f;
            int chosenId = 0;
            if (roll < rsfx->weight0) {
                vol = SOUND_RandomVolume(rsfx->volMin0, rsfx->volMax0);
                pitch = SOUND_RandomPitch(rsfx->pitchMin0, rsfx->pitchMax0);
                chosenId = rsfx->sfxID0;
            } else if (roll < rsfx->weight0 + rsfx->weight1) {
                vol = SOUND_RandomVolume(rsfx->volMin1, rsfx->volMax1);
                pitch = SOUND_RandomPitch(rsfx->pitchMin1, rsfx->pitchMax1);
                chosenId = rsfx->sfxID1;
            } else {
                vol = SOUND_RandomVolume(rsfx->volMin2, rsfx->volMax2);
                pitch = SOUND_RandomPitch(rsfx->pitchMin2, rsfx->pitchMax2);
                chosenId = rsfx->sfxID2;
            }
            const unsigned int handle = DYNSFX_PlayDelayed3DSound(
                &instance->position, static_cast<unsigned int>(chosenId), pitch, vol, rsfx->flags, 0.0f);
            DYNSFX_SetSfxTimeOut(handle, static_cast<float>(rsfx->timeout));
            return dataA;
        }
        default:
            return dataA;
        }
    } else if (msg == G2ANIM_MSG_SWITCH_KEYLIST) {
        if ((instance->object->oflags2 & 0x2000000) == 0 && (instance->iflags & 0x400000) == 0) {
            for (int i = 0; i < 2; ++i) {
                SoundStreamHolder* holder = &GetSoundStreamHolders()[i];
                if (holder->instance == instance && holder->instanceID == instance->instanceID) {
                    holder->stop = true;
                }
            }
        }
        return dataA;
    }

    (void)ap;
    return dataA;
}

// 0x00457130 (PDB: 0x004587b0 / ?INSTANCE_SetPositionPlayerFindGround@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
void INSTANCE_SetPositionPlayerFindGround(Instance* instance, const cdc::Vector3& pos)
{
    cdc::Vector3 start = pos;
    cdc::Vector3 end = pos;
    start.z += 96.0f;
    end.z -= 96.0f;

    struct LineProbeRes {
        cdc::Vector3 hitPos;
        cdc::Vector3 normal;
        int hitType;
        uint32_t pad24[3];
    } probe{};

    cdc::Vector3 finalPos = pos;
    if (MULTIBODY_LineProbe(0x201u, start, end, &probe, nullptr)) {
        if (probe.hitType == 3) {
            finalPos = probe.hitPos;
        }
    } else {
        finalPos = pos;
    }

    STREAM_SetInstancePosition(instance, finalPos);
}

// 0x00457220 (PDB: 0x004588a0 / ?INSTANCE_ReallyRemoveInstance@@YAXPAUInstance@@H_N@Z)
void INSTANCE_ReallyRemoveInstance(Instance* instance, int resetFlags, bool keepSave)
{
    SceneLayer::RemoveInstance(instance);

    if ((instance->iflags3 & 0x10) != 0) {
        ENEMY_RemoveNavigationBlocker(instance);
    }

    if ((instance->object->oflags & 0x1000) != 0 || instance == gameTrackerX.playerInstance) {
        ENEMY_RemoveFromInstanceTracker(instance);
    }

    if (!keepSave && instance->object->oflags >= 0 && (instance->iflags2 & 0x20000) == 0) {
        SAVE_DeleteInstance(instance);
    }

    if (instance->object->modelList[instance->currentBaseModel]->markUpList != nullptr) {
        gMarkUpDetector->RemoveInstanceMarkup(instance);
    }

    if (instance->messageFunc != nullptr) {
        INSTANCE_Reactivate(instance);
        instance->messageFunc(instance, 0x10002d, 0);
    }

    if (instance->LinkParent != nullptr) {
        INSTANCE_UnlinkFromParent(instance);
    }
    if (instance->LinkChild != nullptr) {
        INSTANCE_UnlinkChildren(instance);
    }

    if ((instance->iflags & 0x20) == 0) {
        FX_StopAllGlowEffects(instance, -1, 0);
        FX_EndFXInstanceEffects(instance, 0);
    }

    LIGHT_KillAllDynamicLights(instance);

    const int poolIdx = static_cast<int>(instance - gInstancePool);
    if (poolIdx >= 0 && poolIdx < 207) {
        gInstanceIntroUniqueIDs[poolIdx] = 0;
        gInstanceCurrentStreamUnitIDs[poolIdx] = 0;
    }

    if ((instance->iflags & 0x800000) != 0) {
        SAVE_DoInstanceDeadDead(instance);
    }

    if ((instance->iflags & 0x02) == 0 && instance->intro != nullptr) {
        instance->intro->introFlags &= ~static_cast<unsigned int>(resetFlags);
    }

    if ((instance->iflags & 0x10000) != 0) {
        instance->iflags |= 0x20000;
        OBTABLE_InstanceInit(instance);
    }

    if (instance->prev != nullptr) {
        instance->prev->next = instance->next;
    } else {
        gInstanceList.first = instance->next;
    }
    if (instance->next != nullptr) {
        instance->next->prev = instance->prev;
    }

    instance->instanceID = 0;
    --gInstanceList.numInstances;

    instance->next = gInstanceList.first_free;
    instance->prev = nullptr;
    if (gInstanceList.first_free != nullptr) {
        gInstanceList.first_free->prev = instance;
    }
    gInstanceList.first_free = instance;

    LIST_DeleteFunc(&instance->node);

    uint8_t* clothCursor = reinterpret_cast<uint8_t*>(instance->clothList);
    for (int i = 0; i < instance->clothCount; ++i) {
        CLOTH_CleanUpCloth(reinterpret_cast<Cloth*>(clothCursor));
        clothCursor += 0xf0;
    }
    if (instance->clothList != nullptr) {
        cdc::Alloc::Default()->Free(instance->clothList);
    }

    if (instance->animComponent != nullptr) {
        instance->animComponent->~AnimComponent();
        cdc::Alloc::Default()->Free(instance->animComponent);
        instance->animComponent = nullptr;
    }

    if (instance->multibodyRagdoll != nullptr) {
        RagdollClient* ragdoll = instance->multibodyRagdoll;
        RagdollDestroyHelper::Destroy(ragdoll->m_ragdoll);
        ragdoll->m_ragdoll = nullptr;
        if (ragdoll->m_bones != nullptr) {
            cdc::Alloc::Default()->Free(ragdoll->m_bones);
            ragdoll->m_bones = nullptr;
        }
        cdc::Alloc::Default()->Free(ragdoll);
        instance->multibodyRagdoll = nullptr;
    }

    SFXPROG_EndInstanceSounds(instance->soundInstances);
    SFXPROG_FreeInstanceData(instance->soundInstances);

    if (instance->hModelList != nullptr) {
        const int numModels = static_cast<int>(instance->object->numModels);
        for (int i = 0; i < numModels; ++i) {
            if (instance->hModelList[i].dynamicHMarkerList != nullptr) {
                cdc::Alloc::Default()->Free(instance->hModelList[i].dynamicHMarkerList);
            }
        }
        cdc::Alloc::Default()->Free(instance->hModelList);
    }

    if (instance->perVertexColor != nullptr) {
        cdc::Alloc::Default()->Free(instance->perVertexColor);
        instance->perVertexColor = nullptr;
    }

    for (int i = 0; i < 16; ++i) {
        if (gLightInstances[i].lightInstance == instance) {
            gLightInstances[i].lightInstance = nullptr;
            break;
        }
    }

    if (instance->matrixPool[0] != nullptr) {
        cdc::Alloc::Default()->Free(instance->matrixPool[0]);
        instance->matrixPool[0] = nullptr;
        instance->matrixPool[1] = nullptr;
        instance->matrix = nullptr;
        instance->oldMatrix = nullptr;
    }

    if (instance->body != nullptr || instance->animatedGeoms != nullptr) {
        MULTIBODY_RemoveInstanceFromRigidBodySystem(instance);
    }

    if ((instance->iflags3 & 0x20) != 0) {
        EVENT_RemoveInstanceFromBSP(instance, 0);
        instance->iflags3 &= ~0x20;
    }
}

// 0x00457620 (PDB: 0x00458ca0 / ?INSTANCE_CleanUpInstanceList@@YAXH@Z)
void INSTANCE_CleanUpInstanceList(int resetFlags)
{
    Instance* inst = gInstanceList.first;
    while (inst != nullptr) {
        Instance* next = inst->next;
        if ((inst->iflags & 0x20) == 0 &&
            (inst->iflags & 0x20000000) != 0 &&
            (inst->iflags & 0x80000000) != 0 &&
            inst != gameTrackerX.playerInstance) {
            INSTANCE_ReallyRemoveInstance(inst, resetFlags, false);
        } else if ((inst->iflags2 & 0x400) == 0 &&
                   (inst->iflags2 & 0x01) == 0 &&
                   (inst->iflags2 & 0x2000000) == 0) {
            inst->iflags &= ~0x20000000;
        }
        inst = next;
    }

    inst = gInstanceList.first;
    while (inst != nullptr) {
        Instance* next = inst->next;
        if ((inst->iflags & 0x20) != 0) {
            INSTANCE_ReallyRemoveInstance(inst, resetFlags, false);
        }
        inst = next;
    }
}

// 0x004576c0 (PDB: 0x00458d40 / ?INSTANCE_ProcessFunctions@@YAXXZ)
void INSTANCE_ProcessFunctions(void)
{
    if ((gameTrackerX.flags & 0x10) == 0) {
        bool clearedTimePause = false;
        if (gameTrackerX.gameMode != 6 && (gameTrackerX.streamFlags & 0x101000) == 0) {
            gameTrackerX.streamFlags &= ~0x04;
            clearedTimePause = true;
        }

        for (Instance* inst = gInstanceList.first; inst != nullptr; inst = inst->next) {
            inst->iflags = (inst->iflags & 0x7fffffe3) ;
            inst->iflags2 &= ~0x02000000;

            gameTrackerX.timeMult = gameTrackerX.globalTimeMult;
            gameTrackerX.oldtimeMult = gameTrackerX.globalTimeMult * 4096.0f;

            Object* obj = inst->object;
            if (obj->soundData != nullptr) {
                bool silent = false;
                if ((INSTANCE_Query(inst, 0x02) & 0x20u) != 0) {
                    if ((INSTANCE_Query(inst, 0x03) & 0x10000u) != 0) {
                        silent = true;
                    }
                }
                SFXPROG_ProcessInstanceSounds(inst->soundInstances, &inst->position, silent, inst);
            }

            if (clearedTimePause ||
                ((gameTrackerX.gameMode != 6 || (obj->oflags & 0x400) != 0) &&
                 (gameTrackerX.streamFlags & 0x1000) == 0)) {
                inst->oldPos = inst->position;
                inst->oldRotation = inst->rotation;

                if ((inst->iflags2 & 0x24000000) == 0 || (inst->iflags2 & 0x08000000) != 0) {
                    if ((inst->iflags & 0x02000000) != 0) {
                        MultiSpline* spline = SCRIPT_GetMultiSpline(inst);
                        if (spline != nullptr) {
                            INSTANCE_SplineUpdate(inst, spline);
                        }
                    }

                    if (inst->flammableData != nullptr) {
                        FLAMMABLE_Process(inst, &gameTrackerX);
                    }

                    if (inst->processFunc != nullptr) {
                        if ((inst->iflags2 & 0x01) == 0) {
                            gameTrackerX.timeMult = gameTrackerX.globalTimeMult;
                            gameTrackerX.oldtimeMult = gameTrackerX.globalTimeMult * 4096.0f;
                            inst->processFunc(inst, &gameTrackerX);
                        }
                    }

                    if ((inst->iflags & 0x40000000) != 0) {
                        INSTANCE_DoFade(inst);
                    }

                    const int streamID = inst->currentStreamUnitID;
                    if (inst->intro != nullptr) {
                        Level* level = STREAM_GetLevelWithID(streamID);
                        if (level != nullptr && (inst->iflags2 & 0x01) == 0 && (inst->iflags & 0x400) == 0) {
                            INSTANCE_SetCurrentStreamUnitID(inst, streamID);
                        }
                    }

                    if (inst->fadeValue >= 1.0f && (inst->iflags2 & 0x400) != 0) {
                        INSTANCE_PlainDeath(inst);
                    }

                    if (inst->body != nullptr && (inst->iflags2 & 0x800000) != 0) {
                        INSTANCE_KillInstance(inst);
                    }

                    if (inst->messageFunc != nullptr && (gameTrackerX.streamFlags & 0x04) == 0) {
                        if ((INSTANCE_Query(inst, 0x2b) != 0)) {
                            gameTrackerX.streamFlags |= 0x04;
                        }
                    }
                }
            }

            const cdc::Vector3 camDelta = inst->position - theCamera.core.position;
            inst->distance_to_camera_sq = VecLengthSq(camDelta);

            if (inst->animComponent != nullptr) {
                for (int i = 0; i < inst->animComponent->mAnimProcessorCount; ++i) {
                    inst->animComponent->mAnimProcessor[i].Process();
                }
            }
        }
    }

    if ((gameTrackerX.streamFlags & 0x1000) != 0) {
        CAMERA_Control(&theCamera, static_cast<Instance*>(gameTrackerX.playerInstance));
        return;
    }

    gameTrackerX.timeMult = gameTrackerX.globalTimeMult;
    gameTrackerX.oldtimeMult = gameTrackerX.globalTimeMult * 4096.0f;
}

// 0x00457a20 (PDB: 0x004590a0 / ?INSTANCE_DefaultInit@@YAXPAUInstance@@PAUObject@@HH@Z)
void INSTANCE_DefaultInit(Instance* instance, Object* obj, int modelNum, int introNum)
{
    std::memset(instance, 0, sizeof(Instance));

    instance->object = obj;
    instance->data = obj->data;
    instance->introNum = static_cast<int16_t>(introNum);
    instance->iflags2 = 0x20000;
    instance->iflags3 = 0;

    if (obj->soundData != nullptr) {
        instance->soundInstances = SFXPROG_AllocInstanceData(obj->soundData);
    }

    instance->scale = cdc::Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f);
    INSTANCE_SetModel(instance, modelNum);

    if ((obj->oflags2 & 0x80) == 0) {
        int processorCount = 1;
        if (obj->baseData != nullptr) {
            // Virtual segments / anim section check
            processorCount = 1;
        }
        if ((obj->oflags & 0x40) != 0) {
            processorCount = 1;
        }
        if (obj->animList != nullptr) {
            AnimComponent* ac = static_cast<AnimComponent*>(cdc::Alloc::Default()->Alloc(sizeof(AnimComponent), cdc::kMemTagDefault));
            if (ac != nullptr) {
                new (ac) AnimComponent(instance, processorCount);
            }
            instance->animComponent = ac;
        }
        if (instance->animComponent != nullptr) {
            AnimProcessor* ap = instance->animComponent->mAnimProcessor;
            ap->SetModel(obj->modelList[modelNum]);
            ap->SetCallback(INSTANCE_DefaultAnimCallback, instance);
            AnimFragment* keylist = G2Instance_GetKeylist(instance, 0);
            ap->SwitchToKeylist(keylist, 0, obj, obj->animFXList[0]);
        }
    }

    if ((obj->oflags2 & 0x40) != 0) {
        instance->iflags |= 0x04;
    }
    if ((obj->oflags2 & 0x80) != 0) {
        instance->iflags |= 0x4000;
    }

    instance->vvRemoveDist = obj->vvRemoveDist;
    instance->removeDist = obj->removeDist;
    if (instance->vvRemoveDist == 0) {
        instance->vvRemoveDist = 4096;
    }
    if (instance->removeDist == 0) {
        instance->removeDist = 4096;
    }

    instance->maxCheckDistance = 12000.0f;
    instance->checkMask = 0x01;
    instance->fadeValue = 0.0f;
    instance->fadeEnd = 1.0f;
    instance->fadeStep = 0.0f;
    instance->instanceRed = 0;
    instance->instanceGreen = 0;
    instance->instanceBlue = 0;
    instance->fxMaterialMode = 0;
    instance->drawgroupFadeValue = 0.0f;

    INSTANCE_SetupHModelList(instance, obj);

    if (obj->rdSetupList != nullptr) {
        int clothCount = 0;
        while (obj->rdSetupList[clothCount] != nullptr) {
            ++clothCount;
        }
        instance->clothCount = clothCount;
        if (clothCount > 0) {
            Cloth* cloths = static_cast<Cloth*>(cdc::Alloc::Default()->Alloc(static_cast<size_t>(clothCount) * 0xf0u, cdc::kMemTagDefault));
            if (cloths != nullptr) {
                instance->clothList = cloths;
                uint8_t* cursor = reinterpret_cast<uint8_t*>(cloths);
                for (int i = 0; obj->rdSetupList[i] != nullptr; ++i) {
                    CLOTH_SetupCloth(instance, obj->rdSetupList[i], 1, reinterpret_cast<Cloth*>(cursor));
                    cursor += 0xf0;
                }
                if ((obj->oflags & 0x20000000) != 0) {
                    CLOTH_TurnOnCloth(cloths);
                    instance->iflags3 |= 0x01;
                }
            }
        }
    }

    if ((obj->oflags2 & 0x40000000) != 0) {
        instance->iflags3 |= 0x10;
    }

    if ((obj->oflags & 0x1000) != 0 || obj->uniqueID == GetCurrentPlayerObjectID()) {
        ENEMY_AddToInstanceTracker(instance);
    }
}

// 0x00457e20 (PDB: 0x004594a0 / ?INSTANCE_SpatialRelationships@@YAXXZ)
void INSTANCE_SpatialRelationships(void)
{
    struct SpatialPair {
        unsigned int queryType;
        Instance* instance;
    };

    SpatialPair* const checkList = static_cast<SpatialPair*>(getScratchAddr(0x680));
    SpatialPair* const checkeeList = static_cast<SpatialPair*>(getScratchAddr(0x680));

    checkeeList[0].queryType = 1;
    checkeeList[0].instance = static_cast<Instance*>(gameTrackerX.playerInstance);

    int numCheck = 0;
    int numCheckee = 1;

    for (Instance* inst = gInstanceList.first; inst != nullptr; inst = inst->next) {
        if ((inst->iflags2 & 0x10000000) != 0) {
            continue;
        }
        if ((inst->iflags2 & 0x400) != 0 && (inst->iflags2 & 0x01) == 0) {
            const unsigned int q = INSTANCE_Query(inst, 0x0c);
            if (q != 0) {
                checkList[numCheck].queryType = q;
                checkList[numCheck].instance = inst;
                ++numCheck;
            }
        }
        if ((inst->iflags & 0x20) == 0 && (inst->iflags2 & 0x01) == 0 &&
            inst != gameTrackerX.playerInstance &&
            inst->maxCheckeeDistance >= 0.0f &&
            INSTANCE_Query(inst, 0x55) == 0) {
            const unsigned int q = INSTANCE_Query(inst, 0x01);
            if (q != 0) {
                checkeeList[numCheckee].queryType = q;
                checkeeList[numCheckee].instance = inst;
                ++numCheckee;
            }
        }
    }

    for (int i = 0; i < numCheck; ++i) {
        Instance* checker = checkList[i].instance;
        const cdc::Matrix* checkerMat = reinterpret_cast<const cdc::Matrix*>(static_cast<uintptr_t>(checkList[i].queryType));

        if (checker->messageFunc != nullptr) {
            if ((checker->iflags2 & 0x01) != 0) {
                checker->iflags2 &= ~0x01;
                INSTANCE_Post(checker, 0x40026, 1);
                ApplyInstanceFlagsAndPostActivation(checker);
            }
            checker->messageFunc(checker, 0x200000, 0);
        }

        cdc::Matrix invMat;
        cdc::OrthonormalInverse3x3(&invMat, *checkerMat);

        const int targetCount = (checker->checkMask == 1) ? 1 : numCheckee;
        for (int j = 0; j < targetCount; ++j) {
            Instance* checkee = checkeeList[j].instance;
            if (checkee == checker) {
                continue;
            }
            if ((checkeeList[j].queryType & checker->checkMask) == 0) {
                continue;
            }

            const cdc::Matrix* targetMat = reinterpret_cast<const cdc::Matrix*>(static_cast<uintptr_t>(INSTANCE_Query(checkee, 0x0c)));
            if (targetMat == nullptr) {
                targetMat = checkee->matrix;
            }
            if (targetMat == nullptr) {
                continue;
            }

            cdc::Vector3 targetPos = ToVec3(targetMat->col3);
            evCollideInstanceStatsData stats{};
            if (INSTANCE_SetStatsData(checker, checkee, &targetPos, &stats, &invMat) != 0) {
                if (checker->messageFunc != nullptr) {
                    INSTANCE_Reactivate(checker);
                    checker->messageFunc(checker, 0x200001, reinterpret_cast<int>(&stats));
                }
            }
        }

        if (checker->messageFunc != nullptr) {
            if ((checker->iflags2 & 0x01) != 0) {
                checker->iflags2 &= ~0x01;
                INSTANCE_Post(checker, 0x40026, 1);
                ApplyInstanceFlagsAndPostActivation(checker);
            }
            checker->messageFunc(checker, 0x20000d, 0);
        }
    }

    freeScratchAddr(0x680);
    freeScratchAddr(0x680);
}

// 0x00458150 (PDB: 0x004597d0 / ?INSTANCE_RelativePosition@@YAXPAUInstance@@0PAVVector3@cdc@@@Z)
void INSTANCE_RelativePosition(Instance* instance, Instance* target, cdc::Vector3* outPos)
{
    INSTANCE_RelativePositionInstance(instance, &target->position, outPos);
}

// 0x00458160 (PDB: 0x004597e0 / ?INSTANCE_ReallyRemoveAllChildren@@YAXPAUInstance@@@Z)
void INSTANCE_ReallyRemoveAllChildren(Instance* parent)
{
    Instance* child = parent->LinkChild;
    while (child != nullptr) {
        Instance* nextSibling = child->LinkSibling;
        INSTANCE_ReallyRemoveAllChildren(child);
        INSTANCE_ReallyRemoveInstance(child, 0x10, false);
        child = nextSibling;
    }
}

// 0x004581a0 (PDB: 0x00459820 / ?INSTANCE_GetTargetPosition@@YA_NAAVVector3@cdc@@PAUBaseInstance@@I@Z)
bool INSTANCE_GetTargetPosition(cdc::Vector3& outPos, BaseInstance* baseInstance, unsigned int targetID)
{
    Object* obj = baseInstance->object;
    const int numModels = static_cast<int>(obj->numModels);
    for (int m = 0; m < numModels; ++m) {
        Model* model = obj->modelList[m];
        const int numTargets = model->numTargets;
        const ModelTargetEntry* targets = static_cast<const ModelTargetEntry*>(model->targetList);
        for (int t = 0; t < numTargets; ++t) {
            if (targets[t].id == targetID) {
                const cdc::Vector3 local = cdc::Vector3::Make(targets[t].x, targets[t].y, targets[t].z, 1.0f);
                outPos = baseInstance->matrix[targets[t].segment] * local;
                return true;
            }
        }
    }
    return false;
}

// 0x004582a0 (PDB: 0x00459920 / ?INSTANCE_IntroduceInstance@@YAPAUInstance@@PAUIntro@@F_N@Z)
Instance* INSTANCE_IntroduceInstance(Intro* intro, short streamUnitID, bool flag)
{
    if (!flag && INSTANCE_Introduced(intro) != 0) {
        return nullptr;
    }

    Object* obj = OBTABLE_FindObject(intro->objectID);
    if (obj == nullptr) {
        return nullptr;
    }

    Instance* instance = INSTANCE_NewInstance();
    if (instance == nullptr) {
        return nullptr;
    }

    intro->introFlags |= 0x08;
    const int poolIdx = static_cast<int>(instance - gInstancePool);
    gInstanceIntroUniqueIDs[poolIdx] = static_cast<short>(intro->UniqueID);
    gInstanceCurrentStreamUnitIDs[poolIdx] = streamUnitID;

    int modelNum = 0;
    if (intro->data != nullptr && intro->data->type == 1) {
        modelNum = static_cast<int>(intro->data->AsGeneric()->UseModel);
    }

    INSTANCE_DefaultInit(instance, obj, modelNum, intro->intronum);

    instance->birthStreamUnitID = static_cast<int>(streamUnitID);
    INSTANCE_SetCurrentStreamUnitID(instance, static_cast<int>(streamUnitID));
    instance->introUniqueID = intro->UniqueID;
    instance->introData = intro->data;
    instance->intro = intro;
    instance->position = intro->position;
    instance->oldPos = intro->position;
    instance->initialPos = intro->position;
    instance->rotation = intro->rotation;
    instance->oldRotation = intro->rotation;
    instance->scale = intro->scale;

    if ((intro->introFlags & 0x100000) == 0) {
        instance->scale = cdc::Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f);
    }

    if ((obj->oflags & 0x100) == 0) {
        instance->iflags &= ~0x02;
        if ((intro->introFlags & 0x2000) != 0) {
            instance->iflags |= 0x400;
        }
    } else {
        instance->iflags |= 0x02;
    }

    if ((intro->introFlags & 0x4000) != 0) {
        instance->iflags2 |= 0x04;
    }
    if ((intro->introFlags & 0x10000) != 0) {
        instance->iflags2 |= 0x08;
    }
    if ((intro->introFlags & 0x20000) != 0) {
        instance->iflags2 |= 0x100;
    }
    if ((intro->introFlags & 0x40000) != 0) {
        instance->iflags2 |= 0x200;
    }
    if ((intro->introFlags & 0x80000) != 0) {
        instance->iflags2 |= 0x20000000;
    }

    INSTANCE_IntroduceSplineInfo(instance);
    INSTANCE_IntroduceCommon1(instance);

    if (intro->data != nullptr && intro->data->type == 1) {
        GenericIntroData* generic = intro->data->AsGeneric();
        if (generic->InViewRemoveDist != 0.0f) {
            instance->removeDist = static_cast<int>(generic->InViewRemoveDist);
        }
        if (generic->OutOfViewRemoveDist != 0.0f) {
            instance->vvRemoveDist = static_cast<int>(generic->OutOfViewRemoveDist);
        }
        if ((generic->Flags & 0x01) != 0) {
            instance->iflags |= 0x80000;
        }
        if ((generic->Flags & 0x02) != 0) {
            instance->iflags2 |= 0x02;
        }
        if ((generic->Flags & 0x04) != 0) {
            instance->iflags3 |= 0x20000;
        }
        if ((generic->Flags & 0x08) != 0) {
            instance->iflags3 |= 0x08;
        }
        if ((generic->Flags & 0x10) != 0) {
            instance->iflags3 |= 0x02;
        }
        if ((generic->Flags & 0x20) != 0) {
            instance->iflags3 |= 0x04;
        }
        if ((generic->Flags & 0x40) != 0) {
            instance->iflags3 |= 0x80;
        }
        if ((generic->Flags & 0x80) != 0) {
            instance->iflags2 |= 0x2000000;
        }
    }

    if ((intro->introFlags & 0x8000) != 0) {
        INSTANCE_Deactivate(instance);
    }

    INSTANCE_ProcessIntro(instance);
    INSTANCE_IntroduceCommon2(instance);

    if (instance->LinkParent == nullptr && (instance->iflags2 & 0x20000) == 0 && (obj->oflags & 0x80000000) == 0) {
        SAVE_DeleteInstance(instance);
    }
    return instance;
}

// 0x00458600 (PDB: 0x00459c80 / ?INSTANCE_BirthObjectNoParent@@YAPAUInstance@@IPAVVector3@cdc@@PAVEuler@3@PAUIntroData@@PAUObject@@HH@Z)
Instance* INSTANCE_BirthObjectNoParent(unsigned int streamUnitID, cdc::Vector3* pos, cdc::Euler* rot, IntroData* introData, Object* obj, int modelNum, int flag)
{
    if (obj == nullptr) {
        return nullptr;
    }

    Instance* instance = INSTANCE_NewInstance();
    if (instance == nullptr) {
        return nullptr;
    }

    const int birthID = GlobalSave->CurrentBirthID;
    GlobalSave->CurrentBirthID = static_cast<int16_t>(birthID + 1);
    INSTANCE_DefaultInit(instance, obj, modelNum, birthID);

    instance->position = *pos;
    instance->rotation = *rot;
    instance->birthStreamUnitID = static_cast<int>(streamUnitID);
    INSTANCE_SetCurrentStreamUnitID(instance, static_cast<int>(streamUnitID));
    instance->introUniqueID = 0;
    instance->introData = introData;
    instance->parent = nullptr;
    instance->intro = nullptr;

    INSTANCE_BirthCommon(instance, flag != 0);
    return instance;
}

// 0x00458750 (PDB: 0x00459dd0 / ?INSTANCE_BirthObject@@YAPAUInstance@@PAU1@PAUObject@@HH@Z)
Instance* INSTANCE_BirthObject(Instance* parent, Object* obj, int modelNum, int flag)
{
    if (obj == nullptr) {
        return nullptr;
    }

    Instance* instance = INSTANCE_NewInstance();
    if (instance == nullptr) {
        return nullptr;
    }

    const int birthID = GlobalSave->CurrentBirthID;
    GlobalSave->CurrentBirthID = static_cast<int16_t>(birthID + 1);
    INSTANCE_DefaultInit(instance, obj, modelNum, birthID);

    instance->position = parent->position;
    instance->rotation = parent->rotation;
    instance->birthStreamUnitID = parent->birthStreamUnitID;
    INSTANCE_SetCurrentStreamUnitID(instance, parent->currentStreamUnitID);
    instance->introUniqueID = parent->introUniqueID;
    instance->introData = parent->introData;
    instance->parent = parent;
    instance->intro = parent->intro;

    INSTANCE_BirthCommon(instance, flag != 0);
    return instance;
}

// 0x00458840 (PDB: 0x00459ec0 / ?INSTANCE_IntroduceSavedInstance@@YAPAUInstance@@PAUSavedIntro@@PAUStreamUnit@@PAH@Z)
Instance* INSTANCE_IntroduceSavedInstance(SavedIntro* savedIntro, StreamUnit* streamUnit, int* pOut)
{
    Instance* instance = nullptr;
    Intro* intro = INSTANCE_FindIntro(static_cast<int>(savedIntro->streamUnitID), static_cast<int>(savedIntro->introUniqueID));
    Object* obj = OBTABLE_FindObject(static_cast<int>(savedIntro->objectID));
    Instance* attachedInst = nullptr;
    if (savedIntro->attachedUniqueID != 0) {
        attachedInst = INSTANCE_Find(static_cast<int>(savedIntro->attachedUniqueID));
        if (attachedInst == nullptr) {
            if (pOut != nullptr) {
                *pOut = 0;
            }
            return nullptr;
        }
    }

    if (obj == nullptr) {
        return nullptr;
    }

    instance = INSTANCE_NewInstance();
    if (instance == nullptr) {
        if (pOut != nullptr) {
            *pOut = 0;
        }
        return nullptr;
    }

    const int birthID = GlobalSave->CurrentBirthID;
    GlobalSave->CurrentBirthID = static_cast<int16_t>(birthID + 1);
    INSTANCE_DefaultInit(instance, obj, 0, birthID);

    instance->birthStreamUnitID = static_cast<int>(savedIntro->birthUnitID);
    INSTANCE_SetCurrentStreamUnitID(instance, streamUnit->StreamUnitID);
    instance->introUniqueID = static_cast<int>(savedIntro->introUniqueID);

    const int poolIdx = static_cast<int>(instance - gInstancePool);
    gInstanceIntroUniqueIDs[poolIdx] = static_cast<short>(savedIntro->introUniqueID);

    if (intro != nullptr) {
        instance->intro = intro;
        instance->introData = intro->data;
        intro->introFlags |= 0x08;
    }

    instance->position = cdc::Vector3::Make(savedIntro->position.x, savedIntro->position.y, savedIntro->position.z, 1.0f);
    instance->initialPos = instance->position;
    instance->oldPos = instance->position;
    instance->rotation = MakeEuler(savedIntro->rotation.x, savedIntro->rotation.y, savedIntro->rotation.z);
    instance->scale = cdc::Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f);

    INSTANCE_IntroduceCommon1(instance);

    const bool wasNoSave = (instance->iflags2 & 0x20000) != 0;
    const bool wasKilled = (instance->iflags & 0x20) != 0;

    instance->iflags = savedIntro->flags;
    instance->iflags2 = savedIntro->flags2 & ~1;

    if (attachedInst != nullptr) {
        INSTANCE_Reactivate(attachedInst);
        attachedInst->iflags2 |= 0x80;
    }

    ApplyInstanceFlagsAndPostActivation(instance);
    instance->iflags = (instance->iflags & ~0x02000000) | 0x100000;

    if (instance->intro != nullptr) {
        INSTANCE_ProcessIntro(instance);
    }

    const size_t totalBytes = static_cast<size_t>(savedIntro->shiftedSaveSize) * 4u;
    if (totalBytes > sizeof(SavedIntro)) {
        const size_t extraBytes = totalBytes - sizeof(SavedIntro);
        void* extraBuf = CIRC_Alloc(static_cast<int>(extraBytes));
        std::memcpy(extraBuf, savedIntro + 1, extraBytes);
        INSTANCE_Post(instance, 0x100007, reinterpret_cast<int>(extraBuf));
    }

    INSTANCE_IntroduceCommon2(instance);

    if (wasKilled) {
        instance->iflags |= 0x20;
    }
    if (wasNoSave) {
        instance->iflags2 |= 0x20000;
        SAVE_DeleteInstance(instance);
    }

    if (pOut != nullptr) {
        *pOut = 1;
    }
    return instance;
}

// 0x00458c90 (PDB: 0x0045a310 / ?INSTANCE_IntroduceSavedInstanceWithIntro@@YAPAUInstance@@PAUSavedIntroWithIntro@@PAUStreamUnit@@PAH@Z)
Instance* INSTANCE_IntroduceSavedInstanceWithIntro(SavedIntroWithIntro* savedIntro, StreamUnit* streamUnit, int* pOut)
{
    Intro* intro = INSTANCE_FindIntro(streamUnit->StreamUnitID, static_cast<int>(savedIntro->introUniqueID));
    if (intro == nullptr) {
        if (pOut != nullptr) {
            *pOut = 0;
        }
        return nullptr;
    }

    Instance* attachedInst = nullptr;
    if (savedIntro->attachedUniqueID != 0) {
        attachedInst = INSTANCE_Find(static_cast<int>(savedIntro->attachedUniqueID));
        if (attachedInst == nullptr) {
            if (pOut != nullptr) {
                *pOut = 0;
            }
            return nullptr;
        }
    }

    Object* obj = OBTABLE_FindObject(intro->objectID);
    if (obj == nullptr) {
        return nullptr;
    }

    Instance* instance = INSTANCE_NewInstance();
    if (instance == nullptr) {
        if (pOut != nullptr) {
            *pOut = 0;
        }
        return nullptr;
    }

    int modelNum = 0;
    if (intro->data != nullptr && intro->data->type == 1) {
        modelNum = static_cast<int>(intro->data->AsGeneric()->UseModel);
    }

    INSTANCE_DefaultInit(instance, obj, modelNum, intro->intronum);
    instance->birthStreamUnitID = streamUnit->StreamUnitID;
    INSTANCE_SetCurrentStreamUnitID(instance, streamUnit->StreamUnitID);
    instance->introUniqueID = intro->UniqueID;

    const int poolIdx = static_cast<int>(instance - gInstancePool);
    gInstanceIntroUniqueIDs[poolIdx] = static_cast<short>(intro->UniqueID);
    instance->introData = intro->data;
    instance->intro = intro;
    intro->introFlags |= 0x08;

    const uint8_t* cursor = reinterpret_cast<const uint8_t*>(savedIntro + 1);
    if (savedIntro->bHasPosition) {
        const Vector3f* p = reinterpret_cast<const Vector3f*>(cursor);
        instance->position = cdc::Vector3::Make(p->x, p->y, p->z, 0.0f);
        cursor += sizeof(Vector3f);
    } else {
        instance->position = intro->position;
    }
    instance->initialPos = instance->position;
    instance->oldPos = instance->position;

    if (savedIntro->bHasRotation) {
        const Vector3f* r = reinterpret_cast<const Vector3f*>(cursor);
        instance->rotation = MakeEuler(r->x, r->y, r->z);
        cursor += sizeof(Vector3f);
    } else {
        instance->rotation = intro->rotation;
    }

    if ((intro->introFlags & 0x100000) != 0) {
        instance->scale = intro->scale;
    } else {
        instance->scale = cdc::Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f);
    }

    INSTANCE_IntroduceCommon1(instance);

    const bool wasNoSave = (instance->iflags2 & 0x20000) != 0;
    const bool wasKilled = (instance->iflags & 0x20) != 0;

    instance->iflags = savedIntro->flags;
    instance->iflags2 = savedIntro->flags2 & ~1;

    if (attachedInst != nullptr) {
        INSTANCE_Reactivate(attachedInst);
        attachedInst->iflags2 |= 0x80;
    }

    ApplyInstanceFlagsAndPostActivation(instance);
    INSTANCE_IntroduceSplineInfo(instance);

    if (instance->intro != nullptr) {
        INSTANCE_ProcessIntro(instance);
    }

    const int consumed = static_cast<int>(cursor - reinterpret_cast<const uint8_t*>(savedIntro));
    const int extraBytes = static_cast<int>(reinterpret_cast<const SavedBasic*>(savedIntro)->shiftedSaveSize) * 4 - consumed;
    if (extraBytes > 0) {
        void* extraBuf = CIRC_Alloc(extraBytes);
        std::memcpy(extraBuf, cursor, static_cast<size_t>(extraBytes));
        INSTANCE_Post(instance, 0x100007, reinterpret_cast<int>(extraBuf));
    }

    INSTANCE_IntroduceCommon2(instance);

    if (wasKilled) {
        instance->iflags |= 0x20;
    }
    if (wasNoSave) {
        instance->iflags2 |= 0x20000;
        SAVE_DeleteInstance(instance);
    }

    if (pOut != nullptr) {
        *pOut = 1;
    }
    return instance;
}

// 0x004590e0 (PDB: 0x0045a760 / ?INSTANCE_BirthObjectAtSegment@@YAPAUInstance@@PAU1@HHH@Z)
Instance* INSTANCE_BirthObjectAtSegment(Instance* parent, int segment, int objectID, int modelNum)
{
    Object* obj = OBTABLE_FindObject(objectID);
    if (obj == nullptr) {
        return nullptr;
    }

    cdc::Matrix* segMat = nullptr;
    cdc::Matrix markerMat;
    cdc::Vector3 spawnPos;

    if (segment < 0) {
        if (COLLIDE_GetHMarkerTransformFromID(parent, -segment, &markerMat, false) != 0) {
            segMat = &markerMat;
            spawnPos = ToVec3(markerMat.col3);
        } else {
            spawnPos = parent->position;
        }
    } else if (parent->matrix != nullptr) {
        segMat = &parent->matrix[segment];
        spawnPos = ToVec3(segMat->col3);
    } else {
        spawnPos = parent->position;
    }

    Instance* child = INSTANCE_BirthObjectNoParent(
        static_cast<unsigned int>(parent->currentStreamUnitID),
        &spawnPos,
        &parent->rotation,
        nullptr,
        obj,
        modelNum,
        1);
    if (child == nullptr) {
        return nullptr;
    }

    child->iflags2 |= 0x20000;
    if (segment < 0) {
        INSTANCE_LinkToParentMarker(child, parent, -segment);
    } else {
        INSTANCE_LinkToParent(child, parent, segment);
    }

    if (segMat != nullptr) {
        STREAM_SetInstancePosition(child, spawnPos);
    }
    return child;
}
