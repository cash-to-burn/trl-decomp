#ifndef CDC_RENDER_PC_SHARED_PCVERTEXSHADER_H
#define CDC_RENDER_PC_SHARED_PCVERTEXSHADER_H

#include "cdc/runtime/cdcRender/pc/shared/PCInternalResource.h"
#include "cdc/runtime/cdcRender/pc/shared/PCShaderBinary.h"

namespace cdc {

class PCVertexShader : public PCInternalResource {
public:
    explicit PCVertexShader(const PCShaderBinary* binary); // PDB: 0x00ed05f0
    ~PCVertexShader() override = default;

    void OnCreateDevice() override;                        // PDB: 0x00ed0630
    void OnDestroyDevice() override;                       // PDB: 0x00ecc6e0
    void* GetD3DShader() const { return m_d3dShader; }

private:
    const PCShaderBinary* m_binary;
    void* m_d3dShader;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCVERTEXSHADER_H
