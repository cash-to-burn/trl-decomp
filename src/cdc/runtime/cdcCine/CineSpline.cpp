#include "cdc/runtime/cdcCine/CineSpline.h"
#include "cdc/runtime/cdcCine/CineSplineInstance.h"

namespace cdc {

namespace {
constexpr float kMinSplineDt = 2.938735877055719e-39f; // 0x00200000 at 0x00f07924
}

// 0x005e4da0 (PDB: 0x005e7af0 / ??1CineCommands@cdc@@QAE@XZ)
CineCommands::~CineCommands()
{
    for (uint32_t i = 0; i < m_cineCommands.size; ++i) {
        if (m_cineCommands[i] != nullptr) {
            delete m_cineCommands[i];
        }
    }
}

// 0x005e28c0 (PDB: 0x005e5620 / ??0CineThreeDNode@cdc@@QAE@XZ)
CineThreeDNode::CineThreeDNode()
    : CineNode(0.0f)
    , m_nodePos(Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f))
    , m_controlPos(Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f))
{
}

// 0x005e0470 (PDB)
CineThreeDNode::CineThreeDNode(const Vector3& nodePos, const Vector3& controlPos, float time)
    : CineNode(time)
    , m_nodePos(nodePos)
    , m_controlPos(controlPos)
{
}

// 0x005e4fa0 (PDB: 0x005e7cf0 / ??0CineSpline@cdc@@QAE@XZ)
CineSpline::CineSpline()
    : m_endTime(0.0f)
{
}

// 0x005e2aa0 (PDB: 0x005e57c0)
CineSpline::~CineSpline() = default;

// 0x005e29c0 (PDB: 0x005e5750)
int CineSpline::GetCineNodeCount(SplineDescriptor desc) const
{
    return GetCineNodeCount(desc.m_subSplineType);
}

// 0x005e29d0 (PDB: 0x005e5760)
const CineNode* CineSpline::GetCineNode(const SplineDescriptor& desc, int nodeIndex) const
{
    return GetCineNode(desc.m_subSplineType, nodeIndex);
}

// 0x005e29e0 (PDB: 0x005e5770)
const CineNode* CineSpline::GetCineNode(const NodeDescriptor& desc) const
{
    return GetCineNode(desc.m_spline, desc.m_nodeIndex);
}

// 0x005e2a00 (PDB: 0x005e5790)
CineNode* CineSpline::GetCineNodeRef(const SplineDescriptor& desc, int nodeIndex)
{
    return GetCineNodeRef(desc.m_subSplineType, nodeIndex);
}

// 0x005e2a10 (PDB: 0x005e57a0)
CineNode* CineSpline::GetCineNodeRef(const NodeDescriptor& desc)
{
    return GetCineNodeRef(desc.m_spline, desc.m_nodeIndex);
}

// 0x005e4900 (PDB: 0x005e7640 / ?RefreshInstances@CineSpline@cdc@@UAEXXZ)
void CineSpline::RefreshInstances()
{
    for (uint32_t i = 0; i < m_instances.size; ++i) {
        m_instances[i]->Refresh();
    }
}

// 0x00477a10 (PDB: 0x005e7d10 / ?AddInstance@CineSpline@cdc@@QAEXPAVCineSplineInstance@2@@Z)
void CineSpline::AddInstance(CineSplineInstance* pInstance)
{
    m_instances.push_back(pInstance);
}

// 0x005e56e0 (PDB: 0x005f9810 / ?RemoveInstance@CineSpline@cdc@@QAEXPAVCineSplineInstance@2@@Z)
void CineSpline::RemoveInstance(CineSplineInstance* pInstance)
{
    for (Cursor<Array<CineSplineInstance*>> cur(m_instances); !cur.AtEnd(); ++cur) {
        if (*cur == pInstance) {
            cur.Erase();
            break;
        }
    }
}

