#pragma once

#ifndef GAME_INSTANCE_H
#define GAME_INSTANCE_H

#include "common.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/List.h"
#include "game/obtable.h"

// Forward declarations
struct Intro;
struct Instance;
struct HModel;
struct SoundInstanceData;
struct Body;
struct AnimatedGeoms;
struct AnimComponent;
struct CharacterProxy;
struct IntroData;
struct IndexedFace;
struct TerrainGroup;
struct CollideInfo;
struct Cloth;
struct Flammable;
struct ModObjState;
struct RagdollClient;
struct VMObject;
struct MultiSpline;
struct StreamUnit;
struct SFXData;
struct HInfo;
struct Level;
struct GameTracker;

namespace cdc {
    class ISceneEntity;
}

// 0x5e35 in PDB / size: 0x100 (256 bytes)
struct BaseInstance {
    NodeType node;                          // 0x000
    Instance* next;                         // 0x008
    Instance* prev;                         // 0x00c
    cdc::Vector3 position;                  // 0x010
    cdc::Vector3 oldPos;                    // 0x020
    cdc::Euler rotation;                    // 0x030
    cdc::Euler oldRotation;                 // 0x040
    cdc::Vector3 scale;                     // 0x050
    cdc::Vector3 shadowPosition;            // 0x060
    cdc::Vector3 centerOfMass;              // 0x070
    cdc::Matrix* matrix;                    // 0x080
    cdc::Matrix* oldMatrix;                 // 0x084
    cdc::Matrix* matrixPool[2];             // 0x088
    signed char curMatrixPool;              // 0x090
    signed char rootMatrix;                 // 0x091
    int16_t introNum;                       // 0x092
    Object* object;                         // 0x094
    Intro* intro;                           // 0x098
    HModel* hModelList;                     // 0x09c
    float distance_to_camera_sq;            // 0x0a0
    int iflags;                             // 0x0a4
    int iflags2;                            // 0x0a8
    int iflags3;                            // 0x0ac
    signed char currentRenderModel;         // 0x0b0
    signed char currentBaseModel;           // 0x0b1
    int16_t currentStreamUnitID;            // 0x0b2
    SoundInstanceData* soundInstances;      // 0x0b4
    Instance* LinkParent;                   // 0x0b8
    int16_t ParentLinkNode;                 // 0x0bc
    int16_t linkMarkerIndex;                // 0x0be
    int vvRemoveDist;                       // 0x0c0
    int removeDist;                         // 0x0c4
    _CVECTOR* perVertexColor;               // 0x0c8
    float fadeValue;                        // 0x0cc
    signed char fadeType;                   // 0x0d0
    signed char burnType;                   // 0x0d1
    signed char reflectFlag;                // 0x0d2
    signed char instanceRed;                // 0x0d3
    signed char instanceGreen;              // 0x0d4
    signed char instanceBlue;               // 0x0d5
    signed char numGeometries;              // 0x0d6
    signed char fxMaterialMode;             // 0x0d7
    float drawgroupFadeValue;               // 0x0d8
    unsigned int noDrawGroups;              // 0x0dc
    unsigned int fxNoDrawGroups;            // 0x0e0
    Body* body;                             // 0x0e4
    AnimatedGeoms* animatedGeoms;           // 0x0e8
    int instanceID;                         // 0x0ec
    Instance* owner;                        // 0x0f0
    AnimComponent* animComponent;           // 0x0f4
    CharacterProxy* characterProxy;         // 0x0f8
    cdc::ISceneEntity* pEntity;             // 0x0fc
};
static_assert(sizeof(BaseInstance) == 0x100, "BaseInstance size mismatch");

