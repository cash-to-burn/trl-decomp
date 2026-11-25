#include "game/enemy/enemybehavior.h"

#include <cstring>
#include <new>

#include "cdc/cdcSys/Allocator.h"
#include "game/enemy/enemydata.h"
#include "game/enemy/enemyprocess.h"
#include "game/instance.h"

extern void ENEMY_AddProcess(Instance* inst, EnemyProcess* proc, int listIdx); // 0x004bf180

namespace {

constexpr int kNumBehaviorTypes = 0x4f;
constexpr int kMaxTreeDepth = 16;

// Global two-pass behavior tree builder state (0x010fdd40..0x010fdd8c)
static int s_treeAllocBytes = 0;                        // 0x010fdd40
static int s_treeDepth = 0;                             // 0x010fdd44
static uint8_t* s_treeCurPtr = nullptr;                 // 0x010fdd48
static EnemyBehavior* s_treeParentStack[kMaxTreeDepth]; // 0x010fdd4c

static EnemyBehavior* DefaultBehaviorCtor(void* mem)
{
    return mem ? new (mem) EnemyBehavior() : nullptr;
}

static void DefaultBehaviorDtor(EnemyBehavior* obj)
{
    (void)obj;
}

static size_t s_behaviorSizes[kNumBehaviorTypes];
static EnemyBehaviorCtorFn s_behaviorCtors[kNumBehaviorTypes];
static EnemyBehaviorDtorFn s_behaviorDtors[kNumBehaviorTypes];
static bool s_behaviorTablesInited = false;

static void EnsureBehaviorTablesInited()
{
    if (s_behaviorTablesInited) {
        return;
    }
    for (int i = 0; i < kNumBehaviorTypes; ++i) {
        s_behaviorSizes[i] = 0x20u;
        s_behaviorCtors[i] = DefaultBehaviorCtor;
        s_behaviorDtors[i] = DefaultBehaviorDtor;
    }
    s_behaviorTablesInited = true;
}

static size_t GetBehaviorSize(int type)
{
    EnsureBehaviorTablesInited();
    if (type >= 0 && type < kNumBehaviorTypes) {
        return s_behaviorSizes[type];
    }
    return 0x20u;
}

static EnemyBehavior* ConstructBehavior(int type, void* mem)
{
    EnsureBehaviorTablesInited();
    if (type >= 0 && type < kNumBehaviorTypes && s_behaviorCtors[type]) {
        return s_behaviorCtors[type](mem);
    }
    return DefaultBehaviorCtor(mem);
}

static void DestroyBehavior(int type, EnemyBehavior* obj)
{
    EnsureBehaviorTablesInited();
    if (type >= 0 && type < kNumBehaviorTypes && s_behaviorDtors[type]) {
        s_behaviorDtors[type](obj);
    }
}

} // anonymous namespace

void ENEMY_RegisterBehaviorFactory(int type, size_t size, EnemyBehaviorCtorFn ctor, EnemyBehaviorDtorFn dtor)
{
    EnsureBehaviorTablesInited();
    if (type >= 0 && type < kNumBehaviorTypes) {
        s_behaviorSizes[type] = (size + 0x0fu) & ~static_cast<size_t>(0x0fu);
        s_behaviorCtors[type] = ctor ? ctor : DefaultBehaviorCtor;
        s_behaviorDtors[type] = dtor ? dtor : DefaultBehaviorDtor;
    }
}

// ============================================================================
// EnemyBehavior base methods
// ============================================================================

// 0x00410f40 (PDB: 0x00412a80)
void* EnemyBehavior::GetBehaviorData()
{
    return nullptr;
}

// 0x0044e830 (PDB: 0x00450370)
void EnemyBehavior::Init(Instance* /*inst*/)
{
}

// 0x004946c0 (PDB: 0x00496200)
int EnemyBehavior::Priority(Instance* /*inst*/)
{
    return 0;
}

// 0x00498860 (PDB: 0x0049a3a0)
bool EnemyBehavior::ShouldExecute(Instance* /*inst*/)
{
    return false;
}

// 0x0044e830 (PDB: 0x00450370)
void EnemyBehavior::DefaultAction(Instance* /*inst*/)
{
}

