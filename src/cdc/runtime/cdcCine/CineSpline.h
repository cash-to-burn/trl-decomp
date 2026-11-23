#pragma once

#ifndef CDC_CINE_SPLINE_H
#define CDC_CINE_SPLINE_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/cdcSys/RCObject.h"
#include "cdc/runtime/cdcCine/CineCommand.h"
#include "cdc/runtime/cdcCine/CineEntity.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

class CineDataInstance;
class CineSplineInstance;
class CineThreeDSpline;
class DirectorSpline;
class FOVSpline;
class MasterCommandSpline;

// TI: 0x4f85
enum CineSplineType {
    TypeDirectorSpline = 1,
    TypeFOVSpline = 2,
    TypeMasterCommandSpline = 3,
    TypeCineThreeDSpline = 4,
};

// TI: 0x4faf
enum CinSubSplineType {
    CSST_3D = 0,
    CSST_ROLL = 1,
    CSST_SCALE = 2,
    CSST_COMMAND = 3,
    CSST_NUM_ENTRIES = 4,
};

// Size: 0x08 bytes (TI: 0x5334)
struct SplineDescriptor {
    /* 0x00 */ int m_splineIndex;
    /* 0x04 */ CinSubSplineType m_subSplineType;
};
static_assert(sizeof(SplineDescriptor) == 0x08, "cdc::SplineDescriptor size mismatch");

// Size: 0x0c bytes (TI: 0x4ff6)
struct NodeDescriptor {
    /* 0x00 */ SplineDescriptor m_spline;
    /* 0x08 */ int m_nodeIndex;
};
static_assert(sizeof(NodeDescriptor) == 0x0c, "cdc::NodeDescriptor size mismatch");

// Size: 0x0c bytes (TI: 0x51d8)
class CineCommands {
public:
    CineCommands() = default;
    // 0x005e4da0 (PDB: 0x005e7af0)
    ~CineCommands();

    bool empty() const { return m_cineCommands.size == 0; }
    void push_back(CineCommandBase* cmd) { m_cineCommands.push_back(cmd); }

    const Array<CineCommandBase*>& GetCineCommands() const { return m_cineCommands; }
    Array<CineCommandBase*>& GetCineCommandsRef() { return m_cineCommands; }

    /* 0x00 */ Array<CineCommandBase*> m_cineCommands;
};
static_assert(sizeof(CineCommands) == 0x0c, "cdc::CineCommands size mismatch");

// Size: 0x0c bytes (TI: 0x505b)
struct ConstCineCommandsIter {
    /* 0x00 */ ConstCursor<Array<CineCommandBase*>> m_cc;

    explicit ConstCineCommandsIter(const CineCommands& cmds)
        : m_cc(cmds.m_cineCommands)
    {
    }

    bool AtEnd() const { return m_cc.AtEnd(); }
    ConstCineCommandsIter& operator++() { ++m_cc; return *this; }
    CineCommandBase* const& operator*() const { return *m_cc; }
};
static_assert(sizeof(ConstCineCommandsIter) == 0x0c, "cdc::ConstCineCommandsIter size mismatch");

// Size: 0x0c bytes (TI: 0x52a2)
struct CineCommandsIter {
    /* 0x00 */ Cursor<Array<CineCommandBase*>> m_cc;

    explicit CineCommandsIter(CineCommands& cmds)
        : m_cc(cmds.m_cineCommands)
    {
    }

    bool AtEnd() const { return m_cc.AtEnd(); }
    CineCommandsIter& operator++() { ++m_cc; return *this; }
    CineCommandBase*& operator*() const { return *m_cc; }
};
static_assert(sizeof(CineCommandsIter) == 0x0c, "cdc::CineCommandsIter size mismatch");

// Size: 0x08 bytes (TI: 0x532d)
struct TimeCommandPair {
    /* 0x00 */ float m_time;
    /* 0x04 */ CineCommands* m_pCommands;
};
static_assert(sizeof(TimeCommandPair) == 0x08, "cdc::TimeCommandPair size mismatch");