// 0x5db7 in PDB / size: 0x260 (608 bytes)
struct Instance : public BaseInstance {
    cdc::Vector3 initialPos;                                // 0x100
    cdc::Matrix relativeMatrix;                             // 0x110
    cdc::Vector3 wNormal;                                   // 0x150
    cdc::Vector3 offset;                                    // 0x160
    cdc::Vector3 splitPoint;                                // 0x170
    cdc::Vector3 vel;                                       // 0x180
    cdc::Vector3 accl;                                      // 0x190
    cdc::Vector3 maxVel;                                    // 0x1a0
    cdc::Vector3 collideStartOverride;                      // 0x1b0
    void* data;                                             // 0x1c0
    IntroData* introData;                                   // 0x1c4
    Instance* parent;                                       // 0x1c8
    int birthStreamUnitID;                                  // 0x1cc
    int introUniqueID;                                      // 0x1d0
    float maxCheckDistance;                                 // 0x1d4
    unsigned int checkMask;                                 // 0x1d8
    float maxCheckeeDistance;                               // 0x1dc
    unsigned short currentTextureAnimFrame;                 // 0x1e0
    signed char collisionFlags;                             // 0x1e2
    signed char attachedSegment;                            // 0x1e3
    int attachedID;                                         // 0x1e4
    IndexedFace* face;                                      // 0x1e8
    IndexedFace* oldFace;                                   // 0x1ec
    TerrainGroup* faceTerrainGroup;                         // 0x1f0
    CollideInfo* collideInfo;                               // 0x1f4
    Instance* noCollideInstance;                            // 0x1f8
    IndexedFace* cachedFace;                                // 0x1fc
    TerrainGroup* cachedFaceTerrainGroup;                   // 0x200
    InstanceProcessFunc processFunc;                        // 0x204
    InstanceCollideFunc collideFunc;                        // 0x208
    InstanceAdditionalCollideFunc additionalCollideFunc;    // 0x20c
    InstanceQueryFunc queryFunc;                            // 0x210
    InstanceMessageFunc messageFunc;                        // 0x214
    IndexedFace* waterFace;                                 // 0x218
    PlaneConstants halvePlane;                              // 0x21c
    Instance* LinkChild;                                    // 0x228
    Instance* LinkSibling;                                  // 0x22c
    uint16_t splineFlags;                                   // 0x230
    int16_t targetFrame;                                    // 0x232
    int16_t clipBeg;                                        // 0x234
    int16_t clipEnd;                                        // 0x236
    void* InstanceState;                                    // 0x238
    void* extraData;                                        // 0x23c
    int16_t targetFade;                                     // 0x240
    int16_t fadeFrames;                                     // 0x242
    float fadeEnd;                                          // 0x244
    float fadeStep;                                         // 0x248
    int clothCount;                                         // 0x24c
    Cloth* clothList;                                       // 0x250
    Flammable* flammableData;                               // 0x254
    ModObjState* modObjData;                                // 0x258
    RagdollClient* multibodyRagdoll;                        // 0x25c
};
static_assert(sizeof(Instance) == 0x260, "Instance size mismatch");

// 0x6f14 in PDB / size: 0x18 (24 bytes)
struct GenericIntroData {
    float InViewRemoveDist;                 // 0x00
    float OutOfViewRemoveDist;              // 0x04
    uint8_t UseModel;                       // 0x08
    uint8_t pad0;                           // 0x09
    uint16_t pad1;                          // 0x0a
    uint16_t Flags;                         // 0x0c
    int16_t AttachedInstance;               // 0x0e
    float SwingLength;                      // 0x10
    int DTPCameraID;                        // 0x14
};
static_assert(sizeof(GenericIntroData) == 0x18, "GenericIntroData size mismatch");

// 0x5f99 in PDB / size: 0x4 (4 bytes, followed inline by type-specific payload)
struct IntroData {
    int type;                               // 0x00

    GenericIntroData* AsGeneric() {
        return reinterpret_cast<GenericIntroData*>(this + 1);
    }
};
static_assert(sizeof(IntroData) == 0x4, "IntroData size mismatch");

