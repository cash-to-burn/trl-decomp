#include "game/player/control.h"
#include "game/main.h"
#include "game/physicslegacy.h"

// Subsystem globals (Original: f:\tr7\game\player\control.c)
#ifndef TRL_USE_RETAIL_GLOBALS
Force ExternalForces[4] = {};          // 0x01118720 (PDB seg3:0x00209980)
#endif

namespace {

#ifdef TRL_USE_RETAIL_GLOBALS
static float& FallMaxZSpeed = *reinterpret_cast<float*>(0x01118710);
static float& FallMaxSideSpeed = *reinterpret_cast<float*>(0x01118714);
static cdc::Vector3& InitialVel = *reinterpret_cast<cdc::Vector3*>(0x011187a0);
#else
float FallMaxZSpeed = 0.0f;            // 0x01118710 (PDB seg3:0x00209970)
float FallMaxSideSpeed = 0.0f;         // 0x01118714 (PDB seg3:0x00209974)
cdc::Vector3 InitialVel = {};          // 0x011187a0 (PDB seg3:0x00209a00)
#endif

// 0x005b3260 (PDB: 0x005b5b60 / LPROC ApplyExternalLocalForces)
void ApplyExternalLocalForces(Player* player, Instance* instance, Force* Forces, int MaxForces, cdc::Vector3* Out)
{
    Out->x = 0.0f;
    Out->y = 0.0f;
    Out->z = 0.0f;

    for (int i = 0; i < MaxForces; ++i) {
        Force& f = Forces[i];
        if (f.Type == 0 || f.Friction == 0.0f || f.LinearForce.IsZero3()) {
            continue;
        }

        if (f.Type == 1) {
            Out->x += f.LinearForce.x;
            Out->y -= f.LinearForce.y;
            Out->z += f.LinearForce.z;
        } else if (f.Type == 2) {
            cdc::Matrix invMatrix;
            cdc::OrthonormalInverse3x3(&invMatrix, instance->matrix[player->RotationSegment]);
            cdc::Vector3 outForce = cdc::Mul3x3(invMatrix, f.LinearForce);
            Out->x += outForce.x;
            Out->y += outForce.y;
            Out->z += outForce.z;
        }

        if (f.Type == 3) {
            Out->x += f.LinearForce.x;
            Out->y -= f.LinearForce.y;
            Out->z += f.LinearForce.z;
            f.Friction -= 1.0f;
        } else {
            float scale;
            if (f.Friction <= 1.0f) {
                scale = f.Friction;
            } else if (f.Friction <= 4096.0f) {
                scale = 1.0f - f.Friction * (1.0f / 4096.0f);
            } else {
                scale = 1.0f;
            }

            f.LinearForce.x *= scale;
            f.LinearForce.y *= scale;
            f.LinearForce.z *= scale;

            if (f.LinearForce.IsZero3()) {
                f.LinearForce.x = 0.0f;
                f.LinearForce.y = 0.0f;
                f.LinearForce.z = 0.0f;
                f.LinearForce.w = 0.0f;
                f.Friction = 0.0f;
            }
        }
    }

    Out->y = -Out->y;
}

} // namespace

// 0x005b2db0 (PDB: 0x005b56b0)
void SetFallMaxZSpeed(Instance* instance, float maxZSpeed)
{
    (void)instance;
    FallMaxZSpeed = maxZSpeed;
}

// 0x005b2dc0 (PDB: 0x005b56c0)
void SetFallMaxSideSpeed(Instance* instance, float maxSideSpeed)
{
    (void)instance;
    FallMaxSideSpeed = maxSideSpeed;
}

// 0x005b2dd0 (PDB: 0x005b56d0)
void SetImpulsePhysics(Instance* instance, Player* player)
{
    if (player->Mode & 0x00040000) {
        return;
    }

    const float negDot =
        -(instance->offset.x * player->iVelocity.x) -
         (instance->offset.y * player->iVelocity.y) -
         (instance->offset.z * player->iVelocity.z);
    const float lenSq =
        player->iVelocity.x * player->iVelocity.x +
        player->iVelocity.y * player->iVelocity.y +
        player->iVelocity.z * player->iVelocity.z;

    if (lenSq != 0.0f) {
        const float invLenSq = 1.0f / lenSq;
        const float scale = invLenSq * negDot;
        instance->position.x += instance->offset.x + scale * player->iVelocity.x;
        instance->position.y += instance->offset.y + scale * player->iVelocity.y;
        instance->position.z += instance->offset.z + scale * player->iVelocity.z;
    }
}

// 0x005b2e80 (PDB: 0x005b5780)
void InitExternalForces(Force* Forces, int MaxForces)
{
    for (int i = MaxForces - 1; i != 0; --i) {
        Forces[i].Friction = 0.0f;
        Forces[i].Type = 0;
        Forces[i].LinearForce.x = 0.0f;
        Forces[i].LinearForce.y = 0.0f;
        Forces[i].LinearForce.z = 0.0f;
        Forces[i].LinearForce.w = 0.0f;
    }
}

// 0x005b2ec0 (PDB: 0x005b57c0)
void SetExternalForce(Force* In, float x, float y, float z, short Space, float Friction)
{
    In->LinearForce.x = x;
    In->LinearForce.y = y;
    In->LinearForce.z = z;
    In->Type = static_cast<int>(Space);
    In->Friction = Friction;
}

