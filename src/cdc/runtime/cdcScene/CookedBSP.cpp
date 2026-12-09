#include "cdc/runtime/cdcScene/CookedBSP.h"

namespace cdc {

// 0x00ece650 (PDB: 0x00ed0f80 / ??0CookedBSP@cdc@@QAE@XZ)
CookedBSP::CookedBSP()
    : m_numNodes(0)
    , m_pNodes(nullptr)
{
}

// 0x00ece660 (PDB: 0x00ed0f90 / ?Init@CookedBSP@cdc@@QAEXIPAUNode@12@@Z)
void CookedBSP::Init(uint32_t numNodes, Node* pNodes)
{
    m_numNodes = numNodes;
    m_pNodes = pNodes;

    for (uint32_t i = 0; i < numNodes; ++i) {
        Node& node = pNodes[i];
        if (node.m_back.nodeIndex != NODE_LEAF) {
            node.m_back.pNode = &pNodes[node.m_back.nodeIndex];
        }
        if (node.m_front.nodeIndex != NODE_LEAF) {
            node.m_front.pNode = &pNodes[node.m_front.nodeIndex];
        }
    }
}

// 0x00ece6b0 (PDB: 0x00ed0fe0 / ?GetCellFromPoint@cdc@@YAIABVCookedBSP@1@ABVVector@1@@Z)
uint32_t GetCellFromPoint(const CookedBSP& bsp, const Vector& point)
{
    const CookedBSP::Node* pNode = bsp.GetNodes();
    for (;;) {
        const float dot = pNode->m_normal.x * point.x +
                          pNode->m_normal.y * point.y +
                          pNode->m_normal.z * point.z;
        const float dist = dot - pNode->m_distance;
        if (dist > 0.0f) {
            if (pNode->m_front.nodeIndex == CookedBSP::NODE_LEAF) {
                return pNode->m_front.cellIndex;
            }
            pNode = pNode->m_front.pNode;
        } else {
            if (pNode->m_back.nodeIndex == CookedBSP::NODE_LEAF) {
                return pNode->m_back.cellIndex;
            }
            pNode = pNode->m_back.pNode;
        }
    }
}

} // namespace cdc
