#ifndef CDC_RENDER_SHADOWMAPFOCUS_H
#define CDC_RENDER_SHADOWMAPFOCUS_H

#include "cdc/runtime/cdcMath/Math.h"

namespace cdc {

class ShadowMapFocus {
public:
    ShadowMapFocus();
    void ComputeLightProjection(const Vector3& lightDir, const Vector3& focusCenter, float radius, Matrix* outMatrix) const;

private:
    float m_nearPlane;
    float m_farPlane;
};

} // namespace cdc

#endif // CDC_RENDER_SHADOWMAPFOCUS_H
