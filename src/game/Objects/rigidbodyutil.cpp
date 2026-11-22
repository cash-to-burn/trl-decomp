#include "game/Objects/rigidbodyutil.h"

#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Physics/MultibodyClient.h"
#include "game/collide.h"
#include "game/globalinfo.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/markup.h"
#include "game/miniInstance.h"
#include "game/player/player.h"
#include "game/state.h"

#include <cmath>
#include <cstdint>

extern GameTracker gameTrackerX; // 0x010e52b0 (PDB: 0x010e7ff0)

namespace {

static constexpr float kMsPerFrame = 33.333332f;     // 0x00f05028
static constexpr float kNegMsPerFrame = -33.333332f; // 0x00f0502c
static constexpr float kPercentScale = 0.01f;        // 0x00eff614
static constexpr float kHalfPi = 1.5707964f;         // 0x00f05084
static constexpr int kKnockbackMarkerId = 999;       // 0x3e7
static constexpr uint8_t kHPrimTypeMarker = 3;

// 0x0053b6b0 (PDB: 0x0053d4a0 / RBUTIL_DestroyAtomInternal)
void RBUTIL_DestroyAtomInternal(int index, AtomGroup* atomGroup)
{
    BaseInstance* atom = atomGroup->atoms[index];
    if (!atom) {
        return;
    }

    atomGroup->atoms[index] = nullptr;
    atom->fadeValue = 1.0f;
    atomGroup->atomState[index].state = AtomState::Dead;
    MULTIBODY_RemoveInstanceFromRigidBodySystem(atom);
    MINIINSTANCE_RemoveInstance(atom);
}

// 0x0053b970 (PDB: 0x0053d7b0 / RBUTIL_SetAtomStateDeadInternal)
void RBUTIL_SetAtomStateDeadInternal(BaseInstance* atom, AtomState* state, const AtomProp* prop)
{
    state->hitPoints = 0;
    state->state = AtomState::FadingOut;
    const int lifetimeOffset = static_cast<int>(static_cast<float>(prop->lifetime) * kNegMsPerFrame);
    state->timeToDie = gameTrackerX.currentMaterialTime - static_cast<unsigned int>(lifetimeOffset);
    gMarkUpDetector->RemoveInstanceMarkup(atom);
    MINIINSTANCE_PlayAnimOnce(atom, prop->deathAnim);
}

void BuildMarkerMatrix(cdc::Matrix* out, const cdc::Matrix* instMats, int segment, const HMarker* marker)
{
    if (!instMats || segment == -1) {
        out->Identity();
        out->SetTrans(cdc::Vector3::Make(marker->px, marker->py, marker->pz, 0.0f));
        return;
    }

    cdc::Euler rot;
    rot.x = marker->rx;
    rot.y = marker->ry;
    rot.z = marker->rz;
    rot.w = 0.0f;

    cdc::Matrix localMat;
    localMat.Build_XYZOrder(rot);
    localMat.col3 = cdc::Vector3::Make(marker->px, marker->py, marker->pz, 1.0f);
    cdc::Mul4x4(out, instMats[segment], localMat);
}

} // namespace

// 0x0053b4c0 (PDB: 0x0053d2b0 / ?RBUTIL_CreateRigidBodies@@YAXAAVAtomGroup@@ABVVector3@cdc@@_NPBUAtomProp@@I@Z)
void RBUTIL_CreateRigidBodies(
    AtomGroup& atomGroup,
    const cdc::Vector3& initialVelocity,
    bool terrainOnly,
    const AtomProp* atomProps,
    unsigned int initialState)
{
    for (int i = 0; i < atomGroup.numAtoms; ++i) {
        BaseInstance* atom = atomGroup.atoms[i];
        if (!atom) {
            continue;
        }

        const AtomProp& prop = atomProps[i];
        MULTIBODY_CreateBodyFromModel(atom, prop.modelIndex, prop.rigidBodyProp, nullptr);
        atom->body->SetLinearVelocity(initialVelocity);
        atom->body->SetClientData(atom);

        atomGroup.atomState[i].state = initialState;
        atomGroup.atomState[i].timeToDie = 0u;
        atomGroup.atomState[i].hitPoints = prop.maxHitPoints;

        if (terrainOnly) {
            for (Geometry* geom = atom->body->GetFirstGeometry(); geom; geom = atom->body->GetNextGeometry(geom)) {
                geom->SetFlags(9);
            }
        }
    }
}

