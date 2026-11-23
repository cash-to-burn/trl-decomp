#include "cdc/runtime/cdcCine/CineController.h"
#include "cdc/runtime/cdcCine/CineCommand.h"
#include "game/CDCCine.h"
#include "game/GameCineCommand.h"
#include "game/GameCineEntity.h"
#include "game/ResidentCinematic.h"
#include "game/instance.h"
#include <cmath>
#include <cstring>

namespace cdc {

Matrix CineController::s_defaultOriginMat = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
};                                              // 0x0115f990
CineController* CineController::s_pInstance = nullptr; // 0x0115f9d8

template <>
SList<CineDataInstance*>::Node* SList<CineDataInstance*>::s_end = nullptr; // 0x01035560

template <typename NodeT>
static int FindLastNodeBeforeTime(const Array<NodeT*>& nodes, float time)
{
    const int count = static_cast<int>(nodes.size);
    if (count <= 2) {
        return 0;
    }
    for (int i = 1; i < count; ++i) {
        if (time <= nodes[i]->m_time) {
            return i - 1;
        }
    }
    return count - 2;
}

static int FindLastTimeCommandPairBeforeTime(const Array<ConstTimeCommandPair>& pairs, float time)
{
    const int count = static_cast<int>(pairs.size);
    if (count <= 2) {
        return 0;
    }
    for (int i = 1; i < count; ++i) {
        if (time <= pairs[i].m_time) {
            return i - 1;
        }
    }
    return count - 2;
}

// 0x005e0500 (PDB: 0x005e3230 / ?CalcRotForVelAndRoll@cdc@@YA?AVEuler@1@ABVVector3@1@M@Z)
Euler CalcRotForVelAndRoll(const Vector3& vel, float roll)
{
    Euler rot;
    const float horizLen = std::sqrt(vel.x * vel.x + vel.y * vel.y);
    if (horizLen <= 0.0f) {
        rot.SetZero();
    } else {
        rot.x = std::atan2(vel.z, horizLen);
        rot.y = roll;
        rot.z = -std::atan2(vel.x, vel.y);
        rot.w = 0.0f;
    }
    return rot;
}

// 0x005e05c0 (PDB: 0x005e32f0 / ?AdvanceAnimToTimeWithinSegment@cdc@@YAXPAVCineThreeDSplineInstance@1@MMPAVCineDataInstance@1@@Z)
void AdvanceAnimToTimeWithinSegment(
    CineThreeDSplineInstance* pSplineInst,
    float t0,
    float t1,
    CineDataInstance* /*pCineDataInst*/)
{
    if (pSplineInst == nullptr) {
        return;
    }
    CineEntity* pEntity = pSplineInst->GetEntity();
    if (pEntity == nullptr || t1 <= t0) {
        return;
    }
    if (pEntity->GetAnimInst() == nullptr) {
        return;
    }

    float remaining = t1 - t0;
    uint8_t animFlag = 0;
    for (int iter = 0; remaining > 0.0f && iter <= 100; ++iter) {
        CineEntity* pEnt = pSplineInst->GetEntity();
        pEnt->UpdateAnimState(&remaining, reinterpret_cast<AnimMotion*>(&animFlag), pEnt);
    }
}

// 0x005e0660 (PDB: 0x005e3390 / ?GetEditCineTime@CineController@cdc@@QBEMXZ)
float CineController::GetEditCineTime() const
{
    if (m_pBlockingCineDataInstance != nullptr) {
        return m_pBlockingCineDataInstance->m_curTime;
    }
    return 0.0f;
}

void CineController::SetEditCineTime(float time)
{
    if (m_pBlockingCineDataInstance != nullptr) {
        SetTime(m_pBlockingCineDataInstance, time, true, false);
    }
}

// 0x005e0710 (PDB: 0x005e3440 / ?ExpireIntervalList@CineController@cdc@@AAEXXZ)
void CineController::ExpireIntervalList()
{
    RCPtr<CineActionInterval> cur = m_ptrFirstInterval;
    while (cur != nullptr) {
        RCPtr<CineActionInterval> next = cur->m_ptrListNext;
        cur->m_ptrListNext = nullptr;
        cur = next;
    }
    m_ptrFirstInterval = nullptr;
    m_ptrLastInterval = nullptr;
}

// 0x005e0790 (PDB: 0x005e34c0 / ?UpdateIntervalListForTimeChange@CineController@cdc@@AAEXMM@Z)
void CineController::UpdateIntervalListForTimeChange(float t0, float t1)
{
    RCPtr<CineActionInterval> prev(nullptr);
    RCPtr<CineActionInterval> cur = m_ptrFirstInterval;
    while (cur != nullptr) {
        bool keep = false;
        const float i0 = cur->m_time0;
        const float i1 = cur->m_time1;
        if (t0 <= t1) {
            if (t1 >= i0 && t0 <= i1) {
                if (t0 <= i0) {
                    cur->EnterTime(i0);
                }
                if (t1 >= i1) {
                    cur->LeaveTime(i1);
                } else {
                    cur->Update(t1);
                    keep = true;
                }
            }
        } else {
            if (t1 <= i1 && t0 >= i0) {
                if (t0 >= i1) {
                    cur->EnterTime(i1);
                }
                if (t1 <= i0) {
                    cur->LeaveTime(i0);
                } else {
                    cur->Update(t1);
                    keep = true;
                }
            }
        }

        RCPtr<CineActionInterval> next = cur->m_ptrListNext;
        if (keep || i1 < i0) {
            prev = cur;
        } else {
            if (prev != nullptr) {
                prev->m_ptrListNext = next;
            } else {
                m_ptrFirstInterval = next;
            }
            cur->m_ptrListNext = nullptr;
        }
        cur = next;
    }
    m_ptrLastInterval = prev;
}

