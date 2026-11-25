#ifndef GAME_ENEMY_ENEMYSTATE_H
#define GAME_ENEMY_ENEMYSTATE_H

#include <cstddef>
#include <cstdint>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemymessage.h"

struct Instance;

enum StateSwitchPriority : int {
    kStateSwitchPriority_Invalid = -1,
    kStateSwitchPriority_None = 0,
    kStateSwitchPriority_Low = 1,
    kStateSwitchPriority_Normal = 2,
    kStateSwitchPriority_High = 3,
    kStateSwitchPriority_Critical = 4,
    kStateSwitchPriority_Force = 5
};

struct EnemyStateSwitchData {
    void* m_data;
    int m_type;

    EnemyStateSwitchData() : m_data(nullptr), m_type(0) {}
    EnemyStateSwitchData(void* data, int type) : m_data(data), m_type(type) {}
};

// PDB TI: 0x786e / size: 0x10 (16 bytes)
class EnemyState {
public:
    StateSwitchPriority m_defaultPriority;  // 0x04
    int m_stateDataType;                    // 0x08
    int m_switchDataType;                   // 0x0c

    explicit EnemyState(
        StateSwitchPriority prio = kStateSwitchPriority_Normal,
        int stateDataType = 0,
        int switchDataType = 0)
        : m_defaultPriority(prio)
        , m_stateDataType(stateDataType)
        , m_switchDataType(switchDataType)
    {}

    virtual void Entry(Instance* inst, int slot, EnemyState* prevState, const EnemyStateSwitchData* switchData);
    virtual void BeforeAnimationProcess(Instance* inst, int slot);
    virtual void Process(Instance* inst, int slot);
    virtual bool Handler(Instance* inst, int slot, EnemyMessage msg);
    virtual bool Query(unsigned int* outResult, Instance* inst, int slot, EnemyQuery query);
    virtual void Exit(Instance* inst, int slot, EnemyState* nextState, const EnemyStateSwitchData* switchData);
    virtual StateSwitchPriority SwitchPriority(Instance* inst, int slot, EnemyState* nextState, const EnemyStateSwitchData* switchData);
    virtual StateSwitchPriority MyPriority(Instance* inst, int slot);
    virtual bool ValidAdditionalState(Instance* inst, int slot);
};
static_assert(sizeof(EnemyState) == 0x10, "EnemyState size mismatch");

