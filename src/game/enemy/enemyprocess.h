#pragma once

#include <cstddef>
#include <cstdint>

struct Instance;
class EnemyProcessList;

// Generic flag container used across game/enemy/ (size: 4 bytes when N <= 32)
template <typename EnumT, int NumBits>
struct EnemyFlags {
    uint32_t m_bits;

    EnemyFlags() : m_bits(0) {}
    explicit EnemyFlags(uint32_t bits) : m_bits(bits) {}

    void ClearAll() { m_bits = 0; }
    void FlagOn(EnumT flag) { m_bits |= (1u << static_cast<unsigned int>(flag)); }
    void FlagOff(EnumT flag) { m_bits &= ~(1u << static_cast<unsigned int>(flag)); }
    bool IsFlagOn(EnumT flag) const { return (m_bits & (1u << static_cast<unsigned int>(flag))) != 0; }
};

// PDB TI: 0x6e5b / size: 0x14 (20 bytes)
class EnemyProcess {
public:
    // PDB TI: 0x6e6d / size: 0x08 (8 bytes)
    struct EnemyProcessListHandle {
        unsigned int m_slot;        // 0x00
        EnemyProcessList* m_list;   // 0x04
    };

    EnemyProcessListHandle m_handle; // 0x04
    bool m_complete;                 // 0x0c
    uint8_t m_pad0d[3];              // 0x0d
    float m_cost;                    // 0x10

    EnemyProcess() : m_complete(false), m_cost(1.0f)
    {
        m_handle.m_slot = 0;
        m_handle.m_list = nullptr;
    }

    virtual void Update() = 0;
    virtual ~EnemyProcess();
};
static_assert(sizeof(EnemyProcess::EnemyProcessListHandle) == 0x08, "EnemyProcessListHandle size mismatch");
static_assert(sizeof(EnemyProcess) == 0x14, "EnemyProcess size mismatch");

// PDB TI: 0x7097 / size: 0x20c (524 bytes)
class EnemyProcessList {
public:
    enum EnemyProcessFlag {
        kDirty = 0,
        kWaitForComplete = 1,
    };

    static const int kMaxProcesses = 128;

    EnemyFlags<EnemyProcessFlag, 2> m_flags;    // 0x000
    EnemyProcess** m_currentProcess;            // 0x004
    EnemyProcess** m_endProcessList;            // 0x008
    EnemyProcess* m_processList[kMaxProcesses]; // 0x00c (512 bytes)

    EnemyProcessList();

    // 0x004bee20 (PDB: 0x004c0990)
    void Remove(EnemyProcess* proc);

    // 0x004bee40 (PDB: 0x004c09b0)
    void Update(float budget);

    // 0x004befe0 (PDB: 0x004c0b50)
    bool Add(EnemyProcess* proc);
};
static_assert(sizeof(EnemyProcessList) == 0x20c, "EnemyProcessList size mismatch");

// Process list indices for the 3 phases
enum EnemyProcessListType {
    kEnemyProcList_Main = 0,
    kEnemyProcList_Senses = 1,
    kEnemyProcList_Tactic = 3,
    kEnemyProcList_Behavior = 6,
    kEnemyProcList_Count = 8,
};

enum EnemyAfterAnimProcessListType {
    kEnemyAfterAnimProcList_ProxyAdjust = 0,
    kEnemyAfterAnimProcList_Count = 1,
};

enum EnemyAfterCollideProcessListType {
    kEnemyAfterCollideProcList_Routing = 1,
    kEnemyAfterCollideProcList_PosTracker = 2,
    kEnemyAfterCollideProcList_Count = 4,
};

// Public process list API (Original: game/enemy/enemyprocess.cpp)
void ENEMY_InitProcessLists();                                                                      // 0x004bf150 (PDB: 0x004c0cc0)
void ENEMY_UpdateProcessLists();                                                                    // 0x004bef50 (PDB: 0x004c0ac0)
void ENEMY_UpdateProcessListsAfterAnimation();                                                      // 0x004bef80 (PDB: 0x004c0af0)
void ENEMY_UpdateProcessListsAfterCollide();                                                        // 0x004befa0 (PDB: 0x004c0b10)
bool ENEMY_AddToProcessList(Instance* instance, EnemyProcess* proc, EnemyProcessListType list);                 // 0x004bf180 (PDB: 0x004c0cf0)
bool ENEMY_AddToProcessList(Instance* instance, EnemyProcess* proc, EnemyAfterAnimProcessListType list);        // 0x004bf1a0 (PDB: 0x004c0d10)
bool ENEMY_AddToProcessList(Instance* instance, EnemyProcess* proc, EnemyAfterCollideProcessListType list);     // 0x004bf1d0 (PDB: 0x004c0d40)
void ENEMY_RemoveProcessesCommon(Instance* instance);                                               // 0x004bf200 (PDB: 0x004c0d70)
void ENEMY_RemoveNonSenseProcesses(Instance* instance);                                             // 0x004bf2c0 (PDB: 0x004c0e30)
void ENEMY_RemoveProcesses(Instance* instance);                                                     // 0x004bf320 (PDB: 0x004c0e90)
void ENEMY_KillNonGroundingProcesses(Instance* instance);                                           // 0x004bf390 (PDB: 0x004c0f00)
void ENEMY_KillProcesses(Instance* instance);                                                       // 0x004bf400 (PDB: 0x004c0f70)
void ENEMY_RestoreProcesses(Instance* instance);                                                    // 0x004bf440 (PDB: 0x004c0fb0)
