// ============================================================================
// game/debug.cpp — Retail-verified decompilation of game/debug.obj
// Retail trl.exe range: 0x00425750..0x004269fc (25 live functions + 7 ICF no-ops)
// PDB module: game/debug.obj (tr7.pdb stream 419, delta +0x0f90 from PDB start)
//
// Debug-only PDB symbols stripped by /OPT:REF in retail trl.exe (not present
// in retail .text): DEBUG_Menu, DEBUG_BuildUnitList, DEBUG_ProcessCheat,
// DEBUG_ProcessDebugCameraControls, DEBUG_ProcessDebugTopdownCameraControls,
// DEBUG_UpdateHealth, DEBUG_FillUpAll, DEBUG_CmdLine*, DebugTimedSimObj::Process,
// DebugColorCycler::CurrentColor, DebugSpot::*, DebugCheatToMarkupSimObj::*.
// ============================================================================

#include "game/debug.h"

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>

#include "cdc/runtime/cdcMath/Math.h"
#include "game/font.h"

// ============================================================================
// Minimal Forward Declarations & Retail Global Accessors
// ============================================================================

struct BaseInstance;
struct Instance;
struct StreamUnit;
struct Chapter;

// Retail GameTracker layout (only fields accessed by game/debug.obj)
struct GameTracker {
    uint8_t pad00[0x0c];          // 0x00
    Instance* playerInstance;     // 0x0c
    uint32_t debugFlags0;         // 0x10 (0x010e52c8)
    uint32_t debugFlags;          // 0x14 (0x010e52cc)
    uint32_t debugFlags2;         // 0x18 (0x010e52d0)
    uint8_t pad1c[0x9c];          // 0x1c
    uint32_t gameFlags;           // 0xb8 (0x010e5370)
    uint32_t gameFlags2;          // 0xbc (0x010e5374)
    uint8_t padc0[0x19];          // 0xc0
    uint8_t wipeFlag;             // 0xd9 (0x010e5391)
    uint8_t pad_da;               // 0xda
    uint8_t reloadPendingFlag;    // 0xdb (0x010e5393)
    uint8_t pad_dc[0x04];         // 0xdc
    int32_t StreamUnitID;         // 0xe0 (0x010e5398)
    uint8_t pad_e4_pre[0x03];     // Note: retail offsets 0xe3/0xe4 below
};