// Size: 0x08 bytes (TI: 0x543e)
struct ConstTimeCommandPair {
    /* 0x00 */ float m_time;
    /* 0x04 */ const CineCommands* m_pCommands;
};
static_assert(sizeof(ConstTimeCommandPair) == 0x08, "cdc::ConstTimeCommandPair size mismatch");

// Size: 0x04 bytes (TI: 0x5640)
class CineNode {
public:
    void* operator new(size_t size)
    {
        return Alloc::Default()->Alloc(static_cast<unsigned int>(size), kMemTagDefault);
    }

    void operator delete(void* ptr)
    {
        if (ptr != nullptr) {
            Alloc::Default()->Free(ptr);
        }
    }

    CineNode() : m_time(0.0f) {}
    explicit CineNode(float t) : m_time(t) {}

    float GetTime() const { return m_time; }
    float& GetTimeRef() { return m_time; }

    /* 0x00 */ float m_time;
};
static_assert(sizeof(CineNode) == 0x04, "cdc::CineNode size mismatch");

// Size: 0x0c bytes (TI: 0x5231)
class OneAxisNode : public CineNode {
public:
    OneAxisNode() : CineNode(), m_x(0.0f), m_v(0.0f) {}

    float GetX() const { return m_x; }
    float GetV() const { return m_v; }
    float& GetXRef() { return m_x; }
    float& GetVRef() { return m_v; }

    /* 0x04 */ float m_x;
    /* 0x08 */ float m_v;
};
static_assert(sizeof(OneAxisNode) == 0x0c, "cdc::OneAxisNode size mismatch");

// Size: 0x14 bytes (TI: 0x4fa4)
class CommandNode : public CineNode {
public:
    CommandNode() : CineNode() {}
    // 0x005e2930 (PDB: 0x005e5690)
    virtual ~CommandNode() = default;

    const CineCommands& GetCommands() const { return m_commands; }
    CineCommands& GetCommandsRef() { return m_commands; }

    /* 0x08 */ CineCommands m_commands;
};
static_assert(sizeof(CommandNode) == 0x14, "cdc::CommandNode size mismatch");

// MSVC places CineNode at +0x10 inside 16-byte aligned CineThreeDNode after vptr (+0x00).
struct CineThreeDNodeVPtrBase {
    virtual ~CineThreeDNodeVPtrBase() = default;
    uint32_t m_alignPad[3];
};
static_assert(sizeof(CineThreeDNodeVPtrBase) == 0x10, "cdc::CineThreeDNodeVPtrBase size mismatch");

// Size: 0x50 bytes (TI: 0x5011)
class alignas(16) CineThreeDNode : public CineThreeDNodeVPtrBase, public CineNode {
public:
    // 0x005e28c0 (PDB: 0x005e5620)
    CineThreeDNode();
    // 0x005e0470 (PDB)
    CineThreeDNode(const Vector3& nodePos, const Vector3& controlPos, float time);
    // 0x005e04d0 (PDB)
    ~CineThreeDNode() override = default;

    const Vector3& GetNodePos() const { return m_nodePos; }
    const Vector3& GetControlPos() const { return m_controlPos; }
    const CineCommands& GetCommands() const { return m_commands; }
    Vector3& GetNodePosRef() { return m_nodePos; }
    Vector3& GetControlPosRef() { return m_controlPos; }
    CineCommands& GetCommandsRef() { return m_commands; }

    /* 0x20 */ Vector3 m_nodePos;
    /* 0x30 */ Vector3 m_controlPos;
    /* 0x40 */ CineCommands m_commands;
};
static_assert(sizeof(CineThreeDNode) == 0x50, "cdc::CineThreeDNode size mismatch");

