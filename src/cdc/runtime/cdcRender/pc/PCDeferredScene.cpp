#include "cdc/runtime/cdcRender/pc/PCDeferredScene.h"

#include <cstring>

namespace cdc {

PCDeferredScene::PCDeferredScene()
    : m_drawableCount(0)
{
    std::memset(&m_viewMatrix, 0, sizeof(m_viewMatrix));
    std::memset(&m_projMatrix, 0, sizeof(m_projMatrix));
}

void PCDeferredScene::BeginScene(const Matrix& viewMatrix, const Matrix& projMatrix)
{
    m_viewMatrix = viewMatrix;
    m_projMatrix = projMatrix;
    m_drawableCount = 0;
}

void PCDeferredScene::EndScene()
{
}

void PCDeferredScene::AddDrawable(PCDrawable* drawable)
{
    if (drawable) {
        ++m_drawableCount;
    }
}

} // namespace cdc