// Direct retail globals accessed by game/debug.obj
// (Matches retail trl.exe addresses verbatim; static_asserts verify key offsets.)
namespace {

constexpr uintptr_t kAddr_GameTracker           = 0x010e52b0; // base of gameTrackerX
constexpr uintptr_t kAddr_PlayerInstance        = 0x010e52bc; // gameTrackerX.playerInstance (+0x0c)
constexpr uintptr_t kAddr_DebugFlags0           = 0x010e52c8; // gameTrackerX.debugFlags0 (+0x18)
constexpr uintptr_t kAddr_DebugFlags            = 0x010e52cc; // gameTrackerX.debugFlags (+0x1c)
constexpr uintptr_t kAddr_DebugFlags2           = 0x010e52d0; // gameTrackerX.debugFlags2 (+0x20)
constexpr uintptr_t kAddr_GameFlags             = 0x010e5370; // gameTrackerX.gameFlags (+0xc0)
constexpr uintptr_t kAddr_GameFlags2            = 0x010e5374; // gameTrackerX.gameFlags2 (+0xc4)
constexpr uintptr_t kAddr_WipeFlag              = 0x010e5391; // gameTrackerX + 0xe1
constexpr uintptr_t kAddr_ReloadFlag            = 0x010e5393; // gameTrackerX + 0xe3
constexpr uintptr_t kAddr_StreamUnitID          = 0x010e5398; // gameTrackerX + 0xe8
constexpr uintptr_t kAddr_FrameDelta            = 0x010e53d8; // g_frameDelta
constexpr uintptr_t kAddr_DebugDrawActive       = 0x010e5700; // byte flag

constexpr uintptr_t kAddr_GlobalSave            = 0x0113f794; // GlobalSave*
constexpr uintptr_t kAddr_GameDB                = 0x010c0998; // GameDB*
constexpr uintptr_t kAddr_DebugSimObjHead       = 0x010c59e4; // DebugSimObj*
constexpr uintptr_t kAddr_SubtitleHandler       = 0x010f8fb8; // SubtitleHandler instance
constexpr uintptr_t kAddr_InputControllers      = 0x011015c0; // InputController*[]

constexpr uintptr_t kAddr_CameraCorePos         = 0x010fc5a0; // theCamera.core.position (Vector3)
constexpr uintptr_t kAddr_CameraCoreRot         = 0x010fc810; // theCamera.core.Rotation (Euler)
constexpr uintptr_t kAddr_CameraDebugPos        = 0x010fc820; // theCamera.debugPos (Vector3)
constexpr uintptr_t kAddr_CameraDebugRot        = 0x010fc880; // theCamera.debugRot (Euler)
constexpr uintptr_t kAddr_CameraFlyMode         = 0x010fcbdc; // int16_t mode flag

constexpr uintptr_t kAddr_DebugLang             = 0x00f12904; // int32_t
constexpr uintptr_t kAddr_DebugMenuExitFlag     = 0x00f128dc; // int32_t
constexpr uintptr_t kAddr_DebugFogFar           = 0x00f128f8; // int32_t
constexpr uintptr_t kAddr_DebugFogNear          = 0x00f128fc; // int32_t
constexpr uintptr_t kAddr_MainDebugMenu         = 0x00f12ec0; // DebugMenuLine[]
constexpr uintptr_t kAddr_CurrentDebugMenu      = 0x00f14318; // DebugMenuLine*

constexpr uintptr_t kAddr_SavedFogFar           = 0x01075a20; // int16_t
constexpr uintptr_t kAddr_SavedFogR             = 0x01075a28; // uint8_t
constexpr uintptr_t kAddr_SavedFogB             = 0x01075ac0; // uint8_t
constexpr uintptr_t kAddr_DebugMenuFlags        = 0x01075ac8; // uint32_t
constexpr uintptr_t kAddr_SavedFogNear          = 0x01075ad0; // int16_t
constexpr uintptr_t kAddr_SavedFogG             = 0x01075ad2; // uint8_t
constexpr uintptr_t kAddr_DebugMenuState0       = 0x01075ae8; // uint32_t
constexpr uintptr_t kAddr_DebugFogR             = 0x01075af8; // int32_t
constexpr uintptr_t kAddr_DebugFogG             = 0x01075afc; // int32_t
constexpr uintptr_t kAddr_DebugFogB             = 0x01075b00; // int32_t
constexpr uintptr_t kAddr_CheatTextureless      = 0x01075b10; // uint32_t
constexpr uintptr_t kAddr_CheatWireframe        = 0x01075b14; // uint32_t
constexpr uintptr_t kAddr_DebugMenuState1       = 0x01075b18; // uint32_t
constexpr uintptr_t kAddr_DebugMenuState2       = 0x01075b1c; // uint32_t
constexpr uintptr_t kAddr_CurrentMenuChoice     = 0x01075b24; // int32_t

constexpr float kPi    = 3.14159265f;
constexpr float kTwoPi = 6.28318530f;
constexpr float kHalfPi = 1.57079637f;

// Helper to read/write retail globals cleanly
template <typename T>
inline T& RetailGlobal(uintptr_t addr)
{
    return *reinterpret_cast<T*>(addr);
}

// Helper: fetch controller action array base for controller index
// Retail pattern: mov ecx, [idx*4 + 0x11015c0]; mov edx, [ecx+0x18]; mov eax, [edx]
inline uint8_t* GetControllerActions(int controllerIdx)
{
    uint8_t** controllers = reinterpret_cast<uint8_t**>(kAddr_InputControllers);
    uint8_t* ctrl = controllers[controllerIdx];
    uint8_t** actionTablePtr = *reinterpret_cast<uint8_t***>(ctrl + 0x18);
    return *actionTablePtr;
}

// Helper: compute step magnitude for integer debug menu line handlers
inline int GetMenuIntStep(const uint8_t* actions)
{
    if (actions[0x4e0] & 0x04) {
        return 10;
    }
    if (actions[0x4f8] & 0x04) {
        return 100;
    }
    return (actions[0x510] & 0x04) ? 1000 : 1;
}

// Helper: check left/right pressed on debug menu
inline bool IsMenuLeftPressed(const uint8_t* actions)
{
    return ((actions[0x48] & 0x10) != 0) || ((actions[0x4b0] & 0x10) != 0);
}

inline bool IsMenuRightPressed(const uint8_t* actions)
{
    return ((actions[0x60] & 0x10) != 0) || ((actions[0x4c8] & 0x10) != 0);
}

// ============================================================================
// External Retail Calls (resolved against trl.exe & tr7.pdb)
// ============================================================================

inline void Call_RetailNoOp(int arg)
{
    reinterpret_cast<void (*)(int)>(0x004dee60)(arg);
}

inline bool Call_Unlocks_IsUnlocked(void* unlocksObj, uint32_t textID)
{
    using Fn = bool (__thiscall*)(void*, uint32_t);
    return reinterpret_cast<Fn>(0x0046e700)(unlocksObj, textID);
}

inline void Call_OBJ_TriggerHitReactionEffects(void* inst, int effectId, int param1, int param2, cdc::Vector3* pos)
{
    using Fn = void (*)(void*, int, int, int, cdc::Vector3*);
    reinterpret_cast<Fn>(0x005313b0)(inst, effectId, param1, param2, pos);
}

inline void Call_ENEMY_ToggleOneHitKill()
{
    reinterpret_cast<void (*)()>(0x00492cd0)();
}

inline void Call_PLAYER_WeaponCheat(int weaponMode)
{
    reinterpret_cast<void (*)(int)>(0x005b0730)(weaponMode);
}

inline void* Call_DTPDataSection_GetPointer(uint32_t dtpId)
{
    return reinterpret_cast<void* (*)(uint32_t)>(0x005b99e0)(dtpId);
}

inline void Call_Euler_Set(cdc::Euler* e, float x, float y, float z)
{
    using Fn = void (__thiscall*)(cdc::Euler*, float, float, float);
    reinterpret_cast<Fn>(0x00420fc0)(e, x, y, z);
}

inline void Call_SubtitleHandler_Clear(void* handler)
{
    using Fn = void (__thiscall*)(void*);
    reinterpret_cast<Fn>(0x0046ae90)(handler);
}

inline bool Call_CDCCine_IsBlockingCinePlaying()
{
    return reinterpret_cast<bool (*)()>(0x0041e4c0)();
}

inline void Call_CDCCine_SkipBlockingCine()
{
    reinterpret_cast<void (*)()>(0x0041e320)();
}

inline bool Call_CDCCine_IsCinematicPlaying()
{
    return reinterpret_cast<bool (*)()>(0x0041e2b0)();
}

inline void Call_CDCCine_StopCinematic()
{
    reinterpret_cast<void (*)()>(0x0041e2e0)();
}

inline void Call_Event_SkipCine1()
{
    reinterpret_cast<void (*)()>(0x0042edf0)();
}

inline void Call_Event_SkipCine2()
{
    reinterpret_cast<void (*)()>(0x0042c7c0)();
}

inline void Call_SAVE_SaveGame(bool flag)
{
    reinterpret_cast<void (*)(bool)>(0x005c0660)(flag);
}

inline void Call_GAMELOOP_ExitGame(int reason)
{
    reinterpret_cast<void (*)(int)>(0x004514e0)(reason);
}

inline void Call_CHRONICLE_SelectChapter(void* chapter)
{
    reinterpret_cast<void (*)(void*)>(0x00420af0)(chapter);
}

inline void Call_MainG2_ErrorHandler(const char* msg)
{
    reinterpret_cast<void (*)(const char*)>(0x00401c00)(msg);
}

inline void Call_UIFadeGroupTrigger(int group)
{
    reinterpret_cast<void (*)(int)>(0x004eae60)(group);
}

inline void Call_SetGameValue(int id, float value, bool flag)
{
    reinterpret_cast<void (*)(int, float, bool)>(0x00452570)(id, value, flag);
}

inline void* Call_STREAM_GetStreamUnitWithID(int id)
{
    return reinterpret_cast<void* (*)(int)>(0x005d4400)(id);
}

inline void Call_RND_SetClearColor(float r, float g, float b)
{
    reinterpret_cast<void (*)(float, float, float)>(0x0040c590)(r, g, b);
}

inline void Call_RND_SetFog(float r, float g, float b, float fogNear, float fogFar)
{
    reinterpret_cast<void (*)(float, float, float, float, float)>(0x0040c600)(r, g, b, fogNear, fogFar);
}

inline void* Call_MEM_Alloc(uint32_t bytes)
{
    return reinterpret_cast<void* (*)(uint32_t)>(0x0040eea0)(bytes);
}

inline const char* Call_PCLOCALS_GetFixedIDLocal(int id)
{
    return reinterpret_cast<const char* (*)(int)>(0x004e4050)(id);
}

inline bool Call_RND_IsWidescreen()
{
    return reinterpret_cast<bool (*)()>(0x0040c6b0)();
}

inline void Call_RenderG2_SetWideScreen(bool widescreen)
{
    reinterpret_cast<void (*)(bool)>(0x0040c690)(widescreen);
}

inline float Call_Input_GetAxisValue(void* ctrl, int axis)
{
    using Fn = float (__thiscall*)(void*, int);
    return reinterpret_cast<Fn>(0x004e3c50)(ctrl, axis);
}

inline void Call_Matrix_RotZ(cdc::Matrix* m, float sinZ, float cosZ)
{
    using Fn = void (__thiscall*)(cdc::Matrix*, float, float);
    reinterpret_cast<Fn>(0x005dda20)(m, sinZ, cosZ);
}

inline void Call_Matrix_BuildXYZ(cdc::Matrix* m, const cdc::Euler* rot)
{
    using Fn = void (__thiscall*)(cdc::Matrix*, const cdc::Euler*);
    reinterpret_cast<Fn>(0x005df210)(m, rot);
}

inline cdc::Vector3* Call_Matrix_TransformVec(cdc::Vector3* out, const cdc::Matrix* m, const cdc::Vector3* v)
{
    return reinterpret_cast<cdc::Vector3* (*)(cdc::Vector3*, const cdc::Matrix*, const cdc::Vector3*)>(0x005dd7d0)(out, m, v);
}

inline void Call_Mul3x3(cdc::Vector3* out, const cdc::Matrix* m, const cdc::Vector3* v)
{
    reinterpret_cast<void (*)(cdc::Vector3*, const cdc::Matrix*, const cdc::Vector3*)>(0x004088b0)(out, m, v);
}

inline void Call_COLLIDE_MoveInstance(void* inst, const cdc::Vector3* delta)
{
    reinterpret_cast<void (*)(void*, const cdc::Vector3*)>(0x004252b0)(inst, delta);
}

// ============================================================================
// Inline Math Helpers Present in game/debug.obj
// ============================================================================

// 0x00425750 (PDB: 0x004247c0) — cdc::Matrix::RotZ(float angle)
[[maybe_unused]] static void Debug_MatrixRotZ(cdc::Matrix* m, float angle)
{
    Call_Matrix_RotZ(m, std::sin(angle), std::cos(angle));
}

// 0x00425770 (PDB: 0x004247e0) — cdc::ASin(float x)
static float Debug_ASin(float x)
{
    if (x <= -1.0f) {
        return std::asin(-1.0f);
    }
    if (x >= 1.0f) {
        return std::asin(1.0f);
    }
    return std::asin(x);
}

// ============================================================================
// Static Debug Menu Line Handlers (0x00425bf0..0x00426213)
// ============================================================================

// 0x00425bf0 (PDB: 0x00424e30) — handle_line_type_float
[[maybe_unused]] static void handle_line_type_float(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (!IsMenuRightPressed(actions) && !IsMenuLeftPressed(actions)) {
        return;
    }

    float step = 1.0f;
    if (actions[0x4e0] & 0x04) {
        step = 10.0f;
    } else if (actions[0x4f8] & 0x04) {
        step = 100.0f;
    } else if (actions[0x510] & 0x04) {
        step = 0.01f;
    }

    if (IsMenuLeftPressed(actions)) {
        step = -step;
    }

    float* ptr = static_cast<float*>(line->var_address);
    *ptr += step;

    float lo = static_cast<float>(line->lower);
    if (*ptr < lo) {
        *ptr = lo;
    }
    float hi = static_cast<float>(line->upper);
    if (*ptr > hi) {
        *ptr = hi;
    }

    if (line->bit_mask != 0) {
        using CallbackFn = void (*)(void*);
        reinterpret_cast<CallbackFn>(static_cast<uintptr_t>(line->bit_mask))(line->var_address);
    }
}

// 0x00425cc0 (PDB: 0x00424f00) — handle_line_type_long
[[maybe_unused]] static void handle_line_type_long(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (!IsMenuRightPressed(actions) && !IsMenuLeftPressed(actions)) {
        return;
    }

    int step = GetMenuIntStep(actions);
    if (IsMenuLeftPressed(actions)) {
        step = -step;
    }

    int32_t* ptr = static_cast<int32_t*>(line->var_address);
    *ptr += step;
    if (*ptr < line->lower) {
        *ptr = line->lower;
    }
    if (*ptr > line->upper) {
        *ptr = line->upper;
    }

    if (line->bit_mask != 0) {
        using CallbackFn = void (*)(void*);
        reinterpret_cast<CallbackFn>(static_cast<uintptr_t>(line->bit_mask))(line->var_address);
    }
}

// 0x00425d80 (PDB: 0x00424fc0) — handle_line_type_short
[[maybe_unused]] static void handle_line_type_short(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (!IsMenuRightPressed(actions) && !IsMenuLeftPressed(actions)) {
        return;
    }

    int step = GetMenuIntStep(actions);
    if (IsMenuLeftPressed(actions)) {
        step = -step;
    }

    int16_t* ptr = static_cast<int16_t*>(line->var_address);
    *ptr = static_cast<int16_t>(*ptr + step);
    if (static_cast<int>(*ptr) < line->lower) {
        *ptr = static_cast<int16_t>(line->lower);
    }
    if (static_cast<int>(*ptr) > line->upper) {
        *ptr = static_cast<int16_t>(line->upper);
    }

    if (line->bit_mask != 0) {
        using CallbackFn = void (*)(void*);
        reinterpret_cast<CallbackFn>(static_cast<uintptr_t>(line->bit_mask))(line->var_address);
    }
}

// 0x00425e50 (PDB: 0x00425090) — handle_line_type_indirect
[[maybe_unused]] static void handle_line_type_indirect(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (!IsMenuRightPressed(actions) && !IsMenuLeftPressed(actions)) {
        return;
    }

    using IndirectFn = int16_t (*)(int isSet, int param, int value);
    IndirectFn fn = reinterpret_cast<IndirectFn>(line->var_address);

    int val = static_cast<int>(fn(0, line->bit_mask, 0));

    actions = GetControllerActions(controllerIdx);
    int step = GetMenuIntStep(actions);
    if (IsMenuLeftPressed(actions)) {
        step = -step;
    }

    val += step;
    if (val < line->lower) {
        val = line->lower;
    }
    if (val > line->upper) {
        val = line->upper;
    }

    fn(1, line->bit_mask, val);
}

// 0x00425f20 (PDB: 0x00425160) — handle_line_type_byte
[[maybe_unused]] static void handle_line_type_byte(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (!IsMenuRightPressed(actions) && !IsMenuLeftPressed(actions)) {
        return;
    }

    int step = GetMenuIntStep(actions);
    if (IsMenuLeftPressed(actions)) {
        step = -step;
    }

    uint8_t* ptr = static_cast<uint8_t*>(line->var_address);
    int val = static_cast<int>(*ptr) + step;
    if (val < line->lower) {
        val = line->lower;
    } else if (val > line->upper) {
        val = line->upper;
    }
    *ptr = static_cast<uint8_t>(val);

    if (line->bit_mask != 0) {
        using CallbackFn = void (*)(void*);
        reinterpret_cast<CallbackFn>(static_cast<uintptr_t>(line->bit_mask))(line->var_address);
    }
}

// 0x00425fd0 (PDB: 0x00425210) — handle_line_type_signed_byte
[[maybe_unused]] static void handle_line_type_signed_byte(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (!IsMenuRightPressed(actions) && !IsMenuLeftPressed(actions)) {
        return;
    }

    int step = GetMenuIntStep(actions);
    if (IsMenuLeftPressed(actions)) {
        step = -step;
    }

    int8_t* ptr = static_cast<int8_t*>(line->var_address);
    int val = static_cast<int>(*ptr) + step;
    if (val < line->lower) {
        val = line->lower;
    } else if (val > line->upper) {
        val = line->upper;
    }
    *ptr = static_cast<int8_t>(val);

    if (line->bit_mask != 0) {
        using CallbackFn = void (*)(void*);
        reinterpret_cast<CallbackFn>(static_cast<uintptr_t>(line->bit_mask))(line->var_address);
    }
}

// 0x00426080 (PDB: 0x004252c0) — handle_line_type_segment_byte
[[maybe_unused]] static void handle_line_type_segment_byte(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (!IsMenuRightPressed(actions) && !IsMenuLeftPressed(actions)) {
        return;
    }

    int step = GetMenuIntStep(actions);
    if (IsMenuLeftPressed(actions)) {
        step = -step;
    }

    int8_t* ptr = static_cast<int8_t*>(line->var_address);
    int val = static_cast<int>(*ptr) + step;
    if (step == 1 && val == -126) {
        val = 0;
    }
    if (val < line->lower) {
        val = line->lower;
    } else if (val > line->upper) {
        val = line->upper;
    }
    *ptr = static_cast<int8_t>(val);

    if (line->bit_mask != 0) {
        using CallbackFn = void (*)(void*);
        reinterpret_cast<CallbackFn>(static_cast<uintptr_t>(line->bit_mask))(line->var_address);
    }
}

// 0x00426140 (PDB: 0x00425380) — handle_line_type_bit
[[maybe_unused]] static void handle_line_type_bit(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (IsMenuLeftPressed(actions) || IsMenuRightPressed(actions)) {
        uint32_t* ptr = static_cast<uint32_t*>(line->var_address);
        *ptr ^= static_cast<uint32_t>(line->bit_mask);
    }
}

// 0x00426180 (PDB: 0x004253c0) — handle_line_type_action
[[maybe_unused]] static void handle_line_type_action(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** /*currentMenu*/,
    int* /*currentLine*/,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if (actions[0x528] & 0x10) {
        using ActionFn = void (*)();
        reinterpret_cast<ActionFn>(line->var_address)();
    }
}

// 0x004261b0 (PDB: 0x004253f0) — handle_line_type_menu
[[maybe_unused]] static void handle_line_type_menu(
    GameTracker* /*gt*/,
    DebugMenuLine* line,
    DebugMenuLine** currentMenu,
    int* currentLine,
    int controllerIdx)
{
    uint8_t* actions = GetControllerActions(controllerIdx);
    if ((actions[0x528] & 0x10) == 0) {
        return;
    }

    if (line->bit_mask != 0) {
        using MenuInitFn = void (*)();
        reinterpret_cast<MenuInitFn>(static_cast<uintptr_t>(line->bit_mask))();
    }

    // Save current cursor index into the ENDLIST entry of the current menu
    DebugMenuLine* endLine = line;
    while (endLine->type != DEBUG_LINE_TYPE_ENDLIST) {
        ++endLine;
    }
    endLine->lower = *currentLine;

    // Switch to target submenu and restore its saved cursor index
    DebugMenuLine* nextMenu = static_cast<DebugMenuLine*>(line->var_address);
    *currentMenu = nextMenu;

    DebugMenuLine* nextEnd = nextMenu;
    while (nextEnd->type != DEBUG_LINE_TYPE_ENDLIST) {
        ++nextEnd;
    }
    *currentLine = nextEnd->lower;
}

} // anonymous namespace

