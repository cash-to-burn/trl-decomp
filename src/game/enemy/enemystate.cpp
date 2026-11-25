#include "game/enemy/enemystate.h"

#include <cstring>

#include "game/enemy/enemyanim.h"
#include "game/enemy/enemydata.h"
#include "game/instance.h"

extern EnemyTime g_enemyGlobalTime; // 0x00f16130

StateList g_enemyStateList;

// ============================================================================
// EnemyState base virtual methods
// ============================================================================

// 0x004c1bf0 (PDB: 0x004c3740)
void EnemyState::Entry(Instance* /*inst*/, int /*slot*/, EnemyState* /*prevState*/, const EnemyStateSwitchData* /*switchData*/)
{
}

// 0x0055b510 (PDB: 0x0055d060)
void EnemyState::BeforeAnimationProcess(Instance* /*inst*/, int /*slot*/)
{
}

// 0x0055b510 (PDB: 0x0055d060)
void EnemyState::Process(Instance* /*inst*/, int /*slot*/)
{
}

// 0x004c1c00 (PDB: 0x004c3750)
bool EnemyState::Handler(Instance* /*inst*/, int /*slot*/, EnemyMessage /*msg*/)
{
    return false;
}

// 0x004c1c00 (PDB: 0x004c3750)
bool EnemyState::Query(unsigned int* /*outResult*/, Instance* /*inst*/, int /*slot*/, EnemyQuery /*query*/)
{
    return false;
}

// 0x004c1bf0 (PDB: 0x004c3740)
void EnemyState::Exit(Instance* /*inst*/, int /*slot*/, EnemyState* /*nextState*/, const EnemyStateSwitchData* /*switchData*/)
{
}

// 0x004c1c10 (PDB: 0x004c3760)
StateSwitchPriority EnemyState::SwitchPriority(
    Instance* /*inst*/,
    int /*slot*/,
    EnemyState* nextState,
    const EnemyStateSwitchData* /*switchData*/)
{
    return nextState ? nextState->m_defaultPriority : kStateSwitchPriority_None;
}

// 0x004c1c30 (PDB: 0x004c3780)
StateSwitchPriority EnemyState::MyPriority(Instance* /*inst*/, int /*slot*/)
{
    return m_defaultPriority;
}

// 0x004c1c40 (PDB: 0x004c3790)
bool EnemyState::ValidAdditionalState(Instance* /*inst*/, int /*slot*/)
{
    return true;
}

// ============================================================================
// StateList
// ============================================================================

// 0x004c2d20 (PDB: 0x004c4870)
StateList::StateList()
{
}

// ============================================================================
// EnemyStateControl
// ============================================================================

// 0x004c3d60 (PDB: 0x004c58b0)
EnemyStateControl::EnemyStateControl(Instance* inst)
    : m_flags{}
    , m_currentState{ nullptr, nullptr }
    , m_stateData{}
    , m_switchTime{}
    , m_switchDataFlags()
    , m_nextState{ nullptr, nullptr }
    , m_nextStatePriority{ -1, -1 }
    , m_switchData{}
    , m_stateUpdateProcess()
    , m_stateExecuteProcess()
{
    m_stateUpdateProcess.m_instance = inst;
    m_stateUpdateProcess.m_complete = true;
    m_stateExecuteProcess.m_instance = inst;
    m_stateExecuteProcess.m_complete = true;
}

// 0x004c1650 (PDB: 0x004c31a0)
float EnemyStateControl::GetUpdateTime() const
{
    uint64_t curT = static_cast<uint64_t>(g_enemyGlobalTime.m_time[0]) |
                    (static_cast<uint64_t>(g_enemyGlobalTime.m_time[1]) << 32);
    uint64_t prevT = static_cast<uint64_t>(m_stateExecuteProcess.m_lastExecuteTime.m_time[0]) |
                     (static_cast<uint64_t>(m_stateExecuteProcess.m_lastExecuteTime.m_time[1]) << 32);
    return (curT >= prevT) ? (static_cast<float>(curT - prevT) * 0.001f) : 0.0f;
}