// Concrete state declarations (115 states in StateList; behaviors implemented in enemystateb.cpp)
#define DECLARE_ENEMY_STATE_CLASS(Name) \
    class EnemyState_##Name : public EnemyState { \
    public: \
        EnemyState_##Name() : EnemyState() {} \
    }; \
    static_assert(sizeof(EnemyState_##Name) == 0x10, "EnemyState_" #Name " size mismatch")

DECLARE_ENEMY_STATE_CLASS(HJPHackSpawnRun);
DECLARE_ENEMY_STATE_CLASS(HJPHackStandIdle);
DECLARE_ENEMY_STATE_CLASS(Idle);
DECLARE_ENEMY_STATE_CLASS(NonCombatIdle);
DECLARE_ENEMY_STATE_CLASS(Animation);
DECLARE_ENEMY_STATE_CLASS(HostAnimation);
DECLARE_ENEMY_STATE_CLASS(Fall);
DECLARE_ENEMY_STATE_CLASS(Splat);
DECLARE_ENEMY_STATE_CLASS(Land);
DECLARE_ENEMY_STATE_CLASS(Getup);
DECLARE_ENEMY_STATE_CLASS(Hit);
DECLARE_ENEMY_STATE_CLASS(GrappledCounter);
DECLARE_ENEMY_STATE_CLASS(GrappledTugged);
DECLARE_ENEMY_STATE_CLASS(Death);
DECLARE_ENEMY_STATE_CLASS(LandDeath);
DECLARE_ENEMY_STATE_CLASS(Fade);
DECLARE_ENEMY_STATE_CLASS(Attack);
DECLARE_ENEMY_STATE_CLASS(AttackTurn);
DECLARE_ENEMY_STATE_CLASS(MeleeAttack);
DECLARE_ENEMY_STATE_CLASS(Fire);
DECLARE_ENEMY_STATE_CLASS(Reload);
DECLARE_ENEMY_STATE_CLASS(MoveMeleeAttack);
DECLARE_ENEMY_STATE_CLASS(FinishAttack);
DECLARE_ENEMY_STATE_CLASS(MoveAttack);
DECLARE_ENEMY_STATE_CLASS(MoveFire);
DECLARE_ENEMY_STATE_CLASS(FinishMoveAttack);
DECLARE_ENEMY_STATE_CLASS(MoveHit);
DECLARE_ENEMY_STATE_CLASS(Puppet);
DECLARE_ENEMY_STATE_CLASS(CombatIdle);
DECLARE_ENEMY_STATE_CLASS(SweepIdle);
DECLARE_ENEMY_STATE_CLASS(SweepIdleTurn);
DECLARE_ENEMY_STATE_CLASS(MoveNav);
DECLARE_ENEMY_STATE_CLASS(MoveIdle);
DECLARE_ENEMY_STATE_CLASS(MoveTurn);
DECLARE_ENEMY_STATE_CLASS(StepToPosition);
DECLARE_ENEMY_STATE_CLASS(MoveToPosition);
DECLARE_ENEMY_STATE_CLASS(PanicIdle);
DECLARE_ENEMY_STATE_CLASS(PanicTurn);
DECLARE_ENEMY_STATE_CLASS(PanicBackup);
DECLARE_ENEMY_STATE_CLASS(PanicDive);
DECLARE_ENEMY_STATE_CLASS(Sidestep);
DECLARE_ENEMY_STATE_CLASS(Block);
DECLARE_ENEMY_STATE_CLASS(StationaryGunAttach);
DECLARE_ENEMY_STATE_CLASS(StationaryGun);
DECLARE_ENEMY_STATE_CLASS(StationaryGunDetach);
DECLARE_ENEMY_STATE_CLASS(JumpDownStart);
DECLARE_ENEMY_STATE_CLASS(JumpDownFall);
DECLARE_ENEMY_STATE_CLASS(JumpDownLand);
DECLARE_ENEMY_STATE_CLASS(MoveAdjust);
DECLARE_ENEMY_STATE_CLASS(MoveHalt);
DECLARE_ENEMY_STATE_CLASS(CombatStep);
DECLARE_ENEMY_STATE_CLASS(CombatStepIdle);
DECLARE_ENEMY_STATE_CLASS(CombatStepTurn);
DECLARE_ENEMY_STATE_CLASS(CombatStepBack);
DECLARE_ENEMY_STATE_CLASS(CombatRollSide);
DECLARE_ENEMY_STATE_CLASS(StanceChange);
DECLARE_ENEMY_STATE_CLASS(StandToCrouch);
DECLARE_ENEMY_STATE_CLASS(Crouch);
DECLARE_ENEMY_STATE_CLASS(CrouchToStand);
DECLARE_ENEMY_STATE_CLASS(ScoopGrenade);
DECLARE_ENEMY_STATE_CLASS(WaitForMeleeHit);
DECLARE_ENEMY_STATE_CLASS(WaitForMeleeCounter);
DECLARE_ENEMY_STATE_CLASS(WaitForGrappledCounter);
DECLARE_ENEMY_STATE_CLASS(Pulled);
DECLARE_ENEMY_STATE_CLASS(Pushed);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterTeleportOut);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterTeleportIn);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterElectrocuted);
DECLARE_ENEMY_STATE_CLASS(SSIdleNoAttack);
DECLARE_ENEMY_STATE_CLASS(SSIdle);
DECLARE_ENEMY_STATE_CLASS(SSIdleTurn);
DECLARE_ENEMY_STATE_CLASS(SSSubmerge);
DECLARE_ENEMY_STATE_CLASS(SSSurface);
DECLARE_ENEMY_STATE_CLASS(SSAttackWarning);
DECLARE_ENEMY_STATE_CLASS(SSTargetedStrike);
DECLARE_ENEMY_STATE_CLASS(SSSweepStrike);
DECLARE_ENEMY_STATE_CLASS(SSInvestigateStart);
DECLARE_ENEMY_STATE_CLASS(SSInvestigateAbort);
DECLARE_ENEMY_STATE_CLASS(SSInvestigateLoop);
DECLARE_ENEMY_STATE_CLASS(SSInvestigateEnd);
DECLARE_ENEMY_STATE_CLASS(SSHurt);
DECLARE_ENEMY_STATE_CLASS(SSBreak);
DECLARE_ENEMY_STATE_CLASS(SSSubmergeDead);
DECLARE_ENEMY_STATE_CLASS(SSDead);
DECLARE_ENEMY_STATE_CLASS(SSStickySpit);
DECLARE_ENEMY_STATE_CLASS(SSIKRamp);
DECLARE_ENEMY_STATE_CLASS(BikerIdle);
DECLARE_ENEMY_STATE_CLASS(BikerHit);
DECLARE_ENEMY_STATE_CLASS(BikerAttack);
DECLARE_ENEMY_STATE_CLASS(BikerAttackTurn);
DECLARE_ENEMY_STATE_CLASS(BikerFinishAttack);
DECLARE_ENEMY_STATE_CLASS(BikerFire);
DECLARE_ENEMY_STATE_CLASS(BikerReload);
DECLARE_ENEMY_STATE_CLASS(DrownDeath);
DECLARE_ENEMY_STATE_CLASS(JeepDriverIdle);
DECLARE_ENEMY_STATE_CLASS(JeepDriverHit);
DECLARE_ENEMY_STATE_CLASS(JeepDriverAttack);
DECLARE_ENEMY_STATE_CLASS(JeepDriverAttackTurn);
DECLARE_ENEMY_STATE_CLASS(JeepDriverFinishAttack);
DECLARE_ENEMY_STATE_CLASS(JeepDriverFire);
DECLARE_ENEMY_STATE_CLASS(JeepDriverReload);
DECLARE_ENEMY_STATE_CLASS(PatrolTurn);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterReduxHit);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterReduxBubbleStart);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterReduxBubble);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterReduxRecover);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterReduxBubbleHit);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterReduxBubbleDeathHit);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterReduxBubbleDeathCollapse);
DECLARE_ENEMY_STATE_CLASS(ForceMonsterReduxDead);
DECLARE_ENEMY_STATE_CLASS(DeferredInstantDie);
DECLARE_ENEMY_STATE_CLASS(JumpUpStart);
DECLARE_ENEMY_STATE_CLASS(JumpUpLoop);
DECLARE_ENEMY_STATE_CLASS(JumpUpLand);
DECLARE_ENEMY_STATE_CLASS(RutlandHeal);

