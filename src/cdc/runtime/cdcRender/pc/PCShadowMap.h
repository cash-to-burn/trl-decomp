#ifndef CDC_RENDER_PC_PCSHADOWMAP_H
#define CDC_RENDER_PC_PCSHADOWMAP_H

#include "cdc/runtime/cdcRender/pc/PCProjectedBase.h"

namespace cdc {

class PCShadowMap : public PCProjectedBase {
public:
    explicit PCShadowMap(uint32_t resolution);
    ~PCShadowMap() override = default;

    void BeginProject() override;
    void EndProject() override;
    uint32_t GetResolution() const { return m_resolution; }

private:
    uint32_t m_resolution;
    float m_depthBias;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCSHADOWMAP_H