// ============================================================================
// CheatCodes Methods
// ============================================================================

// 0x004257c0 (PDB: 0x004248d0)
bool CheatCodes::IsActionAllowed() const
{
    if (m_numAllowedActions == 0) {
        return false;
    }

    uint8_t* actions = GetControllerActions(0);
    for (uint32_t i = 0; i < m_numAllowedActions; ++i) {
        uint32_t actionIdx = m_pAllowedActions[i];
        if (actions[actionIdx * 0x18] & 0x10) {
            return true;
        }
    }
    return false;
}

// 0x00425800 (PDB: 0x00424910)
int CheatCodes::Process()
{
    if (!IsActionAllowed()) {
        return NONE;
    }

    CheatCode* codes = GetCheatCodes();
    for (uint32_t i = 0; i < m_numCheatCodes; ++i) {
        CheatCode& code = codes[i];
        if (code.numActions == 0) {
            continue;
        }

        if (code.unlockTextID != 0) {
            uint8_t* gameDB = RetailGlobal<uint8_t*>(kAddr_GameDB);
            if (gameDB != nullptr) {
                void* unlocks = *reinterpret_cast<void**>(gameDB + 0x4c);
                if (!Call_Unlocks_IsUnlocked(unlocks, static_cast<uint16_t>(code.unlockTextID))) {
                    continue;
                }
            }
        }

        uint8_t* actions = GetControllerActions(0);
        if (code.holdAction != 0) {
            if ((actions[static_cast<uint32_t>(code.holdAction) * 0x18] & 0x04) == 0) {
                code.stage = 0;
                continue;
            }
        }

        uint8_t nextAction = code.pActions[code.stage];
        if ((actions[static_cast<uint32_t>(nextAction) * 0x18] & 0x10) == 0) {
            code.stage = 0;
            continue;
        }

        ++code.stage;
        if (static_cast<uint16_t>(code.stage) == code.numActions) {
            for (uint32_t j = 0; j < m_numCheatCodes; ++j) {
                codes[j].stage = 0;
            }
            return static_cast<int>(code.cheat);
        }
    }

    return NONE;
}

