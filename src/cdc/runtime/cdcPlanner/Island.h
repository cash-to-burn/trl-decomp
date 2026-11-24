#pragma once

#ifndef CDC_PLANNER_ISLAND_H
#define CDC_PLANNER_ISLAND_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Area.h"
#include "cdc/runtime/cdcPlanner/PlanSys.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

struct DebugLine;
struct Gateway;
struct MemHeapAllocator;
struct Obstacle;

// Size: 0x64 bytes (TI: 0x3e6c) — binary navmesh AreaDBase header
struct AreaDBaseHeader {
    /* 0x00 */ uint8_t m_headerPrefix[0x48];
    /* 0x48 */ int m_areaBlockSize;
    /* 0x4c */ uint8_t m_headerSuffix[0x18];
};
static_assert(sizeof(AreaDBaseHeader) == 0x64, "cdc::AreaDBaseHeader size mismatch");
static_assert(offsetof(AreaDBaseHeader, m_areaBlockSize) == 0x48, "AreaDBaseHeader::m_areaBlockSize offset mismatch");

// Size: 0x7f8 bytes (TI: 0x3c23) — 255 islands * 8 reachable island entries each
struct IslandMap {
    static constexpr int kMaxIslands = 255;
    static constexpr int kMaxConnectedPerIsland = 8;

    // 0x005eff90 (PDB: 0x005f2d60)
    IslandMap();

    // 0x005f0110 (PDB: 0x005f2ee0)
    void SetConnectedIslands(uint8_t island, const Array<uint8_t>& connected);
    // 0x005f0000 (PDB: 0x005f2dd0)
    IRT GetIRT(uint8_t island) const;

    /* 0x000 */ uint8_t m_data[kMaxIslands * kMaxConnectedPerIsland];
};
static_assert(sizeof(IslandMap) == 0x7f8, "cdc::IslandMap size mismatch");

// Size: 0x100 bytes (TI: 0x40c0)
struct BuildIslandMap {
    // 0x005effb0 (PDB: 0x005f2d80)
    BuildIslandMap();

    // 0x005effd0 (PDB: 0x005f2da0)
    void SetBuildIsland(uint8_t island, uint8_t buildIsland);
    // 0x005efff0 (PDB: 0x005f2dc0)
    uint8_t GetBuildIsland(uint8_t island) const;
    void SetEndIsland(uint8_t endIsland) { m_endIsland = endIsland; }

    /* 0x000 */ uint8_t m_endIsland;
    /* 0x001 */ uint8_t m_data[255];
};
static_assert(sizeof(BuildIslandMap) == 0x100, "cdc::BuildIslandMap size mismatch");

// Size: 0x14 bytes (TI: 0x3cc8) — bitset ID allocator
struct IDSet {
    // 0x005f0160 (PDB: 0x005f2f30)
    IDSet(int maxNumIDs, int invalidID);
    ~IDSet() = default;

    // 0x005f0020 (PDB: 0x005f2df0)
    void MarkIDAsUsed(int id);
    // 0x005f0060 (PDB: 0x005f2e30)
    bool IsIDInUse(int id) const;
    // 0x005f00b0 (PDB: 0x005f2e80)
    int AquireNewID();

    /* 0x00 */ int m_maxNumIDs;
    /* 0x04 */ int m_invalidID;
    /* 0x08 */ Array<unsigned int> m_data;
};
static_assert(sizeof(IDSet) == 0x14, "cdc::IDSet size mismatch");

// Helper iterator over static + dynamic areas in an AreaDBase block
// (Retail 0x005ea190 Next / 0x005ea200 GetArea)
struct ActiveAreaIterator {
    /* 0x00 */ Area* m_curStaticArea;
    /* 0x04 */ Area* m_endStaticArea;
    /* 0x08 */ int m_dynAreaIdx;
    /* 0x0c */ BasePtr m_basePtr;

    ActiveAreaIterator(char* startPtr, char* endPtr, BasePtr basePtr)
        : m_curStaticArea(reinterpret_cast<Area*>(startPtr))
        , m_endStaticArea(reinterpret_cast<Area*>(endPtr))
        , m_dynAreaIdx(0)
        , m_basePtr(basePtr)
    {}

    bool HasMore() const { return m_curStaticArea < m_endStaticArea; }

    // 0x005ea200
    Area* GetArea() const
    {
        if (m_curStaticArea->m_dynAreas.m_data == nullptr) {
            return m_curStaticArea;
        }
        return m_curStaticArea->m_dynAreas[m_dynAreaIdx].GetArea(m_basePtr);
    }

    // 0x005ea190
    void Next()
    {
        if (m_curStaticArea->m_dynAreas.m_data != nullptr &&
            m_dynAreaIdx < m_curStaticArea->m_dynAreas.size() - 1) {
            ++m_dynAreaIdx;
            return;
        }
        m_dynAreaIdx = 0;
        m_curStaticArea = reinterpret_cast<Area*>(
            reinterpret_cast<char*>(m_curStaticArea) + m_curStaticArea->GetNumBytes());
    }
};

// Size: 0x980 bytes (TI: 0x3e0c) — full methods implemented across Island.cpp & AreaDBase.cpp (Batch 3)
class alignas(16) AreaDBase {
public:
    virtual ~AreaDBase() = default;

    // 0x005f04d0 (PDB: 0x005f32a0)
    void FixUpIslandMapForOneIsland(Area* pStartArea);
    // 0x005f0560 (PDB: 0x005f3330)
    void InitializeIslandMap();
    // 0x004dee60 (PDB: 0x004702f0 — no-op in release)
    void Validate() {}

    /* 0x004 */ uint8_t m_pad004[0x0c];
    /* 0x010 */ char* m_pData;
    /* 0x014 */ bool m_freeDataOnExit;
    /* 0x018 */ AreaDBaseHeader* m_pHeader;
    /* 0x020 */ Vector3 m_curCenterPos;
    /* 0x030 */ Box m_bbox;
    /* 0x050 */ char* m_baseAreaBlockPtr;
    /* 0x054 */ char* m_baseTreePtr;
    /* 0x058 */ char* m_baseHeapPtr;
    /* 0x05c */ char* m_baseGatewayPtr;
    /* 0x060 */ BasePtr m_basePtr;
    /* 0x064 */ MemHeapAllocator* m_pDynAreaHeapAllocator;
    /* 0x068 */ List<Obstacle*> m_obstacles;
    /* 0x06c */ Array<Gateway*> m_gateways;
    /* 0x078 */ IslandMap m_islandMap;
    /* 0x870 */ BuildIslandMap m_buildIslandMap;
    /* 0x970 */ Array<DebugLine> m_debugLines;
};
static_assert(sizeof(AreaDBase) == 0x980, "cdc::AreaDBase size mismatch");

} // namespace cdc

#endif // CDC_PLANNER_ISLAND_H
