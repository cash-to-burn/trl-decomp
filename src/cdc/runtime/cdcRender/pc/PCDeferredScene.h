#ifndef CDC_RENDER_PC_PCDEFERREDSCENE_H
#define CDC_RENDER_PC_PCDEFERREDSCENE_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstdint>

namespace cdc {

class PCDrawable;

class PCDeferredScene {
public:
    PCDeferredScene();
    void BeginScene(const Matrix& viewMatrix, const Matrix& projMatrix);
    void EndScene();
    void AddDrawable(PCDrawable* drawable);
    uint32_t GetDrawableCount() const { return m_drawableCount; }

private:
    Matrix m_viewMatrix;
    Matrix m_projMatrix;
    uint32_t m_drawableCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCDEFERREDSCENE_H
