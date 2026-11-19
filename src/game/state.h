#pragma once

#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/List.h"
#include <cstddef>
#include <cstdint>

struct AnimBlend;
struct BaseInstance;
struct Contact;
struct HSphere;
struct Instance;
struct PlayerData;
struct SenseTarget;
struct SoundInstanceData;

// PDB: DamageCategory (TI: 0x6576)
enum DamageCategory {
    DamageCategory_Unknown   = 0,
    DamageCategory_Bullet    = 1,
    DamageCategory_Melee     = 2,
    DamageCategory_Explosion = 3,
};

// Size: 0x08 bytes (TI: 0x6394)
struct Message {
    /* 0x00 */ int ID;
    /* 0x04 */ int Data;
};
static_assert(sizeof(Message) == 0x08, "Message size mismatch");

// Size: 0x08 bytes (TI: 0x64ed)
class MessageQueue {
public:
    // PDB: MessageQueue::MQFlags (TI: 0x64d8)
    enum MQFlags {
        PurgeDefault = 0x000,
        PurgeInput   = 0x001,
        PurgeAll     = 0x001,
        MatchByType  = 0x100,
        MatchByData  = 0x200,
    };

    // Size: 0x10 bytes (TI: 0x64ff)
    struct QueueEntry : public NodeType {
        /* 0x08 */ Message msg;

        static cdc::FixedAllocator s_MessageQueueAlloc; // 0x010f8f30 (PDB: 0x010fbd30)

        static QueueEntry* Create(const Message* msg);  // 0x004693d0 (PDB: 0x0046ad80)
    };

    /* 0x00 */ QueueEntry* mHead;
    /* 0x04 */ QueueEntry* mTail;

    void Push(const Message* msg);                                       // 0x0046a190 (PDB: 0x0046bb40)
    void Purge(unsigned int flags, int ID, int Data);                    // 0x0046a290 (PDB: 0x0046bc40)
    void PushUnique(const Message* msg, unsigned int flags);             // 0x0046a300 (PDB: 0x0046bcb0)
};
static_assert(sizeof(MessageQueue::QueueEntry) == 0x10, "MessageQueue::QueueEntry size mismatch");
static_assert(sizeof(MessageQueue) == 0x08, "MessageQueue size mismatch");

// Size: 0x14 bytes (TI: 0x64ad)
class StateObj {
public:
    virtual ~StateObj();                                                 // 0x00469350 (PDB: 0x0046ad10)
    virtual Message* MessageHandler(PlayerData* player, Message* message); // 0x00469360 (PDB: 0x0046ad20)
    virtual void Process(PlayerData* player, int Data);                  // 0x00469380 (PDB: 0x0046ad40)
    virtual void Entry(PlayerData* player, int Data);                    // 0x004693a0 (PDB: 0x0055d060)
    virtual void Exit(PlayerData* player, int Data);                     // 0x004693a0 (PDB: 0x0055d060)

    int GetStateID() const { return m_stateID; }
    bool IsStateID(int id) const { return m_stateID == id; }
    bool IsSubState() const { return m_superState != nullptr; }
    int GetTopStateID() const { return m_topState->m_stateID; }
    bool IsTopStateID(int id) const { return m_topState->m_stateID == id; }
    StateObj* GetSubState() const { return m_subState; }
    StateObj* GetSuperState() const { return m_superState; }
    StateObj* GetTopState() const { return m_topState; }

    /* 0x04 */ int m_stateID;
    /* 0x08 */ StateObj* m_superState;
    /* 0x0c */ StateObj* m_subState;
    /* 0x10 */ StateObj* m_topState;
};
static_assert(sizeof(StateObj) == 0x14, "StateObj size mismatch");

struct State;

typedef StateObj* (*StateCreateFunc)(void* buffer, int data);

// Size: 0x4c bytes (TI: 0x685a)
class StateMachine {
public:
    // Size: 0x08 bytes (TI: 0x6863)
    struct StateNode {
        /* 0x00 */ unsigned int flags;
        /* 0x04 */ StateObj* pStateBuffer;
    };

    virtual ~StateMachine();                                             // 0x0046a9b0 (PDB: 0x0046c360)
    virtual Message* DefaultMessageHandler(Message* message) = 0;

