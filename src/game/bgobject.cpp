#include "game/bgobject.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/collide.h"
#include "game/g2/quatg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/script.h"
#include "game/spline.h"

// 0x004068e0 (PDB: 0x00407040 / ?DRAW_AnimateAndScroll@@YAXPAUScrollInfo@@PAUAnimatedInfo@@@Z)
extern void DRAW_AnimateAndScroll(void* scrollInfo, void* animatedInfo);

// 0x00432510 (PDB: 0x004334e0 / ?Print@Font@@QAAXPBDZZ)
extern void FONT_DebugPrint(const char* fmt, ...);

namespace {

bool DidForwardStepHitTarget(int prevFrame, int curFrame, int maxFrames, int target)
{
    if (curFrame >= target && prevFrame <= target) {
        return true;
    }
    // Handle spline loop wrap-around where curFrame wrapped below prevFrame.
    return curFrame < prevFrame && curFrame >= target && prevFrame <= maxFrames + target;
}

bool DidReverseStepHitTarget(int prevFrame, int curFrame, int maxFrames, int target)
{
    if (curFrame <= target && prevFrame >= target) {
        return true;
    }
    if (curFrame <= target && prevFrame < curFrame && maxFrames + prevFrame >= target) {
        return true;
    }
    return curFrame >= maxFrames;
}

} // namespace

// 0x0041d5f0 (PDB: 0x0041c5c0 / ?BGOBJECT_SplineUpdate@@YAXPAUBGInstance@@PAUMultiSpline@@@Z)
void BGOBJECT_SplineUpdate(BGInstance* bgInstance, MultiSpline* multiSpline)
{
    const int dir = ((bgInstance->flags & 0x100u) != 0) ? -1 : 1;
    int prevFrame = static_cast<int>(SCRIPT_GetSplineFrameNumber(multiSpline));
    int hitEnd = SCRIPT_BgInstanceSplineProcess(bgInstance, multiSpline, static_cast<float>(dir)) ? 1 : 0;

    if ((bgInstance->flags & 0x80ffu) != 0) {
        const int curFrame = static_cast<int>(SCRIPT_GetSplineFrameNumber(multiSpline));
        const int maxFrames = static_cast<int>(SCRIPT_CountFramesInSpline(multiSpline));

        if ((bgInstance->flags & 0x1u) != 0) {
            if (static_cast<int16_t>(dir) > 0 && prevFrame > maxFrames) {
                prevFrame = maxFrames;
            }
            const int target = bgInstance->targetFrame;
            const bool reached = (static_cast<int16_t>(dir) > 0)
                ? DidForwardStepHitTarget(prevFrame, curFrame, maxFrames, target)
                : DidReverseStepHitTarget(prevFrame, curFrame, maxFrames, target);

            if (reached) {
                bgInstance->flags &= ~0x200u;
                SCRIPT_BgInstanceSplineSet(bgInstance, target);
                bgInstance->flags &= ~0x1u;
                hitEnd = 0;
            }
        }

        if ((bgInstance->flags & 0x2u) != 0) {
            if (bgInstance->clipBeg < 0) {
                bgInstance->clipBeg = 0;
            }
            if (bgInstance->clipEnd > maxFrames) {
                bgInstance->clipEnd = static_cast<int16_t>(maxFrames);
            }

            if ((g_gameTracker.flags & 0x400000u) != 0) {
                FONT_DebugPrint(
                    "Spline BGINSTANCE uid(%d) : clip(%d,%d) prevFrame=%d, frame=%d\n",
                    bgInstance->id,
                    bgInstance->clipBeg,
                    bgInstance->clipEnd,
                    prevFrame,
                    curFrame
                );
            }

            const bool isLooping = (multiSpline->positional->flags & 0x06u) != 0;
            if (static_cast<int16_t>(dir) == 1) {
                if ((prevFrame <= bgInstance->clipEnd && curFrame >= bgInstance->clipEnd) ||
                    curFrame < bgInstance->clipBeg) {
                    if (!isLooping) {
                        SCRIPT_BgInstanceSplineSet(bgInstance, bgInstance->clipEnd);
                        hitEnd = 1;
                    } else {
                        SCRIPT_BgInstanceSplineSet(bgInstance, bgInstance->clipBeg);
                    }
                }
            } else {
                if ((prevFrame >= bgInstance->clipBeg && curFrame <= bgInstance->clipBeg) ||
                    curFrame > bgInstance->clipEnd) {
                    if (!isLooping) {
                        SCRIPT_BgInstanceSplineSet(bgInstance, bgInstance->clipBeg);
                        hitEnd = 1;
                    } else {
                        SCRIPT_BgInstanceSplineSet(bgInstance, bgInstance->clipEnd);
                    }
                }
            }
        }
    } else if ((g_gameTracker.flags & 0x400000u) != 0) {
        FONT_DebugPrint(
            "Spline BGINSTANCE uid(%d) prevFrame=%d, frame=%d\n",
            bgInstance->id,
            prevFrame,
            static_cast<int>(SCRIPT_GetSplineFrameNumber(multiSpline))
        );
    }

    if (hitEnd > 0) {
        if ((bgInstance->flags & 0x80u) != 0) {
            bgInstance->flags ^= 0x100u;
        } else {
            bgInstance->flags &= ~0x200u;
        }
    }
}