// 0x5f67 in PDB / size: 0x70 (112 bytes)
struct Intro {
    cdc::Euler rotation;                    // 0x00
    cdc::Vector3 position;                  // 0x10
    cdc::Euler dummy1;                      // 0x20
    cdc::Vector3 dummy2;                    // 0x30
    cdc::Vector3 scale;                     // 0x40
    int16_t objectID;                       // 0x50
    int16_t intronum;                       // 0x52
    int UniqueID;                           // 0x54
    float maxRad;                           // 0x58
    unsigned int introFlags;                // 0x5c
    VMObject* attachedVMO;                  // 0x60
    IntroData* data;                        // 0x64
    MultiSpline* multiSpline;               // 0x68
    int16_t startFrame;                     // 0x6c
    int16_t endFrame;                       // 0x6e
};
static_assert(sizeof(Intro) == 0x70, "Intro size mismatch");

// 0x82b7 in PDB / size: 0x4 (4 bytes)
struct SavedBasic {
    unsigned short savedID : 4;
    unsigned short shiftedSaveSize : 12;
    unsigned short streamUnitID;
};
static_assert(sizeof(SavedBasic) == 0x4, "SavedBasic size mismatch");

// 0x82bb in PDB / size: 0x2c (44 bytes)
struct SavedIntro : public SavedBasic {
    unsigned short objectID;                // 0x04
    uint16_t birthUnitID;                   // 0x06
    uint16_t attachedUniqueID;              // 0x08
    uint16_t introUniqueID;                 // 0x0a
    int flags;                              // 0x0c
    int flags2;                             // 0x10
    Vector3f position;                      // 0x14
    Vector3f rotation;                      // 0x20
};
static_assert(sizeof(SavedIntro) == 0x2c, "SavedIntro size mismatch");

// 0x6c67 in PDB / size: 0x114 (276 bytes)
struct InstanceList {
    int numInstances;                       // 0x000
    Instance* first;                        // 0x004
    int nextInstanceID;                     // 0x008
    Instance* first_free;                   // 0x00c
    NodeType group[32];                     // 0x010 (256 bytes)
    Instance* instance;                     // 0x110
};
static_assert(sizeof(InstanceList) == 0x114, "InstanceList size mismatch");

// PDB: InstanceHandle (size: 0x08, TI: 0x5f69)
struct InstanceHandle {
    BaseInstance* instance;                 // 0x00
    int instanceID;                         // 0x04

    InstanceHandle() : instance(nullptr), instanceID(0) {}
    explicit InstanceHandle(BaseInstance* inst)
        : instance(inst), instanceID(inst ? inst->instanceID : 0) {}

    void Set(BaseInstance* inst)
    {
        instance = inst;
        instanceID = inst ? inst->instanceID : 0;
    }

    Instance* Get() const
    {
        if (instance && instance->instanceID == instanceID) {
            return static_cast<Instance*>(instance);
        }
        return nullptr;
    }
};
static_assert(sizeof(InstanceHandle) == 0x08, "InstanceHandle size mismatch");

// PDB TI: 0x6d7a / size: 0x4c (76 bytes)
struct ObjectStreamSound {
    int16_t chooseChance;                   // 0x00
    int16_t playChance;                     // 0x02
    int16_t minVolumeDist;                  // 0x04
    int16_t maxVolume;                      // 0x06
    signed char musicVars[4];               // 0x08
    char name[64];                          // 0x0c
};
static_assert(sizeof(ObjectStreamSound) == 0x4c, "ObjectStreamSound size mismatch");

// PDB TI: 0xbdd5 / size: 0x0c (12 bytes)
struct AnimSoundStreamData {
    signed char isVarSound;                 // 0x00
    signed char turnOnOff;                  // 0x01
    int16_t blockingID;                     // 0x02
    signed char idx[8];                     // 0x04
};
static_assert(sizeof(AnimSoundStreamData) == 0x0c, "AnimSoundStreamData size mismatch");

