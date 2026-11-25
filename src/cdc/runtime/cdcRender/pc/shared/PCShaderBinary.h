#ifndef CDC_RENDER_PC_SHARED_PCSHADERBINARY_H
#define CDC_RENDER_PC_SHARED_PCSHADERBINARY_H

#include <cstdint>

namespace cdc {

class PCShaderBinary {
public:
    PCShaderBinary(const uint32_t* bytecode, uint32_t sizeBytes);
    const uint32_t* GetBytecode() const { return m_bytecode; }
    uint32_t GetSizeBytes() const { return m_sizeBytes; }

private:
    const uint32_t* m_bytecode;
    uint32_t m_sizeBytes;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCSHADERBINARY_H