// 0x0041d860 (PDB: 0x0041c830 / ?BGOBJECT_UnlinkFromParent@@YAXPAUBGInstance@@@Z)
void BGOBJECT_UnlinkFromParent(BGInstance* bgInstance)
{
    bgInstance->linkInstance = nullptr;
    bgInstance->linkSeg = 0;
}

// 0x0041d880 (PDB: 0x0041c850 / ?BGOBJECT_LinkToParent@@YAXPAUBGInstance@@PAUInstance@@H@Z)
void BGOBJECT_LinkToParent(BGInstance* bgInstance, Instance* instance, int seg)
{
    bgInstance->linkInstance = instance;
    bgInstance->linkSeg = static_cast<int16_t>(seg);
}

// 0x0041d8a0 (PDB: 0x0041c870 / ?BGOBJECT_InitObjects@@YAXPAUTerrain@@@Z)
void BGOBJECT_InitObjects(Terrain* terrain)
{
    for (int i = 0; i < terrain->numBGInstances; ++i) {
        BGInstance* bgInstance = &terrain->BGInstanceList[i];
        if (bgInstance->multiSpline != nullptr) {
            SCRIPT_BgInstanceSplineInit(bgInstance);
        }
    }
}

// 0x0041d8e0 (PDB: 0x0041c8b0 / ?BGOBJECT_DynamicLinkToParent@@YAXPAUBGInstance@@PAUInstance@@H@Z)
void BGOBJECT_DynamicLinkToParent(BGInstance* bgInstance, Instance* instance, int seg)
{
    bgInstance->matrix.Identity();
    bgInstance->matrix.SetTrans(-bgInstance->bgObject->pivotOffset);

    cdc::Matrix worldMat;
    cdc::Mul4x4(&worldMat, bgInstance->introMatrix, bgInstance->matrix);
    bgInstance->matrix = worldMat;

    const cdc::Matrix& parentSegMat = instance->matrix[seg];
    cdc::Matrix invParent;
    cdc::OrthonormalInverse3x3(&invParent, parentSegMat);

    const cdc::Vector3 delta = bgInstance->matrix.col3 - parentSegMat.col3;
    const cdc::Vector3 relTrans = cdc::Mul3x3(invParent, delta);

    HMarker hmarker;
    hmarker.segment = seg;
    hmarker.index = 0;
    hmarker.px = relTrans.x;
    hmarker.py = relTrans.y;
    hmarker.pz = relTrans.z;

    cdc::Matrix relMat;
    cdc::Mul4x4(&relMat, invParent, bgInstance->matrix);
    instance->relativeMatrix = relMat;

    _G2EulerAngles_Type euler;
    G2EulerAngles_FromMatrixf(&euler, &instance->relativeMatrix, 0x15);
    hmarker.rx = euler.x;
    hmarker.ry = euler.y;
    hmarker.rz = euler.z;

    const int markerID = COLLIDE_InsertDynamicMarker(instance, &hmarker);
    bgInstance->linkInstance = instance;
    bgInstance->linkSeg = static_cast<int16_t>(-markerID);
}

// 0x0041da60 (PDB: 0x0041ca30 / ?BGOBJECT_Process@@YAXPAUTerrain@@PAUCameraCore@@@Z)
void BGOBJECT_Process(Terrain* terrain, CameraCore* camera)
{
    (void)camera;

    for (int i = 0; i < terrain->numBGObjects; ++i) {
        BGObject* bgObject = &terrain->BGObjectList[i];
        DRAW_AnimateAndScroll(bgObject->scrollInfo, bgObject->animatedInfo);
    }

    for (int i = 0; i < terrain->numBGInstances; ++i) {
        BGInstance* bgInstance = &terrain->BGInstanceList[i];
        if (bgInstance->linkInstance != nullptr) {
            bgInstance->matrix.Identity();
            bgInstance->matrix.SetTrans(bgInstance->bgObject->pivotOffset);

            cdc::Matrix outMat;
            if (bgInstance->linkSeg < 0) {
                cdc::Matrix markerMat;
                COLLIDE_GetHMarkerTransformFromID(
                    bgInstance->linkInstance,
                    -static_cast<int>(bgInstance->linkSeg),
                    &markerMat,
                    false
                );
                cdc::Mul4x4(&outMat, markerMat, bgInstance->matrix);
            } else {
                cdc::Mul4x4(&outMat, bgInstance->linkInstance->matrix[bgInstance->linkSeg], bgInstance->matrix);
            }
            bgInstance->matrix = outMat;
        } else if (bgInstance->multiSpline != nullptr && (bgInstance->flags & 0x200u) != 0) {
            BGOBJECT_SplineUpdate(bgInstance, bgInstance->multiSpline);
        }
    }
}
