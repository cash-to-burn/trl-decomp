#ifndef CDC_RENDER_PC_FSFX_PCRENDEREFFECT_H
#define CDC_RENDER_PC_FSFX_PCRENDEREFFECT_H

#include <cstddef>
#include <cstdint>

namespace cdc {

class PCEffectManager;

class PCRenderEffect {
public:
    virtual ~PCRenderEffect() = default;
    virtual void BeginFrame() {}
    virtual void EndFrame() {}
    virtual void BeginScene() {}
    virtual void EndScene() {}
    virtual void AddDrawable(void* drawable) { (void)drawable; }
    virtual void AddParameters(const void* params) { (void)params; }
};
static_assert(sizeof(PCRenderEffect) == 0x04, "cdc::PCRenderEffect size mismatch");

class PCInternalResource {
public:
    virtual ~PCInternalResource() = default;
    virtual void OnCreateDevice() {}
    virtual void OnDestroyDevice() {}
};
static_assert(sizeof(PCInternalResource) == 0x04, "cdc::PCInternalResource size mismatch");

} // namespace cdc

#endif // CDC_RENDER_PC_FSFX_PCRENDEREFFECT_H