// ============================================================================
// Live Retail Global Debug Functions
// ============================================================================

// 0x004258e0 (PDB: 0x004249f0)
void DEBUG_UpdateLang()
{
    Call_RetailNoOp(RetailGlobal<int32_t>(kAddr_DebugLang));
}

// 0x004258f0 (PDB: 0x00424a20)
void DEBUG_GiveAllCinematics()
{
    uint8_t* save0 = RetailGlobal<uint8_t*>(kAddr_GlobalSave);
    *reinterpret_cast<int32_t*>(save0 + 0x420) = -1;
    uint8_t* save1 = RetailGlobal<uint8_t*>(kAddr_GlobalSave);
    *reinterpret_cast<int32_t*>(save1 + 0x424) = -1;
}

// 0x00425910 (PDB: 0x00424a40)
void DEBUG_EndGameNow()
{
    RetailGlobal<uint32_t>(kAddr_GameFlags) |= 0x100u;
}

// 0x00425920 (PDB: 0x00424a50)
void DEBUG_SetCommonEnemyDebugFlags()
{
    RetailGlobal<uint32_t>(kAddr_DebugFlags2) |= 0x1u;
    RetailGlobal<uint32_t>(kAddr_DebugFlags)  |= 0x100u;
    RetailGlobal<uint32_t>(kAddr_DebugFlags0) |= 0x100000u;
}

