#include "game/enemy/enemyprocess.h"

#include "game/instance.h"

#include <cstring>

// Forward hooks into EnemySensesControl and EnemyGrounding (decompiled in Batch 7)
extern void EnemySensesControl_RemoveSensesFromProcessLists(void* sensesControl); // 0x004c03a0
extern void EnemyGrounding_AddToProcessList(void* grounding);                     // 0x004bb950

namespace {

// Size: 0x1ad0 (6864 bytes)
struct EnemyProcesses {
    EnemyProcessList m_mainLists[8];            // 0x0000 (8 * 0x20c = 0x1060)
    float m_mainBudgets[8];                     // 0x1060 (0x20)
    EnemyProcessList m_afterAnimLists[1];       // 0x1080 (0x20c)
    float m_afterAnimBudgets[1];                // 0x128c (0x04)
    EnemyProcessList m_afterCollideLists[4];    // 0x1290 (4 * 0x20c = 0x830)
    float m_afterCollideBudgets[4];             // 0x1ac0 (0x10)

    // 0x004bf040 (PDB: 0x004c0bb0)
    EnemyProcesses()
    {
        static const float kUnlimited = 1.0e15f; // 0x58635fa9
        m_mainBudgets[0] = kUnlimited;
        m_mainBudgets[1] = 1.0f;
        m_mainBudgets[2] = 6.0f;
        m_mainBudgets[3] = 6.0f;
        m_mainBudgets[4] = 3.0f;
        m_mainBudgets[5] = 1.0f;
        m_mainBudgets[6] = 3.0f;
        m_mainBudgets[7] = 1.0f;

        m_afterAnimBudgets[0] = kUnlimited;

        m_afterCollideBudgets[0] = kUnlimited;
        m_afterCollideBudgets[1] = 1.0f;
        m_afterCollideBudgets[2] = kUnlimited;
        m_afterCollideBudgets[3] = 1.0f;

        m_mainLists[4].m_flags.FlagOn(EnemyProcessList::kWaitForComplete);
        m_mainLists[5].m_flags.FlagOn(EnemyProcessList::kWaitForComplete);
    }
};
static_assert(sizeof(EnemyProcesses) == 0x1ad0, "EnemyProcesses size mismatch");

// Retail global pointer at 0x010fe080
EnemyProcesses* s_enemyProcesses = nullptr;

inline EnemyProcess* EnemyDataProcAt(void* enemyData, size_t offset)
{
    return reinterpret_cast<EnemyProcess*>(reinterpret_cast<uint8_t*>(enemyData) + offset);
}

inline void RemoveProcessIfRegistered(EnemyProcess* proc)
{
    if (proc->m_handle.m_list) {
        proc->m_handle.m_list->Remove(proc);
    }
}

} // namespace

// 0x004928e0 (PDB: 0x004943f0)
EnemyProcess::~EnemyProcess()
{
    RemoveProcessIfRegistered(this);
}

EnemyProcessList::EnemyProcessList()
    : m_flags(0)
    , m_currentProcess(m_processList)
    , m_endProcessList(m_processList)
{
    std::memset(m_processList, 0, sizeof(m_processList));
}

// 0x004bee20 (PDB: 0x004c0990)
void EnemyProcessList::Remove(EnemyProcess* proc)
{
    if (proc->m_handle.m_list == this) {
        m_processList[proc->m_handle.m_slot] = nullptr;
        proc->m_handle.m_list = nullptr;
        m_flags.FlagOn(kDirty);
    }
}

