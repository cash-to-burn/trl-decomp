#include "hooks_tier3_multibody.h"
#include "detour.h"
#include "log.h"

#include <cmath>
#include <cstdint>
#include <windows.h>

#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/CollisionManager.h"
#include "game/Multibody/src/ContactJoint.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/LineProbe.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Multibody/src/SweepAndPrune.h"

// Direct references to the un-wrapped decompiled implementations for cross-TU
// Tier 3A functions linked via `-Wl,--wrap=...`.
extern "C" {

void __thiscall __real__ZN12ContactJoint3SetEP8BodyImplS1_PK7ContactiRKN3cdc7Vector3Ef(
    ContactJoint* self,
    BodyImpl* b1,
    BodyImpl* b2,
    const Contact* contacts,
    int numContacts,
    const cdc::Vector3& contactNormal,
    float frictionForceScale);

void __thiscall __real__ZNK12ContactJoint15ComputeJacobianEP18ContactJacobianRowPfS2_S2_S2_iPK17ContactStepParams(
    const ContactJoint* self,
    ContactJacobianRow* J,
    float* err,
    float* vel,
    float* lo,
    float* hi,
    int rowIndex,
    const ContactStepParams* params);

void __thiscall __real__ZNK9JointImpl15ComputeJacobianEP18ContactJacobianRowPfS2_S2_S2_iPK11JointParams(
    const JointImpl* self,
    ContactJacobianRow* J,
    float* err,
    float* vel,
    float* lo,
    float* hi,
    int rowIndex,
    const JointParams* params);

bool __thiscall __real__ZN15MultibodySystem19LineProbeGeometriesEP15LineProbeReportRKN3cdc7Vector3ES5_N13SweepAndPrune8TestAxesEPFbP8GeometryPvESA_(
    MultibodySystem* self,
    LineProbeReport* report,
    const cdc::Vector3& start,
    const cdc::Vector3& end,
    SweepAndPrune::TestAxes testAxes,
    bool (*cb)(Geometry*, void*),
    void* clientData);

} // extern "C"

