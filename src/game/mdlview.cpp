#include "game/mdlview.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Save/SaveInfo.h"
#include "game/camera/camera.h"
#include "game/forwarddynamics.h"
#include "game/g2/emulateg2.h"
#include "game/g2/instncg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/obtable.h"

extern GameTracker gameTrackerX;  // 0x010e52b0
extern Camera theCamera;          // 0x010fc5a0

// 0x005d3e00 (STREAM_GetObjectTracker)
extern ObjectTracker* STREAM_GetObjectTracker(const char* name, int streamUnitID);

namespace {

static cdc::Vector3 s_mdlviewCamOffset;      // 0x010e5920
static cdc::Vector3 s_mdlviewSavedFocusPos;  // 0x010e5930
static uint8_t s_mdlviewCameraFlags = 1;     // 0x00f15434

static inline cdc::Vector3 MakeVec3(float x, float y, float z)
{
    cdc::Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 0.0f;
    return v;
}

static inline cdc::Vector3 FromVec(const cdc::Vector& v)
{
    cdc::Vector3 out;
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
    out.w = v.w;
    return out;
}

} // namespace

// 0x004605b0 (PDB: 0x00461d60 / ?MDLVIEW_InitInstance@@YAXPAUInstance@@@Z)
void MDLVIEW_InitInstance(Instance* inst)
{
    Object* obj = inst->object;
    if ((obj->oflags2 & 0x80u) == 0u) {
        int numSections = G2Instance_GetNumSections(inst);
        G2EmulationInstanceSetTotalSections(inst, static_cast<short>(numSections));

        int startSeg = 0;
        const int16_t* sectionEndList = &obj->sectionA;
        for (int s = 0; s < numSections; ++s) {
            int endSeg = sectionEndList[s];
            int maxSeg = obj->modelList[0]->numSegments - 1;
            if (endSeg > maxSeg) {
                endSeg = maxSeg;
            }
            if (endSeg == -1) {
                Model* curModel = obj->modelList[inst->currentRenderModel];
                G2EmulationInstanceSetStartAndEndSegment(
                    inst,
                    s,
                    static_cast<short>(startSeg),
                    static_cast<short>(curModel->numSegments - 1));
            } else {
                G2EmulationInstanceSetStartAndEndSegment(
                    inst,
                    s,
                    static_cast<short>(startSeg),
                    static_cast<short>(endSeg));
                startSeg = endSeg + 1;
            }
        }
    }

    s_mdlviewCamOffset.x = 0.0f;
    s_mdlviewCamOffset.y = 0.0f;
    s_mdlviewCamOffset.z = 256.0f;
}

// 0x00460680 (PDB: 0x00461e30 / ?MDLVIEW_IntroduceInstance@@YAPAUInstance@@PBD@Z)
Instance* MDLVIEW_IntroduceInstance(const char* name)
{
    ObjectTracker* tracker = STREAM_GetObjectTracker(name, -1);
    Object* obj = tracker->object;
    Instance* inst = INSTANCE_NewInstance();
    if (inst == nullptr) {
        return nullptr;
    }

    ++tracker->numInUse;

    int16_t birthId = GlobalSave->CurrentBirthID;
    GlobalSave->CurrentBirthID = static_cast<int16_t>(birthId + 1);
    INSTANCE_DefaultInit(inst, obj, 0, birthId);

    inst->introUniqueID = 0x4000;
    inst->introNum = 99;
    inst->birthStreamUnitID = gameTrackerX.StreamUnitID;
    INSTANCE_SetCurrentStreamUnitID(inst, gameTrackerX.StreamUnitID);

    inst->initialPos = FromVec(inst->position);
    inst->oldPos = inst->position;
    inst->scale.x = 1.0f;
    inst->scale.y = 1.0f;
    inst->scale.z = 1.0f;
    inst->iflags |= 0x400u;
    inst->iflags2 |= 0x20000u;

    INSTANCE_InsertInstanceGroup(inst);
    MDLVIEW_InitInstance(inst);

    inst->iflags = (inst->iflags & ~0x02000000u) | 0x00100000u;
    inst->iflags2 |= 0x80u;

    if (gLoadingCloth == 0) {
        INSTANCE_InitEffects(inst, obj, true);
    }

    inst->iflags2 |= 0x200000u;
    if (obj->maxCheckeeDistance != 0.0f) {
        inst->maxCheckeeDistance = obj->maxCheckeeDistance;
    }

    return inst;
}

// 0x004607e0 (PDB: 0x00461fb0 / ?MDLVIEW_Camera@@YAXXZ)
void MDLVIEW_Camera()
{
    cdc::Vector3 localOffset = MakeVec3(0.0f, -theCamera.focusDistance, 0.0f);
    cdc::Matrix rotMat;
    rotMat.Build(theCamera.core.Rotation);

    cdc::Vector rotated = cdc::Mul3x3(rotMat, localOffset);

    if ((s_mdlviewCameraFlags & 1u) != 0u) {
        const cdc::Vector& focusPos = theCamera.focusInstance->position;
        theCamera.core.position.x = focusPos.x + rotated.x + s_mdlviewCamOffset.x;
        theCamera.core.position.y = focusPos.y + rotated.y + s_mdlviewCamOffset.y;
        theCamera.core.position.z = focusPos.z + rotated.z + s_mdlviewCamOffset.z;
        s_mdlviewSavedFocusPos = FromVec(focusPos);
    } else {
        theCamera.core.position.x = s_mdlviewSavedFocusPos.x + rotated.x + s_mdlviewCamOffset.x;
        theCamera.core.position.y = s_mdlviewSavedFocusPos.y + rotated.y + s_mdlviewCamOffset.y;
        theCamera.core.position.z = s_mdlviewSavedFocusPos.z + rotated.z + s_mdlviewCamOffset.z;
    }
}