// 0x005e5f30 (PDB: 0x005e8c70 / ?GetTimeCommandPairs@CommandSpline@cdc@@UBEXAAV?$Array@UConstTimeCommandPair@cdc@@@2@MM@Z)
void CommandSpline::GetTimeCommandPairs(Array<ConstTimeCommandPair>& pairs, float /*t0*/, float /*t1*/) const
{
    pairs.clear();
    for (uint32_t i = 0; i < m_nodes.size; ++i) {
        ConstTimeCommandPair pair;
        pair.m_time = m_nodes[i]->m_time;
        pair.m_pCommands = &m_nodes[i]->m_commands;
        pairs.push_back(pair);
    }
}

// 0x005e4a90 (PDB: 0x005e77d0 / ?GetCommandsOfNode@CommandSpline@cdc@@UAEPAVCineCommands@2@W4CinSubSplineType@2@H@Z)
CineCommands* CommandSpline::GetCommandsOfNode(CinSubSplineType /*subType*/, int index)
{
    if (m_nodes.size != 0) {
        return &m_nodes[index]->m_commands;
    }
    return nullptr;
}

// 0x005e5980 (PDB: 0x005e86c0 / ?AddNodeToEnd@CommandSpline@cdc@@UAEXW4CinSubSplineType@2@@Z)
void CommandSpline::AddNodeToEnd(CinSubSplineType /*subType*/)
{
    CommandNode* node = new CommandNode();
    cdc::AddNodeToEnd<CommandNode>(m_nodes, node);
}

// 0x005e5c00 (PDB: 0x005e8940 / ?InsertNodeBefore@CommandSpline@cdc@@UAEXW4CinSubSplineType@2@H@Z)
void CommandSpline::InsertNodeBefore(CinSubSplineType /*subType*/, int index)
{
    CommandNode* node = new CommandNode();
    cdc::InsertNodeBefore<CommandNode>(m_nodes, index, node);
}

// 0x005e50a0 (PDB: 0x005e7e30 / ?AddNodeToEnd@FOVSpline@cdc@@UAEXW4CinSubSplineType@2@@Z)
void FOVSpline::AddNodeToEnd(CinSubSplineType /*subType*/)
{
    OneAxisNode* node = new OneAxisNode();
    node->m_x = kDefaultFOV;
    cdc::AddNodeToEnd<OneAxisNode>(m_nodes, node);
}

// 0x005e5c60 (PDB: 0x005e89a0 / ?InsertNodeBefore@FOVSpline@cdc@@UAEXW4CinSubSplineType@2@H@Z)
void FOVSpline::InsertNodeBefore(CinSubSplineType /*subType*/, int index)
{
    OneAxisNode* node = new OneAxisNode();
    node->m_x = kDefaultFOV;
    cdc::InsertNodeBefore<OneAxisNode>(m_nodes, index, node);
}

// 0x005e43d0 (PDB: 0x005e7110 / ?GetVelGraphBounds@FOVSpline@cdc@@UBE_NAAM0@Z)
bool FOVSpline::GetVelGraphBounds(float& minVal, float& maxVal) const
{
    minVal = 5.0f;
    maxVal = 170.0f;
    return true;
}

// 0x005e55c0 (PDB: 0x005e8350 / ??0CineThreeDSpline@cdc@@QAE@XZ)
CineThreeDSpline::CineThreeDSpline()
    : CineSpline()
    , m_focusSpline(0)
    , m_cloneSource(0)
    , m_expand(false)
    , m_clone(false)
    , m_cloneLocation(false)
{
    m_color.r = 0.0f;
    m_color.g = 1.0f;
    m_color.b = 0.0f;
    m_color.a = 1.0f;
    m_actorClass.m_id = -1;
}

// 0x005e4e00 (PDB: 0x005e7b50 / ??1CineThreeDSpline@cdc@@UAE@XZ)
CineThreeDSpline::~CineThreeDSpline()
{
    Clear();
}

