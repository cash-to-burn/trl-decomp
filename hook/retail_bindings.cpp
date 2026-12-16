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
#include "game/Save/MSSave.h"
#include "game/Save/SaveInfo.h"
#include "game/anim/anim.h"
#include "game/anim/footlockcontroller.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"
#include "game/g2/emulateg2.h"
#include "game/gameloop.h"
#include "game/input/inputsystem.h"
#include "game/pc/pclocals.h"
#include "game/player/player.h"
#include "game/player/playerik.h"
#include "game/state.h"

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

// Tier 12 EnvironmentalAwareness math bindings
Vector3* Mul3x3Vec(Vector3* out, const Matrix& m, const Vector3& v)
{
    return reinterpret_cast<Vector3* (__cdecl*)(Vector3*, const Matrix&, const Vector3&)>(0x005DD7D0)(out, m, v);
}

void InvertMatrix(Matrix* out, const Matrix& in)
{
    reinterpret_cast<void (__cdecl*)(Matrix*, const Matrix&)>(0x005DDBA0)(out, in);
}

void Mul3x3TransposeVec(Vector3* out, const Matrix& m, const Vector3& v)
{
    reinterpret_cast<void (__cdecl*)(Vector3*, const Matrix&, const Vector3&)>(0x004088B0)(out, m, v);
}