// PDB TI: 0x6e10 / size: 0x28 (40 bytes)
struct SFXData {
    unsigned int numPeriodic;               // 0x00
    void** periodicList;                    // 0x04
    unsigned int numEvent;                  // 0x08
    void** eventList;                       // 0x0c
    unsigned int numOneShot;                // 0x10
    void** oneShotList;                     // 0x14
    unsigned int numStream;                 // 0x18
    ObjectStreamSound** streamList;         // 0x1c
    unsigned int numPadShockEvent;          // 0x20
    void** padshockList;                    // 0x24
};
static_assert(sizeof(SFXData) == 0x28, "SFXData size mismatch");

// PDB TI: 0x6783 / size: 0x98 (152 bytes)
struct SoundStreamHolder {
    Instance* instance;                     // 0x00
    int instanceID;                         // 0x04
    int streamHandle;                       // 0x08
    int16_t minVolumeDist;                  // 0x0c
    int16_t maxVolume;                      // 0x0e
    int blockingID;                         // 0x10
    bool play;                              // 0x14
    bool stop;                              // 0x15
    char name[128];                         // 0x16
    uint8_t pad96[2];                       // 0x96
};
static_assert(sizeof(SoundStreamHolder) == 0x98, "SoundStreamHolder size mismatch");

// PDB TI: 0x9263 / size: 0x40 (64 bytes)
struct alignas(16) evCollideInstanceStatsData {
    cdc::Vector3 relativePosition;          // 0x00
    cdc::Vector3 absolutePosition;          // 0x10
    Instance* instance;                     // 0x20
    float distance;                         // 0x24
    float xyDistance;                       // 0x28
    float zDelta;                           // 0x2c
    float screenDistSq;                     // 0x30
    uint8_t pad34[12];                      // 0x34
};
static_assert(sizeof(evCollideInstanceStatsData) == 0x40, "evCollideInstanceStatsData size mismatch");

// Globals
extern InstanceList gInstanceList;                      // 0x010c59e0 (PDB: ?gInstanceList@@3UInstanceList@@A)
extern Instance gInstancePool[207];                     // 0x010c5e50 (PDB: ?gInstancePool@@3PAUInstance@@A)
extern short gInstanceIntroUniqueIDs[207];              // 0x010c5b00 (PDB: ?gInstanceIntroUniqueIDs@@3PAFA)
extern short gInstanceCurrentStreamUnitIDs[207];        // 0x010c5ca0 (PDB: ?gInstanceCurrentStreamUnitIDs@@3PAFA)
extern unsigned int INSTANCE_QueryArg;                  // 0x010c5e40 (PDB: ?INSTANCE_QueryArg@@3IA)
extern int gInstanceNumberOfBirths;                     // 0x010c5e44 (or active birth ID counter)

// Subsystem functions
// 0x00454480 (PDB: 0x00455a80 / ?INSTANCE_SwapMatrixPools@@YAXPAUInstance@@H@Z)
void INSTANCE_SwapMatrixPools(Instance* instance, int pool);

// 0x00454540 (PDB: 0x00455b70 / ?INSTANCE_Reactivate@@YAXPAUInstance@@@Z)
void INSTANCE_Reactivate(Instance* instance);

// 0x004545b0 (PDB: 0x00455be0 / ?INSTANCE_InitInstanceList@@YAXXZ)
void INSTANCE_InitInstanceList(void);

// 0x00454670 (PDB: 0x00455ca0 / ?INSTANCE_NewInstance@@YAPAUInstance@@XZ)
Instance* INSTANCE_NewInstance(void);

// 0x004546d0 (PDB: 0x00455d10 / ?INSTANCE_InsertInstanceGroup@@YAXPAUInstance@@@Z)
void INSTANCE_InsertInstanceGroup(Instance* instance);

// 0x00454770 (PDB: 0x00455db0 / ?INSTANCE_ProcessIntro@@YAXPAUInstance@@@Z)
void INSTANCE_ProcessIntro(Instance* instance);