// 0x005e4670 (PDB: 0x005e73b0 / ?Clear@CineThreeDSpline@cdc@@QAEXXZ)
void CineThreeDSpline::Clear()
{
    for (uint32_t i = 0; i < m_points.size; ++i) {
        if (m_points[i] != nullptr) {
            delete m_points[i];
        }
    }
    for (uint32_t i = 0; i < m_rollNodes.size; ++i) {
        delete m_rollNodes[i];
    }
    for (uint32_t i = 0; i < m_scaleNodes.size; ++i) {
        if (m_scaleNodes[i] != nullptr) {
            delete m_scaleNodes[i];
        }
    }
    for (uint32_t i = 0; i < m_commandNodes.size; ++i) {
        if (m_commandNodes[i] != nullptr) {
            delete m_commandNodes[i];
        }
    }
    m_expand = false;
    m_clone = false;
    m_cloneLocation = false;
}

// 0x005e4750 (PDB: 0x005e7490 / ?GetCineNodeCount@CineThreeDSpline@cdc@@UBEHW4CinSubSplineType@2@@Z)
int CineThreeDSpline::GetCineNodeCount(CinSubSplineType subType) const
{
    switch (subType) {
    case CSST_3D:
        return static_cast<int>(m_points.size);
    case CSST_ROLL:
        return static_cast<int>(m_rollNodes.size);
    case CSST_SCALE:
        return static_cast<int>(m_scaleNodes.size);
    case CSST_COMMAND:
        return static_cast<int>(m_commandNodes.size);
    default:
        return 0;
    }
}

// 0x005e4790 (PDB: 0x005e74d0 / ?GetCineNode@CineThreeDSpline@cdc@@UBEPBVCineNode@2@W4CinSubSplineType@2@H@Z)
const CineNode* CineThreeDSpline::GetCineNode(CinSubSplineType subType, int nodeIndex) const
{
    switch (subType) {
    case CSST_3D:
        if (nodeIndex >= 0 && static_cast<uint32_t>(nodeIndex) < m_points.size) {
            return m_points[nodeIndex];
        }
        return nullptr;
    case CSST_ROLL:
        if (nodeIndex >= 0 && static_cast<uint32_t>(nodeIndex) < m_rollNodes.size) {
            return m_rollNodes[nodeIndex];
        }
        return nullptr;
    case CSST_SCALE:
        if (nodeIndex >= 0 && static_cast<uint32_t>(nodeIndex) < m_scaleNodes.size) {
            return m_scaleNodes[nodeIndex];
        }
        return nullptr;
    case CSST_COMMAND:
        if (nodeIndex >= 0 && static_cast<uint32_t>(nodeIndex) < m_commandNodes.size) {
            return m_commandNodes[nodeIndex];
        }
        return nullptr;
    default:
        return nullptr;
    }
}

// 0x005e4790 (PDB: 0x005e74d0 / ?GetCineNodeRef@CineThreeDSpline@cdc@@UAEPAVCineNode@2@W4CinSubSplineType@2@H@Z)
CineNode* CineThreeDSpline::GetCineNodeRef(CinSubSplineType subType, int nodeIndex)
{
    return const_cast<CineNode*>(static_cast<const CineThreeDSpline*>(this)->GetCineNode(subType, nodeIndex));
}