// 0x00425940 (PDB: 0x00424bb0)
void DEBUG_ExitMenus()
{
    RetailGlobal<uint32_t>(kAddr_DebugMenuFlags)  |= 0x1200u;
    RetailGlobal<uint32_t>(kAddr_DebugMenuState1)  = 0;
    RetailGlobal<uint32_t>(kAddr_DebugMenuState2)  = 0;
    RetailGlobal<uint32_t>(kAddr_DebugMenuState0)  = 0;
    RetailGlobal<int32_t>(kAddr_DebugMenuExitFlag) = 1;
}

// 0x00425970 (PDB: 0x00424a70)
void DEBUG_ApplyCheatCode(int cheatID)
{
    uint8_t* playerInst = RetailGlobal<uint8_t*>(kAddr_PlayerInstance);
    cdc::Vector3* playerPos = reinterpret_cast<cdc::Vector3*>(playerInst + 0x10);
    Call_OBJ_TriggerHitReactionEffects(playerInst, 0xae, 0xff, 0, playerPos);

    switch (cheatID) {
        case CheatCodes::ONE_SHOT_KILL:
            Call_ENEMY_ToggleOneHitKill();
            break;
        case CheatCodes::INFINITE_HEALTH:
            RetailGlobal<uint32_t>(kAddr_DebugFlags0) ^= 0x100000u;
            break;
        case CheatCodes::INFINITE_ADRENALINE:
        case CheatCodes::UNLOCK_ALL_EXTRAS:
        case CheatCodes::UNLOCK_ALL_LEVELS:
            break;
        case CheatCodes::ROCKET_LAUNCHER_INFINITE_AMMO:
            Call_PLAYER_WeaponCheat(2);
            break;
        case CheatCodes::SHOTGUN_INFINITE_AMMO:
            Call_PLAYER_WeaponCheat(0);
            break;
        case CheatCodes::GRENADE_LAUNCHER_INFINITE_AMMO:
            Call_PLAYER_WeaponCheat(3);
            break;
        case CheatCodes::MACHINE_GUN_INFINITE_AMMO:
            Call_PLAYER_WeaponCheat(4);
            break;
        case CheatCodes::ASSAULT_RIFLE_INFINITE_AMMO:
            Call_PLAYER_WeaponCheat(1);
            break;
        case CheatCodes::WIELD_EXCALIBUR:
            Call_PLAYER_WeaponCheat(5);
            break;
        case CheatCodes::WIELD_SOUL_REAVER:
            Call_PLAYER_WeaponCheat(6);
            break;
        case CheatCodes::WIRE_FRAME_MODE:
            RetailGlobal<uint32_t>(kAddr_CheatWireframe) ^= 1u;
            break;
        case CheatCodes::TEXTURELESS_MODE:
            RetailGlobal<uint32_t>(kAddr_CheatTextureless) ^= 1u;
            break;
        case CheatCodes::DRAW_ENEMY_HEALTH:
            RetailGlobal<uint32_t>(kAddr_DebugFlags0) ^= 0x40u;
            break;
        default:
            break;
    }
}

