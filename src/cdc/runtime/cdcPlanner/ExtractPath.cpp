#include "cdc/runtime/cdcPlanner/ExtractPath.h"
#include "cdc/runtime/cdcPlanner/PlanMath.h"
#include <cfloat>
#include <cmath>

namespace cdc {

namespace {

constexpr float kPi = 3.14159274f;         // 0x00f07b68
constexpr float kTwoPi = 6.28318548f;      // 0x00f07b6c
constexpr float kInvTwoPi = 0.159154937f;  // 0x00efe4dc
constexpr float kHalfPi = 1.57079637f;     // 0x00f07b70
constexpr float kAngleEps = 0.03f;         // 0x00f05ed8
constexpr float kWideSpan = 3.11159277f;   // 0x40472456 (~pi - 0.03)

// Retail 0x0042b890 — wraps angle into [-pi, pi]
inline float WrapAnglePi(float a)
{
    while (a > kPi) {
        a -= kTwoPi;
    }
    while (a < -kPi) {
        a += kTwoPi;
    }
    return a;
}

inline Vector3 RotateZ(const Vector3& v, float angle)
{
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return Vector3::Make(v.x * c - v.y * s, v.x * s + v.y * c, v.z);
}

} // namespace

// 0x005ee850 (PDB: 0x005f14d0)
Vector3 UnitVecSafe(const Vector3& v)
{
    const float lenSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (lenSq <= 2.93873588e-39f) {
        return Vector3::Make(0.0f, 0.0f, 0.0f);
    }
    const float invLen = 1.0f / std::sqrt(lenSq);
    return Vector3::Make(v.x * invLen, v.y * invLen, v.z * invLen);
}

// 0x005ee940 (PDB: 0x005f15c0)
EdgePortal::EdgePortal(const Vector3& posL, const Vector3& posR, int type, uint16_t userData)
    : m_rawL(posL)
    , m_rawR(posR)
    , m_insetL(posL)
    , m_insetR(posR)
    , m_type(type)
    , m_userData(userData)
{
    for (int i = 0; i < 10; ++i) {
        m_pad[i] = 0;
    }
}

// 0x005ee9d0 (PDB: 0x005f1650)
Vector3 ViewAngle::GetCloserPos2D(const Vector3& a, const Vector3& b) const
{
    const float dax = a.x - m_origin.x;
    const float day = a.y - m_origin.y;
    const float dbx = b.x - m_origin.x;
    const float dby = b.y - m_origin.y;
    const float distA = std::sqrt(dax * dax + day * day);
    const float distB = std::sqrt(dbx * dbx + dby * dby);
    return (distA <= distB) ? a : b;
}

// 0x005eead0 (PDB: 0x005f1750)
bool ViewAngle::AnglesReversed(const Vector3& posL, const Vector3& posR) const
{
    const float dlx = posL.x - m_origin.x;
    const float dly = posL.y - m_origin.y;
    if (std::sqrt(dlx * dlx + dly * dly) == 0.0f) {
        return false;
    }
    const float drx = posR.x - m_origin.x;
    const float dry = posR.y - m_origin.y;
    if (std::sqrt(drx * drx + dry * dry) == 0.0f) {
        return false;
    }

    const float diff = WrapAnglePi(std::atan2(dry, drx) - std::atan2(dly, dlx));
    const float distFromPi = std::fabs(WrapAnglePi(diff - kPi));
    if (distFromPi < kAngleEps) {
        return false;
    }
    return diff < 0.0f;
}

// 0x005eebf0 (PDB: 0x005f1870)
void ViewAngle::Update(const Vector3& posL, const Vector3& posR)
{
    const float dlx = posL.x - m_origin.x;
    const float dly = posL.y - m_origin.y;
    const float drx = posR.x - m_origin.x;
    const float dry = posR.y - m_origin.y;
    const float angL = std::atan2(dly, dlx);
    const float angR = std::atan2(dry, drx);

    if (m_state == EMPTY) {
        if (std::sqrt(dlx * dlx + dly * dly) <= 2.0f ||
            std::sqrt(drx * drx + dry * dry) <= 2.0f) {
            return;
        }
        float diff = WrapAnglePi(angR - angL);
        const float distFromPi = std::fabs(WrapAnglePi(diff - kPi));
        if (distFromPi < kAngleEps) {
            m_minAngle = angL;
            m_maxAngle = angL + kWideSpan;
            m_state = VALID;
            return;
        }
        if (diff >= 0.0f) {
            m_minAngle = angL;
            m_maxAngle = angL + diff;
            m_state = VALID;
            return;
        }
        m_state = CLOSED;
        return;
    }

    if (m_state == VALID) {
        const float dL = WrapAnglePi(angL - m_minAngle);
        if (dL > 0.0f) {
            const float newMin = m_minAngle + dL;
            if (newMin < m_maxAngle) {
                m_minAngle = newMin;
            } else {
                m_state = CLOSED;
            }
        }

        const float dR = WrapAnglePi(angR - m_maxAngle);
        if (dR < 0.0f) {
            const float newMax = m_maxAngle + dR;
            if (newMax > m_minAngle) {
                m_maxAngle = newMax;
            } else {
                m_state = CLOSED;
            }
        }
    }
}

bool ViewAngle::ContainsPos(const Vector3& pos) const
{
    if (m_state == EMPTY) {
        return true;
    }
    if (m_state == CLOSED) {
        return false;
    }
    const float ang = std::atan2(pos.y - m_origin.y, pos.x - m_origin.x);
    const float frac = (ang - m_minAngle) * kInvTwoPi;
    float rel = (frac - std::floor(frac)) * kTwoPi;
    if (rel > kPi) {
        rel -= kTwoPi;
    }
    const float wrapped = m_minAngle + rel;
    return wrapped >= m_minAngle && wrapped <= m_maxAngle;
}

// 0x005eede0 (PDB: 0x005f1a60)
void GetNextCornerInPath(
    const Array<EdgePortal>& portals,
    int curPortalIdx,
    const Vector3& curPos,
    CornerPt& outCorner)
{
    ViewAngle view(curPos);
    int idx = curPortalIdx + 1;
    int bestLIdx = idx;
    int bestRIdx = idx;
    const int numPortals = static_cast<int>(portals.size);

    while (idx < numPortals) {
        const EdgePortal& portal = portals[idx];
        const Vector3& posL = portal.m_insetL;
        const Vector3& posR = portal.m_insetR;

        if (view.ContainsPos(posL)) {
            bestLIdx = idx;
        }
        if (view.ContainsPos(posR)) {
            bestRIdx = idx;
        }

        if (bestLIdx == idx && bestRIdx == idx && view.AnglesReversed(posL, posR)) {
            outCorner.m_pos = view.GetCloserPos2D(posL, posR);
            outCorner.m_portalIndex = idx;
            outCorner.m_type = portal.m_type;
            outCorner.m_userData = portal.m_userData;
            return;
        }

        view.Update(posL, posR);
        if (view.m_state == ViewAngle::CLOSED) {
            break;
        }

        if (portal.m_type != EdgePortal::EDGE_PORTAL) {
            outCorner.m_pos = posL;
            outCorner.m_portalIndex = idx;
            outCorner.m_type = portal.m_type;
            outCorner.m_userData = portal.m_userData;
            return;
        }

        ++idx;
    }

    if (idx < numPortals && idx > 0) {
        // Funnel collapsed at portal `idx`: compare left corner vs next portal's right corner
        const Vector3& cornerL = portals[bestLIdx].m_insetL;
        const Vector3& nextR = portals[idx].m_insetR;
        const float angL = std::atan2(cornerL.y - curPos.y, cornerL.x - curPos.x);
        const float angNextR = std::atan2(nextR.y - curPos.y, nextR.x - curPos.x);
        if (WrapAnglePi(angNextR - angL) > 0.0f) {
            outCorner.m_pos = cornerL;
            outCorner.m_portalIndex = bestLIdx;
            outCorner.m_type = portals[bestLIdx].m_type;
            outCorner.m_userData = portals[bestLIdx].m_userData;
            return;
        }
        outCorner.m_pos = portals[bestRIdx].m_insetR;
        outCorner.m_portalIndex = bestRIdx;
        outCorner.m_type = portals[bestRIdx].m_type;
        outCorner.m_userData = portals[bestRIdx].m_userData;
        return;
    }

    outCorner.m_pos = portals[bestLIdx].m_insetL;
    outCorner.m_portalIndex = bestLIdx;
    outCorner.m_type = portals[bestLIdx].m_type;
    outCorner.m_userData = portals[bestLIdx].m_userData;
}

// 0x005ef230 (PDB: 0x005f2000)
void GeneratePortals(
    const Vector3& startPos,
    const Vector3& endPos,
    const Array<APLink>& areaPath,
    float agentRadius,
    BasePtr basePtr,
    Array<EdgePortal>& outPortals)
{
    outPortals.reserve(areaPath.size + 1u);
    outPortals.push_back(EdgePortal(startPos, startPos, EdgePortal::START_PORTAL, 0u));

    if (areaPath.size >= 2u) {
        for (int i = static_cast<int>(areaPath.size) - 2; i >= 0; --i) {
            const APLink& link = areaPath[i];
            if (link.m_type == APLink::EDGE_LINK) {
                const Area* pArea = link.m_pArea;
                const int edgeIdx = static_cast<int>(link.m_index);
                const int numEdges = pArea->GetNumEdges();
                const int nextIdx = (edgeIdx + 1) % numEdges;

                const Vector3 areaPos = pArea->GetPos();
                const Vector3 v0 = areaPos + pArea->GetEdge(edgeIdx)->GetLocalStartPos();
                const Vector3 v1 = areaPos + pArea->GetEdge(nextIdx)->GetLocalStartPos();

                outPortals.push_back(EdgePortal(v0, v1, EdgePortal::EDGE_PORTAL, 0u));
                EdgePortal& portal = outPortals[outPortals.size - 1];

                const Vector3 edgeVec = v1 - v0;
                const float edgeLen = std::sqrt(
                    edgeVec.x * edgeVec.x + edgeVec.y * edgeVec.y + edgeVec.z * edgeVec.z);

                if (2.0f * agentRadius <= edgeLen) {
                    const float t = agentRadius / edgeLen;
                    const Vector3 inset = edgeVec * t;
                    portal.m_insetL = v0 + inset;
                    portal.m_insetR = v1 - inset;
                } else {
                    const Vector3 mid = (v0 + v1) * 0.5f;
                    const Vector3 dir = UnitVecSafe(v0 - v1);
                    const Vector3 halfSmall = dir * 8.0f;
                    portal.m_insetL = mid + halfSmall;
                    portal.m_insetR = mid - halfSmall;
                }
            } else {
                const Area* pArea = link.m_pArea;
                const int portalIdx = static_cast<int>(link.m_index);
                const APortal* pPortal = pArea->GetPortal(portalIdx);
                const Vector3 portalDstPos = pPortal->GetPortalSrcPos();
                const Vector3 portalSrcPos = GetOtherEndOfPortal(pArea, portalIdx, basePtr);
                const uint16_t userData = pPortal->m_userData;

                outPortals.push_back(EdgePortal(portalSrcPos, portalSrcPos, EdgePortal::PLAN_PORTAL_SRC, userData));
                outPortals.push_back(EdgePortal(portalDstPos, portalDstPos, EdgePortal::PLAN_PORTAL_DST, userData));
            }
        }
    }

    outPortals.push_back(EdgePortal(endPos, endPos, EdgePortal::END_PORTAL, 0u));
}

// 0x005ef6b0 (PDB: 0x005f2480)
void AddFarEndPortalIfNeeded(
    const EdgePortal& prevPortal,
    const EdgePortal& curPortal,
    float rotSign,
    float agentRadius,
    Array<EdgePortal>& outPortals)
{
    Vector3 portalVec = curPortal.m_insetR - curPortal.m_insetL;
    portalVec.z = 0.0f;
    Vector3 diffL = curPortal.m_insetL - prevPortal.m_insetL;
    diffL.z = 0.0f;
    Vector3 diffR = curPortal.m_insetR - prevPortal.m_insetR;
    diffR.z = 0.0f;

    const Vector3 dirPortal = UnitVecSafe(portalVec);
    const Vector3 dirL = UnitVecSafe(diffL);
    const Vector3 dirR = UnitVecSafe(diffR);

    const float dotL = dirL.x * dirPortal.x + dirL.y * dirPortal.y + dirL.z * dirPortal.z;
    const float dotR = dirR.x * dirPortal.x + dirR.y * dirPortal.y + dirR.z * dirPortal.z;

    bool needL = (dotL > 0.7f);
    bool needR = (dotR < -0.7f);

    if (!needL && !needR) {
        return;
    }

    if (needL) {
        if (DistanceFromPointToLineSegment2D(curPortal.m_insetL, prevPortal.m_insetL, prevPortal.m_insetR) >= agentRadius) {
            needL = false;
        }
    }
    if (needR) {
        if (DistanceFromPointToLineSegment2D(curPortal.m_insetR, prevPortal.m_insetL, prevPortal.m_insetR) >= agentRadius) {
            needR = false;
        }
    }

    if (!needL && !needR) {
        return;
    }

    outPortals.push_back(EdgePortal(curPortal.m_rawL, curPortal.m_rawR, EdgePortal::EDGE_PORTAL, 0u));
    EdgePortal& added = outPortals[outPortals.size - 1];

    if (needL) {
        const Vector3 perp = RotateZ(dirL, rotSign * kHalfPi);
        added.m_insetL = curPortal.m_rawL + perp * agentRadius;
    } else {
        added.m_insetL = curPortal.m_insetL;
    }

    if (needR) {
        const Vector3 perp = RotateZ(dirR, rotSign * (-kHalfPi));
        added.m_insetR = curPortal.m_rawR + perp * agentRadius;
    } else {
        added.m_insetR = curPortal.m_insetR;
    }
}

// 0x005ef990 (PDB: 0x005f2760)
void AddAdditionalPortals(Array<EdgePortal>& portals, float agentRadius)
{
    if (portals.size == 0) {
        return;
    }

    Array<EdgePortal> expanded;
    expanded.reserve(portals.size);

    for (int i = 0; i < static_cast<int>(portals.size) - 1; ++i) {
        expanded.push_back(portals[i]);

        if (portals[i].m_type == EdgePortal::EDGE_PORTAL) {
            AddFarEndPortalIfNeeded(portals[i + 1], portals[i], -1.0f, agentRadius, expanded);
        }
        if (portals[i + 1].m_type == EdgePortal::EDGE_PORTAL) {
            AddFarEndPortalIfNeeded(portals[i], portals[i + 1], 1.0f, agentRadius, expanded);
        }
    }

    expanded.push_back(portals[portals.size - 1]);
    portals = expanded;
}

// 0x005efb10 (PDB: 0x005f28e0)
void ExtractMinDistPath(const Array<EdgePortal>& portals, Array<CornerPt>& outCorners)
{
    outCorners.reserve(portals.size);

    CornerPt startPt;
    startPt.m_pos = portals[0].m_rawL;
    startPt.m_portalIndex = 0;
    startPt.m_type = EdgePortal::START_PORTAL;
    startPt.m_userData = 0u;
    outCorners.push_back(startPt);

    if (portals.size == 2u) {
        CornerPt endPt;
        endPt.m_pos = portals[1].m_rawL;
        endPt.m_portalIndex = 1;
        endPt.m_type = EdgePortal::END_PORTAL;
        endPt.m_userData = 0u;
        outCorners.push_back(endPt);
        return;
    }

    Vector3 curPos = portals[0].m_rawL;
    int curPortalIdx = 0;
    const int lastPortalIdx = static_cast<int>(portals.size) - 1;

    do {
        CornerPt nextCorner;
        GetNextCornerInPath(portals, curPortalIdx, curPos, nextCorner);
        outCorners.push_back(nextCorner);
        curPos = nextCorner.m_pos;
        curPortalIdx = nextCorner.m_portalIndex;
    } while (curPortalIdx != lastPortalIdx);
}

// 0x005efd80 (PDB: 0x005f2b50)
Path* GeneratePolylinePathWithinAreaPath(
    const Vector3& startPos,
    const Vector3& endPos,
    const Array<APLink>& areaPath,
    float agentRadius,
    BasePtr basePtr)
{
    Array<EdgePortal> portals;
    GeneratePortals(startPos, endPos, areaPath, agentRadius, basePtr, portals);
    AddAdditionalPortals(portals, agentRadius);

    Array<CornerPt> corners;
    ExtractMinDistPath(portals, corners);

    if (corners.size == 0) {
        return nullptr;
    }

    void* mem = Alloc::Default()->Alloc(sizeof(Path), kMemTagDefault);
    if (!mem) {
        return nullptr;
    }
    Path* pPath = new (mem) Path();
    const int numSegs = static_cast<int>(corners.size) - 1;
    pPath->m_segments.reserve(static_cast<uint32_t>(numSegs));

    for (int i = 0; i < numSegs; ++i) {
        PathSegment seg;
        seg.m_startPos = corners[i].m_pos;
        seg.m_endPos = corners[i + 1].m_pos;
        const bool isPortal = (corners[i].m_type == EdgePortal::PLAN_PORTAL_SRC);
        seg.m_type = isPortal ? PathSegment::PLAN_PORTAL : PathSegment::WALKING;
        seg.m_userData = isPortal ? corners[i].m_userData : 0u;
        pPath->m_segments.push_back(seg);
    }

    return pPath;
}

} // namespace cdc