// 0x0053b5b0 (PDB: 0x0053d3a0 / ?RBUTIL_Detach@@YAXHAAVAtomGroup@@PBUAtomProp@@@Z)
void RBUTIL_Detach(int atomIndex, AtomGroup& atomGroup, const AtomProp* atomProps)
{
    AtomState& st = atomGroup.atomState[atomIndex];
    st.state = AtomState::Detached;

    const int16_t lifetime = atomProps[atomIndex].lifetime;
    if (lifetime != 0) {
        const int lifetimeOffset = static_cast<int>(static_cast<float>(lifetime) * kNegMsPerFrame);
        st.timeToDie = gameTrackerX.currentMaterialTime - static_cast<unsigned int>(lifetimeOffset);
    } else {
        st.timeToDie = 0u;
    }

    atomGroup.atoms[atomIndex]->iflags &= ~0x2000;
}

// 0x0053b620 (PDB: 0x0053d410 / ?RBUTIL_DetachAll@@YAXAAVAtomGroup@@PBUAtomProp@@@Z)
// Note: Retail body at 0x0053b620 jumps to SecuROM stub (ds:0x1bf5d28).
void RBUTIL_DetachAll(AtomGroup& atomGroup, const AtomProp* atomProps)
{
    for (int i = 0; i < atomGroup.numAtoms; ++i) {
        if (atomGroup.atoms[i]) {
            RBUTIL_Detach(i, atomGroup, atomProps);
        }
    }
}

// 0x0053b660 (PDB: 0x0053d450 / ?RBUTIL_HandleWakeup@@YAXPAUMessage@@AAVAtomGroup@@@Z)
// Note: Retail body at 0x0053b660 jumps to SecuROM stub (ds:0x1bf5eb4).
void RBUTIL_HandleWakeup(Message* msg, AtomGroup& atomGroup)
{
    const bool wakeUp = (msg && msg->Data != 0);
    for (int i = 0; i < atomGroup.numAtoms; ++i) {
        BaseInstance* atom = atomGroup.atoms[i];
        if (!atom || !atom->body) {
            continue;
        }
        if (wakeUp) {
            atom->body->WakeUp();
        } else {
            atom->body->PutToSleep();
        }
    }
}

// 0x0053b700 (PDB: 0x0053d4f0 / ?RBUTIL_HandleDestroyAtom@@YAXPAUMessage@@AAVAtomGroup@@@Z)
void RBUTIL_HandleDestroyAtom(Message* msg, AtomGroup& atomGroup)
{
    const int idx = msg->Data;
    if (atomGroup.atoms[idx] && idx >= 0 && idx < atomGroup.numAtoms) {
        RBUTIL_DestroyAtomInternal(idx, &atomGroup);
    }
}

// PDB: 0x0053d550 / ?RBUTIL_HandleDebugSync@@YAXAAVAtomGroup@@PBUAtomProp@@@Z (stripped in retail)
void RBUTIL_HandleDebugSync(AtomGroup& atomGroup, const AtomProp* atomProps)
{
    (void)atomGroup;
    (void)atomProps;
}

// 0x0053b760 (PDB: 0x0053d5a0 / ?RBUTIL_EvalMonsterHit@@YA_NPBUBreakCondition@@PAUevMonsterHitData@@@Z)
// Note: Retail body at 0x0053b760 jumps to SecuROM stub (ds:0x1bf5b90).
bool RBUTIL_EvalMonsterHit(const BreakCondition* condition, evMonsterHitData* hitData)
{
    if (!condition || !hitData) {
        return false;
    }

    const unsigned int flags = condition->flags;
    if ((flags & ScriptDamage) && hitData->attackType == 8) {
        return true;
    }
    if ((flags & ExplosionFlag) && hitData->damageCategory == DamageCategory_Explosion) {
        return true;
    }
    if ((flags & MagGun) && hitData->attackType == 9) {
        return true;
    }

    if (hitData->sender == s_playerInstance) {
        if ((flags & LaraLightDamage) && hitData->power < 50.0f) {
            return true;
        }
        if ((flags & LaraMediumDamage) && hitData->power >= 50.0f && hitData->power < 100.0f) {
            return true;
        }
        if ((flags & LaraHeavyDamage) && hitData->power >= 100.0f) {
            return true;
        }
    } else {
        if ((flags & EnemyLightDamage) && hitData->power < 50.0f) {
            return true;
        }
        if ((flags & EnemyMediumDamage) && hitData->power >= 50.0f && hitData->power < 100.0f) {
            return true;
        }
        if ((flags & EnemyHeavyDamage) && hitData->power >= 100.0f) {
            return true;
        }
    }

    if (condition->uNumDamageTypes > 0u && condition->pDamageTypeList) {
        for (unsigned int i = 0; i < condition->uNumDamageTypes; ++i) {
            if (condition->pDamageTypeList[i] == hitData->attackID) {
                return true;
            }
        }
    }

    return false;
}