// 0x004946c0 (PDB: 0x00496200)
int EnemyBehavior::PriorityContinue(Instance* /*inst*/)
{
    return 0;
}

// 0x00498860 (PDB: 0x0049a3a0)
bool EnemyBehavior::ShouldExecuteContinue(Instance* /*inst*/)
{
    return false;
}

// 0x0044e830 (PDB: 0x00450370)
void EnemyBehavior::DefaultActionContinue(Instance* /*inst*/)
{
}

// 0x0044e850 (PDB: 0x00450390)
void EnemyBehavior::EntryAction(Instance* /*inst*/, EnemyBehavior* /*prevBehavior*/, bool /*fromParent*/)
{
}

// 0x004946d0 (PDB: 0x00496210)
bool EnemyBehavior::ExitAction(
    Instance* /*inst*/,
    EnemyBehavior* /*nextBehavior*/,
    bool /*toParent*/,
    bool /*interrupted*/,
    EnemyBehavior* /*target*/)
{
    return true;
}

// 0x004949e0 (PDB: 0x00496520)
int EnemyBehavior::ChildBehaviors(Instance* /*inst*/, EnemyBehavior* outChildren[])
{
    int count = 0;
    for (EnemyBehavior* child = m_firstChild; child && count < kMaxChildren; child = child->m_nextSibling) {
        outChildren[count++] = child;
    }
    return count;
}

// 0x004997a0 (PDB: 0x0049b2e0)
bool EnemyBehavior::HandleMessage(Instance* /*inst*/, EnemyMessage /*msg*/)
{
    return false;
}

// 0x0044e830 (PDB: 0x00450370)
void EnemyBehavior::RelocateCoords(const cdc::Vector3& /*offset*/)
{
}

// 0x00494a00 (PDB: 0x00496540)
int EnemyBehavior::GatherAndSortChildBehaviors(
    Instance* inst,
    EnemyBehavior* outChildren[],
    bool outContinuing[],
    bool allowContinue)
{
    EnemyBehavior* rawChildren[kMaxChildren];
    int rawCount = ChildBehaviors(inst, rawChildren);
    if (rawCount <= 0) {
        return 0;
    }

    EnemyData* ed = (inst && inst->extraData) ? static_cast<EnemyData*>(inst->extraData) : nullptr;
    int priorities[kMaxChildren];
    int outCount = 0;

    for (int i = 0; i < rawCount; ++i) {
        EnemyBehavior* child = rawChildren[i];
        bool isCont = allowContinue && ed && ed->m_behaviorControl.OnCurrentBehaviorPath(child);
        int prio = isCont ? child->PriorityContinue(inst) : child->Priority(inst);
        if (prio < 0) {
            continue;
        }
        bool shouldExec = isCont ? child->ShouldExecuteContinue(inst) : child->ShouldExecute(inst);
        if (!shouldExec) {
            continue;
        }

        // Insertion sort descending by priority
        int insertAt = outCount;
        while (insertAt > 0 && priorities[insertAt - 1] < prio) {
            priorities[insertAt] = priorities[insertAt - 1];
            outChildren[insertAt] = outChildren[insertAt - 1];
            outContinuing[insertAt] = outContinuing[insertAt - 1];
            --insertAt;
        }
        priorities[insertAt] = prio;
        outChildren[insertAt] = child;
        outContinuing[insertAt] = isCont;
        ++outCount;
    }

    return outCount;
}

// 0x00494bc0 (PDB: 0x00496700)
void EnemyBehavior::ExecuteMessage(Instance* inst, EnemyMessage msg)
{
    HandleMessage(inst, msg);
    for (EnemyBehavior* child = m_firstChild; child; child = child->m_nextSibling) {
        child->ExecuteMessage(inst, msg);
    }
}

// 0x00494c00 (PDB: 0x00496740)
void EnemyBehavior::ExecuteRelocateCoords(const cdc::Vector3& offset)
{
    RelocateCoords(offset);
    for (EnemyBehavior* child = m_firstChild; child; child = child->m_nextSibling) {
        child->ExecuteRelocateCoords(offset);
    }
}

