#ifndef CDC_RENDER_PC_PCRENDERDEVICE_H
#define CDC_RENDER_PC_PCRENDERDEVICE_H

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"
#include "cdc/runtime/cdcRender/pc/pclightmanager.h"
#include "cdc/runtime/cdcRender/pc/shared/PCBufferManager.h"
#include "cdc/runtime/cdcRender/pc/shared/PCShaderManager.h"
#include "cdc/runtime/cdcRender/pc/shared/PCStateManager.h"

namespace cdc {

class RenderDevice {
public:
    virtual ~RenderDevice() = default;
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void Clear(uint32_t color, float depth) = 0;
};

class PCRenderDevice : public RenderDevice {
public:
    PCRenderDevice();
    ~PCRenderDevice() override = default;

    void BeginFrame() override;
    void EndFrame() override;
    void Clear(uint32_t color, float depth) override;

    PCBufferManager& GetBufferManager() { return m_bufferManager; }
    PCShaderManager& GetShaderManager() { return m_shaderManager; }
    PCStateManager& GetStateManager() { return m_stateManager; }
    PCLightManager& GetLightManager() { return m_lightManager; }
    PCEffectManager& GetEffectManager() { return m_effectManager; }

private:
    PCBufferManager m_bufferManager;
    PCShaderManager m_shaderManager;
    PCStateManager m_stateManager;
    PCLightManager m_lightManager;
    PCEffectManager m_effectManager;
    uint32_t m_frameIndex;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCRENDERDEVICE_H