// 0x00454790 (PDB: 0x00455dd0 / ?INSTANCE_InitEffects@@YAXPAUInstance@@PAUObject@@_N@Z)
void INSTANCE_InitEffects(Instance* instance, Object* obj, bool reset);

// 0x00454810 (PDB: 0x00455e50 / ?INSTANCE_EventIntroduceInstance@@YAXPAUIntro@@@Z)
void INSTANCE_EventIntroduceInstance(Intro* intro);

// 0x00454840 (PDB: 0x00455e80 / ?INSTANCE_AdditionalCollideFunctions@@YAXXZ)
void INSTANCE_AdditionalCollideFunctions(void);

// 0x00454920 (PDB: 0x00455f60 / ?INSTANCE_AdditionalAnimationFunctions@@YAXXZ)
void INSTANCE_AdditionalAnimationFunctions(void);

// 0x00454c70 (PDB: 0x004562b0 / ?INSTANCE_StartFade@@YAXPAUInstance@@@Z)
void INSTANCE_StartFade(Instance* instance);

// 0x00454ef0 (PDB: 0x00456530 / ?INSTANCE_SetupHModelList@@YAXPAUBaseInstance@@PAUObject@@@Z)
void INSTANCE_SetupHModelList(BaseInstance* baseInstance, Object* obj);

// 0x00455130 (PDB: 0x00456770 / ?INSTANCE_Query@@YAIPAUInstance@@I@Z)
unsigned int INSTANCE_Query(Instance* instance, unsigned int query);

// 0x00455150 (PDB: 0x00456790 / ?INSTANCE_Query@@YAIPAUInstance@@II@Z)
unsigned int INSTANCE_Query(Instance* instance, unsigned int query, unsigned int arg);

// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
void INSTANCE_Post(Instance* instance, int message, int data);

// 0x004551b0 (PDB: 0x004567f0 / ?INSTANCE_Broadcast@@YAXPAUInstance@@HHH@Z)
void INSTANCE_Broadcast(Instance* sender, int filter, int message, int data);

// 0x00455210 (PDB: 0x00456850 / ?INSTANCE_FindWithName@@YAPAUInstance@@HPADPAU1@@Z)
Instance* INSTANCE_FindWithName(int birthUnitID, const char* objName, Instance* startAfter);

// 0x004552c0 (PDB: 0x00456900 / ?INSTANCE_FindIntroWithObjectIDFromLevel@@YAPAUIntro@@PAULevel@@FF@Z)
Intro* INSTANCE_FindIntroWithObjectIDFromLevel(Level* level, short objectID, short introNum);

// 0x00455310 (PDB: 0x00456950 / ?INSTANCE_FindIntro@@YAPAUIntro@@HH@Z)
Intro* INSTANCE_FindIntro(int streamUnitID, int uniqueID);

// 0x00455370 (PDB: 0x004569b0 / ?INSTANCE_FindIntroUniqueID@@YAPAUIntro@@HPAH@Z)
Intro* INSTANCE_FindIntroUniqueID(int uniqueID, int* outStreamUnitID);

// 0x004553f0 (PDB: 0x00456a30 / ?INSTANCE_Find@@YAPAUInstance@@H@Z)
Instance* INSTANCE_Find(int instanceID);

// 0x00455430 (PDB: 0x00456a70 / ?INSTANCE_GetFromHandle@@YAPAUBaseInstance@@PAUInstanceHandle@@@Z)
BaseInstance* INSTANCE_GetFromHandle(InstanceHandle* handle);

// 0x00455450 (PDB: 0x00456a90 / ?INSTANCE_SetHandle@@YAXPAUInstanceHandle@@PAUBaseInstance@@@Z)
void INSTANCE_SetHandle(InstanceHandle* handle, BaseInstance* instance);

// 0x00455470 (PDB: 0x00456ab0 / ?INSTANCE_UnlinkFromParent@@YAXPAUBaseInstance@@@Z)
void INSTANCE_UnlinkFromParent(BaseInstance* instance);

