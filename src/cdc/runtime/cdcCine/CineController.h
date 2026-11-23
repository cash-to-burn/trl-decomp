#pragma once

#ifndef CDC_CINE_CONTROLLER_H
#define CDC_CINE_CONTROLLER_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/RCObject.h"
#include "cdc/runtime/cdcCine/CineCommand.h"
#include "cdc/runtime/cdcCine/CineEntity.h"
#include "cdc/runtime/cdcCine/CineSpline.h"
#include "cdc/runtime/cdcCine/CineSplineInstance.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

class CineCallbacks;
class CineDataInstance;
struct TuneDataResource;

typedef void (*UpdateCameraFunction)(const CineCamera& camera);

// Size: 0x04 bytes (TI: 0x58xx)
template <typename T>
class SList {
public:
    struct Node {
        /* 0x00 */ Node* m_next;
        /* 0x04 */ T m_data;
    };

    class const_iterator {
    public:
        explicit const_iterator(Node* node = nullptr) : m_node(node) {}
        bool operator==(const const_iterator& rhs) const { return m_node == rhs.m_node; }
        bool operator!=(const const_iterator& rhs) const { return m_node != rhs.m_node; }
        const T& operator*() const { return m_node->m_data; }
        const_iterator& operator++()
        {
            if (m_node != nullptr) {
                m_node = m_node->m_next;
            }
            return *this;
        }

        Node* m_node;
    };

    static Node* s_end;

    SList() : m_head(s_end) {}

    ~SList()
    {
        clear();
    }

    bool empty() const { return m_head == s_end; }
    const_iterator begin() const { return const_iterator(m_head); }
    const_iterator end() const { return const_iterator(s_end); }

    void push_front(const T& value)
    {
        Node* node = static_cast<Node*>(Alloc::Default()->Alloc(sizeof(Node), kMemTagDefault));
        if (node != nullptr) {
            node->m_data = value;
            node->m_next = m_head;
            m_head = node;
        }
    }

    void clear()
    {
        Node* cur = m_head;
        while (cur != s_end) {
            Node* next = cur->m_next;
            Alloc::Default()->Free(cur);
            cur = next;
        }
        m_head = s_end;
    }

    void Construct(const_iterator first, const_iterator last)
    {
        clear();
        Node** tail = &m_head;
        for (const_iterator it = first; it != last; ++it) {
            Node* node = static_cast<Node*>(Alloc::Default()->Alloc(sizeof(Node), kMemTagDefault));
            if (node != nullptr) {
                node->m_data = *it;
                node->m_next = s_end;
                *tail = node;
                tail = &node->m_next;
            }
        }
    }

    /* 0x00 */ Node* m_head;
};

template <typename T>
typename SList<T>::Node* SList<T>::s_end = nullptr;

static_assert(sizeof(SList<CineDataInstance*>) == 0x04, "cdc::SList size mismatch");

// Size: 0x14 bytes (TI: 0x5964)
class CineActionInterval : public RCObject {
public:
    CineActionInterval(float time0, float time1)
        : RCObject()
        , m_time0(time0)
        , m_time1(time1)
        , m_ptrListNext(nullptr)
    {
    }

    ~CineActionInterval() override = default;

    virtual void Update(float time) = 0;
    virtual void EnterTime(float time) = 0;
    virtual void LeaveTime(float time) = 0;

    float BeginTime() const { return m_time0; }
    float EndTime() const { return m_time1; }
    bool IsTimeInInterval(float time) const { return time >= m_time0 && time <= m_time1; }
    CineActionInterval* Next() const { return m_ptrListNext.Get(); }

    /* 0x08 */ float m_time0;
    /* 0x0c */ float m_time1;
    /* 0x10 */ RCPtr<CineActionInterval> m_ptrListNext;
};
static_assert(sizeof(CineActionInterval) == 0x14, "cdc::CineActionInterval size mismatch");

// Size: 0x90 bytes (TI: 0x594b)
class alignas(16) CineController {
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

    static Matrix s_defaultOriginMat;      // 0x0115f990
    static CineController* s_pInstance;    // 0x0115f9d8

    // 0x005e1e70 (PDB: 0x005e4ba0)
    static CineController* Create();
    // 0x005e2670 (PDB: 0x005e53a0)
    static void Destroy();

    // 0x005e0e80 (PDB: 0x005e3bb0)
    CineController();
    // 0x005e2370 (PDB: 0x005e50a0)
    ~CineController();

    // 0x005e1fb0 (PDB: 0x005e4ce0)
    void Simulate(float dt);
    void Draw() const {}

    // 0x005e2400 (PDB: 0x005e5130)
    void StartBlockingCine(
        CineData* pCineData,
        bool looping = false,
        const Matrix* pOriginMat = nullptr,
        bool allowButtonThrough = false,
        bool calledFromConsoleUI = false);

    // 0x005e1b90 (PDB: 0x005e48c0)
    void StartAmbientCine(CineData* pCineData, bool looping = false, const Matrix* pOriginMat = nullptr);

    // 0x005e1eb0 (PDB: 0x005e4be0)
    void StopBlockingCine();
    // 0x005e1fa0 (PDB: 0x005e4cd0)
    void SkipBlockingCine();
    // 0x005e2590 (PDB: 0x005e52c0)
    void StopCine(CineData* pCineData);
    // 0x005e25f0 (PDB: 0x005e5320)
    void StopAllCine();

    CineCallbacks* GetCineCallbacks() const { return m_pCineCallbacks; }
    void SetCineCallbacks(CineCallbacks* pCallbacks) { m_pCineCallbacks = pCallbacks; }
    void SetUpdateCameraFunction(UpdateCameraFunction fn) { m_pUpdateCameraFunction = fn; }

