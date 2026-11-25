#include "cdc/runtime/cdcRender/ShadowMapFocus.h"

#include <cstring>

namespace cdc {

ShadowMapFocus::ShadowMapFocus()
    : m_nearPlane(1.0f)
    , m_farPlane(5000.0f)
{
}

void ShadowMapFocus::ComputeLightProjection(
    const Vector3& lightDir, const Vector3& focusCenter, float radius, Matrix* outMatrix) const
{
    (void)lightDir;
    (void)focusCenter;
    (void)radius;
    (void)m_nearPlane;
    (void)m_farPlane;
    if (!outMatrix) {
        return;
    }
    std::memset(outMatrix, 0, sizeof(Matrix));
    outMatrix->col0.x = 1.0f;
    outMatrix->col1.y = 1.0f;
    outMatrix->col2.z = 1.0f;
    outMatrix->col3.w = 1.0f;
}

} // namespace cdc
