#include "cdc/runtime/cdcRender/pc/fsfx/PCFeedbackEffect.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

namespace cdc {

// PDB: 0x0061c510
PCFeedbackEffect::PCFeedbackEffect(PCEffectManager* manager)
    : m_manager(manager)
    , m_feedbackTexture(nullptr)
    , m_feedbackSurface(nullptr)
    , m_active(false)
    , m_hasPrevFrame(false)
    , m_pad16{0, 0}
    , m_alpha(0.0f)
    , m_zoomX(1.0f)
    , m_zoomY(1.0f)
    , m_offsetX(0.0f)
    , m_offsetY(0.0f)
    , m_r(1.0f)
    , m_g(1.0f)
    , m_b(1.0f)
    , m_width(0)
    , m_height(0)
    , m_flags(0)
{
}

// PDB: 0x0061c550
void PCFeedbackEffect::OnCreateDevice()
{
    m_hasPrevFrame = false;
}

// PDB: 0x0061c560
void PCFeedbackEffect::AddParameters(const void* params)
{
    if (!params) {
        return;
    }
    const float* f = static_cast<const float*>(params);
    m_alpha = f[0];
    m_zoomX = f[1];
    m_zoomY = f[2];
    m_active = (m_alpha > 0.0f);
}

// PDB: 0x0061c6a0
void PCFeedbackEffect::EndFrame()
{
    if (!m_active) {
        m_hasPrevFrame = false;
    }
    m_active = false;
}

// PDB: 0x0061c710
void PCFeedbackEffect::BeginScene()
{
}

// PDB: 0x0061c750
void PCFeedbackEffect::OnDestroyDevice()
{
    m_feedbackTexture = nullptr;
    m_feedbackSurface = nullptr;
    m_hasPrevFrame = false;
}

// PDB: 0x0061c770
void PCFeedbackEffect::EndScene()
{
    if (!m_active || !m_manager) {
        return;
    }
    if (m_hasPrevFrame) {
        m_manager->DrawQuad(0.0f, 0.0f, 1.0f, 1.0f);
    }
    m_hasPrevFrame = true;
}

} // namespace cdc