    int GetStateHistory(int statesAgo) const;                            // 0x004693b0 (PDB: 0x0046ad60)
    void CreateStatePools();                                             // 0x0046a600 (PDB: 0x0046bfb0)
    StateObj* AllocState();                                              // 0x0046a690 (PDB: 0x0046c040)
    StateObj* AllocSubState();                                           // 0x0046a6f0 (PDB: 0x0046c0a0)
    void SetInitState(PlayerData* player, int stateID);                  // 0x0046a750 (PDB: 0x0046c100)
    void PushSubState(PlayerData* player, int substateID, int data);     // 0x0046a7c0 (PDB: 0x0046c170)
    void PopSubState(PlayerData* player, int data, StateObj* subState);  // 0x0046a840 (PDB: 0x0046c1f0)
    void SwitchSubStates(PlayerData* player, int substateID, int data);  // 0x0046a8d0 (PDB: 0x0046c280)
    void InitStates(int maxStateSize, StateCreateFunc* pStateCreateFuncs,
                    int maxSubStateSize, int subStateDepth,
                    StateCreateFunc* pSubStateCreateFuncs);              // 0x0046a910 (PDB: 0x0046c2c0)
    void FlushStates(PlayerData* player);                                // 0x0046aa20 (PDB: 0x0046c3d0)
    void SwitchStates(PlayerData* player, int stateID, int data);        // 0x0046aae0 (PDB: 0x0046c490)

    /* 0x04 */ State* m_pState;
    /* 0x08 */ int stateHistory[4];
    /* 0x18 */ int entryStateID;
    /* 0x1c */ int mReturnState;
    /* 0x20 */ int mNextState;
    /* 0x24 */ int m_stateObjSize;
    /* 0x28 */ int m_subStateObjSize;
    /* 0x2c */ unsigned char m_numStateBuffers;
    /* 0x2d */ unsigned char m_maxSubStateDepth;
    /* 0x2e */ uint8_t pad2e[2];
    /* 0x30 */ void* m_pStateObjPool;
    /* 0x34 */ void* m_pSubStateObjPool;
    /* 0x38 */ cdc::List<StateNode> m_StateFreeList;
    /* 0x3c */ cdc::List<StateNode> m_SubStateFreeList;
    /* 0x40 */ StateCreateFunc* m_StateCreateFunc;
    /* 0x44 */ StateCreateFunc* m_SubStateCreateFunc;
    /* 0x48 */ bool m_InProcess;
    /* 0x49 */ bool m_StateSwitchedWhileInProcess;
    /* 0x4a */ uint8_t pad4a[2];
};
static_assert(sizeof(StateMachine::StateNode) == 0x08, "StateMachine::StateNode size mismatch");
static_assert(sizeof(cdc::List<StateMachine::StateNode>::Node) == 0x10, "List<StateNode>::Node size mismatch");
static_assert(sizeof(StateMachine) == 0x4c, "StateMachine size mismatch");

// Size: 0x34 bytes (TI: 0x6974)
struct State {
    /* 0x00 */ StateObj* state;
    /* 0x04 */ StateObj* laststate;
    /* 0x08 */ StateMachine* stateMachine;
    /* 0x0c */ MessageQueue Event;
    /* 0x14 */ MessageQueue Defer;
    /* 0x1c */ int Data1;
    /* 0x20 */ int Data2;
    /* 0x24 */ int vanimIndex;
    /* 0x28 */ AnimBlend* vanim;
    /* 0x2c */ int frame;
    /* 0x30 */ int anim;
};
static_assert(sizeof(State) == 0x34, "State size mismatch");

// Size: 0x18 bytes (TI: 0x82b3)
struct EventAnimInfo {
    /* 0x00 */ int newAnim;
    /* 0x04 */ int newFrame;
    /* 0x08 */ int frames;
    /* 0x0c */ float speed;
    /* 0x10 */ int mode;
    /* 0x14 */ bool mirror;
    /* 0x15 */ uint8_t pad15[3];
};
static_assert(sizeof(EventAnimInfo) == 0x18, "EventAnimInfo size mismatch");

// =========================================================================
// Event / Message Payload Structs (all PDB-verified)
// =========================================================================

struct evContactNotifyData {
    /* 0x00 */ Contact* contact;
    /* 0x04 */ int numContacts;
};
static_assert(sizeof(evContactNotifyData) == 0x08, "evContactNotifyData size mismatch");

