#ifndef GAME_ENEMY_ENEMYBEHAVIORC_H
#define GAME_ENEMY_ENEMYBEHAVIORC_H

#include "game/enemy/enemybehavior.h"

class EnemyBehaviorTree_Soldier : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004a9520 (PDB: 0x004ab0c0)
};

class EnemyBehaviorTree_ForceMonster : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004a98f0 (PDB: 0x004ab490)
};

class EnemyBehaviorTree_ForceMonsterRedux : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004a9a50 (PDB: 0x004ab5f0)
};

class EnemyBehaviorTree_Takamoto : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004a9b00 (PDB: 0x004ab6a0)
};

class EnemyBehaviorTree_Animal : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004a9e70 (PDB: 0x004aba10)
};

class EnemyBehaviorTree_SoldierMeatTurret : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004a97e0 (PDB: 0x004ab380)
};

class EnemyBehaviorTree_Rutland : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004a9c90 (PDB: 0x004ab830)
};

class EnemyBehaviorTree_SeaSerpent : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004aa040 (PDB: 0x004abbe0)
};

class EnemyBehaviorTree_TrainingDummy : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004aa0b0 (PDB: 0x004abc50)
};

class EnemyBehaviorTree_HackMove : public EnemyBehaviorTree {
public:
    void DefineTree() override; // 0x004aa0f0 (PDB: 0x004abc90)
};

// PDB TI: 0xb98a / size: 0x50 (80 bytes)
struct BehaviorTreeList {
    EnemyBehaviorTree_Soldier m_Soldier;                        // 0x00
    EnemyBehaviorTree_ForceMonster m_ForceMonster;              // 0x08
    EnemyBehaviorTree_ForceMonsterRedux m_ForceMonsterRedux;    // 0x10
    EnemyBehaviorTree_Takamoto m_Takamoto;                      // 0x18
    EnemyBehaviorTree_Animal m_Animal;                          // 0x20
    EnemyBehaviorTree_SoldierMeatTurret m_SoldierMeatTurret;    // 0x28
    EnemyBehaviorTree_Rutland m_Rutland;                        // 0x30
    EnemyBehaviorTree_SeaSerpent m_SeaSerpent;                  // 0x38
    EnemyBehaviorTree_TrainingDummy m_TrainingDummy;            // 0x40
    EnemyBehaviorTree_HackMove m_HackMove;                      // 0x48

    BehaviorTreeList(); // 0x004aa120 (PDB: 0x004abcc0)
};
static_assert(sizeof(BehaviorTreeList) == 0x50, "BehaviorTreeList size mismatch");

extern BehaviorTreeList g_behaviorTreeList;

#endif // GAME_ENEMY_ENEMYBEHAVIORC_H