// 0x004bee40 (PDB: 0x004c09b0)
void EnemyProcessList::Update(float budget)
{
    if (m_flags.IsFlagOn(kDirty)) {
        // Find the next non-null process starting from m_currentProcess
        EnemyProcess* resumeProc = nullptr;
        EnemyProcess** scan = m_currentProcess;
        do {
            if (scan >= m_endProcessList) {
                scan = m_processList;
            } else if (*scan != nullptr) {
                resumeProc = *scan;
                break;
            } else {
                ++scan;
            }
        } while (scan != m_currentProcess);

        // Compact non-null entries
        EnemyProcess** dst = m_processList;
        for (EnemyProcess** src = m_processList; src < m_endProcessList; ++src) {
            EnemyProcess* p = *src;
            if (p != nullptr) {
                *dst = p;
                p->m_handle.m_slot = static_cast<unsigned int>(dst - m_processList);
                ++dst;
            }
        }
        m_endProcessList = dst;
        m_currentProcess = m_processList;

        if (resumeProc) {
            for (EnemyProcess** it = m_processList; it < m_endProcessList; ++it) {
                if (*it == resumeProc) {
                    m_currentProcess = it;
                    break;
                }
            }
        }

        m_flags.FlagOff(kDirty);
    }

    EnemyProcess** startPos = m_currentProcess;
    do {
        if (m_currentProcess >= m_endProcessList) {
            m_currentProcess = m_processList;
        } else {
            EnemyProcess* proc = *m_currentProcess;
            if (proc) {
                proc->Update();
                budget -= proc->m_cost;
            }
            if (!m_flags.IsFlagOn(kWaitForComplete) || (proc && proc->m_complete)) {
                ++m_currentProcess;
            }
        }
    } while (budget > 0.0f && m_currentProcess != startPos);
}

// 0x004befe0 (PDB: 0x004c0b50)
bool EnemyProcessList::Add(EnemyProcess* proc)
{
    if (m_endProcessList >= m_processList + kMaxProcesses) {
        return false;
    }

    if (proc->m_handle.m_list) {
        proc->m_handle.m_list->Remove(proc);
    }

    *m_endProcessList = proc;
    proc->m_handle.m_list = this;
    proc->m_handle.m_slot = static_cast<unsigned int>(m_endProcessList - m_processList);
    ++m_endProcessList;
    return true;
}

// 0x004bef50 (PDB: 0x004c0ac0)
void ENEMY_UpdateProcessLists()
{
    for (int i = 0; i < 8; ++i) {
        s_enemyProcesses->m_mainLists[i].Update(s_enemyProcesses->m_mainBudgets[i]);
    }
}

// 0x004bef80 (PDB: 0x004c0af0)
void ENEMY_UpdateProcessListsAfterAnimation()
{
    s_enemyProcesses->m_afterAnimLists[0].Update(s_enemyProcesses->m_afterAnimBudgets[0]);
}

// 0x004befa0 (PDB: 0x004c0b10)
void ENEMY_UpdateProcessListsAfterCollide()
{
    for (int i = 0; i < 4; ++i) {
        s_enemyProcesses->m_afterCollideLists[i].Update(s_enemyProcesses->m_afterCollideBudgets[i]);
    }
}

// 0x004bf150 (PDB: 0x004c0cc0)
void ENEMY_InitProcessLists()
{
    s_enemyProcesses = new EnemyProcesses();
}

// 0x004bf180 (PDB: 0x004c0cf0)
bool ENEMY_AddToProcessList(Instance* /*instance*/, EnemyProcess* proc, EnemyProcessListType list)
{
    return s_enemyProcesses->m_mainLists[static_cast<int>(list)].Add(proc);
}

// 0x004bf1a0 (PDB: 0x004c0d10)
bool ENEMY_AddToProcessList(Instance* /*instance*/, EnemyProcess* proc, EnemyAfterAnimProcessListType list)
{
    return s_enemyProcesses->m_afterAnimLists[static_cast<int>(list)].Add(proc);
}

// 0x004bf1d0 (PDB: 0x004c0d40)
bool ENEMY_AddToProcessList(Instance* /*instance*/, EnemyProcess* proc, EnemyAfterCollideProcessListType list)
{
    return s_enemyProcesses->m_afterCollideLists[static_cast<int>(list)].Add(proc);
}