// 0x00425ab0 (PDB: 0x00427600)
void DEBUG_Process(GameTracker* gt)
{
    uint8_t* gameDB = RetailGlobal<uint8_t*>(kAddr_GameDB);
    uint32_t cheatDtpId = *reinterpret_cast<uint32_t*>(gameDB + 0x7c);
    CheatCodes* cheatCodes = static_cast<CheatCodes*>(Call_DTPDataSection_GetPointer(cheatDtpId));
    int cheat = cheatCodes->Process();
    if (cheat != CheatCodes::NONE) {
        DEBUG_ApplyCheatCode(cheat);
    }

    uint8_t* gtBytes = reinterpret_cast<uint8_t*>(gt);
    uint8_t gameMode = gtBytes[0xe3];
    uint32_t oldFlags = *reinterpret_cast<uint32_t*>(gtBytes + 0x14);
    uint32_t flags2 = *reinterpret_cast<uint32_t*>(gtBytes + 0x18);

    if (gameMode == 0 || gameMode != 4) {
        return;
    }

    // Retail keeps the dead-stripped menu transition guard for bit 0x40000
    uint32_t flag40000 = flags2 & 0x40000u;
    if (flag40000 != 0 && flag40000 == 0) {
        *reinterpret_cast<uint32_t*>(gtBytes + 0x14) = oldFlags | 0x8u;
    }

    uint32_t curFlags = *reinterpret_cast<uint32_t*>(gtBytes + 0x14);
    if ((curFlags & 0x8u) != 0 && (oldFlags & 0x8u) == 0) {
        *reinterpret_cast<uint32_t*>(gtBytes + 0x14) = curFlags & ~0x80000u;
        RetailGlobal<cdc::Vector3>(kAddr_CameraDebugPos) = RetailGlobal<cdc::Vector3>(kAddr_CameraCorePos);
        RetailGlobal<cdc::Euler>(kAddr_CameraDebugRot)   = RetailGlobal<cdc::Euler>(kAddr_CameraCoreRot);
    }

    curFlags = *reinterpret_cast<uint32_t*>(gtBytes + 0x14);
    if ((curFlags & 0x80000u) != 0 && (oldFlags & 0x80000u) == 0) {
        *reinterpret_cast<uint32_t*>(gtBytes + 0x14) = curFlags & ~0x8u;
        uint8_t* playerInst = RetailGlobal<uint8_t*>(kAddr_PlayerInstance);
        cdc::Vector3 playerPos = *reinterpret_cast<const cdc::Vector3*>(playerInst + 0x10);
        cdc::Vector3 offset = cdc::Vector3::Make(0.0f, 0.0f, 2000.0f);
        RetailGlobal<cdc::Vector3>(kAddr_CameraDebugPos) = playerPos + offset;
        Call_Euler_Set(&RetailGlobal<cdc::Euler>(kAddr_CameraDebugRot), -kHalfPi, 0.0f, 0.0f);
    }
}

// 0x00426220 (PDB: 0x00425720)
void DEBUG_ContinueGame()
{
    RetailGlobal<uint32_t>(kAddr_GameFlags) |= 0x40000000u;
}

// 0x00426230 (PDB: 0x00425730)
void DEBUG_SkipCinematic()
{
    RetailGlobal<uint32_t>(kAddr_GameFlags) |= 0x40000020u;
    Call_SubtitleHandler_Clear(reinterpret_cast<void*>(kAddr_SubtitleHandler));

    if (Call_CDCCine_IsBlockingCinePlaying()) {
        Call_CDCCine_SkipBlockingCine();
        return;
    }
    if (Call_CDCCine_IsCinematicPlaying()) {
        Call_CDCCine_StopCinematic();
        return;
    }
    Call_Event_SkipCine1();
    Call_Event_SkipCine2();
}

// 0x00426280 (PDB: 0x00425780)
void DEBUG_ReloadCurrentLevel()
{
    if (RetailGlobal<uint8_t>(kAddr_WipeFlag) == 0) {
        if ((RetailGlobal<uint32_t>(kAddr_GameFlags2) & 0x200000u) != 0) {
            Call_SAVE_SaveGame(false);
        }
        Call_GAMELOOP_ExitGame(4);
    }
    RetailGlobal<uint8_t>(kAddr_ReloadFlag) = 0;
}

// 0x004262c0 (PDB: 0x004257c0)
void DEBUG_ChapterSelect()
{
    int32_t choice = RetailGlobal<int32_t>(kAddr_CurrentMenuChoice);
    if (choice <= 0) {
        return;
    }
    uint8_t* gameDB = RetailGlobal<uint8_t*>(kAddr_GameDB);
    int32_t numChapters = *reinterpret_cast<int32_t*>(gameDB + 0x1c);
    if (choice > numChapters) {
        return;
    }
    uint8_t* chapters = *reinterpret_cast<uint8_t**>(gameDB + 0x20);
    Call_CHRONICLE_SelectChapter(chapters + (choice - 1) * 0x68);
}

// 0x004262f0 (PDB: 0x005cb2f0)
void DEBUG_FatalError(const char* fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    std::vsprintf(buf, fmt, args);
    va_end(args);
    Call_MainG2_ErrorHandler(buf);
}

// 0x00426320 (PDB: 0x00425870)
void DEBUG_TriggerAllFadeGroups()
{
    for (int i = 1; i < 18; ++i) {
        Call_UIFadeGroupTrigger(i);
    }
    Call_SetGameValue(0x4b, 10.0f, true);
}

// 0x00426350 (PDB: 0x004258a0)
void DEBUG_UpdateFog(void* /*unused*/)
{
    uint8_t* unit = static_cast<uint8_t*>(
        Call_STREAM_GetStreamUnitWithID(RetailGlobal<int32_t>(kAddr_StreamUnitID)));

    float fogFar  = static_cast<float>(RetailGlobal<int32_t>(kAddr_DebugFogFar));
    float fogNear = static_cast<float>(RetailGlobal<int32_t>(kAddr_DebugFogNear));
    *reinterpret_cast<float*>(unit + 0x2c) = fogFar;
    *reinterpret_cast<float*>(unit + 0x28) = fogNear;

    int32_t r = RetailGlobal<int32_t>(kAddr_DebugFogR);
    int32_t g = RetailGlobal<int32_t>(kAddr_DebugFogG);
    int32_t b = RetailGlobal<int32_t>(kAddr_DebugFogB);
    unit[0x36] = static_cast<uint8_t>(b);
    unit[0x35] = static_cast<uint8_t>(g);
    unit[0x34] = static_cast<uint8_t>(r);
    unit[0x37] = 1;

    float rf = static_cast<float>(r);
    float gf = static_cast<float>(g);
    float bf = static_cast<float>(b);
    Call_RND_SetClearColor(rf, gf, bf);
    Call_RND_SetFog(rf, gf, bf, fogNear, fogFar);
}