struct evMonsterHitData {
    /* 0x00 */ cdc::Vector3 hitloc;
    /* 0x10 */ cdc::Vector3 attackPos;
    /* 0x20 */ Instance* sender;
    /* 0x24 */ Instance* weapon;
    /* 0x28 */ Instance* lastHit;
    /* 0x2c */ int knockBackDistance;
    /* 0x30 */ int knockBackDuration;
    /* 0x34 */ float power;
    /* 0x38 */ int attackType;
    /* 0x3c */ int uniqueAnimIndex;
    /* 0x40 */ int elementType;
    /* 0x44 */ int attackID;
    /* 0x48 */ BaseInstance* atom;
    /* 0x4c */ signed char iHPrimID;
    /* 0x4d */ signed char priority;
    /* 0x4e */ signed char bHasHitLoc;
    /* 0x4f */ signed char bHeadshot;
    /* 0x50 */ Instance* hitAnimHost;
    /* 0x54 */ int hitAnim;
    /* 0x58 */ DamageCategory damageCategory;
    /* 0x5c */ bool bHasAttackPos;
};
static_assert(sizeof(evMonsterHitData) == 0x60, "evMonsterHitData size mismatch");

struct evMarkerData {
    /* 0x00 */ int markerid;
    /* 0x04 */ int unitid;
    /* 0x08 */ int radius;
    /* 0x0c */ int pursueRadius;
};
static_assert(sizeof(evMarkerData) == 0x10, "evMarkerData size mismatch");

struct evMonsterGrabbedData {
    /* 0x00 */ Instance* sender;
    /* 0x04 */ float damage;
    /* 0x08 */ int anim;
    /* 0x0c */ int grabType;
    /* 0x10 */ int attackID;
    /* 0x14 */ short grabTime;
    /* 0x16 */ signed char priority;
    /* 0x17 */ unsigned char grabExitButtonPresses;
};
static_assert(sizeof(evMonsterGrabbedData) == 0x18, "evMonsterGrabbedData size mismatch");

struct evMonsterAlarmData {
    /* 0x00 */ cdc::Vector3 position;
    /* 0x10 */ cdc::Vector3 sensePos;
    /* 0x20 */ Instance* sender;
    /* 0x24 */ Instance* about;
    /* 0x28 */ int type;
    /* 0x2c */ BaseInstance* victim;
};
static_assert(sizeof(evMonsterAlarmData) == 0x30, "evMonsterAlarmData size mismatch");

struct evMonsterNoticeData {
    /* 0x00 */ Instance* notice;
    /* 0x04 */ int type;
};
static_assert(sizeof(evMonsterNoticeData) == 0x08, "evMonsterNoticeData size mismatch");

struct evObjectData {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ int PathNumber;
    /* 0x0c */ int LinkNode;
    /* 0x10 */ Instance* Force;
    /* 0x14 */ int rc;
};
static_assert(sizeof(evObjectData) == 0x18, "evObjectData size mismatch");

struct evPositionData {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0c */ float w;
};
static_assert(sizeof(evPositionData) == 0x10, "evPositionData size mismatch");

struct evPositionAtData {
    /* 0x00 */ Instance* instance;
    /* 0x04 */ short segment;
    /* 0x06 */ short zdepth;
    /* 0x08 */ short xoffset;
    /* 0x0a */ short zoffset;
    /* 0x0c */ float weight;
};
static_assert(sizeof(evPositionAtData) == 0x10, "evPositionAtData size mismatch");

struct evPhysicsGravityData {
    /* 0x00 */ float UpperOffset;
    /* 0x04 */ float LowerOffset;
    /* 0x08 */ float FarLowerOffset;
    /* 0x0c */ float slipSlope;
    /* 0x10 */ float x;
    /* 0x14 */ float y;
    /* 0x18 */ float z;
    /* 0x1c */ BaseInstance* inst;
    /* 0x20 */ cdc::Vector3 worldNormal;
};
static_assert(sizeof(evPhysicsGravityData) == 0x30, "evPhysicsGravityData size mismatch");

struct evPhysicsEdgeData {
    /* 0x00 */ float UpperOffset;
    /* 0x04 */ float ForwardOffset;
    /* 0x08 */ float AboveOffset;
    /* 0x0c */ float SideOffset;
    /* 0x10 */ float XDistance;
    /* 0x14 */ float YDistance;
    /* 0x18 */ float ZDistance;
    /* 0x1c */ int type;
    /* 0x20 */ cdc::Vector3 Normal1;
    /* 0x30 */ cdc::Vector3 Normal2;
    /* 0x40 */ cdc::Vector3 Delta;
    /* 0x50 */ cdc::Vector3 AttachPoint;
    /* 0x60 */ BaseInstance* instance;
    /* 0x64 */ float zRot;
    /* 0x68 */ float ZEdgeHeight;
    /* 0x6c */ unsigned int flags;
    /* 0x70 */ int rc;
};
static_assert(sizeof(evPhysicsEdgeData) == 0x80, "evPhysicsEdgeData size mismatch");

