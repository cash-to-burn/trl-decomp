#ifndef CDC_RENDER_PC_SHARED_PCSTATEMANAGER_H
#define CDC_RENDER_PC_SHARED_PCSTATEMANAGER_H

#include <cstdint>

namespace cdc {

class PCStateManager {
public:
    PCStateManager();
    void Reset();
    void SetRenderState(uint32_t state, uint32_t value);
    uint32_t GetRenderState(uint32_t state) const;
    void SetCullMode(uint32_t mode);
    void SetAlphaBlend(bool enable, uint32_t srcBlend, uint32_t dstBlend);

private:
    static const uint32_t MAX_RENDER_STATES = 256;
    uint32_t m_renderStates[MAX_RENDER_STATES];
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCSTATEMANAGER_H
