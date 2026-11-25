#ifndef CDC_RENDER_PC_SHARED_PCRENDERTIMERS_H
#define CDC_RENDER_PC_SHARED_PCRENDERTIMERS_H

#include <cstdint>

namespace cdc {

class PCRenderTimers {
public:
    PCRenderTimers();
    void BeginFrame();
    void EndFrame();
    double GetLastFrameMS() const { return m_lastFrameMS; }

private:
    double m_lastFrameMS;
    uint32_t m_frameCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCRENDERTIMERS_H