// 0x0053b820 (PDB: 0x0053d660 / ?RBUTIL_EvalForce@@YA_NPBUBreakCondition@@PAUevExternalForceData@@@Z)
bool RBUTIL_EvalForce(const BreakCondition* condition, evExternalForceData* forceData)
{
    const unsigned int type = forceData->forceType;
    if (type == 10u && (condition->flags & CollisionForce) != 0u) {
        if (forceData->vForce.Len3() >= condition->forceThreshold ||
            forceData->vImpulse.Len3() >= condition->impulseThreshold) {
            return true;
        }
    }

    if (type == 9u && (condition->flags & MagGun) != 0u) {
        return true;
    }

    const Instance* player = s_playerInstance;
    if (type == 5u && (condition->flags & LaraLanding) != 0u && forceData->pInstSource == player) {
        return true;
    }
    if (type == 4u && (condition->flags & LaraJump) != 0u && forceData->pInstSource == player) {
        return true;
    }
    if (type == 3u && (condition->flags & LaraLedgeHang) != 0u && forceData->pInstSource == player) {
        return true;
    }
    if (type == 2u && (condition->flags & LaraHorizontalPole) != 0u && forceData->pInstSource == player) {
        return true;
    }
    if (type == 1u && (condition->flags & LaraVerticalPole) != 0u && forceData->pInstSource == player) {
        return true;
    }
    if (type == 0u && (condition->flags & LaraStanding) != 0u && forceData->pInstSource == player) {
        return true;
    }
    if (type == 6u && (condition->flags & ExplosionFlag) != 0u) {
        return true;
    }

    return false;
}

// 0x0053b8f0 (PDB: 0x0053d730 / ?RBUTIL_HasAnimatedAtoms@@YA_NPAUInstance@@PBUAtomProp@@H@Z)
// Note: Retail body at 0x0053b8f0 jumps to SecuROM stub (ds:0x1bf5d7c).
bool RBUTIL_HasAnimatedAtoms(Instance* instance, const AtomProp* atomProps, int numAtoms)
{
    (void)instance;
    if (!atomProps || numAtoms <= 0) {
        return false;
    }

    for (int i = 0; i < numAtoms; ++i) {
        if (atomProps[i].deathAnim != 0) {
            return true;
        }
        for (int b = 0; b < atomProps[i].numAtomBreakStates; ++b) {
            if (atomProps[i].atomBreakStates[b].breakAnim != 0) {
                return true;
            }
        }
    }
    return false;
}

// 0x0053bab0 (PDB: 0x0053d800 / ?RBUTIL_SetAtomState@@YAXPAUInstance@@PBUevSetAtomStateData@@PAVAtomGroup@@PBUAtomProp@@@Z)
// Note: Retail body at 0x0053bab0 jumps to SecuROM stub (ds:0x1bf5adc).
void RBUTIL_SetAtomState(
    Instance* instance,
    const evSetAtomStateData* stateData,
    AtomGroup* atomGroup,
    const AtomProp* atomProps)
{
    if (!stateData || !atomGroup) {
        return;
    }

    const int atomId = stateData->whichAtom;
    if (atomId < 0 || atomId >= atomGroup->numAtoms || !atomGroup->atoms[atomId]) {
        return;
    }

    if (stateData->whichState == AtomState::Detached) {
        RBUTIL_Detach(atomId, *atomGroup, atomProps);
    } else if (stateData->whichState == AtomState::FadingOut || stateData->whichState == AtomState::Dead) {
        RBUTIL_SetAtomStateDead(instance, atomId, atomGroup, atomProps);
    } else {
        atomGroup->atomState[atomId].state = static_cast<unsigned int>(stateData->whichState);
    }
}

