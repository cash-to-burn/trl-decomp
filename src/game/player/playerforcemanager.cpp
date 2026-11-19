#include "game/player/playerforcemanager.h"
#include "game/Multibody/src/Body.h"
#include "game/Physics/MultibodyClient.h"
#include "game/main.h"

// 0x005b44e0 (PDB: 0x005b6df0, SecuROM-redirected in retail)
ForceManager::Force::Force(
    unsigned int forceTypeIn,
    BaseInstance* targetIn,
    Instance* sourceIn,
    const cdc::Vector3& posIn,
    const cdc::Vector3& forceIn,
    float durationIn)
    : active(false)
    , forceType(forceTypeIn)
    , targetHandle(targetIn)
    , sourceHandle(sourceIn)
    , posInLocal(false)
    , pos(posIn)
    , force(forceIn)
    , duration(durationIn)
    , timer(durationIn)
{
    if (targetIn && sourceIn && durationIn > 0.0f) {
        active = true;
        if (targetIn->body) {
            pos = targetIn->body->GlobalToLocalPoint(posIn);
            posInLocal = true;
        }
    }
}

// 0x005b45a0 (PDB: 0x005b6eb0)
void ForceManager::AddForce(const Force& forceIn)
{
    for (int i = 0; i < 8; ++i) {
        if (!forceArray[i].active) {
            forceArray[i] = forceIn;
            return;
        }
    }
}

// 0x005b45d0 (PDB: 0x005b6ee0)
ForceManager::ForceManager()
{
    for (int i = 0; i < 8; ++i) {
        forceArray[i].active = false;
    }
}

// 0x005b4610 (PDB: 0x005b6f20)
void ForceManager::ApplyForces()
{
    for (int i = 0; i < 8; ++i) {
        Force& entry = forceArray[i];
        if (!entry.active) {
            continue;
        }

        BaseInstance* target = entry.targetHandle.Get();
        Instance* source = entry.sourceHandle.Get();
        if (!target || !source) {
            entry.active = false;
            continue;
        }

        const float dt = g_gameTracker.timeMult;
        float ratio = 1.0f;
        if (entry.timer < dt) {
            ratio = entry.timer / dt;
            entry.active = false;
        }

        const float remaining = entry.timer - dt;
        entry.timer = (remaining > 0.0f) ? remaining : 0.0f;

        cdc::Vector3 position = entry.pos;
        if (entry.posInLocal) {
            if (!target->body) {
                entry.active = false;
                continue;
            }
            position = target->body->LocalToGlobalPoint(entry.pos);
        }

        cdc::Vector3 scaledForce = entry.force * ratio;
        MULTIBODY_ApplyExternalForces(
            entry.forceType,
            target,
            source,
            &scaledForce,
            nullptr,
            &position,
            nullptr);
    }
}
