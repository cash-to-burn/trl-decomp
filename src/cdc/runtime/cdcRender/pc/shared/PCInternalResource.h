#ifndef CDC_RENDER_PC_SHARED_PCINTERNALRESOURCE_H
#define CDC_RENDER_PC_SHARED_PCINTERNALRESOURCE_H

#include <cstddef>
#include <cstdint>

namespace cdc {

class PCInternalResource {
public:
    virtual ~PCInternalResource();
    virtual void OnCreateDevice();
    virtual void OnDestroyDevice();
};
static_assert(sizeof(PCInternalResource) == 0x04, "cdc::PCInternalResource size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCINTERNALRESOURCE_H
