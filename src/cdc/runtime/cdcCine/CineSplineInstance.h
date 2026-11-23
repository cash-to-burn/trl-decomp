#pragma once

#ifndef CDC_CINE_SPLINE_INSTANCE_H
#define CDC_CINE_SPLINE_INSTANCE_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/cdcSys/RCObject.h"
#include "cdc/runtime/cdcCine/CineEntity.h"
#include "cdc/runtime/cdcCine/CineSpline.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

struct Effect;
struct SoundInst;
template <typename T>
struct RenderAnimData;

class CineThreeDSplineInstance;
class MasterCommandSplineInstance;

// TI: 0x4f87
enum CineractiveControlTypes {
    CINERACTIVE_CONTROL_NORMAL = 0,
    CINERACTIVE_CONTROL_SICK = 1
};
static_assert(sizeof(CineractiveControlTypes) == 0x04, "cdc::CineractiveControlTypes size mismatch");

// Size: 0x01 bytes (TI: 0x5576)
struct FloatRamp {
    /* 0x00 */ uint8_t m_data;
};
static_assert(sizeof(FloatRamp) == 0x01, "cdc::FloatRamp size mismatch");

// Size: 0x08 bytes (TI: 0x53fc)
class CineSplineInstance {
public:
    void* operator new(size_t size)
    {
        return Alloc::Default()->Alloc(static_cast<unsigned int>(size), kMemTagDefault);
    }

    void operator delete(void* ptr)
    {
        if (ptr != nullptr) {
            Alloc::Default()->Free(ptr);
        }
    }

    explicit CineSplineInstance(CineSpline* pSpline);

    // 0x005e6070 (PDB: 0x005e8db0)
    virtual ~CineSplineInstance();

    virtual void Refresh() = 0;

    // 0x0042ef20 (PDB: 0x00412a80)
    virtual CineThreeDSplineInstance* AsCineThreeDSplineInstance() { return nullptr; }
    // 0x0042ef20 (PDB: 0x00412a80)
    virtual MasterCommandSplineInstance* AsMasterCommandSplineInstance() { return nullptr; }
    // 0x004702f0 (PDB)
    virtual void InitializeForPlayback() {}
    // 0x004702f0 (PDB)
    virtual void CleanupAfterPlayback() {}
    // 0x0044efb0 (PDB: 0x00450380)
    virtual bool IsHidden() const { return false; }
    // 0x00613790 (PDB: 0x00450370)
    virtual void Hide(bool hide) { (void)hide; }

    CineSpline* GetSpline() const { return m_pSpline; }

    /* 0x04 */ CineSpline* m_pSpline;
};
static_assert(sizeof(CineSplineInstance) == 0x08, "cdc::CineSplineInstance size mismatch");

// Size: 0x08 bytes (TI: 0x547f)
class DirectorSplineInstance : public CineSplineInstance {
public:
    explicit DirectorSplineInstance(DirectorSpline* pSpline)
        : CineSplineInstance(pSpline)
    {
    }

    ~DirectorSplineInstance() override = default;

    // 0x004702f0 (PDB)
    void Refresh() override {}
};
static_assert(sizeof(DirectorSplineInstance) == 0x08, "cdc::DirectorSplineInstance size mismatch");

// Size: 0x08 bytes (TI: 0x553a)
class FOVSplineInstance : public CineSplineInstance {
public:
    // 0x005e60a0 (PDB: 0x005e8de0)
    explicit FOVSplineInstance(FOVSpline* pSpline);

    ~FOVSplineInstance() override = default;

    // 0x004702f0 (PDB)
    void Refresh() override {}
};
static_assert(sizeof(FOVSplineInstance) == 0x08, "cdc::FOVSplineInstance size mismatch");

// Size: 0x1c bytes (TI: 0x5293)
class MasterCommandSplineInstance : public CineSplineInstance {
public:
    explicit MasterCommandSplineInstance(MasterCommandSpline* pSpline);

    ~MasterCommandSplineInstance() override = default;

    // 0x004702f0 (PDB)
    void Refresh() override {}

    // 0x00412630 (PDB: 0x00411a00)
    MasterCommandSplineInstance* AsMasterCommandSplineInstance() override { return this; }

    // 0x00613790 (PDB: 0x00450370)
    void UpdateRamps(float dt) { (void)dt; }
    void SetTimescale(float timescale) { (void)timescale; }

    /* 0x08 */ SoundInst* m_soundInst[4];
    /* 0x18 */ FloatRamp m_VolumeRamps[4];
};
static_assert(sizeof(MasterCommandSplineInstance) == 0x1c, "cdc::MasterCommandSplineInstance size mismatch");

// Size: 0x44 bytes (TI: 0x55db)
class CineThreeDSplineInstance : public CineSplineInstance {
public:
    // 0x005e60d0 (PDB: 0x005e8e10)
    explicit CineThreeDSplineInstance(CineThreeDSpline* pSpline);

    // 0x005e6140 (PDB: 0x005e8e80)
    ~CineThreeDSplineInstance() override;

    // 0x005e6020 (PDB: 0x005e8d60)
    CineThreeDSplineInstance& operator=(const CineThreeDSplineInstance& rhs);

    // 0x004702f0 (PDB)
    void Refresh() override {}

    // 0x00412630 (PDB: 0x00411a00)
    CineThreeDSplineInstance* AsCineThreeDSplineInstance() override { return this; }

