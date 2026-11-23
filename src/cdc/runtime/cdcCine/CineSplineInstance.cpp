#include "cdc/runtime/cdcCine/CineSplineInstance.h"
#include "cdc/runtime/cdcCine/CineEntity.h"

namespace cdc {

CineSplineInstance::CineSplineInstance(CineSpline* pSpline)
    : m_pSpline(pSpline)
{
    if (m_pSpline != nullptr) {
        m_pSpline->AddInstance(this);
    }
}

// 0x005e6070 (PDB: 0x005e8db0 / ??1CineSplineInstance@cdc@@UAE@XZ)
CineSplineInstance::~CineSplineInstance()
{
    if (m_pSpline != nullptr) {
        m_pSpline->RemoveInstance(this);
    }
}

// 0x005e60a0 (PDB: 0x005e8de0 / ??0FOVSplineInstance@cdc@@QAE@PAVFOVSpline@1@@Z)
FOVSplineInstance::FOVSplineInstance(FOVSpline* pSpline)
    : CineSplineInstance(pSpline)
{
}

MasterCommandSplineInstance::MasterCommandSplineInstance(MasterCommandSpline* pSpline)
    : CineSplineInstance(pSpline)
{
    for (int i = 0; i < 4; ++i) {
        m_soundInst[i] = nullptr;
        m_VolumeRamps[i].m_data = 0;
    }
}

// 0x005e60d0 (PDB: 0x005e8e10 / ??0CineThreeDSplineInstance@cdc@@QAE@PAVCineThreeDSpline@1@@Z)
CineThreeDSplineInstance::CineThreeDSplineInstance(CineThreeDSpline* pSpline)
    : CineSplineInstance(pSpline)
    , m_pEntity(nullptr)
    , m_pLinkedEntity(nullptr)
    , m_pCurPosEntity(nullptr)
    , m_hidden(false)
    , m_animating(false)
    , m_loopAnim(false)
    , m_floor(false)
    , m_pRenderAnimData(nullptr)
{
    for (int i = 0; i < 4; ++i) {
        m_effects[i].data = nullptr;
        m_soundInst[i] = nullptr;
        m_VolumeRamps[i].m_data = 0;
        m_PitchRamps[i].m_data = 0;
    }
}

// 0x005e6140 (PDB: 0x005e8e80 / ??1CineThreeDSplineInstance@cdc@@UAE@XZ)
CineThreeDSplineInstance::~CineThreeDSplineInstance()
{
    for (int i = 3; i >= 0; --i) {
        HandleData<Effect>* data = m_effects[i].data;
        if (data != nullptr) {
            m_effects[i].data = nullptr;
            --data->refCount;
            if (data->refCount == 0) {
                Alloc::Default()->Free(data);
            }
        }
    }
}

// 0x005e6020 (PDB: 0x005e8d60 / ??4CineThreeDSplineInstance@cdc@@QAEAAV01@ABV01@@Z)
CineThreeDSplineInstance& CineThreeDSplineInstance::operator=(const CineThreeDSplineInstance& rhs)
{
    Hide(rhs.m_hidden);
    return *this;
}

// 0x005e6040 (PDB: 0x005e8d80 / ?KillEntity@CineThreeDSplineInstance@cdc@@QAEXXZ)
void CineThreeDSplineInstance::KillEntity()
{
    if (m_pEntity != nullptr) {
        delete m_pEntity;
        m_pEntity = nullptr;
    }
}

// 0x005e6060 (PDB: 0x005e8da0 / ?GetEntity@CineThreeDSplineInstance@cdc@@QBEPAVCineEntity@2@XZ)
CineEntity* CineThreeDSplineInstance::GetEntity() const
{
    return (m_pEntity != nullptr) ? m_pEntity : m_pLinkedEntity;
}

// 0x005e6190 (PDB: 0x005e8ed0 / ?BirthEntityFromClass@CineThreeDSplineInstance@cdc@@UAEXXZ)
void CineThreeDSplineInstance::BirthEntityFromClass()
{
    KillEntity();
    if (CineEntityFactory::s_pInstance == nullptr) {
        return;
    }
    m_pEntity = CineEntityFactory::s_pInstance->CreateCineEntityByName("GameCineEntity");
    CineThreeDSpline* pSpline = m_pSpline->AsCineThreeDSpline();
    if (pSpline != nullptr && m_pEntity != nullptr) {
        const CineActor actorClass = pSpline->GetActorClass();
        m_pEntity->Init(actorClass);
    }
}

// 0x005e6530 (PDB: 0x005e9270 / ?CreateCineDataInstance@CineDataInstance@cdc@@SAPAV12@PAVCineData@2@@Z)
CineDataInstance* CineDataInstance::CreateCineDataInstance(CineData* pCineData)
{
    CineDataInstance* pInst = new CineDataInstance(pCineData);
    pInst->Initialize();
    return pInst;
}

// 0x005e6330 (PDB: 0x005e9070 / ??0CineDataInstance@cdc@@QAE@PAVCineData@1@@Z)
CineDataInstance::CineDataInstance(CineData* pCineData)
    : m_curTime(0.0f)
    , m_playbackOriginMat()
    , m_fadeWorldPerformed(false)
    , m_fSimTime(0.0f)
    , m_vecCineractiveAngularVel()
    , m_eulCineractiveRotation()
    , m_blCineractive(false)
    , m_blEndCineractiveThisFrame(false)
    , m_rotlimCineractiveLimits()
    , m_blUnconstrained(false)
    , m_nCineractiveControlType(CINERACTIVE_CONTROL_NORMAL)
    , m_playing(false)
    , m_endTime(0.0f)
    , m_pCineData(pCineData)
    , m_splines()
{
    m_vecCineractiveAngularVel = Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    m_eulCineractiveRotation.SetZero();
    m_rotlimCineractiveLimits.m_minRotLimits.SetZero();
    m_rotlimCineractiveLimits.m_maxRotLimits.SetZero();
    if (m_pCineData.Get() != nullptr) {
        m_playbackOriginMat = m_pCineData->m_matSpawningOffset;
        m_pCineData->CalcEndTime();
        m_endTime = m_pCineData->m_endTime;
        m_pCineData->AddInstance(this);
    } else {
        m_playbackOriginMat.Identity();
    }
}

// 0x005e6440 (PDB: 0x005e9180 / ??1CineDataInstance@cdc@@UAE@XZ)
CineDataInstance::~CineDataInstance()
{
    Clear();
    if (m_pCineData.Get() != nullptr) {
        m_pCineData->RemoveInstance(this);
    }
}

// 0x005e63d0 (PDB: 0x005e9110 / ?Clear@CineDataInstance@cdc@@QAEXXZ)
void CineDataInstance::Clear()
{
    for (uint32_t i = 0; i < m_splines.size; ++i) {
        if (m_splines[i] != nullptr) {
            delete m_splines[i];
        }
    }
    m_splines.clear();
}

// 0x005e64b0 (PDB: 0x005e91f0 / ?Initialize@CineDataInstance@cdc@@QAEXXZ)
void CineDataInstance::Initialize()
{
    Clear();
    if (m_pCineData.Get() == nullptr) {
        return;
    }
    const Array<CineSpline*>& splines = m_pCineData->GetSplines();
    for (uint32_t i = 0; i < splines.size; ++i) {
        CineSplineInstance* pInst = CreateSplineInstance(splines[i]);
        m_splines.push_back(pInst);
    }
}

// 0x005e6410 (PDB: 0x005e9150 / ?Refresh@CineDataInstance@cdc@@UAEXXZ)
void CineDataInstance::Refresh()
{
    for (uint32_t i = 0; i < m_splines.size; ++i) {
        m_splines[i]->Refresh();
    }
}

// 0x005e6200 (PDB: 0x005e8f40 / ?CreateSplineInstance@CineDataInstance@cdc@@UAEPAVCineSplineInstance@2@PAVCineSpline@2@@Z)
CineSplineInstance* CineDataInstance::CreateSplineInstance(CineSpline* pSpline)
{
    if (pSpline == nullptr) {
        return nullptr;
    }
    if (DirectorSpline* pDirector = pSpline->AsDirectorSpline()) {
        return new DirectorSplineInstance(pDirector);
    }
    if (MasterCommandSpline* pMaster = pSpline->AsMasterCommandSpline()) {
        return new MasterCommandSplineInstance(pMaster);
    }
    if (FOVSpline* pFOV = pSpline->AsFOVSpline()) {
        return new FOVSplineInstance(pFOV);
    }
    if (CineThreeDSpline* pThreeD = pSpline->AsCineThreeDSpline()) {
        return new CineThreeDSplineInstance(pThreeD);
    }
    return nullptr;
}

MasterCommandSplineInstance* CineDataInstance::GetMasterCommandSplineInstance() const
{
    for (uint32_t i = 0; i < m_splines.size; ++i) {
        if (m_splines[i] != nullptr) {
            if (MasterCommandSplineInstance* pMaster = m_splines[i]->AsMasterCommandSplineInstance()) {
                return pMaster;
            }
        }
    }
    return nullptr;
}

// 0x005e6300 (PDB: 0x005e9040 / ?GetSplineInstanceByID@CineDataInstance@cdc@@QAEPAVCineThreeDSplineInstance@2@ABH@Z)
CineThreeDSplineInstance* CineDataInstance::GetSplineInstanceByID(const int& id)
{
    if (id != -1) {
        CineSplineInstance* spline = m_splines[static_cast<uint32_t>(id)];
        if (spline != nullptr) {
            return spline->AsCineThreeDSplineInstance();
        }
    }
    return nullptr;
}

} // namespace cdc
