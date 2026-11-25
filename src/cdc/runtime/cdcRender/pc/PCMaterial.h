#ifndef CDC_RENDER_PC_PCMATERIAL_H
#define CDC_RENDER_PC_PCMATERIAL_H

#include "cdc/runtime/cdcRender/pc/PCExternalResource.h"
#include "cdc/runtime/cdcRender/pc/pctexture.h"

namespace cdc {

class PCMaterial : public PCExternalResource {
public:
    PCMaterial();
    ~PCMaterial() override = default;

    void SetDiffuseTexture(PCTexture* tex) { m_diffuseTex = tex; }
    void SetNormalTexture(PCTexture* tex) { m_normalTex = tex; }
    void SetBlendMode(uint32_t mode) { m_blendMode = mode; }
    uint32_t GetBlendMode() const { return m_blendMode; }
    virtual void Bind(uint32_t passIndex);

protected:
    PCTexture* m_diffuseTex;
    PCTexture* m_normalTex;
    uint32_t m_blendMode;
    uint32_t m_materialFlags;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCMATERIAL_H