// 0x0053b9c0 (PDB: 0x0053d890 / ?RBUTIL_SetAtomStateDead@@YAXPAUInstance@@HPAVAtomGroup@@PBUAtomProp@@@Z)
// Note: Retail body at 0x0053b9c0 jumps to SecuROM stub (ds:0x1bf5f30).
void RBUTIL_SetAtomStateDead(Instance* instance, int atomId, AtomGroup* atomGroup, const AtomProp* atomProps)
{
    (void)instance;
    if (!atomGroup || !atomProps || atomId < 0 || atomId >= atomGroup->numAtoms) {
        return;
    }
    BaseInstance* atom = atomGroup->atoms[atomId];
    if (!atom) {
        return;
    }
    RBUTIL_SetAtomStateDeadInternal(atom, &atomGroup->atomState[atomId], &atomProps[atomId]);
}

// 0x0053ba50 (PDB: 0x0053d8f0 / ?RBUTIL_GetAtomData@@YAXPAUInstance@@PAUevGetAtomDataData@@PAVAtomGroup@@PBUAtomProp@@@Z)
// Note: Retail body at 0x0053ba50 jumps to SecuROM stub (ds:0x1bf5ad8).
void RBUTIL_GetAtomData(
    Instance* instance,
    evGetAtomDataData* outData,
    AtomGroup* atomGroup,
    const AtomProp* atomProps)
{
    (void)instance;
    (void)atomProps;
    if (!outData || !atomGroup) {
        return;
    }

    const int idx = outData->m_whichModel;
    if (idx >= 0 && idx < atomGroup->numAtoms) {
        outData->m_atom = atomGroup->atoms[idx];
        outData->m_atomState = &atomGroup->atomState[idx];
    } else {
        outData->m_atom = nullptr;
        outData->m_atomState = nullptr;
    }
}

// 0x0053bb30 (PDB: 0x0053d970 / ?RBUTIL_MarkerPos2World@@YAXPAUBaseInstance@@PAUHMarker@@PAVMatrix@cdc@@_N@Z)
// Note: Retail body at 0x0053bb30 jumps to SecuROM stub (ds:0x1bf5cc0).
void RBUTIL_MarkerPos2World(BaseInstance* inst, HMarker* marker, cdc::Matrix* mat, bool useOldMat)
{
    if (!mat) {
        return;
    }
    if (!inst || !marker) {
        mat->Identity();
        return;
    }

    const cdc::Matrix* instMats = useOldMat ? inst->oldMatrix : inst->matrix;
    BuildMarkerMatrix(mat, instMats, marker->segment, marker);
}

// 0x0053bbd0 (PDB: 0x0053da10 / ?IsFadedToDeath@@YA_NHPAVAtomGroup@@PBUAtomProp@@@Z)
bool IsFadedToDeath(int index, AtomGroup* atomGroup, const AtomProp* atomProps)
{
    const AtomProp& prop = atomProps[index];
    AtomState& state = atomGroup->atomState[index];
    BaseInstance* atom = atomGroup->atoms[index];

    if (state.state == AtomState::Detached) {
        if (state.timeToDie > 0u && state.timeToDie <= gameTrackerX.currentMaterialTime) {
            state.state = AtomState::FadingOut;
            atom->iflags |= 0x40000000;
            atom->fadeType = 0;
            atom->fadeValue = 0.0f;
            return false;
        }
    } else if (state.state == AtomState::FadingOut) {
        if (prop.fadeduration > 0) {
            const float elapsed = static_cast<float>(gameTrackerX.currentMaterialTime - state.timeToDie);
            const unsigned int durationMs =
                static_cast<unsigned int>(static_cast<int>(static_cast<float>(prop.fadeduration) * kMsPerFrame));
            atom->fadeValue = elapsed / static_cast<float>(durationMs);
        } else {
            atom->fadeValue = 1.0f;
        }

        if (atom->fadeValue >= 1.0f) {
            RBUTIL_DestroyAtomInternal(index, atomGroup);
            return true;
        }
    }

    return false;
}

