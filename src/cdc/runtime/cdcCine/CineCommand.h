#pragma once

#ifndef CDC_CINE_COMMAND_H
#define CDC_CINE_COMMAND_H

#include "cdc/cdcSys/Allocator.h"
#include <cstddef>

namespace cdc {

class CineCallbacks;
class CineDataInstance;
class CineSplineInstance;
class DataLoader;
class RuntimeCineCommand;

// TI: 0x5015
enum UpdateSpec {
    ONLY_UPDATE_STATE = 0,
    SCRUBBING_UPDATE = 1,
    FULL_UPDATE = 2,
};

// Size: 0x1c bytes (TI: 0x5027)
struct NodeActivateData {
    /* 0x00 */ UpdateSpec m_updateSpec;
    /* 0x04 */ float m_time;
    /* 0x08 */ CineDataInstance* m_pCineDataInstance;
    /* 0x0c */ CineCallbacks* m_pCineCallbacks;
    /* 0x10 */ bool m_blockingCinePlaying;
    /* 0x11 */ bool m_editMode;
    /* 0x14 */ int* m_curViewSplineID;
    /* 0x18 */ bool* m_scheduleStopBlockingCine;
};
static_assert(sizeof(NodeActivateData) == 0x1c, "cdc::NodeActivateData size mismatch");
static_assert(offsetof(NodeActivateData, m_curViewSplineID) == 0x14, "cdc::NodeActivateData::m_curViewSplineID offset mismatch");
static_assert(offsetof(NodeActivateData, m_scheduleStopBlockingCine) == 0x18, "cdc::NodeActivateData::m_scheduleStopBlockingCine offset mismatch");

// Size: 0x04 bytes (TI: 0x515e)
class CineCommandBase {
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

    // 0x0044e4d0 (PDB: 0x0044e290)
    virtual ~CineCommandBase() = default;

    // 0x0042ef20 (PDB: 0x00412a80)
    virtual const CineCommandBase* AsEdittime() const { return nullptr; }
    virtual CineCommandBase* AsEdittime() { return nullptr; }

    // 0x0042ef20 (PDB: 0x00412a80)
    virtual const RuntimeCineCommand* AsRuntime() const { return nullptr; }
    virtual RuntimeCineCommand* AsRuntime() { return nullptr; }
};
static_assert(sizeof(CineCommandBase) == 0x04, "cdc::CineCommandBase size mismatch");

// Size: 0x04 bytes (TI: 0x53eb)
class RuntimeCineCommand : public CineCommandBase {
public:
    ~RuntimeCineCommand() override = default;

    // 0x00412630 (PDB: 0x00411a00)
    const RuntimeCineCommand* AsRuntime() const override { return this; }
    RuntimeCineCommand* AsRuntime() override { return this; }

    virtual const char* GetName() const = 0;
    virtual void Activate(CineSplineInstance& splineInst, NodeActivateData& data) const = 0;
};
static_assert(sizeof(RuntimeCineCommand) == 0x04, "cdc::RuntimeCineCommand size mismatch");

// Size: 0x08 bytes (TI: 0x57ce)
class StringCineCommand : public RuntimeCineCommand {
public:
    StringCineCommand() : m_resource(0) {}
    ~StringCineCommand() override = default;

    int GetResource() const { return m_resource; }
    int& GetResourceRef() { return m_resource; }

    /* 0x04 */ int m_resource;
};
static_assert(sizeof(StringCineCommand) == 0x08, "cdc::StringCineCommand size mismatch");

template <typename T>
struct CineCommandCreator {
    static const char* s_name;

    static RuntimeCineCommand* Create()
    {
        return new T();
    }

    static RuntimeCineCommand* Load(DataLoader& loader);
};

// Size: 0x08 bytes (TI: 0x57fa)
class CameraSelectCineCommand : public StringCineCommand, public CineCommandCreator<CameraSelectCineCommand> {
public:
    CameraSelectCineCommand() = default;
    // 0x0044e4d0 (PDB: 0x0044f850)
    ~CameraSelectCineCommand() override = default;

    // 0x005e02b0 (PDB: 0x005e2fe0)
    const char* GetName() const override;
    // 0x005e0260 (PDB: 0x005e2f90)
    void Activate(CineSplineInstance& splineInst, NodeActivateData& data) const override;
};
static_assert(sizeof(CameraSelectCineCommand) == 0x08, "cdc::CameraSelectCineCommand size mismatch");

// 0x005e0320 (PDB: 0x005e3050 / ?RegisterBasicCineCommands@cdc@@YAXXZ)
void RegisterBasicCineCommands();

} // namespace cdc

#endif // CDC_CINE_COMMAND_H
