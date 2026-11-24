#include "cdc/runtime/cdcPlanner/PlanMath.h"
#include <cmath>

namespace cdc {

// 0x005f4830 (PDB: 0x005f7690)
Vector3 GetClosestPointToLineSegment(const Vector3& pos, const Vector3& segStart, const Vector3& segEnd)
{
    const Vector3 diff = segEnd - segStart;
    const float segLen = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
    if (segLen == 0.0f) {
        return segStart;
    }

    const Vector3 dir = Vector3::Make(diff.x / segLen, diff.y / segLen, diff.z / segLen, 0.0f);
    const Vector3 toPos = pos - segStart;
    const float proj = toPos.x * dir.x + toPos.y * dir.y + toPos.z * dir.z;
    if (proj <= 0.0f) {
        return segStart;
    }
    if (proj >= segLen) {
        return segEnd;
    }

    return Vector3::Make(
        segStart.x + dir.x * proj,
        segStart.y + dir.y * proj,
        segStart.z + dir.z * proj,
        segStart.w);
}

// 0x005f4950 (PDB: 0x005f77b0)
float DistanceFromPointToLineSegment2D(const Vector3& pos, const Vector3& segStart, const Vector3& segEnd)
{
    const Vector3 closest = GetClosestPointToLineSegment(pos, segStart, segEnd);
    const float dx = closest.x - pos.x;
    const float dy = closest.y - pos.y;
    return std::sqrt(dx * dx + dy * dy);
}

// 0x005f49b0 (PDB: 0x005f7810)
float Round(float val)
{
    return std::floor(val + 0.5f);
}

// 0x005f49d0 (PDB: 0x005f7830)
float GetDistToBox(const Vector3& pos, const Box& box)
{
    auto clampAxis = [](float v, float lo, float hi) -> float {
        float c = (hi < v) ? hi : v;
        return (c < lo) ? lo : c;
    };

    const float cx = clampAxis(pos.x, box.m_min.x, box.m_max.x);
    const float cy = clampAxis(pos.y, box.m_min.y, box.m_max.y);
    const float cz = clampAxis(pos.z, box.m_min.z, box.m_max.z);

    const float dx = cx - pos.x;
    const float dy = cy - pos.y;
    const float dz = cz - pos.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

} // namespace cdc