// 0x0053bcd0 (PDB: 0x0053db10 / ?RBUTIL_CheckForFallenAtoms@@YAXPAUInstance@@AAVAtomGroup@@@Z)
void RBUTIL_CheckForFallenAtoms(Instance* instance, AtomGroup& atomGroup)
{
    int aliveCount = 0;

    for (int i = 0; i < atomGroup.numAtoms; ++i) {
        BaseInstance* atom = atomGroup.atoms[i];
        if (!atom) {
            continue;
        }

        if (atom->position.z < globalInfo->automaticInstanceRemovalFloor) {
            if (i >= 0 && i < atomGroup.numAtoms) {
                atomGroup.atoms[i] = nullptr;
                atom->fadeValue = 1.0f;
                atomGroup.atomState[i].state = AtomState::Dead;
                MULTIBODY_RemoveInstanceFromRigidBodySystem(atom);
                MINIINSTANCE_RemoveInstance(atom);
            }
        } else {
            ++aliveCount;
        }
    }

    if (aliveCount == 0) {
        INSTANCE_PlainDeath(instance);
    }
}

// 0x0053bd70 (PDB: 0x0053dbb0 / ?RBUTIL_HandleHitAtoms@@YAXPAUMessage@@AAVAtomGroup@@PBUAtomProp@@@Z)
void RBUTIL_HandleHitAtoms(Message* msg, AtomGroup& atomGroup, const AtomProp* atomProps)
{
    evMonsterHitData* hitData = reinterpret_cast<evMonsterHitData*>(static_cast<uintptr_t>(msg->Data));
    BaseInstance* targetAtom = hitData->atom;
    if (!targetAtom) {
        return;
    }

    int atomIdx = -1;
    for (int i = 0; i < atomGroup.numAtoms; ++i) {
        if (atomGroup.atoms[i] == targetAtom && atomGroup.atomState[i].state == AtomState::Detached) {
            atomIdx = i;
            break;
        }
    }
    if (atomIdx < 0) {
        return;
    }

    const AtomProp& prop = atomProps[atomIdx];
    if (prop.numBreakConditions == 0u || !RBUTIL_EvalMonsterHit(prop.breakCondition, hitData)) {
        return;
    }

    AtomState& state = atomGroup.atomState[atomIdx];
    const float oldHealthRatio =
        (static_cast<float>(prop.maxHitPoints) > 0.0f)
            ? static_cast<float>(static_cast<int>(state.hitPoints) / static_cast<int>(prop.maxHitPoints))
            : 0.0f;

    state.hitPoints = static_cast<int16_t>(state.hitPoints - static_cast<int16_t>(hitData->power));
    if (state.hitPoints <= 0) {
        RBUTIL_SetAtomStateDeadInternal(atomGroup.atoms[atomIdx], &state, &prop);
        return;
    }

    const float newHealthRatio =
        (static_cast<float>(prop.maxHitPoints) > 0.0f)
            ? static_cast<float>(static_cast<int>(state.hitPoints) / static_cast<int>(prop.maxHitPoints))
            : 0.0f;

    for (int i = 0; i < prop.numAtomBreakStates; ++i) {
        const AtomBreakState& breakState = prop.atomBreakStates[i];
        const float threshold = breakState.percentHealth * kPercentScale;
        if (oldHealthRatio > threshold && newHealthRatio <= threshold) {
            BaseInstance* atom = atomGroup.atoms[atomIdx];
            MINIINSTANCE_SetModel(atom, breakState.newModel);
            MINIINSTANCE_PlayAnimOnce(atom, breakState.breakAnim);
            break;
        }
    }
}

