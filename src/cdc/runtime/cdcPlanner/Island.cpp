#include "cdc/runtime/cdcPlanner/AreaDBase.h"
#include <cstring>

namespace cdc {

// 0x005eff90 (PDB: 0x005f2d60)
IslandMap::IslandMap()
{
    std::memset(m_data, 0xff, sizeof(m_data));
}

// 0x005effb0 (PDB: 0x005f2d80)
BuildIslandMap::BuildIslandMap()
{
    m_endIsland = 0xffu;
    for (int i = 0; i < 255; ++i) {
        m_data[i] = static_cast<uint8_t>(i);
    }
}

// 0x005effd0 (PDB: 0x005f2da0)
void BuildIslandMap::SetBuildIsland(uint8_t island, uint8_t buildIsland)
{
    m_data[island] = m_data[buildIsland];
}

// 0x005efff0 (PDB: 0x005f2dc0)
uint8_t BuildIslandMap::GetBuildIsland(uint8_t island) const
{
    return m_data[island];
}

// 0x005f0000 (PDB: 0x005f2dd0)
IRT IslandMap::GetIRT(uint8_t island) const
{
    IRT irt;
    irt.m_thisIsland = island;
    irt.m_pReachableIslands = &m_data[static_cast<size_t>(island) * kMaxConnectedPerIsland];
    return irt;
}

// 0x005f0020 (PDB: 0x005f2df0)
void IDSet::MarkIDAsUsed(int id)
{
    if (id < 0 || id >= m_maxNumIDs) {
        return;
    }
    const int wordIdx = id / 32;
    const int bitIdx = id % 32;
    m_data[static_cast<uint32_t>(wordIdx)] |= (1u << bitIdx);
}

// 0x005f0060 (PDB: 0x005f2e30)
bool IDSet::IsIDInUse(int id) const
{
    if (id < 0 || id >= m_maxNumIDs) {
        return false;
    }
    const int wordIdx = id / 32;
    const int bitIdx = id % 32;
    return (m_data[static_cast<uint32_t>(wordIdx)] & (1u << bitIdx)) != 0u;
}

// 0x005f00b0 (PDB: 0x005f2e80)
int IDSet::AquireNewID()
{
    const uint32_t numWords = m_data.size;
    for (uint32_t w = 0; w < numWords; ++w) {
        unsigned int bits = m_data[w];
        if (bits == 0xffffffffu) {
            continue;
        }
        int bit = 0;
        while ((bits & 1u) != 0u) {
            bits >>= 1;
            ++bit;
        }
        const int id = static_cast<int>(w * 32u) + bit;
        if (id >= m_maxNumIDs) {
            return m_invalidID;
        }
        m_data[w] |= (1u << bit);
        return id;
    }
    return m_invalidID;
}

// 0x005f0110 (PDB: 0x005f2ee0)
void IslandMap::SetConnectedIslands(uint8_t island, const Array<uint8_t>& connected)
{
    uint8_t* dst = &m_data[static_cast<size_t>(island) * kMaxConnectedPerIsland];
    int i = 0;
    for (; i < kMaxConnectedPerIsland && i < static_cast<int>(connected.size); ++i) {
        dst[i] = connected[static_cast<uint32_t>(i)];
    }
    for (; i < kMaxConnectedPerIsland; ++i) {
        if (dst[i] == 0xffu) {
            break;
        }
        dst[i] = 0xffu;
    }
}

// 0x005f0160 (PDB: 0x005f2f30)
IDSet::IDSet(int maxNumIDs, int invalidID)
    : m_maxNumIDs(maxNumIDs)
    , m_invalidID(invalidID)
{
    int numWords = maxNumIDs / 32;
    if ((maxNumIDs % 32) > 0) {
        ++numWords;
    }
    m_data.reserve(static_cast<uint32_t>(numWords));
    for (int i = 0; i < numWords; ++i) {
        m_data.push_back(0u);
    }
}

// 0x005f01e0 (PDB: 0x005f2fb0)
static void GetReachableIslands(
    Area* pStartArea,
    BasePtr basePtr,
    bool clearSameIslandFloodBit,
    Array<uint8_t>& outIslands)
{
    const uint8_t startIsland = pStartArea->GetIsland();

    Array<AreaRef> stack;
    Array<AreaRef> visited;
    stack.reserve(200);
    visited.reserve(200);

    const uint16_t startOffset = static_cast<uint16_t>(
        (reinterpret_cast<char*>(pStartArea) - basePtr.m_basePtr) >> 2);
    stack.push_back(AreaRef(startOffset));

    while (stack.size > 0) {
        const AreaRef ref = stack[stack.size - 1];
        --stack.size;
        visited.push_back(ref);

        Area* pArea = ref.GetArea(basePtr);
        if (pArea == nullptr) {
            continue;
        }

        // Bit 0 of m_searchCost (offset +0x0a) tracks unvisited state during flood fill
        if ((pArea->m_searchCost & 1u) == 0u) {
            continue;
        }
        pArea->m_searchCost &= static_cast<uint16_t>(~1u);

        if (pArea->GetIsland() == startIsland && clearSameIslandFloodBit) {
            pArea->m_searchCost &= static_cast<uint16_t>(~2u);
        }

        const int numEdges = pArea->m_numEdges;
        const AEdge* edges = pArea->GetEdges();
        for (int i = 0; i < numEdges; ++i) {
            if (edges[i].m_adjAreaRef.IsValid()) {
                stack.push_back(edges[i].m_adjAreaRef);
            }
        }

        if (pArea->m_hasPortals) {
            const APortal* portal = pArea->GetPortals();
            for (;;) {
                if (portal->IsUsable()) {
                    stack.push_back(portal->m_adjAreaRef);
                }
                if (portal->m_lastPortal != 0) {
                    break;
                }
                ++portal;
            }
        }
    }

    for (uint32_t i = 0; i < visited.size; ++i) {
        Area* pArea = visited[i].GetArea(basePtr);
        pArea->m_searchCost |= 1u;

        const uint8_t island = pArea->GetIsland();
        if (island == startIsland) {
            continue;
        }

        bool alreadyPresent = false;
        for (uint32_t k = 0; k < outIslands.size; ++k) {
            if (outIslands[k] == island) {
                alreadyPresent = true;
                break;
            }
        }
        if (!alreadyPresent) {
            outIslands.push_back(island);
        }
    }
}

// 0x005f04d0 (PDB: 0x005f32a0)
void AreaDBase::FixUpIslandMapForOneIsland(Area* pStartArea)
{
    Array<uint8_t> reachable;
    reachable.reserve(100);
    GetReachableIslands(pStartArea, m_basePtr, false, reachable);
    m_islandMap.SetConnectedIslands(pStartArea->GetIsland(), reachable);
    Validate();
}

// 0x005f0560 (PDB: 0x005f3330)
void AreaDBase::InitializeIslandMap()
{
    Array<uint8_t> reachable;
    reachable.reserve(100);

    int maxIsland = -1;
    ActiveAreaIterator it(
        m_baseAreaBlockPtr,
        m_baseAreaBlockPtr + m_pHeader->m_areaBlockBytes,
        m_basePtr);

    while (it.HasMore()) {
        Area* pArea = it.GetArea();
        if ((pArea->m_searchCost & 2u) != 0u) {
            reachable.size = 0;
            GetReachableIslands(pArea, m_basePtr, true, reachable);
            m_islandMap.SetConnectedIslands(pArea->GetIsland(), reachable);
        }

        pArea->ClearFloodIsland();

        const int island = static_cast<int>(pArea->GetIsland());
        if (island > maxIsland) {
            maxIsland = island;
        }
        it.Next();
    }

    if (maxIsland != -1) {
        m_buildIslandMap.SetEndIsland(static_cast<uint8_t>(maxIsland + 1));
    }

    ActiveAreaIterator resetIt(
        m_baseAreaBlockPtr,
        m_baseAreaBlockPtr + m_pHeader->m_areaBlockBytes,
        m_basePtr);
    while (resetIt.HasMore()) {
        Area* pArea = resetIt.GetArea();
        pArea->m_searchCost = 0x7fffu;
        resetIt.Next();
    }
}

} // namespace cdc