void CineController::AddActionInterval(CineActionInterval* pInterval)
{
    if (pInterval == nullptr) {
        return;
    }
    pInterval->m_ptrListNext = nullptr;
    if (m_ptrLastInterval != nullptr) {
        m_ptrLastInterval->m_ptrListNext = pInterval;
    } else {
        m_ptrFirstInterval = pInterval;
    }
    m_ptrLastInterval = pInterval;
}

// 0x005e0a90 (PDB: 0x005e37c0 / ?GetSplinePosAndVel@cdc@@YAXPBVCineThreeDSpline@1@MPAVVector3@1@1PBVMatrix@1@@Z)
void GetSplinePosAndVel(
    const CineThreeDSpline* pSpline,
    float time,
    Vector3* pPos,
    Vector3* pVel,
    const Matrix* pOriginMat)
{
    const Array<CineThreeDNode*>& pts = pSpline->GetPoints();
    const uint32_t count = pts.size;
    if (count == 0) {
        Vector3 zero = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        *pPos = (pOriginMat != nullptr) ? (*pOriginMat * zero) : zero;
        if (pVel != nullptr) {
            *pVel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        }
        return;
    }
    if (count == 1) {
        const Vector3& nodePos = pts[0]->GetNodePos();
        *pPos = (pOriginMat != nullptr) ? (*pOriginMat * nodePos) : nodePos;
        if (pVel != nullptr) {
            Vector3 rawVel = Vector3::Make(
                pts[0]->GetControlPos().x - nodePos.x,
                pts[0]->GetControlPos().y - nodePos.y,
                pts[0]->GetControlPos().z - nodePos.z,
                0.0f);
            *pVel = (pOriginMat != nullptr) ? Mul3x3(*pOriginMat, rawVel) : rawVel;
        }
        return;
    }

    const int idx = FindLastNodeBeforeTime(pts, time);
    Vector3 pos = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    Vector3 vel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    GetPosAndVelOnSplineSegment(pts[idx], pts[idx + 1], time, pos, vel);
    *pPos = (pOriginMat != nullptr) ? (*pOriginMat * pos) : pos;
    if (pVel != nullptr) {
        *pVel = (pOriginMat != nullptr) ? Mul3x3(*pOriginMat, vel) : vel;
    }
}

// 0x005e0be0 (PDB: 0x005e3910 / ?GetOneAxisXAndV@cdc@@YAXABV?$Array@PAVOneAxisNode@cdc@@@1@MPAM1@Z)
void GetOneAxisXAndV(const Array<OneAxisNode*>& nodes, float time, float* pX, float* pV)
{
    const uint32_t count = nodes.size;
    if (count == 0) {
        *pX = 0.0f;
        if (pV != nullptr) {
            *pV = 0.0f;
        }
        return;
    }
    if (count == 1) {
        *pX = nodes[0]->GetX();
        if (pV != nullptr) {
            *pV = 0.0f;
        }
        return;
    }

    const int idx = FindLastNodeBeforeTime(nodes, time);
    float x = 0.0f;
    float v = 0.0f;
    GetOneAxisXAndVOnSplineSegment(nodes[idx], nodes[idx + 1], time, x, v);
    *pX = x;
    if (pV != nullptr) {
        *pV = v;
    }
}

// 0x005e0cb0 (PDB: 0x005e39e0 / ?GetThreeAxisXAndV@cdc@@YAXABV?$Array@PAVCineThreeDNode@cdc@@@1@MPAVVector3@1@1@Z)
void GetThreeAxisXAndV(const Array<CineThreeDNode*>& nodes, float time, Vector3* pX, Vector3* pV)
{
    const uint32_t count = nodes.size;
    if (count == 0) {
        *pX = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        if (pV != nullptr) {
            *pV = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        }
        return;
    }
    if (count == 1) {
        *pX = nodes[0]->GetNodePos();
        if (pV != nullptr) {
            *pV = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        }
        return;
    }

    const int idx = FindLastNodeBeforeTime(nodes, time);
    Vector3 x = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    Vector3 v = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    GetPosAndVelOnSplineSegment(nodes[idx], nodes[idx + 1], time, x, v);
    *pX = x;
    if (pV != nullptr) {
        *pV = v;
    }
}

// 0x005e0e10 (PDB: 0x005e3b40 / ?SetFOV@CineController@cdc@@AAEXPAVCineDataInstance@2@@Z)
void CineController::SetFOV(CineDataInstance* pCineDataInst)
{
    if (pCineDataInst == nullptr) {
        return;
    }
    const Array<CineSplineInstance*>& splines = pCineDataInst->GetSplines();
    float fov = CineCamera::kDefaultFOV;
    for (uint32_t i = 0; i < splines.size; ++i) {
        if (FOVSpline* pFOVSpline = splines[i]->GetSpline()->AsFOVSpline()) {
            float unusedVel = 0.0f;
            GetOneAxisXAndV(pFOVSpline->GetNodes(), pCineDataInst->m_curTime, &fov, &unusedVel);
            break;
        }
    }
    m_cineCamera.SetFOV(fov);
}