// 0x005e5d30 (PDB: 0x005e8a70 / ?GetTimeCommandPairs@CineThreeDSpline@cdc@@UBEXAAV?$Array@UConstTimeCommandPair@cdc@@@2@MM@Z)
void CineThreeDSpline::GetTimeCommandPairs(Array<ConstTimeCommandPair>& pairs, float t0, float t1) const
{
    pairs.clear();

    CineThreeDNode* const* ptIt = m_points.begin();
    CineThreeDNode* const* const ptEnd = m_points.end();
    while (ptIt != ptEnd && (*ptIt)->m_time < t0) {
        ++ptIt;
    }

    CommandNode* const* cmdIt = m_commandNodes.begin();
    CommandNode* const* const cmdEnd = m_commandNodes.end();
    while (cmdIt != cmdEnd && (*cmdIt)->m_time < t0) {
        ++cmdIt;
    }

    while (ptIt != ptEnd) {
        if (cmdIt != cmdEnd) {
            if ((*ptIt)->m_time <= (*cmdIt)->m_time) {
                if ((*ptIt)->m_time > t1) {
                    return;
                }
                ConstTimeCommandPair pair;
                pair.m_time = (*ptIt)->m_time;
                pair.m_pCommands = &(*ptIt)->m_commands;
                pairs.push_back(pair);
                ++ptIt;
            } else {
                if ((*cmdIt)->m_time > t1) {
                    return;
                }
                ConstTimeCommandPair pair;
                pair.m_time = (*cmdIt)->m_time;
                pair.m_pCommands = &(*cmdIt)->m_commands;
                pairs.push_back(pair);
                ++cmdIt;
            }
        } else {
            if ((*ptIt)->m_time > t1) {
                return;
            }
            ConstTimeCommandPair pair;
            pair.m_time = (*ptIt)->m_time;
            pair.m_pCommands = &(*ptIt)->m_commands;
            pairs.push_back(pair);
            ++ptIt;
        }
    }

    while (cmdIt != cmdEnd) {
        if ((*cmdIt)->m_time > t1) {
            return;
        }
        ConstTimeCommandPair pair;
        pair.m_time = (*cmdIt)->m_time;
        pair.m_pCommands = &(*cmdIt)->m_commands;
        pairs.push_back(pair);
        ++cmdIt;
    }
}

// 0x005e5780 (PDB: 0x005e84c0 / ?AddNodeToEnd@CineThreeDSpline@cdc@@UAEXW4CinSubSplineType@2@@Z)
void CineThreeDSpline::AddNodeToEnd(CinSubSplineType subType)
{
    switch (subType) {
    case CSST_3D: {
        CineThreeDNode* node = new CineThreeDNode(
            Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f),
            Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f),
            0.0f);
        cdc::AddNodeToEnd<CineThreeDNode>(m_points, node);
        break;
    }
    case CSST_ROLL: {
        OneAxisNode* node = new OneAxisNode();
        cdc::AddNodeToEnd<OneAxisNode>(m_rollNodes, node);
        break;
    }
    case CSST_SCALE: {
        CineThreeDNode* node = new CineThreeDNode(
            Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f),
            Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f),
            0.0f);
        cdc::AddNodeToEnd<CineThreeDNode>(m_scaleNodes, node);
        break;
    }
    case CSST_COMMAND: {
        CommandNode* node = new CommandNode();
        cdc::AddNodeToEnd<CommandNode>(m_commandNodes, node);
        break;
    }
    default:
        break;
    }
}

// 0x005e59e0 (PDB: 0x005e8720 / ?InsertNodeBefore@CineThreeDSpline@cdc@@UAEXW4CinSubSplineType@2@H@Z)
void CineThreeDSpline::InsertNodeBefore(CinSubSplineType subType, int index)
{
    switch (subType) {
    case CSST_3D: {
        CineThreeDNode* node = new CineThreeDNode(
            Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f),
            Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f),
            0.0f);
        cdc::InsertNodeBefore<CineThreeDNode>(m_points, index, node);
        break;
    }
    case CSST_ROLL: {
        OneAxisNode* node = new OneAxisNode();
        cdc::InsertNodeBefore<OneAxisNode>(m_rollNodes, index, node);
        break;
    }
    case CSST_SCALE: {
        CineThreeDNode* node = new CineThreeDNode(
            Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f),
            Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f),
            0.0f);
        cdc::InsertNodeBefore<CineThreeDNode>(m_scaleNodes, index, node);
        break;
    }
    case CSST_COMMAND: {
        CommandNode* node = new CommandNode();
        cdc::InsertNodeBefore<CommandNode>(m_commandNodes, index, node);
        break;
    }
    default:
        break;
    }
}

// 0x005e5cc0 (PDB: 0x005e8a00 / ?DeleteNodes@CineThreeDSpline@cdc@@UAEXW4CinSubSplineType@2@ABV?$Array@H@2@@Z)
void CineThreeDSpline::DeleteNodes(CinSubSplineType subType, const Array<int>& indices)
{
    switch (subType) {
    case CSST_3D:
        cdc::DeleteNodes<CineThreeDNode>(m_points, indices);
        break;
    case CSST_ROLL:
        cdc::DeleteNodes<OneAxisNode>(m_rollNodes, indices);
        break;
    case CSST_SCALE:
        cdc::DeleteNodes<CineThreeDNode>(m_scaleNodes, indices);
        break;
    case CSST_COMMAND:
        cdc::DeleteNodes<CommandNode>(m_commandNodes, indices);
        break;
    default:
        break;
    }
}

