#include "game/EnvironmentalAwareness.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Objects/objects.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Stream/stream.h"
#include "game/anim/footlockcontroller.h"
#include "game/collide.h"
#include "game/main.h"
#include "game/player/playerik.h"
#include "game/signal.h"
#include "game/state.h"
#include <cmath>
#include <cstring>

// External game globals (retail VAs)
extern GameTracker gameTrackerX;          // 0x010e52ac
extern PlayerProp* playerData;            // 0x01116f90
extern Player* gPlayer;                   // 0x0111707c
extern PlayerSM* gPlayerSM;               // 0x01117494
extern uint32_t g_cameraAxisFlags;        // 0x01075ac8
extern int g_debugEdgeDeflectionLevel;    // 0x00f14510

// External helper declarations (retail VAs)
extern unsigned int INSTANCE_Query(Instance* instance, unsigned int query);                                         // 0x00455130
extern void INSTANCE_Post(Instance* instance, int message, int data);                                               // 0x00455180
extern Instance* INSTANCE_Find(int introUniqueID);                                                                  // 0x004553f0
extern void FX_CheckWaterSplash(Instance* instance);                                                                // 0x00444600
extern void G2EulerAngles_FromMatrix(cdc::Euler* euler, cdc::Matrix* matrix, int order);                            // 0x004e0120
extern Body* GEOM_GetBody(Geometry* geom);                                                                          // 0x004e1a70
extern bool PLAYER_IsInCombat(void);                                                                                // 0x005a4640
extern void PLAYER_GetAttachedToVelocity(cdc::Vector3* outVel, const BaseInstance* inst);                           // 0x005a9fe0
extern bool STREAM_CheckTerrainGroupFlag(Level* level, TerrainGroup* terrainGroup);                                 // 0x005d4c30
extern void INTERPOBLEND_SetEdgeFlags(InterpoBlend* blend, int flags);                                              // 0x00562400

// Math helpers matching retail CDC calls
namespace cdc {
extern void Mul3x3(Matrix* out, const Matrix& a, const Matrix& b);                                                  // 0x005dd6d0
extern Vector3* Mul3x3Vec(Vector3* out, const Matrix& m, const Vector3& v);                                         // 0x005dd7d0
extern void InvertMatrix(Matrix* out, const Matrix& in);                                                            // 0x005ddba0
extern void Mul3x3TransposeVec(Vector3* out, const Matrix& m, const Vector3& v);                                    // 0x004088b0
extern void MatrixFromEuler(Matrix* out, const Euler& euler);                                                       // 0x005decb0
} // namespace cdc

// File-local static state for PhysicsCheckEdgesAndWalls (0x01076178..0x010761c0)
static cdc::Matrix* s_edMatrixPtr = nullptr;       // 0x01076178
static cdc::Matrix s_edScratchMatrix;              // 0x01076180
static uint32_t s_edInitGuard = 0;                 // 0x010761c0