// 0x004bf200 (PDB: 0x004c0d70)
void ENEMY_RemoveProcessesCommon(Instance* instance)
{
    void* ed = instance->extraData;
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x0b80)); // m_behaviorControl
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x00c4)); // m_firstThings
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x1a30)); // m_posTracker
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x1060)); // m_routing
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x1bc0)); // m_tacticTracker
}

// 0x004bf2c0 (PDB: 0x004c0e30)
void ENEMY_RemoveNonSenseProcesses(Instance* instance)
{
    void* ed = instance->extraData;
    ENEMY_RemoveProcessesCommon(instance);
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x0a20)); // m_grounding
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x00dc)); // m_proxyAdjust
}

// 0x004bf320 (PDB: 0x004c0e90)
void ENEMY_RemoveProcesses(Instance* instance)
{
    void* ed = instance->extraData;
    ENEMY_RemoveNonSenseProcesses(instance);
    EnemyProcess* sensesCtrl = EnemyDataProcAt(ed, 0x0100);
    EnemySensesControl_RemoveSensesFromProcessLists(sensesCtrl);
    RemoveProcessIfRegistered(sensesCtrl);
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x0970)); // m_sensesPositionUpdate
}

// 0x004bf390 (PDB: 0x004c0f00)
void ENEMY_KillNonGroundingProcesses(Instance* instance)
{
    void* ed = instance->extraData;
    ENEMY_RemoveProcessesCommon(instance);
    EnemyProcess* sensesCtrl = EnemyDataProcAt(ed, 0x0100);
    EnemySensesControl_RemoveSensesFromProcessLists(sensesCtrl);
    RemoveProcessIfRegistered(sensesCtrl);
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x0970)); // m_sensesPositionUpdate
    *reinterpret_cast<uint32_t*>(ed) |= 0x00010000u;        // m_flags.FlagOn(kKilledProcesses)
}

// 0x004bf400 (PDB: 0x004c0f70)
void ENEMY_KillProcesses(Instance* instance)
{
    ENEMY_KillNonGroundingProcesses(instance);
    void* ed = instance->extraData;
    RemoveProcessIfRegistered(EnemyDataProcAt(ed, 0x0a20)); // m_grounding
}

// 0x004bf440 (PDB: 0x004c0fb0)
void ENEMY_RestoreProcesses(Instance* instance)
{
    void* ed = instance->extraData;
    const uint32_t flags = *reinterpret_cast<const uint32_t*>(ed);
    if (flags & 0x00010000u) {
        return;
    }

    s_enemyProcesses->m_mainLists[6].Add(EnemyDataProcAt(ed, 0x0b80));         // m_behaviorControl
    s_enemyProcesses->m_mainLists[0].Add(EnemyDataProcAt(ed, 0x00c4));         // m_firstThings
    s_enemyProcesses->m_mainLists[1].Add(EnemyDataProcAt(ed, 0x0100));         // m_sensesControl
    s_enemyProcesses->m_mainLists[0].Add(EnemyDataProcAt(ed, 0x0970));         // m_sensesPositionUpdate
    s_enemyProcesses->m_afterCollideLists[2].Add(EnemyDataProcAt(ed, 0x1a30)); // m_posTracker
    if (!(flags & 0x00020000u)) {
        EnemyGrounding_AddToProcessList(EnemyDataProcAt(ed, 0x0a20));          // m_grounding
    }
    s_enemyProcesses->m_afterCollideLists[1].Add(EnemyDataProcAt(ed, 0x1060)); // m_routing
    s_enemyProcesses->m_mainLists[3].Add(EnemyDataProcAt(ed, 0x1bc0));         // m_tacticTracker
    s_enemyProcesses->m_afterAnimLists[0].Add(EnemyDataProcAt(ed, 0x00dc));    // m_proxyAdjust
}