// 0x005e4990 (PDB: 0x005e76d0 / ?GetNumNodesInTrack@CineThreeDSpline@cdc@@UBEHW4CinSubSplineType@2@@Z)
int CineThreeDSpline::GetNumNodesInTrack(CinSubSplineType subType) const
{
    return GetCineNodeCount(subType);
}

// 0x005e49d0 (PDB: 0x005e7710 / ?GetTimeOfNode@CineThreeDSpline@cdc@@UBEMW4CinSubSplineType@2@H@Z)
float CineThreeDSpline::GetTimeOfNode(CinSubSplineType subType, int index) const
{
    switch (subType) {
    case CSST_3D:
        if (m_points.size != 0) {
            return m_points[index]->m_time;
        }
        return 0.0f;
    case CSST_ROLL:
        if (m_rollNodes.size != 0) {
            return m_rollNodes[index]->m_time;
        }
        return 0.0f;
    case CSST_SCALE:
        if (m_scaleNodes.size != 0) {
            return m_scaleNodes[index]->m_time;
        }
        return 0.0f;
    case CSST_COMMAND:
        if (m_commandNodes.size != 0) {
            return m_commandNodes[index]->m_time;
        }
        return 0.0f;
    default:
        return 0.0f;
    }
}

// 0x005e4a50 (PDB: 0x005e7790 / ?GetCommandsOfNode@CineThreeDSpline@cdc@@UAEPAVCineCommands@2@W4CinSubSplineType@2@H@Z)
CineCommands* CineThreeDSpline::GetCommandsOfNode(CinSubSplineType subType, int index)
{
    if (subType == CSST_3D) {
        if (m_points.size != 0) {
            return &m_points[index]->m_commands;
        }
    } else if (subType == CSST_COMMAND) {
        if (m_commandNodes.size != 0) {
            return &m_commandNodes[index]->m_commands;
        }
    }
    return nullptr;
}

// 0x005e4b50 (PDB: 0x005e7890 / ?GetVelGraphValueAtTime@CineThreeDSpline@cdc@@UBEMMW4CinSubSplineType@2@@Z)
float CineThreeDSpline::GetVelGraphValueAtTime(float /*time*/, CinSubSplineType subType) const
{
    if (subType == CSST_3D) {
        return Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f).Len3();
    }
    if (subType == CSST_SCALE) {
        return Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f).Len3();
    }
    return 0.0f;
}

// 0x005e5fb0 (PDB: 0x005e8cf0 / ?GetNodeTimes@CineThreeDSpline@cdc@@UBEXAAV?$Array@M@2@W4CinSubSplineType@2@@Z)
void CineThreeDSpline::GetNodeTimes(Array<float>& times, CinSubSplineType subType) const
{
    switch (subType) {
    case CSST_3D:
        cdc::GetNodeTimes<CineThreeDNode>(times, m_points);
        break;
    case CSST_ROLL:
        cdc::GetNodeTimes<OneAxisNode>(times, m_rollNodes);
        break;
    case CSST_SCALE:
        cdc::GetNodeTimes<CineThreeDNode>(times, m_scaleNodes);
        break;
    case CSST_COMMAND:
        cdc::GetNodeTimes<CommandNode>(times, m_commandNodes);
        break;
    default:
        break;
    }
}

// 0x005e4ab0 (PDB: 0x005e77f0 / ?InsertTimeSelection@CineThreeDSpline@cdc@@UAEXMM@Z)
void CineThreeDSpline::InsertTimeSelection(float t0, float t1)
{
    cdc::InsertTimeSelection<CineThreeDNode>(m_points, t0, t1);
    cdc::InsertTimeSelection<OneAxisNode>(m_rollNodes, t0, t1);
    cdc::InsertTimeSelection<CineThreeDNode>(m_scaleNodes, t0, t1);
    cdc::InsertTimeSelection<CommandNode>(m_commandNodes, t0, t1);
}