// 0x005b2ef0 (PDB: 0x005b57f0)
void SetPhysics(Instance* instance, float gravity, float x, float y, float z)
{
    SetExternalForce(&ExternalForces[0], 0.0f, 0.0f, gravity, 1, 1.0f);
    instance->vel.x = x;
    instance->vel.y = y;
    instance->vel.z = z;
}

// 0x005b2f50 (PDB: 0x005b5850)
void ResetExternalForces(Instance* instance)
{
    (void)instance;
    for (int i = 0; i < 4; ++i) {
        SetExternalForce(&ExternalForces[i], 0.0f, 0.0f, 0.0f, 1, 0.0f);
    }
}

// 0x005b3010 (PDB: 0x005b5910, SecuROM-redirected in retail)
void ResetPhysics(Instance* instance, float gravity)
{
    SetExternalForce(&ExternalForces[0], 0.0f, 0.0f, gravity, 1, 1.0f);
    InitExternalForces(ExternalForces, 4);
    instance->accl.x = 0.0f;
    instance->accl.y = 0.0f;
    instance->accl.z = gravity;
}

// 0x005b3080 (PDB: 0x005b5980)
void SetDropPhysics(Instance* instance, Player* player)
{
    (void)instance;
    (void)player;
    Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
    PlayerProp* prop = static_cast<PlayerProp*>(playerInst->data);
    SetExternalForce(
        &ExternalForces[0],
        0.0f,
        prop->oldData.PhysicsDropYAcceleration,
        prop->oldData.PhysicsDropZAcceleration,
        1,
        1.0f);
}

// 0x005b30d0 (PDB: 0x005b59d0)
void PhysicsApplyMomentum(Instance* instance, const cdc::Vector3& momentum, float time)
{
    const cdc::Vector3 scaled = momentum * time;
    cdc::Vector3 so_far_v = instance->position - instance->oldMatrix->col3;
    cdc::Vector3 diff_v = scaled - so_far_v;

    if (cdc::Dot3(so_far_v, scaled) < 0.0f) {
        diff_v = diff_v * 0.5f;
        so_far_v = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    if ((so_far_v.x >= 0.0f && diff_v.x > 0.0f) || (so_far_v.x <= 0.0f && diff_v.x < 0.0f)) {
        instance->position.x += diff_v.x;
    }
    if ((so_far_v.y >= 0.0f && diff_v.y > 0.0f) || (so_far_v.y <= 0.0f && diff_v.y < 0.0f)) {
        instance->position.y += diff_v.y;
    }
    if ((so_far_v.z >= 0.0f && diff_v.z > 0.0f) || (so_far_v.z <= 0.0f && diff_v.z < 0.0f)) {
        instance->position.z += diff_v.z;
    }
}

// 0x005b3400 (PDB: 0x005b5d00)
void ProcessPhysics(Player* player, CharacterState* In, int CurrentSection, int Mode)
{
    (void)CurrentSection;
    if (!In->instance->matrix) {
        return;
    }

    const float time = g_gameTracker.timeMult;

    switch (Mode) {
        case 0:
        case 7:
        case 9:
        case 10:
            ApplyExternalLocalForces(player, In->instance, ExternalForces, 4, &In->instance->accl);
            PhysicsMoveLocalZClamp(In->instance, player->RotationSegment, time, 0);
            break;

        case 4:
            ApplyExternalLocalForces(player, In->instance, ExternalForces, 4, &In->instance->accl);
            PhysicsMoveLocalZClamp(In->instance, player->RotationSegment, time, 0);
            PHYSICS_StopAcceleratingIfCloseToTargetVelocity(In->instance, 0.0f, 0.0f, 0.0f);
            if (In->instance->accl.x == 0.0f &&
                In->instance->accl.y == 0.0f &&
                In->instance->accl.z == 0.0f) {
                SetExternalForce(&ExternalForces[0], 0.0f, 0.0f, 0.0f, 1, 0.0f);
                INSTANCE_Post(static_cast<Instance*>(g_gameTracker.playerInstance), 0x00100021, 0);
            }
            break;

        case 5:
            ApplyExternalLocalForces(player, In->instance, ExternalForces, 4, &In->instance->accl);
            PhysicsMoveLocalZClamp(In->instance, player->RotationSegment, time, 0);
            break;

        case 6:
        case 11:
            ApplyExternalLocalForces(player, In->instance, ExternalForces, 4, &In->instance->accl);
            PhysicsMoveLocalZClamp(In->instance, player->RotationSegment, time, 1);
            break;

        case 8:
        case 12:
            ApplyExternalLocalForces(player, In->instance, ExternalForces, 4, &In->instance->accl);
            PhysicsMoveLocalFall(In->instance, &InitialVel, time, FallMaxSideSpeed, FallMaxZSpeed);
            break;

        default:
            break;
    }

    if ((ControlFlag & 0x00100000) && !gPlayer->worldMomentum.IsZero3()) {
        if (gPlayer->worldMomentumFriction > 0.0f && gPlayer->worldMomentum.Len3() > 0.0f) {
            if (gPlayer->worldMomentumFriction >= 1.0f) {
                gPlayer->worldMomentum.x = 0.0f;
                gPlayer->worldMomentum.y = 0.0f;
                gPlayer->worldMomentum.z = 0.0f;
                gPlayer->worldMomentum.w = 0.0f;
            } else {
                gPlayer->worldMomentum *= (1.0f - gPlayer->worldMomentumFriction);
            }
        }
        PhysicsApplyMomentum(In->instance, gPlayer->worldMomentum, time);
    }
}
