#ifndef CDC_RENDER_PC_PCRENDERMODEL_H
#define CDC_RENDER_PC_PCRENDERMODEL_H

#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcRender/pc/PCExternalResource.h"

namespace cdc {

class PCRenderModel : public PCExternalResource {
public:
    PCRenderModel();
    ~PCRenderModel() override = default;

    void Draw(const Matrix* boneMatrices, uint32_t boneCount, uint32_t passFlags);
    void SetMeshCount(uint32_t count) { m_meshCount = count; }
    uint32_t GetMeshCount() const { return m_meshCount; }

private:
    uint32_t m_meshCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCRENDERMODEL_H
