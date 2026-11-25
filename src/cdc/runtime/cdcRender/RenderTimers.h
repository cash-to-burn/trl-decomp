#ifndef CDC_RENDER_RENDERTIMERS_H
#define CDC_RENDER_RENDERTIMERS_H

#include <cstdint>

namespace cdc {

class RenderTimers {
public:
    RenderTimers();
    void Reset();
    void BeginPass(uint32_t passIndex);
    void EndPass(uint32_t passIndex);
    float GetPassMS(uint32_t passIndex) const;

private:
    static const uint32_t MAX_PASSES = 16;
    float m_passMS[MAX_PASSES];
};

} // namespace cdc

#endif // CDC_RENDER_RENDERTIMERS_H
