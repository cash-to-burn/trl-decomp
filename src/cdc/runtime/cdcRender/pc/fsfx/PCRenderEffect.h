#ifndef CDC_RENDER_PC_FSFX_PCRENDEREFFECT_H
#define CDC_RENDER_PC_FSFX_PCRENDEREFFECT_H

#include "cdc/runtime/cdcRender/RenderFSEffect.h"
#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

class PCEffectManager;
class PCRenderContext;
class PCDrawable;
class PCDeviceTexture;
class PCBufferTexture;

// Retail vtable @ 0x00f08840 (single virtual slot: scalar deleting destructor @ 0x00616d90)
// PDB size: 0x04
class PCRenderEffect {
public:
    virtual ~PCRenderEffect() = default;

protected:
    // Retail: 0x006171b0 (PDB: 0x00619cc0 / ?BlendColor@PCRenderEffect@cdc@@KAXAAIIM@Z)
    static void BlendColor(uint32_t& dst, uint32_t src, float weight);

    // Retail: 0x00617280 (PDB: 0x00619d90 / ?BlendPalette@PCRenderEffect@cdc@@KAXPAEPBEM@Z)
    static void BlendPalette(uint8_t* dst, const uint8_t* src, float weight);
};
static_assert(sizeof(PCRenderEffect) == 0x04, "cdc::PCRenderEffect size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCRENDEREFFECT_H