// 0x005e0e80 (PDB: 0x005e3bb0 / ??0CineController@cdc@@QAE@XZ)
CineController::CineController()
    : m_blockingCinePlaying(false)
    , m_scheduleStopBlockingCine(false)
    , m_allowButtonThrough(false)
    , m_blCalledFromConsoleUI(false)
    , m_pBlockingCineDataInstance(nullptr)
    , m_looping(false)
    , m_isOwner(false)
    , m_blStartBlockingCin(false)
    , m_blUseCineCamera(false)
    , m_blUseCurrentStartTime(false)
    , m_queuedAmbients()
    , m_cineCamera()
    , m_restoreCameraMode(0)
    , m_curViewSplineID(-1)
    , m_forceCameraView(false)
    , m_ambientCines()
    , m_pCineCallbacks(nullptr)
    , m_ptrFirstInterval(nullptr)
    , m_ptrLastInterval(nullptr)
    , m_rcpCineractiveTune(nullptr)
    , m_pUpdateCameraFunction(nullptr)
{
}

// 0x005e0ee0 (PDB: 0x005e3c10 / ?ClearCachedSplineData@CineController@cdc@@AAEXPAVCineDataInstance@2@@Z)
void CineController::ClearCachedSplineData(CineDataInstance* pCineDataInst)
{
    if (pCineDataInst == nullptr) {
        return;
    }
    const Array<CineSplineInstance*>& splines = pCineDataInst->GetSplines();
    for (uint32_t i = 0; i < splines.size; ++i) {
        CineSplineInstance* pSplineInst = splines[i];
        if (CineThreeDSplineInstance* p3d = pSplineInst->AsCineThreeDSplineInstance()) {
            p3d->ClearCachedData();
        } else if (pSplineInst->GetSpline()->AsMasterCommandSpline() != nullptr) {
            MasterCommandSplineInstance* pMaster = pSplineInst->AsMasterCommandSplineInstance();
            if (pMaster != nullptr) {
                for (int s = 0; s < 4; ++s) {
                    pMaster->m_soundInst[s] = nullptr;
                }
            }
        }
    }
}

// 0x005e0f50 (PDB: 0x005e3c80 / ?DeleteBirthedSplineActors@CineController@cdc@@AAEXPAVCineDataInstance@2@@Z)
void CineController::DeleteBirthedSplineActors(CineDataInstance* pCineDataInst)
{
    if (pCineDataInst == nullptr) {
        return;
    }
    const Array<CineSplineInstance*>& splines = pCineDataInst->GetSplines();
    for (uint32_t i = 0; i < splines.size; ++i) {
        CineThreeDSplineInstance* p3d = splines[i]->AsCineThreeDSplineInstance();
        if (p3d != nullptr) {
            p3d->m_pRenderAnimData = nullptr;
            p3d->KillEntity();
            p3d->m_pLinkedEntity = nullptr;
            if (p3d->m_pCurPosEntity != nullptr) {
                delete p3d->m_pCurPosEntity;
                p3d->m_pCurPosEntity = nullptr;
            }
        }
    }
}

// 0x005e0fb0 (PDB: 0x005e3ce0 / ?BirthSplineActors@CineController@cdc@@AAEXPAVCineDataInstance@2@@Z)
void CineController::BirthSplineActors(CineDataInstance* pCineDataInst)
{
    if (pCineDataInst == nullptr) {
        return;
    }
    const Array<CineSplineInstance*>& splines = pCineDataInst->GetSplines();
    for (uint32_t i = 0; i < splines.size; ++i) {
        CineThreeDSplineInstance* p3d = splines[i]->AsCineThreeDSplineInstance();
        if (p3d != nullptr) {
            p3d->BirthEntityFromClass();
            p3d->m_pCurPosEntity = nullptr;
        }
    }
}

