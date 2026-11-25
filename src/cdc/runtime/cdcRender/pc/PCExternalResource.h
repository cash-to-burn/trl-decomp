#ifndef CDC_RENDER_PC_PCEXTERNALRESOURCE_H
#define CDC_RENDER_PC_PCEXTERNALRESOURCE_H

#include <cstdint>

namespace cdc {

class PCExternalResource {
public:
    PCExternalResource();
    virtual ~PCExternalResource() = default;
    virtual void Release();

    void AddRef() { ++m_refCount; }
    uint32_t GetRefCount() const { return m_refCount; }

protected:
    uint32_t m_refCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCEXTERNALRESOURCE_H
