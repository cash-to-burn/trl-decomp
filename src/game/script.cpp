#include "game/script.h"

#include "game/Save/SaveInfo.h"
#include "game/collide.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/obtable.h"
#include "game/spline.h"
#include <cmath>

// 0x005c7b70 (PDB: 0x005ca120 / ?SFXPROG_EndInstanceSounds@@YAXPAUSoundInstanceData@@@Z)
extern void SFXPROG_EndInstanceSounds(SoundInstanceData* soundInstances);

namespace {

float ClampSplineFrame(const MultiSpline* multiSpline, int frame)
{
    const unsigned int numFrames = SCRIPT_CountFramesInSpline(multiSpline);
    if (frame >= 0 && static_cast<unsigned int>(frame) <= numFrames) {
        return static_cast<float>(frame);
    }
    return static_cast<float>(numFrames);
}

void UpdateBGInstanceRadius(BGInstance* bgInstance, const cdc::Vector3& scale)
{
    const float ax = std::fabs(scale.x);
    const float ay = std::fabs(scale.y);
    const float az = std::fabs(scale.z);
    float maxAxis = ax;
    if (ay > maxAxis) {
        maxAxis = ay;
    }
    if (az > maxAxis) {
        maxAxis = az;
    }
    bgInstance->radius = maxAxis * bgInstance->originalRadius;
}

void ApplyBGInstanceSplineTransforms(BGInstance* bgInstance, MultiSpline* spline, cdc::Matrix* outMatrix)
{
    outMatrix->Identity();
    outMatrix->SetTrans(bgInstance->bgObject->pivotOffset);

    cdc::Matrix introRot = bgInstance->introMatrix;
    introRot.SetTrans(cdc::Vector3::Make(0.0f, 0.0f, 0.0f));
    cdc::Mul4x4(outMatrix, introRot, *outMatrix);

    if (spline->scaling != nullptr) {
        const cdc::Vector3 scale = spline->GetScale();
        outMatrix->Scale(scale);
        UpdateBGInstanceRadius(bgInstance, scale);
    }

    if (spline->rotational != nullptr) {
        spline->curRotMatrix.Build(spline->GetQuaternion());
        cdc::Mul4x4(outMatrix, spline->curRotMatrix, *outMatrix);
    }
}

uint8_t ComputeSplineLoopFlags(unsigned int bgFlags)
{
    if ((bgFlags & 0x10u) != 0) {
        return 1;
    }
    if ((bgFlags & 0x20u) != 0) {
        return 2;
    }
    if ((bgFlags & 0x40u) != 0) {
        return 4;
    }
    if ((bgFlags & 0x80u) != 0) {
        return 1;
    }
    return 0;
}

} // namespace

// 0x004651f0 (PDB: 0x00466b90 / ?GetQuaternion@MultiSpline@@QBE?AVQuat@cdc@@XZ)
cdc::Quat MultiSpline::GetQuaternion() const
{
    if (rotational != nullptr) {
        return rotational->GetQuaternion(curRotational);
    }
    return cdc::Quat::Identity();
}

// 0x00465270 (PDB: 0x00466c10 / ?GetScale@MultiSpline@@QBE?AVVector3@cdc@@XZ)
cdc::Vector3 MultiSpline::GetScale() const
{
    if (scaling != nullptr) {
        return scaling->GetPoint(curScaling);
    }
    return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
}

// 0x004652f0 (PDB: 0x00466cb0 / ?SCRIPT_CountFramesInSpline@@YAIPBUMultiSpline@@@Z)
unsigned int SCRIPT_CountFramesInSpline(const MultiSpline* multiSpline)
{
    if (multiSpline == nullptr) {
        return 0;
    }
    if (multiSpline->positional != nullptr) {
        return static_cast<unsigned int>(multiSpline->positional->count);
    }
    if (multiSpline->rotational != nullptr) {
        return static_cast<unsigned int>(multiSpline->rotational->count);
    }
    if (multiSpline->scaling != nullptr) {
        return static_cast<unsigned int>(multiSpline->scaling->count);
    }
    return 0;
}

