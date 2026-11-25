#include "cdc/runtime/cdcRender/pc/fsfx/PCEffectManager.h"

#include "cdc/runtime/cdcRender/pc/fsfx/PCBloomEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCColorDOFEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCFeedbackEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCFinishEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCNoiseEffect.h"
#include "cdc/runtime/cdcRender/pc/fsfx/PCWaterEffect.h"

#include <cstring>

namespace cdc {

PCEffectManager::PCEffectManager()
    : m_bloomEffect(nullptr)
    , m_finishEffect(nullptr)
    , m_noiseEffect(nullptr)
    , m_waterEffect(nullptr)
    , m_feedbackEffect(nullptr)
    , m_colorDofEffect(nullptr)
    , m_fullSceneTarget(nullptr)
    , m_halfSceneTarget(nullptr)
    , m_quarterSceneTargetA(nullptr)
    , m_quarterSceneTargetB(nullptr)
    , m_quadVB(nullptr)
    , m_width(0)
    , m_height(0)
    , m_enabled(true)
    , m_buffersCreated(false)
    , m_pad4e{0, 0}
    , m_reserved{0, 0, 0, 0}
{
    std::memset(m_effects, 0, sizeof(m_effects));
}

PCEffectManager::~PCEffectManager()
{
    for (int i = 0; i < 6; ++i) {
        delete m_effects[i];
        m_effects[i] = nullptr;
    }
    m_bloomEffect = nullptr;
    m_finishEffect = nullptr;
    m_noiseEffect = nullptr;
    m_waterEffect = nullptr;
    m_feedbackEffect = nullptr;
    m_colorDofEffect = nullptr;
}

// PDB: 0x004702f0
void PCEffectManager::BeginFrame()
{
}

// PDB: 0x0061aab0
void PCEffectManager::BeginScene()
{
    for (int i = 0; i < 6; ++i) {
        if (m_effects[i]) {
            m_effects[i]->BeginScene();
        }
    }
}

// PDB: 0x0061aaf0
void PCEffectManager::AddDrawable(void* drawable)
{
    for (int i = 0; i < 6; ++i) {
        if (m_effects[i]) {
            m_effects[i]->AddDrawable(drawable);
        }
    }
}

// PDB: 0x0061ab30
void PCEffectManager::AddParameters(int effectType, const void* params)
{
    if (effectType >= 0 && effectType < 6 && m_effects[effectType]) {
        m_effects[effectType]->AddParameters(params);
    }
}

// PDB: 0x0061aba0
void PCEffectManager::AddWaterParameters(const void* params)
{
    if (m_waterEffect) {
        m_waterEffect->AddParameters(params);
    }
}

// PDB: 0x0061aaa0
void PCEffectManager::DrawWaterEffect()
{
    if (m_waterEffect) {
        m_waterEffect->EndScene();
    }
}

// PDB: 0x0061abb0
void PCEffectManager::PrepareDoFTexture()
{
    if (m_colorDofEffect) {
        m_colorDofEffect->PrepareDoFTexture();
    }
}

// PDB: 0x0061abd0
void PCEffectManager::EndScene()
{
    if (!m_enabled) {
        return;
    }
    for (int i = 0; i < 6; ++i) {
        if (m_effects[i]) {
            m_effects[i]->EndScene();
        }
    }
}

// PDB: 0x0061ac20
void PCEffectManager::UpdateTime(float dt)
{
    if (m_waterEffect) {
        m_waterEffect->UpdateTime(dt);
    }
}

// PDB: 0x0061ac30
void PCEffectManager::Gaussian3x3(void* srcTex, void* dstSurf)
{
    (void)srcTex;
    (void)dstSurf;
}

// PDB: 0x0061b010
void PCEffectManager::DownSample(void* srcTex, void* dstSurf)
{
    (void)srcTex;
    (void)dstSurf;
}

// PDB: 0x0061b3a0
void PCEffectManager::CreateBuffers(uint32_t width, uint32_t height)
{
    m_width = width;
    m_height = height;
    m_buffersCreated = (width > 0 && height > 0);
}

// PDB: 0x0061b430
void PCEffectManager::DrawQuad(float u0, float v0, float u1, float v1)
{
    (void)u0;
    (void)v0;
    (void)u1;
    (void)v1;
}

} // namespace cdc