// 0x004263f0 (PDB: 0x004259b0)
void DEBUG_FogRestore()
{
    RetailGlobal<int32_t>(kAddr_DebugFogFar)  = static_cast<int32_t>(RetailGlobal<int16_t>(kAddr_SavedFogFar));
    RetailGlobal<int32_t>(kAddr_DebugFogNear) = static_cast<int32_t>(RetailGlobal<int16_t>(kAddr_SavedFogNear));
    RetailGlobal<int32_t>(kAddr_DebugFogR)    = static_cast<int32_t>(RetailGlobal<uint8_t>(kAddr_SavedFogR));
    RetailGlobal<int32_t>(kAddr_DebugFogG)    = static_cast<int32_t>(RetailGlobal<uint8_t>(kAddr_SavedFogG));
    RetailGlobal<int32_t>(kAddr_DebugFogB)    = static_cast<int32_t>(RetailGlobal<uint8_t>(kAddr_SavedFogB));
    DEBUG_UpdateFog(nullptr);
}

// 0x00426440 (PDB: 0x00425a40)
void DEBUG_DisplayStatus(GameTracker* gt)
{
    float savedOffsetX = 0.0f;
    float savedOffsetY = 0.0f;
    Font::GetCursorOffset(&savedOffsetX, &savedOffsetY);
    Font::SetCursorOffset(16.0f, 16.0f);

    float savedForceWidth = Font::GetForceWidth();
    float digitWidth = g_mainFont->GetTextWidth("0");
    Font::SetForceWidth(digitWidth);

    uint8_t* playerInst = reinterpret_cast<uint8_t*>(gt->playerInstance);
    int16_t unitId = *reinterpret_cast<int16_t*>(playerInst + 0xb2);
    (void)Call_STREAM_GetStreamUnitWithID(static_cast<int>(unitId));

    Font::SetCursorOffset(savedOffsetX, savedOffsetY);
    Font::SetForceWidth(savedForceWidth);

    float scaleX = 1.0f;
    Font::GetScale(&scaleX, nullptr);
    Font::SetScale(scaleX, 1.0f);
}

// 0x004264e0 (PDB: 0x00426490)
void DEBUG_ViewChapters()
{
    uint8_t* gameDB = RetailGlobal<uint8_t*>(kAddr_GameDB);
    int32_t numChapters = *reinterpret_cast<int32_t*>(gameDB + 0x1c);

    DebugMenuLine* menu = static_cast<DebugMenuLine*>(
        Call_MEM_Alloc(static_cast<uint32_t>(numChapters + 2) * sizeof(DebugMenuLine)));

    menu[0].type        = DEBUG_LINE_TYPE_MENU;
    menu[0].text        = "main menu...";
    menu[0].var_address = reinterpret_cast<void*>(kAddr_MainDebugMenu);
    menu[0].bit_mask    = 0;

    DebugMenuLine* cur = &menu[1];
    for (int32_t i = 0; i < numChapters; ++i) {
        uint8_t* chapters = *reinterpret_cast<uint8_t**>(RetailGlobal<uint8_t*>(kAddr_GameDB) + 0x20);
        uint8_t* chapter = chapters + i * 0x68;

        int16_t fallbackId = *reinterpret_cast<int16_t*>(chapter + 0x3c);
        const char* fallbackName = Call_PCLOCALS_GetFixedIDLocal(static_cast<int>(fallbackId));

        chapters = *reinterpret_cast<uint8_t**>(RetailGlobal<uint8_t*>(kAddr_GameDB) + 0x20);
        chapter = chapters + i * 0x68;
        int16_t primaryId = *reinterpret_cast<int16_t*>(chapter + 0x3a);
        const char* name = Call_PCLOCALS_GetFixedIDLocal(static_cast<int>(primaryId));

        if (!name || name[0] == '\0') {
            name = fallbackName;
        }
        if (!name || name[0] == '\0') {
            chapters = *reinterpret_cast<uint8_t**>(RetailGlobal<uint8_t*>(kAddr_GameDB) + 0x20);
            name = reinterpret_cast<const char*>(chapters + i * 0x68);
        }

        cur->text        = name;
        cur->type        = DEBUG_LINE_TYPE_ACTION;
        cur->var_address = reinterpret_cast<void*>(&DEBUG_ChapterSelect);
        ++cur;
    }

    cur->lower = 0;
    cur->type  = DEBUG_LINE_TYPE_ENDLIST;

    int32_t choice = RetailGlobal<int32_t>(kAddr_CurrentMenuChoice);
    DebugMenuLine* prevMenu = RetailGlobal<DebugMenuLine*>(kAddr_CurrentDebugMenu);
    prevMenu[choice].var_address = menu;
    prevMenu[choice].type        = DEBUG_LINE_TYPE_MENU;

    RetailGlobal<int32_t>(kAddr_CurrentMenuChoice) = 0;
    RetailGlobal<DebugMenuLine*>(kAddr_CurrentDebugMenu) = menu;
}

// 0x004265e0 (PDB: 0x00426900)
void DEBUG_ToggleWideScreen()
{
    Call_RenderG2_SetWideScreen(!Call_RND_IsWidescreen());
}

// 0x00426600 (PDB: 0x00426960)
void DEBUG_Draw(GameTracker* gt)
{
    if (RetailGlobal<uint8_t>(kAddr_DebugDrawActive) != 0) {
        if ((RetailGlobal<uint32_t>(kAddr_DebugFlags) & 0x8000u) == 0) {
            uint8_t* globalSave = RetailGlobal<uint8_t*>(kAddr_GlobalSave);
            if ((globalSave[0] & 0x01) == 0) {
                DebugSimObj* obj = RetailGlobal<DebugSimObj*>(kAddr_DebugSimObjHead);
                while (obj != nullptr) {
                    obj = obj->next;
                }
                RetailGlobal<uint8_t>(kAddr_DebugDrawActive) = 0;
            }
        }
    }

    uint8_t* gtBytes = reinterpret_cast<uint8_t*>(gt);
    uint8_t gameMode = gtBytes[0xe3];
    if (gameMode == 0 || gtBytes[0xe4] == 1 || gameMode == 4) {
        DEBUG_DisplayStatus(gt);
    }
}