// 0x00465320 (PDB: 0x00466ce0 / ?SCRIPT_GetSplineFrameNumber@@YAIPBUMultiSpline@@@Z)
unsigned int SCRIPT_GetSplineFrameNumber(const MultiSpline* multiSpline)
{
    return static_cast<unsigned int>(multiSpline->GetFrameNumber());
}

// 0x00465330 (PDB: 0x00466cf0 / ?SCRIPT_GetMultiSpline@@YAPAUMultiSpline@@PAUInstance@@@Z)
MultiSpline* SCRIPT_GetMultiSpline(Instance* instance)
{
    if (instance != nullptr && instance->intro != nullptr) {
        return instance->intro->multiSpline;
    }
    return nullptr;
}

// 0x00465350 (PDB: 0x00466d10 / ?SCRIPT_InstanceSplineInit@@YAXPAUInstance@@@Z)
void SCRIPT_InstanceSplineInit(Instance* instance)
{
    MultiSpline* multiSpline = SCRIPT_GetMultiSpline(instance);
    if (multiSpline == nullptr) {
        return;
    }

    if (multiSpline->positional != nullptr) {
        const cdc::Vector3 point = multiSpline->GetPoint();
        instance->position = point;
        instance->oldPos = point;
    }

    if (multiSpline->rotational != nullptr) {
        multiSpline->curRotMatrix.Build(multiSpline->GetQuaternion());
        instance->iflags |= 1;
    }

    if (multiSpline->scaling != nullptr) {
        instance->scale = multiSpline->GetScale();
    }
}

// 0x00465420 (PDB: 0x00466de0 / ?SCRIPT_InstanceSplineSet@@YAXPAUInstance@@H@Z)
void SCRIPT_InstanceSplineSet(Instance* instance, int frame)
{
    MultiSpline* multiSpline = SCRIPT_GetMultiSpline(instance);
    if (multiSpline == nullptr) {
        return;
    }

    multiSpline->SetFrameNumber(ClampSplineFrame(multiSpline, frame));

    if (multiSpline->positional != nullptr) {
        const cdc::Vector3 prevOldPos = instance->oldPos;
        const cdc::Vector3 point = multiSpline->GetPoint();
        instance->position = point;
        COLLIDE_UpdateAllTransformsf(instance, point - prevOldPos);
    }

    if (multiSpline->rotational != nullptr) {
        multiSpline->curRotMatrix.Build(multiSpline->GetQuaternion());
    }

    if (multiSpline->scaling != nullptr) {
        instance->scale = multiSpline->GetScale();
    }
}

// 0x00465550 (PDB: 0x00466f10 / ?SCRIPT_InstanceSplineProcess@@YA_NPAUInstance@@PAUMultiSpline@@M@Z)
bool SCRIPT_InstanceSplineProcess(Instance* instance, MultiSpline* spline, float time)
{
    spline->Step(time * g_gameTracker.timeMult);

    if (spline->scaling != nullptr) {
        instance->scale = spline->GetScale();
    }

    if (spline->rotational != nullptr) {
        spline->curRotMatrix.Build(spline->GetQuaternion());
    }

    if (spline->positional != nullptr) {
        instance->position = spline->GetPoint();
    }

    return spline->AtBegin() || spline->AtEnd();
}

// 0x00465620 (PDB: 0x00466fe0 / ?SCRIPT_FadeOutProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
void SCRIPT_FadeOutProcess(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;

    instance->fadeValue += g_gameTracker.timeMult * 0.03125f;
    if (instance->fadeValue >= 1.0f) {
        INSTANCE_PlainDeath(instance);
    }
}

// 0x00465660 (PDB: 0x00467020 / ?SCRIPT_KillInstance@@YAXPAUInstance@@H@Z)
void SCRIPT_KillInstance(Instance* instance, int killMode)
{
    if (killMode >= 0x100) {
        INSTANCE_Post(instance, 0x40017, killMode - 0x100);
        return;
    }

    if (instance->object != nullptr && (instance->object->oflags2 & 0x100000) != 0) {
        INSTANCE_Post(instance, 0x40043, 0);
        return;
    }

    if (killMode == 0) {
        SAVE_UndestroyInstance(instance);
        return;
    }

    SFXPROG_EndInstanceSounds(instance->soundInstances);

    if (killMode == 4) {
        instance->processFunc = SCRIPT_FadeOutProcess;
    } else {
        INSTANCE_PlainDeath(instance);
    }
}