// 0x004555f0 (PDB: 0x00456c30 / ?INSTANCE_UnlinkChildren@@YAXPAUInstance@@@Z)
void INSTANCE_UnlinkChildren(Instance* instance);

// 0x00455670 (PDB: 0x00456cb0 / ?INSTANCE_Linked@@YAHPAUBaseInstance@@0@Z)
int INSTANCE_Linked(BaseInstance* inst0, BaseInstance* inst1);

// 0x004556c0 (PDB: 0x00456d00 / ?INSTANCE_GetFadeValue@@YAMPAUBaseInstance@@@Z)
float INSTANCE_GetFadeValue(BaseInstance* instance);

// 0x004556d0 (PDB: 0x00456d10 / ?INSTANCE_ClearSoundStream@@YAXPAUSoundStreamHolder@@@Z)
void INSTANCE_ClearSoundStream(SoundStreamHolder* holder);

// 0x004556f0 (PDB: 0x00456d30 / ?INSTANCE_ClearAllSoundStreamHolders@@YAXXZ)
void INSTANCE_ClearAllSoundStreamHolders(void);

// 0x00455780 (PDB: 0x00456dc0 / ?INSTANCE_ReadySoundStream@@YAPAUSoundStreamHolder@@PAUInstance@@PBDHHH@Z)
SoundStreamHolder* INSTANCE_ReadySoundStream(Instance* instance, const char* name, int minVolumeDist, int maxVolume, int blockingID);

// 0x00455810 (PDB: 0x00456e50 / ?INSTANCE_UpdateSoundStream@@YAXXZ)
void INSTANCE_UpdateSoundStream(void);

// 0x00455ac0 (PDB: 0x00457100 / ?INSTANCE_PlaySoundStreamFromCallback@@YAXPAUInstance@@PAUAnimSoundStreamData@@@Z)
void INSTANCE_PlaySoundStreamFromCallback(Instance* instance, AnimSoundStreamData* data);

// 0x00455b20 (PDB: 0x00457160 / ?INSTANCE_PlaySoundStreamFromEvent@@YAXPAUInstance@@HHH@Z)
void INSTANCE_PlaySoundStreamFromEvent(Instance* instance, int streamIdx, int unused, int blockingID);

// 0x00455bb0 (PDB: 0x004571f0 / ?INSTANCE_SetModel@@YAXPAUInstance@@H@Z)
void INSTANCE_SetModel(Instance* instance, int modelNum);

// 0x00455db0 (PDB: 0x00457430 / ?INSTANCE_SetCurrentStreamUnitID@@YAXPAUInstance@@H@Z)
void INSTANCE_SetCurrentStreamUnitID(Instance* instance, int streamUnitID);

// 0x00455e60 (PDB: 0x004574e0 / ?INSTANCE_HideAllDrawGroups@@YAXPAUInstance@@@Z)
void INSTANCE_HideAllDrawGroups(Instance* instance);

// 0x00455e70 (PDB: 0x004574f0 / ?INSTANCE_UnhideAllDrawGroups@@YAXPAUInstance@@@Z)
void INSTANCE_UnhideAllDrawGroups(Instance* instance);

// 0x00455e80 (PDB: 0x00457500 / ?INSTANCE_HideAllFXDrawGroups@@YAXPAUInstance@@@Z)
void INSTANCE_HideAllFXDrawGroups(Instance* instance);

// 0x00455e90 (PDB: 0x00457510 / ?INSTANCE_UnhideAllFXDrawGroups@@YAXPAUInstance@@@Z)
void INSTANCE_UnhideAllFXDrawGroups(Instance* instance);

// 0x00455ea0 (PDB: 0x00457520 / ?INSTANCE_HideUnhideDrawGroup@@YAXPAUInstance@@HH@Z)
void INSTANCE_HideUnhideDrawGroup(Instance* instance, int group, int hide);

