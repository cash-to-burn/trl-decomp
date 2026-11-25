#include "cdc/runtime/cdcRender/pc/pcrendermodel.h"

namespace cdc {

PCRenderModel::PCRenderModel()
    : m_meshCount(0)
{
}

void PCRenderModel::Draw(const Matrix* boneMatrices, uint32_t boneCount, uint32_t passFlags)
{
    (void)boneMatrices;
    (void)boneCount;
    (void)passFlags;
}

} // namespace cdc
