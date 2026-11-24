#include "game/enemy/enemyapi.h"

#include "game/DialogueManager.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemydebug.h"
#include "game/enemy/enemyprocess.h"
#include "game/instance.h"
#include "game/obtable.h"
#include "game/state.h"

#include <cmath>
#include <cstdlib>

// Retail globals
extern Instance* s_playerInstance;      // 0x010e52bc
extern Instance* g_firstInstance;       // 0x010c59e4 (gameTrackerX.instanceList->first)
extern uint32_t g_uiDisplayFlags;       // 0x010e5370
extern float s_timeScale;               // 0x010e53d8
extern uint16_t g_musicEnemiesAware;    // 0x010e5410
extern uint16_t g_musicEnemiesCombat;   // 0x010e5412
extern uint16_t g_musicEnemiesAlive;    // 0x010e5414
extern float g_musicNearestEnemyDistSq; // 0x010e541c

// Retail one-hit-kill cheat toggle at 0x010fe060
bool g_enemyOneHitKill = false;

// External enemy subsystem hooks (decompiled in Batches 7-11)
extern void ENEMY_InitBehaviors();                                                      // 0x00494c30
extern void ENEMY_InitSenses();                                                         // 0x004beca0
extern void ENEMY_InitNav();                                                            // 0x004bc360
extern void ENEMY_InitUnitTrackers(StreamUnit* unit);                                   // 0x004bb020
extern void ENEMY_UninitUnitTrackers(StreamUnit* unit);                                 // 0x004b8c00
extern void ENEMY_RelocateUnitTrackers(StreamUnit* unit, const cdc::Vector3& offset);   // 0x004baff0
extern void ENEMY_UpdateStateSystem();                                                  // 0x004c59f0
extern void ENEMY_UpdateTrackers();                                                     // 0x004bb160
extern void ENEMY_UpdateNav();                                                          // 0x004bd120
extern void ENEMY_KillOutOfWorld(Instance* inst);                                       // 0x004b1920
extern unsigned int ENEMY_DispatchQuery(Instance* inst, void* queryData);               // 0x004b3f90
extern void ENEMY_DispatchMessage(Instance* inst, void* msgData);                       // 0x004b4e30
extern void ENEMY_SetupSeaSerpentExtra(Instance* inst);                                 // 0x004ca690
extern void ENEMY_CleanupSeaSerpentExtra(Instance* inst);                               // 0x004dbf40
extern void ENEMY_HandleMessageVehicleMan(Instance* inst, void* msg);                   // 0x004b6d50
extern void ENEMY_HandleMessageTurret(Instance* inst, void* msg);                       // 0x004b6db0
extern void ENEMY_HandleMessageForceMonster(Instance* inst, void* msg);                 // 0x004b75a0
extern unsigned int ENEMY_HandleQueryForceMonster(Instance* inst, void* q);             // 0x004b7690
extern void ENEMY_HandleMessageAnimal(Instance* inst, void* msg);                       // 0x004b7700
extern void ENEMY_HandleMessageSeaSerpent(Instance* inst, void* msg);                   // 0x004b7810
extern unsigned int ENEMY_HandleQuerySeaSerpent(Instance* inst, void* q);               // 0x004b7b80
extern void SRMUSIC_SetMusicVariable(int var, int value);                               // 0x005ca3c0
extern void MULTIBODY_AddHPrim(Instance* inst, void* hprim);                            // 0x00555050
extern void GEOM_SetCollisionGroup(void* geom, int group);                              // 0x00508800
extern void* COLLIDE_GetHitInfo(void* collideInfo, cdc::Vector3* outPoint);             // 0x00424e30
extern int INSTANCE_IsChildOf(Instance* inst, Instance* other);                         // 0x00455670
extern void INSTANCE_ClearHandle(InstanceHandle* handle, Instance* inst);               // 0x00455450
extern void* SetCollideInfoData(Instance* inst, const cdc::Vector3* a, const cdc::Vector3* b); // 0x0046a0d0
extern void* SetPositionData(const cdc::Vector3* pos);                                  // 0x00469720
extern void COLLIDE_MoveInstance(Instance* inst, const cdc::Vector3* delta);            // 0x004252b0

// External behavior tree / state singletons (Batch 9-11)
extern uint8_t g_btSoldier;                 // 0x010fe010
extern uint8_t g_btForceMonster;            // 0x010fe018
extern uint8_t g_btForceMonsterRedux;       // 0x010fe020
extern uint8_t g_btAnimal;                  // 0x010fe028
extern uint8_t g_btRutland;                 // 0x010fe030
extern uint8_t g_btSoldierMeatTurret;       // 0x010fe038
extern uint8_t g_btEnemyGeneric;            // 0x010fe040
extern uint8_t g_btSeaSerpent;              // 0x010fe048
extern uint8_t g_btTakamoto;                // 0x010fe050
extern EnemyState g_stateRagdoll;           // 0x010fe158
extern EnemyState g_stateMeleeAttack;       // 0x010fe1a8
extern EnemyState g_stateVehicleMan;        // 0x010fe5e8
extern EnemyState g_stateMountedTurret;     // 0x010fe668