// Size: 0x14 bytes (TI: 0x55b6)
class CineSpline {
public:
    // 0x005e56c0 (PDB)
    void* operator new(size_t size)
    {
        return Alloc::Default()->Alloc(static_cast<unsigned int>(size), kMemTagDefault);
    }

    void operator delete(void* ptr)
    {
        if (ptr != nullptr) {
            Alloc::Default()->Free(ptr);
        }
    }

    // 0x005e4fa0 (PDB: 0x005e7cf0)
    CineSpline();
    // 0x005e2aa0 (PDB: 0x005e57c0)
    virtual ~CineSpline();

    virtual CineSplineType GetSplineType() const = 0;

    virtual CineThreeDSpline* AsCineThreeDSpline() { return nullptr; }
    virtual const CineThreeDSpline* AsCineThreeDSpline() const { return nullptr; }
    virtual FOVSpline* AsFOVSpline() { return nullptr; }
    virtual const FOVSpline* AsFOVSpline() const { return nullptr; }
    virtual DirectorSpline* AsDirectorSpline() { return nullptr; }
    virtual const DirectorSpline* AsDirectorSpline() const { return nullptr; }
    virtual MasterCommandSpline* AsMasterCommandSpline() { return nullptr; }
    virtual const MasterCommandSpline* AsMasterCommandSpline() const { return nullptr; }

    virtual bool IsValidFocusTarget() const { return false; }
    virtual bool IsValidCamera() const { return false; }

    virtual int GetCineNodeCount(CinSubSplineType subType) const = 0;
    // 0x005e29c0 (PDB: 0x005e5750)
    virtual int GetCineNodeCount(SplineDescriptor desc) const;

    virtual const CineNode* GetCineNode(CinSubSplineType subType, int nodeIndex) const = 0;
    // 0x005e29d0 (PDB: 0x005e5760)
    virtual const CineNode* GetCineNode(const SplineDescriptor& desc, int nodeIndex) const;
    // 0x005e29e0 (PDB: 0x005e5770)
    virtual const CineNode* GetCineNode(const NodeDescriptor& desc) const;

    virtual CineNode* GetCineNodeRef(CinSubSplineType subType, int nodeIndex) = 0;
    // 0x005e2a00 (PDB: 0x005e5790)
    virtual CineNode* GetCineNodeRef(const SplineDescriptor& desc, int nodeIndex);
    // 0x005e2a10 (PDB: 0x005e57a0)
    virtual CineNode* GetCineNodeRef(const NodeDescriptor& desc);

    virtual void GetTimeCommandPairs(Array<ConstTimeCommandPair>& pairs, float t0, float t1) const
    {
        (void)pairs;
        (void)t0;
        (void)t1;
    }

    virtual void AddNodeToEnd(CinSubSplineType subType) = 0;
    virtual void InsertNodeBefore(CinSubSplineType subType, int index) = 0;
    virtual void DeleteNodes(CinSubSplineType subType, const Array<int>& indices) = 0;
    virtual int GetNumNodesInTrack(CinSubSplineType subType) const = 0;
    virtual float GetTimeOfNode(CinSubSplineType subType, int index) const = 0;

    // 0x005e2c90 (PDB: 0x005e6e80)
    virtual CineCommands* GetCommandsOfNode(CinSubSplineType subType, int index)
    {
        (void)subType;
        (void)index;
        return nullptr;
    }

    // 0x005e2a30 (PDB: 0x005e7950)
    virtual float GetVelGraphValueAtTime(float time, CinSubSplineType subType) const
    {
        (void)time;
        (void)subType;
        return 0.0f;
    }

    // 0x005e2a40 (PDB: 0x004c3790)
    virtual bool GetVelGraphBounds(float& minVal, float& maxVal) const
    {
        (void)minVal;
        (void)maxVal;
        return false;
    }

    virtual void GetNodeTimes(Array<float>& times, CinSubSplineType subType) const = 0;
    virtual void InsertTimeSelection(float t0, float t1) = 0;
    virtual void DeleteTimeSelection(float t0, float t1) = 0;

