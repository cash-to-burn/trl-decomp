#ifndef CDC_RENDER_PC_SHARED_PCPIXELSHADER_H
#define CDC_RENDER_PC_SHARED_PCPIXELSHADER_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"
#include "cdc/runtime/cdcRender/pc/shared/PCShaderBinary.h"

namespace cdc {

class PCPixelShader : public PCInternalResource {
public:
    explicit PCPixelShader(const PCShaderBinary* binary);
    ~PCPixelShader() override = default;

    void OnCreateDevice() override;
    void OnDestroyDevice() override;
    void* GetD3DShader() const { return m_d3dShader; }

private:
    const PCShaderBinary* m_binary;
    void* m_d3dShader;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCPIXELSHADER_H