namespace {

struct EnemyMsgPacket {
    uint32_t message;
    uint32_t data;
};

struct EnemySwitchDataHeader {
    const void* payload;
    int type;
};

struct EnemyRagdollTriggerData {
    cdc::Vector3 impulse;
    bool flag;
};

} // namespace

// 0x004926c0 (PDB: 0x004941d0)
AlignData::AlignData()
{
    m_offset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_otherInstance = nullptr;
    m_otherJoint = -1;
    m_joint = -1;
    m_angleOffset = 0.0f;
    m_angleSnap = 6.2831854820251465f; // 2*pi
}

// 0x00492730 (PDB: 0x00494240)
EnemyTime EnemyTime::operator+(unsigned int ticks) const
{
    EnemyTime res = *this;
    res.AddTime(ticks);
    return res;
}

// 0x00492780 (PDB: 0x00494270)
Instance* EnemyGrounding::GetInstanceOffsetInstance()
{
    return m_offInst.Get();
}

// 0x004927a0 (PDB: 0x00494290)
EnemyBehaviorControl::~EnemyBehaviorControl()
{
    std::free(m_treeData);
}

// 0x004927f0 (PDB: 0x004942e0)
void EnemyCombat::ClearCombatStepData()
{
    m_stepPos = cdc::Vector3::Make(1.0e30f, 1.0e30f, 1.0e30f, 0.0f);
    m_stepRightDist = 0.0f;
    m_stepLeftDist = 0.0f;
    m_stepPosIdx = -1;
    m_stepPosUnit = 0;
}

// 0x00492860 (PDB: 0x00494350)
void EnemyCombat::ClearAttackAllowed()
{
    for (int i = 0; i < 16; ++i) {
        m_attackLastCheck[i] = g_enemyCurrentTime;
        m_attackInVVLastCheck[i] = g_enemyCurrentTime;
    }
}

// 0x004928a0 (PDB: 0x00494390)
void EnemyExtraData::Destroy()
{
    void* ptr = nullptr;
    switch (m_extraDataType) {
    case 0:
        ptr = GetForceMonsterData();
        break;
    case 1:
        ptr = GetSeaSerpentData();
        break;
    case 2:
        ptr = GetForceMonsterReduxData();
        break;
    case 3:
        ptr = GetTrainingDummyData();
        break;
    default:
        break;
    }
    if (ptr) {
        std::free(ptr);
    }
    m_extraData = nullptr;
    m_extraDataType = -1;
}

// 0x004928e0 (PDB: 0x004943f0)
EnemySense::~EnemySense()
{
}

// 0x00492d40 (PDB: 0x00494880)
EnemySensesControl::~EnemySensesControl()
{
}

// 0x00493880 (PDB: 0x004953c0)
EnemyRouting::EnemyRouting(Instance* inst)
{
    m_complete = true;
    m_cost = 1.0f;
    m_ldirOld = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_isBlocked = false;
    m_flags.ClearAll();
    m_oldAngle = 3.402823466e+38f;
    m_timeSinceNoFrontProbe = 3.402823466e+38f;
    m_travelDir = 0;
    m_instance = inst;
    ENEMY_AddToProcessList(inst, this, kEnemyAfterCollideProcList_Routing);

    m_plPath.m_index = 0;
    m_plPath.m_pathlength = 0;
    ClearPath();

    m_routeID = 0;
    cdc::Matrix rotMat;
    rotMat.Build_XYZOrder(inst->rotation);
    const cdc::Vector3 forward = rotMat * cdc::Vector3::Make(0.0f, -1.0f, 0.0f, 0.0f);
    for (int i = 0; i < 15; ++i) {
        m_ldirHistory[i] = forward;
    }
}

