#ifndef CDC_RENDER_PC_SHARED_PCDRAWABLE_H
#define CDC_RENDER_PC_SHARED_PCDRAWABLE_H

#include <cstdint>

namespace cdc {

class PCDrawable {
public:
    virtual ~PCDrawable() = default;
    virtual void Draw(uint32_t passFlags) = 0;
    virtual float GetSortKey() const { return m_sortKey; }

protected:
    float m_sortKey = 0.0f;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCDRAWABLE_H