// 0x004c1680 (PDB: 0x004c31c0)
void EnemyStateControl::ResetLastExecuteTime()
{
    m_stateExecuteProcess.m_lastExecuteTime = g_enemyGlobalTime;
}

void EnemyStateControl::ResetSwitchTime()
{
    ResetLastExecuteTime();
}

// 0x004c1d10 (PDB: 0x004c3860)
void EnemyStateControl::DestroySwitchData(EnemyState* state, int slot)
{
    (void)state;
    if (slot < 0 || slot >= 2) {
        return;
    }
    if (m_switchDataFlags.IsFlagOn(slot)) {
        std::memset(&m_switchData[slot], 0, sizeof(m_switchData[slot]));
        m_switchDataFlags.FlagOff(slot);
    }
}

// 0x004c2100 (PDB: 0x004c3c50)
void EnemyStateControl::SetState(int slot, EnemyState* state)
{
    if (slot < 0 || slot >= 2) {
        return;
    }
    if (m_currentState[slot]) {
        std::memset(&m_stateData[slot], 0, sizeof(m_stateData[slot]));
    }
    m_currentState[slot] = state;
    if (state) {
        std::memset(&m_stateData[slot], 0, sizeof(m_stateData[slot]));
        m_stateData[slot].m_type = state->m_stateDataType;
    }
}

// 0x004c2180 (PDB: 0x004c3cd0)
EnemyStateSwitchData EnemyStateControl::GetNextSwitchData(int slot, EnemyState* state)
{
    if (slot >= 0 && slot < 2 && state && m_switchDataFlags.IsFlagOn(slot)) {
        return EnemyStateSwitchData(m_switchData[slot].m_buffer, state->m_switchDataType);
    }
    return EnemyStateSwitchData(nullptr, 0);
}

// 0x004c1d70 (PDB: 0x004c38c0)
bool EnemyStateControl::SwitchToNoState(Instance* inst, int slot)
{
    if (slot < 0 || slot >= 2) {
        return false;
    }

    int prio = 0;
    if (m_currentState[slot]) {
        prio = static_cast<int>(m_currentState[slot]->SwitchPriority(inst, slot, nullptr, nullptr));
    }
    if (m_currentState[slot] && !m_flags[slot].IsFlagOn(0)) {
        int curPrio = static_cast<int>(m_currentState[slot]->MyPriority(inst, slot));
        if (prio < curPrio) {
            return false;
        }
    }
    if (prio <= -1 || prio < m_nextStatePriority[slot]) {
        return false;
    }

    if (m_nextState[slot] && m_switchDataFlags.IsFlagOn(slot)) {
        DestroySwitchData(m_nextState[slot], slot);
    }

    m_nextState[slot] = nullptr;
    m_nextStatePriority[slot] = prio;
    m_switchDataFlags.FlagOff(slot);

    if (slot == 0 && inst && inst->extraData) {
        static_cast<EnemyData*>(inst->extraData)->m_behaviorControl.SetSwitchBehaviorData(inst);
    }
    return true;
}

// 0x004c1e70 (PDB: 0x004c39c0)
bool EnemyStateControl::SwitchState(
    Instance* inst,
    int slot,
    EnemyState& state,
    const EnemyStateSwitchData* data)
{
    if (slot < 0 || slot >= 2) {
        return false;
    }

    int prio = 0;
    if (m_currentState[slot]) {
        prio = static_cast<int>(m_currentState[slot]->SwitchPriority(inst, slot, &state, data));
    } else {
        prio = static_cast<int>(state.m_defaultPriority);
    }

    if (m_currentState[slot] && !m_flags[slot].IsFlagOn(0)) {
        int curPrio = static_cast<int>(m_currentState[slot]->MyPriority(inst, slot));
        if (prio < curPrio) {
            return false;
        }
    }
    if (prio <= -1 || prio < m_nextStatePriority[slot]) {
        return false;
    }

    if (m_nextState[slot] && m_switchDataFlags.IsFlagOn(slot)) {
        DestroySwitchData(m_nextState[slot], slot);
    }

    m_nextState[slot] = &state;
    m_nextStatePriority[slot] = prio;

    if (data && data->m_data) {
        std::memcpy(m_switchData[slot].m_buffer, data->m_data, sizeof(m_switchData[slot].m_buffer));
        m_switchData[slot].m_type = data->m_type;
        m_switchDataFlags.FlagOn(slot);
    } else {
        m_switchDataFlags.FlagOff(slot);
    }

    if (slot == 0 && inst && inst->extraData) {
        static_cast<EnemyData*>(inst->extraData)->m_behaviorControl.SetSwitchBehaviorData(inst);
    }
    return true;
}

