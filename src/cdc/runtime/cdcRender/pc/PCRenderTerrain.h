#ifndef CDC_RENDER_PC_PCRENDERTERRAIN_H
#define CDC_RENDER_PC_PCRENDERTERRAIN_H

#include "cdc/runtime/cdcRender/pc/PCExternalResource.h"

namespace cdc {

class PCRenderTerrain : public PCExternalResource {
public:
    PCRenderTerrain();
    ~PCRenderTerrain() override = default;

    void Draw(uint32_t passFlags);
    void SetGroupCount(uint32_t count) { m_groupCount = count; }
    uint32_t GetGroupCount() const { return m_groupCount; }

private:
    uint32_t m_groupCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCRENDERTERRAIN_H
