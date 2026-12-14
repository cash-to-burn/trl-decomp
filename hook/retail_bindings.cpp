#include "log.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <windows.h>

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcRender/pc/shared/PCDeviceManager.h"
#include "game/Multibody/collision/CollideBoxAndBox.h"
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

// Retail PCDeviceManager bindings for rnd_d3d.cpp startup/shutdown wrappers
PCDeviceManager* PCDeviceManager::CreateInstance()
{
    using RetailFn = PCDeviceManager* (__cdecl*)();
    return reinterpret_cast<RetailFn>(0x00415EB0)();
}

void PCDeviceManager::DestroyInstance()
{
    using RetailFn = void (__cdecl*)();
    reinterpret_cast<RetailFn>(0x00415E60)();
}

bool PCDeviceManager::CreateDevice(const PCVideoConfig* config)
{
    using RetailFn = bool (__thiscall*)(PCDeviceManager*, const PCVideoConfig*);
    return reinterpret_cast<RetailFn>(0x00EC5F80)(this, config);
}

// 0x005D9A00 (cdc::Alloc::Init)
void Alloc::Init()
{
    reinterpret_cast<void (__cdecl*)()>(0x005D9A00)();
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

// 0x004019E0 (PDB: 0x00401A10 / ?getScratchLeft@@YAHXZ)
int getScratchLeft()
{
    using RetailFn = int(__cdecl*)();
    return reinterpret_cast<RetailFn>(0x004019E0)();
}

// 0x004019F0 (PDB: 0x00401A20 / ?popScratchAddr@@YAXH@Z)
void popScratchAddr(int size)
{
    using RetailFn = void(__cdecl*)(int);
    reinterpret_cast<RetailFn>(0x004019F0)(size);
}

namespace {

volatile LONG g_mbWarningCount = 0;

void LogRateLimitedWarning(const char* prefix, const char* fmt, va_list args)
{
    const LONG n = InterlockedIncrement(&g_mbWarningCount);
    if (n > 20 && n != 100 && n != 1000 && n != 10000 && n != 100000) {
        return;
    }

    char buf[512];
    std::vsnprintf(buf, sizeof(buf), fmt, args);
    size_t len = std::strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
    HookLog("%s (#%ld): %s", prefix, static_cast<long>(n), buf);
}

} // namespace

// 0x00552E70 (PDB: 0x00554E70 / ?MULTIBODY_PrintWarning@@YAXPBDZZ)
void MULTIBODY_PrintWarning(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    LogRateLimitedWarning("MULTIBODY_PrintWarning", fmt, args);
    va_end(args);
}

// External diagnostics handler used by SweepAndPrune.cpp / MultibodySystem.cpp (0x00552E70)
void MB_Warning(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    LogRateLimitedWarning("MB_Warning", fmt, args);
    va_end(args);
}

// 0x004DEE60 (no-op `ret` in retail release build / ?DEBUG_DrawLine@@YAXHHHABVVector3@cdc@@0@Z)
void DEBUG_DrawLine(
    int /*r*/,
    int /*g*/,
    int /*b*/,
    const cdc::Vector3& /*start*/,
    const cdc::Vector3& /*end*/)
{
}

// 0x005060A0 (PDB: 0x004FAD10 / ?ComputeSkewedBasis@@YAXPAVVector3@cdc@@0ABV12@@Z)
// Retail uses an MSVC WPO/LTCG custom register convention (esi=n, edi=u, [ebp+8]=v),
// so we reproduce its exact orthonormal basis construction here.
void ComputeSkewedBasis(cdc::Vector3* u, cdc::Vector3* v, const cdc::Vector3& n)
{
    if (std::fabs(n.z) > 0.5f) {
        *u = cdc::Vector3::Make(2.0f * n.z, n.z, -(2.0f * n.x + n.y), 0.0f);
    } else if (std::fabs(n.y) > 0.5f) {
        *u = cdc::Vector3::Make(n.y, -(2.0f * n.z + n.x), 2.0f * n.y, 0.0f);
    } else {
        *u = cdc::Vector3::Make(-(2.0f * n.y + n.z), 2.0f * n.x, n.x, 0.0f);
    }
    u->Normalize3();
    cdc::Cross3(v, n, *u);
}

// ===========================================================================
// Tier 5 Pipe3d runtime bindings (all verified __cdecl in retail trl.exe)
// ===========================================================================

struct BaseInstance;

// 0x004068E0 (DRAW_AnimateAndScroll)
void DRAW_AnimateAndScroll(void* scrollInfo, void* animatedInfo)
{
    using RetailFn = void(__cdecl*)(void*, void*);
    reinterpret_cast<RetailFn>(0x004068E0)(scrollInfo, animatedInfo);
}

// 0x004556C0 (PDB: 0x00456D00 / ?INSTANCE_GetFadeValue@@YAMPAUBaseInstance@@@Z)
float INSTANCE_GetFadeValue(BaseInstance* instance)
{
    using RetailFn = float(__cdecl*)(BaseInstance*);
    return reinterpret_cast<RetailFn>(0x004556C0)(instance);
}

struct StreamUnit;
struct Level;

// 0x005D4400 (PDB: 0x005D6EC0 / ?STREAM_GetStreamUnitWithID@@YAPAUStreamUnit@@H@Z)
extern "C" StreamUnit* STREAM_GetStreamUnitWithID(int streamUnitID)
{
    using RetailFn = StreamUnit*(__cdecl*)(int);
    return reinterpret_cast<RetailFn>(0x005D4400)(streamUnitID);
}

// 0x005D43C0 (PDB: 0x005D6E80 / ?STREAM_GetLevelWithID@@YAPAULevel@@H@Z)
extern "C" Level* STREAM_GetLevelWithID(int streamUnitID)
{
    using RetailFn = Level*(__cdecl*)(int);
    return reinterpret_cast<RetailFn>(0x005D43C0)(streamUnitID);
}

namespace cdc {
class RenderFSEffect;
}

// ===========================================================================
// Tier 6 DrawGroupController runtime binding (verified __cdecl in retail trl.exe)
// ===========================================================================

struct Instance;
struct Object;
struct DRAWVERTEX;
struct DRAWSPRITE;

// 0x00455EA0 (PDB: 0x00457520 / ?INSTANCE_HideUnhideDrawGroup@@YAXPAUInstance@@HH@Z)
void INSTANCE_HideUnhideDrawGroup(Instance* instance, int group, int hide)
{
    using RetailFn = void(__cdecl*)(Instance*, int, int);
    reinterpret_cast<RetailFn>(0x00455EA0)(instance, group, hide);
}

// ===========================================================================
// Tier 11 FXDraw runtime bindings (all verified __cdecl in retail trl.exe)
// ===========================================================================

// 0x00405E30
void DRAW_DrawQuads(int blendMode, int tpageid, DRAWVERTEX* verts, int count)
{
    reinterpret_cast<void(__cdecl*)(int, int, DRAWVERTEX*, int)>(0x00405E30)(blendMode, tpageid, verts, count);
}

// 0x00405FE0
void DRAW_DrawSprites(int blendMode, int tpageid, DRAWSPRITE* sprites, int count)
{
    reinterpret_cast<void(__cdecl*)(int, int, DRAWSPRITE*, int)>(0x00405FE0)(blendMode, tpageid, sprites, count);
}

// 0x00406230
void DRAW_DrawQuads2DForceSort(int blendMode, int tpageid, DRAWVERTEX* verts, int count, float sortZ)
{
    reinterpret_cast<void(__cdecl*)(int, int, DRAWVERTEX*, int, float)>(0x00406230)(blendMode, tpageid, verts, count, sortZ);
}

// 0x00406630
void DRAW_DrawTriangles(int blendMode, int tpageid, DRAWVERTEX* verts, int count)
{
    reinterpret_cast<void(__cdecl*)(int, int, DRAWVERTEX*, int)>(0x00406630)(blendMode, tpageid, verts, count);
}

// 0x00406930
void DRAW_DrawFSFX(cdc::RenderFSEffect* effect, float intensity)
{
    reinterpret_cast<void(__cdecl*)(cdc::RenderFSEffect*, float)>(0x00406930)(effect, intensity);
}

// 0x00406AE0
void DRAW_DrawQuads2D(int blendMode, int tpageid, DRAWVERTEX* verts, int count)
{
    reinterpret_cast<void(__cdecl*)(int, int, DRAWVERTEX*, int)>(0x00406AE0)(blendMode, tpageid, verts, count);
}

// 0x00406B10
void DRAW_DrawQuads2DNoZbuffer(int blendMode, int tpageid, DRAWVERTEX* verts, int count)
{
    reinterpret_cast<void(__cdecl*)(int, int, DRAWVERTEX*, int)>(0x00406B10)(blendMode, tpageid, verts, count);
}

// 0x004368F0
int FX_GetTexture(Object* obj, int modelIdx, int texIdx)
{
    return reinterpret_cast<int(__cdecl*)(Object*, int, int)>(0x004368F0)(obj, modelIdx, texIdx);
}

// 0x00455130
int INSTANCE_Query(Instance* instance, int query)
{
    return reinterpret_cast<int(__cdecl*)(Instance*, int)>(0x00455130)(instance, query);
}

// 0x00425720
void INSTANCE_GetMarkerMatrix(Instance* instance, int markerId, cdc::Matrix* out, int flags)
{
    reinterpret_cast<void(__cdecl*)(Instance*, int, cdc::Matrix*, int)>(0x00425720)(instance, markerId, out, flags);
}
