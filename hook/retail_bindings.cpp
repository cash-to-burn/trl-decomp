#include "cdc/runtime/cdcMath/Math.h"

// Runtime address bindings connecting decompiled src/ translation units
// directly to retail trl.exe symbols without modifying src/.

namespace cdc {

// 0x005DECB0 (PDB: 0x005E16E0 / ?Build_XYZOrder@Matrix@cdc@@QAEAAV12@ABVEuler@2@@Z)
Matrix& Matrix::Build_XYZOrder(const Euler& euler)
{
    using RetailFn = Matrix& (__thiscall*)(Matrix*, const Euler&);
    return reinterpret_cast<RetailFn>(0x005DECB0)(this, euler);
}

} // namespace cdc