// 0x004939d0 (PDB: 0x00495510)
EnemyCombat::EnemyCombat(Instance* /*inst*/)
{
    m_badMovePosIsInst.ClearAll();
    m_numBadMovePos = 0;
    m_lastBadMovePosListNotFullTime = g_enemyCurrentTime;
    ClearLastMovePos();

    m_numMovePosLimits = 0;
    m_numPlaneMovePosLimits = 0;
    m_numRunAndGunPos = 0;
    m_runAndGunIdx = 0;

    m_lastCombatMoveInstance = nullptr;
    m_lastCombatMoveInstanceID = 0;
    m_lastCombatMoveCoverPointIdx = -1;
    m_lastCombatMoveCoverPointUnit = 0;

    m_currCombatMoveInstance = nullptr;
    m_currCombatMoveInstanceID = 0;
    m_currCombatMoveCoverPointIdx = -1;
    m_currCombatMoveCoverPointUnit = 0;

    ClearCombatStepData();
    ClearAttackAllowed();

    m_needToPanicRun = false;
    m_shouldFlee = false;
    m_panicSender = nullptr;
    m_obPanicData = nullptr;
    m_droppedGrenadePanic = false;
    m_shouldMoveToCover = false;
    m_shouldFlank = false;
    m_flankIfLost = false;
    m_requireFlankSuccessfulCompletion = false;
    m_obFlankData = nullptr;
    m_shouldCrouch = false;
    m_obCrouchData = nullptr;
    m_shouldMelee = false;
    m_meleeType = 0;
    m_obMeleeData = nullptr;
    m_meleeNeedsSight = true;
    m_shouldClose = false;
    m_isProne = false;
    m_lastAttackType = 16;

    INSTANCE_ClearHandle(&m_grenade, nullptr);
    INSTANCE_ClearHandle(&m_thrownGrenade, nullptr);
    INSTANCE_ClearHandle(&m_threat, nullptr);

    m_needsToThrowBackGrenade = false;
    m_waitForMeleeExpireTime = g_enemyCurrentTime;
    m_waitForGrappledCounterExpireTime = g_enemyCurrentTime;
    m_grappleCounterIsBlock = false;
    m_waitForMeleeCounterExpireTime = g_enemyCurrentTime;
    m_meleeCounterAttackTarget = nullptr;
    m_obCounterAttackData = nullptr;
    m_slapstickTarget = nullptr;
    m_needsToBePulled = false;
    m_puller = nullptr;
    m_needsToRush = false;
    m_needsToMoveAway = false;
    m_shouldHeal = false;
    m_obMoveAttackData[0] = nullptr;
    m_obMoveAttackData[1] = nullptr;
    m_obMoveAttackData[2] = nullptr;
    m_frenzyRushCheckTime = g_enemyCurrentTime;
}

// 0x00493d20 (PDB: 0x00495860)
EnemyData::EnemyData(Instance* inst)
    : m_weapon(inst)
    , m_altWeapon(inst)
    , m_altDropWeapon(inst)
    , m_healthPack(inst)
    , m_firstThings(inst)
    , m_proxyAdjust(inst)
    , m_sensesControl(inst)
    , m_sensesPositionUpdate(inst)
    , m_animControl(inst)
    , m_grounding(inst)
    , m_behaviorControl(inst)
    , m_stateControl(inst)
    , m_cdcNavigation(inst)
    , m_pNavigation(&m_cdcNavigation)
    , m_routing(inst)
    , m_combat(inst)
    , m_posTracker(inst)
    , m_patrolPath(inst)
    , m_fireTeam(inst)
    , m_tacticTracker(inst)
{
}

// 0x00492d90 (PDB: 0x004948d0)
EnemyData::~EnemyData()
{
}

// 0x00492900 (PDB: 0x00494410)
void ENEMY_SwitchState(Instance* inst, EnemyState* state, const void* data)
{
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    EnemySwitchDataHeader hdr;
    hdr.payload = data;
    hdr.type = 12;
    ed->m_stateControl.SwitchState(inst, state, &hdr);
}

// 0x00492940 (PDB: 0x00494450)
void ENEMY_SwitchState(Instance* inst, int slot, EnemyState* state)
{
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    ed->m_stateControl.SwitchStatePriority(inst, slot, state, 0);
}

// 0x00492970 (PDB: 0x00494480)
bool ENEMY_InState(Instance* inst, int slot, EnemyState* state)
{
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    return ed->m_stateControl.m_currentState[slot] == state;
}

// 0x004929a0 (PDB: 0x004944b0)
void ENEMY_SetupHPrims(Instance* inst)
{
    if (!inst->hModelList) {
        return;
    }
    struct HPrimEntry {
        uint8_t flags0;
        uint8_t flags1;
        uint8_t type;
        uint8_t seg;
        uint8_t* data;
    };
    struct HModelEntry {
        HPrimEntry* hprims;
        int numHPrims;
        uint32_t pad[2];
    };
    const auto* hm = reinterpret_cast<const HModelEntry*>(inst->hModelList) + inst->currentBaseModel;
    HPrimEntry* hp = hm->hprims;
    for (int i = 0; i < hm->numHPrims; ++i, ++hp) {
        if (hp->type == 1) {
            const uint8_t sub = hp->data[2];
            if (sub == 9 || sub == 7 || sub == 4) {
                MULTIBODY_AddHPrim(inst, hp);
            } else {
                hp->flags1 &= 0xb5u;
            }
        }
    }
}