struct evPhysicsSwimData {
    /* 0x00 */ short CheckDepth;
    /* 0x02 */ short WadeDepth;
    /* 0x04 */ short SwimDepth;
    /* 0x06 */ short TreadDepth;
    /* 0x08 */ short DiveDepth;
    /* 0x0a */ uint8_t pad0a[6];
    /* 0x10 */ cdc::Vector3 iVelocity;
    /* 0x20 */ float Depth;
    /* 0x24 */ float WaterDepth;
    /* 0x28 */ short rc;
    /* 0x2a */ short pad;
    /* 0x2c */ float WaterLevel;
};
static_assert(sizeof(evPhysicsSwimData) == 0x30, "evPhysicsSwimData size mismatch");

struct evPhysicsDropOffData {
    /* 0x00 */ cdc::Vector3 probeDir;
    /* 0x10 */ float xOffset;
    /* 0x14 */ float yOffset;
    /* 0x18 */ float DropOffset;
    /* 0x1c */ float slipSlope;
    /* 0x20 */ float UpperOffset;
    /* 0x24 */ short data_set;
    /* 0x26 */ unsigned short flags;
    /* 0x28 */ int type;
    /* 0x2c */ int slope_slide;
    /* 0x30 */ cdc::Vector3 probePos;
    /* 0x40 */ cdc::Vector3 probeNormal;
    /* 0x50 */ cdc::Vector3 forward;
    /* 0x60 */ cdc::Vector3 left;
};
static_assert(sizeof(evPhysicsDropOffData) == 0x70, "evPhysicsDropOffData size mismatch");

struct evAnimationControllerDoneData {
    /* 0x00 */ Instance* instance;
    /* 0x04 */ int segment;
    /* 0x08 */ int type;
    /* 0x0c */ int data;
};
static_assert(sizeof(evAnimationControllerDoneData) == 0x10, "evAnimationControllerDoneData size mismatch");

struct evAnimationInstanceSwitchData {
    /* 0x00 */ Instance* instance;
    /* 0x04 */ int anim;
    /* 0x08 */ int frame;
    /* 0x0c */ int frames;
    /* 0x10 */ int mode;
};
static_assert(sizeof(evAnimationInstanceSwitchData) == 0x14, "evAnimationInstanceSwitchData size mismatch");

struct evModifiableStimulusData {
    /* 0x00 */ unsigned short stimulusEvent;
    /* 0x02 */ uint8_t pad02[2];
    /* 0x04 */ unsigned int stimulusFlags;
    /* 0x08 */ int magnitude;
};
static_assert(sizeof(evModifiableStimulusData) == 0x0c, "evModifiableStimulusData size mismatch");

struct evWaterLevelData {
    /* 0x00 */ int levelChangeType;
    /* 0x04 */ int levelChangeValue;
    /* 0x08 */ int levelDeltaPerSecond;
};
static_assert(sizeof(evWaterLevelData) == 0x0c, "evWaterLevelData size mismatch");

struct evWaterCurrentData {
    /* 0x00 */ short inflowMarker;
    /* 0x02 */ short outflowMarker;
    /* 0x04 */ int speed;
};
static_assert(sizeof(evWaterCurrentData) == 0x08, "evWaterCurrentData size mismatch");

struct evElectrificationData {
    /* 0x00 */ short electrification;
    /* 0x02 */ short duration;
};
static_assert(sizeof(evElectrificationData) == 0x04, "evElectrificationData size mismatch");

struct evObjectSoundData {
    /* 0x00 */ SoundInstanceData* soundInstance;
    /* 0x04 */ unsigned int sndNum;
    /* 0x08 */ int uniqueID;
};
static_assert(sizeof(evObjectSoundData) == 0x0c, "evObjectSoundData size mismatch");

struct evControlInitIdleData {
    /* 0x00 */ int mode;
    /* 0x04 */ int frame;
    /* 0x08 */ int frames;
};
static_assert(sizeof(evControlInitIdleData) == 0x0c, "evControlInitIdleData size mismatch");