// 0x005e1000 (PDB: 0x005e3d30 / ?SetPositions@CineController@cdc@@AAEXPAVCineDataInstance@2@M@Z)
void CineController::SetPositions(CineDataInstance* pCineDataInst, float time)
{
    if (pCineDataInst == nullptr) {
        return;
    }
    const Array<CineSplineInstance*>& splines = pCineDataInst->GetSplines();
    if (splines.size == 0) {
        return;
    }

    CineData* pCineData = pCineDataInst->GetCineData();
    for (uint32_t i = 0; i < splines.size; ++i) {
        CineThreeDSplineInstance* p3d = splines[i]->AsCineThreeDSplineInstance();
        if (p3d == nullptr) {
            continue;
        }

        CineThreeDSpline* pSpline = p3d->GetSpline()->AsCineThreeDSpline();
        CineEntity* pEntity = p3d->GetEntity();
        const bool isCurViewSpline = (m_curViewSplineID == static_cast<int>(i));

        if (pSpline->GetPoints().size == 0) {
            continue;
        }
        if (pEntity == nullptr && !p3d->HasActiveStuff() && !isCurViewSpline) {
            continue;
        }
        if (pEntity == nullptr) {
            continue;
        }

        Vector3 pos = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        Vector3 vel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        GetSplinePosAndVel(pSpline, time, &pos, &vel, &pCineDataInst->m_playbackOriginMat);

        float roll = 0.0f;
        float rollVel = 0.0f;
        GetOneAxisXAndV(pSpline->GetRollNodes(), time, &roll, &rollVel);

        Vector3 scale = Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f);
        Vector3 scaleVel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
        GetThreeAxisXAndV(pSpline->GetScaleNodes(), time, &scale, &scaleVel);

        Euler rot;
        rot.SetZero();

        const int focusId = pSpline->GetFocusSpline();
        CineThreeDSpline* pFocusSpline = (pCineData != nullptr) ? pCineData->GetSplineByID(focusId) : nullptr;
        if (pFocusSpline != nullptr && pFocusSpline->GetPoints().size != 0) {
            Vector3 focusPos = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            Vector3 focusVel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            GetSplinePosAndVel(pFocusSpline, time, &focusPos, &focusVel, &pCineDataInst->m_playbackOriginMat);
            const Vector3 delta = Vector3::Make(focusPos.x - pos.x, focusPos.y - pos.y, focusPos.z - pos.z, 0.0f);
            const float horizLen = std::sqrt(delta.x * delta.x + delta.y * delta.y);
            if (horizLen > 0.0f) {
                rot.x = std::atan2(delta.z, horizLen);
                rot.y = roll;
                rot.z = -std::atan2(delta.x, delta.y);
                rot.w = 0.0f;
            }
        } else {
            rot = CalcRotForVelAndRoll(vel, roll);
        }

        if (std::strcmp(pEntity->GetName(), "GameCineEntity") == 0) {
            GameCineEntity* pGameEntity = static_cast<GameCineEntity*>(pEntity);
            Instance* inst = pGameEntity->m_pInstance;
            if (inst != nullptr && (inst->iflags & 0x20) != 0 && (inst->iflags & 0x400) == 0) {
                pGameEntity->m_pInstance = nullptr;
                (void)pEntity->GetName();
                goto after_entity_update;
            }
            pEntity->SetPosition(pos);
            if (!vel.IsZero3() || (pFocusSpline != nullptr)) {
                pEntity->SetRotation(rot);
            }
            if (pGameEntity->m_animationControlled) {
                if (pGameEntity->m_timeSinceAnimUpdate >= 0.25f) {
                    pGameEntity->m_timeSinceAnimUpdate -= 0.25f;
                    CDCCine_UpdateInstanceAnimationSpeed(pGameEntity->m_pInstance, vel);
                }
            }
        } else {
            pEntity->SetPosition(pos);
            if (!vel.IsZero3() || (pFocusSpline != nullptr)) {
                pEntity->SetRotation(rot);
            }
        }
        pEntity->SetScale(scale);
        pEntity->SyncMatrixWith();
        pEntity->UpdateSimAttributes(pCineDataInst->m_fSimTime);

after_entity_update:
        if (isCurViewSpline && pCineDataInst == m_pBlockingCineDataInstance) {
            m_cineCamera.SetPosition(pos);
            m_cineCamera.SetRotation(rot);
            if (pCineDataInst->m_blEndCineractiveThisFrame) {
                CineThreeDSplineInstance* pFocusInst = pCineDataInst->GetSplineInstanceByID(pSpline->GetFocusSpline());
                if (pFocusInst != nullptr && pFocusInst->GetSpline() != nullptr) {
                    CineThreeDSpline* pFocus3d = pFocusInst->GetSpline()->AsCineThreeDSpline();
                    if (pFocus3d != nullptr && pFocus3d->GetPoints().size != 0) {
                        Vector3 focusPos = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
                        Vector3 focusVel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
                        const Matrix mat = m_cineCamera.GetMatrix();
                        GetSplinePosAndVel(pFocus3d, time, &focusPos, &focusVel, &mat);
                        (void)focusPos;
                        const Vector3 camPos = m_cineCamera.GetPosition();
                        const Vector3 diff = Vector3::Make(focusPos.x - camPos.x, focusPos.y - camPos.y, focusPos.z - camPos.z, 0.0f);
                        const float dist = diff.Len3();
                        const Vector3 worldTarget = mat * Vector3::Make(0.0f, dist, 0.0f, 0.0f);
                        (void)worldTarget;
                    }
                }
                pCineDataInst->m_blEndCineractiveThisFrame = false;
            }
        }

        if (p3d->m_pCurPosEntity != nullptr && !p3d->m_pCurPosEntity->IsHidden()) {
            p3d->m_pCurPosEntity->SetPosition(pos);
            const Euler zeroRot = CalcRotForVelAndRoll(vel, roll);
            p3d->m_pCurPosEntity->SetRotation(zeroRot);
            p3d->m_pCurPosEntity->SetScale(Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f));
            p3d->m_pCurPosEntity->SyncMatrixWith();
        }
    }
}

// 0x005e1540 (PDB: 0x005e4270 / ?StopAmbientCine@CineController@cdc@@AAEXPAVCineData@2@@Z)
void CineController::StopAmbientCine(CineData* pCineData)
{
    SList<CineDataInstance*>::Node* prev = nullptr;
    SList<CineDataInstance*>::Node* cur = m_ambientCines.m_head;
    while (cur != SList<CineDataInstance*>::s_end) {
        if (cur->m_data->GetCineData() == pCineData) {
            cur->m_data->StopCine();
            ClearCachedSplineData(cur->m_data);
            DeleteBirthedSplineActors(cur->m_data);
            if (prev != nullptr) {
                prev->m_next = cur->m_next;
            } else {
                m_ambientCines.m_head = cur->m_next;
            }
            delete cur->m_data;
            Alloc::Default()->Free(cur);
            return;
        }
        prev = cur;
        cur = cur->m_next;
    }
}