// 0x00492a00 (PDB: 0x00494510)
void ENEMY_SetupSeaSerpentHPrims(Instance* inst)
{
    if (!inst->hModelList) {
        return;
    }
    struct HPrimEntry {
        uint8_t flags0;
        uint8_t flags1;
        uint8_t type;
        uint8_t seg;
        uint8_t* data;
    };
    struct HModelEntry {
        HPrimEntry* hprims;
        int numHPrims;
        uint32_t pad[2];
    };
    const auto* hm = reinterpret_cast<const HModelEntry*>(inst->hModelList) + inst->currentBaseModel;
    HPrimEntry* hp = hm->hprims;
    for (int i = 0; i < hm->numHPrims; ++i, ++hp) {
        if (hp->type == 1 && hp->data[2] == 4) {
            MULTIBODY_AddHPrim(inst, hp);
        } else {
            hp->flags1 &= 0xb5u;
        }
    }
}

// 0x00492a60 (PDB: 0x00494570)
void ENEMY_SetupHPrimsVehicleMan(Instance* inst)
{
    if (!inst->hModelList) {
        return;
    }
    struct HPrimEntry {
        uint8_t flags0;
        uint8_t flags1;
        uint8_t type;
        uint8_t seg;
        uint8_t* data;
    };
    struct HModelEntry {
        HPrimEntry* hprims;
        int numHPrims;
        uint32_t pad[2];
    };
    const auto* hm = reinterpret_cast<const HModelEntry*>(inst->hModelList) + inst->currentBaseModel;
    HPrimEntry* hp = hm->hprims;
    for (int i = 0; i < hm->numHPrims; ++i, ++hp) {
        if (hp->type == 1) {
            const uint8_t sub = hp->data[2];
            if (sub == 9 || sub == 7 || sub == 4) {
                MULTIBODY_AddHPrim(inst, hp);
            } else {
                hp->flags1 &= 0xb5u;
                if (hp->seg == 1) {
                    hp->flags0 &= 0xfeu;
                }
            }
        }
    }
}

// 0x00492ae0 (PDB: 0x004945f0)
void ENEMY_InitGeoms(Instance* inst)
{
    if (!inst->animatedGeoms) {
        return;
    }
    struct PhysCompView {
        void* geoms[40];
        int numGeoms; // +0xa0
    };
    const auto* pc = reinterpret_cast<const PhysCompView*>(inst->animatedGeoms);
    for (int i = 0; i < pc->numGeoms; ++i) {
        GEOM_SetCollisionGroup(pc->geoms[i], 10);
    }
}

// 0x00492b20 (PDB: 0x00494630)
void EnemyProcessFunc(Instance* inst, GameTracker* gameTracker)
{
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    if (!ed) {
        return;
    }

    if (inst->position.z < -100000.0f) {
        ENEMY_KillOutOfWorld(inst);
    }

    ed->m_stateControl.m_stateUpdateProcess.Update();
    ed->m_stateControl.m_stateExecuteProcess.Update();

    if (gameTracker && (reinterpret_cast<const uint8_t*>(gameTracker)[0x18] & 0x40u)) {
        ENEMY_CheatPrintXY(inst, nullptr, 0, 0, "%8.2f", static_cast<double>(ed->m_health.m_hitPoints));
    }
}

// 0x00492b90 (PDB: 0x004946a0)
unsigned int EnemyQueryFunc(Instance* inst, unsigned int query)
{
    if (!inst->extraData) {
        return 0;
    }
    unsigned int q = query;
    return ENEMY_DispatchQuery(inst, &q);
}

// 0x00492bc0 (PDB: 0x004946d0)
void EnemyMessageFunc(Instance* inst, unsigned int message, unsigned int data)
{
    if (!inst->extraData) {
        return;
    }
    EnemyMsgPacket pkt;
    pkt.message = message;
    pkt.data = data;
    ENEMY_DispatchMessage(inst, &pkt);
}

// 0x00492c00 (PDB: 0x00494710)
void ENEMY_InitSystem()
{
    ENEMY_InitBehaviors();
    ENEMY_InitSenses();
    ENEMY_InitNav();
    ENEMY_InitProcessLists();
    ENEMY_InitFireTeams();
    ENEMY_InitBarksObjectTracker();
    ENEMY_InitDropObjectTracker();
}

// 0x00492c30 (PDB: 0x00494740)
void ENEMY_InitSystemForUnit(StreamUnit* unit)
{
    ENEMY_InitUnitTrackers(unit);
}