struct evControlSaveDataData {
    /* 0x00 */ int length;
    /* 0x04 */ void* data;
};
static_assert(sizeof(evControlSaveDataData) == 0x08, "evControlSaveDataData size mismatch");

struct evActionPlayHostAnimationData {
    /* 0x00 */ Instance* instance;
    /* 0x04 */ Instance* host;
    /* 0x08 */ int newAnim;
    /* 0x0c */ int newFrame;
    /* 0x10 */ int frames;
    /* 0x14 */ float speed;
    /* 0x18 */ int mode;
    /* 0x1c */ bool mirror;
    /* 0x1d */ uint8_t pad1d[3];
};
static_assert(sizeof(evActionPlayHostAnimationData) == 0x20, "evActionPlayHostAnimationData size mismatch");

struct evCollideForceData {
    /* 0x00 */ Instance* sender;
    /* 0x04 */ int bSearch;
    /* 0x08 */ float searchAngleDelta;
    /* 0x0c */ float searchEnergy;
    /* 0x10 */ float searchThrowEnergy;
    /* 0x14 */ float searchElevationDelta;
    /* 0x18 */ float searchTop;
    /* 0x1c */ float searchBottom;
    /* 0x20 */ float searchWidth;
    /* 0x24 */ float throwEnergy;
    /* 0x28 */ float throwDir;
    /* 0x2c */ float throwAngle;
    /* 0x30 */ int attackID;
    /* 0x34 */ unsigned int throwType;
    /* 0x38 */ short bounceThrowEnergy;
    /* 0x3a */ short bounceThrowAngle;
    /* 0x3c */ int IsChargeMove;
    /* 0x40 */ int damageType;
};
static_assert(sizeof(evCollideForceData) == 0x44, "evCollideForceData size mismatch");

struct evObjectEngagementData {
    /* 0x00 */ Instance* instance;
    /* 0x04 */ unsigned int mask;
};
static_assert(sizeof(evObjectEngagementData) == 0x08, "evObjectEngagementData size mismatch");

struct evMonsterAttackWaveData {
    /* 0x00 */ unsigned int id;
    /* 0x04 */ int breakableID;
    /* 0x08 */ int spawnType;
    /* 0x0c */ int pmid;
};
static_assert(sizeof(evMonsterAttackWaveData) == 0x10, "evMonsterAttackWaveData size mismatch");

struct evObjectChuckableCollideData {
    /* 0x00 */ cdc::Vector3 normal;
    /* 0x10 */ cdc::Vector3 offset;
    /* 0x20 */ Instance* chuckable;
    /* 0x24 */ BaseInstance* hit;
    /* 0x28 */ int segment;
    /* 0x2c */ HSphere* sphere;
};
static_assert(sizeof(evObjectChuckableCollideData) == 0x30, "evObjectChuckableCollideData size mismatch");

struct evObjectChuckableThrowData {
    /* 0x00 */ cdc::Vector3 vTargetPos;
    /* 0x10 */ cdc::Vector3 vel;
    /* 0x20 */ Instance* thrower;
    /* 0x24 */ Instance* target;
    /* 0x28 */ int targetSegment;
    /* 0x2c */ float gravity;
    /* 0x30 */ float damage;
    /* 0x34 */ int damageType;
    /* 0x38 */ int range;
    /* 0x3c */ int zDelta;
    /* 0x40 */ int knockBackDist;
    /* 0x44 */ int knockBackFrames;
    /* 0x48 */ int trackTime;
    /* 0x4c */ float trackAccl;
    /* 0x50 */ short throwType;
    /* 0x52 */ short throwAngle;
    /* 0x54 */ short throwEnergy;
    /* 0x56 */ short noTrackTime;
    /* 0x58 */ Instance* hitAnimHost;
    /* 0x5c */ int hitAnim;
    /* 0x60 */ bool blVelFromOrientation;
    /* 0x61 */ uint8_t pad61[3];
    /* 0x64 */ float enemyToEnemyDamageMult;
    /* 0x68 */ int iweapon;
    /* 0x6c */ float lifetime;
    /* 0x70 */ float fSpeed;
    /* 0x74 */ short iLeadTargetID;
};
static_assert(sizeof(evObjectChuckableThrowData) == 0x80, "evObjectChuckableThrowData size mismatch");