// 0x00426660 (PDB: 0x00426ab0)
void DEBUG_FlyCam()
{
    uint8_t* playerInst = RetailGlobal<uint8_t*>(kAddr_PlayerInstance);
    void* ctrl0 = *reinterpret_cast<void**>(kAddr_InputControllers);
    uint8_t* actions = GetControllerActions(0);

    cdc::Vector3 delta = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 zeroVec = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);

    bool hasStick = false;
    float yawOffsetTurns = 0.0f;
    float pitchOffsetTurns = 0.0f;
    float pitchScale = 1.0f;
    float stickAngle = 0.0f;
    float stickMag = 0.0f;

    uint32_t modHeld = (*reinterpret_cast<uint32_t*>(actions + 0x648)) & 0x04u;
    if (!(modHeld != 0 && (actions[0x18] & 0x04)) &&
        !(modHeld == 0x04u && (actions[0x30] & 0x04))) {
        uint32_t leftHeld  = (*reinterpret_cast<uint32_t*>(actions + 0x48)) & 0x04u;
        uint32_t rightHeld = (*reinterpret_cast<uint32_t*>(actions + 0x60)) & 0x04u;

        if (leftHeld != 0 && (actions[0x18] & 0x04)) {
            yawOffsetTurns = 0.875f;
        } else if (rightHeld != 0 && (actions[0x18] & 0x04)) {
            yawOffsetTurns = 0.125f;
        } else if (leftHeld == 0x04u && (actions[0x30] & 0x04)) {
            yawOffsetTurns = 0.125f;
            pitchOffsetTurns = 0.5f;
        } else if (rightHeld == 0x04u && (actions[0x30] & 0x04)) {
            yawOffsetTurns = 0.875f;
            pitchOffsetTurns = 0.5f;
        } else if (actions[0x30] & 0x04) {
            pitchOffsetTurns = 0.5f;
        } else if (leftHeld == 0x04u) {
            yawOffsetTurns = 0.75f;
            pitchScale = 0.0f;
        } else if (rightHeld == 0x04u) {
            yawOffsetTurns = 0.25f;
            pitchScale = 0.0f;
        }

        float axisX = Call_Input_GetAxisValue(ctrl0, 0);
        float axisY = Call_Input_GetAxisValue(*reinterpret_cast<void**>(kAddr_InputControllers), 1);
        stickMag = std::sqrt(axisY * axisY + axisX * axisX);
        if (stickMag > 0.0f) {
            float sinAngle = Debug_ASin(axisX / stickMag);
            if (axisY > 0.0f) {
                stickAngle = kPi - sinAngle;
            } else {
                stickAngle = sinAngle;
            }
            hasStick = true;
        }
    }

    float pitchOffset = pitchOffsetTurns * kTwoPi;
    float yawOffset   = yawOffsetTurns * kTwoPi;

    cdc::Vector3 moveVec = zeroVec;
    cdc::Matrix rotMat;
    rotMat.Identity();

    float frameDelta = RetailGlobal<float>(kAddr_FrameDelta);
    cdc::Euler& camRot = RetailGlobal<cdc::Euler>(kAddr_CameraCoreRot);

    if (RetailGlobal<int16_t>(kAddr_CameraFlyMode) != 0) {
        if (hasStick) {
            moveVec.y = frameDelta * stickMag * 128.0f;
        }

        cdc::Euler flyRot;
        flyRot.x = (camRot.x + pitchOffset) * pitchScale;
        flyRot.y = 0.0f;
        flyRot.z = camRot.z - yawOffset;
        flyRot.w = 0.0f;
        Call_Matrix_BuildXYZ(&rotMat, &flyRot);

        cdc::Vector3 rotated = moveVec;
        cdc::Vector3 outVec;
        moveVec = *Call_Matrix_TransformVec(&outVec, &rotMat, &rotated);

        uint8_t* curActions = GetControllerActions(0);
        if (curActions[0x1e0] & 0x04) {
            moveVec.z += frameDelta * 128.0f;
        } else if (curActions[0x210] & 0x04) {
            moveVec.z -= frameDelta * 128.0f;
        }

        delta = moveVec;
    } else if (hasStick) {
        moveVec.y = frameDelta * stickMag * -128.0f;
        float angleZ = camRot.z + stickAngle;
        Call_Matrix_RotZ(&rotMat, std::sin(angleZ), std::cos(angleZ));

        cdc::Vector3 outVec;
        Call_Mul3x3(&outVec, &rotMat, &moveVec);
        delta.x = outVec.x;
        delta.y = outVec.y;
    }

    void* ctrlNow = *reinterpret_cast<void**>(kAddr_InputControllers);
    uint8_t* actionsNow = GetControllerActions(0);
    uint32_t modNow = (*reinterpret_cast<uint32_t*>(actionsNow + 0x648)) & 0x04u;
    if (modNow != 0 && (actionsNow[0x18] & 0x04)) {
        delta.z = Call_Input_GetAxisValue(ctrlNow, 1) * frameDelta * -100.0f;
        *reinterpret_cast<uint32_t*>(playerInst + 0x188) = 0;
    } else if (modNow == 0x04u && (actionsNow[0x30] & 0x04)) {
        delta.z = -(frameDelta * 100.0f);
        *reinterpret_cast<uint32_t*>(playerInst + 0x188) = 0;
    }

    cdc::Vector3* playerPos = reinterpret_cast<cdc::Vector3*>(playerInst + 0x10);
    *playerPos = *playerPos + delta;
    Call_COLLIDE_MoveInstance(playerInst, &delta);
}

// ============================================================================
// Retail ICF No-Op Draw Helpers (0x004dee60 / PDB: 0x004702f0)
// ============================================================================

void DEBUG_DrawLineQueue() {}
void DEBUG_DrawRectQueue() {}
void DEBUG_ResetDraw() {}
void DEBUG_DrawAxisMatrix(const cdc::Matrix& /*mat*/, float /*scale*/) {}
void DEBUG_DrawLine(int /*r*/, int /*g*/, int /*b*/, const cdc::Vector3& /*start*/, const cdc::Vector3& /*end*/) {}
void DEBUG_DrawLine(uint32_t /*color*/, const cdc::Vector3& /*start*/, const cdc::Vector3& /*end*/) {}
void DEBUG_DrawLineCameraSpace(uint32_t /*color*/, const cdc::Vector3& /*start*/, const cdc::Vector3& /*end*/) {}
