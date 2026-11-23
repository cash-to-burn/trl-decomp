#pragma once

#ifndef CDC_CINE_MANAGER_H
#define CDC_CINE_MANAGER_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/cdcSys/RCObject.h"
#include "cdc/runtime/cdcCine/CineSpline.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

// Size: 0x10 bytes (TI: 0x58cd)
class CineManager {
public:
    typedef Array<RCPtr<CineData>> CineDataList;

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

    static CineManager* s_pInstance;

    CineManager();
    // 0x005e3fe0 (PDB: 0x005e6d10)
    ~CineManager();

    // 0x005e3f60 (PDB: 0x005e6c90)
    static CineManager* Create();
    // 0x005e4090 (PDB: 0x005e6dc0)
    static void Destroy();

    void Clear() { m_cineDataList.clear(); }
    uint32_t GetCineDataCount() const { return m_cineDataList.size; }
    CineData* GetCineData(uint32_t i) const { return m_cineDataList[i].Get(); }

    // 0x005e3d90 (PDB: 0x005e6ac0)
    CineData* FindCineData(const char* name);
    // 0x005e40e0 (PDB: 0x005e6e10)
    void AddCineData(CineData* pCineData);
    // 0x005e4050 (PDB: 0x005e6d80)
    void RemoveCineData(CineData* pCineData);

    void UseLocalizedStringTable(bool bUse) { m_bUseLocalizedStringTable = bUse; }
    bool UseLocalizedStringTable() const { return m_bUseLocalizedStringTable; }

    /* 0x00 */ CineDataList m_cineDataList;
    /* 0x0c */ bool m_bUseLocalizedStringTable;
};
static_assert(sizeof(CineManager) == 0x10, "cdc::CineManager size mismatch");
static_assert(offsetof(CineManager, m_bUseLocalizedStringTable) == 0x0c, "cdc::CineManager::m_bUseLocalizedStringTable offset mismatch");

} // namespace cdc

#endif // CDC_CINE_MANAGER_H