// 0x004c1fc0 (PDB: 0x004c3b10)
bool EnemyStateControl::SwitchState(
    Instance* inst,
    EnemyState& state,
    const EnemyStateSwitchData* data)
{
    if (SwitchState(inst, 0, state, data)) {
        m_flags[1].FlagOn(0);
        SwitchToNoState(inst, 1);
        return true;
    }
    return false;
}

void EnemyStateControl::SwitchState(Instance* inst, EnemyState* state, const void* data)
{
    if (!state) {
        SwitchToNoState(inst, 0);
        return;
    }
    EnemyStateSwitchData sw(const_cast<void*>(data), state->m_switchDataType);
    SwitchState(inst, *state, data ? &sw : nullptr);
}

void EnemyStateControl::SwitchStatePriority(Instance* inst, int slot, EnemyState* state, int /*prio*/)
{
    if (!state) {
        SwitchToNoState(inst, slot);
        return;
    }
    SwitchState(inst, slot, *state, nullptr);
}

// 0x004c2010 (PDB: 0x004c3b60)
bool EnemyStateControl::HandleMessage(Instance* inst, const EnemyMessage& msg)
{
    if (!inst || !inst->extraData) {
        return false;
    }
    EnemyData* ed = static_cast<EnemyData*>(inst->extraData);
    EnemyBehaviorControl& bc = ed->m_behaviorControl;

    const bool wasFlag6 = bc.m_flags.IsFlagOn(6);
    bc.m_flags.FlagOn(6);
    bc.m_switchRequestBehavior = bc.m_currentStateSystemBehavior;
    bc.m_flags.FlagOn(5);

    for (int i = 0; i < 2; ++i) {
        if (m_currentState[i] && m_currentState[i]->Handler(inst, i, msg)) {
            return true;
        }
    }

    if (wasFlag6) {
        bc.m_flags.FlagOn(6);
        bc.m_switchRequestBehavior = bc.m_currentStateSystemBehavior;
        bc.m_flags.FlagOn(5);
    } else {
        bc.m_flags.FlagOff(6);
        bc.m_switchRequestBehavior = nullptr;
        bc.m_flags.FlagOff(5);
    }
    return false;
}

// 0x004c1610 (PDB: 0x004c3150)
bool EnemyStateControl::HandleQuery(unsigned int* outResult, Instance* inst, EnemyQuery& query)
{
    for (int i = 0; i < 2; ++i) {
        if (m_currentState[i] && m_currentState[i]->Query(outResult, inst, i, query)) {
            return true;
        }
    }
    return false;
}

// 0x004c21e0 (PDB: 0x004c3d30)
void EnemyStateControl::RelocateCoords(const cdc::Vector3& offset)
{
    (void)offset;
}

// ============================================================================
// EnemyStateUpdateProcess & EnemyStateExecuteProcess
// ============================================================================