struct evFlammableSpreadData {
    /* 0x00 */ cdc::Vector3 position;
    /* 0x10 */ Instance* sender;
    /* 0x14 */ float radius;
};
static_assert(sizeof(evFlammableSpreadData) == 0x20, "evFlammableSpreadData size mismatch");

struct evMonsterSetPieceData {
    /* 0x00 */ int command;
    /* 0x04 */ int param1;
    /* 0x08 */ int param2;
    /* 0x0c */ int param3;
};
static_assert(sizeof(evMonsterSetPieceData) == 0x10, "evMonsterSetPieceData size mismatch");

struct evEnemyPanicData {
    /* 0x00 */ Instance* sender;
    /* 0x04 */ Instance* hitter;
};
static_assert(sizeof(evEnemyPanicData) == 0x08, "evEnemyPanicData size mismatch");

struct evAnimationExData {
    /* 0x00 */ Instance* pInstance;
    /* 0x04 */ int iVAnimIndex;
    /* 0x08 */ signed char iAnimProcessor;
    /* 0x09 */ uint8_t pad09[3];
};
static_assert(sizeof(evAnimationExData) == 0x0c, "evAnimationExData size mismatch");

struct evEnemyCollideWithPlayerData {
    /* 0x00 */ Instance* victim;
    /* 0x04 */ Contact* contacts;
    /* 0x08 */ int numContacts;
};
static_assert(sizeof(evEnemyCollideWithPlayerData) == 0x0c, "evEnemyCollideWithPlayerData size mismatch");

struct evMonsterHitObjectData {
    /* 0x00 */ cdc::Vector3 normal;
    /* 0x10 */ cdc::Vector3 pos;
    /* 0x20 */ cdc::Vector3 velocity;
    /* 0x30 */ Instance* hit;
};
static_assert(sizeof(evMonsterHitObjectData) == 0x40, "evMonsterHitObjectData size mismatch");

struct evSenseTargetKilledData {
    /* 0x00 */ unsigned int uSenseType;
    /* 0x04 */ SenseTarget* pTarget;
};
static_assert(sizeof(evSenseTargetKilledData) == 0x08, "evSenseTargetKilledData size mismatch");

struct evObjectBulletStrikeData {
    /* 0x00 */ Instance* pHitInst;
    /* 0x04 */ uint8_t pad04[12];
    /* 0x10 */ cdc::Vector3 vHitPos;
};
static_assert(sizeof(evObjectBulletStrikeData) == 0x20, "evObjectBulletStrikeData size mismatch");

struct evObjectTargetMissedData {
    /* 0x00 */ Instance* pWeaponInst;
    /* 0x04 */ uint8_t pad04[12];
    /* 0x10 */ cdc::Vector3 vMissPos;
};
static_assert(sizeof(evObjectTargetMissedData) == 0x20, "evObjectTargetMissedData size mismatch");

struct evExternalForceData {
    /* 0x00 */ cdc::Vector3 vImpactPos;
    /* 0x10 */ cdc::Vector3 vImpulse;
    /* 0x20 */ cdc::Vector3 vForce;
    /* 0x30 */ cdc::Vector3 vTorque;
    /* 0x40 */ Instance* pInstSource;
    /* 0x44 */ BaseInstance* pAtom;
    /* 0x48 */ unsigned int forceType;
};
static_assert(sizeof(evExternalForceData) == 0x50, "evExternalForceData size mismatch");

// Circular scratch allocator & queue globals
extern signed char circBuf[32768]; // 0x010f0f30 (PDB: 0x010f3d30)
extern signed char* circWhere;     // 0x00f15a6c (PDB: 0x00f17da4)

void* CIRC_Alloc(int size);        // 0x00469420 (PDB: 0x0046add0)

// Message queue C API
void InitMessageQueue(MessageQueue* In);                                                       // 0x0046a560 (PDB: 0x0046bf10)
void PurgeMessageQueue(MessageQueue* In, unsigned int flags);                                  // 0x0046a5a0 (PDB: 0x0046bf50)
Message* DeMessageQueue(MessageQueue* In);                                                     // 0x0046a250 (PDB: 0x0046bc00)
void EnMessageQueue(MessageQueue* In, Message* msg, unsigned int flags);                       // 0x0046a360 (PDB: 0x0046bd10)
void EnMessageQueueData(MessageQueue* In, int ID, int Data, unsigned int flags);               // 0x0046a390 (PDB: 0x0046bd40)
void PurgeMessageQueueMessage(MessageQueue* In, int ID);                                       // 0x0046a3d0 (PDB: 0x0046bd80)