// 0x005e1600 (PDB: 0x005e4330 / ?ApplyCineCommands@CineController@cdc@@AAEXABVCineCommands@2@PAVCineSplineInstance@2@W4UpdateSpec@2@MPAVCineDataInstance@2@@Z)
void CineController::ApplyCineCommands(
    const CineCommands& cmds,
    CineSplineInstance* pSplineInst,
    UpdateSpec spec,
    float time,
    CineDataInstance* pCineDataInst)
{
    if (pSplineInst == nullptr) {
        return;
    }

    NodeActivateData activateData;
    activateData.m_updateSpec = spec;
    activateData.m_time = time;
    activateData.m_pCineDataInstance = pCineDataInst;
    activateData.m_pCineCallbacks = m_pCineCallbacks;
    activateData.m_blockingCinePlaying = (pCineDataInst == m_pBlockingCineDataInstance);
    activateData.m_editMode = false;
    activateData.m_curViewSplineID = &m_curViewSplineID;
    activateData.m_scheduleStopBlockingCine = &m_scheduleStopBlockingCine;

    const Array<CineCommandBase*>& cmdList = cmds.GetCineCommands();
    for (uint32_t i = 0; i < cmdList.size; ++i) {
        RuntimeCineCommand* pRuntimeCmd = cmdList[i]->AsRuntime();
        if (pRuntimeCmd != nullptr) {
            pRuntimeCmd->Activate(*pSplineInst, activateData);
        }
    }
}

// 0x005e1690 (PDB: 0x005e43c0 / ?InterleavedAdvanceAnimAndApplyCineCommands@cdc@@YAXABV?$Array@UConstTimeCommandPair@cdc@@@1@PAVCineSplineInstance@1@MMW4UpdateSpec@1@PAVCineController@1@PAVCineDataInstance@1@@Z)
void InterleavedAdvanceAnimAndApplyCineCommands(
    const Array<ConstTimeCommandPair>& pairs,
    CineSplineInstance* pSplineInst,
    float t0,
    float t1,
    UpdateSpec spec,
    CineController* pController,
    CineDataInstance* pCineDataInst)
{
    if (pSplineInst == nullptr) {
        return;
    }
    CineThreeDSplineInstance* p3d = pSplineInst->AsCineThreeDSplineInstance();
    if (pairs.size == 0) {
        if (p3d != nullptr) {
            AdvanceAnimToTimeWithinSegment(p3d, t0, t1, pCineDataInst);
        }
        return;
    }

    int idx = FindLastTimeCommandPairBeforeTime(pairs, t0);
    if (idx < 0) {
        idx = 0;
    }
    float curT = t0;
    while (idx < static_cast<int>(pairs.size)) {
        const float cmdTime = pairs[idx].m_time;
        if (cmdTime > t1) {
            break;
        }
        if (cmdTime > curT || (cmdTime == curT && cmdTime == t0)) {
            if (p3d != nullptr && cmdTime > curT) {
                AdvanceAnimToTimeWithinSegment(p3d, curT, cmdTime, pCineDataInst);
                curT = cmdTime;
            }
            if (pairs[idx].m_pCommands != nullptr && pController != nullptr) {
                pController->ApplyCineCommands(*pairs[idx].m_pCommands, pSplineInst, spec, cmdTime, pCineDataInst);
            }
        }
        ++idx;
    }
    if (p3d != nullptr && curT < t1) {
        AdvanceAnimToTimeWithinSegment(p3d, curT, t1, pCineDataInst);
    }
}

// 0x005e18c0 (PDB: 0x005e45f0 / ?AdvanceSplinesToTime@CineController@cdc@@AAEXPAVCineDataInstance@2@MW4UpdateSpec@2@@Z)
void CineController::AdvanceSplinesToTime(CineDataInstance* pCineDataInst, float time, UpdateSpec spec)
{
    if (pCineDataInst == nullptr) {
        return;
    }
    const float prevTime = pCineDataInst->m_curTime;
    const Array<CineSplineInstance*>& splines = pCineDataInst->GetSplines();
    for (uint32_t i = 0; i < splines.size; ++i) {
        CineSplineInstance* pSplineInst = splines[i];
        Array<ConstTimeCommandPair> pairs;
        pSplineInst->GetSpline()->GetTimeCommandPairs(pairs, prevTime, time);
        InterleavedAdvanceAnimAndApplyCineCommands(pairs, pSplineInst, prevTime, time, spec, this, pCineDataInst);
    }
}

// 0x005e1980 (PDB: 0x005e46b0 / ?RegressSplineToTime@CineController@cdc@@AAEXPAVCineSplineInstance@2@MPAVCineDataInstance@2@@Z)
void CineController::RegressSplineToTime(CineSplineInstance* pSplineInst, float time, CineDataInstance* pCineDataInst)
{
    if (pSplineInst == nullptr) {
        return;
    }
    if (CineThreeDSplineInstance* p3d = pSplineInst->AsCineThreeDSplineInstance()) {
        p3d->ClearCachedData();
    }
    if (MasterCommandSplineInstance* pMaster = pSplineInst->AsMasterCommandSplineInstance()) {
        pMaster->CleanupAfterPlayback();
    }
    Array<ConstTimeCommandPair> pairs;
    pSplineInst->GetSpline()->GetTimeCommandPairs(pairs, 0.0f, time);
    InterleavedAdvanceAnimAndApplyCineCommands(pairs, pSplineInst, 0.0f, time, ONLY_UPDATE_STATE, this, pCineDataInst);
}

