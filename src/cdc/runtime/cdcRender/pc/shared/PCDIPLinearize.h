#ifndef CDC_RENDER_PC_SHARED_PCDIPLINEARIZE_H
#define CDC_RENDER_PC_SHARED_PCDIPLINEARIZE_H

#include <cstdint>

namespace cdc {

class PCDIPLinearize {
public:
    PCDIPLinearize();
    void Reset();
    void RecordDraw(uint32_t primCount);
    uint32_t GetDrawCount() const { return m_drawCount; }
    uint32_t GetPrimCount() const { return m_primCount; }

private:
    uint32_t m_drawCount;
    uint32_t m_primCount;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCDIPLINEARIZE_H