// Message payload builders
int SetContactNotifyData(Contact* contact, int numContacts);                                   // 0x00469460 (PDB: 0x0046b5c0)
int SetMonsterHitData(Instance* Sender, Instance* weapon, Instance* lastHit, float Power,
                      int knockBackDistance, int knockBackFrames, Instance* hitAnimHost,
                      int hitAnim, int attackType, int elementType, int attackID,
                      signed char priority, cdc::Vector3* hitloc, BaseInstance* atom,
                      signed char iHPrimID, int uniqueAnimIndex, DamageCategory damageCategory,
                      cdc::Vector3* attackPos, bool bHeadshot);                                // 0x004694b0 (PDB: 0x0046ae10)
int SetMarkerData(int markerid, int unitid, int radius, int pursueRadius);                     // 0x00469ad0 (PDB: 0x0046b770)
int SetMonsterGrabbedData(Instance* Sender, float damage, int anim, int grabType, int attackID,
                          short grabTime, signed char priority, unsigned char grabExitButtonPresses); // 0x004695b0 (PDB: 0x0046af10)
int SetMonsterAlarmData(evMonsterAlarmData* Ptr, Instance* sender, Instance* about,
                        cdc::Vector3* position, cdc::Vector3* sensePos, int type, BaseInstance* victim); // 0x00469620 (PDB: 0x0046af80)
int SetMonsterNoticeData(Instance* notice, int type);                                          // 0x00469460 (PDB: 0x0046b5c0)
int SetObjectData(float x, float y, int PathNumber, Instance* Force, int node);                // 0x00469680 (PDB: 0x0046afe0)
int SetObjectDataI(int x, int y, int PathNumber);                                              // 0x004696d0 (PDB: 0x0046b030)
int SetPositionData(float x, float y, float z);                                                // 0x00469bd0 (PDB: 0x0046b570)
int SetPositionDataV4f(cdc::Vector3* pos);                                                     // 0x00469720 (PDB: 0x0046b080)
int SetPositionAtData(Instance* instance, int index, int xoffset, int zoffset, int zdepth, float weight); // 0x00469770 (PDB: 0x0046b0d0)
int SetLookAtData(int markerid, int unitid, int radius, int timeouttime);                      // 0x004697d0 (PDB: 0x0046b130)
int SetPhysicsGravityData(float UpperOffset, float LowerOffset, float FarLowerOffset,
                          float x, float y, float z, float slope);                             // 0x00469890 (PDB: 0x0046b1f0)
int SetPhysicsEdgeData(evPhysicsEdgeData* in, int UpperOffset, int ForwardOffset, int AboveOffset,
                       int SideOffset, int x, int y, int z, cdc::Vector3* Normal1,
                       cdc::Vector3* Normal2, cdc::Vector3* Delta);                            // 0x00469900 (PDB: 0x0046b260)
int SetPhysicsSwimData(int CheckDepth, cdc::Vector3* iVelocity, int SwimDepth, int WadeDepth,
                       int TreadDepth, int DiveDepth);                                         // 0x004699c0 (PDB: 0x0046b320)
int SetPhysicsDropOffData(evPhysicsDropOffData* in, const cdc::Vector3& dir, float xOffset,
                          float yOffset, float DropOffset, float slipSlope, float UpperOffset); // 0x00469a40 (PDB: 0x0046b3a0)