// 0x004c3b60 (PDB: 0x004c56b0 / DoProcess)
void EnemyStateUpdateProcess::Update()
{
    if (!m_instance || !m_instance->extraData) {
        return;
    }
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    EnemyStateControl& sc = ed->m_stateControl;

    const int nextPrio0 = sc.m_nextStatePriority[0];
    if (nextPrio0 > -1) {
        EnemyState* next0 = sc.m_nextState[0];
        EnemyStateSwitchData sw0 = sc.GetNextSwitchData(0, next0);
        const EnemyStateSwitchData* sw0Ptr = sw0.m_data ? &sw0 : nullptr;

        EnemyState* prev0 = sc.m_currentState[0];
        if (prev0) {
            prev0->Exit(m_instance, 0, next0, sw0Ptr);
        }

        sc.m_nextState[0] = nullptr;
        sc.m_nextStatePriority[0] = -1;
        sc.m_flags[0].FlagOff(0);
        sc.SetState(0, next0);
        sc.m_switchTime[0] = g_enemyGlobalTime;

        if (next0) {
            next0->Entry(m_instance, 0, prev0, sw0Ptr);
            sc.DestroySwitchData(next0, 0);
        }
        sc.m_switchDataFlags.FlagOff(0);
        ed->m_behaviorControl.HandleBehaviorSwitch(m_instance);
    }

    EnemyState* next1 = sc.m_nextState[1];
    const int nextPrio1 = sc.m_nextStatePriority[1];
    EnemyStateSwitchData sw1 = sc.GetNextSwitchData(1, next1);
    const EnemyStateSwitchData* sw1Ptr = sw1.m_data ? &sw1 : nullptr;
    EnemyState* prev1 = sc.m_currentState[1];

    bool doSwitch1 = false;
    if (nextPrio1 > -1) {
        if (next1 && !next1->ValidAdditionalState(m_instance, 1)) {
            sc.DestroySwitchData(next1, 1);
            next1 = nullptr;
        }
        doSwitch1 = true;
    } else if (nextPrio0 > -1 && prev1 && !prev1->ValidAdditionalState(m_instance, 1)) {
        next1 = nullptr;
        doSwitch1 = true;
    }

    if (doSwitch1) {
        if (prev1) {
            prev1->Exit(m_instance, 1, next1, sw1Ptr);
        }

        sc.m_nextState[1] = nullptr;
        sc.m_nextStatePriority[1] = -1;
        sc.m_flags[1].FlagOff(0);
        sc.SetState(1, next1);
        sc.m_switchTime[1] = g_enemyGlobalTime;

        if (next1) {
            next1->Entry(m_instance, 1, prev1, sw1Ptr);
            sc.DestroySwitchData(next1, 1);
        }
        sc.m_switchDataFlags.FlagOff(1);
    }

    ed->m_flags.FlagOff(8);
}

// 0x004c1c50 (PDB: 0x004c37a0 / DoProcess)
void EnemyStateExecuteProcess::Update()
{
    if (!m_instance || !m_instance->extraData) {
        return;
    }
    EnemyData* ed = static_cast<EnemyData*>(m_instance->extraData);
    EnemyBehaviorControl& bc = ed->m_behaviorControl;
    EnemyStateControl& sc = ed->m_stateControl;

    bc.m_flags.FlagOn(6);
    bc.m_switchRequestBehavior = bc.m_currentStateSystemBehavior;
    bc.m_flags.FlagOn(5);

    for (int i = 0; i < 2; ++i) {
        if (sc.m_currentState[i]) {
            sc.m_currentState[i]->BeforeAnimationProcess(m_instance, i);
        }
    }

    ed->m_animControl.Update(m_instance);

    for (int i = 0; i < 2; ++i) {
        if (sc.m_currentState[i]) {
            sc.m_currentState[i]->Process(m_instance, i);
        }
    }

    bc.m_flags.FlagOff(6);
    bc.m_switchRequestBehavior = nullptr;
    bc.m_flags.FlagOff(5);
    m_lastExecuteTime = g_enemyGlobalTime;
}

// Helper bridge called by enemyhelper.cpp
bool ENEMY_SwitchStateInternal(
    EnemyStateControl* ctrl,
    Instance* instance,
    EnemyState& state,
    int /*dataType*/,
    const void* data)
{
    if (!ctrl) {
        return false;
    }
    EnemyStateSwitchData sw(const_cast<void*>(data), state.m_switchDataType);
    return ctrl->SwitchState(instance, state, data ? &sw : nullptr);
}
