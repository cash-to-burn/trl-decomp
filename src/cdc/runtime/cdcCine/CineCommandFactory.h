#pragma once

#ifndef CDC_CINE_COMMAND_FACTORY_H
#define CDC_CINE_COMMAND_FACTORY_H

#include "cdc/cdcSys/Allocator.h"
#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcCine/CineCommand.h"
#include <cstddef>

namespace cdc {

class DataLoader;

// Size: 0x0c bytes (TI: 0x57fc)
struct CineCommandEntry {
    /* 0x00 */ const char* m_pCommandName;
    /* 0x04 */ RuntimeCineCommand* (*m_pCreateFunction)();
    /* 0x08 */ RuntimeCineCommand* (*m_pLoadFunction)(DataLoader&);
};
static_assert(sizeof(CineCommandEntry) == 0x0c, "cdc::CineCommandEntry size mismatch");

// Size: 0x0c bytes (TI: 0x578e)
class CineCommandFactory {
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

    CineCommandFactory() = default;
    ~CineCommandFactory() = default;

    // 0x005e0330 (PDB: 0x005e3060)
    static CineCommandFactory* Create();
    // 0x005e0380 (PDB: 0x005e30b0)
    static void Destroy();

    RuntimeCineCommand* CreateCineCommandByName(const char* name);
    // 0x005e03e0 (PDB: 0x005e3110)
    RuntimeCineCommand* LoadCineCommand(DataLoader& loader);

    void AddEntry(
        const char* name,
        RuntimeCineCommand* (*createFn)(),
        RuntimeCineCommand* (*loadFn)(DataLoader&))
    {
        CineCommandEntry entry;
        entry.m_pCommandName = name;
        entry.m_pCreateFunction = createFn;
        entry.m_pLoadFunction = loadFn;
        m_entries.push_back(entry);
    }

    /* 0x00 */ Array<CineCommandEntry> m_entries;

    static CineCommandFactory* s_pInstance; // 0x0115f9d4
};
static_assert(sizeof(CineCommandFactory) == 0x0c, "cdc::CineCommandFactory size mismatch");

// 0x005e02c0 (PDB: 0x005e2ff0)
template <typename T>
inline void RegisterCineCommand()
{
    CineCommandFactory::s_pInstance->AddEntry(
        T::s_name,
        &CineCommandCreator<T>::Create,
        &CineCommandCreator<T>::Load);
}

} // namespace cdc

#endif // CDC_CINE_COMMAND_FACTORY_H
