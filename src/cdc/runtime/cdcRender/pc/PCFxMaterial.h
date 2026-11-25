#ifndef CDC_RENDER_PC_PCFXMATERIAL_H
#define CDC_RENDER_PC_PCFXMATERIAL_H

#include "cdc/runtime/cdcRender/pc/PCMaterial.h"

namespace cdc {

class PCFxMaterial : public PCMaterial {
public:
    PCFxMaterial();
    ~PCFxMaterial() override = default;

    void Bind(uint32_t passIndex) override;
    void SetAdditive(bool additive) { m_additive = additive; }

private:
    bool m_additive;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCFXMATERIAL_H
