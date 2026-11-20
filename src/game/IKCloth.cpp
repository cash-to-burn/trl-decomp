#include "game/IKCloth.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/anim/anim.h"
#include "game/g2/emulateg2.h"
#include "game/g2/quatg2.h"
#include "game/instance.h"
#include <cstdint>

// 0x004543c0 (PDB: 0x004559c0 / ?COLLIDE_ClothFollowerInterpDone@@YAXPAUClothNode@@@Z)
void COLLIDE_ClothFollowerInterpDone(ClothNode* node)
{
    AnimProcessor* animProc = node->instance->animComponent->mAnimProcessor;
    cdc::Matrix* segMatrices = animProc->mSegMatrices;

    cdc::Quat qInfluence;
    cdc::Quat qJoint;
    cdc::Quat qBlend;

    G2Quat_FromMatrixf(&qInfluence, &segMatrices[node->influenceIndex]);
    G2Quat_FromMatrixf(&qJoint, &segMatrices[node->index]);
    G2Quat_Slerp(node->weight, &qJoint, &qInfluence, &qBlend, 0);

    cdc::Matrix blendMat;
    blendMat.Build(qBlend);

    _G2EulerAngles_Type euler;
    G2EulerAngles_FromMatrixf(&euler, &blendMat, 21);

    animProc->EnableController(node->index, G2ANIM_CTRLRTYPE_SET_LOCALROT);

    cdc::Vector3 eulerVec = cdc::Vector3::Make(euler.x, euler.y, euler.z, 0.0f);
    G2EmulationSetInterpController_Vector(
        node->instance,
        node->index,
        G2ANIM_CTRLRTYPE_SET_LOCALROT,
        &eulerVec,
        node->frames,
        static_cast<int>(reinterpret_cast<intptr_t>(node)));
}