// 0x005e4b00 (PDB: 0x005e7840 / ?DeleteTimeSelection@CineThreeDSpline@cdc@@UAEXMM@Z)
void CineThreeDSpline::DeleteTimeSelection(float t0, float t1)
{
    cdc::DeleteTimeSelection<CineThreeDNode>(m_points, t0, t1);
    cdc::DeleteTimeSelection<OneAxisNode>(m_rollNodes, t0, t1);
    cdc::DeleteTimeSelection<CineThreeDNode>(m_scaleNodes, t0, t1);
    cdc::DeleteTimeSelection<CommandNode>(m_commandNodes, t0, t1);
}

// 0x005e4ef0 (PDB: 0x005e7c40 / ?ApplySpatialOffset@CineThreeDSpline@cdc@@UAEXABVMatrix@2@@Z)
void CineThreeDSpline::ApplySpatialOffset(const Matrix& mat)
{
    for (uint32_t i = 0; i < m_points.size; ++i) {
        CineThreeDNode* pt = m_points[i];
        pt->m_nodePos = Mul3x4(mat, pt->m_nodePos);
        pt->m_controlPos = Mul3x4(mat, pt->m_controlPos);
    }
}

// 0x005e4830 (PDB: 0x005e7570 / ?CalcEndTime@CineThreeDSpline@cdc@@UBEMXZ)
float CineThreeDSpline::CalcEndTime() const
{
    float endTime = 0.0f;
    if (m_points.size != 0) {
        endTime = Max(endTime, m_points[m_points.size - 1]->m_time);
    }
    if (m_rollNodes.size != 0) {
        endTime = Max(endTime, m_rollNodes[m_rollNodes.size - 1]->m_time);
    }
    if (m_scaleNodes.size != 0) {
        endTime = Max(endTime, m_scaleNodes[m_scaleNodes.size - 1]->m_time);
    }
    if (m_commandNodes.size != 0) {
        endTime = Max(endTime, m_commandNodes[m_commandNodes.size - 1]->m_time);
    }
    return endTime;
}

CineData::CineData()
    : RCObject()
    , m_streamUnitID(0)
    , m_pName("CineData")
    , m_id(-1)
    , m_endTime(0.0f)
    , m_edited(false)
    , m_pStringBuffer(nullptr)
{
    m_matSpawningOffset.Identity();
}

// 0x005e4fc0 (PDB: 0x005e7d50 / ??1CineData@cdc@@UAE@XZ)
CineData::~CineData()
{
    for (uint32_t i = 0; i < m_splines.size; ++i) {
        if (m_splines[i] != nullptr) {
            delete m_splines[i];
        }
    }
    if (m_pStringBuffer != nullptr) {
        Alloc::Default()->Free(m_pStringBuffer);
        m_pStringBuffer = nullptr;
    }
}

// 0x005e4930 (PDB: 0x005e7670 / ?RefreshInstances@CineData@cdc@@UAEXXZ)
void CineData::RefreshInstances()
{
    for (uint32_t i = 0; i < m_instances.size; ++i) {
        m_instances[i]->Refresh();
    }
}

// 0x005e4960 (PDB: 0x005e76a0 / ?GetSplineByID@CineData@cdc@@QAEPAVCineThreeDSpline@2@ABH@Z)
CineThreeDSpline* CineData::GetSplineByID(const int& id)
{
    if (id != -1) {
        CineSpline* spline = m_splines[id];
        if (spline != nullptr) {
            return spline->AsCineThreeDSpline();
        }
    }
    return nullptr;
}

// 0x005e5060 (PDB: 0x005e7df0 / ?AddInstance@CineData@cdc@@QAEXPAVCineDataInstance@2@@Z)
void CineData::AddInstance(CineDataInstance* pInstance)
{
    m_instances.push_back(pInstance);
}

