#include "cdc/runtime/cdcRender/Culling/Primitives.h"

namespace cdc {

bool Cull_SphereInFrustum(const CullFrustum& frustum, const CullSphere& sphere)
{
    for (int i = 0; i < 6; ++i) {
        const Vector3& p = frustum.planes[i];
        float d = p.x * sphere.center.x + p.y * sphere.center.y + p.z * sphere.center.z + p.w;
        if (d < -sphere.radius) {
            return false;
        }
    }
    return true;
}

bool Cull_BoxInFrustum(const CullFrustum& frustum, const CullBox& box)
{
    for (int i = 0; i < 6; ++i) {
        const Vector3& p = frustum.planes[i];
        float px = (p.x >= 0.0f) ? box.maxBounds.x : box.minBounds.x;
        float py = (p.y >= 0.0f) ? box.maxBounds.y : box.minBounds.y;
        float pz = (p.z >= 0.0f) ? box.maxBounds.z : box.minBounds.z;
        if (p.x * px + p.y * py + p.z * pz + p.w < 0.0f) {
            return false;
        }
    }
    return true;
}

} // namespace cdc