// 0x004954a0 (PDB: 0x00496fe0)
EnemyBehavior* EnemyBehavior::ExecuteChildren(Instance* inst, bool allowContinue)
{
    EnemyBehavior* sorted[kMaxChildren];
    bool continuing[kMaxChildren];
    int count = GatherAndSortChildBehaviors(inst, sorted, continuing, allowContinue);

    EnemyData* ed = (inst && inst->extraData) ? static_cast<EnemyData*>(inst->extraData) : nullptr;
    for (int i = 0; i < count; ++i) {
        EnemyBehavior* child = sorted[i];
        if (ed) {
            ed->m_behaviorControl.m_switchRequestBehavior = child;
        }
        if (continuing[i]) {
            if (ed) {
                ed->m_behaviorControl.m_flags.FlagOn(5);
            }
            child->DefaultActionContinue(inst);
            if (ed) {
                ed->m_behaviorControl.m_flags.FlagOff(5);
            }
        } else {
            child->DefaultAction(inst);
        }
        if (ed) {
            ed->m_behaviorControl.m_switchRequestBehavior = nullptr;
        }

        EnemyBehavior* leaf = child->ExecuteChildren(inst, allowContinue);
        if (leaf) {
            return leaf;
        }
    }

    return (m_firstChild == nullptr) ? this : nullptr;
}

// ============================================================================
// EnemyBehaviorControl
// ============================================================================

// 0x00494720 (PDB: 0x00496260)
void EnemyBehaviorControl::Create(int behaviorType)
{
    size_t sz = GetBehaviorSize(behaviorType);
    if (!m_treeData) {
        s_treeAllocBytes += static_cast<int>(sz);
        return;
    }

    EnemyBehavior* node = ConstructBehavior(behaviorType, s_treeCurPtr);
    s_treeCurPtr += sz;
    if (!node) {
        return;
    }

    node->m_type = behaviorType;
    node->m_firstChild = nullptr;
    node->m_nextSibling = nullptr;

    if (s_treeDepth >= 0 && s_treeDepth < kMaxTreeDepth) {
        s_treeParentStack[s_treeDepth] = node;
    }

    if (s_treeDepth > 0 && s_treeDepth < kMaxTreeDepth) {
        EnemyBehavior* parent = s_treeParentStack[s_treeDepth - 1];
        if (parent) {
            if (!parent->m_firstChild) {
                parent->m_firstChild = node;
                parent->m_parent = node; // temporarily tracks tail child
            } else {
                parent->m_parent->m_nextSibling = node;
                parent->m_parent = node;
            }
        }
    }
}

// 0x00494850 (PDB: 0x00496390)
void EnemyBehaviorControl::StartChild()
{
    ++s_treeDepth;
}

// 0x00494860 (PDB: 0x004963a0)
void EnemyBehaviorControl::EndChild()
{
    --s_treeDepth;
}

// 0x004947b0 (PDB: 0x004962f0)
void EnemyBehaviorControl::ClearTree(EnemyBehavior* node)
{
    if (!node) {
        return;
    }
    for (EnemyBehavior* child = node->m_firstChild; child; child = child->m_nextSibling) {
        ClearTree(child);
    }
    DestroyBehavior(node->m_type, node);
}

// 0x004947f0 (PDB: 0x00496330)
void EnemyBehaviorControl::ClearTree()
{
    if (!m_treeData) {
        return;
    }
    if (m_root) {
        for (EnemyBehavior* child = m_root->m_firstChild; child; child = child->m_nextSibling) {
            ClearTree(child);
        }
    }
    cdc::Alloc::Default()->Free(m_treeData);
    m_treeData = nullptr;
    m_root = nullptr;
    m_currentBehavior = nullptr;
    m_currentStateSystemBehavior = nullptr;
    m_switchBehavior = nullptr;
    m_switchRequestBehavior = nullptr;
}

void EnemyBehaviorControl::Shutdown()
{
    ClearTree();
}

// 0x00494870 (PDB: 0x004963b0)
void EnemyBehaviorControl::InitBehaviors(EnemyBehavior* node)
{
    if (!node) {
        return;
    }
    for (EnemyBehavior* child = node->m_firstChild; child; child = child->m_nextSibling) {
        child->m_parent = node;
        child->Init(m_instance);
        InitBehaviors(child);
    }
}