#undef DECLARE_ENEMY_STATE_CLASS

// PDB TI: 0x9da8 / size: 0x730 (1840 bytes)
struct StateList {
    EnemyState_HJPHackSpawnRun m_HJPHackSpawnRun;                       // 0x000
    EnemyState_HJPHackStandIdle m_HJPHackStandIdle;                     // 0x010
    EnemyState_Idle m_Idle;                                             // 0x020
    EnemyState_NonCombatIdle m_NonCombatIdle;                           // 0x030
    EnemyState_Animation m_Animation;                                   // 0x040
    EnemyState_HostAnimation m_HostAnimation;                           // 0x050
    EnemyState_Fall m_Fall;                                             // 0x060
    EnemyState_Splat m_Splat;                                           // 0x070
    EnemyState_Land m_Land;                                             // 0x080
    EnemyState_Getup m_Getup;                                           // 0x090
    EnemyState_Hit m_Hit;                                               // 0x0a0
    EnemyState_GrappledCounter m_GrappledCounter;                       // 0x0b0
    EnemyState_GrappledTugged m_GrappledTugged;                         // 0x0c0
    EnemyState_Death m_Death;                                           // 0x0d0
    EnemyState_LandDeath m_LandDeath;                                   // 0x0e0
    EnemyState_Fade m_Fade;                                             // 0x0f0
    EnemyState_Attack m_Attack;                                         // 0x100
    EnemyState_AttackTurn m_AttackTurn;                                 // 0x110
    EnemyState_MeleeAttack m_MeleeAttack;                               // 0x120
    EnemyState_Fire m_Fire;                                             // 0x130
    EnemyState_Reload m_Reload;                                         // 0x140
    EnemyState_MoveMeleeAttack m_MoveMeleeAttack;                       // 0x150
    EnemyState_FinishAttack m_FinishAttack;                             // 0x160
    EnemyState_MoveAttack m_MoveAttack;                                 // 0x170
    EnemyState_MoveFire m_MoveFire;                                     // 0x180
    EnemyState_FinishMoveAttack m_FinishMoveAttack;                     // 0x190
    EnemyState_MoveHit m_MoveHit;                                       // 0x1a0
    EnemyState_Puppet m_Puppet;                                         // 0x1b0
    EnemyState_CombatIdle m_CombatIdle;                                 // 0x1c0
    EnemyState_SweepIdle m_SweepIdle;                                   // 0x1d0
    EnemyState_SweepIdleTurn m_SweepIdleTurn;                           // 0x1e0
    EnemyState_MoveNav m_MoveNav;                                       // 0x1f0
    EnemyState_MoveIdle m_MoveIdle;                                     // 0x200
    EnemyState_MoveTurn m_MoveTurn;                                     // 0x210
    EnemyState_StepToPosition m_StepToPosition;                         // 0x220
    EnemyState_MoveToPosition m_MoveToPosition;                         // 0x230
    EnemyState_PanicIdle m_PanicIdle;                                   // 0x240
    EnemyState_PanicTurn m_PanicTurn;                                   // 0x250
    EnemyState_PanicBackup m_PanicBackup;                               // 0x260
    EnemyState_PanicDive m_PanicDive;                                   // 0x270
    EnemyState_Sidestep m_Sidestep;                                     // 0x280
    EnemyState_Block m_Block;                                           // 0x290
    EnemyState_StationaryGunAttach m_StationaryGunAttach;               // 0x2a0
    EnemyState_StationaryGun m_StationaryGun;                           // 0x2b0
    EnemyState_StationaryGunDetach m_StationaryGunDetach;               // 0x2c0
    EnemyState_JumpDownStart m_JumpDownStart;                           // 0x2d0
    EnemyState_JumpDownFall m_JumpDownFall;                             // 0x2e0
    EnemyState_JumpDownLand m_JumpDownLand;                             // 0x2f0
    EnemyState_MoveAdjust m_MoveAdjust;                                 // 0x300
    EnemyState_MoveHalt m_MoveHalt;                                     // 0x310
    EnemyState_CombatStep m_CombatStep;                                 // 0x320
    EnemyState_CombatStepIdle m_CombatStepIdle;                         // 0x330
    EnemyState_CombatStepTurn m_CombatStepTurn;                         // 0x340
    EnemyState_CombatStepBack m_CombatStepBack;                         // 0x350
    EnemyState_CombatRollSide m_CombatRollSide;                         // 0x360
    EnemyState_StanceChange m_StanceChange;                             // 0x370
    EnemyState_StandToCrouch m_StandToCrouch;                           // 0x380
    EnemyState_Crouch m_Crouch;                                         // 0x390
    EnemyState_CrouchToStand m_CrouchToStand;                           // 0x3a0
    EnemyState_ScoopGrenade m_ScoopGrenade;                             // 0x3b0
    EnemyState_WaitForMeleeHit m_WaitForMeleeHit;                       // 0x3c0
    EnemyState_WaitForMeleeCounter m_WaitForMeleeCounter;               // 0x3d0
    EnemyState_WaitForGrappledCounter m_WaitForGrappledCounter;         // 0x3e0
    EnemyState_Pulled m_Pulled;                                         // 0x3f0
    EnemyState_Pushed m_Pushed;                                         // 0x400
    EnemyState_ForceMonsterTeleportOut m_ForceMonsterTeleportOut;       // 0x410
    EnemyState_ForceMonsterTeleportIn m_ForceMonsterTeleportIn;         // 0x420
    EnemyState_ForceMonsterElectrocuted m_ForceMonsterElectrocuted;     // 0x430
    EnemyState_SSIdleNoAttack m_SSIdleNoAttack;                         // 0x440
    EnemyState_SSIdle m_SSIdle;                                         // 0x450
    EnemyState_SSIdleTurn m_SSIdleTurn;                                 // 0x460
    EnemyState_SSSubmerge m_SSSubmerge;                                 // 0x470
    EnemyState_SSSurface m_SSSurface;                                   // 0x480
    EnemyState_SSAttackWarning m_SSAttackWarning;                       // 0x490
    EnemyState_SSTargetedStrike m_SSTargetedStrike;                     // 0x4a0
    EnemyState_SSSweepStrike m_SSSweepStrike;                           // 0x4b0
    EnemyState_SSInvestigateStart m_SSInvestigateStart;                 // 0x4c0
    EnemyState_SSInvestigateAbort m_SSInvestigateAbort;                 // 0x4d0
    EnemyState_SSInvestigateLoop m_SSInvestigateLoop;                   // 0x4e0
    EnemyState_SSInvestigateEnd m_SSInvestigateEnd;                     // 0x4f0
    EnemyState_SSHurt m_SSHurt;                                         // 0x500
    EnemyState_SSBreak m_SSBreak;                                       // 0x510
    EnemyState_SSSubmergeDead m_SSSubmergeDead;                         // 0x520
    EnemyState_SSDead m_SSDead;                                         // 0x530
    EnemyState_SSStickySpit m_SSStickySpit;                             // 0x540
    EnemyState_SSIKRamp m_SSIKRamp;                                     // 0x550
    EnemyState_BikerIdle m_BikerIdle;                                   // 0x560
    EnemyState_BikerHit m_BikerHit;                                     // 0x570
    EnemyState_BikerAttack m_BikerAttack;                               // 0x580
    EnemyState_BikerAttackTurn m_BikerAttackTurn;                       // 0x590
    EnemyState_BikerFinishAttack m_BikerFinishAttack;                   // 0x5a0
    EnemyState_BikerFire m_BikerFire;                                   // 0x5b0
    EnemyState_BikerReload m_BikerReload;                               // 0x5c0
    EnemyState_DrownDeath m_DrownDeath;                                 // 0x5d0
    EnemyState_JeepDriverIdle m_JeepDriverIdle;                         // 0x5e0
    EnemyState_JeepDriverHit m_JeepDriverHit;                           // 0x5f0
    EnemyState_JeepDriverAttack m_JeepDriverAttack;                     // 0x600
    EnemyState_JeepDriverAttackTurn m_JeepDriverAttackTurn;             // 0x610
    EnemyState_JeepDriverFinishAttack m_JeepDriverFinishAttack;         // 0x620
    EnemyState_JeepDriverFire m_JeepDriverFire;                         // 0x630
    EnemyState_JeepDriverReload m_JeepDriverReload;                     // 0x640
    EnemyState_PatrolTurn m_PatrolTurn;                                 // 0x650
    EnemyState_ForceMonsterReduxHit m_ForceMonsterReduxHit;             // 0x660
    EnemyState_ForceMonsterReduxBubbleStart m_ForceMonsterReduxBubbleStart; // 0x670
    EnemyState_ForceMonsterReduxBubble m_ForceMonsterReduxBubble;       // 0x680
    EnemyState_ForceMonsterReduxRecover m_ForceMonsterReduxRecover;     // 0x690
    EnemyState_ForceMonsterReduxBubbleHit m_ForceMonsterReduxBubbleHit; // 0x6a0
    EnemyState_ForceMonsterReduxBubbleDeathHit m_ForceMonsterReduxBubbleDeathHit; // 0x6b0
    EnemyState_ForceMonsterReduxBubbleDeathCollapse m_ForceMonsterReduxBubbleDeathCollapse; // 0x6c0
    EnemyState_ForceMonsterReduxDead m_ForceMonsterReduxDead;           // 0x6d0
    EnemyState_DeferredInstantDie m_DeferredInstantDie;                 // 0x6e0
    EnemyState_JumpUpStart m_JumpUpStart;                               // 0x6f0
    EnemyState_JumpUpLoop m_JumpUpLoop;                                 // 0x700
    EnemyState_JumpUpLand m_JumpUpLand;                                 // 0x710
    EnemyState_RutlandHeal m_RutlandHeal;                               // 0x720

    StateList(); // 0x004c2d20 (PDB: 0x004c4870)
};
static_assert(sizeof(StateList) == 0x730, "StateList size mismatch");

extern StateList g_enemyStateList;

#endif // GAME_ENEMY_ENEMYSTATE_H
