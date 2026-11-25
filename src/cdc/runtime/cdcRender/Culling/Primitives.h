#ifndef CDC_RENDER_CULLING_PRIMITIVES_H
#define CDC_RENDER_CULLING_PRIMITIVES_H

#include "cdc/runtime/cdcMath/Math.h"

namespace cdc {

struct CullSphere {
    Vector3 center;
    float radius;
};

struct CullBox {
    Vector3 minBounds;
    Vector3 maxBounds;
};

struct CullFrustum {
    Vector3 planes[6];
};

bool Cull_SphereInFrustum(const CullFrustum& frustum, const CullSphere& sphere);
bool Cull_BoxInFrustum(const CullFrustum& frustum, const CullBox& box);

} // namespace cdc

#endif // CDC_RENDER_CULLING_PRIMITIVES_H
