#include "game/WorldRep/MarkupTargeting.h"

#include <cmath>
#include "game/main.h"
#include "game/math3d.h"
#include "game/player/player.h"

// 0x004dee60 in retail (PDB: 0x004702f0 / ?DEBUG_DrawLine@@YAXHHHABVVector3@cdc@@0@Z)
extern void DEBUG_DrawLine(int r, int g, int b, const cdc::Vector3& start, const cdc::Vector3& end);

namespace {

constexpr float kPiOver180 = 0.01745329238474369f; // 0x00f01468 (0x3c8efa35)

// 0x005d7590 (PDB: 0x005da0b0 / ?GetTargetVector@@YA?AVVector3@cdc@@W4TargetingType@@PBVMarkUpBox@@PBUInstance@@ABV12@@Z)
static cdc::Vector3 GetTargetVector(TargetingType type, const MarkUpBox* box, const Instance* inst, const cdc::Vector3& refPos)
{
    switch (type) {
        case TT_Markup: {
            cdc::Vector3 pos = cdc::Vector3::Make(
                box->markup->pos[0],
                box->markup->pos[1],
                box->markup->pos[2],
                0.0f);
            if (box->IsDynamic()) {
                return cdc::Mul3x4(*box->instance->matrix, pos);
            }
            return pos;
        }

        case TT_MarkupPolyLineStart:
            return box->GetSegmentPos(0);

        case TT_MarkupPolyLineEnd:
            return box->GetSegmentPos(box->nSegments);

        case TT_MarkupPolyLineNearestPoint: {
            const cdc::Matrix* mat = box->IsDynamic() ? box->instance->matrix : nullptr;
            float segT = 0.0f;
            float segIdx = 0.0f;
            return PLAYER_PolyLineGetNearestPointTarget(box->markup->polyLine, refPos, &segT, &segIdx, mat);
        }

        case TT_Instance:
        default:
            return inst->position;
    }
}

} // namespace

// 0x005d7700 (PDB: 0x005da220 / ?Apply@TargetingQuery@@QAE_NPBVMarkUpBox@@PBUInstance@@@Z)
bool TargetingQuery::Apply(const MarkUpBox* box, const Instance* inst)
{
    const MarkUp* markup = box->markup;
    switch (type) {
        case TQ_Distance: {
            const cdc::Vector3 src = GetTargetVector(source, box, inst, inst->position);
            const cdc::Vector3 dst = GetTargetVector(destination, box, inst, inst->position);
            if ((g_gameTracker.debugFlags2 & 0x00010000u) != 0) {
                DEBUG_DrawLine(0x80, 0xff, 0x80, src, dst);
            }
            return cdc::Dist3(src, dst) < value;
        }

        case TQ_HorizontalDistance: {
            const cdc::Vector3 src = GetTargetVector(source, box, inst, inst->position);
            const cdc::Vector3 dst = GetTargetVector(destination, box, inst, inst->position);
            const cdc::Vector3 dstFlat = cdc::Vector3::Make(dst.x, dst.y, src.z, 0.0f);
            if ((g_gameTracker.debugFlags2 & 0x00010000u) != 0) {
                DEBUG_DrawLine(0xff, 0x80, 0x80, src, dstFlat);
            }
            return cdc::Dist2(src, dst) < value;
        }

        case TQ_Facing: {
            const cdc::Vector3 src = GetTargetVector(source, box, inst, inst->position);
            const cdc::Vector3 dst = GetTargetVector(destination, box, inst, inst->position);
            const float angle = MATH3D_AngleFromPosToPosf(&src, &dst);
            const float diff = MATH3D_AngleDifff(gPlayerSM->fInp.GetZDir(), angle);
            return std::fabs(diff) < value * kPiOver180;
        }

        case TQ_VerticalRange: {
            const cdc::Vector3 src = GetTargetVector(source, box, inst, inst->position);
            const cdc::Vector3 dst = GetTargetVector(destination, box, inst, inst->position);

            const float loZ = static_cast<float>(markup->bbox[2]) + dst.z - value;
            if ((g_gameTracker.debugFlags2 & 0x00010000u) != 0) {
                DEBUG_DrawLine(0x80, 0x80, 0xff, src, cdc::Vector3::Make(dst.x, dst.y, loZ, 0.0f));
            }

            const float hiZ = static_cast<float>(markup->bbox[5]) + dst.z + value;
            if ((g_gameTracker.debugFlags2 & 0x00010000u) != 0) {
                DEBUG_DrawLine(0x80, 0x80, 0xff, src, cdc::Vector3::Make(dst.x, dst.y, hiZ, 0.0f));
            }

            return (loZ < src.z) && (hiZ > src.z);
        }

        default:
            return false;
    }
}

// 0x005d7af0 (PDB: 0x005da610 / ?QueryTarget@TargetingMarkupTest@@QAE_NPBVMarkUpBox@@PBUInstance@@@Z)
bool TargetingMarkupTest::QueryTarget(const MarkUpBox* box, const Instance* inst)
{
    if (numQueries == 0) {
        return false;
    }
    TargetingQuery* const* queryList = Queries();
    for (int i = 0; i < numQueries; ++i) {
        if (!queryList[i]->Apply(box, inst)) {
            return false;
        }
    }
    return true;
}

// 0x005d7b50 (PDB: 0x005da670 / ?RunTests@TargetingSearch@@QAEPAVMarkUpBox@@PBUInstance@@@Z)
MarkUpBox* TargetingSearch::RunTests(const Instance* inst)
{
    int numDetected = 0;
    MarkUpBox** detected = gMarkUpDetector->GetMarkUpDetected(
        gPlayerMovementMarkUpID,
        numDetected,
        excludeMask,
        includeMask);

    TargetingMarkupTest* const* testList = Tests();
    for (int i = 0; i < numDetected; ++i) {
        if (PLAYER_CheckMarkupGroundAttachment(detected[i])) {
            return detected[i];
        }
        for (int j = 0; j < numTests; ++j) {
            if ((static_cast<uint32_t>(testList[j]->testType) & detected[i]->flags) != 0 &&
                testList[j]->QueryTarget(detected[i], inst)) {
                return detected[i];
            }
        }
    }

    return nullptr;
}
