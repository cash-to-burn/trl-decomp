#pragma once

#ifndef CDC_PLANNER_WRITEAREAS_H
#define CDC_PLANNER_WRITEAREAS_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcPlanner/Area.h"
#include "cdc/runtime/cdcPlanner/Polyline.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace cdc {

// Size: 0x10 bytes (TI: 0x4056 for BatchMap<BuildArea*, AreaRef>)
template <typename Key, typename Value>
struct BatchMap {
    /* 0x00 */ Array<Pair<Key, Value>> m_array;
    /* 0x0c */ bool                    m_sorted;

    BatchMap() : m_array(), m_sorted(true) {}

    void Insert(const Key& key, const Value& value)
    {
        m_array.push_back(Pair<Key, Value>(key, value));
        m_sorted = false;
    }

    void Sort()
    {
        if (!m_sorted && m_array.size > 1) {
            std::sort(
                m_array.begin(),
                m_array.end(),
                [](const Pair<Key, Value>& a, const Pair<Key, Value>& b) {
                    return a.first < b.first;
                });
        }
        m_sorted = true;
    }

    // 0x005f7a30 (PDB: 0x005fa820)
    int Find(const Key& key) const
    {
        int lo = 0;
        int hi = static_cast<int>(m_array.size);
        while (lo < hi) {
            const int mid = lo + (hi - lo) / 2;
            if (m_array[mid].first < key) {
                lo = mid + 1;
            } else if (key < m_array[mid].first) {
                hi = mid;
            } else {
                return mid;
            }
        }
        return lo;
    }
};
typedef BatchMap<BuildArea*, AreaRef> BuildAreaRefMap;
static_assert(sizeof(BuildAreaRefMap) == 0x10, "cdc::BatchMap<BuildArea*, AreaRef> size mismatch");
static_assert(offsetof(BuildAreaRefMap, m_sorted) == 0x0c, "cdc::BatchMap::m_sorted offset mismatch");

// 0x005f7910 (PDB: 0x005fa700)
void ConstructArea(const BuildArea* pBuildArea, Area* pArea, const Vector3& origin, int surfaceIndex);

// 0x005f7a70 (PDB: 0x005fa860)
void ConstructPortal(
    const PortalLink& link,
    const Area* pArea,
    APortal* pPortal,
    const Vector3& origin,
    BatchMap<BuildArea*, AreaRef>& areaMap);

// 0x005f7b50 (PDB: 0x005fa940)
BuildArea* GetAdjBuildAreaForEdge(const BuildArea* pArea, const Vector3& p0, const Vector3& p1);

// 0x005f7ce0 (PDB: 0x005faad0)
void WriteBinaryArea(
    const BuildArea* pBuildArea,
    const Vector3& origin,
    int surfaceIndex,
    BatchMap<BuildArea*, AreaRef>& areaMap,
    Array<char>& outBuf);

// 0x005f7f00 (PDB: 0x005facf0)
int GetNumBytesForBinaryImage(const Array<AreaSet*>& areaSets);

// 0x005f7f90 (PDB: 0x005fad80)
bool WriteBinaryAreaBlock(
    const Array<AreaSet*>& areaSets,
    const Vector3& origin,
    Array<char>& outBuf,
    int baseByteOffset,
    BatchMap<BuildArea*, AreaRef>& areaMap);

} // namespace cdc

#endif // CDC_PLANNER_WRITEAREAS_H