// 0x00492c40 (PDB: 0x00494750)
void ENEMY_UninitSystemForUnit(StreamUnit* unit)
{
    ENEMY_UninitUnitTrackers(unit);
}

// 0x00492c50 (PDB: 0x00494760)
void ENEMY_RelocateCoordsForSystem(StreamUnit* unit, const cdc::Vector3& offset)
{
    ENEMY_RelocateUnitTrackers(unit, offset);
}

// 0x00492c60 (PDB: 0x00494770)
void ENEMY_UpdateSystem()
{
    ENEMY_UpdateStateSystem();
    ENEMY_UpdateTrackers();
    ENEMY_UpdateProcessLists();
    ENEMY_UpdateNav();
}

// 0x00492c80 (PDB: 0x00494790)
void ENEMY_UpdateSystemAfterAnimation()
{
    ENEMY_UpdateProcessListsAfterAnimation();
}

// 0x00492c90 (PDB: 0x004947a0)
void ENEMY_ResetSystem()
{
    ENEMY_ResetGlobalTime();
}

// 0x00492ca0 (PDB: 0x004947b0)
void* ENEMY_SetPuppetGoalData(int a, int b, int c, int d)
{
    int* data = static_cast<int*>(CIRC_Alloc(16));
    data[0] = a;
    data[1] = b;
    data[2] = c;
    data[3] = d;
    return data;
}

// 0x00492cd0 (PDB: 0x004947e0)
void ENEMY_ToggleOneHitKill()
{
    g_enemyOneHitKill = !g_enemyOneHitKill;
}

// 0x00492f30 (PDB: 0x00494a70)
void EnemyCollideFunc(Instance* inst, GameTracker* /*gameTracker*/)
{
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    if (!ed) {
        return;
    }

    struct CollideInfoView {
        uint8_t pad00[0x32];
        uint8_t type0;      // +0x32
        int8_t type1;       // +0x33
        uint8_t* prim0;     // +0x34
        uint8_t* prim1;     // +0x38
        Instance* inst0;    // +0x3c
        Instance* inst1;    // +0x40
        void* hitData;      // +0x44
    };
    const auto* ci = reinterpret_cast<const CollideInfoView*>(inst->collideInfo);
    if (!ci || ci->type0 != 1) {
        return;
    }

    if (ci->prim0[2] == 9) {
        if (ci->type1 == 1 && ci->prim1[2] == 8 && ed->m_stateControl.m_currentState[0] == &g_stateMeleeAttack) {
            INSTANCE_Post(ci->inst1, 0, 0);
        }
        return;
    }

    if (ci->type1 == 5) {
        Instance* other = ci->inst1;
        cdc::Vector3 hitPt;
        if (COLLIDE_GetHitInfo(inst->collideInfo, &hitPt)) {
            Instance* owner = (other->iflags & 0x400000) ? other->LinkParent : other;
            cdc::Vector3 otherPos = other->position;
            EnemyMsgPacket pkt;
            pkt.message = 0x1000008u;
            pkt.data = reinterpret_cast<uint32_t>(SetCollideInfoData(owner, &otherPos, &hitPt));
            ENEMY_DispatchMessage(inst, &pkt);
        } else {
            EnemyMsgPacket pkt;
            pkt.message = 0x1000008u;
            pkt.data = 0;
            ENEMY_DispatchMessage(inst, &pkt);
        }
    } else if (ci->type1 != 1 || ci->prim1[2] == 9) {
        return;
    }

    Instance* other = ci->inst1;
    if (!other || !other->body || !ci->hitData) {
        return;
    }
    if (INSTANCE_IsChildOf(inst, ci->inst0) || INSTANCE_IsChildOf(inst, ci->inst1)) {
        return;
    }
    Instance* offInst = ed->m_grounding.GetInstanceOffsetInstance();
    if (!offInst || other == offInst) {
        return;
    }

    // Ragdoll knockback check when struck by high-momentum rigid body
    // (velocity > 50.0f && velocity * mass > 1000.0f -> switch to g_stateRagdoll)
    EnemyRagdollTriggerData rag;
    rag.impulse = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    rag.flag = true;
    ENEMY_SwitchState(inst, &g_stateRagdoll, &rag);
}