// 0x004948b0 (PDB: 0x004963f0)
bool EnemyBehaviorControl::OnCurrentBehaviorPath(const EnemyBehavior* behavior) const
{
    EnemyBehavior* cur = m_currentBehavior;
    while (cur && cur != m_root) {
        if (cur == behavior) {
            return true;
        }
        cur = cur->m_parent;
    }
    return false;
}

// 0x004948e0 (PDB: 0x00496420)
EnemyBehavior* EnemyBehaviorControl::GetBehavior(const EnemyBehaviorTag& tag)
{
    if (!m_root) {
        return nullptr;
    }
    EnemyBehavior* cur = m_root;
    for (int i = 0; i < tag.m_count; ++i) {
        EnemyBehavior* child = cur->m_firstChild;
        while (child && child->m_type != tag.m_types[i]) {
            child = child->m_nextSibling;
        }
        if (!child) {
            return nullptr;
        }
        cur = child;
    }
    return (cur != m_root) ? cur : nullptr;
}

// 0x00494940 (PDB: 0x00496480)
bool EnemyBehaviorControl::HandleMessage(const EnemyBehaviorTag& tag, Instance* inst, EnemyMessage msg)
{
    EnemyBehavior* b = GetBehavior(tag);
    if (!b) {
        return false;
    }
    b->HandleMessage(inst, msg);
    return true;
}

// 0x00494970 (PDB: 0x004964b0)
bool EnemyBehaviorControl::HandleMessageOnCurrentPath(Instance* inst, EnemyMessage msg)
{
    if (!m_root) {
        return false;
    }
    EnemyBehavior* path[kMaxTreeDepth];
    int depth = 0;
    EnemyBehavior* cur = m_currentBehavior;
    while (cur && cur != m_root && depth < kMaxTreeDepth) {
        path[depth++] = cur;
        cur = cur->m_parent;
    }
    if (cur != m_root || depth <= 0) {
        return false;
    }
    for (int i = depth - 1; i >= 0; --i) {
        if (path[i]->HandleMessage(inst, msg)) {
            return true;
        }
    }
    return false;
}

// 0x004952e0 (PDB: 0x00496e20)
void EnemyBehaviorControl::HandleMessage(Instance* inst, EnemyMessage msg)
{
    if (m_root) {
        m_root->ExecuteMessage(inst, msg);
    }
}

// 0x00495350 (PDB: 0x00496e90)
void EnemyBehaviorControl::RelocateCoords(const cdc::Vector3& offset)
{
    if (m_root) {
        m_root->ExecuteRelocateCoords(offset);
    }
}

// 0x00495390 (PDB: 0x00496ed0)
void EnemyBehaviorControl::Exit(Instance* inst, EnemyBehavior* from, EnemyBehavior* to)
{
    if (!from) {
        return;
    }
    EnemyBehavior* cur = from;
    while (cur && cur != m_root && cur != to) {
        bool interrupted = m_flags.IsFlagOn(0);
        bool toParent = (to != nullptr);
        cur->ExitAction(inst, to, toParent, interrupted, to);
        cur = cur->m_parent;
    }
    m_currentBehavior = to;
}

// 0x00495410 (PDB: 0x00496f50)
void EnemyBehaviorControl::Entry(Instance* inst, EnemyBehavior* behavior)
{
    if (!behavior || !m_root) {
        return;
    }
    EnemyBehavior* path[kMaxTreeDepth];
    int depth = 0;
    EnemyBehavior* cur = behavior;
    while (cur && cur != m_root && depth < kMaxTreeDepth) {
        path[depth++] = cur;
        cur = cur->m_parent;
    }
    EnemyBehavior* prev = m_currentBehavior;
    for (int i = depth - 1; i >= 0; --i) {
        path[i]->EntryAction(inst, prev, i < depth - 1);
    }
    m_currentBehavior = behavior;
}

