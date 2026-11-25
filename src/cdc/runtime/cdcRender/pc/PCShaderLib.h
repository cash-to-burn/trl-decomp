#ifndef CDC_RENDER_PC_PCSHADERLIB_H
#define CDC_RENDER_PC_PCSHADERLIB_H

#include "cdc/runtime/cdcRender/pc/PCExternalResource.h"

namespace cdc {

class PCShaderLib : public PCExternalResource {
public:
    PCShaderLib(const void* data, uint32_t sizeBytes);
    ~PCShaderLib() override = default;

    const void* GetData() const { return m_data; }
    uint32_t GetSizeBytes() const { return m_sizeBytes; }

private:
    const void* m_data;
    uint32_t m_sizeBytes;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCSHADERLIB_H
