#include "cdc/runtime/cdcRender/pc/shared/PCShaderBinary.h"

namespace cdc {

PCShaderBinary::PCShaderBinary(const uint32_t* bytecode, uint32_t sizeBytes)
    : m_bytecode(bytecode)
    , m_sizeBytes(sizeBytes)
{
}

} // namespace cdc