// 0x005e1a30 (PDB: 0x005e4760 / ?RegressSplinesToTime@CineController@cdc@@AAEXPAVCineDataInstance@2@M@Z)
void CineController::RegressSplinesToTime(CineDataInstance* pCineDataInst, float time)
{
    if (pCineDataInst == nullptr) {
        return;
    }
    pCineDataInst->m_curTime = 0.0f;
    const Array<CineSplineInstance*>& splines = pCineDataInst->GetSplines();
    for (uint32_t i = 0; i < splines.size; ++i) {
        RegressSplineToTime(splines[i], time, pCineDataInst);
    }
}

// 0x005e1a80 (PDB: 0x005e47b0 / ?SetTime@CineController@cdc@@AAEXPAVCineDataInstance@2@M_N1@Z)
void CineController::SetTime(CineDataInstance* pCineDataInst, float time, bool editMode, bool /*useStartTime*/)
{
    if (pCineDataInst == nullptr) {
        return;
    }
    const float endTime = pCineDataInst->GetEndTime();
    if (time < 0.0f) {
        time = 0.0f;
    } else if (time > endTime) {
        time = endTime;
    }

    const float curTime = pCineDataInst->m_curTime;
    if (time > curTime) {
        UpdateIntervalListForTimeChange(curTime, time);
        const UpdateSpec spec = editMode ? SCRUBBING_UPDATE : (pCineDataInst->m_playing ? FULL_UPDATE : ONLY_UPDATE_STATE);
        AdvanceSplinesToTime(pCineDataInst, time, spec);
        pCineDataInst->m_curTime = time;
    } else if (time < curTime) {
        ExpireIntervalList();
        UpdateIntervalListForTimeChange(curTime, time);
        RegressSplinesToTime(pCineDataInst, time);
        pCineDataInst->m_curTime = time;
    } else {
        UpdateIntervalListForTimeChange(curTime, time);
        const UpdateSpec spec = editMode ? (pCineDataInst->m_playing ? FULL_UPDATE : ONLY_UPDATE_STATE) : ONLY_UPDATE_STATE;
        AdvanceSplinesToTime(pCineDataInst, time, spec);
        pCineDataInst->m_curTime = time;
    }

    SetPositions(pCineDataInst, time);
    SetFOV(pCineDataInst);
}

// 0x005e1b90 (PDB: 0x005e48c0 / ?StartAmbientCine@CineController@cdc@@QAEXPAVCineData@2@_NPBVMatrix@2@@Z)
void CineController::StartAmbientCine(CineData* pCineData, bool looping, const Matrix* pOriginMat)
{
    m_looping = looping;
    if (pCineData == nullptr) {
        return;
    }

    for (SList<CineDataInstance*>::Node* n = m_ambientCines.m_head; n != SList<CineDataInstance*>::s_end; n = n->m_next) {
        if (n->m_data->GetCineData() == pCineData && n->m_data->m_curTime < n->m_data->m_endTime) {
            return;
        }
    }

    CineDataInstance* pInst = CineDataInstance::CreateCineDataInstance(pCineData);
    pInst->m_vecCineractiveAngularVel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    pInst->m_eulCineractiveRotation.SetZero();
    pInst->m_blCineractive = false;
    pInst->m_blEndCineractiveThisFrame = false;
    pInst->m_playbackOriginMat = (pOriginMat != nullptr) ? *pOriginMat : s_defaultOriginMat;
    pInst->m_playing = true;
    BirthSplineActors(pInst);
    m_queuedAmbients.push_front(pInst);
}

// 0x005e1d10 (PDB: 0x005e4a40 / ?ClearBlockingCinInstance@CineController@cdc@@AAEXXZ)
void CineController::ClearBlockingCinInstance()
{
    if (m_pBlockingCineDataInstance != nullptr) {
        const Array<CineSplineInstance*>& splines = m_pBlockingCineDataInstance->GetSplines();
        for (uint32_t i = 0; i < splines.size; ++i) {
            MasterCommandSplineInstance* pMaster = splines[i]->AsMasterCommandSplineInstance();
            if (pMaster == nullptr || pMaster->GetSpline() == nullptr) {
                continue;
            }
            MasterCommandSpline* pMasterSpline = pMaster->GetSpline()->AsMasterCommandSpline();
            if (pMasterSpline == nullptr) {
                continue;
            }
            const Array<CommandNode*>& nodes = pMasterSpline->GetNodes();
            for (uint32_t n = 0; n < nodes.size; ++n) {
                const Array<CineCommandBase*>& cmds = nodes[n]->GetCommands().GetCineCommands();
                for (uint32_t c = 0; c < cmds.size; ++c) {
                    RuntimeCineCommand* pRuntime = cmds[c]->AsRuntime();
                    if (pRuntime == nullptr) {
                        continue;
                    }
                    const char* name = pRuntime->GetName();
                    if (std::strcmp(name, "FSFX") == 0) {
                        static_cast<FSFXCineCommand*>(pRuntime)->NotifyCineDataInstanceDestroyed();
                    } else if (std::strcmp(name, "CameraShake") == 0) {
                        static_cast<CameraShakeCineCommand*>(pRuntime)->NotifyCineDataInstanceDestroyed();
                    } else if (std::strcmp(name, "EffectOnce") == 0) {
                        static_cast<EffectOnceCineCommand*>(pRuntime)->NotifyCineDataInstanceDestroyed();
                    } else if (std::strcmp(name, "Timescale") == 0) {
                        static_cast<TimescaleCineCommand*>(pRuntime)->NotifyCineDataInstanceDestroyed();
                    }
                }
            }
        }
    }

    if (CDCCine_IsCinematicPlaying()) {
        CDCCine_StopCinematic();
    }
    DeleteBirthedSplineActors(m_pBlockingCineDataInstance);
    ClearCachedSplineData(m_pBlockingCineDataInstance);
    if (m_isOwner && m_pBlockingCineDataInstance != nullptr) {
        m_pBlockingCineDataInstance->Clear();
        delete m_pBlockingCineDataInstance;
        m_isOwner = false;
    }
    m_pBlockingCineDataInstance = nullptr;
}