    // 0x005e6120 (PDB: 0x005e8e60)
    bool IsHidden() const override { return m_hidden; }
    // 0x005e6130 (PDB: 0x005e8e70)
    void Hide(bool hide) override { m_hidden = hide; }

    // 0x004dee60 (PDB: 0x004702f0)
    virtual void Draw() const {}
    // 0x005e6190 (PDB: 0x005e8ed0)
    virtual void BirthEntityFromClass();

    // 0x004702f0 (PDB)
    void InitializeForPlayback() override {}
    // 0x004702f0 (PDB)
    void CleanupAfterPlayback() override {}
    void ClearCachedData() {}

    CineThreeDSpline* GetCineThreeDSpline() const
    {
        return m_pSpline->AsCineThreeDSpline();
    }

    bool HasActiveStuff() const
    {
        return m_animating || m_loopAnim || m_floor;
    }

    bool IsLinked() const { return m_pLinkedEntity != nullptr; }

    // 0x005e6040 (PDB: 0x005e8d80)
    void KillEntity();
    // 0x005e6060 (PDB: 0x005e8da0)
    CineEntity* GetEntity() const;

    /* 0x08 */ CineEntity* m_pEntity;
    /* 0x0c */ CineEntity* m_pLinkedEntity;
    /* 0x10 */ CineEntity* m_pCurPosEntity;
    /* 0x14 */ bool m_hidden;
    /* 0x15 */ bool m_animating;
    /* 0x16 */ bool m_loopAnim;
    /* 0x17 */ bool m_floor;
    /* 0x18 */ Handle<Effect> m_effects[4];
    /* 0x28 */ SoundInst* m_soundInst[4];
    /* 0x38 */ FloatRamp m_VolumeRamps[4];
    /* 0x3c */ FloatRamp m_PitchRamps[4];
    /* 0x40 */ RenderAnimData<CineEntity>* m_pRenderAnimData;
};
static_assert(sizeof(CineThreeDSplineInstance) == 0x44, "cdc::CineThreeDSplineInstance size mismatch");

// Size: 0xe0 bytes (TI: 0x5364)
class alignas(16) CineDataInstance {
public:
    void* operator new(size_t size)
    {
        return Alloc::Default()->Alloc(static_cast<unsigned int>(size), kMemTagDefault);
    }

    void operator delete(void* ptr)
    {
        if (ptr != nullptr) {
            Alloc::Default()->Free(ptr);
        }
    }

    // 0x005e6530 (PDB: 0x005e9270)
    static CineDataInstance* CreateCineDataInstance(CineData* pCineData);

    // 0x005e6330 (PDB: 0x005e9070)
    explicit CineDataInstance(CineData* pCineData);

    // 0x005e6440 (PDB: 0x005e9180)
    virtual ~CineDataInstance();

    // 0x005e6410 (PDB: 0x005e9150)
    virtual void Refresh();
    // 0x005e6200 (PDB: 0x005e8f40)
    virtual CineSplineInstance* CreateSplineInstance(CineSpline* pSpline);
    // 0x00613790 (PDB: 0x00450370)
    virtual void SetScrubTime(float time) { (void)time; }
    // 0x00613780 (PDB: 0x00450390)
    virtual void SetCameraOrientPosFOV(const Euler& rot, const Vector3& pos, float fov)
    {
        (void)rot;
        (void)pos;
        (void)fov;
    }
    // 0x005e63c0 (PDB: 0x005e9100)
    virtual void StopCine() { m_playing = false; }

    // 0x005e64b0 (PDB: 0x005e91f0)
    void Initialize();
    // 0x005e63d0 (PDB: 0x005e9110)
    void Clear();

    CineData* GetCineData() const { return m_pCineData.Get(); }
    MasterCommandSplineInstance* GetMasterCommandSplineInstance() const;
    // 0x005e6300 (PDB: 0x005e9040)
    CineThreeDSplineInstance* GetSplineInstanceByID(const int& id);

    const Array<CineSplineInstance*>& GetSplines() const { return m_splines; }
    CineSplineInstance* GetSpline(uint32_t i) const { return m_splines[i]; }
    void SetEndTime(float endTime) { m_endTime = endTime; }
    float GetEndTime() const { return m_endTime; }

    /* 0x10 */ alignas(16) float m_curTime;
    /* 0x20 */ Matrix m_playbackOriginMat;
    /* 0x60 */ bool m_fadeWorldPerformed;
    /* 0x64 */ float m_fSimTime;
    /* 0x70 */ Vector3 m_vecCineractiveAngularVel;
    /* 0x80 */ Euler m_eulCineractiveRotation;
    /* 0x90 */ bool m_blCineractive;
    /* 0x91 */ bool m_blEndCineractiveThisFrame;
    /* 0xa0 */ RotationLimits m_rotlimCineractiveLimits;
    /* 0xc0 */ bool m_blUnconstrained;
    /* 0xc4 */ CineractiveControlTypes m_nCineractiveControlType;
    /* 0xc8 */ bool m_playing;
    /* 0xcc */ float m_endTime;
    /* 0xd0 */ RCPtr<CineData> m_pCineData;
    /* 0xd4 */ Array<CineSplineInstance*> m_splines;
};
static_assert(sizeof(CineDataInstance) == 0xe0, "cdc::CineDataInstance size mismatch");

} // namespace cdc

#endif // CDC_CINE_SPLINE_INSTANCE_H