    // 0x004693a0 / 0x00450370
    virtual void ApplySpatialOffset(const Matrix& mat) { (void)mat; }

    virtual float CalcEndTime() const = 0;
    // 0x005e4900 (PDB: 0x005e7640)
    virtual void RefreshInstances();

    uint32_t GetInstanceCount() const { return m_instances.size; }
    CineSplineInstance* GetInstance(uint32_t i) const { return m_instances[i]; }
    // 0x00477a10 (PDB: 0x005e7d10)
    void AddInstance(CineSplineInstance* pInstance);
    // 0x005e56e0 (PDB: 0x005f9810)
    void RemoveInstance(CineSplineInstance* pInstance);

    /* 0x04 */ Array<CineSplineInstance*> m_instances;
    /* 0x10 */ float m_endTime;
};
static_assert(sizeof(CineSpline) == 0x14, "cdc::CineSpline size mismatch");

// Templated spline node array operations matching CineSpline.obj / CineLoader.obj
template <typename NodeT>
void InsertTimeSelection(Array<NodeT*>& nodes, float t0, float t1)
{
    const float delta = t1 - t0;
    for (uint32_t i = 0; i < nodes.size; ++i) {
        if (nodes[i]->m_time >= t0) {
            nodes[i]->m_time += delta;
        }
    }
}

template <typename NodeT>
void DeleteTimeSelection(Array<NodeT*>& nodes, float t0, float t1)
{
    const float delta = t1 - t0;
    for (uint32_t i = 0; i < nodes.size; ++i) {
        if (nodes[i]->m_time >= t0) {
            if (nodes[i]->m_time <= t1) {
                nodes[i]->m_time = t0;
            } else {
                nodes[i]->m_time -= delta;
            }
        }
    }
}

template <typename NodeT>
void AddNodeToEnd(Array<NodeT*>& nodes, NodeT* newNode)
{
    if (nodes.size == 0) {
        newNode->m_time = 0.0f;
    } else {
        newNode->m_time = nodes[nodes.size - 1]->m_time + 1.0f;
    }
    nodes.push_back(newNode);
}

template <typename NodeT>
void InsertNodeBefore(Array<NodeT*>& nodes, int index, NodeT* newNode)
{
    if (nodes.size == 0) {
        newNode->m_time = 0.0f;
        nodes.push_back(newNode);
        return;
    }
    if (index <= 0) {
        newNode->m_time = nodes[0]->m_time * 0.5f;
        nodes.insert(nodes.begin(), &newNode, &newNode + 1);
        return;
    }
    if (static_cast<uint32_t>(index) < nodes.size) {
        newNode->m_time = (nodes[index - 1]->m_time + nodes[index]->m_time) * 0.5f;
        nodes.insert(nodes.begin() + index, &newNode, &newNode + 1);
        return;
    }
    nodes.push_back(newNode);
}

template <typename NodeT>
void DeleteNodes(Array<NodeT*>& nodes, const Array<int>& indices)
{
    int curIdx = 0;
    NodeT** it = nodes.begin();
    while (it != nodes.end()) {
        bool found = false;
        for (uint32_t j = 0; j < indices.size; ++j) {
            if (indices[j] == curIdx) {
                found = true;
                break;
            }
        }
        if (found) {
            delete *it;
            it = nodes.erase(it, it + 1);
        } else {
            ++it;
        }
        ++curIdx;
    }
}

template <typename NodeT>
void GetNodeTimes(Array<float>& times, const Array<NodeT*>& nodes)
{
    times.clear();
    for (uint32_t i = 0; i < nodes.size; ++i) {
        times.push_back(nodes[i]->m_time);
    }
}

// Size: 0x20 bytes (TI: 0x4fd6 / 0x5132)
template <typename NodeT>
class OneTrackSpline : public CineSpline {
public:
    OneTrackSpline() = default;

    ~OneTrackSpline() override
    {
        Clear();
    }

