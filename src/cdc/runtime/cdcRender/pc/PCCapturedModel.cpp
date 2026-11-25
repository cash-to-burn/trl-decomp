#include "cdc/runtime/cdcRender/pc/PCCapturedModel.h"

namespace cdc {

PCCapturedModel::PCCapturedModel(PCRenderModel* model)
    : m_model(model)
{
}

void PCCapturedModel::DrawCaptured(uint32_t passFlags)
{
    if (m_model) {
        m_model->Draw(nullptr, 0u, passFlags);
    }
}

} // namespace cdc