// 0x004656f0 (PDB: 0x004670b0 / ?SCRIPT_CountFramesInSpline@@YAIPAUInstance@@@Z)
unsigned int SCRIPT_CountFramesInSpline(Instance* instance)
{
    MultiSpline* multiSpline = SCRIPT_GetMultiSpline(instance);
    return SCRIPT_CountFramesInSpline(multiSpline);
}

// 0x00465740 (PDB: 0x00467100 / ?SCRIPT_BgInstanceSplineInit@@YAXPAUBGInstance@@@Z)
void SCRIPT_BgInstanceSplineInit(BGInstance* bgInstance)
{
    MultiSpline* spline = bgInstance->multiSpline;
    if (spline == nullptr) {
        return;
    }

    bgInstance->matrix.Identity();
    bgInstance->matrix.SetTrans(bgInstance->bgObject->pivotOffset);

    cdc::Matrix introRot = bgInstance->introMatrix;
    introRot.SetTrans(cdc::Vector3::Make(0.0f, 0.0f, 0.0f));
    cdc::Mul4x4(&bgInstance->matrix, introRot, bgInstance->matrix);

    const uint8_t loopFlags = ComputeSplineLoopFlags(bgInstance->flags);

    if (spline->scaling != nullptr) {
        spline->scaling->flags = static_cast<uint8_t>(loopFlags | (spline->scaling->flags & 0x08u));
        const cdc::Vector3 scale = spline->GetScale();
        bgInstance->matrix.Scale(scale);
        UpdateBGInstanceRadius(bgInstance, scale);
    }

    if (spline->rotational != nullptr) {
        spline->rotational->flags = loopFlags;
        spline->curRotMatrix.Build(spline->GetQuaternion());
        cdc::Mul4x4(&bgInstance->matrix, spline->curRotMatrix, bgInstance->matrix);
    }

    if (spline->positional != nullptr) {
        spline->positional->flags = static_cast<uint8_t>(loopFlags | (spline->positional->flags & 0x08u));
        const cdc::Vector3 pos = spline->GetPoint();
        bgInstance->matrix.SetTrans(bgInstance->matrix.col3 + pos);
    }
}

// 0x00465990 (PDB: 0x00467350 / ?SCRIPT_BgInstanceSplineSet@@YAXPAUBGInstance@@H@Z)
void SCRIPT_BgInstanceSplineSet(BGInstance* bgInstance, int frame)
{
    MultiSpline* spline = bgInstance->multiSpline;
    if (spline == nullptr) {
        return;
    }

    spline->SetFrameNumber(ClampSplineFrame(spline, frame));
    ApplyBGInstanceSplineTransforms(bgInstance, spline, &bgInstance->matrix);

    if (spline->positional != nullptr) {
        const cdc::Vector3 pos = spline->GetPoint();
        bgInstance->matrix.SetTrans(bgInstance->matrix.col3 + pos);
    }
}

// 0x00465bc0 (PDB: 0x00467580 / ?SCRIPT_BgInstanceSplineProcess@@YA_NPAUBGInstance@@PAUMultiSpline@@M@Z)
bool SCRIPT_BgInstanceSplineProcess(BGInstance* bgInstance, MultiSpline* spline, float time)
{
    spline->Step(time * g_gameTracker.timeMult);

    cdc::Matrix mat;
    ApplyBGInstanceSplineTransforms(bgInstance, spline, &mat);

    const cdc::Vector translationOffset = (spline->positional != nullptr)
        ? static_cast<cdc::Vector>(spline->GetPoint())
        : bgInstance->introMatrix.col3;
    mat.SetTrans(mat.col3 + translationOffset);

    bgInstance->matrix = mat;

    return spline->AtBegin() || spline->AtEnd();
}
