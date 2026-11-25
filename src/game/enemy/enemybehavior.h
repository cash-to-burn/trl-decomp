#ifndef GAME_ENEMY_ENEMYBEHAVIOR_H
#define GAME_ENEMY_ENEMYBEHAVIOR_H

#include <cstddef>
#include <cstdint>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemymessage.h"

struct Instance;

struct EnemyBehaviorTag {
    int m_count;
    int m_types[8];
};

// PDB TI: 0x77d6 / size: 0x14 (20 bytes)
class EnemyBehavior {
public:
    static const int kMaxChildren = 32;

    int m_type;                     // 0x04
    EnemyBehavior* m_nextSibling;   // 0x08
    EnemyBehavior* m_firstChild;    // 0x0c
    EnemyBehavior* m_parent;        // 0x10

    EnemyBehavior()
        : m_type(0)
        , m_nextSibling(nullptr)
        , m_firstChild(nullptr)
        , m_parent(nullptr)
    {}

    virtual void* GetBehaviorData();                                                                // +0x00
    virtual void Init(Instance* inst);                                                              // +0x04
    virtual int Priority(Instance* inst);                                                           // +0x08
    virtual bool ShouldExecute(Instance* inst);                                                     // +0x0c
    virtual void DefaultAction(Instance* inst);                                                     // +0x10
    virtual int PriorityContinue(Instance* inst);                                                   // +0x14
    virtual bool ShouldExecuteContinue(Instance* inst);                                             // +0x18
    virtual void DefaultActionContinue(Instance* inst);                                             // +0x1c
    virtual void EntryAction(Instance* inst, EnemyBehavior* prevBehavior, bool fromParent);         // +0x20
    virtual bool ExitAction(Instance* inst, EnemyBehavior* nextBehavior, bool toParent, bool interrupted, EnemyBehavior* target); // +0x24
    virtual int ChildBehaviors(Instance* inst, EnemyBehavior* outChildren[]);                       // +0x28
    virtual bool HandleMessage(Instance* inst, EnemyMessage msg);                                   // +0x2c
    virtual void RelocateCoords(const cdc::Vector3& offset);                                        // +0x30

    int GatherAndSortChildBehaviors(Instance* inst, EnemyBehavior* outChildren[], bool outContinuing[], bool allowContinue); // 0x00494a00 (PDB: 0x00496540)
    void ExecuteMessage(Instance* inst, EnemyMessage msg);                                          // 0x00494bc0 (PDB: 0x00496700)
    void ExecuteRelocateCoords(const cdc::Vector3& offset);                                         // 0x00494c00 (PDB: 0x00496740)
    EnemyBehavior* ExecuteChildren(Instance* inst, bool allowContinue);                             // 0x004954a0 (PDB: 0x00496fe0)
};
static_assert(sizeof(EnemyBehavior) == 0x14, "EnemyBehavior size mismatch");

// PDB TI: 0x79b5 / size: 0x08 (8 bytes)
class EnemyBehaviorTree {
public:
    EnemyBehaviorControl* m_control; // 0x04

    EnemyBehaviorTree() : m_control(nullptr) {}
    virtual void DefineTree() = 0;
};
static_assert(sizeof(EnemyBehaviorTree) == 0x08, "EnemyBehaviorTree size mismatch");

// Behavior factory registration hooks (populated by enemybehaviorb.cpp in Batch 10)
typedef EnemyBehavior* (*EnemyBehaviorCtorFn)(void* mem);
typedef void (*EnemyBehaviorDtorFn)(EnemyBehavior* obj);

void ENEMY_RegisterBehaviorFactory(int type, size_t size, EnemyBehaviorCtorFn ctor, EnemyBehaviorDtorFn dtor);

#endif // GAME_ENEMY_ENEMYBEHAVIOR_H