namespace {

inline SensoryData* GetPlayerSensoryData()
{
    return reinterpret_cast<SensoryData*>(reinterpret_cast<uint8_t*>(gPlayer) + 0x0f0);
}

inline unsigned int GetDefaultPhysicsCollisionMask()
{
    if (gameTrackerX.monster_collide_override != 0) { // 0x010e5408
        return 0x042c11ebu;
    }
    if (gameTrackerX.raziel_collide_override != 0) { // 0x010e539d
        return 0x002c19e7u;
    }
    return 0x442c11e3u;
}

inline cdc::Vector3 MakeVec3(float x, float y, float z, float w = 0.0f)
{
    cdc::Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}

inline cdc::Vector3 FromVec(const cdc::Vector& v)
{
    return MakeVec3(v.x, v.y, v.z, v.w);
}

inline cdc::Euler MakeEuler(float x, float y, float z, float w = 0.0f)
{
    cdc::Euler e;
    e.x = x;
    e.y = y;
    e.z = z;
    e.w = w;
    return e;
}

inline float Vec3Dot(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline float Vec3Length(const cdc::Vector3& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

inline float Vec2LengthXY(const cdc::Vector3& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y);
}

inline cdc::Vector3 Vec3Cross(const cdc::Vector3& a, const cdc::Vector3& b)
{
    cdc::Vector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    r.w = 0.0f;
    return r;
}

inline bool Vec3IsZero(const cdc::Vector3& v)
{
    return (v.x * v.x + v.y * v.y + v.z * v.z) <= 1e-12f;
}

inline void Vec3Normalize(cdc::Vector3& v)
{
    float len = Vec3Length(v);
    if (len > 0.0f) {
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
}

inline uint32_t ComputeLineProbeEDRFlags(const LineProbeResult& probe, Instance* instance)
{
    uint32_t edrFlags = 0;

    if (probe.type == LineProbeResult::TerrainType) {
        if (probe.lineTerrainResult.face != nullptr) {
            const uint8_t faceFlags = reinterpret_cast<const uint8_t*>(probe.lineTerrainResult.face)[0x08];
            if ((faceFlags & 0x04) != 0) {
                edrFlags = 0x2000u;
            }
            if ((faceFlags & 0x20) != 0) {
                edrFlags |= 0x1000u;
            }
        }
    } else if (probe.type == LineProbeResult::GeometryType) {
        if (probe.geom != nullptr) {
            const GeometryClientData* gcd = static_cast<const GeometryClientData*>(probe.geom->GetClientData());
            if (gcd != nullptr && gcd->prim != nullptr && gcd->prim->data.hbox != nullptr) {
                const uint8_t boxFlagsHi = reinterpret_cast<const uint8_t*>(gcd->prim->data.hbox)[0x31];
                if ((boxFlagsHi & 0x02) != 0) {
                    edrFlags = 0x2000u;
                }
            }
            if (gcd != nullptr && gcd->prim != nullptr && gcd->prim->data.hbox != nullptr) {
                const uint8_t boxFlagsHi = reinterpret_cast<const uint8_t*>(gcd->prim->data.hbox)[0x31];
                if ((boxFlagsHi & 0x04) != 0) {
                    edrFlags |= 0x1000u;
                }
            }
            if (probe.geom->GetCategory() == 3) {
                edrFlags |= 0x8000u;
            }
        }
    }

    Level* level = STREAM_GetLevelWithID(instance->currentStreamUnitID);
    if (probe.type == LineProbeResult::TerrainType &&
        probe.lineTerrainResult.terrainGroup != nullptr &&
        level != nullptr &&
        (reinterpret_cast<const uint32_t*>(level)[0x8c / 4] & 0x100000u) != 0 &&
        STREAM_CheckTerrainGroupFlag(level, probe.lineTerrainResult.terrainGroup)) {
        edrFlags |= 0x4000u;
    }

    return edrFlags;
}

} // namespace

// PDB: 0x00412a80 (?PhysicsCheckBlockers@@YAHPAUInstance@@PAUGameTracker@@HFH@Z)
int PhysicsCheckBlockers(Instance* instance, GameTracker* gameTracker, int Data, short Mode, int flags)
{
    (void)instance;
    (void)gameTracker;
    (void)Data;
    (void)Mode;
    (void)flags;
    return 0;
}

// 0x00427680 (PDB: 0x004283f0 / ?PhysicsDecoupleLinkedMove@@YAXPAUInstance@@@Z)
void PhysicsDecoupleLinkedMove(Instance* instance)
{
    if (instance == static_cast<Instance*>(gameTrackerX.playerInstance)) {
        gPlayer->lastStandingUpon = gPlayer->standingUpon;
        gPlayer->standingUpon = nullptr;
        if (gPlayer->attachedMarkup == nullptr) {
            gPlayer->attachedMovement.x = 0.0f;
            gPlayer->attachedMovement.y = 0.0f;
            gPlayer->attachedMovement.z = 0.0f;
            gPlayer->attachedMovement.w = 0.0f;
        }
    } else if ((INSTANCE_Query(instance, 1u) & 0x200u) != 0) {
        if (instance->extraData != nullptr) {
            cdc::Vector3* attachedVel = reinterpret_cast<cdc::Vector3*>(
                reinterpret_cast<uint8_t*>(instance->extraData) + 0xad0);
            attachedVel->x = 0.0f;
            attachedVel->y = 0.0f;
            attachedVel->z = 0.0f;
            attachedVel->w = 0.0f;
        }
    }

    if (instance->attachedID != 0) {
        Instance* attached = INSTANCE_Find(instance->attachedID);
        if (attached != nullptr) {
            attached->iflags2 &= ~0x80;
        }
    }
    instance->attachedID = 0;
}

// 0x00427720 (PDB: 0x00428490 / ?PhysicsApplyWeightToBody@@YAXIPAUInstance@@PAUBaseInstance@@MABVVector3@cdc@@@Z)
void PhysicsApplyWeightToBody(unsigned int flags, Instance* instance, BaseInstance* target, float weight, const cdc::Vector3& pos)
{
    if (weight <= 0.0f) {
        return;
    }

    cdc::Vector3 force;
    force.x = 0.0f;
    force.y = 0.0f;
    force.z = -weight;
    force.w = 0.0f;

    cdc::Vector3 worldPos = pos;
    MULTIBODY_ApplyExternalForces(flags, target, instance, &worldPos, nullptr, &force, nullptr);
}

// 0x004277d0 (PDB: 0x00428540 / ?PhysicsDefaultCheckSwimResponse@@YAHPAUInstance@@PAUevPhysicsSwimData@@@Z)
static int PhysicsDefaultCheckSwimResponse(Instance* instance, evPhysicsSwimData* data)
{
    STREAM_GetLevelWithID(instance->currentStreamUnitID);

    const float waterLevel = data->WaterLevel;
    int rc = 0;

    if (data->Depth > 0.0f && (gPlayer->currentWaterVolume == nullptr || data->WaterDepth > 0.0f)) {
        rc = 0x400;
    } else if (static_cast<float>(-data->WadeDepth) < data->WaterDepth) {
        rc = 0x200;
    } else if (static_cast<float>(-data->SwimDepth) < data->WaterDepth) {
        rc = 0x100;
    } else {
        const float negTreadDepth = static_cast<float>(-data->TreadDepth);
        if (data->WaterDepth > negTreadDepth) {
            rc = 0x80;
        } else {
            const float negDiveDepth = static_cast<float>(-data->DiveDepth);
            if (data->WaterDepth <= negDiveDepth && data->Depth <= negTreadDepth) {
                if (data->Depth > negDiveDepth) {
                    rc = 0x20;
                } else {
                    rc = 0x10;
                }
            } else {
                rc = 0x40;
            }
        }
    }

    if (waterLevel > instance->position.z &&
        waterLevel <= instance->oldPos.z &&
        data->iVelocity.z <= 0.0f) {
        SIGNAL_InWater(instance);
        rc |= 0x800;
    }

    if (instance->matrix != nullptr && instance->oldMatrix != nullptr) {
        if (waterLevel <= instance->matrix[1].col3.z &&
            waterLevel > instance->oldMatrix[1].col3.z) {
            SIGNAL_OutOfWater(instance);
            rc |= 0x1000;
        }
    }

    if (waterLevel <= instance->position.z &&
        waterLevel > instance->oldPos.z &&
        data->iVelocity.z > 0.0f) {
        rc |= 0x2000;
    }

    if (instance->matrix != nullptr && instance->oldMatrix != nullptr) {
        const float swimSurface = waterLevel - static_cast<float>(data->SwimDepth);
        if (swimSurface > instance->matrix[1].col3.z &&
            swimSurface <= instance->oldMatrix[1].col3.z &&
            data->iVelocity.z <= 0.0f) {
            rc |= 0x4000;
        }
    }

    return rc;
}

// 0x00427a00 (PDB: 0x00428770 / ?PHYSICS_CheckSlopeSlide@@YAHPAUPCollideInfo@@@Z)
int PHYSICS_CheckSlopeSlide(PCollideInfo* pcollide)
{
    if (pcollide->type == 3) {
        if (pcollide->prim != nullptr) {
            if ((reinterpret_cast<const uint8_t*>(pcollide->prim)[0x08] & 0x04) != 0) {
                return 1;
            }
        }
    } else if (pcollide->type == 5) {
        if (pcollide->prim != nullptr) {
            const HPrim* hprim = static_cast<const HPrim*>(pcollide->prim);
            if ((reinterpret_cast<const uint8_t*>(hprim->data.hbox)[0x31] & 0x02) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x00427a40 (PDB: 0x004287b0 / ?PhysicsDoLinkedMove@@YAXPAUInstance@@@Z)
void PhysicsDoLinkedMove(Instance* instance)
{
    BaseInstance* platform = nullptr;
    if (instance == static_cast<Instance*>(gameTrackerX.playerInstance)) {
        platform = gPlayer->standingUpon;
    } else {
        if (instance->attachedID == 0) {
            return;
        }
        platform = INSTANCE_Find(instance->attachedID);
    }

    if (platform == nullptr) {
        return;
    }

    if (instance == static_cast<Instance*>(gameTrackerX.playerInstance)) {
        instance->position.x += gPlayer->attachedMovement.x;
        instance->position.y += gPlayer->attachedMovement.y;
        instance->position.z += gPlayer->attachedMovement.z;
        instance->position.w += gPlayer->attachedMovement.w;

        if (gPlayer->footLockControllerLeft != nullptr) {
            gPlayer->footLockControllerLeft->RelocateLockPoint(gPlayer->attachedMovement);
        }
        if (gPlayer->footLockControllerRight != nullptr) {
            gPlayer->footLockControllerRight->RelocateLockPoint(gPlayer->attachedMovement);
        }
    } else if ((INSTANCE_Query(instance, 1u) & 0x200u) != 0 && instance->extraData != nullptr) {
        const cdc::Vector3* attachedVel = reinterpret_cast<const cdc::Vector3*>(
            reinterpret_cast<const uint8_t*>(instance->extraData) + 0xad0);
        instance->position.x += attachedVel->x;
        instance->position.y += attachedVel->y;
        instance->position.z += attachedVel->z;
        instance->position.w += attachedVel->w;
    }

    cdc::Matrix combinedMat;
    cdc::Mul3x3(&combinedMat, platform->matrix[instance->attachedSegment], instance->relativeMatrix);

    cdc::Euler newEuler;
    G2EulerAngles_FromMatrix(&newEuler, &combinedMat, 21);

    if (instance == static_cast<Instance*>(gameTrackerX.playerInstance)) {
        instance->rotation.z += (newEuler.z - instance->oldRotation.z);
    }
}

// 0x00427b60 (PDB: 0x004288d0 / ?PhysicsCheckSwim@@YAHPAUInstance@@HF@Z)
int PhysicsCheckSwim(Instance* instance, int Data, short Mode)
{
    STREAM_GetLevelWithID(instance->currentStreamUnitID);

    if (gPlayer->currentWaterVolume != nullptr && OBJ_CheckFamily(gPlayer->currentWaterVolume, 0x21u) != 0) {
        gPlayer->currentWaterZ = *reinterpret_cast<const float*>(
            reinterpret_cast<const uint8_t*>(gPlayer->currentWaterVolume->extraData) + 0x5c);
    } else {
        gPlayer->currentWaterVolume = nullptr;
        gPlayer->currentWaterZ = -16384000.0f;
    }

    evPhysicsSwimData* swimData = reinterpret_cast<evPhysicsSwimData*>(Data);
    const float waterZ = gPlayer->currentWaterZ;
    float depth = instance->matrix[1].col3.z - waterZ + gPlayer->swimBobZOffset;
    float waterDepth = 0.0f;

    if (waterZ == -16384000.0f) {
        depth = 16384000.0f;
        waterDepth = -16384000.0f;
    } else if (waterZ == 16384000.0f) {
        depth = -16384000.0f;
        waterDepth = -16384000.0f;
    } else if (swimData->CheckDepth != 0) {
        PCollideInfo pcollide;
        std::memset(&pcollide, 0, sizeof(pcollide));
        pcollide.endPoint = FromVec(instance->matrix[1].col3);
        pcollide.startPoint = pcollide.endPoint;
        pcollide.endPoint.z -= static_cast<float>(swimData->DiveDepth * 2);
        pcollide.startPoint.z += static_cast<float>(swimData->TreadDepth);

        gameTrackerX.gameFlags |= 0x8000;
        instance->waterFace = nullptr;

        const unsigned int mask = GetDefaultPhysicsCollisionMask();
        MULTIBODY_LegacyLineProbe(mask, &pcollide, instance);

        gameTrackerX.gameFlags &= ~0x8000;

        if (pcollide.type != 0) {
            waterDepth = pcollide.endPoint.z + depth - instance->matrix[1].col3.z;
        } else {
            waterDepth = depth - static_cast<float>(swimData->DiveDepth * 2);
        }
    } else {
        swimData->Depth = depth;
        waterDepth = instance->matrix[0].col3.z - waterZ;
        swimData->WaterDepth = waterDepth;
    }

    if ((Mode & 3) != 0) {
        swimData->WaterDepth = waterDepth;
        swimData->Depth = depth;
    }

    swimData->WaterLevel = waterZ;

    const int rc = PhysicsDefaultCheckSwimResponse(instance, swimData);
    swimData->rc = static_cast<short>(rc);

    if ((Mode & 2) != 0) {
        INSTANCE_Post(instance, 0x4020000, reinterpret_cast<int>(swimData));
    }

    FX_CheckWaterSplash(instance);
    return rc;
}

// 0x00427da0 (PDB: 0x00428b50 / ?PhysicsFindEDR@@YAPAUEdgeDeflectionRule@@PAUInstance@@MMI@Z)
static EdgeDeflectionRule* PhysicsFindEDR(Instance* instance, float probeZ, float normalZ, uint32_t probeFlags)
{
    const float deltaZ = probeZ - instance->position.z;

    float clampedNormalZ = normalZ;
    if (clampedNormalZ < -1.0f) {
        clampedNormalZ = -1.0f;
    } else if (clampedNormalZ > 1.0f) {
        clampedNormalZ = 1.0f;
    }

    const float angleDeg = std::acos(clampedNormalZ) * 57.295776f;
    const uint16_t requiredMask = static_cast<uint16_t>(probeFlags & 0xb000u);
    const uint16_t exactMask = static_cast<uint16_t>(probeFlags & 0x4000u);

    EdgeDeflectionRule* bestRule = nullptr;
    const int numRules = playerData->oldData.EdgeDeflection.NumRules;

    if (numRules > 0) {
        EdgeDeflectionRule** ruleList = *playerData->oldData.EdgeDeflection.EDRuleList;
        for (int i = 0; i < numRules; ++i) {
            EdgeDeflectionRule* rule = ruleList[i];
            const uint16_t ruleExact = static_cast<uint16_t>(rule->flags & 0x4000u);
            const uint16_t ruleReq = static_cast<uint16_t>(rule->flags & 0xb000u);

            if (exactMask != ruleExact) {
                continue;
            }
            if ((ruleReq & requiredMask) != ruleReq) {
                continue;
            }

            bool matched = false;
            if (rule->WallHeightMinimum > 0.0f && deltaZ > rule->WallHeightMinimum) {
                matched = true;
            } else if (rule->WallHeightMinimum == 0.0f &&
                       -rule->DropHeightMinimum > deltaZ &&
                       angleDeg >= rule->DropAngleMinimum) {
                matched = true;
            }

            if (!matched) {
                continue;
            }

            if (bestRule == nullptr) {
                bestRule = rule;
            } else if (rule->RulePriority > bestRule->RulePriority) {
                bestRule = rule;
            } else if (rule->RulePriority == bestRule->RulePriority) {
                if (rule->WallHeightMinimum > bestRule->WallHeightMinimum) {
                    bestRule = rule;
                } else if (rule->DropHeightMinimum > bestRule->DropHeightMinimum) {
                    bestRule = rule;
                } else if (rule->DropHeightMinimum == bestRule->DropHeightMinimum &&
                           rule->DropAngleMinimum > bestRule->DropAngleMinimum) {
                    bestRule = rule;
                }
            }
        }
    }

    if ((g_cameraAxisFlags & 0x800000u) != 0 && g_debugEdgeDeflectionLevel >= 3 && bestRule != nullptr) {
        cdc::Vector3 delta;
        delta.x = instance->position.x - instance->oldMatrix[0].col3.x;
        delta.y = instance->position.y - instance->oldMatrix[0].col3.y;
        delta.z = instance->position.z - instance->oldMatrix[0].col3.z;
        delta.w = instance->position.w - instance->oldMatrix[0].col3.w;
        if (!Vec3IsZero(delta)) {
            Vec3Normalize(delta);
        }
    }

    return bestRule;
}

// 0x00427f70 (PDB: 0x00428d20 / ?PhysicsCheckEdgesAndWalls@@YAHPAUInstance@@HFH@Z)
int PhysicsCheckEdgesAndWalls(Instance* instance, int Data, short Mode, int flags)
{
    (void)flags;

    const float baseRotZ = instance->rotation.z;
    const auto& edCfg = playerData->oldData.EdgeDeflection;

    const float steepSin = std::sin(edCfg.SteepEdgingAngle * 0.017453292f);
    const float shallowSin = std::sin(edCfg.ShallowEdgingAngle * 0.017453292f);

    const cdc::Vector3 upVec = MakeVec3(0.0f, 0.0f, 1.0f, 0.0f);
    cdc::Vector3 forwardDir = FromVec(instance->matrix[0].col1);

    int retVal = 0;
    float marginClamp = 5.0f;
    float edgeChordDot = 0.0f;
    float bestBackDot = 0.0f;
    EdgeDeflectionRule* bestEDRule = nullptr;
    float bestEDRuleDot = 0.0f;
    int bestEDRuleNoReaction = 0;
    EdgeDeflectionRule* bestEdgeEDRule = nullptr;

    if ((s_edInitGuard & 1u) == 0) {
        s_edInitGuard |= 1u;
    }

    bool hitDropOffFlag = false;
    bool noEdgeOrWallHit = true;
    bool applyPush = true;
    bool ignoreForInterpo = false;
    bool hasSteepEdge = false;
    bool hasShallowEdge = false;
    bool hasSteepApproach = false;
    bool hasShallowApproach = false;
    bool hasBackApproach = false;
    uint32_t wallBlockedRayMask = 0;

    const cdc::Euler* queryEuler = reinterpret_cast<const cdc::Euler*>(INSTANCE_Query(instance, 8u));
    if (instance->matrix == nullptr) {
        return 0;
    }

    const bool isInCombat = PLAYER_IsInCombat();

    cdc::Vector3 attachedVel = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    PLAYER_GetAttachedToVelocity(&attachedVel, nullptr);

    bool standingOnFastPlatform = false;
    if (gPlayer->standingUpon != nullptr) {
        if (Vec3Length(attachedVel) > 100.0f) {
            standingOnFastPlatform = true;
        }
    }

    SensoryData* sensory = GetPlayerSensoryData();
    if (sensory->EdgeDeflectionIgnore ||
        sensory->EdgeDeflectionStepOff ||
        sensory->EdgeDeflectionSteepApproach ||
        sensory->EdgeDeflectionUnbalancedFall) {
        applyPush = false;
        if (sensory->EdgeDeflectionIgnore ||
            sensory->EdgeDeflectionStepOff ||
            sensory->EdgeDeflectionUnbalancedFall) {
            ignoreForInterpo = true;
        }
    }

    if (queryEuler != nullptr) {
        s_edMatrixPtr = &s_edScratchMatrix;
        cdc::MatrixFromEuler(s_edMatrixPtr, *queryEuler);
        cdc::Mul3x3(s_edMatrixPtr, instance->matrix[0], *s_edMatrixPtr);
    } else {
        s_edMatrixPtr = instance->matrix;
    }

    evPhysicsDropOffData* dropData = reinterpret_cast<evPhysicsDropOffData*>(Data);
    float pushCount = 0.0f;
    float maxPushMag = 0.0f;
    const float upperZ = instance->position.z + dropData->UpperOffset;
    const float lowerZ = instance->position.z - dropData->DropOffset;
    const float wallTopZ = instance->matrix[1].col3.z + edCfg.WallCheckHeightFromRNode;
    const float wallBotZ = instance->position.z + edCfg.WallCheckHeightFromTNode;

    cdc::Vector3 zeroVec = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    cdc::Vector3 accumPush = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);

    cdc::Vector3 instPos = instance->position;
    const bool nearMarkups = sensory->EdgeDeflectionNearMarkups;
    const unsigned int probeMask = GetDefaultPhysicsCollisionMask() | 0x100000u;

    const float stickZDir = gPlayerSM->fInp.GetZDir();
    if (gPlayerSM->fInp.m_stick.mag > 0.0f) {
        forwardDir.x = -std::sin(stickZDir);
        forwardDir.y = std::cos(stickZDir);
    }

    bool hasFirstRayHit = false;
    bool hasPrevRayHit = false;
    bool usedStickAngle = false;
    cdc::Vector3 firstRayHitPoint = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    cdc::Vector3 prevRayHitPoint = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    cdc::Vector3 chordNormal = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    LineProbeResult probeRes;

    // -------------------------------------------------------------------------
    // Phase 1: Wall Ray Casts (if sensory->EdgeDeflectionCheckWalls)
    // -------------------------------------------------------------------------
    if (sensory->EdgeDeflectionCheckWalls) {
        bool useStickRay = false;
        int rayIdx = 0;
        if ((edCfg.flags & 0x8000u) != 0) {
            useStickRay = true;
            rayIdx = -1;
        }

        cdc::Vector3 rayStart = instPos;
        const int16_t numWallRays = edCfg.WallRayCasts;
        float rayAngleStep = 3.1415927f;
        float rayAngleStart = baseRotZ;

        if (numWallRays > 1) {
            if (numWallRays == 2) {
                rayAngleStart = baseRotZ - 0.7853982f;
                rayAngleStep = 1.5707964f;
            } else if (numWallRays == 3) {
                rayAngleStart = baseRotZ - 1.5707964f;
                rayAngleStep = 1.5707964f;
            } else {
                rayAngleStep = 6.2831855f / static_cast<float>(numWallRays);
                rayAngleStart = baseRotZ - rayAngleStep;
            }
        }

        const int16_t numHeightChecks = edCfg.WallHeightChecks;
        float heightStart = wallTopZ;
        float heightStep = 0.0f;
        if (numHeightChecks > 1) {
            heightStart = wallBotZ;
            heightStep = (wallTopZ - wallBotZ) / static_cast<float>(numHeightChecks - 1);
        }

        for (; rayIdx < numWallRays; ++rayIdx) {
            float rayAngle = rayAngleStart + static_cast<float>(rayIdx) * rayAngleStep;
            if (useStickRay && !usedStickAngle) {
                const float normDiff = (stickZDir - rayAngle) * 0.15915494f;
                const float wrappedDiff = (normDiff - static_cast<float>(std::floor(normDiff))) * 6.2831855f;
                if (wrappedDiff == 0.0f) {
                    ++rayIdx;
                    rayAngle += rayAngleStep;
                } else if (wrappedDiff <= rayAngleStep) {
                    rayAngle = stickZDir;
                    usedStickAngle = true;
                }
            }

            cdc::Vector3 rayOffset;
            rayOffset.x = std::sin(rayAngle) * edCfg.WallCheckDistance;
            rayOffset.y = -std::cos(rayAngle) * edCfg.WallCheckDistance;
            rayOffset.z = 0.0f;
            rayOffset.w = 0.0f;

            for (int hIdx = 0; hIdx < numHeightChecks; ++hIdx) {
                rayStart.z = heightStart + static_cast<float>(hIdx) * heightStep;

                cdc::Vector3 rayEnd;
                rayEnd.x = rayStart.x + rayOffset.x;
                rayEnd.y = rayStart.y + rayOffset.y;
                rayEnd.z = rayStart.z + rayOffset.z;
                rayEnd.w = rayStart.w + rayOffset.w;

                MULTIBODY_LineProbe(probeMask, &rayStart, &rayEnd, &probeRes, instance);

                if (probeRes.type <= 0) {
                    if (hIdx == 0) {
                        hasPrevRayHit = false;
                    }
                    continue;
                }

                cdc::Vector3 hitDelta;
                hitDelta.x = probeRes.point.x - rayStart.x;
                hitDelta.y = probeRes.point.y - rayStart.y;
                hitDelta.z = probeRes.point.z - rayStart.z;
                hitDelta.w = probeRes.point.w - rayStart.w;

                float wallPush = edCfg.WallMarginDistance - Vec3Length(hitDelta);
                marginClamp = edCfg.WallMarginDistance * 0.1f;
                if (wallPush < 0.0f) {
                    wallPush = 0.0f;
                }

                float wallDot = Vec3Dot(probeRes.normal, forwardDir);
                float curDot = wallDot;

                if (rayIdx == 0 && hIdx == 0) {
                    firstRayHitPoint = probeRes.point;
                    hasFirstRayHit = true;
                }

                Vec3Normalize(probeRes.normal);
                const float hitNormalZ = probeRes.normal.z;

                cdc::Vector3 negDelta;
                negDelta.x = -hitDelta.x;
                negDelta.y = -hitDelta.y;
                negDelta.z = -hitDelta.z;
                negDelta.w = -hitDelta.w;
                if (!Vec3IsZero(negDelta)) {
                    Vec3Normalize(negDelta);
                }

                chordNormal = zeroVec;
                float chordPush = 0.0f;

                if (hIdx == 0) {
                    if (rayIdx < 0) {
                        wallBlockedRayMask |= 0x80000000u;
                    } else {
                        wallBlockedRayMask |= (1u << rayIdx);
                    }

                    if (hasPrevRayHit) {
                        cdc::Vector3 seg;
                        seg.x = probeRes.point.x - prevRayHitPoint.x;
                        seg.y = probeRes.point.y - prevRayHitPoint.y;
                        seg.z = probeRes.point.z - prevRayHitPoint.z;
                        seg.w = probeRes.point.w - prevRayHitPoint.w;

                        if (Vec3Dot(seg, seg) > 1.0f) {
                            chordNormal = Vec3Cross(upVec, seg);
                            if (!Vec3IsZero(chordNormal)) {
                                Vec3Normalize(chordNormal);
                            }

                            cdc::Vector3 fromPrev;
                            fromPrev.x = instPos.x - prevRayHitPoint.x;
                            fromPrev.y = instPos.y - prevRayHitPoint.y;
                            fromPrev.z = instPos.z - prevRayHitPoint.z;
                            fromPrev.w = instPos.w - prevRayHitPoint.w;

                            chordPush = edCfg.WallMarginDistance - Vec3Dot(fromPrev, chordNormal);
                            if (chordPush < 0.0f) {
                                chordPush = 0.0f;
                            }

                            edgeChordDot = Vec3Dot(chordNormal, forwardDir);
                            curDot = edgeChordDot;
                        }
                    }

                    prevRayHitPoint = probeRes.point;
                    hasPrevRayHit = true;
                }

                if (wallPush > 0.0f) {
                    const uint32_t edrFlags = ComputeLineProbeEDRFlags(probeRes, instance);
                    EdgeDeflectionRule* rule = PhysicsFindEDR(instance, probeRes.point.z, hitNormalZ, edrFlags);
                    if (rule != nullptr) {
                        int16_t ruleAction = 0;
                        if (isInCombat) {
                            ruleAction = rule->NoMarkupCombatDropRule;
                        } else if (sensory->EdgeDeflectionUnsafe) {
                            ruleAction = rule->NoMarkupUnsafeDropRule;
                        } else {
                            ruleAction = rule->NoMarkupSafeDropRule;
                        }

                        if (curDot > bestEDRuleDot) {
                            bestEDRule = rule;
                            bestEDRuleDot = curDot;
                            if (probeRes.type == LineProbeResult::TerrainType &&
                                probeRes.lineTerrainResult.terrainGroup != nullptr &&
                                (reinterpret_cast<const uint32_t*>(probeRes.lineTerrainResult.terrainGroup)[0x20 / 4] & 0x800u) != 0) {
                                bestEDRuleNoReaction = 1;
                            } else {
                                bestEDRuleNoReaction = 0;
                            }
                        }

                        if (ruleAction == 0) {
                            wallPush = 0.0f;
                        }
                    }
                }

                if (wallPush > 0.0f || chordPush > 0.0f) {
                    noEdgeOrWallHit = false;
                    if (wallPush > 0.0f) {
                        if (curDot < wallDot) {
                            curDot = wallDot;
                        }
                    }
                    if (chordPush > 0.0f) {
                        if (curDot < edgeChordDot) {
                            curDot = edgeChordDot;
                        }
                    }
                    if (bestBackDot < curDot) {
                        bestBackDot = curDot;
                    }
                    if (curDot >= steepSin) {
                        hasSteepApproach = true;
                    } else if (curDot >= shallowSin) {
                        hasShallowApproach = true;
                    } else {
                        hasBackApproach = true;
                    }
                }
            }
        }

        // Close loop between last wall hit and first wall hit
        if (hasPrevRayHit && hasFirstRayHit) {
            cdc::Vector3 seg;
            seg.x = firstRayHitPoint.x - prevRayHitPoint.x;
            seg.y = firstRayHitPoint.y - prevRayHitPoint.y;
            seg.z = firstRayHitPoint.z - prevRayHitPoint.z;
            seg.w = firstRayHitPoint.w - prevRayHitPoint.w;

            if (Vec3Dot(seg, seg) > 1.0f) {
                chordNormal = Vec3Cross(upVec, seg);
                if (!Vec3IsZero(chordNormal)) {
                    Vec3Normalize(chordNormal);
                }

                cdc::Vector3 fromPrev;
                fromPrev.x = instPos.x - prevRayHitPoint.x;
                fromPrev.y = instPos.y - prevRayHitPoint.y;
                fromPrev.z = instPos.z - prevRayHitPoint.z;
                fromPrev.w = instPos.w - prevRayHitPoint.w;

                float closePush = edCfg.WallMarginDistance - Vec3Dot(fromPrev, chordNormal);
                if (closePush < 0.0f) {
                    closePush = 0.0f;
                }

                edgeChordDot = Vec3Dot(chordNormal, forwardDir);
                if (closePush > 0.0f && edgeChordDot > 0.0f) {
                    if (bestBackDot < edgeChordDot) {
                        bestBackDot = edgeChordDot;
                    }
                    noEdgeOrWallHit = false;
                    if (edgeChordDot >= steepSin) {
                        hasSteepApproach = true;
                    } else if (edgeChordDot >= shallowSin) {
                        hasShallowApproach = true;
                    } else {
                        hasBackApproach = true;
                    }
                }
            }
        }
    }

    // -------------------------------------------------------------------------
    // Phase 2: Edge Ray Casts (if sensory->EdgeDeflectionCheckEdges)
    // -------------------------------------------------------------------------
    if (sensory->EdgeDeflectionCheckEdges) {
        cdc::Vector3 centerStart = instPos;
        cdc::Vector3 centerEnd = instPos;
        centerStart.z = upperZ;
        centerEnd.z = lowerZ;

        float centerGroundZ = instance->position.z;
        MULTIBODY_LineProbe(probeMask, &centerStart, &centerEnd, &probeRes, instance);
        if (probeRes.type > 0) {
            centerGroundZ = probeRes.point.z;
        }

        bool useStickRay = false;
        int rayIdx = 0;
        if ((edCfg.flags & 0x4000u) != 0) {
            useStickRay = true;
            rayIdx = -1;
        }

        const int16_t numEdgeRays = edCfg.EdgeRayCasts;
        hasFirstRayHit = false;
        float rayAngleStep = 3.1415927f;
        float rayAngleStart = baseRotZ;

        if (numEdgeRays > 1) {
            if (numEdgeRays == 2) {
                rayAngleStart = baseRotZ - 0.7853982f;
                rayAngleStep = 1.5707964f;
            } else if (numEdgeRays == 3) {
                rayAngleStart = baseRotZ - 1.5707964f;
                rayAngleStep = 1.5707964f;
            } else {
                rayAngleStep = 6.2831855f / static_cast<float>(numEdgeRays);
                rayAngleStart = baseRotZ - rayAngleStep;
            }
        }

        bool usedEdgeStickAngle = false;
        for (; rayIdx < numEdgeRays; ++rayIdx) {
            // Skip rays already blocked by a wall
            if (rayIdx < 0) {
                if ((wallBlockedRayMask & 0x80000000u) != 0) {
                    continue;
                }
            } else if ((wallBlockedRayMask & (1u << rayIdx)) != 0) {
                continue;
            }

            float rayAngle = rayAngleStart + static_cast<float>(rayIdx) * rayAngleStep;
            if (useStickRay && !usedEdgeStickAngle) {
                const float normDiff = (stickZDir - rayAngle) * 0.15915494f;
                const float wrappedDiff = (normDiff - static_cast<float>(std::floor(normDiff))) * 6.2831855f;
                if (wrappedDiff == 0.0f) {
                    ++rayIdx;
                    rayAngle += rayAngleStep;
                } else if (wrappedDiff <= rayAngleStep) {
                    rayAngle = stickZDir;
                    usedEdgeStickAngle = true;
                }
            }

            cdc::Vector3 rayOffset;
            rayOffset.x = std::sin(rayAngle) * edCfg.EdgeCheckDistance;
            rayOffset.y = -std::cos(rayAngle) * edCfg.EdgeCheckDistance;
            rayOffset.z = 0.0f;
            rayOffset.w = 0.0f;

            cdc::Vector3 probeOrigin;
            probeOrigin.x = instPos.x + rayOffset.x;
            probeOrigin.y = instPos.y + rayOffset.y;
            probeOrigin.z = instPos.z + rayOffset.z;
            probeOrigin.w = instPos.w + rayOffset.w;

            cdc::Vector3 vStart = probeOrigin;
            cdc::Vector3 vEnd = probeOrigin;
            vStart.z = upperZ;
            vEnd.z = lowerZ;

            MULTIBODY_LineProbe(probeMask, &vStart, &vEnd, &probeRes, instance);

            if (probeRes.type == 0) {
                probeRes.point = vEnd;
                probeRes.normal = upVec;
            }

            const float hitZ = probeRes.point.z;
            cdc::Vector3 horizDelta;
            horizDelta.x = probeRes.point.x - instPos.x;
            horizDelta.y = probeRes.point.y - instPos.y;
            horizDelta.z = probeRes.point.z - instPos.z;
            horizDelta.w = probeRes.point.w - instPos.w;

            float edgePush = edCfg.EdgeMarginDistance - Vec2LengthXY(horizDelta);
            marginClamp = edCfg.EdgeMarginDistance * 0.1f;

            bool allowEdgePush = applyPush;

            cdc::Vector3 radialDir = horizDelta;
            radialDir.z = 0.0f;
            if (!Vec3IsZero(radialDir)) {
                Vec3Normalize(radialDir);
            }

            cdc::Vector3 negRadial;
            negRadial.x = -radialDir.x;
            negRadial.y = -radialDir.y;
            negRadial.z = -radialDir.z;
            negRadial.w = -radialDir.w;

            float radialDot = Vec3Dot(negRadial, forwardDir);
            float curDot = radialDot;

            const uint32_t edrFlags = ComputeLineProbeEDRFlags(probeRes, instance);
            EdgeDeflectionRule* rule = PhysicsFindEDR(instance, hitZ, probeRes.normal.z, edrFlags);
            if (rule != nullptr) {
                int16_t ruleAction = 0;
                if (nearMarkups) {
                    if (isInCombat) {
                        ruleAction = rule->CombatDropRule;
                    } else if (sensory->EdgeDeflectionUnsafe) {
                        ruleAction = rule->UnsafeDropRule;
                    } else {
                        ruleAction = rule->SafeDropRule;
                    }
                } else {
                    if (isInCombat) {
                        ruleAction = rule->NoMarkupCombatDropRule;
                    } else if (sensory->EdgeDeflectionUnsafe) {
                        ruleAction = rule->NoMarkupUnsafeDropRule;
                    } else {
                        ruleAction = rule->NoMarkupSafeDropRule;
                    }
                }

                if (ruleAction == 0) {
                    allowEdgePush = false;
                }
            } else {
                allowEdgePush = false;
            }

            cdc::Vector3 edgePushDir = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
            bool validEdgeHit = true;

            // Step-up check: if hitZ >= instPos.z + EdgeCheckBelowFloor + 1.0f
            if (hitZ >= instPos.z + edCfg.EdgeCheckBelowFloor + 1.0f) {
                cdc::Vector3 hStart = instPos;
                cdc::Vector3 hEnd = probeOrigin;
                const float checkZ = hitZ - edCfg.EdgeCheckBelowFloor;
                hStart.z = checkZ;
                hEnd.z = checkZ;

                LineProbeResult stepRes;
                MULTIBODY_LineProbe(probeMask, &hStart, &hEnd, &stepRes, instance);
                if (stepRes.type > 0) {
                    probeRes = stepRes;
                    probeRes.point.z = hitZ;

                    cdc::Vector3 stepDelta;
                    stepDelta.x = probeRes.point.x - hStart.x;
                    stepDelta.y = probeRes.point.y - hStart.y;
                    stepDelta.z = probeRes.point.z - hStart.z;
                    stepDelta.w = probeRes.point.w - hStart.w;

                    edgePushDir.x = -stepDelta.x;
                    edgePushDir.y = -stepDelta.y;
                    edgePushDir.z = -stepDelta.z;
                    edgePushDir.w = -stepDelta.w;

                    edgePush = edCfg.EdgeMarginDistance - Vec2LengthXY(stepDelta);

                    radialDir = stepRes.normal;
                    radialDir.z = 0.0f;
                    if (!Vec3IsZero(radialDir)) {
                        Vec3Normalize(radialDir);
                    }
                    radialDot = Vec3Dot(radialDir, forwardDir);
                    curDot = radialDot;
                }
            } else if (hitZ < instPos.z - edCfg.EdgeCheckBelowFloor) {
                // Drop-off refinement probe: probe back towards player below floor
                cdc::Vector3 dirNorm = rayOffset;
                Vec3Normalize(dirNorm);

                cdc::Vector3 backEnd;
                backEnd.x = instPos.x + dirNorm.x * (edCfg.EdgeMarginDistance * 0.5f);
                backEnd.y = instPos.y + dirNorm.y * (edCfg.EdgeMarginDistance * 0.5f);
                backEnd.z = instPos.z + dirNorm.z * (edCfg.EdgeMarginDistance * 0.5f);
                backEnd.w = instPos.w + dirNorm.w * (edCfg.EdgeMarginDistance * 0.5f);

                const float z1 = instPos.z - edCfg.EdgeCheckBelowFloor;
                const float z2 = centerGroundZ - edCfg.EdgeCheckBelowFloor;
                vStart.z = z1;
                backEnd.z = (z2 < z1) ? z2 : z1;

                LineProbeResult backRes;
                MULTIBODY_LineProbe(probeMask, &vStart, &backEnd, &backRes, instance);
                if (backRes.type > 0) {
                    probeRes.point.x = backRes.point.x;
                    probeRes.point.y = backRes.point.y;

                    radialDir.x = -backRes.normal.x;
                    radialDir.y = -backRes.normal.y;
                    radialDir.z = 0.0f;
                    radialDir.w = -backRes.normal.w;

                    edgePushDir.x = probeRes.point.x - vStart.x;
                    edgePushDir.y = probeRes.point.y - vStart.y;
                    edgePushDir.z = probeRes.point.z - vStart.z;
                    edgePushDir.w = probeRes.point.w - vStart.w;

                    const float distFromOuter = Vec2LengthXY(edgePushDir);
                    if (distFromOuter <= edCfg.EdgeCheckDistance) {
                        cdc::Vector3 d;
                        d.x = probeRes.point.x - instPos.x;
                        d.y = probeRes.point.y - instPos.y;
                        d.z = probeRes.point.z - instPos.z;
                        d.w = probeRes.point.w - instPos.w;
                        edgePush = edCfg.EdgeMarginDistance - Vec2LengthXY(d);
                    } else {
                        cdc::Vector3 d;
                        d.x = instPos.x - probeRes.point.x;
                        d.y = instPos.y - probeRes.point.y;
                        d.z = instPos.z - probeRes.point.z;
                        d.w = instPos.w - probeRes.point.w;
                        edgePush = edCfg.EdgeMarginDistance + Vec2LengthXY(d);
                    }

                    if (Vec3IsZero(radialDir)) {
                        radialDir = edgePushDir;
                        radialDir.z = 0.0f;
                    }
                    if (!Vec3IsZero(radialDir)) {
                        Vec3Normalize(radialDir);
                    }
                    radialDot = Vec3Dot(radialDir, forwardDir);
                    curDot = radialDot;
                } else {
                    probeRes.point = backEnd;
                    radialDir.x = backEnd.x - vStart.x;
                    radialDir.y = backEnd.y - vStart.y;
                    radialDir.z = 0.0f;
                    radialDir.w = backEnd.w - vStart.w;
                    if (!Vec3IsZero(radialDir)) {
                        Vec3Normalize(radialDir);
                    }
                    edgePushDir = radialDir;
                    validEdgeHit = false;
                }
            }

            if (validEdgeHit && edgePush > 0.0f) {
                edgePush -= marginClamp;
                if (edgePush < 0.0f) {
                    edgePush = 0.0f;
                }

                if (rayIdx == 0) {
                    firstRayHitPoint = probeRes.point;
                    hasFirstRayHit = true;
                }

                edgePushDir.z = 0.0f;
                if (!Vec3IsZero(edgePushDir)) {
                    Vec3Normalize(edgePushDir);
                }

                chordNormal = zeroVec;
                float chordPush = 0.0f;

                if (hasPrevRayHit) {
                    cdc::Vector3 seg;
                    seg.x = probeRes.point.x - prevRayHitPoint.x;
                    seg.y = probeRes.point.y - prevRayHitPoint.y;
                    seg.z = probeRes.point.z - prevRayHitPoint.z;
                    seg.w = probeRes.point.w - prevRayHitPoint.w;

                    if (Vec3Dot(seg, seg) > 1.0f) {
                        chordNormal = Vec3Cross(upVec, seg);
                        if (!Vec3IsZero(chordNormal)) {
                            Vec3Normalize(chordNormal);
                        }

                        cdc::Vector3 fromPrev;
                        fromPrev.x = instPos.x - prevRayHitPoint.x;
                        fromPrev.y = instPos.y - prevRayHitPoint.y;
                        fromPrev.z = instPos.z - prevRayHitPoint.z;
                        fromPrev.w = instPos.w - prevRayHitPoint.w;

                        chordPush = edCfg.EdgeMarginDistance - Vec3Dot(fromPrev, chordNormal);
                        if (chordPush < 0.0f) {
                            chordPush = 0.0f;
                        }

                        edgeChordDot = Vec3Dot(chordNormal, forwardDir);
                        curDot = edgeChordDot;
                    }
                }

                prevRayHitPoint = probeRes.point;
                hasPrevRayHit = true;

                if (edgePush > 0.0f && curDot < radialDot) {
                    curDot = radialDot;
                }
                if (chordPush > 0.0f && curDot < edgeChordDot) {
                    curDot = edgeChordDot;
                }
                if (bestBackDot < curDot) {
                    bestBackDot = curDot;
                }

                if (!allowEdgePush) {
                    edgePush = 0.0f;
                    chordPush = 0.0f;
                }

                if (!Vec3IsZero(edgePushDir)) {
                    if (edgePush > 0.0f) {
                        pushCount += 1.0f;
                        accumPush.x += edgePushDir.x * edgePush;
                        accumPush.y += edgePushDir.y * edgePush;
                        accumPush.z += edgePushDir.z * edgePush;
                        accumPush.w += edgePushDir.w * edgePush;
                        if (maxPushMag < edgePush) {
                            maxPushMag = edgePush;
                        }
                    }
                    noEdgeOrWallHit = false;
                }

                bool addedChordPush = false;
                if (!Vec3IsZero(chordNormal) && curDot > 0.0f) {
                    if (chordPush > 0.0f) {
                        pushCount += 1.0f;
                        accumPush.x += chordNormal.x * chordPush;
                        accumPush.y += chordNormal.y * chordPush;
                        accumPush.z += chordNormal.z * chordPush;
                        accumPush.w += chordNormal.w * chordPush;
                        if (maxPushMag < chordPush) {
                            maxPushMag = chordPush;
                        }
                    }
                    noEdgeOrWallHit = false;
                    addedChordPush = true;
                }

                if (addedChordPush || !noEdgeOrWallHit) {
                    if (curDot >= steepSin) {
                        if (applyPush) {
                            hasSteepEdge = true;
                        }
                        hasSteepApproach = true;
                    } else if (curDot >= shallowSin) {
                        if (applyPush) {
                            hasShallowEdge = true;
                        }
                        hasShallowApproach = true;
                    } else {
                        hasBackApproach = true;
                    }
                }

                if (rule != nullptr && curDot > bestEDRuleDot) {
                    bestEdgeEDRule = rule;
                    bestEDRule = rule;
                    bestEDRuleDot = curDot;
                    bestEDRuleNoReaction = 0;
                }
            } else {
                hasPrevRayHit = false;
            }

            // Populate drop-off data & check Mode & 2
            evPhysicsDropOffData* outDrop = reinterpret_cast<evPhysicsDropOffData*>(
                SetPhysicsDropOffData(
                    dropData,
                    dropData->probeDir,
                    dropData->xOffset,
                    dropData->yOffset,
                    dropData->DropOffset,
                    dropData->slipSlope,
                    dropData->UpperOffset));

            outDrop->type = probeRes.type;

            int slopeSlide = 0;
            if (probeRes.type == LineProbeResult::TerrainType) {
                if (probeRes.lineTerrainResult.face != nullptr &&
                    (reinterpret_cast<const uint8_t*>(probeRes.lineTerrainResult.face)[0x08] & 0x04) != 0) {
                    slopeSlide = 1;
                }
            } else if (probeRes.type == LineProbeResult::GeometryType && probeRes.geom != nullptr) {
                const GeometryClientData* gcd = static_cast<const GeometryClientData*>(probeRes.geom->GetClientData());
                if (gcd != nullptr && gcd->prim != nullptr && gcd->prim->data.hbox != nullptr &&
                    (reinterpret_cast<const uint8_t*>(gcd->prim->data.hbox)[0x31] & 0x02) != 0) {
                    slopeSlide = 1;
                }
            }

            outDrop->slope_slide = slopeSlide;
            outDrop->probePos = probeRes.point;
            outDrop->probeNormal = probeRes.normal;
            outDrop->flags = 0;
            outDrop->data_set = 1;

            if (probeRes.type == LineProbeResult::GeometryType && probeRes.geom != nullptr &&
                probeRes.geom->GetCategory() == 3) {
                outDrop->flags |= 0x8000u;
            }

            if (probeRes.type == LineProbeResult::TerrainType) {
                if (probeRes.lineTerrainResult.face != nullptr &&
                    (reinterpret_cast<const uint8_t*>(probeRes.lineTerrainResult.face)[0x08] & 0x20) != 0) {
                    outDrop->flags |= 0x1000u;
                }
            } else if (probeRes.type == LineProbeResult::GeometryType && probeRes.geom != nullptr) {
                const GeometryClientData* gcd = static_cast<const GeometryClientData*>(probeRes.geom->GetClientData());
                if (gcd != nullptr && gcd->prim != nullptr && gcd->prim->data.hbox != nullptr &&
                    (reinterpret_cast<const uint8_t*>(gcd->prim->data.hbox)[0x31] & 0x04) != 0) {
                    outDrop->flags |= 0x1000u;
                }
            }

            Level* level = STREAM_GetLevelWithID(instance->currentStreamUnitID);
            if (probeRes.type == LineProbeResult::TerrainType &&
                probeRes.lineTerrainResult.terrainGroup != nullptr &&
                level != nullptr &&
                (reinterpret_cast<const uint32_t*>(level)[0x8c / 4] & 0x100000u) != 0 &&
                STREAM_CheckTerrainGroupFlag(level, probeRes.lineTerrainResult.terrainGroup)) {
                outDrop->flags |= 0x4000u;
            }

            if ((Mode & 2) != 0) {
                const float dz = instance->position.z - outDrop->probePos.z;
                const float nz = outDrop->probeNormal.z;
                if (dz >= 0.0f) {
                    if (outDrop->slope_slide != 0 && nz <= outDrop->slipSlope && nz > 0.0f) {
                        outDrop->flags |= 0x2000u;
                        retVal |= 0x100008;
                    } else {
                        retVal |= 0x000008;
                    }
                } else if (!hitDropOffFlag) {
                    if ((nz < outDrop->slipSlope && nz > 0.0f) || dz < -128.0f) {
                        hitDropOffFlag = true;
                    }
                }
            }
        }

        // Close loop between last edge hit and first edge hit
        if (hasPrevRayHit && hasFirstRayHit) {
            cdc::Vector3 seg;
            seg.x = firstRayHitPoint.x - prevRayHitPoint.x;
            seg.y = firstRayHitPoint.y - prevRayHitPoint.y;
            seg.z = firstRayHitPoint.z - prevRayHitPoint.z;
            seg.w = firstRayHitPoint.w - prevRayHitPoint.w;

            if (Vec3Dot(seg, seg) > 1.0f) {
                chordNormal = Vec3Cross(upVec, seg);
                if (!Vec3IsZero(chordNormal)) {
                    Vec3Normalize(chordNormal);
                }

                cdc::Vector3 fromPrev;
                fromPrev.x = instPos.x - prevRayHitPoint.x;
                fromPrev.y = instPos.y - prevRayHitPoint.y;
                fromPrev.z = instPos.z - prevRayHitPoint.z;
                fromPrev.w = instPos.w - prevRayHitPoint.w;

                float closePush = edCfg.EdgeMarginDistance - Vec3Dot(fromPrev, chordNormal);
                if (closePush < 0.0f) {
                    closePush = 0.0f;
                }

                const float closeDot = Vec3Dot(chordNormal, forwardDir);
                if (closePush > 0.0f && closeDot > 0.0f) {
                    if (bestBackDot < closeDot) {
                        bestBackDot = closeDot;
                    }

                    float adjPush = closePush - marginClamp;
                    if (adjPush < 0.0f) {
                        adjPush = 0.0f;
                    }

                    if (applyPush && adjPush > 0.0f) {
                        pushCount += 1.0f;
                        accumPush.x += chordNormal.x * adjPush;
                        accumPush.y += chordNormal.y * adjPush;
                        accumPush.z += chordNormal.z * adjPush;
                        accumPush.w += chordNormal.w * adjPush;
                    }

                    noEdgeOrWallHit = false;
                    if (closeDot >= steepSin) {
                        hasSteepEdge = true;
                        hasSteepApproach = true;
                    } else if (closeDot >= shallowSin) {
                        hasShallowEdge = true;
                        hasShallowApproach = true;
                    } else {
                        hasBackApproach = true;
                    }
                }
            }
        }
    }

    // -------------------------------------------------------------------------
    // Phase 3: Apply edge deflection push & update SensoryData + InterpoBlend
    // -------------------------------------------------------------------------
    if (noEdgeOrWallHit) {
        sensory->EDRule = nullptr;
        sensory->EdgeDeflectionLastSafePoint = instance->position;
        sensory->EdgeDeflectionLastPush = zeroVec;
    }

    sensory->EdgeDeflectionPoint = instance->position;

    if ((Mode & 4) == 0 || noEdgeOrWallHit) {
        return retVal;
    }

    cdc::Vector3 lastPush = sensory->EdgeDeflectionLastPush;
    cdc::Vector3 moveDelta;
    moveDelta.x = instance->position.x - instance->oldPos.x;
    moveDelta.y = instance->position.y - instance->oldPos.y;
    moveDelta.z = instance->position.z - instance->oldPos.z;
    moveDelta.w = instance->position.w - instance->oldPos.w;

    cdc::Vector3 pushVec = accumPush;
    cdc::Vector3 pushDir = accumPush;

    if (pushCount > 0.0f) {
        float denom = pushCount;
        cdc::Vector3 sumPush = accumPush;
        if (!Vec3IsZero(lastPush)) {
            denom += 1.0f;
            sumPush.x += lastPush.x;
            sumPush.y += lastPush.y;
            sumPush.z += lastPush.z;
            sumPush.w += lastPush.w;
        }
        pushVec.x = sumPush.x / denom;
        pushVec.y = sumPush.y / denom;
        pushVec.z = 0.0f;
        pushVec.w = sumPush.w / denom;

        pushDir = pushVec;
        if (!Vec3IsZero(pushDir)) {
            Vec3Normalize(pushDir);
        }
        sensory->EdgeDeflectionNormal = pushDir;
    } else {
        pushVec = zeroVec;
        pushDir = sensory->EdgeDeflectionNormal;
    }

    const float dirDot = Vec3Dot(pushDir, forwardDir);
    if (bestBackDot < dirDot) {
        bestBackDot = dirDot;
    }
    if (dirDot > steepSin && hasShallowEdge) {
        hasSteepEdge = true;
        hasSteepApproach = true;
    }

    cdc::Vector3 negPushDir;
    negPushDir.x = -pushDir.x;
    negPushDir.y = -pushDir.y;
    negPushDir.z = -pushDir.z;
    negPushDir.w = -pushDir.w;

    float minPush = Vec3Dot(moveDelta, negPushDir);
    if (minPush < 0.0f) {
        minPush = 0.0f;
    }

    const float maxPush = gameTrackerX.timeMult * edCfg.MaxPushDistPerFrame + minPush;

    if (!standingOnFastPlatform && !Vec3IsZero(pushVec)) {
        const float pushLen = Vec3Length(pushVec);
        float clampedLen = pushLen;
        bool needScale = false;
        if (pushLen < minPush) {
            clampedLen = minPush;
            needScale = true;
        } else if (pushLen > maxPush) {
            clampedLen = maxPush;
            needScale = true;
        }

        if (needScale && clampedLen != 1.0f) {
            const float scale = clampedLen / pushLen;
            pushVec.x *= scale;
            pushVec.y *= scale;
            pushVec.z *= scale;
            pushVec.w *= scale;
        }

        instance->position.x += pushVec.x;
        instance->position.y += pushVec.y;
        instance->position.z += pushVec.z;
        instance->position.w += pushVec.w;

        COLLIDE_UpdateAllTransformsf(instance, pushVec);
        for (Instance* child = instance->LinkChild; child != nullptr; child = child->LinkSibling) {
            COLLIDE_UpdateAllTransformsf(child, pushVec);
        }
    }

    sensory->EDRule = bestEDRule;
    sensory->EdgeDeflectionNoReaction = bestEDRuleNoReaction;

    sensory->EdgeDeflectionPoint.x = instance->position.x - sensory->EdgeDeflectionNormal.x * edCfg.EdgeMarginDistance;
    sensory->EdgeDeflectionPoint.y = instance->position.y - sensory->EdgeDeflectionNormal.y * edCfg.EdgeMarginDistance;
    sensory->EdgeDeflectionPoint.z = instance->position.z - sensory->EdgeDeflectionNormal.z * edCfg.EdgeMarginDistance;
    sensory->EdgeDeflectionPoint.w = instance->position.w - sensory->EdgeDeflectionNormal.w * edCfg.EdgeMarginDistance;

    sensory->EdgeDeflectionLastPush = pushVec;
    sensory->EdgeDeflectionBackDot = bestBackDot;

    int interpoFlags = 0;
    if (!ignoreForInterpo) {
        if (hasSteepEdge) {
            sensory->EDRule = bestEdgeEDRule;
            interpoFlags = 0x04;
        }
        if (hasShallowEdge) {
            interpoFlags |= 0x04;
        }
    }

    if (hasSteepApproach) {
        interpoFlags |= 0x10;
    } else if (hasShallowApproach) {
        interpoFlags |= 0x20;
    } else if (hasBackApproach) {
        interpoFlags |= 0x40;
    }

    INTERPOBLEND_SetEdgeFlags(gPlayer->interpoBlend, interpoFlags);
    return retVal;
}

// 0x0042a9b0 (PDB: 0x0042b790 / ?PhysicsCheckLinkedMove@@YAHPAUInstance@@0HPBVVector3@cdc@@H@Z)
static int PhysicsCheckLinkedMove(Instance* instance, Instance* target, int segment, const cdc::Vector3* hitPoint, int Mode)
{
    cdc::Vector3* attachedMovementPtr = nullptr;
    if (instance == static_cast<Instance*>(gameTrackerX.playerInstance)) {
        attachedMovementPtr = &gPlayer->attachedMovement;
    }

    cdc::Matrix* segMat = &target->matrix[segment];
    cdc::Matrix* oldSegMat = &target->oldMatrix[segment];
    cdc::Vector3 segPos = FromVec(segMat->col3);

    cdc::Vector3 platformDelta;
    if (target->body != nullptr) {
        cdc::Vector3 ptVel = target->body->GlobalPointVelocity(instance->position);
        platformDelta.x = ptVel.x * gameTrackerX.timeMult;
        platformDelta.y = ptVel.y * gameTrackerX.timeMult;
        platformDelta.z = ptVel.z * gameTrackerX.timeMult;
        platformDelta.w = ptVel.w * gameTrackerX.timeMult;
    } else {
        platformDelta.x = segPos.x - oldSegMat->col3.x;
        platformDelta.y = segPos.y - oldSegMat->col3.y;
        platformDelta.z = segPos.z - oldSegMat->col3.z;
        platformDelta.w = segPos.w - oldSegMat->col3.w;
    }

    cdc::Vector3 moveOffset = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    cdc::Euler rotDelta = MakeEuler(0.0f, 0.0f, 0.0f, 0.0f);

    if (target->intro != nullptr &&
        (instance->attachedID != target->intro->UniqueID || instance->attachedSegment != segment)) {
        if (instance->attachedID != target->intro->UniqueID) {
            Instance* prevAttached = INSTANCE_Find(instance->attachedID);
            if (prevAttached != nullptr) {
                prevAttached->iflags2 &= ~0x80;
            }
        }

        target->iflags2 |= 0x80;
        instance->attachedID = target->intro->UniqueID;
        instance->attachedSegment = static_cast<signed char>(segment);
        instance->accl.z = 0.0f;
        instance->vel.z = 0.0f;

        cdc::Matrix invMat;
        cdc::InvertMatrix(&invMat, *segMat);

        cdc::Vector3 relPos;
        relPos.x = instance->position.x - segPos.x;
        relPos.y = instance->position.y - segPos.y;
        relPos.z = instance->position.z - segPos.z;
        relPos.w = instance->position.w - segPos.w;

        cdc::Vector3 localPos;
        cdc::Mul3x3Vec(&localPos, invMat, relPos);
        instance->relativeMatrix.col3 = localPos;
        cdc::Mul3x3(&instance->relativeMatrix, invMat, instance->matrix[0]);

        moveOffset.x = 0.0f;
        moveOffset.y = 0.0f;
        moveOffset.z = hitPoint->z - instance->position.z;
        moveOffset.w = 0.0f;

        if (attachedMovementPtr != nullptr) {
            *attachedMovementPtr = platformDelta;
        }
    } else {
        cdc::Vector3 posDiff;
        if (attachedMovementPtr != nullptr) {
            posDiff.x = (instance->position.x - instance->oldPos.x) - attachedMovementPtr->x;
            posDiff.y = (instance->position.y - instance->oldPos.y) - attachedMovementPtr->y;
            posDiff.z = (instance->position.z - instance->oldPos.z) - attachedMovementPtr->z;
            posDiff.w = (instance->position.w - instance->oldPos.w) - attachedMovementPtr->w;
        } else {
            posDiff.x = instance->position.x - instance->oldPos.x;
            posDiff.y = instance->position.y - instance->oldPos.y;
            posDiff.z = instance->position.z - instance->oldPos.z;
            posDiff.w = instance->position.w - instance->oldPos.w;
        }

        const bool posChanged = Vec3Length(posDiff) > Vec3Length(instance->position) * 1.1920929e-05f;

        cdc::Vector3 rotDiff;
        rotDiff.x = instance->rotation.x - instance->oldRotation.x;
        rotDiff.y = instance->rotation.y - instance->oldRotation.y;
        rotDiff.z = instance->rotation.z - instance->oldRotation.z;
        rotDiff.w = instance->rotation.w - instance->oldRotation.w;

        const bool rotChanged = Vec3Length(rotDiff) > 1.1920929e-05f;

        if (posChanged || rotChanged) {
            cdc::Matrix invMat;
            cdc::InvertMatrix(&invMat, *segMat);
            if (rotChanged) {
                cdc::Mul3x3(&instance->relativeMatrix, invMat, instance->matrix[0]);
            }
            if (posChanged) {
                cdc::Vector3 localDelta;
                cdc::Mul3x3TransposeVec(&localDelta, invMat, posDiff);
                instance->relativeMatrix.col3.x += localDelta.x;
                instance->relativeMatrix.col3.y += localDelta.y;
                instance->relativeMatrix.col3.z += localDelta.z;
                instance->relativeMatrix.col3.w += localDelta.w;
            }
        }

        cdc::Vector3 worldRel;
        cdc::Mul3x3Vec(&worldRel, *segMat, FromVec(instance->relativeMatrix.col3));

        cdc::Matrix newWorldMat;
        cdc::Mul3x3(&newWorldMat, *segMat, instance->relativeMatrix);

        cdc::Euler newEuler;
        G2EulerAngles_FromMatrix(&newEuler, &newWorldMat, 21);

        if (attachedMovementPtr != nullptr) {
            moveOffset.x = platformDelta.x - attachedMovementPtr->x;
            moveOffset.y = platformDelta.y - attachedMovementPtr->y;
            moveOffset.z = platformDelta.z - attachedMovementPtr->z;
            moveOffset.w = platformDelta.w - attachedMovementPtr->w;
            *attachedMovementPtr = platformDelta;
        } else {
            moveOffset.x = worldRel.x + segPos.x - instance->position.x;
            moveOffset.y = worldRel.y + segPos.y - instance->position.y;
            moveOffset.z = worldRel.z + segPos.z - instance->position.z;
            moveOffset.w = worldRel.w + segPos.w - instance->position.w;
        }

        moveOffset.z = hitPoint->z - instance->position.z;
        rotDelta.x = 0.0f;
        rotDelta.y = 0.0f;
        rotDelta.z = newEuler.z - instance->oldRotation.z;

        if (rotDelta.z <= -1.5707964f || rotDelta.z > 1.5707964f) {
            rotDelta.z = 0.0f;
        }
        if (rotChanged) {
            rotDelta.z = 0.0f;
        }
    }

    if ((Mode & 4) != 0) {
        instance->position.x += moveOffset.x;
        instance->position.y += moveOffset.y;
        instance->position.z += moveOffset.z;
        instance->position.w += moveOffset.w;
        instance->rotation.z += rotDelta.z;

        if (instance == static_cast<Instance*>(gameTrackerX.playerInstance)) {
            if (gPlayer->footLockControllerLeft != nullptr) {
                gPlayer->footLockControllerLeft->RelocateLockPoint(moveOffset);
            }
            if (gPlayer->footLockControllerRight != nullptr) {
                gPlayer->footLockControllerRight->RelocateLockPoint(moveOffset);
            }
        }

        if ((Mode & 8) == 0) {
            COLLIDE_UpdateAllTransformsf(instance, moveOffset);
            for (Instance* child = instance->LinkChild; child != nullptr; child = child->LinkSibling) {
                COLLIDE_UpdateAllTransformsf(child, moveOffset);
            }
        }
    }

    if ((Mode & 2) != 0) {
        INSTANCE_Post(instance, 0x4011000, 0);
    }

    if (!Vec3IsZero(moveOffset) || rotDelta.x != 0.0f || rotDelta.y != 0.0f || rotDelta.z != 0.0f) {
        instance->iflags2 |= 0x08;
    }

    return 0x10000;
}

// 0x0042af90 (PDB: 0x0042bd70 / ?PhysicsCheckGravity@@YAHPAUInstance@@HFMIH@Z)
int PhysicsCheckGravity(Instance* instance, int Data, short Mode, float weight, unsigned int weightFlags, int flags)
{
    (void)flags;

    evPhysicsGravityData* gravData = reinterpret_cast<evPhysicsGravityData*>(Data);
    const bool isPlayer = (instance == static_cast<Instance*>(gameTrackerX.playerInstance));

    PCollideInfo pcollide;
    std::memset(&pcollide, 0, sizeof(pcollide));
    pcollide.endPoint = instance->position;
    pcollide.startPoint = instance->position;
    pcollide.startPoint.z += gravData->UpperOffset;

    if (gravData->FarLowerOffset > gravData->LowerOffset) {
        pcollide.endPoint.z -= gravData->FarLowerOffset;
    } else {
        pcollide.endPoint.z -= gravData->LowerOffset;
    }

    int retVal = 0;
    bool isSlopeSlide = false;
    bool isSteepSlope = false;
    bool isFarDrop = false;

    if (pcollide.endPoint.z > pcollide.startPoint.z) {
        pcollide.type = 0;
        instance->waterFace = nullptr;
    } else {
        instance->waterFace = nullptr;
        if (instance->cachedFace == nullptr || instance->cachedFaceTerrainGroup == nullptr) {
            gameTrackerX.gameFlags |= 0x8000;
        }

        const unsigned int mask = GetDefaultPhysicsCollisionMask();
        MULTIBODY_LegacyLineProbe(mask, &pcollide, instance);
        gameTrackerX.gameFlags &= ~0x8000;
    }

    if ((pcollide.startPoint.z - pcollide.endPoint.z) > (gravData->UpperOffset + gravData->LowerOffset)) {
        isFarDrop = true;
    }

    // Standing upon + weight application for dynamic/instance hits
    if ((pcollide.type == 5 || pcollide.type == 1 || pcollide.type == 10) && pcollide.inst != nullptr) {
        if (!isFarDrop) {
            if (isPlayer && gPlayer != nullptr) {
                gPlayer->standingUpon = pcollide.inst;
            }

            if (pcollide.type == 1 || pcollide.type == 10) {
                if (pcollide.geometry != nullptr) {
                    Body* hitBody = GEOM_GetBody(static_cast<Geometry*>(pcollide.geometry));
                    if (hitBody != nullptr) {
                        cdc::Vector3 bodyPos = hitBody->GetPosition();
                        PhysicsApplyWeightToBody(weightFlags, instance, pcollide.inst, weight, bodyPos);
                    }
                }
            } else if (pcollide.type == 5) {
                if (PLAYER_GetSupportFoot() == 1 && isPlayer) {
                    const int leftFootSeg = *reinterpret_cast<const int*>(
                        reinterpret_cast<const uint8_t*>(playerData) + 0x208);
                    cdc::Vector3 footPos = FromVec(instance->matrix[leftFootSeg].col3);
                    PhysicsApplyWeightToBody(weightFlags, instance, pcollide.inst, weight, footPos);
                } else if (PLAYER_GetSupportFoot() == 2 && isPlayer) {
                    const int rightFootSeg = *reinterpret_cast<const int*>(
                        reinterpret_cast<const uint8_t*>(playerData) + 0x218);
                    cdc::Vector3 footPos = FromVec(instance->matrix[rightFootSeg].col3);
                    PhysicsApplyWeightToBody(weightFlags, instance, pcollide.inst, weight, footPos);
                } else {
                    PhysicsApplyWeightToBody(weightFlags, instance, pcollide.inst, weight, pcollide.endPoint);
                }
            }
        }
    }

    // Slope / slip check
    if (!isFarDrop) {
        bool checkSlope = false;
        if (pcollide.type == 3) {
            if (pcollide.prim != nullptr) {
                const uint8_t faceFlags = reinterpret_cast<const uint8_t*>(pcollide.prim)[0x08];
                if ((faceFlags & 0x04) != 0) {
                    checkSlope = true;
                } else if ((faceFlags & 0x20) != 0) {
                    // Explicit non-slope walkable override
                    goto skip_slope_check;
                }
            }
            if (!checkSlope) {
                if (pcollide.worldNormal.z <= gravData->slipSlope && pcollide.worldNormal.z > 0.0f) {
                    checkSlope = true;
                }
            }
        } else if (pcollide.type == 5) {
            if (pcollide.prim != nullptr) {
                const HPrim* hprim = static_cast<const HPrim*>(pcollide.prim);
                const uint8_t boxFlagsHi = reinterpret_cast<const uint8_t*>(hprim->data.hbox)[0x31];
                if ((boxFlagsHi & 0x02) != 0) {
                    checkSlope = true;
                } else if ((boxFlagsHi & 0x04) != 0) {
                    goto skip_slope_check;
                }
            }
            if (!checkSlope) {
                if (pcollide.worldNormal.z <= gravData->slipSlope && pcollide.worldNormal.z > 0.0f) {
                    checkSlope = true;
                }
            }
        } else if ((Mode & 0x20) != 0 && (pcollide.type == 1 || pcollide.type == 10)) {
            if (pcollide.worldNormal.z <= gravData->slipSlope && pcollide.worldNormal.z > 0.0f) {
                checkSlope = true;
            }
        }

        if (checkSlope) {
            if ((Mode & 0x10) != 0) {
                isSteepSlope = true;
            } else if (pcollide.type == 3 || pcollide.type == 5) {
                gravData->inst = pcollide.inst;
                gravData->worldNormal = pcollide.worldNormal;

                const Instance* playerInst = static_cast<const Instance*>(gameTrackerX.playerInstance);
                const int16_t maxSlideAngleDeg = *reinterpret_cast<const int16_t*>(
                    reinterpret_cast<const uint8_t*>(playerInst->data) + 0x2ce);
                const float maxSlideCos = std::cos(static_cast<float>(maxSlideAngleDeg) * 0.017453292f);

                if (PHYSICS_CheckSlopeSlide(&pcollide) != 0 &&
                    pcollide.worldNormal.z <= gravData->slipSlope &&
                    maxSlideCos <= pcollide.worldNormal.z &&
                    pcollide.worldNormal.z < 1.0f) {
                    isSteepSlope = true;
                } else if (pcollide.worldNormal.z < gravData->slipSlope &&
                           maxSlideCos > pcollide.worldNormal.z &&
                           pcollide.worldNormal.z > 0.0f) {
                    isSlopeSlide = true;
                }
            }
        }
    }

skip_slope_check:
    if (pcollide.type == 3) {
        instance->cachedFace = static_cast<IndexedFace*>(pcollide.prim);
        instance->cachedFaceTerrainGroup = pcollide.terrainGroup;
        if ((reinterpret_cast<const uint8_t*>(pcollide.prim)[0x08] & 0x01) != 0) {
            instance->reflectFlag = 1;
        }
    } else {
        instance->cachedFace = nullptr;
        instance->cachedFaceTerrainGroup = nullptr;
    }

    bool stuckToGround = false;
    const bool validHit = (pcollide.type == 3 || pcollide.type == 5 ||
                           ((Mode & 0x20) != 0 && (pcollide.type == 1 || pcollide.type == 10)));

    if (!validHit) {
        if (!isSteepSlope && !isSlopeSlide) {
            if (instance->face != nullptr) {
                instance->oldFace = instance->face;
                instance->face = nullptr;
                instance->faceTerrainGroup = nullptr;
            }
            if ((Mode & 2) != 0) {
                gravData->x = pcollide.endPoint.x - pcollide.startPoint.x;
                gravData->y = pcollide.endPoint.y - pcollide.startPoint.y;
                gravData->z = pcollide.endPoint.z - pcollide.startPoint.z;
                INSTANCE_Post(instance, 0x4000001, reinterpret_cast<int>(gravData));
            }
        }
        PhysicsDecoupleLinkedMove(instance);
    } else {
        if ((Mode & 7) != 0) {
            gravData->x = 0.0f;
            gravData->y = 0.0f;
            gravData->z = pcollide.endPoint.z - instance->position.z;
            gravData->inst = pcollide.inst;
            gravData->worldNormal = pcollide.worldNormal;
        }

        if (!isFarDrop) {
            const bool postEvents = (Mode & 2) != 0;
            if (!isSlopeSlide && !isSteepSlope) {
                if (postEvents) {
                    INSTANCE_Post(instance, 0x4010008, reinterpret_cast<int>(gravData));
                }
            } else {
                if (isSlopeSlide) {
                    if (postEvents) {
                        INSTANCE_Post(instance, 0x4010200, reinterpret_cast<int>(gravData));
                    }
                    retVal = 0x100000;
                }
                if (isSteepSlope) {
                    if (postEvents) {
                        INSTANCE_Post(instance, 0x4010403, reinterpret_cast<int>(gravData));
                    }
                    retVal |= 0x100000;
                }
            }

            bool doLinkedMove = false;
            if (pcollide.type == 5 && pcollide.inst != nullptr &&
                (pcollide.inst->object->oflags & 0x80) != 0 &&
                (Mode & 0x40) == 0) {
                const int topStateID = gPlayerSM->m_pState->state->m_topState->m_stateID;
                if (topStateID != 0x3b && topStateID != 0x3c) {
                    doLinkedMove = true;
                }
            }

            if (doLinkedMove) {
                retVal |= PhysicsCheckLinkedMove(
                    instance,
                    static_cast<Instance*>(pcollide.inst),
                    pcollide.segment,
                    &pcollide.endPoint,
                    Mode);
            } else {
                PhysicsDecoupleLinkedMove(instance);
                if ((Mode & 4) != 0) {
                    if (std::fabs(gravData->x) > 0.1f) {
                        instance->position.x += gravData->x;
                    }
                    if (std::fabs(gravData->y) > 0.1f) {
                        instance->position.y += gravData->y;
                    }
                    if (std::fabs(gravData->z) > 0.1f) {
                        instance->position.z += gravData->z;
                    }
                    stuckToGround = true;
                }
            }

            if (pcollide.type != 1) {
                instance->wNormal = pcollide.worldNormal;
            } else {
                instance->wNormal.x = 0.0f;
                instance->wNormal.y = 0.0f;
                instance->wNormal.z = 1.0f;
                instance->wNormal.w = 0.0f;
            }

            instance->shadowPosition = instance->position;
            instance->iflags |= 0x08000000;

            if (pcollide.type == 3) {
                if (instance->face != static_cast<IndexedFace*>(pcollide.prim)) {
                    instance->oldFace = instance->face;
                    instance->face = static_cast<IndexedFace*>(pcollide.prim);
                }
                instance->faceTerrainGroup = pcollide.terrainGroup;
            } else if (instance->face != nullptr) {
                instance->oldFace = instance->face;
                instance->face = nullptr;
                instance->faceTerrainGroup = nullptr;
            }

            retVal |= 1;
        } else {
            INSTANCE_Post(instance, 0x4010402, reinterpret_cast<int>(gravData));

            if (pcollide.type == 3) {
                if (instance->face != static_cast<IndexedFace*>(pcollide.prim)) {
                    instance->faceTerrainGroup = nullptr;
                    instance->oldFace = instance->face;
                    instance->face = static_cast<IndexedFace*>(pcollide.prim);
                }
            } else if (instance->face != nullptr) {
                instance->faceTerrainGroup = nullptr;
                instance->oldFace = instance->face;
                instance->face = nullptr;
            }

            instance->shadowPosition = pcollide.endPoint;
            instance->iflags |= 0x08000000;
            PhysicsDecoupleLinkedMove(instance);
        }
    }

    // Update fxMaterialMode from surface primitive
    if (pcollide.type == 3) {
        instance->fxMaterialMode = reinterpret_cast<const int8_t*>(pcollide.prim)[0x09];
    } else if (pcollide.prim != nullptr) {
        const HPrim* hprim = static_cast<const HPrim*>(pcollide.prim);
        if (pcollide.type == 5) {
            instance->fxMaterialMode = reinterpret_cast<const int8_t*>(hprim->data.hbox)[0x38];
        } else if (pcollide.type == 1) {
            instance->fxMaterialMode = reinterpret_cast<const int8_t*>(hprim->data.hsphere)[0x14];
        } else if (pcollide.type == 10) {
            instance->fxMaterialMode = reinterpret_cast<const int8_t*>(hprim->data.hcapsule)[0x2c];
        } else {
            instance->fxMaterialMode = -1;
        }
    } else {
        instance->fxMaterialMode = -1;
    }

    if (isPlayer) {
        if (gPlayer->isStuckToGround != stuckToGround) {
            gPlayer->isStuckToGround = stuckToGround;
        }
    }

    return retVal;
}