    void Clear()
    {
        for (uint32_t i = 0; i < m_nodes.size; ++i) {
            delete m_nodes[i];
        }
        m_nodes.clear();
    }

    void DeleteNodes(CinSubSplineType /*subType*/, const Array<int>& indices) override
    {
        cdc::DeleteNodes<NodeT>(m_nodes, indices);
    }

    int GetNumNodesInTrack(CinSubSplineType /*subType*/) const override
    {
        return static_cast<int>(m_nodes.size);
    }

    float GetTimeOfNode(CinSubSplineType /*subType*/, int index) const override
    {
        if (static_cast<uint32_t>(index) < m_nodes.size) {
            return m_nodes[index]->m_time;
        }
        return 0.0f;
    }

    void GetNodeTimes(Array<float>& times, CinSubSplineType /*subType*/) const override
    {
        cdc::GetNodeTimes<NodeT>(times, m_nodes);
    }

    void InsertTimeSelection(float t0, float t1) override
    {
        cdc::InsertTimeSelection<NodeT>(m_nodes, t0, t1);
    }

    void DeleteTimeSelection(float t0, float t1) override
    {
        cdc::DeleteTimeSelection<NodeT>(m_nodes, t0, t1);
    }

    float CalcEndTime() const override
    {
        if (m_nodes.size == 0) {
            return 0.0f;
        }
        return m_nodes[m_nodes.size - 1]->m_time;
    }

    virtual void AddNode(NodeT* node)
    {
        m_nodes.push_back(node);
    }

    int GetCineNodeCount(CinSubSplineType /*subType*/) const override
    {
        return static_cast<int>(m_nodes.size);
    }

    const CineNode* GetCineNode(CinSubSplineType /*subType*/, int nodeIndex) const override
    {
        if (nodeIndex >= 0 && static_cast<uint32_t>(nodeIndex) < m_nodes.size) {
            return m_nodes[nodeIndex];
        }
        return nullptr;
    }

    CineNode* GetCineNodeRef(CinSubSplineType /*subType*/, int nodeIndex) override
    {
        if (nodeIndex >= 0 && static_cast<uint32_t>(nodeIndex) < m_nodes.size) {
            return m_nodes[nodeIndex];
        }
        return nullptr;
    }

    const Array<NodeT*>& GetNodes() const { return m_nodes; }
    Array<NodeT*>& GetNodesRef() { return m_nodes; }
    const NodeT* GetNode(int index) const { return m_nodes[index]; }
    NodeT* GetNodeRef(int index) { return m_nodes[index]; }

    /* 0x14 */ Array<NodeT*> m_nodes;
};
static_assert(sizeof(OneTrackSpline<CommandNode>) == 0x20, "cdc::OneTrackSpline<CommandNode> size mismatch");
static_assert(sizeof(OneTrackSpline<OneAxisNode>) == 0x20, "cdc::OneTrackSpline<OneAxisNode> size mismatch");

// Size: 0x20 bytes (TI: 0x55c5)
class CommandSpline : public OneTrackSpline<CommandNode> {
public:
    CommandSpline() = default;
    ~CommandSpline() override = default;

    // 0x005e5f30 (PDB: 0x005e8c70)
    void GetTimeCommandPairs(Array<ConstTimeCommandPair>& pairs, float t0, float t1) const override;
    // 0x005e4a90 (PDB: 0x005e77d0)
    CineCommands* GetCommandsOfNode(CinSubSplineType subType, int index) override;
    // 0x005e5980 (PDB: 0x005e86c0)
    void AddNodeToEnd(CinSubSplineType subType) override;
    // 0x005e5c00 (PDB: 0x005e8940)
    void InsertNodeBefore(CinSubSplineType subType, int index) override;
};
static_assert(sizeof(CommandSpline) == 0x20, "cdc::CommandSpline size mismatch");