// 0x0053bf20 (PDB: 0x0053dd60 / ?RBUTIL_GetMovingMarker@@YAHPAPAUBaseInstance@@PAU2@HPAVMatrix@cdc@@_N@Z)
// Note: Retail body at 0x0053bf20 jumps to SecuROM stub (ds:0x1bf5eb0).
int RBUTIL_GetMovingMarker(
    BaseInstance** outInst,
    BaseInstance* instance,
    int markerID,
    cdc::Matrix* mat,
    bool useOldMat)
{
    if (outInst) {
        *outInst = nullptr;
    }

    for (BaseInstance* atom = gMiniInstanceList.first; atom; atom = atom->next) {
        if (atom->owner != instance || !atom->hModelList) {
            continue;
        }

        const HModel& hmodel = atom->hModelList[atom->currentBaseModel];
        for (int p = 0; p < hmodel.numHPrims; ++p) {
            const HPrim& prim = hmodel.hPrimList[p];
            if (prim.type == kHPrimTypeMarker && prim.data.hmarker && prim.data.hmarker->index == markerID) {
                HMarker markerCopy = *prim.data.hmarker;
                markerCopy.segment = prim.segment;
                RBUTIL_MarkerPos2World(atom, &markerCopy, mat, useOldMat);
                if (outInst) {
                    *outInst = atom;
                }
                return 1;
            }
        }

        for (int d = 0; d < hmodel.numDynamicHMarkers; ++d) {
            const HMarker& m = hmodel.dynamicHMarkerList[d];
            if (m.index == markerID) {
                RBUTIL_MarkerPos2World(atom, const_cast<HMarker*>(&m), mat, useOldMat);
                if (outInst) {
                    *outInst = atom;
                }
                return 1;
            }
        }
    }

    mat->Identity();
    return 0;
}

// PDB: 0x0053de50 / ?RBUTIL_DebugDrawMovingMarkers@@YAXPAUInstance@@AAVAtomGroup@@PBUAtomProp@@@Z (stripped in retail)
void RBUTIL_DebugDrawMovingMarkers(Instance* instance, AtomGroup& atomGroup, const AtomProp* atomProps)
{
    (void)instance;
    (void)atomGroup;
    (void)atomProps;
}

// 0x0053c010 (PDB: 0x0053df70 / ?RBUTIL_GetManualKnockback@@YAXPAUInstance@@PAUGetManualKnockbackData@@HH@Z)
void RBUTIL_GetManualKnockback(Instance* instance, GetManualKnockbackData* knockbackData, int radius, int throwEnergy)
{
    BaseInstance* targetInst = nullptr;
    cdc::Matrix markerMat;
    if (!RBUTIL_GetMovingMarker(&targetInst, instance, kKnockbackMarkerId, &markerMat, false)) {
        knockbackData->m_bHasData = false;
        return;
    }

    const cdc::Vector3 markerPos = cdc::Vector3::Make(markerMat.col3.x, markerMat.col3.y, markerMat.col3.z, 0.0f);
    const cdc::Vector3 delta = knockbackData->m_victim->position - markerPos;
    const float radiusSq = static_cast<float>(radius) * static_cast<float>(radius);
    if (cdc::Dot3(delta, delta) > radiusSq) {
        knockbackData->m_bHasData = false;
        return;
    }

    cdc::Vector3 dir = cdc::Vector3::Make(markerMat.col2.x, markerMat.col2.y, markerMat.col2.z, 0.0f);
    if (cdc::Dot3(dir, delta) < 0.0f) {
        dir = dir * -1.0f;
    }

    knockbackData->m_bHasData = true;
    knockbackData->m_throwEnergy = static_cast<float>(throwEnergy);
    knockbackData->m_throwDir = std::atan2(dir.y, dir.x) + kHalfPi;
    knockbackData->m_throwAngle = 0.0f;
}

// 0x0053c110 (PDB: 0x0053e070 / ?RBUTIL_Update@@YAXPAUInstance@@AAVAtomGroup@@PBUAtomProp@@_N@Z)
// Note: Retail body at 0x0053c110 jumps to SecuROM stub (ds:0x1bf5e38).
void RBUTIL_Update(Instance* instance, AtomGroup& atomGroup, const AtomProp* atomProps, bool broken)
{
    for (int i = 0; i < atomGroup.numAtoms; ++i) {
        BaseInstance* atom = atomGroup.atoms[i];
        if (!atom) {
            continue;
        }

        if (IsFadedToDeath(i, &atomGroup, atomProps)) {
            continue;
        }

        if (broken) {
            if (atom->body) {
                MULTIBODY_UpdateInstanceMatricesFromBody(atom);
            }
        } else {
            atom->position = instance->position;
            atom->rotation = instance->rotation;
            atom->scale = instance->scale;
            if (atom->object && atom->object->modelList) {
                MINIINSTANCE_SetMatrices(atom, atom->object->modelList[atom->currentRenderModel]);
            }
        }
    }
}
