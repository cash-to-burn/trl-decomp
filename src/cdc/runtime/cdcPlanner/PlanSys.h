#pragma once

#ifndef CDC_PLANNER_PLANSYS_H
#define CDC_PLANNER_PLANSYS_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cfloat>
#include <cstddef>
#include <cstdint>

namespace cdc {

constexpr float kPlanAtomSize = 8.0f;
constexpr float kPlanGridElemSize = 96.0f;
constexpr float kPlanDesiredMaxHeadHeight = 576.0f;
constexpr float kPlanDesiredMaxStepHeight = 192.0f;
constexpr int kPlanMaxHeadElems = 6;
constexpr int kPlanMaxStepElems = 2;
constexpr float kPlanMaxHeadHeight = 576.0f;
constexpr float kPlanMaxStepHeight = 192.0f;
constexpr float kPlanMaxFloat = FLT_MAX;
constexpr float kPlanMinFloat = -FLT_MAX;

// Size: 0x04 bytes (TI: 0x3ce6)
struct BasePtr {
    /* 0x00 */ char* m_basePtr;

    BasePtr() : m_basePtr(nullptr) {}
    explicit BasePtr(char* ptr) : m_basePtr(ptr) {}
};
static_assert(sizeof(BasePtr) == 0x04, "cdc::BasePtr size mismatch");

// Size: 0x04 bytes (TI: 0x3d39) — length-prefixed compact array (count stored at m_data[-4])
template <typename T>
struct SArray {
    /* 0x00 */ T* m_data;

    SArray() : m_data(nullptr) {}

    int size() const
    {
        if (m_data == nullptr) {
            return 0;
        }
        return *(reinterpret_cast<const int*>(m_data) - 1);
    }

    bool empty() const
    {
        return size() == 0;
    }

    void clear()
    {
        if (m_data != nullptr) {
            Alloc::Default()->Free(reinterpret_cast<char*>(m_data) - 4);
            m_data = nullptr;
        }
    }

    void allocate(int count)
    {
        clear();
        if (count <= 0) {
            return;
        }
        char* raw = static_cast<char*>(
            Alloc::Default()->Alloc(static_cast<unsigned int>(4 + count * static_cast<int>(sizeof(T))), kMemTagDefault));
        *reinterpret_cast<int*>(raw) = count;
        m_data = reinterpret_cast<T*>(raw + 4);
        for (int i = 0; i < count; ++i) {
            new (&m_data[i]) T();
        }
    }

    T& operator[](int idx) { return m_data[idx]; }
    const T& operator[](int idx) const { return m_data[idx]; }
};

// Size: 0x20 bytes (TI: 0x11a6)
struct alignas(16) Box {
    /* 0x00 */ Vector3 m_min;
    /* 0x10 */ Vector3 m_max;

    bool operator==(const Box& other) const
    {
        return m_min.x == other.m_min.x && m_min.y == other.m_min.y && m_min.z == other.m_min.z &&
               m_max.x == other.m_max.x && m_max.y == other.m_max.y && m_max.z == other.m_max.z;
    }
};
static_assert(sizeof(Box) == 0x20, "cdc::Box size mismatch");

// Size: 0x20 bytes (TI: 0x3d0a)
struct alignas(16) LineSegment {
    /* 0x00 */ Vector3 m_v0;
    /* 0x10 */ Vector3 m_v1;
};
static_assert(sizeof(LineSegment) == 0x20, "cdc::LineSegment size mismatch");

// Size: 0x04 bytes (TI: 0x3cf2)
class PlanLog {
public:
    virtual ~PlanLog() = default;
    virtual void LogString(const char* str) = 0;
};
static_assert(sizeof(PlanLog) == 0x04, "cdc::PlanLog size mismatch");

// 0x005f56b0 (PDB: 0x005f8510)
void AddPlanLog(PlanLog* pLog);
// 0x005f56d0 (PDB: 0x005f8530)
void DeleteAllPlanLogs();

} // namespace cdc

#endif // CDC_PLANNER_PLANSYS_H