// 0x00455ee0 (PDB: 0x00457560 / ?INSTANCE_HideUnhideFXDrawGroup@@YAXPAUInstance@@HH@Z)
void INSTANCE_HideUnhideFXDrawGroup(Instance* instance, int group, int hide);

// 0x00455f20 (PDB: 0x004575a0 / ?INSTANCE_GetPosFromSegment@@YAIPAUInstance@@HAAVVector3@cdc@@@Z)
unsigned int INSTANCE_GetPosFromSegment(Instance* instance, int seg, cdc::Vector3* outPos);

// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);

// 0x004560a0 (PDB: 0x00457720 / ?INSTANCE_GetFromBaseInstance@@YAPAUInstance@@PAUBaseInstance@@@Z)
Instance* INSTANCE_GetFromBaseInstance(BaseInstance* baseInstance);

// 0x00456110 (PDB: 0x00457790 / ?INSTANCE_DeactivateFarInstances@@YAXPAUGameTracker@@@Z)
void INSTANCE_DeactivateFarInstances(GameTracker* gameTracker);

// 0x004562a0 (PDB: 0x00457920 / ?INSTANCE_DoFade@@YAXPAUInstance@@@Z)
void INSTANCE_DoFade(Instance* instance);

// 0x00456770 (PDB: 0x00457df0 / ?INSTANCE_PlainDeath@@YAXPAUInstance@@@Z)
void INSTANCE_PlainDeath(Instance* instance);

// 0x004567c0 (PDB: 0x00457e40 / ?INSTANCE_KillInstance@@YAXPAUInstance@@@Z)
void INSTANCE_KillInstance(Instance* instance);

// 0x004567e0 (PDB: 0x00457e60 / ?INSTANCE_SetStatsData@@YAHPAUInstance@@0PAVVector3@cdc@@PAUevCollideInstanceStatsData@@PAVMatrix@3@@Z)
int INSTANCE_SetStatsData(Instance* inst0, Instance* inst1, cdc::Vector3* pos, evCollideInstanceStatsData* stats, cdc::Matrix* mat);

// 0x00456900 (PDB: 0x00457f80 / ?INSTANCE_RelativePositionInstance@@YAXPAUInstance@@PAVVector3@cdc@@1@Z)
void INSTANCE_RelativePositionInstance(Instance* instance, cdc::Vector3* targetPos, cdc::Vector3* outPos);

// 0x00456980 (PDB: 0x00458000 / ?INSTANCE_RelativePositionIntro@@YAXPAUIntro@@PAVVector3@cdc@@1@Z)
void INSTANCE_RelativePositionIntro(Intro* intro, cdc::Vector3* targetPos, cdc::Vector3* outPos);

// 0x00456a10 (PDB: 0x00458090 / ?INSTANCE_LinkToParent@@YAXPAUInstance@@0H@Z)
void INSTANCE_LinkToParent(Instance* child, Instance* parent, int node);

// 0x00456ad0 (PDB: 0x00458150 / ?INSTANCE_LinkToParentMarker@@YAXPAUInstance@@0H@Z)
void INSTANCE_LinkToParentMarker(Instance* child, Instance* parent, int marker);

// 0x00456b20 (PDB: 0x004581a0 / ?INSTANCE_DynamicLinkToParentMarker@@YAXPAUInstance@@0H@Z)
void INSTANCE_DynamicLinkToParentMarker(Instance* child, Instance* parent, int markerID);

// 0x00456c20 (PDB: 0x004582a0 / ?INSTANCE_ChangeLinkNode@@YAXPAUInstance@@HH@Z)
void INSTANCE_ChangeLinkNode(Instance* instance, int node, int newLinkNode);

// 0x00457130 (PDB: 0x004587b0 / ?INSTANCE_SetPositionPlayerFindGround@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
void INSTANCE_SetPositionPlayerFindGround(Instance* instance, const cdc::Vector3& pos);