// 0x005e1eb0 (PDB: 0x005e4be0 / ?StopBlockingCine@CineController@cdc@@QAEXXZ)
void CineController::StopBlockingCine()
{
    if (m_pBlockingCineDataInstance == nullptr) {
        return;
    }
    if (!m_blockingCinePlaying) {
        m_pBlockingCineDataInstance->StopCine();
        DeleteBirthedSplineActors(m_pBlockingCineDataInstance);
        ClearCachedSplineData(m_pBlockingCineDataInstance);
        ClearBlockingCinInstance();
        m_blStartBlockingCin = false;
        return;
    }

    m_pBlockingCineDataInstance->StopCine();
    SetTime(m_pBlockingCineDataInstance, m_pBlockingCineDataInstance->GetEndTime(), false, false);

    const Array<CineSplineInstance*>& splines = m_pBlockingCineDataInstance->GetSplines();
    for (uint32_t i = 0; i < splines.size; ++i) {
        (void)splines[i]->AsCineThreeDSplineInstance();
    }
    for (uint32_t i = 0; i < splines.size; ++i) {
        splines[i]->CleanupAfterPlayback();
    }

    DeleteBirthedSplineActors(m_pBlockingCineDataInstance);
    ClearCachedSplineData(m_pBlockingCineDataInstance);
    ClearBlockingCinInstance();

    m_blStartBlockingCin = false;
    m_blockingCinePlaying = false;
    m_scheduleStopBlockingCine = false;
    m_curViewSplineID = -1;
    RestoreFromCineCamera();
}

// 0x005e1fa0 (PDB: 0x005e4cd0 / ?SkipBlockingCine@CineController@cdc@@QAEXXZ)
void CineController::SkipBlockingCine()
{
    StopBlockingCine();
    CDCCine_StopCinematic();
}

// 0x005e1fb0 (PDB: 0x005e4ce0 / ?Simulate@CineController@cdc@@QAEXM@Z)
void CineController::Simulate(float dt)
{
    if (m_pBlockingCineDataInstance != nullptr) {
        if (m_blockingCinePlaying) {
            m_pBlockingCineDataInstance->m_fSimTime = dt;
            float targetTime = m_pBlockingCineDataInstance->m_curTime + dt;
            if (ResidentCinematicPlaying() || CDCCine_IsCinematicPlaying()) {
                if (targetTime >= m_pBlockingCineDataInstance->m_endTime) {
                    m_pBlockingCineDataInstance->m_endTime = targetTime + 0.01f;
                }
            }
            SetTime(m_pBlockingCineDataInstance, targetTime, false, false);
            if (m_pBlockingCineDataInstance->GetCineData() != nullptr) {
                DisplayCineName(m_pBlockingCineDataInstance->GetCineData()->GetName(), targetTime);
            }
            if (m_pBlockingCineDataInstance->m_curTime >= m_pBlockingCineDataInstance->m_endTime && m_looping) {
                SetTime(m_pBlockingCineDataInstance, 0.0f, false, false);
            }
            if (m_pBlockingCineDataInstance->m_curTime >= m_pBlockingCineDataInstance->m_endTime || m_scheduleStopBlockingCine) {
                m_scheduleStopBlockingCine = false;
                StopBlockingCine();
            }
        } else {
            SetTime(m_pBlockingCineDataInstance, m_pBlockingCineDataInstance->m_curTime, false, false);
        }
        if (m_pBlockingCineDataInstance != nullptr) {
            m_pBlockingCineDataInstance->SetScrubTime(m_pBlockingCineDataInstance->m_curTime);
        }
    }

    SList<CineDataInstance*> expiredAmbients;
    for (SList<CineDataInstance*>::Node* n = m_ambientCines.m_head; n != SList<CineDataInstance*>::s_end; n = n->m_next) {
        CineDataInstance* pInst = n->m_data;
        SetTime(pInst, pInst->m_curTime + dt, false, false);
        if (pInst->m_curTime >= pInst->m_endTime) {
            expiredAmbients.push_front(pInst);
        }
    }
    for (SList<CineDataInstance*>::Node* n = expiredAmbients.m_head; n != SList<CineDataInstance*>::s_end; n = n->m_next) {
        StopAmbientCine(n->m_data->GetCineData());
    }
    expiredAmbients.clear();

    if (m_blStartBlockingCin && m_pBlockingCineDataInstance != nullptr) {
        m_blStartBlockingCin = false;
        m_blockingCinePlaying = true;
        m_scheduleStopBlockingCine = false;
        if (m_blUseCineCamera) {
            const Array<CineSplineInstance*>& splines = m_pBlockingCineDataInstance->GetSplines();
            for (uint32_t i = 0; i < splines.size; ++i) {
                if (CineThreeDSplineInstance* p3d = splines[i]->AsCineThreeDSplineInstance()) {
                    if (CineEntity* pEnt = p3d->GetEntity()) {
                        pEnt->Hide(true);
                    }
                }
            }
        }
        const Array<CineSplineInstance*>& splines = m_pBlockingCineDataInstance->GetSplines();
        for (uint32_t i = 0; i < splines.size; ++i) {
            splines[i]->InitializeForPlayback();
        }
        m_pBlockingCineDataInstance->m_fadeWorldPerformed = false;
        if (!m_blUseCurrentStartTime && m_pBlockingCineDataInstance->m_curTime > 0.0f) {
            SetTime(m_pBlockingCineDataInstance, m_pBlockingCineDataInstance->m_curTime, false, false);
        }
        m_pBlockingCineDataInstance->SetScrubTime(m_pBlockingCineDataInstance->m_curTime);
    }

    for (SList<CineDataInstance*>::Node* n = m_queuedAmbients.m_head; n != SList<CineDataInstance*>::s_end; n = n->m_next) {
        CineDataInstance* pInst = n->m_data;
        m_ambientCines.push_front(pInst);
        const Array<CineSplineInstance*>& splines = pInst->GetSplines();
        for (uint32_t i = 0; i < splines.size; ++i) {
            if (CineThreeDSplineInstance* p3d = splines[i]->AsCineThreeDSplineInstance()) {
                p3d->Refresh();
                p3d->m_pRenderAnimData = nullptr;
            }
        }
        SetTime(pInst, 0.0f, false, false);
    }
    m_queuedAmbients.clear();
}