// Size: 0x20 bytes (TI: 0x52fb)
class FOVSpline : public OneTrackSpline<OneAxisNode> {
public:
    static constexpr float kDefaultFOV = 1.3089969158172607f; // 0x00f184ac

    FOVSpline() = default;
    ~FOVSpline() override = default;

    // 0x005c09a0 (PDB: 0x005c3140)
    CineSplineType GetSplineType() const override { return TypeFOVSpline; }
    FOVSpline* AsFOVSpline() override { return this; }
    const FOVSpline* AsFOVSpline() const override { return this; }

    // 0x005e50a0 (PDB: 0x005e7e30)
    void AddNodeToEnd(CinSubSplineType subType) override;
    // 0x005e5c60 (PDB: 0x005e89a0)
    void InsertNodeBefore(CinSubSplineType subType, int index) override;

    // 0x005e2a30 (PDB: 0x005e7950)
    float GetVelGraphValueAtTime(float time, CinSubSplineType subType) const override
    {
        (void)time;
        (void)subType;
        return 0.0f;
    }

    // 0x005e43d0 (PDB: 0x005e7110)
    bool GetVelGraphBounds(float& minVal, float& maxVal) const override;
};
static_assert(sizeof(FOVSpline) == 0x20, "cdc::FOVSpline size mismatch");

// Size: 0x20 bytes (TI: 0x552d)
class DirectorSpline : public CommandSpline {
public:
    DirectorSpline() = default;
    ~DirectorSpline() override = default;

    // 0x0040f810 (PDB: 0x005e6180)
    CineSplineType GetSplineType() const override { return TypeDirectorSpline; }
    DirectorSpline* AsDirectorSpline() override { return this; }
    const DirectorSpline* AsDirectorSpline() const override { return this; }
};
static_assert(sizeof(DirectorSpline) == 0x20, "cdc::DirectorSpline size mismatch");

// Size: 0x20 bytes (TI: 0x53cc)
class MasterCommandSpline : public CommandSpline {
public:
    MasterCommandSpline() = default;
    ~MasterCommandSpline() override = default;

    // 0x005e2e30 (PDB: 0x005e5b90)
    CineSplineType GetSplineType() const override { return TypeMasterCommandSpline; }
    MasterCommandSpline* AsMasterCommandSpline() override { return this; }
    const MasterCommandSpline* AsMasterCommandSpline() const override { return this; }
};
static_assert(sizeof(MasterCommandSpline) == 0x20, "cdc::MasterCommandSpline size mismatch");

// Size: 0x64 bytes (TI: 0x53a8)
class CineThreeDSpline : public CineSpline {
public:
    // 0x005e55c0 (PDB: 0x005e8350)
    CineThreeDSpline();
    // 0x005e4e00 (PDB: 0x005e7b50)
    ~CineThreeDSpline() override;

    // 0x005e4670 (PDB: 0x005e73b0)
    void Clear();

    // 0x005dbcb0 (PDB: 0x005de7c0)
    CineSplineType GetSplineType() const override { return TypeCineThreeDSpline; }
    CineThreeDSpline* AsCineThreeDSpline() override { return this; }
    const CineThreeDSpline* AsCineThreeDSpline() const override { return this; }

    bool IsValidFocusTarget() const override { return true; }
    bool IsValidCamera() const override { return true; }

    // 0x005e4750 (PDB: 0x005e7490)
    int GetCineNodeCount(CinSubSplineType subType) const override;
    // 0x005e4790 (PDB: 0x005e74d0)
    const CineNode* GetCineNode(CinSubSplineType subType, int nodeIndex) const override;
    // 0x005e4790 (PDB: 0x005e74d0)
    CineNode* GetCineNodeRef(CinSubSplineType subType, int nodeIndex) override;

