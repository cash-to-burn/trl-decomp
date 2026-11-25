#ifndef CDC_RENDER_PC_PCCAPTUREDMODEL_H
#define CDC_RENDER_PC_PCCAPTUREDMODEL_H

#include "cdc/runtime/cdcRender/pc/pcrendermodel.h"

namespace cdc {

class PCCapturedModel {
public:
    explicit PCCapturedModel(PCRenderModel* model);
    ~PCCapturedModel() = default;

    void DrawCaptured(uint32_t passFlags);

private:
    PCRenderModel* m_model;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCCAPTUREDMODEL_H