// 0x005e2400 (PDB: 0x005e5130 / ?StartBlockingCine@CineController@cdc@@QAEXPAVCineData@2@_NPBVMatrix@2@11@Z)
void CineController::StartBlockingCine(
    CineData* pCineData,
    bool looping,
    const Matrix* pOriginMat,
    bool allowButtonThrough,
    bool calledFromConsoleUI)
{
    m_looping = looping;
    if (m_pBlockingCineDataInstance != nullptr && pCineData != nullptr) {
        StopBlockingCine();
    }
    if (pCineData == nullptr) {
        ClearBlockingCinInstance();
        return;
    }

    CineDataInstance* pInst = CineDataInstance::CreateCineDataInstance(pCineData);
    m_pBlockingCineDataInstance = pInst;
    m_isOwner = true;
    m_blCalledFromConsoleUI = calledFromConsoleUI;

    const Matrix& origin = (pOriginMat != nullptr) ? *pOriginMat : s_defaultOriginMat;
    if (pInst != nullptr) {
        pInst->m_playbackOriginMat = origin;
    }

    m_allowButtonThrough = allowButtonThrough;
    m_blStartBlockingCin = true;
    m_blUseCineCamera = true;
    m_blUseCurrentStartTime = false;
    m_pBlockingCineDataInstance->m_playing = true;
    m_pBlockingCineDataInstance->m_vecCineractiveAngularVel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_pBlockingCineDataInstance->m_eulCineractiveRotation.SetZero();
    m_pBlockingCineDataInstance->m_blCineractive = false;
    m_pBlockingCineDataInstance->m_blEndCineractiveThisFrame = false;

    BirthSplineActors(m_pBlockingCineDataInstance);
    if (IncludesCinematicCineCommand(pCineData->GetName())) {
        if (m_pBlockingCineDataInstance->m_endTime < 0.5f) {
            m_pBlockingCineDataInstance->m_endTime = 0.5f;
        }
    }
}

// 0x005e2590 (PDB: 0x005e52c0 / ?StopCine@CineController@cdc@@QAEXPAVCineData@2@@Z)
void CineController::StopCine(CineData* pCineData)
{
    if (m_pBlockingCineDataInstance != nullptr && m_pBlockingCineDataInstance->GetCineData() == pCineData) {
        StopBlockingCine();
        return;
    }
    for (SList<CineDataInstance*>::Node* n = m_ambientCines.m_head; n != SList<CineDataInstance*>::s_end; n = n->m_next) {
        if (n->m_data->GetCineData() == pCineData) {
            StopAmbientCine(n->m_data->GetCineData());
            return;
        }
    }
}

// 0x005e25f0 (PDB: 0x005e5320 / ?StopAllCine@CineController@cdc@@QAEXXZ)
void CineController::StopAllCine()
{
    if (m_pBlockingCineDataInstance != nullptr) {
        StopBlockingCine();
    }
    SList<CineDataInstance*> toStop;
    toStop.Construct(m_ambientCines.begin(), m_ambientCines.end());
    for (SList<CineDataInstance*>::Node* n = toStop.m_head; n != SList<CineDataInstance*>::s_end; n = n->m_next) {
        StopAmbientCine(n->m_data->GetCineData());
    }
    toStop.clear();
}

} // namespace cdc