    // 0x005e5d30 (PDB: 0x005e8a70)
    void GetTimeCommandPairs(Array<ConstTimeCommandPair>& pairs, float t0, float t1) const override;
    // 0x005e5780 (PDB: 0x005e84c0)
    void AddNodeToEnd(CinSubSplineType subType) override;
    // 0x005e59e0 (PDB: 0x005e8720)
    void InsertNodeBefore(CinSubSplineType subType, int index) override;
    // 0x005e5cc0 (PDB: 0x005e8a00)
    void DeleteNodes(CinSubSplineType subType, const Array<int>& indices) override;
    // 0x005e4990 (PDB: 0x005e76d0)
    int GetNumNodesInTrack(CinSubSplineType subType) const override;
    // 0x005e49d0 (PDB: 0x005e7710)
    float GetTimeOfNode(CinSubSplineType subType, int index) const override;
    // 0x005e4a50 (PDB: 0x005e7790)
    CineCommands* GetCommandsOfNode(CinSubSplineType subType, int index) override;
    // 0x005e4b50 (PDB: 0x005e7890)
    float GetVelGraphValueAtTime(float time, CinSubSplineType subType) const override;
    // 0x005e5fb0 (PDB: 0x005e8cf0)
    void GetNodeTimes(Array<float>& times, CinSubSplineType subType) const override;
    // 0x005e4ab0 (PDB: 0x005e77f0)
    void InsertTimeSelection(float t0, float t1) override;
    // 0x005e4b00 (PDB: 0x005e7840)
    void DeleteTimeSelection(float t0, float t1) override;
    // 0x005e4ef0 (PDB: 0x005e7c40)
    void ApplySpatialOffset(const Matrix& mat) override;
    // 0x005e4830 (PDB: 0x005e7570)
    float CalcEndTime() const override;

    // 0x005e4ed0 (PDB: 0x005e7c20)
    virtual CineActor GetActorClass() const { return m_actorClass; }
    // 0x005e4ee0 (PDB: 0x005e7c30)
    virtual CineActor& GetActorClassRef() { return m_actorClass; }

    int GetFocusSpline() const { return m_focusSpline; }
    int& GetFocusSplineRef() { return m_focusSpline; }
    int GetCloneSource() const { return m_cloneSource; }
    int& GetCloneSourceRef() { return m_cloneSource; }
    const Color& GetColor() const { return m_color; }
    Color& GetColorRef() { return m_color; }
    bool GetExpand() const { return m_expand; }
    bool& GetExpandRef() { return m_expand; }
    bool GetClone() const { return m_clone; }
    bool& GetCloneRef() { return m_clone; }
    bool GetCloneLocation() const { return m_cloneLocation; }
    bool& GetCloneLocationRef() { return m_cloneLocation; }

    const Array<CineThreeDNode*>& GetPoints() const { return m_points; }
    Array<CineThreeDNode*>& GetPointsRef() { return m_points; }
    const CineThreeDNode* GetPoint(int i) const { return m_points[i]; }
    CineThreeDNode* GetPointRef(int i) { return m_points[i]; }

    const Array<OneAxisNode*>& GetRollNodes() const { return m_rollNodes; }
    Array<OneAxisNode*>& GetRollNodesRef() { return m_rollNodes; }
    const OneAxisNode* GetRollNode(int i) const { return m_rollNodes[i]; }
    OneAxisNode* GetRollNodeRef(int i) { return m_rollNodes[i]; }

    const Array<CineThreeDNode*>& GetScaleNodes() const { return m_scaleNodes; }
    Array<CineThreeDNode*>& GetScaleNodesRef() { return m_scaleNodes; }
    const CineThreeDNode* GetScaleNode(int i) const { return m_scaleNodes[i]; }
    CineThreeDNode* GetScaleNodeRef(int i) { return m_scaleNodes[i]; }

    const Array<CommandNode*>& GetCommandNodes() const { return m_commandNodes; }
    Array<CommandNode*>& GetCommandNodesRef() { return m_commandNodes; }
    const CommandNode* GetCommandNode(int i) const { return m_commandNodes[i]; }
    CommandNode* GetCommandNodeRef(int i) { return m_commandNodes[i]; }