// 0x00495910 (PDB: 0x00497450)
void EnemyBehaviorControl::UseTree(EnemyBehaviorTree& tree)
{
    if (!tree.m_control) {
        tree.m_control = this;
    }
    ClearTree();

    // Pass 1: measure total allocation size
    s_treeAllocBytes = 0x20; // root node
    s_treeDepth = 1;
    tree.DefineTree();
    --s_treeDepth;

    if (s_treeAllocBytes > 0) {
        m_treeData = cdc::Alloc::Default()->Alloc(static_cast<size_t>(s_treeAllocBytes), cdc::kMemTagDefault);
    }
    m_root = static_cast<EnemyBehavior*>(m_treeData);

    // Pass 2: placement-construct all behavior nodes
    s_treeDepth = 0;
    s_treeCurPtr = static_cast<uint8_t*>(m_treeData);
    if (m_root) {
        new (m_root) EnemyBehavior();
        m_root->m_type = 0x4e;
        m_root->m_firstChild = nullptr;
        m_root->m_nextSibling = nullptr;
        s_treeParentStack[0] = m_root;
        s_treeCurPtr += 0x20;
    }
    ++s_treeDepth;
    tree.DefineTree();
    --s_treeDepth;

    if (m_root) {
        m_root->m_parent = nullptr;
        InitBehaviors(m_root);
    }
    tree.m_control = nullptr;

    ENEMY_AddProcess(m_instance, this, 6);
}

void EnemyBehaviorControl::SetBehaviorTree(void* treeDef)
{
    if (treeDef) {
        UseTree(*static_cast<EnemyBehaviorTree*>(treeDef));
    }
}

// 0x00495a40 (PDB: 0x00497580 / DoProcess)
void EnemyBehaviorControl::Update()
{
    if (!m_root) {
        return;
    }
    m_flags.FlagOn(7);
    m_root->ExecuteChildren(m_instance, true);
    m_flags.FlagOff(7);
}

// 0x00495a70 (PDB: 0x004975b0)
void EnemyBehaviorControl::BehaviorComplete(Instance* inst, bool success)
{
    if (!m_flags.IsFlagOn(0)) {
        m_flags.FlagOn(0);
        m_flags.FlagOn(1);
        if (success) {
            m_flags.FlagOn(2);
        }
    }
    EnemyBehavior* cur = m_currentStateSystemBehavior;
    if (cur) {
        Exit(inst, cur, nullptr);
        if (m_switchBehavior == cur && m_flags.IsFlagOn(4)) {
            m_switchBehavior = nullptr;
            m_flags.FlagOff(4);
        }
        if (m_switchRequestBehavior == cur && m_flags.IsFlagOn(5)) {
            m_switchRequestBehavior = nullptr;
            m_flags.FlagOff(5);
        }
        m_currentStateSystemBehavior = nullptr;
    }
}

// 0x00495b00 (PDB: 0x00497640)
void EnemyBehaviorControl::BehaviorInterrupt(Instance* inst)
{
    if (!m_flags.IsFlagOn(0)) {
        m_flags.FlagOn(0);
    }
    EnemyBehavior* cur = m_currentStateSystemBehavior;
    if (cur) {
        Exit(inst, cur, nullptr);
        if (m_switchBehavior == cur && m_flags.IsFlagOn(4)) {
            m_switchBehavior = nullptr;
            m_flags.FlagOff(4);
        }
        if (m_switchRequestBehavior == cur && m_flags.IsFlagOn(5)) {
            m_switchRequestBehavior = nullptr;
            m_flags.FlagOff(5);
        }
        m_currentStateSystemBehavior = nullptr;
    }
}

// 0x00495b70 (PDB: 0x004976b0)
void EnemyBehaviorControl::HandleBehaviorSwitch(Instance* inst)
{
    EnemyBehavior* cur = m_currentStateSystemBehavior;
    EnemyBehavior* next = m_switchBehavior;
    if (next != cur || !m_flags.IsFlagOn(4)) {
        if (cur) {
            Exit(inst, cur, next);
        }
        m_currentStateSystemBehavior = next;
        if (next) {
            Entry(inst, next);
        }
    }
    m_switchBehavior = nullptr;
    m_flags.FlagOff(4);
}

// 0x00495bd0 (PDB: 0x00497710)
void EnemyBehaviorControl::SetSwitchBehaviorData(Instance* inst)
{
    m_switchBehavior = m_switchRequestBehavior;
    if (m_flags.IsFlagOn(5)) {
        m_flags.FlagOn(4);
    } else {
        m_flags.FlagOff(4);
    }
    if (!m_switchRequestBehavior) {
        BehaviorInterrupt(inst);
    }
}
