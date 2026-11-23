#pragma once

#ifndef CDC_CINE_LOADER_H
#define CDC_CINE_LOADER_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcCine/CineSpline.h"
#include <cstddef>
#include <cstdint>

namespace cdc {

// Size: 0x14 bytes (TI: 0x5b59)
class DataLoader {
public:
    explicit DataLoader(const uint8_t* pData)
        : m_stringPointers()
        , m_pData(pData)
        , m_pCurrent(pData)
    {
    }

    ~DataLoader() = default;

    void Align(uint32_t alignment);
    const char* LoadIdentifier();
    float LoadFloat();
    int16_t LoadShort();
    int32_t LoadLong();
    uint8_t LoadByte();
    int GetOffset() const { return static_cast<int>(m_pCurrent - m_pData); }
    int LoadID() { return LoadLong(); }

    // 0x005e2f30 (PDB: 0x005e5c90)
    char* RelocateStrings();

    /* 0x00 */ Array<const char**> m_stringPointers;
    /* 0x0c */ const uint8_t* m_pData;
    /* 0x10 */ const uint8_t* m_pCurrent;
};
static_assert(sizeof(DataLoader) == 0x14, "cdc::DataLoader size mismatch");
static_assert(offsetof(DataLoader, m_pData) == 0x0c, "cdc::DataLoader::m_pData offset mismatch");
static_assert(offsetof(DataLoader, m_pCurrent) == 0x10, "cdc::DataLoader::m_pCurrent offset mismatch");

// Size: 0x18 bytes (TI: 0x5b77)
class CineLoader {
public:
    static constexpr int16_t kMarker = 0x1234;

    explicit CineLoader(const uint8_t* pData)
        : m_loader(pData)
        , m_useIntID(0)
    {
    }

    ~CineLoader() = default;

    // 0x005e3c20 (PDB: 0x005e6950)
    static CineData* LoadFromBuffer(const uint8_t* pData, bool bRelocateStrings);
    // 0x005e2960 (PDB: 0x005e56f0)
    static const char* GetCineName(const uint8_t* pData);

    char* RelocateStrings() { return m_loader.RelocateStrings(); }

    // 0x005e3a30 (PDB: 0x005e6760)
    bool LoadCineData(CineData* pCineData);
    // 0x005e38d0 (PDB: 0x005e6600)
    bool LoadCineSpline(CineSpline*& pSpline);
    bool LoadDirectorSpline(DirectorSpline* pSpline);
    bool LoadFOVSpline(FOVSpline* pSpline);
    bool LoadMasterCommandSpline(MasterCommandSpline* pSpline);
    // 0x005e3750 (PDB: 0x005e6480)
    bool LoadCineThreeDSpline(CineThreeDSpline* pSpline);
    // 0x005e3490 (PDB: 0x005e61c0)
    bool LoadCineThreeDNodes(Array<CineThreeDNode*>& nodes);
    // 0x005e2ff0 (PDB: 0x005e5d50)
    bool LoadOneAxisNodes(Array<OneAxisNode*>& nodes);
    // 0x005e3660 (PDB: 0x005e6390)
    bool LoadCommandNodes(Array<CommandNode*>& nodes);
    // 0x005e3100 (PDB: 0x005e5e60)
    bool LoadCineCommands(CineCommands& commands);
    RuntimeCineCommand* LoadCineCommand();

    /* 0x00 */ DataLoader m_loader;
    /* 0x14 */ uint8_t m_useIntID;
};
static_assert(sizeof(CineLoader) == 0x18, "cdc::CineLoader size mismatch");
static_assert(offsetof(CineLoader, m_useIntID) == 0x14, "cdc::CineLoader::m_useIntID offset mismatch");

} // namespace cdc

#endif // CDC_CINE_LOADER_H