// 0x005e5730 (PDB: 0x005e8470 / ?RemoveInstance@CineData@cdc@@QAEXPAVCineDataInstance@2@@Z)
void CineData::RemoveInstance(CineDataInstance* pInstance)
{
    for (Cursor<Array<CineDataInstance*>> cur(m_instances); !cur.AtEnd(); ++cur) {
        if (*cur == pInstance) {
            cur.Erase();
            break;
        }
    }
}

MasterCommandSpline* CineData::GetMasterCommandSpline()
{
    for (uint32_t i = 0; i < m_splines.size; ++i) {
        if (m_splines[i] != nullptr && m_splines[i]->GetSplineType() == TypeMasterCommandSpline) {
            return m_splines[i]->AsMasterCommandSpline();
        }
    }
    return nullptr;
}

void CineData::ApplySpatialOffset(const Matrix& mat)
{
    for (uint32_t i = 0; i < m_splines.size; ++i) {
        if (m_splines[i] != nullptr) {
            m_splines[i]->ApplySpatialOffset(mat);
        }
    }
}

// 0x005e5670 (PDB: 0x005e8400 / ?CalcEndTime@CineData@cdc@@QAEXXZ)
void CineData::CalcEndTime()
{
    float endTime = 0.0f;
    for (uint32_t i = 0; i < m_splines.size; ++i) {
        const float splineEnd = m_splines[i]->CalcEndTime();
        endTime = Max(endTime, splineEnd);
    }
    m_endTime = endTime;
}

// 0x005e4150 (PDB: 0x005e6e90 / ?GetPosAndVelOnSplineSegment@cdc@@YAXPBVCineThreeDNode@1@0MAAVVector3@1@1@Z)
void GetPosAndVelOnSplineSegment(
    const CineThreeDNode* pNode0,
    const CineThreeDNode* pNode1,
    float time,
    Vector3& pos,
    Vector3& vel)
{
    const float dt = pNode1->m_time - pNode0->m_time;
    const float u = (dt > kMinSplineDt) ? ((time - pNode0->m_time) / dt) : 0.0f;

    const Vector3& p0 = pNode0->m_nodePos;
    const Vector3& c0 = pNode0->m_controlPos;
    const Vector3& p1 = pNode1->m_nodePos;
    const Vector3& c1 = pNode1->m_controlPos;

    const Vector3 b0 = p0 + (c0 - p0) * dt;
    const Vector3 b1 = p1 - ((p1 + (c1 - p1) * dt) - p1);

    const Vector3 c = (b0 - p0) * 3.0f;
    const Vector3 b = (b1 - b0) * 3.0f - c;
    const Vector3 a = (p1 - p0) - c - b;

    pos = ((a * u + b) * u + c) * u + p0;
    if (dt > kMinSplineDt) {
        vel = (((a * 3.0f) * u + (b * 2.0f)) * u + c) * (1.0f / dt);
    } else {
        vel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// 0x005e42f0 (PDB: 0x005e7030 / ?GetOneAxisXAndVOnSplineSegment@cdc@@YAXPBVOneAxisNode@1@0MAAM1@Z)
void GetOneAxisXAndVOnSplineSegment(
    const OneAxisNode* pNode0,
    const OneAxisNode* pNode1,
    float time,
    float& x,
    float& v)
{
    const float dt = pNode1->m_time - pNode0->m_time;
    const float u = (dt > kMinSplineDt) ? ((time - pNode0->m_time) / dt) : 0.0f;

    const float x0 = pNode0->m_x;
    const float v0 = pNode0->m_v;
    const float x1 = pNode1->m_x;
    const float v1 = pNode1->m_v;

    const float b0 = x0 + dt * v0;
    const float b1 = x1 - ((x1 + dt * v1) - x1);

    const float c = 3.0f * (b0 - x0);
    const float b = 3.0f * (b1 - b0) - c;
    const float a = x1 - x0 - c - b;

    const float au = a * u;
    x = ((au + b) * u + c) * u + x0;
    if (dt > kMinSplineDt) {
        v = ((3.0f * au + 2.0f * b) * u + c) / dt;
    } else {
        v = 0.0f;
    }
}

} // namespace cdc