// 0x004932c0 (PDB: 0x00494e00)
void EnemyAdditionalCollideFunc(Instance* inst, GameTracker* /*gameTracker*/)
{
    if (inst->multibodyRagdoll) {
        return;
    }

    if (inst->characterProxy && !inst->LinkParent) {
        // Apply horizontal/3D displacement delta from characterProxy and notify collision
        EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
        const auto* moveData = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectMoveData(ed->m_objectDataControl.m_objectData));
        cdc::Vector3 delta = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        if (moveData && moveData[0x18] == 0) {
            delta.z = 0.0f;
        }
        if (!delta.IsZero3()) {
            inst->position = inst->position + delta;
            if (!ed->m_grounding.m_handle.m_list) {
                COLLIDE_MoveInstance(inst, &delta);
                for (Instance* child = inst->LinkChild; child; child = child->LinkSibling) {
                    COLLIDE_MoveInstance(child, &delta);
                }
            }
        }
    }

    // ForceMonsterRedux transparency interpolation when type == 7
    if (inst->data && *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(inst->data) + 8) == 7) {
        EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
        auto* fmr = reinterpret_cast<uint8_t*>(ed->m_extraData.GetForceMonsterReduxData());
        if (fmr) {
            const EnemyTime& startTime = *reinterpret_cast<const EnemyTime*>(fmr + 0x10);
            const unsigned int dur = *reinterpret_cast<const unsigned int*>(fmr + 0x18);
            const float fromAlpha = *reinterpret_cast<const float*>(fmr + 0x1c);
            const float toAlpha = (fmr[0x21] != 0) ? 1.0f : 0.0f;
            const EnemyTime endTime = startTime + dur;
            const float ratio = g_enemyCurrentTime.ParamBetween(startTime, endTime);
            const float alpha = fromAlpha + (toAlpha - fromAlpha) * ratio;

            Instance* hpInst = ed->m_healthPack.m_healthPackInstance;
            if (hpInst) {
                hpInst->fadeValue = alpha;
                if (inst->iflags & 0x800) {
                    hpInst->iflags |= 0x800;
                } else {
                    hpInst->iflags &= ~0x800;
                }
                hpInst->fadeType = 0;
            }
        }
    }
}

// 0x004936a0 (PDB: 0x004951e0)
void ENEMY_UpdateMusicVarsForEnemy(Instance* inst)
{
    if ((inst->iflags & 0x800) || INSTANCE_Query(inst, 0xaa) != 0) {
        return;
    }

    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    ++g_musicEnemiesAlive;

    if (!(g_uiDisplayFlags & 0x00004000u) && !ed->m_flags.IsFlagOn(0)) {
        EnemySense* sense = ed->m_sensesControl.FindSense(s_playerInstance);
        if (sense) {
            if (sense->m_flags.IsFlagOn(0)) {
                ++g_musicEnemiesAware;
            }
            if (sense->m_flags.IsFlagOn(6)) {
                ++g_musicEnemiesCombat;
            }
        }
    }

    const float dx = inst->position.x - s_playerInstance->position.x;
    const float dy = inst->position.y - s_playerInstance->position.y;
    const float distSq = dx * dx + dy * dy;
    if (distSq < g_musicNearestEnemyDistSq) {
        g_musicNearestEnemyDistSq = distSq;
    }
}

// 0x00493790 (PDB: 0x004952d0)
void ENEMY_UpdateMusicVars()
{
    g_musicEnemiesAlive = 0;
    g_musicEnemiesAware = 0;
    g_musicEnemiesCombat = 0;
    g_musicNearestEnemyDistSq = 1.0e12f; // 0x5368d4a5

    for (Instance* inst = g_firstInstance; inst; inst = inst->next) {
        if (inst->object && (inst->object->oflags2 & 0x100000)) {
            ENEMY_UpdateMusicVarsForEnemy(inst);
        }
    }

    SRMUSIC_SetMusicVariable(0x32, g_musicEnemiesAlive);
    SRMUSIC_SetMusicVariable(0x33, g_musicEnemiesAware);
    SRMUSIC_SetMusicVariable(0x37, g_musicEnemiesCombat);

    int distVar = 255;
    if (g_musicNearestEnemyDistSq < 1664640000.0f) { // (40800)^2
        distVar = static_cast<int>(std::sqrt(g_musicNearestEnemyDistSq) * 0.00625f);
    }
    SRMUSIC_SetMusicVariable(0x34, distVar);
}

// 0x00493850 (PDB: 0x00495390)
void ENEMY_UpdateSystemAfterCollide()
{
    ENEMY_UpdateProcessListsAfterCollide();
    ENEMY_UpdateMusicVars();
    g_enemyCurrentTime.UpdateTime(s_timeScale);
    g_enemyRealTime.UpdateTime(s_timeScale);
}