// 0x00457220 (PDB: 0x004588a0 / ?INSTANCE_ReallyRemoveInstance@@YAXPAUInstance@@H_N@Z)
void INSTANCE_ReallyRemoveInstance(Instance* instance, int resetFlags, bool keepSave);

// 0x00457620 (PDB: 0x00458ca0 / ?INSTANCE_CleanUpInstanceList@@YAXH@Z)
void INSTANCE_CleanUpInstanceList(int resetFlags);

// 0x004576c0 (PDB: 0x00458d40 / ?INSTANCE_ProcessFunctions@@YAXXZ)
void INSTANCE_ProcessFunctions(void);

// 0x00457a20 (PDB: 0x004590a0 / ?INSTANCE_DefaultInit@@YAXPAUInstance@@PAUObject@@HH@Z)
void INSTANCE_DefaultInit(Instance* instance, Object* obj, int modelNum, int introNum);

// 0x00457e20 (PDB: 0x004594a0 / ?INSTANCE_SpatialRelationships@@YAXXZ)
void INSTANCE_SpatialRelationships(void);

// 0x00458150 (PDB: 0x004597d0 / ?INSTANCE_RelativePosition@@YAXPAUInstance@@0PAVVector3@cdc@@@Z)
void INSTANCE_RelativePosition(Instance* instance, Instance* target, cdc::Vector3* outPos);

// 0x00458160 (PDB: 0x004597e0 / ?INSTANCE_ReallyRemoveAllChildren@@YAXPAUInstance@@@Z)
void INSTANCE_ReallyRemoveAllChildren(Instance* parent);

// 0x004581a0 (PDB: 0x00459820 / ?INSTANCE_GetTargetPosition@@YA_NAAVVector3@cdc@@PAUBaseInstance@@I@Z)
bool INSTANCE_GetTargetPosition(cdc::Vector3& outPos, BaseInstance* baseInstance, unsigned int targetID);

// 0x004582a0 (PDB: 0x00459920 / ?INSTANCE_IntroduceInstance@@YAPAUInstance@@PAUIntro@@F_N@Z)
Instance* INSTANCE_IntroduceInstance(Intro* intro, short streamUnitID, bool flag);

// 0x00458600 (PDB: 0x00459c80 / ?INSTANCE_BirthObjectNoParent@@YAPAUInstance@@IPAVVector3@cdc@@PAVEuler@3@PAUIntroData@@PAUObject@@HH@Z)
Instance* INSTANCE_BirthObjectNoParent(unsigned int streamUnitID, cdc::Vector3* pos, cdc::Euler* rot, IntroData* introData, Object* obj, int modelNum, int flag);

// 0x00458750 (PDB: 0x00459dd0 / ?INSTANCE_BirthObject@@YAPAUInstance@@PAU1@PAUObject@@HH@Z)
Instance* INSTANCE_BirthObject(Instance* parent, Object* obj, int modelNum, int flag);

// 0x00458840 (PDB: 0x00459ec0 / ?INSTANCE_IntroduceSavedInstance@@YAPAUInstance@@PAUSavedIntro@@PAUStreamUnit@@PAH@Z)
Instance* INSTANCE_IntroduceSavedInstance(SavedIntro* savedIntro, StreamUnit* streamUnit, int* pOut);

// 0x00458c90 (PDB: 0x0045a310 / ?INSTANCE_IntroduceSavedInstanceWithIntro@@YAPAUInstance@@PAUSavedIntroWithIntro@@PAUStreamUnit@@PAH@Z)
Instance* INSTANCE_IntroduceSavedInstanceWithIntro(struct SavedIntroWithIntro* savedIntro, StreamUnit* streamUnit, int* pOut);

// 0x004590e0 (PDB: 0x0045a760 / ?INSTANCE_BirthObjectAtSegment@@YAPAUInstance@@PAU1@HHH@Z)
Instance* INSTANCE_BirthObjectAtSegment(Instance* parent, int segment, int objectID, int modelNum);

#endif // GAME_INSTANCE_H
