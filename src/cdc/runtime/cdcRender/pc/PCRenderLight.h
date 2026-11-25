#ifndef CDC_RENDER_PC_PCRENDERLIGHT_H
#define CDC_RENDER_PC_PCRENDERLIGHT_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstdint>

namespace cdc {

class PCRenderLight {
public:
    PCRenderLight();
    void SetPosition(const Vector3& pos) { m_position = pos; }
    void SetColor(float r, float g, float b);
    void SetRadius(float radius) { m_radius = radius; }
    const Vector3& GetPosition() const { return m_position; }
    float GetRadius() const { return m_radius; }

private:
    Vector3 m_position;
    float m_r;
    float m_g;
    float m_b;
    float m_radius;
};

} // namespace cdc

#endif // CDC_RENDER_PC_PCRENDERLIGHT_H
