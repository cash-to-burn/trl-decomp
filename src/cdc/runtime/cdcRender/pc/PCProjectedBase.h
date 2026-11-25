#ifndef CDC_RENDER_PC_PCPROJECTEDBASE_H
#define CDC_RENDER_PC_PCPROJECTEDBASE_H

#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcRender/pc/shared/PCRenderTarget.h"

namespace cdc {

class PCProjectedBase {
public:
    PCProjectedBase();
    virtual ~PCProjectedBase() = default;

    void SetProjectionMatrix(const Matrix& mat) { m_projMatrix = mat; }
    const Matrix& GetProjectionMatrix() const { return m_projMatrix; }
    virtual void BeginProject();
    virtual void EndProject();

protected:
    Matrix m_projMatrix;
    PCRenderTarget* m_target;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCPROJECTEDBASE_H