namespace {

// Verified retail prologues from trl.exe:
// 1. Standard 16-byte stack align frame: push ebp; mov ebp, esp; and esp, 0xfffffff0
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
// 2. SweepAndPruneImpl::LineProbeImpl @ 0x00518110: sub esp, 0x4c; push ebp; mov ebp, ecx
const uint8_t kPrologue_SAP_LineProbeImpl[6] = {
    0x83, 0xEC, 0x4C, 0x55, 0x8B, 0xE9
};
// 3. JointImpl::ComputeJacobian @ 0x00514640: movzx eax, BYTE PTR [ecx+0x178]
const uint8_t kPrologue_JointImpl_ComputeJacobian[7] = {
    0x0F, 0xB6, 0x81, 0x78, 0x01, 0x00, 0x00
};

enum Tier3Slot {
    T3_SAP_QueryBoxImpl = 0,
    T3_SAP_LineProbeImpl,
    T3_SAP_MoveBoxImpl,
    T3_CollideGeometryPair,
    T3_CollideGeometryAndMesh,
    T3_CollideMesh,
    T3_CollideGeometryAndGeometries,
    T3_CollideGeometries,
    T3_ContactJoint_Set,
    T3_ContactJoint_ComputeJacobian,
    T3_JointImpl_ComputeJacobian,
    T3_LineProbeNarrowPhase,
    T3_MB_LineProbeGeometries,
    T3_MB_LineProbeMeshes,
    T3_MB_LCPSetup,
    T3_MB_LCPIter,
    T3_MB_TimeStep,
    T3_COUNT
};

InlineDetour g_detours[T3_COUNT];
volatile LONG g_hits[T3_COUNT] = {};
volatile LONG g_timeStepSolvedIslands = 0;
volatile LONG g_sapDupPairWarnings = 0;
volatile LONG g_timeStepNanWarnings = 0;

inline bool IsFiniteVec3(const cdc::Vector3& v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

inline bool IsMilestone(LONG count)
{
    return count == 1000 || count == 100000 || count == 1000000;
}

inline void CheckMilestone(const char* name, LONG hit)
{
    if (IsMilestone(hit)) {
        HookLog("MILESTONE [%s]: %ld hits", name, static_cast<long>(hit));
    }
}

// ===========================================================================
// 1. SweepAndPruneImpl::QueryBoxImpl @ 0x00517F90 (__thiscall)
// ===========================================================================
int __thiscall Hook_SAP_QueryBoxImpl(
    SweepAndPruneImpl* self,
    const cdc::Vector3& lo,
    const cdc::Vector3& hi,
    void** results,
    int maxResults)
{
    const int ret = self->QueryBoxImpl(lo, hi, results, maxResults);
    const LONG hit = InterlockedIncrement(&g_hits[T3_SAP_QueryBoxImpl]);
    if (hit == 1) {
        HookLog("FIRST HIT [SAP::QueryBoxImpl (__thiscall)] lo=(%.2f,%.2f,%.2f) hi=(%.2f,%.2f,%.2f) max=%d -> %d",
                lo.x, lo.y, lo.z, hi.x, hi.y, hi.z, maxResults, ret);
    } else {
        CheckMilestone("SAP::QueryBoxImpl", hit);
    }
    return ret;
}

// ===========================================================================
// 2. SweepAndPruneImpl::LineProbeImpl @ 0x00518110 (__thiscall)
// ===========================================================================
void* __thiscall Hook_SAP_LineProbeImpl(
    SweepAndPruneImpl* self,
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    unsigned int axisMask,
    SweepAndPrune::LineProbeCallback cb,
    void* userData)
{
    void* ret = self->LineProbeImpl(t, normal, start, dir, axisMask, cb, userData);
    const LONG hit = InterlockedIncrement(&g_hits[T3_SAP_LineProbeImpl]);
    if (hit == 1) {
        HookLog("FIRST HIT [SAP::LineProbeImpl (__thiscall)] start=(%.2f,%.2f,%.2f) mask=0x%X -> %s (t=%.4f)",
                start.x, start.y, start.z, axisMask, ret ? "HIT" : "MISS", t ? *t : -1.0f);
    } else {
        CheckMilestone("SAP::LineProbeImpl", hit);
    }
    return ret;
}

// ===========================================================================
// 3. SweepAndPruneImpl::MoveBoxImpl @ 0x00518870 (__thiscall)
// ===========================================================================
void __thiscall Hook_SAP_MoveBoxImpl(
    SweepAndPruneImpl* self,
    SAPBox* box,
    const cdc::Vector3& lo,
    const cdc::Vector3& hi)
{
    self->MoveBoxImpl(box, lo, hi);

    // Lightweight diagnostic: detect if diagonal overlap entry produces duplicate
    // BoxPair entries in box->pairList (read-only check, rate-limited).
    if (box != nullptr && box->pairList != nullptr && box->pairList->next != nullptr) {
        const SAPBox* seen[16];
        int count = 0;
        bool dup = false;
        for (const BoxPair* p = box->pairList; p != nullptr && count < 16; p = p->next) {
            for (int i = 0; i < count; ++i) {
                if (seen[i] == p->otherBox) {
                    dup = true;
                    break;
                }
            }
            if (dup) {
                break;
            }
            seen[count++] = p->otherBox;
        }
        if (dup) {
            const LONG w = InterlockedIncrement(&g_sapDupPairWarnings);
            if (w <= 5 || w == 100 || w == 1000) {
                HookLog("DIAG #%ld [SAP::MoveBoxImpl] duplicate BoxPair in pairList (np=%d/%d)",
                        static_cast<long>(w), self->np, self->maxp * 2);
            }
        }
    }

    const LONG hit = InterlockedIncrement(&g_hits[T3_SAP_MoveBoxImpl]);
    if (hit == 1) {
        HookLog("FIRST HIT [SAP::MoveBoxImpl (__thiscall)] box=%p lo=(%.2f,%.2f,%.2f) hi=(%.2f,%.2f,%.2f) (nb=%d np=%d)",
                static_cast<void*>(box), lo.x, lo.y, lo.z, hi.x, hi.y, hi.z, self->nb, self->np);
    } else {
        CheckMilestone("SAP::MoveBoxImpl", hit);
    }
}

// ===========================================================================
// 4. CollideGeometryPair @ 0x00505CE0 (__cdecl)
// ===========================================================================
unsigned int __cdecl Hook_CollideGeometryPair(
    Contact* contacts,
    unsigned int maxContacts,
    const GeometryImpl* g1,
    const GeometryImpl* g2)
{
    const unsigned int ret = ::CollideGeometryPair(contacts, maxContacts, g1, g2);
    const LONG hit = InterlockedIncrement(&g_hits[T3_CollideGeometryPair]);
    if (hit == 1) {
        HookLog("FIRST HIT [CollideGeometryPair] types=(%d,%d) max=%u -> %u",
                g1 ? static_cast<int>(g1->type) : -1,
                g2 ? static_cast<int>(g2->type) : -1,
                maxContacts, ret);
    } else {
        CheckMilestone("CollideGeometryPair", hit);
    }
    return ret;
}

// ===========================================================================
// 5. CollideGeometryAndMesh @ 0x00506210 (__cdecl)
// ===========================================================================
int __cdecl Hook_CollideGeometryAndMesh(
    Contact* contacts,
    int maxContacts,
    const MultibodySystemImpl* system,
    const GeometryImpl* geom)
{
    const int ret = ::CollideGeometryAndMesh(contacts, maxContacts, system, geom);
    const LONG hit = InterlockedIncrement(&g_hits[T3_CollideGeometryAndMesh]);
    if (hit == 1) {
        HookLog("FIRST HIT [CollideGeometryAndMesh] geomType=%d max=%d -> %d",
                geom ? static_cast<int>(geom->type) : -1, maxContacts, ret);
    } else {
        CheckMilestone("CollideGeometryAndMesh", hit);
    }
    return ret;
}

// ===========================================================================
// 6. CollideMesh @ 0x005067F0 (__cdecl)
// ===========================================================================
void __cdecl Hook_CollideMesh(MultibodySystemImpl* system)
{
    const int ncBefore = system ? system->nc : 0;
    ::CollideMesh(system);
    const int ncAfter = system ? system->nc : 0;

    const LONG hit = InterlockedIncrement(&g_hits[T3_CollideMesh]);
    if (hit == 1) {
        HookLog("FIRST HIT [CollideMesh] nb=%d ng=%d nc=%d->%d",
                system ? system->nb : -1,
                system ? system->ng : -1,
                ncBefore, ncAfter);
    } else {
        CheckMilestone("CollideMesh", hit);
    }
}

// ===========================================================================
// 7. CollideGeometryAndGeometries @ 0x00507110 (__cdecl)
// ===========================================================================
int __cdecl Hook_CollideGeometryAndGeometries(
    Contact* contacts,
    int maxContacts,
    const MultibodySystemImpl* system,
    GeometryImpl* geom)
{
    const int ret = ::CollideGeometryAndGeometries(contacts, maxContacts, system, geom);
    const LONG hit = InterlockedIncrement(&g_hits[T3_CollideGeometryAndGeometries]);
    if (hit == 1) {
        HookLog("FIRST HIT [CollideGeometryAndGeometries] geomType=%d max=%d -> %d",
                geom ? static_cast<int>(geom->type) : -1, maxContacts, ret);
    } else {
        CheckMilestone("CollideGeometryAndGeometries", hit);
    }
    return ret;
}

// ===========================================================================
// 8. CollideGeometries @ 0x00507330 (__cdecl)
// ===========================================================================
void __cdecl Hook_CollideGeometries(MultibodySystemImpl* system)
{
    const int ncBefore = system ? system->nc : 0;
    ::CollideGeometries(system);
    const int ncAfter = system ? system->nc : 0;

    const LONG hit = InterlockedIncrement(&g_hits[T3_CollideGeometries]);
    if (hit == 1) {
        HookLog("FIRST HIT [CollideGeometries] nb=%d ng=%d nc=%d->%d",
                system ? system->nb : -1,
                system ? system->ng : -1,
                ncBefore, ncAfter);
    } else {
        CheckMilestone("CollideGeometries", hit);
    }
}

// ===========================================================================
// 9. ContactJoint::Set @ 0x00507A50 (__thiscall)
// ===========================================================================
void __thiscall Hook_ContactJoint_Set(
    ContactJoint* self,
    BodyImpl* b1,
    BodyImpl* b2,
    const Contact* contacts,
    int numContacts,
    const cdc::Vector3& contactNormal,
    float frictionForceScale)
{
    __real__ZN12ContactJoint3SetEP8BodyImplS1_PK7ContactiRKN3cdc7Vector3Ef(
        self, b1, b2, contacts, numContacts, contactNormal, frictionForceScale);

    const LONG hit = InterlockedIncrement(&g_hits[T3_ContactJoint_Set]);
    if (hit == 1) {
        HookLog("FIRST HIT [ContactJoint::Set (__thiscall)] b1=%p b2=%p numContacts=%d n=(%.3f,%.3f,%.3f) mu=%.3f -> numRows=%u",
                static_cast<void*>(b1), static_cast<void*>(b2), numContacts,
                contactNormal.x, contactNormal.y, contactNormal.z,
                frictionForceScale, static_cast<unsigned>(self->numRows));
    } else {
        CheckMilestone("ContactJoint::Set", hit);
    }
}

// ===========================================================================
// 10. ContactJoint::ComputeJacobian @ 0x00508030 (__thiscall)
// ===========================================================================
void __thiscall Hook_ContactJoint_ComputeJacobian(
    const ContactJoint* self,
    ContactJacobianRow* J,
    float* err,
    float* vel,
    float* lo,
    float* hi,
    int rowIndex,
    const ContactStepParams* params)
{
    __real__ZNK12ContactJoint15ComputeJacobianEP18ContactJacobianRowPfS2_S2_S2_iPK17ContactStepParams(
        self, J, err, vel, lo, hi, rowIndex, params);

    const LONG hit = InterlockedIncrement(&g_hits[T3_ContactJoint_ComputeJacobian]);
    if (hit == 1) {
        HookLog("FIRST HIT [ContactJoint::ComputeJacobian (__thiscall)] rows=%u flags=0x%02X rowIndex=%d",
                static_cast<unsigned>(self->numRows), static_cast<unsigned>(self->flags), rowIndex);
    } else {
        CheckMilestone("ContactJoint::ComputeJacobian", hit);
    }
}

// ===========================================================================
// 11. JointImpl::ComputeJacobian @ 0x00514640 (__thiscall)
// ===========================================================================
void __thiscall Hook_JointImpl_ComputeJacobian(
    const JointImpl* self,
    ContactJacobianRow* J,
    float* err,
    float* vel,
    float* lo,
    float* hi,
    int rowIndex,
    const JointParams* params)
{
    __real__ZNK9JointImpl15ComputeJacobianEP18ContactJacobianRowPfS2_S2_S2_iPK11JointParams(
        self, J, err, vel, lo, hi, rowIndex, params);

    const LONG hit = InterlockedIncrement(&g_hits[T3_JointImpl_ComputeJacobian]);
    if (hit == 1) {
        HookLog("FIRST HIT [JointImpl::ComputeJacobian (__thiscall)] type=%u numRows=%u rowIndex=%d",
                static_cast<unsigned>(self->type), static_cast<unsigned>(self->numRows), rowIndex);
    } else {
        CheckMilestone("JointImpl::ComputeJacobian", hit);
    }
}

// ===========================================================================
// 12. LineProbeNarrowPhase @ 0x00514B20 (__cdecl)
// ===========================================================================
bool __cdecl Hook_LineProbeNarrowPhase(
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    void* geomVoid,
    void* userData)
{
    const bool ret = ::LineProbeNarrowPhase(t, normal, start, dir, geomVoid, userData);
    const LONG hit = InterlockedIncrement(&g_hits[T3_LineProbeNarrowPhase]);
    if (hit == 1) {
        const GeometryImpl* geom = static_cast<const GeometryImpl*>(geomVoid);
        HookLog("FIRST HIT [LineProbeNarrowPhase] geomType=%d -> %s (t=%.4f)",
                geom ? static_cast<int>(geom->type) : -1, ret ? "HIT" : "MISS", t ? *t : -1.0f);
    } else {
        CheckMilestone("LineProbeNarrowPhase", hit);
    }
    return ret;
}

// ===========================================================================
// 13. MultibodySystem::LineProbeGeometries @ 0x00514DB0 (__thiscall)
// ===========================================================================
bool __thiscall Hook_MB_LineProbeGeometries(
    MultibodySystem* self,
    LineProbeReport* report,
    const cdc::Vector3& start,
    const cdc::Vector3& end,
    SweepAndPrune::TestAxes testAxes,
    bool (*cb)(Geometry*, void*),
    void* clientData)
{
    const bool ret = __real__ZN15MultibodySystem19LineProbeGeometriesEP15LineProbeReportRKN3cdc7Vector3ES5_N13SweepAndPrune8TestAxesEPFbP8GeometryPvESA_(
        self, report, start, end, testAxes, cb, clientData);

    const LONG hit = InterlockedIncrement(&g_hits[T3_MB_LineProbeGeometries]);
    if (hit == 1) {
        HookLog("FIRST HIT [MB::LineProbeGeometries (__thiscall)] start=(%.2f,%.2f,%.2f) axes=0x%X -> %s",
                start.x, start.y, start.z, static_cast<unsigned>(testAxes), ret ? "HIT" : "MISS");
    } else {
        CheckMilestone("MB::LineProbeGeometries", hit);
    }
    return ret;
}

// ===========================================================================
// 14. MultibodySystem::LineProbeMeshes @ 0x00514EB0 (__thiscall)
// ===========================================================================
bool __thiscall Hook_MB_LineProbeMeshes(
    MultibodySystem* self,
    LineProbeReport* report,
    const cdc::Vector3& start,
    const cdc::Vector3& end,
    bool (*nearMeshFcn)(Mesh*, void*),
    void* userData,
    unsigned char flags)
{
    const bool ret = self->LineProbeMeshes(report, start, end, nearMeshFcn, userData, flags);
    const LONG hit = InterlockedIncrement(&g_hits[T3_MB_LineProbeMeshes]);
    if (hit == 1) {
        HookLog("FIRST HIT [MB::LineProbeMeshes (__thiscall)] start=(%.2f,%.2f,%.2f) flags=0x%02X -> %s",
                start.x, start.y, start.z, static_cast<unsigned>(flags), ret ? "HIT" : "MISS");
    } else {
        CheckMilestone("MB::LineProbeMeshes", hit);
    }
    return ret;
}

// ===========================================================================
// 15. MultibodySystemImpl::LCPSetup @ 0x00519CB0 (__thiscall)
// ===========================================================================
void __thiscall Hook_MB_LCPSetup(
    MultibodySystemImpl* self,
    int numRows,
    int numBodies,
    float invDt)
{
    self->LCPSetup(numRows, numBodies, invDt);
    const LONG hit = InterlockedIncrement(&g_hits[T3_MB_LCPSetup]);
    if (hit == 1) {
        HookLog("FIRST HIT [MB::LCPSetup (__thiscall)] rows=%d bodies=%d invDt=%.4f",
                numRows, numBodies, invDt);
    } else {
        CheckMilestone("MB::LCPSetup", hit);
    }
}

// ===========================================================================
// 16. MultibodySystemImpl::LCPIter @ 0x0051A310 (__thiscall)
// ===========================================================================
void __thiscall Hook_MB_LCPIter(
    MultibodySystemImpl* self,
    int numRows,
    int numBodies,
    int iterations)
{
    self->LCPIter(numRows, numBodies, iterations);
    const LONG hit = InterlockedIncrement(&g_hits[T3_MB_LCPIter]);
    if (hit == 1) {
        HookLog("FIRST HIT [MB::LCPIter (__thiscall)] rows=%d bodies=%d iters=%d",
                numRows, numBodies, iterations);
    } else {
        CheckMilestone("MB::LCPIter", hit);
    }
}

// ===========================================================================
// 17. MultibodySystemImpl::TimeStep @ 0x0051A5A0 (__thiscall)
// ===========================================================================
void __thiscall Hook_MB_TimeStep(
    MultibodySystemImpl* self,
    int numBodies,
    int numJoints,
    int numContacts,
    float dt,
    int unused)
{
    self->TimeStep(numBodies, numJoints, numContacts, dt, unused);

    if (numJoints > 0 || numContacts > 0) {
        InterlockedIncrement(&g_timeStepSolvedIslands);
    }

    if (self != nullptr && self->bodies != nullptr) {
        for (int i = 0; i < numBodies; ++i) {
            const BodyImpl* b = self->bodies[i];
            if (b != nullptr && (!IsFiniteVec3(b->x) || !IsFiniteVec3(b->v) || !IsFiniteVec3(b->omega))) {
                const LONG w = InterlockedIncrement(&g_timeStepNanWarnings);
                if (w <= 5 || w == 100 || w == 1000) {
                    HookLog("DIAG #%ld [MB::TimeStep] non-finite body[%d] '%.31s' nb=%d nj=%d nc=%d dt=%.5f x=(%.2f,%.2f,%.2f) v=(%.2f,%.2f,%.2f) w=(%.2f,%.2f,%.2f)",
                            static_cast<long>(w), i, (b->name[0] != '\0') ? b->name : "<unnamed>",
                            numBodies, numJoints, numContacts, dt,
                            b->x.x, b->x.y, b->x.z, b->v.x, b->v.y, b->v.z,
                            b->omega.x, b->omega.y, b->omega.z);
                    if (self->joints != nullptr) {
                        for (int j = 0; j < numJoints && j < 4; ++j) {
                            const JointImpl* jnt = self->joints[j];
                            if (jnt != nullptr) {
                                HookLog("  joint[%d]: type=%u flags=0x%04X rows=%u stepIters=%u",
                                        j, static_cast<unsigned>(jnt->type), jnt->flags,
                                        static_cast<unsigned>(jnt->numRows),
                                        static_cast<unsigned>(jnt->stepIterations));
                            }
                        }
                    }
                }
                break;
            }
        }
    }

    const LONG hit = InterlockedIncrement(&g_hits[T3_MB_TimeStep]);
    if (hit == 1) {
        HookLog("FIRST HIT [MB::TimeStep (__thiscall)] nb=%d nj=%d nc=%d dt=%.5f",
                numBodies, numJoints, numContacts, dt);
    } else {
        CheckMilestone("MB::TimeStep", hit);
    }
}

} // namespace

// Linker `--wrap` shims so cross-TU calls inside our compiled Tier 3A Multibody TUs
// also increment Tier 3A hit counts and log FIRST HIT / milestones cleanly.
extern "C" {

void __thiscall __wrap__ZN12ContactJoint3SetEP8BodyImplS1_PK7ContactiRKN3cdc7Vector3Ef(
    ContactJoint* self,
    BodyImpl* b1,
    BodyImpl* b2,
    const Contact* contacts,
    int numContacts,
    const cdc::Vector3& contactNormal,
    float frictionForceScale)
{
    Hook_ContactJoint_Set(self, b1, b2, contacts, numContacts, contactNormal, frictionForceScale);
}

void __thiscall __wrap__ZNK12ContactJoint15ComputeJacobianEP18ContactJacobianRowPfS2_S2_S2_iPK17ContactStepParams(
    const ContactJoint* self,
    ContactJacobianRow* J,
    float* err,
    float* vel,
    float* lo,
    float* hi,
    int rowIndex,
    const ContactStepParams* params)
{
    Hook_ContactJoint_ComputeJacobian(self, J, err, vel, lo, hi, rowIndex, params);
}

void __thiscall __wrap__ZNK9JointImpl15ComputeJacobianEP18ContactJacobianRowPfS2_S2_S2_iPK11JointParams(
    const JointImpl* self,
    ContactJacobianRow* J,
    float* err,
    float* vel,
    float* lo,
    float* hi,
    int rowIndex,
    const JointParams* params)
{
    Hook_JointImpl_ComputeJacobian(self, J, err, vel, lo, hi, rowIndex, params);
}

void __thiscall __wrap__ZN13SweepAndPrune7MoveBoxEP6SAPBoxRKN3cdc7Vector3ES5_(
    SweepAndPrune* self,
    SAPBox* box,
    const cdc::Vector3& lo,
    const cdc::Vector3& hi)
{
    Hook_SAP_MoveBoxImpl(static_cast<SweepAndPruneImpl*>(self), box, lo, hi);
}

int __thiscall __wrap__ZN13SweepAndPrune8QueryBoxERKN3cdc7Vector3ES3_PPvi(
    SweepAndPrune* self,
    const cdc::Vector3& lo,
    const cdc::Vector3& hi,
    void** results,
    int maxResults)
{
    return Hook_SAP_QueryBoxImpl(static_cast<SweepAndPruneImpl*>(self), lo, hi, results, maxResults);
}

void* __thiscall __wrap__ZN13SweepAndPrune9LineProbeEPfPN3cdc7Vector3ERKS2_S5_jPFbS0_S3_S5_S5_PvS6_ES6_(
    SweepAndPrune* self,
    float* t,
    cdc::Vector3* normal,
    const cdc::Vector3& start,
    const cdc::Vector3& dir,
    unsigned int axisMask,
    SweepAndPrune::LineProbeCallback cb,
    void* userData)
{
    return Hook_SAP_LineProbeImpl(static_cast<SweepAndPruneImpl*>(self), t, normal, start, dir, axisMask, cb, userData);
}

bool __thiscall __wrap__ZN15MultibodySystem19LineProbeGeometriesEP15LineProbeReportRKN3cdc7Vector3ES5_N13SweepAndPrune8TestAxesEPFbP8GeometryPvESA_(
    MultibodySystem* self,
    LineProbeReport* report,
    const cdc::Vector3& start,
    const cdc::Vector3& end,
    SweepAndPrune::TestAxes testAxes,
    bool (*cb)(Geometry*, void*),
    void* clientData)
{
    return Hook_MB_LineProbeGeometries(self, report, start, end, testAxes, cb, clientData);
}

} // extern "C"

void HooksTier3_Install()
{
    HookLog("--- Installing Tier 3A Multibody Solver & Broadphase Hooks ---");

    struct HookSpec {
        Tier3Slot slot;
        const char* name;
        uintptr_t va;
        void* func;
        const uint8_t* prologue;
        size_t prologueLen;
    };

    const HookSpec specs[T3_COUNT] = {
        { T3_SAP_QueryBoxImpl,             "SAP::QueryBoxImpl",             0x00517F90, reinterpret_cast<void*>(&Hook_SAP_QueryBoxImpl),             kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_SAP_LineProbeImpl,            "SAP::LineProbeImpl",            0x00518110, reinterpret_cast<void*>(&Hook_SAP_LineProbeImpl),            kPrologue_SAP_LineProbeImpl,         sizeof(kPrologue_SAP_LineProbeImpl) },
        { T3_SAP_MoveBoxImpl,              "SAP::MoveBoxImpl",              0x00518870, reinterpret_cast<void*>(&Hook_SAP_MoveBoxImpl),              kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_CollideGeometryPair,          "CollideGeometryPair",           0x00505CE0, reinterpret_cast<void*>(&Hook_CollideGeometryPair),          kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_CollideGeometryAndMesh,       "CollideGeometryAndMesh",        0x00506210, reinterpret_cast<void*>(&Hook_CollideGeometryAndMesh),       kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_CollideMesh,                  "CollideMesh",                   0x005067F0, reinterpret_cast<void*>(&Hook_CollideMesh),                  kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_CollideGeometryAndGeometries, "CollideGeometryAndGeometries",  0x00507110, reinterpret_cast<void*>(&Hook_CollideGeometryAndGeometries), kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_CollideGeometries,            "CollideGeometries",             0x00507330, reinterpret_cast<void*>(&Hook_CollideGeometries),            kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_ContactJoint_Set,             "ContactJoint::Set",             0x00507A50, reinterpret_cast<void*>(&Hook_ContactJoint_Set),             kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_ContactJoint_ComputeJacobian, "ContactJoint::ComputeJacobian", 0x00508030, reinterpret_cast<void*>(&Hook_ContactJoint_ComputeJacobian), kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_JointImpl_ComputeJacobian,    "JointImpl::ComputeJacobian",    0x00514640, reinterpret_cast<void*>(&Hook_JointImpl_ComputeJacobian),    kPrologue_JointImpl_ComputeJacobian, sizeof(kPrologue_JointImpl_ComputeJacobian) },
        { T3_LineProbeNarrowPhase,         "LineProbeNarrowPhase",          0x00514B20, reinterpret_cast<void*>(&Hook_LineProbeNarrowPhase),         kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_MB_LineProbeGeometries,       "MB::LineProbeGeometries",       0x00514DB0, reinterpret_cast<void*>(&Hook_MB_LineProbeGeometries),       kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_MB_LineProbeMeshes,           "MB::LineProbeMeshes",           0x00514EB0, reinterpret_cast<void*>(&Hook_MB_LineProbeMeshes),           kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_MB_LCPSetup,                  "MB::LCPSetup",                  0x00519CB0, reinterpret_cast<void*>(&Hook_MB_LCPSetup),                  kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_MB_LCPIter,                   "MB::LCPIter",                   0x0051A310, reinterpret_cast<void*>(&Hook_MB_LCPIter),                   kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
        { T3_MB_TimeStep,                  "MB::TimeStep",                  0x0051A5A0, reinterpret_cast<void*>(&Hook_MB_TimeStep),                  kPrologue_FrameAlign16,              sizeof(kPrologue_FrameAlign16) },
    };

    int active = 0;
    for (int i = 0; i < T3_COUNT; ++i) {
        if (Detour_Install(&g_detours[specs[i].slot], specs[i].name, specs[i].va, specs[i].func,
                           specs[i].prologue, specs[i].prologueLen)) {
            ++active;
        }
    }
    HookLog("--- Tier 3A Hook Install Complete: %d / %d active ---", active, static_cast<int>(T3_COUNT));
}

void HooksTier3_Remove()
{
    for (int i = 0; i < T3_COUNT; ++i) {
        Detour_Remove(&g_detours[i]);
    }
}

void HooksTier3_LogSummary()
{
    HookLog("=== Tier 3A Multibody Solver & Broadphase Summary ===");
    for (int i = 0; i < T3_COUNT; ++i) {
        HookLog("  %-32s @ 0x%08lX [%s]: %8ld hits",
                g_detours[i].name ? g_detours[i].name : "(uninit)",
                static_cast<unsigned long>(g_detours[i].targetVA),
                g_detours[i].installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(g_hits[i]));
    }
    HookLog("  (Note: MB::TimeStep executed in-DLL LCPSetup/LCPIter on %ld constrained islands; "
            "SAP::MoveBoxImpl dup-pair warnings=%ld; MB::TimeStep non-finite warnings=%ld)",
            static_cast<long>(g_timeStepSolvedIslands),
            static_cast<long>(g_sapDupPairWarnings),
            static_cast<long>(g_timeStepNanWarnings));
}