    /* 0x14 */ int m_focusSpline;
    /* 0x18 */ int m_cloneSource;
    /* 0x1c */ Array<CineThreeDNode*> m_points;
    /* 0x28 */ Array<OneAxisNode*> m_rollNodes;
    /* 0x34 */ Array<CineThreeDNode*> m_scaleNodes;
    /* 0x40 */ Array<CommandNode*> m_commandNodes;
    /* 0x4c */ Color m_color;
    /* 0x5c */ CineActor m_actorClass;
    /* 0x60 */ bool m_expand;
    /* 0x61 */ bool m_clone;
    /* 0x62 */ bool m_cloneLocation;
};
static_assert(sizeof(CineThreeDSpline) == 0x64, "cdc::CineThreeDSpline size mismatch");

// Size: 0x80 bytes (TI: 0x5571)
class alignas(16) CineData : public RCObject {
public:
    static constexpr uint32_t kFormatVersion = 2;

    CineData();
    // 0x005e4fc0 (PDB: 0x005e7d50)
    ~CineData() override;

    // 0x005e4930 (PDB: 0x005e7670)
    virtual void RefreshInstances();

    const char* GetName() const { return m_pName; }
    const char*& GetNameRef() { return m_pName; }
    int GetID() const { return m_id; }
    int& GetIDRef() { return m_id; }
    void SetStringBuffer(char* buf) { m_pStringBuffer = buf; }

    // 0x005e4960 (PDB: 0x005e76a0)
    CineThreeDSpline* GetSplineByID(const int& id);

    uint32_t GetInstanceCount() const { return m_instances.size; }
    CineDataInstance* GetInstance(uint32_t i) const { return m_instances[i]; }
    // 0x005e5060 (PDB: 0x005e7df0)
    void AddInstance(CineDataInstance* pInstance);
    // 0x005e5730 (PDB: 0x005e8470)
    void RemoveInstance(CineDataInstance* pInstance);

    MasterCommandSpline* GetMasterCommandSpline();
    void ApplySpatialOffset(const Matrix& mat);
    // 0x005e5670 (PDB: 0x005e8400)
    void CalcEndTime();

    float GetEndTime() const { return m_endTime; }
    float& GetEndTimeRef() { return m_endTime; }
    bool GetEdited() const { return m_edited; }
    bool& GetEditedRef() { return m_edited; }
    void SetEdited(bool edited) { m_edited = edited; }

    const Array<CineSpline*>& GetSplines() const { return m_splines; }
    Array<CineSpline*>& GetSplinesRef() { return m_splines; }
    const CineSpline* GetSpline(int i) const { return m_splines[i]; }
    CineSpline* GetSplineRef(int i) { return m_splines[i]; }

    /* 0x08 */ int m_streamUnitID;
    /* 0x10 */ Matrix m_matSpawningOffset;
    /* 0x50 */ const char* m_pName;
    /* 0x54 */ int m_id;
    /* 0x58 */ float m_endTime;
    /* 0x5c */ Array<CineSpline*> m_splines;
    /* 0x68 */ bool m_edited;
    /* 0x6c */ Array<CineDataInstance*> m_instances;
    /* 0x78 */ char* m_pStringBuffer;
};
static_assert(sizeof(CineData) == 0x80, "cdc::CineData size mismatch");

// 0x005e4150 (PDB: 0x005e6e90)
void GetPosAndVelOnSplineSegment(
    const CineThreeDNode* pNode0,
    const CineThreeDNode* pNode1,
    float time,
    Vector3& pos,
    Vector3& vel);

// 0x005e42f0 (PDB: 0x005e7030)
void GetOneAxisXAndVOnSplineSegment(
    const OneAxisNode* pNode0,
    const OneAxisNode* pNode1,
    float time,
    float& x,
    float& v);

} // namespace cdc

#endif // CDC_CINE_SPLINE_H