// 0x00494030 (PDB: 0x00495b70)
void EnemyInitFunc(Instance* inst, GameTracker* /*gameTracker*/)
{
    if (inst->iflags & 0x20000) {
        // Destroy / uninit path
        EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
        if (ed) {
            if (ed->m_messageControl.m_handlerFunc) {
                EnemyMsgPacket pkt;
                pkt.message = 0x2000009u;
                pkt.data = 0;
                ed->m_messageControl.m_handlerFunc(inst, &pkt);
            }
            if (inst->data && *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(inst->data) + 8) == 1) {
                ENEMY_CleanupSeaSerpentExtra(inst);
            }
            ed->m_weapon.Drop(true);
            ed->m_altWeapon.Drop(true);
            ed->m_altDropWeapon.Drop(true);
            ed->m_healthPack.Drop(true);
            ed->m_barksData.Remove();
            ed->m_posTracker.Remove(inst);
            ed->m_behaviorControl.Shutdown();
            ed->m_attackWave.RemoveFromAttackWave(inst);
            ed->m_fireTeam.RemoveFromTeam();
            ed->m_animControl.Cleanup(inst);

            if (inst->data) {
                const auto* dlgProp = *reinterpret_cast<const Dialogue::DialogueProp* const*>(
                    reinterpret_cast<const uint8_t*>(inst->data) + 0x14);
                if (dlgProp) {
                    Dialogue::theDialogueManager.removeDialogue(inst);
                }
            }

            if (!ed->m_flags.IsFlagOn(2) && ed->m_flags.IsFlagOn(1) && s_playerInstance) {
                INSTANCE_Post(s_playerInstance, 0x100006a, 0);
            }

            ed->m_animControl.StopAnim(inst, true);
            ed->m_animControl.ResetControllers(inst);
            ENEMY_RemoveCharacterProxy(inst);
            ed->m_extraData.Destroy();
        }

        EnemyData* toDelete = static_cast<EnemyData*>(inst->extraData);
        if (toDelete) {
            delete toDelete;
        }
        return;
    }

    // Init path
    inst->iflags |= 0x10000;
    inst->iflags2 |= 0x108;
    inst->extraData = nullptr;

    if (!ENEMY_CheckEnemyObjectData(inst)) {
        return;
    }

    EnemyData* ed = new EnemyData(inst);
    if (!ed) {
        return;
    }
    inst->extraData = ed;

    ed->m_objectDataControl.SetInitialObjectData(inst);
    ed->m_sensesControl.Init(inst);

    const uint8_t* instData = reinterpret_cast<const uint8_t*>(inst->data);
    const int enemyType = *reinterpret_cast<const int*>(instData + 8);

    bool isVehicleMan = false;
    bool isTurret = false;
    bool useRagdoll = true;
    bool useNormalHPrims = true;
    bool useGrounding = true;

    switch (enemyType) {
    case 1: // SeaSerpent
        ed->m_extraData.CreateSeaSerpentData();
        ed->m_behaviorControl.SetBehaviorTree(&g_btSeaSerpent);
        ENEMY_SetupSeaSerpentExtra(inst);
        ed->m_grounding.m_flags.FlagOn(4);
        ed->m_grounding.m_flags.FlagOff(0);
        useRagdoll = false;
        useGrounding = false;
        ed->m_animControl.m_flags.FlagOn(6);
        break;
    case 3: // ForceMonster
        ed->m_extraData.CreateForceMonsterData();
        ed->m_behaviorControl.SetBehaviorTree(&g_btForceMonster);
        inst->iflags2 |= 0x80;
        ed->m_animControl.m_flags.FlagOn(6);
        break;
    case 4: // Animal
        ed->m_behaviorControl.SetBehaviorTree(&g_btAnimal);
        ed->m_animControl.m_flags.FlagOn(6);
        break;
    case 5: // Rutland
        ed->m_behaviorControl.SetBehaviorTree(&g_btRutland);
        ed->m_animControl.m_flags.FlagOn(6);
        break;
    case 6: // Generic
        ed->m_behaviorControl.SetBehaviorTree(&g_btEnemyGeneric);
        ed->m_animControl.m_flags.FlagOn(6);
        break;
    case 7: // ForceMonsterRedux
        ed->m_extraData.CreateForceMonsterReduxData();
        ed->m_behaviorControl.SetBehaviorTree(&g_btForceMonsterRedux);
        inst->iflags2 |= 0x80;
        ed->m_animControl.m_flags.FlagOn(6);
        break;
    case 8: // Takamoto / TrainingDummy
        ed->m_extraData.CreateTrainingDummyData();
        ed->m_grounding.m_flags.FlagOn(5);
        ed->m_behaviorControl.SetBehaviorTree(&g_btTakamoto);
        ed->m_animControl.m_flags.FlagOn(6);
        break;
    default: {
        const int age = ed->m_objectDataControl.m_age;
        if (age == 9) { // VehicleMan
            inst->iflags2 |= 0x80;
            ed->m_stateControl.m_flags[0].FlagOn(0);
            ENEMY_SwitchState(inst, 0, &g_stateVehicleMan);
            ed->m_animControl.m_flags.FlagOff(6);
            isVehicleMan = true;
            useNormalHPrims = false;
            useGrounding = false;
        } else if (age == 12) { // MountedTurret
            ed->m_grounding.m_flags.FlagOn(4);
            ed->m_grounding.m_flags.FlagOff(0);
            inst->iflags2 |= 0x80;
            ed->m_stateControl.m_flags[0].FlagOn(0);
            ENEMY_SwitchState(inst, 0, &g_stateMountedTurret);
            isTurret = true;
            useNormalHPrims = false;
            useGrounding = false;
            ed->m_animControl.m_flags.FlagOn(6);
        } else if (age == 10 || age == 11) { // SoldierMeatTurret
            useRagdoll = false;
            inst->iflags2 |= 0x80;
            ed->m_behaviorControl.SetBehaviorTree(&g_btSoldierMeatTurret);
            ed->m_animControl.m_flags.FlagOff(6);
        } else { // Soldier
            inst->iflags2 &= ~0x80;
            ed->m_behaviorControl.SetBehaviorTree(&g_btSoldier);
            ed->m_animControl.m_flags.FlagOff(6);
        }
        break;
    }
    }

    if (isTurret) {
        ed->m_messageControl.m_handlerFunc = ENEMY_HandleMessageTurret;
        ed->m_messageControl.SetDefaultQuery();
    } else if (isVehicleMan) {
        ed->m_messageControl.m_handlerFunc = ENEMY_HandleMessageVehicleMan;
        ed->m_messageControl.SetDefaultQuery();
    } else if (enemyType == 7) {
        ed->m_messageControl.m_handlerFunc = ENEMY_HandleMessageForceMonster;
        ed->m_messageControl.m_queryFunc = ENEMY_HandleQueryForceMonster;
        const auto* fmData = static_cast<const uint8_t*>(
            EnemyObjectDataControl::GetEnemyObjectForceMonsterData(ed->m_objectDataControl.m_objectData));
        if (fmData) {
            const int16_t hp = *reinterpret_cast<const int16_t*>(fmData + 0x1a);
            ed->m_health.m_hitPoints = static_cast<float>(hp) - 0.5f;
        }
    } else if (enemyType == 4) {
        ed->m_messageControl.m_handlerFunc = ENEMY_HandleMessageAnimal;
        ed->m_messageControl.SetDefaultQuery();
    } else if (enemyType == 1) {
        ed->m_messageControl.m_handlerFunc = ENEMY_HandleMessageSeaSerpent;
        ed->m_messageControl.m_queryFunc = ENEMY_HandleQuerySeaSerpent;
        ed->m_health.m_hitPoints = 3.5f;
    } else {
        ed->m_messageControl.SetDefaultHandler();
        ed->m_messageControl.SetDefaultQuery();
    }

    if (useGrounding) {
        ed->m_grounding.InitGrounding();
    } else {
        ed->m_flags.FlagOn(17);
    }

    if (useRagdoll) {
        ENEMY_InitCharacterProxy(inst);
    } else {
        ed->m_flags.FlagOn(14);
    }

    ENEMY_InitGeoms(inst);
    if (useNormalHPrims) {
        if (enemyType == 1) {
            ENEMY_SetupSeaSerpentHPrims(inst);
        } else {
            ENEMY_SetupHPrims(inst);
        }
    } else {
        ENEMY_SetupHPrimsVehicleMan(inst);
    }

    const auto* weapData = static_cast<const uint8_t*>(
        EnemyObjectDataControl::GetEnemyObjectWeaponData(ed->m_objectDataControl.m_objectData));
    if (weapData) {
        const float dropImpulse = *reinterpret_cast<const float*>(weapData + 0x0c);
        const uint16_t mainObjID = *reinterpret_cast<const uint16_t*>(weapData + 0x02);
        ed->m_weapon.Init(mainObjID, weapData[0x08], dropImpulse);

        const uint16_t altObjID = *reinterpret_cast<const uint16_t*>(weapData + 0x04);
        if (altObjID != 0) {
            ed->m_altWeapon.Init(altObjID, weapData[0x09], dropImpulse);
        }

        const uint16_t dropObjID = *reinterpret_cast<const uint16_t*>(weapData + 0x06);
        if (dropObjID != 0) {
            ed->m_altDropWeapon.Init(dropObjID, weapData[0x0a], dropImpulse);
        }
    } else {
        ed->m_weapon.m_weaponObjectID = -1;
    }

    ed->m_healthPack.Init(false);
    ed->m_posTracker.Create(inst);
    ed->m_animControl.Init(inst);

    const auto* dlgProp = *reinterpret_cast<const Dialogue::DialogueProp* const*>(instData + 0x14);
    if (dlgProp) {
        Dialogue::theDialogueManager.addDialogue(inst, dlgProp);
    }
}
