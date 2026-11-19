#include "log.h"

#include <cstdarg>
#include <cstdio>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"

// Runtime address bindings connecting decompiled src/ translation units
// directly to retail trl.exe symbols without modifying src/.

namespace cdc {

// 0x005DECB0 (PDB: 0x005E16E0 / ?Build_XYZOrder@Matrix@cdc@@QAEAAV12@ABVEuler@2@@Z)
Matrix& Matrix::Build_XYZOrder(const Euler& euler)
{
    using RetailFn = Matrix& (__thiscall*)(Matrix*, const Euler&);
    return reinterpret_cast<RetailFn>(0x005DECB0)(this, euler);
}

// 0x00423FF0 (PDB: 0x00423060 / ??Lcdc@@YA?AVVector3@0@ABV10@0@Z)
Vector3 operator%(const Vector3& a, const Vector3& b)
{
    Vector3 out;
    Cross3(&out, a, b);
    return out;
}

} // namespace cdc

// 0x00424130 (PDB: 0x004231A0 / ?GetTriangle@Mesh@@QAEXPAUMTriangle@@PBUIndexedFace@@@Z)
void Mesh::GetTriangle(MTriangle* out, const IndexedFace* face)
{
    using RetailFn = void(__thiscall*)(Mesh*, MTriangle*, const IndexedFace*);
    reinterpret_cast<RetailFn>(0x00424130)(this, out, face);
}

// 0x004019C0 (PDB: 0x004019F0 / ?getScratchAddr@@YAPAXH@Z)
void* getScratchAddr(int size)
{
    using RetailFn = void*(__cdecl*)(int);
    return reinterpret_cast<RetailFn>(0x004019C0)(size);
}

// 0x004019F0 (PDB: 0x00401A20 / ?popScratchAddr@@YAXH@Z)
void popScratchAddr(int size)
{
    using RetailFn = void(__cdecl*)(int);
    reinterpret_cast<RetailFn>(0x004019F0)(size);
}

// 0x00552E70 (PDB: 0x00554E70 / ?MULTIBODY_PrintWarning@@YAXPBDZZ)
void MULTIBODY_PrintWarning(const char* fmt, ...)
{
    char buf[512];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    HookLog("MULTIBODY_PrintWarning: %s", buf);
}