int SetAnimationControllerDoneData(Instance* instance, int segment, int type, int data);       // 0x00469ad0 (PDB: 0x0046b770)
int EvtSetAnimationInstanceSwitchData(Instance* instance, EventAnimInfo* info);                // 0x00469b20 (PDB: 0x0046b430)
int SetModifiableStimulusData(unsigned short stimulus, unsigned int flags, int magnitude);     // 0x00469b70 (PDB: 0x0046b480)
int SetWaterLevelData(int method, int value, int rate);                                        // 0x00469bd0 (PDB: 0x0046b570)
int SetWaterCurrentData(int inflowMarker, int outflowMarker, int speed);                       // 0x00469c20 (PDB: 0x0046b4e0)
int SetElectrificationData(short electrification, short duration);                             // 0x00469c60 (PDB: 0x0046b520)
int SetObjectSoundData(SoundInstanceData* soundInstance, unsigned int sndNum, int uniqueID);   // 0x00469bd0 (PDB: 0x0046b570)
int SetControlInitIdleData(int mode, int frame, int frames);                                   // 0x00469bd0 (PDB: 0x0046b570)
int SetControlSaveDataData(int length, void* data);                                            // 0x00469460 (PDB: 0x0046b5c0)
int EvtSetActionPlayHostAnimationData(Instance* instance, Instance* host, EventAnimInfo* info); // 0x00469cb0 (PDB: 0x0046b610)
void GenericPlayHostAnimationData(evActionPlayHostAnimationData* data);                        // 0x00469d10 (PDB: 0x0046b670)
int SetCollideForceData(Instance* sender, float throwEnergy, float throwDir, float throwAngle,
                        int attackID, unsigned int throwType, short bounceThrowEnergy,
                        short bounceThrowAngle, int bSearch, float searchAngleDelta,
                        float searchEnergy, float searchThrowEnergy, float searchElevationDelta,
                        float searchTop, float searchBottom, float searchWidth,
                        int IsChargeMove, int damageType);                                     // 0x00469d60 (PDB: 0x0046b6c0)
int SetObjectEngagementData(Instance* instance, unsigned int mask);                            // 0x00469460 (PDB: 0x0046b5c0)
int SetMonsterAttackWaveData(unsigned int attackWave, int breakableID, int spawnType, int pmid); // 0x00469ad0 (PDB: 0x0046b770)
int SetObjectChuckableCollideData(Instance* chuckable, BaseInstance* hit, cdc::Vector3* normal,
                                  int segment, HSphere* sphere, cdc::Vector3* offset);         // 0x00469e10 (PDB: 0x0046b7c0)
int SetObjectChuckableThrowData(Instance* thrower, Instance* target, int targetSegment,
                                cdc::Vector3* velocity, float gravity, float damage, int range,
                                int zDelta, int knockBackDist, int knockBackFrames, int trackTime,
                                float trackAccl, short noTrackTime, short throwType,
                                short throwEnergy, short throwAngle, Instance* hitAnimHost,
                                int hitAnim, bool blVelFromOrientation,
                                float enemyToEnemyDamageMult, int iweapon);                    // 0x00469e90 (PDB: 0x0046b840)
int SetFlammableSpreadData(Instance* sender, cdc::Vector3* position, float radius);            // 0x00469f70 (PDB: 0x0046b920)
int SetMonsterSetPieceData(int command, int param1, int param2, int param3);                   // 0x00469ad0 (PDB: 0x0046b770)
int SetVectorData(const cdc::Vector& vectorIn);                                                // 0x0046a000 (PDB: 0x0046b9b0)
cdc::Vector& GetVectorData(unsigned int dataIn);                                               // 0x0046a050 (PDB: 0x0046ba00)
int SetEnemyPanicData(evEnemyPanicData* Ptr, Instance* sender, Instance* hitter);              // 0x0046a060 (PDB: 0x0046ba10)
int SetAnimationExData(Instance* pInstance, int iVAnimIndex, signed char iAnimProcessor);      // 0x0046a080 (PDB: 0x0046ba30)
int SetEnemyCollideWithPlayerData(Instance* victim, Contact* contacts, int numContacts);       // 0x00469bd0 (PDB: 0x0046b570)
int SetMonsterHitObjectData(Instance* hit, const cdc::Vector3& pos, const cdc::Vector3& normal); // 0x0046a0d0 (PDB: 0x0046ba80)
int SetSenseTargetKilledData(unsigned int uSenseType, SenseTarget* pTarget);                   // 0x00469460 (PDB: 0x0046b5c0)
int SetObjectBulletStrikeData(Instance* pHitInst, const cdc::Vector3& vHitPos);                // 0x0046a140 (PDB: 0x0046baf0)
int SetObjectTargetMissedData(Instance* pWeaponInst, const cdc::Vector3& vMissPos);            // 0x0046a140 (PDB: 0x0046baf0)
int SetExternalForceData(unsigned int forceType, Instance* pInstSource,
                         const cdc::Vector3* pvImpactPos, const cdc::Vector3* pvImpulse,
                         const cdc::Vector3* pvForce, const cdc::Vector3* pvTorque,
                         BaseInstance* pAtom);                                                 // 0x0046a420 (PDB: 0x0046bdd0)

#endif // GAME_STATE_H