    // 0x005e0660 (PDB: 0x005e3390)
    float GetEditCineTime() const;
    void SetEditCineTime(float time);

    int GetCurViewSplineID() const { return m_curViewSplineID; }
    void ForceCameraView(bool force) { m_forceCameraView = force; }
    const CineCamera& GetCineCamera() const { return m_cineCamera; }
    CineCamera& GetCineCamera() { return m_cineCamera; }
    CineDataInstance* GetBlockingCineDataInstance() const { return m_pBlockingCineDataInstance; }
    const SList<CineDataInstance*>& GetAmbientCines() const { return m_ambientCines; }
    SList<CineDataInstance*>& GetAmbientCines() { return m_ambientCines; }

    // 0x005e1d10 (PDB: 0x005e4a40)
    void ClearBlockingCinInstance();

    // 0x005e1540 (PDB: 0x005e4270)
    void StopAmbientCine(CineData* pCineData);

    // 0x005e1600 (PDB: 0x005e4330)
    void ApplyCineCommands(
        const CineCommands& cmds,
        CineSplineInstance* pSplineInst,
        UpdateSpec spec,
        float time,
        CineDataInstance* pCineDataInst);

    // 0x005e0710 (PDB: 0x005e3440)
    void ExpireIntervalList();
    // 0x005e0790 (PDB: 0x005e34c0)
    void UpdateIntervalListForTimeChange(float t0, float t1);
    void AddActionInterval(CineActionInterval* pInterval);

    // 0x005e1000 (PDB: 0x005e3d30)
    void SetPositions(CineDataInstance* pCineDataInst, float time);
    // 0x005e0e10 (PDB: 0x005e3b40)
    void SetFOV(CineDataInstance* pCineDataInst);

    // 0x005e0ee0 (PDB: 0x005e3c10)
    void ClearCachedSplineData(CineDataInstance* pCineDataInst);
    // 0x005e0f50 (PDB: 0x005e3c80)
    void DeleteBirthedSplineActors(CineDataInstance* pCineDataInst);
    // 0x005e0fb0 (PDB: 0x005e3ce0)
    void BirthSplineActors(CineDataInstance* pCineDataInst);

    // 0x005e18c0 (PDB: 0x005e45f0)
    void AdvanceSplinesToTime(CineDataInstance* pCineDataInst, float time, UpdateSpec spec);
    // 0x005e1980 (PDB: 0x005e46b0)
    void RegressSplineToTime(CineSplineInstance* pSplineInst, float time, CineDataInstance* pCineDataInst);
    // 0x005e1a30 (PDB: 0x005e4760)
    void RegressSplinesToTime(CineDataInstance* pCineDataInst, float time);
    // 0x005e1a80 (PDB: 0x005e47b0)
    void SetTime(CineDataInstance* pCineDataInst, float time, bool editMode, bool useStartTime);

    /* 0x00 */ bool m_blockingCinePlaying;
    /* 0x01 */ bool m_scheduleStopBlockingCine;
    /* 0x02 */ bool m_allowButtonThrough;
    /* 0x03 */ bool m_blCalledFromConsoleUI;
    /* 0x04 */ CineDataInstance* m_pBlockingCineDataInstance;
    /* 0x08 */ bool m_looping;
    /* 0x09 */ bool m_isOwner;
    /* 0x0a */ bool m_blStartBlockingCin;
    /* 0x0b */ bool m_blUseCineCamera;
    /* 0x0c */ bool m_blUseCurrentStartTime;
    /* 0x10 */ SList<CineDataInstance*> m_queuedAmbients;
    /* 0x20 */ CineCamera m_cineCamera;
    /* 0x60 */ unsigned int m_restoreCameraMode;
    /* 0x64 */ int m_curViewSplineID;
    /* 0x68 */ bool m_forceCameraView;
    /* 0x6c */ SList<CineDataInstance*> m_ambientCines;
    /* 0x70 */ CineCallbacks* m_pCineCallbacks;
    /* 0x74 */ RCPtr<CineActionInterval> m_ptrFirstInterval;
    /* 0x78 */ RCPtr<CineActionInterval> m_ptrLastInterval;
    /* 0x7c */ TuneDataResource* m_rcpCineractiveTune;
    /* 0x80 */ UpdateCameraFunction m_pUpdateCameraFunction;
};

static_assert(sizeof(CineController) == 0x90, "cdc::CineController size mismatch");

// 0x005e0a90 (PDB: 0x005e37c0)
void GetSplinePosAndVel(
    const CineThreeDSpline* pSpline,
    float time,
    Vector3* pPos,
    Vector3* pVel,
    const Matrix* pOriginMat);

// 0x005e0be0 (PDB: 0x005e3910)
void GetOneAxisXAndV(const Array<OneAxisNode*>& nodes, float time, float* pX, float* pV);

// 0x005e0cb0 (PDB: 0x005e39e0)
void GetThreeAxisXAndV(const Array<CineThreeDNode*>& nodes, float time, Vector3* pX, Vector3* pV);

// 0x005e0500 (PDB: 0x005e3230)
Euler CalcRotForVelAndRoll(const Vector3& vel, float roll);

// 0x005e05c0 (PDB: 0x005e32f0)
void AdvanceAnimToTimeWithinSegment(
    CineThreeDSplineInstance* pSplineInst,
    float t0,
    float t1,
    CineDataInstance* pCineDataInst);

// 0x005e1690 (PDB: 0x005e43c0)
void InterleavedAdvanceAnimAndApplyCineCommands(
    const Array<ConstTimeCommandPair>& pairs,
    CineSplineInstance* pSplineInst,
    float t0,
    float t1,
    UpdateSpec spec,
    CineController* pController,
    CineDataInstance* pCineDataInst);

} // namespace cdc

#endif // CDC_CINE_CONTROLLER_H