void MatrixFromEuler(Matrix* out, const Euler& euler)
{
    reinterpret_cast<Matrix& (__thiscall*)(Matrix*, const Euler&)>(0x005DECB0)(out, euler);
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

// ===========================================================================
// Tier 12 EnvironmentalAwareness runtime bindings (verified against trl.exe)
// ===========================================================================

class Body;
class Geometry;
struct TerrainGroup;
struct InterpoBlend;
struct LineProbeResult;

// 0x00455130
unsigned int INSTANCE_Query(Instance* instance, unsigned int query)
{
    return reinterpret_cast<unsigned int(__cdecl*)(Instance*, unsigned int)>(0x00455130)(instance, query);
}

// 0x00455180
void INSTANCE_Post(Instance* instance, int message, int data)
{
    reinterpret_cast<void(__cdecl*)(Instance*, int, int)>(0x00455180)(instance, message, data);
}

// 0x004553F0
Instance* INSTANCE_Find(int introUniqueID)
{
    return reinterpret_cast<Instance*(__cdecl*)(int)>(0x004553F0)(introUniqueID);
}

// 0x00444600
void FX_CheckWaterSplash(Instance* instance)
{
    reinterpret_cast<void(__cdecl*)(Instance*)>(0x00444600)(instance);
}

// 0x004E0120
void G2EulerAngles_FromMatrix(cdc::Euler* euler, cdc::Matrix* matrix, int order)
{
    reinterpret_cast<void(__cdecl*)(cdc::Euler*, cdc::Matrix*, int)>(0x004E0120)(euler, matrix, order);
}

// 0x004E1A70 (__thiscall)
Body* GEOM_GetBody(Geometry* geom)
{
    return reinterpret_cast<Body*(__thiscall*)(Geometry*)>(0x004E1A70)(geom);
}

// 0x005A4640
bool PLAYER_IsInCombat(void)
{
    return reinterpret_cast<bool(__cdecl*)()>(0x005A4640)();
}

// 0x005D4C30
bool STREAM_CheckTerrainGroupFlag(Level* level, TerrainGroup* terrainGroup)
{
    return reinterpret_cast<bool(__cdecl*)(Level*, TerrainGroup*)>(0x005D4C30)(level, terrainGroup);
}

// 0x00562400 (__thiscall)
void INTERPOBLEND_SetEdgeFlags(InterpoBlend* blend, int flags)
{
    reinterpret_cast<void(__thiscall*)(InterpoBlend*, int)>(0x00562400)(blend, flags);
}

// 0x00467AF0
void SIGNAL_InWater(Instance* instance)
{
    reinterpret_cast<void(__cdecl*)(Instance*)>(0x00467AF0)(instance);
}

// 0x00467AA0
void SIGNAL_OutOfWater(Instance* instance)
{
    reinterpret_cast<void(__cdecl*)(Instance*)>(0x00467AA0)(instance);
}

// 0x005317D0
int OBJ_CheckFamily(Instance* instance, uint16_t family)
{
    return reinterpret_cast<int(__cdecl*)(Instance*, uint16_t)>(0x005317D0)(instance, family);
}

// 0x00555DD0
bool MULTIBODY_LineProbe(
    unsigned int flags, const cdc::Vector3* start, const cdc::Vector3* end,
    LineProbeResult* result, BaseInstance* ignoreInstance)
{
    return reinterpret_cast<bool(__cdecl*)(
        unsigned int, const cdc::Vector3*, const cdc::Vector3*, LineProbeResult*, BaseInstance*)>(
        0x00555DD0)(flags, start, end, result, ignoreInstance);
}

// 0x00556060
void MULTIBODY_LegacyLineProbe(unsigned int flags, PCollideInfo* info, BaseInstance* player)
{
    reinterpret_cast<void(__cdecl*)(unsigned int, PCollideInfo*, BaseInstance*)>(0x00556060)(flags, info, player);
}

// 0x00553170
void MULTIBODY_ApplyExternalForces(
    unsigned int flags, BaseInstance* instance, Instance* targetInstance,
    const cdc::Vector3* v1, const cdc::Vector3* v2, const cdc::Vector3* v3, const cdc::Vector3* v4)
{
    reinterpret_cast<void(__cdecl*)(
        unsigned int, BaseInstance*, Instance*,
        const cdc::Vector3*, const cdc::Vector3*, const cdc::Vector3*, const cdc::Vector3*)>(
        0x00553170)(flags, instance, targetInstance, v1, v2, v3, v4);
}

// 0x005B4790
FootSupportEnum PLAYER_GetSupportFoot(void)
{
    return reinterpret_cast<FootSupportEnum(__cdecl*)()>(0x005B4790)();
}

// 0x00469A40
int SetPhysicsDropOffData(
    evPhysicsDropOffData* in, const cdc::Vector3& dir, float xOffset,
    float yOffset, float DropOffset, float slipSlope, float UpperOffset)
{
    return reinterpret_cast<int(__cdecl*)(
        evPhysicsDropOffData*, const cdc::Vector3&, float, float, float, float, float)>(
        0x00469A40)(in, dir, xOffset, yOffset, DropOffset, slipSlope, UpperOffset);
}

// 0x004252B0
void COLLIDE_UpdateAllTransformsf(BaseInstance* instance, const cdc::Vector3& offset)
{
    reinterpret_cast<void(__cdecl*)(BaseInstance*, const cdc::Vector3&)>(0x004252B0)(instance, offset);
}

// 0x00564950 (__thiscall)
float FilteredInput::GetZDir()
{
    return reinterpret_cast<float(__thiscall*)(FilteredInput*)>(0x00564950)(this);
}

// 0x00477E20 (__thiscall)
void FootLockController::RelocateLockPoint(const cdc::Vector3& offset)
{
    reinterpret_cast<void(__thiscall*)(FootLockController*, const cdc::Vector3&)>(0x00477E20)(this, offset);
}

// ============================================================================
// Tier 15 Core Gameplay retail bindings (SaveInfo / GameLoop / pclocals)
// ============================================================================

extern "C" {

// 0x004E4010
void localstr_set_language(int langId)
{
    reinterpret_cast<void(__cdecl*)(int)>(0x004E4010)(langId);
}

// 0x0044F710
void GAMELOOP_ResetGameStates(void)
{
    reinterpret_cast<void(__cdecl*)()>(0x0044F710)();
}

// 0x0044FDE0
void GAMELOOP_SetLoadingDisplay(int display)
{
    reinterpret_cast<void(__cdecl*)(int)>(0x0044FDE0)(display);
}

// 0x00451360
void GAMELOOP_ChangeMode(int newMode)
{
    reinterpret_cast<void(__cdecl*)(int)>(0x00451360)(newMode);
}

} // extern "C"

// 0x005BD990
int SAVE_GetCurrentChapter()
{
    return reinterpret_cast<int(__cdecl*)()>(0x005BD990)();
}

// 0x005BE570
void SAVE_SetLevelStartPlayTime(int chapter, uint64_t playTime)
{
    reinterpret_cast<void(__cdecl*)(int, uint64_t)>(0x005BE570)(chapter, playTime);
}

// 0x005BE6F0
void SAVE_SaveCheckpointReplayGameRewards()
{
    reinterpret_cast<void(__cdecl*)()>(0x005BE6F0)();
}

// 0x005BE7F0
void SAVE_SetCurrentChapterPercentComplete(unsigned int percent, bool updateSaved)
{
    reinterpret_cast<void(__cdecl*)(unsigned int, bool)>(0x005BE7F0)(percent, updateSaved);
}

// 0x005BE820
bool SAVE_IsCurrentChapterCompleted()
{
    return reinterpret_cast<bool(__cdecl*)()>(0x005BE820)();
}

// 0x005BE850
bool SAVE_WasChapterCompleted(int chapter)
{
    return reinterpret_cast<bool(__cdecl*)(int)>(0x005BE850)(chapter);
}

// 0x005BE8A0
bool SAVE_WasChapterTimeTrialCompleted(int chapter)
{
    return reinterpret_cast<bool(__cdecl*)(int)>(0x005BE8A0)(chapter);
}

// 0x005BE900
bool SAVE_WereAllTimeTrialsCompleted()
{
    return reinterpret_cast<bool(__cdecl*)()>(0x005BE900)();
}

// 0x005BE970
bool SAVE_WasChapterCompletedOnHard(int chapter)
{
    return reinterpret_cast<bool(__cdecl*)(int)>(0x005BE970)(chapter);
}

// 0x005BE9E0
bool SAVE_WasMansionPuzzleCompleted()
{
    return reinterpret_cast<bool(__cdecl*)()>(0x005BE9E0)();
}

// 0x005BEA00
bool SAVE_RememberPickedUpReward(int uniqueID)
{
    return reinterpret_cast<bool(__cdecl*)(int)>(0x005BEA00)(uniqueID);
}

// 0x005BEA50
void SAVE_RekillPickedUpRewards()
{
    reinterpret_cast<void(__cdecl*)()>(0x005BEA50)();
}

// 0x005BECF0
void SAVE_ClearChapterForReplay(int chapter, bool save)
{
    reinterpret_cast<void(__cdecl*)(int, bool)>(0x005BECF0)(chapter, save);
}

// 0x005BEDB0
SaveGameFlow* SAVE_GetSaveFlow(int chapter)
{
    return reinterpret_cast<SaveGameFlow*(__cdecl*)(int)>(0x005BEDB0)(chapter);
}

// 0x005C05F0
void SAVE_SaveEverythingInMemory()
{
    reinterpret_cast<void(__cdecl*)()>(0x005C05F0)();
}

// 0x005BB5C0
MSSave* MSSavePtr()
{
    return reinterpret_cast<MSSave*(__cdecl*)()>(0x005BB5C0)();
}

// ============================================================================
// Tier 16 Math3D / G2 / Spline / VM / ForceManager retail bindings
// ============================================================================

struct CameraCore;

// 0x0048DA60 (PDB: 0x0048F570 / ?CAMERA_SphereIntersectsViewVolume@@YAHPAVSphere@cdc@@PAUCameraCore@@@Z)
int CAMERA_SphereIntersectsViewVolume(cdc::Vector3* sphere, CameraCore* camera)
{
    return reinterpret_cast<int(__cdecl*)(cdc::Vector3*, CameraCore*)>(0x0048DA60)(sphere, camera);
}

// ============================================================================
// Tier 17 Player Control / Steering / CameraSupport retail bindings
// ============================================================================

// 0x004707F0 (__thiscall / AnimProcessor::CurrentBlendId)
int AnimProcessor::CurrentBlendId() const
{
    return reinterpret_cast<int(__thiscall*)(const AnimProcessor*)>(0x004707F0)(this);
}

// 0x00470860 (__thiscall / AnimProcessor::GetKeylist)
AnimFragment* AnimProcessor::GetKeylist()
{
    return reinterpret_cast<AnimFragment*(__thiscall*)(AnimProcessor*)>(0x00470860)(this);
}

// 0x00470C30 (__thiscall / AnimProcessor::EnableController)
void AnimProcessor::EnableController(int seg, int type)
{
    reinterpret_cast<void(__thiscall*)(AnimProcessor*, int, int)>(0x00470C30)(this, seg, type);
}

// 0x00470DD0 (__thiscall / AnimProcessor::DisableController)
void AnimProcessor::DisableController(int seg, int type)
{
    reinterpret_cast<void(__thiscall*)(AnimProcessor*, int, int)>(0x00470DD0)(this, seg, type);
}

// 0x00470E10 (__thiscall / AnimProcessor::IsControllerActive)
bool AnimProcessor::IsControllerActive(int seg, int type)
{
    return reinterpret_cast<bool(__thiscall*)(AnimProcessor*, int, int)>(0x00470E10)(this, seg, type);
}

// 0x00475490 (__thiscall / AnimProcessor::GetKeyframeNumber)
int AnimProcessor::GetKeyframeNumber()
{
    return reinterpret_cast<int(__thiscall*)(AnimProcessor*)>(0x00475490)(this);
}

// 0x004775F0 (__thiscall / AnimProcessor::InterpDisableController)
void AnimProcessor::InterpDisableController(int seg, int type, float duration)
{
    reinterpret_cast<void(__thiscall*)(AnimProcessor*, int, int, float)>(0x004775F0)(this, seg, type, duration);
}

// 0x004DEC80 (__cdecl / G2EmulationSetInterpController_Vector)
void G2EmulationSetInterpController_Vector(
    Instance* instance, int segment, int type, cdc::Vector3* vec, int Frames, int Data)
{
    reinterpret_cast<void(__cdecl*)(Instance*, int, int, cdc::Vector3*, int, int)>(0x004DEC80)(
        instance, segment, type, vec, Frames, Data);
}

// 0x004E3C50 (__thiscall / InputSystem::GetAxisValue)
float InputSystem::GetAxisValue(int axis)
{
    return reinterpret_cast<float(__thiscall*)(InputSystem*, int)>(0x004E3C50)(this, axis);
}

// 0x00564940 (__thiscall / FilteredInput::IsStandardGround)
bool FilteredInput::IsStandardGround() const
{
    return reinterpret_cast<bool(__thiscall*)(const FilteredInput*)>(0x00564940)(this);
}

// 0x005796B0 (__thiscall / FilteredInput::SetFacing)
void FilteredInput::SetFacing(float angle, bool force)
{
    reinterpret_cast<void(__thiscall*)(FilteredInput*, float, bool)>(0x005796B0)(this, angle, force);
}

// 0x0058A120 (__thiscall / FilteredInput::Update)
void FilteredInput::Update(float analogX, float analogY)
{
    reinterpret_cast<void(__thiscall*)(FilteredInput*, float, float)>(0x0058A120)(this, analogX, analogY);
}
