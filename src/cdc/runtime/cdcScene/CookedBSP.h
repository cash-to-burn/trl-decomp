#ifndef CDC_SCENE_COOKEDBSP_H
#define CDC_SCENE_COOKEDBSP_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

// PDB TI: 0x1ac5 / size: 0x08 (8 bytes)
class CookedBSP {
public:
    static constexpr uint32_t NODE_LEAF = 0xffffffffu;
    static constexpr uint32_t CELL_VOID = 0xffffffffu;

    struct Node;

    // PDB TI: 0x1acf / size: 0x08 (8 bytes)
    struct NodeOrLeaf {
        union {
            Node* pNode;         // 0x00 (after Init relocation, or NODE_LEAF sentinel)
            uint32_t nodeIndex;  // 0x00 (before Init relocation, or NODE_LEAF sentinel)
        };
        uint32_t cellIndex;      // 0x04 (leaf cell index, or CELL_VOID)
    };

    // PDB TI: 0x1ab8 / size: 0x30 (48 bytes)
    struct alignas(16) Node {
        Vector m_normal;         // 0x00
        float m_distance;        // 0x10
        uint32_t m_pad14[3];     // 0x14
        NodeOrLeaf m_front;      // 0x20
        NodeOrLeaf m_back;       // 0x28
    };

    // 0x00ece650 (PDB: 0x00ed0f80 / ??0CookedBSP@cdc@@QAE@XZ)
    CookedBSP();

    // ~CookedBSP() is a trivial no-op in retail (0x004dee60)
    ~CookedBSP() = default;

    // 0x00ece660 (PDB: 0x00ed0f90 / ?Init@CookedBSP@cdc@@QAEXIPAUNode@12@@Z)
    void Init(uint32_t numNodes, Node* pNodes);

    uint32_t GetNumNodes() const { return m_numNodes; }
    Node* GetNodes() const { return m_pNodes; }

private:
    uint32_t m_numNodes;         // 0x00
    Node* m_pNodes;              // 0x04
};

static_assert(sizeof(CookedBSP::NodeOrLeaf) == 0x08, "cdc::CookedBSP::NodeOrLeaf size mismatch");
static_assert(sizeof(CookedBSP::Node) == 0x30, "cdc::CookedBSP::Node size mismatch");
static_assert(offsetof(CookedBSP::Node, m_normal) == 0x00, "cdc::CookedBSP::Node::m_normal offset mismatch");
static_assert(offsetof(CookedBSP::Node, m_distance) == 0x10, "cdc::CookedBSP::Node::m_distance offset mismatch");
static_assert(offsetof(CookedBSP::Node, m_front) == 0x20, "cdc::CookedBSP::Node::m_front offset mismatch");
static_assert(offsetof(CookedBSP::Node, m_back) == 0x28, "cdc::CookedBSP::Node::m_back offset mismatch");
static_assert(sizeof(CookedBSP) == 0x08, "cdc::CookedBSP size mismatch");

// 0x00ece6b0 (PDB: 0x00ed0fe0 / ?GetCellFromPoint@cdc@@YAIABVCookedBSP@1@ABVVector@1@@Z)
uint32_t GetCellFromPoint(const CookedBSP& bsp, const Vector& point);

} // namespace cdc

#endif // CDC_SCENE_COOKEDBSP_H
