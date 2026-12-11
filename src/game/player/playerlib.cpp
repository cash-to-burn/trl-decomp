#include "game/player/playerlib.h"

#include <cmath>
#include <cstdint>
#include <cstring>

// ---------------------------------------------------------------------------
// External retail engine helpers called by playerlib.obj Part 1
// ---------------------------------------------------------------------------
namespace {

struct InvObjEntry {
    const char* name;
    Object* obj;
};

#ifdef TRL_USE_RETAIL_GLOBALS
#define PL_GLOBAL_REF(Type, addr, fallbackName) (*reinterpret_cast<Type*>(addr))
#define PL_GLOBAL_PTR(ElemType, addr, fallbackName) (reinterpret_cast<ElemType*>(addr))
#else
static ReticleDrawData g_reticleDrawDataStorage{};
static float g_bonesetWeightsStorage[8]{};
static float g_bonesetWeightsFullStorage[8]{ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
static int32_t g_playerObjIdStorage = 0;
static int32_t g_pendingPlayerObjIdStorage = 0;
static float g_aaTimeScaleStorage = 1.0f;
static int32_t g_slideTackleEnemyIdStorage = -1;
static InvObjEntry g_invObjTableStorage[32]{};
static uint32_t g_gameFlagsStorage = 0;
static uint8_t g_wetDirtyFlagStorage = 0;
static uint32_t g_weatherFlagsStorage[3]{};
static uint8_t g_mantleModeFlagAStorage = 0;
static uint8_t g_mantleModeFlagBStorage = 0;
static void* g_combatSenseManagerStorage = nullptr;
static void* g_gameDBStorage = nullptr;
static void* g_saveInfoStorage = nullptr;
#define PL_GLOBAL_REF(Type, addr, fallbackName) (fallbackName)
#define PL_GLOBAL_PTR(ElemType, addr, fallbackName) (fallbackName)
#endif

inline ReticleDrawData& ReticleDraw() { return PL_GLOBAL_REF(ReticleDrawData, 0x011183a8u, g_reticleDrawDataStorage); }
inline float* BonesetWeights() { return PL_GLOBAL_PTR(float, 0x00f17730u, g_bonesetWeightsStorage); }
inline float* BonesetWeightsFull() { return PL_GLOBAL_PTR(float, 0x00f15ae0u, g_bonesetWeightsFullStorage); }
inline int32_t& PlayerObjId() { return PL_GLOBAL_REF(int32_t, 0x010e56e4u, g_playerObjIdStorage); }
inline int32_t& PendingPlayerObjId() { return PL_GLOBAL_REF(int32_t, 0x010e56e8u, g_pendingPlayerObjIdStorage); }
inline float& AATimeScale() { return PL_GLOBAL_REF(float, 0x010e53ecu, g_aaTimeScaleStorage); }
inline int32_t& SlideTackleEnemyId() { return PL_GLOBAL_REF(int32_t, 0x00f17360u, g_slideTackleEnemyIdStorage); }
inline InvObjEntry* InvObjTable() { return PL_GLOBAL_PTR(InvObjEntry, 0x00f15458u, g_invObjTableStorage); }
inline uint32_t& GameFlags() { return PL_GLOBAL_REF(uint32_t, 0x00f128c0u, g_gameFlagsStorage); }
inline uint8_t& WetDirtyFlag() { return PL_GLOBAL_REF(uint8_t, 0x0107f65fu, g_wetDirtyFlagStorage); }
inline uint32_t* WeatherFlags() { return PL_GLOBAL_PTR(uint32_t, 0x01089d34u, g_weatherFlagsStorage); }
inline uint8_t& MantleModeFlagA() { return PL_GLOBAL_REF(uint8_t, 0x010e5408u, g_mantleModeFlagAStorage); }
inline uint8_t& MantleModeFlagB() { return PL_GLOBAL_REF(uint8_t, 0x010e539du, g_mantleModeFlagBStorage); }
inline void*& CombatSenseManager() { return PL_GLOBAL_REF(void*, 0x01117490u, g_combatSenseManagerStorage); }
inline void*& GameDBPtr() { return PL_GLOBAL_REF(void*, 0x010c0998u, g_gameDBStorage); }
inline void*& SaveInfoPtr() { return PL_GLOBAL_REF(void*, 0x0113f794u, g_saveInfoStorage); }

constexpr float kPi = 3.1415927410125732f;
constexpr float kTwoPi = 6.2831854820251465f;
constexpr float kHalfPi = 1.5707963705062866f;
constexpr float kQuarterPi = 0.7853981852531433f;
constexpr float kDegToRad = 0.01745329238474369f;
constexpr float kInvTwoPi = 0.15915493667125702f;

inline cdc::Vector3 MakeVec3(float x, float y, float z, float w = 0.0f)
{
    cdc::Vector3 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}

inline uint8_t* RawBytes(void* p) { return reinterpret_cast<uint8_t*>(p); }
inline const uint8_t* RawBytes(const void* p) { return reinterpret_cast<const uint8_t*>(p); }

template <typename T>
inline T& FieldAt(void* base, size_t off)
{
    return *reinterpret_cast<T*>(RawBytes(base) + off);
}

template <typename T>
inline const T& FieldAt(const void* base, size_t off)
{
    return *reinterpret_cast<const T*>(RawBytes(base) + off);
}

inline SInvItem* InvItems(Player* p)
{
    return reinterpret_cast<SInvItem*>(p->invItems);
}

inline SInvList* InvLists(Player* p)
{
    return reinterpret_cast<SInvList*>(p->invLists);
}

// Retail helper wrappers (call through retail VAs when TRL_USE_RETAIL_GLOBALS is enabled)
inline float Retail_CalcAngleToPoint(const cdc::Vector3* from, const cdc::Vector3* to)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(const cdc::Vector3*, const cdc::Vector3*);
    return reinterpret_cast<Fn>(0x0045f840u)(from, to);
#else
    const float dx = to->x - from->x;
    const float dy = to->y - from->y;
    return std::atan2(-dx, dy);
#endif
}

inline float Retail_AngleDiff(float a, float b)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(float, float);
    return reinterpret_cast<Fn>(0x0045fa20u)(a, b);
#else
    float d = b - a;
    while (d > kPi) d -= kTwoPi;
    while (d < -kPi) d += kTwoPi;
    return d;
#endif
}

inline void Retail_SetGameValue(int id, float val, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(int, float, int);
    reinterpret_cast<Fn>(0x00452570u)(id, val, flag);
#else
    (void)id; (void)val; (void)flag;
#endif
}

inline float Retail_GetGameValue(int id)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x004525b0u)(id);
#else
    (void)id;
    return 0.0f;
#endif
}

inline uintptr_t Retail_InstanceQuery(Instance* inst, uint32_t query)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = uintptr_t(__cdecl*)(Instance*, uint32_t);
    return reinterpret_cast<Fn>(0x00455130u)(inst, query);
#else
    (void)inst; (void)query;
    return 0;
#endif
}

inline uintptr_t Retail_InstanceQueryEx(Instance* inst, uint32_t query, uint32_t param)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = uintptr_t(__cdecl*)(Instance*, uint32_t, uint32_t);
    return reinterpret_cast<Fn>(0x00455150u)(inst, query, param);
#else
    (void)inst; (void)query; (void)param;
    return 0;
#endif
}

inline void Retail_InstancePost(Instance* inst, uint32_t msg, uintptr_t data)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(Instance*, uint32_t, uintptr_t);
    reinterpret_cast<Fn>(0x00455180u)(inst, msg, data);
#else
    (void)inst; (void)msg; (void)data;
#endif
}

inline void Retail_InstanceKill(Instance* inst)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(Instance*);
    reinterpret_cast<Fn>(0x004567c0u)(inst);
#else
    (void)inst;
#endif
}

inline int Retail_WeaponGetTotalAmmo(Instance* weap, uint16_t* ammoBank, int includeClip)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int(__cdecl*)(Instance*, uint16_t*, int);
    return reinterpret_cast<Fn>(0x0054c5c0u)(weap, ammoBank, includeClip);
#else
    (void)weap; (void)ammoBank; (void)includeClip;
    return 0;
#endif
}

inline int Retail_ObjCheckType(Instance* inst, int type)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int(__cdecl*)(Instance*, int);
    return reinterpret_cast<Fn>(0x005317d0u)(inst, type);
#else
    (void)inst; (void)type;
    return 0;
#endif
}

inline float Retail_GetMaxHealth()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)();
    return reinterpret_cast<Fn>(0x00563170u)();
#else
    return 100.0f;
#endif
}

inline void Retail_TriggerFadeGroup(int group)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x004eae60u)(group);
#else
    (void)group;
#endif
}

inline void Retail_PlayerInvSetState(int state)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x005ab0f0u)(state);
#else
    if (gPlayer != nullptr) {
        gPlayer->uInvState = static_cast<unsigned int>(state);
    }
#endif
}

inline bool Retail_IsWideScreen()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x0040c6b0u)();
#else
    return false;
#endif
}

inline uint64_t Retail_GetTimerTicks()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = uint64_t(__cdecl*)();
    return reinterpret_cast<Fn>(0x004025f0u)();
#else
    return 0;
#endif
}

inline uint32_t Retail_RandomU32()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = uint32_t(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x005dbab0u)(reinterpret_cast<void*>(0x00f18348u));
#else
    static uint32_t s = 0x12345678u;
    s = s * 1664525u + 1013904223u;
    return s;
#endif
}

inline bool Retail_AnimCtrlExists(void* animGraph, int seg, int type)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*, int, int);
    return reinterpret_cast<Fn>(0x00470e10u)(animGraph, seg, type);
#else
    (void)animGraph; (void)seg; (void)type;
    return false;
#endif
}

inline void Retail_AnimCtrlEnable(void* animGraph, int seg, int type)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, int, int);
    reinterpret_cast<Fn>(0x00470c30u)(animGraph, seg, type);
#else
    (void)animGraph; (void)seg; (void)type;
#endif
}

inline void Retail_AnimCtrlDisable(void* animGraph, int seg, int type)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, int, int);
    reinterpret_cast<Fn>(0x00470dd0u)(animGraph, seg, type);
#else
    (void)animGraph; (void)seg; (void)type;
#endif
}

inline void Retail_AnimCtrlSetVector(void* animGraph, int seg, int type, const cdc::Vector3* v)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, int, int, const cdc::Vector3*);
    reinterpret_cast<Fn>(0x00474a70u)(animGraph, seg, type, v);
#else
    (void)animGraph; (void)seg; (void)type; (void)v;
#endif
}

inline bool Retail_AnimCtrlHas(void* animGraph, int seg, int type)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*, int, int);
    return reinterpret_cast<Fn>(0x00474930u)(animGraph, seg, type);
#else
    (void)animGraph; (void)seg; (void)type;
    return false;
#endif
}

inline void Retail_AnimCtrlAttach(void* animGraph, int seg, int type)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, int, int);
    reinterpret_cast<Fn>(0x00470b60u)(animGraph, seg, type);
#else
    (void)animGraph; (void)seg; (void)type;
#endif
}

inline void Retail_AnimCtrlDetach(void* animGraph, int seg, int type)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, int, int);
    reinterpret_cast<Fn>(0x00470bb0u)(animGraph, seg, type);
#else
    (void)animGraph; (void)seg; (void)type;
#endif
}

inline void Retail_AnimSetUserTransform(void* animGraph, const cdc::Vector3* pos, const cdc::Vector3* rot)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, const cdc::Vector3*, const cdc::Vector3*);
    reinterpret_cast<Fn>(0x00470b20u)(animGraph, rot, pos);
#else
    (void)animGraph; (void)pos; (void)rot;
#endif
}

inline void Retail_ClothSetActive(void* cloth, int active)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(void*, int);
    reinterpret_cast<Fn>(0x00433bb0u)(cloth, active);
#else
    (void)cloth; (void)active;
#endif
}

inline void Retail_ClothInitState(void* cloth)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x004342e0u)(cloth);
#else
    (void)cloth;
#endif
}

inline void* Retail_GetLevelWithID(int id)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void*(__cdecl*)(int);
    return reinterpret_cast<Fn>(0x005d43c0u)(id);
#else
    (void)id;
    return nullptr;
#endif
}

inline void Retail_DirectionFromZRot(cdc::Vector3* outDir, float zRot)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(cdc::Vector3*, float);
    reinterpret_cast<Fn>(0x0045feb0u)(outDir, zRot);
#else
    outDir->x = -std::sin(zRot);
    outDir->y = std::cos(zRot);
    outDir->z = 0.0f;
    outDir->w = 0.0f;
#endif
}

inline void Retail_RotateVecByAxisAngle(cdc::Vector3& outVec, const cdc::Vector3& inVec, float zAngle)
{
    const float c = std::cos(zAngle);
    const float s = std::sin(zAngle);
    outVec.x = inVec.x * c - inVec.y * s;
    outVec.y = inVec.x * s + inVec.y * c;
    outVec.z = inVec.z;
    outVec.w = 0.0f;
}

} // namespace

// ---------------------------------------------------------------------------
// Procs 1..3 (ICF thunks)
// ---------------------------------------------------------------------------

// 0x00412a80 (PDB: 0x00412a80 / ?razSetCollisionRadius@@YAHPAUInstance@@HHHH@Z)
int razSetCollisionRadius(Instance* instance, int a2, int a3, int a4, int a5)
{
    (void)instance; (void)a2; (void)a3; (void)a4; (void)a5;
    return 0;
}

// 0x00450380 (PDB: 0x00450380 / ?PLAYER_LStickCameraSteer@@YA_NXZ)
bool PLAYER_LStickCameraSteer()
{
    return false;
}

// 0x00450380 (PDB: 0x00450380 / ?playerIsSniping@@YA_NXZ)
bool playerIsSniping()
{
    return false;
}

// ---------------------------------------------------------------------------
// Procs 5..8: Core Alignment, KnockBack, UpperBody, Grabbable
// ---------------------------------------------------------------------------

// 0x005a14b0 (PDB: 0x005a3d80 / ?razAlignYRotInterp@@YAXPAUInstance@@PAVVector3@cdc@@HH@Z)
void razAlignYRotInterp(Instance* instance, cdc::Vector3* targetPos, int a3, int a4)
{
    (void)a3; (void)a4;
    if (instance == nullptr || targetPos == nullptr) {
        return;
    }
    const cdc::Vector3* instPos = reinterpret_cast<const cdc::Vector3*>(RawBytes(instance) + 0x10);
    FieldAt<float>(instance, 0x38) = Retail_CalcAngleToPoint(instPos, targetPos);
}

// 0x005a14d0 (PDB: 0x005a3da0 / ?razKnockBack@@YAXPAUInstance@@MH@Z)
void razKnockBack(Instance* instance, float dist, int frames)
{
    if (gPlayer == nullptr || gPlayer->attackedBy == nullptr) {
        return;
    }

    const int rootSeg = FieldAt<int>(playerData, 0x1f0);
    void* animContainer = FieldAt<void*>(instance, 0xf4);
    void* animGraph = FieldAt<void*>(animContainer, 0x04);

    if (!Retail_AnimCtrlExists(animGraph, rootSeg, 0x64)) {
        Retail_AnimCtrlEnable(animGraph, rootSeg, 0x64);
    }

    cdc::Vector3 delta{};
    delta.x = FieldAt<float>(s_playerInstance, 0x10) - FieldAt<float>(gPlayer->attackedBy, 0x10);
    delta.y = FieldAt<float>(s_playerInstance, 0x14) - FieldAt<float>(gPlayer->attackedBy, 0x14);
    delta.z = 0.0f;
    delta.w = 0.0f;

    const float lenSq = delta.x * delta.x + delta.y * delta.y;
    if (lenSq > 0.0f) {
        const float invLen = 1.0f / std::sqrt(lenSq);
        delta.x *= invLen;
        delta.y *= invLen;
    }

    delta.x *= dist;
    delta.y *= dist;
    if (frames != 0) {
        const float invFrames = 1.0f / static_cast<float>(frames);
        delta.x *= invFrames;
        delta.y *= invFrames;
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    using SetCtrlModeFn = void(__cdecl*)(Instance*, int, int, int);
    using SetCtrlVecFn = void(__cdecl*)(Instance*, int, int, cdc::Vector3*, int, int);
    reinterpret_cast<SetCtrlModeFn>(0x004dea90u)(instance, rootSeg, 0x64, 6);
    reinterpret_cast<SetCtrlVecFn>(0x004dec80u)(instance, rootSeg, 0x64, &delta, frames, 4);
#else
    (void)delta;
#endif
}

// 0x005a15e0 (PDB: 0x005a3eb0 / ?razRotateUpperBody@@YAXPAUInstance@@PAUevActionLookAroundData@@@Z)
void razRotateUpperBody(Instance* instance, evActionLookAroundData* data)
{
    if (instance == nullptr || data == nullptr || data->rotx == nullptr || data->rotz == nullptr) {
        return;
    }

    float rx = *data->rotx;
    if (rx < data->minx) {
        rx = data->minx;
        *data->rotx = rx;
    } else if (rx > data->maxx) {
        rx = data->maxx;
        *data->rotx = rx;
    }

    const float negRx = -rx;
    const float rz = *data->rotz;
    void* animContainer = FieldAt<void*>(instance, 0xf4);
    void* animGraph = FieldAt<void*>(animContainer, 0x04);

    // Distribute upper-body pitch: 50% spine1 (+0x21c), 30% spine2 (+0x228), 20% head/neck (+0x22c)
    const int segs[3] = {
        FieldAt<int>(playerData, 0x21c),
        FieldAt<int>(playerData, 0x228),
        FieldAt<int>(playerData, 0x22c),
    };
    const float weights[3] = { 50.0f, 30.0f, 20.0f };

    for (int i = 0; i < 3; ++i) {
        cdc::Vector3 rot{};
        rot.x = negRx * weights[i] * 0.01f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        rot.w = 0.0f;
#ifdef TRL_USE_RETAIL_GLOBALS
        using WrapFn = void(__cdecl*)(cdc::Vector3*);
        reinterpret_cast<WrapFn>(0x0045f9d0u)(&rot);
#endif
        Retail_AnimCtrlSetVector(animGraph, segs[i], 0x0e, &rot);
    }

    FieldAt<float>(instance, 0x38) += rz;
}

// 0x005a1720 (PDB: 0x005a3ff0 / ?razIsGrabbable@@YAHPAUPlayerData@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + PlayerData layout]
int razIsGrabbable(PlayerData* pd)
{
    if (pd == nullptr || gPlayer == nullptr) {
        return 0;
    }
    return (gPlayer->HitPoints > 0.0f && gPlayer->invincibleTimer <= 0.0f) ? 1 : 0;
}

// ---------------------------------------------------------------------------
// Procs 9..26: Inventory & Weapon Management
// ---------------------------------------------------------------------------

// 0x005a1740 (PDB: 0x005a4010 / ?PLAYER_GetNextHeavyWeapon@@YA?AW4EHeavyWeap@@XZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::invItems[1]]
EHeavyWeap PLAYER_GetNextHeavyWeapon()
{
    if (gPlayer == nullptr) {
        return EHeavyWeap_None;
    }
    Instance* heavyInst = InvItems(gPlayer)[1].pInst;
    if (heavyInst == nullptr) {
        return EHeavyWeap_None;
    }
    void* objData = FieldAt<void*>(heavyInst, 0x1c0);
    if (objData == nullptr) {
        return EHeavyWeap_None;
    }
    return static_cast<EHeavyWeap>(FieldAt<int8_t>(objData, 0x90));
}

// 0x005a1780 (PDB: 0x005a4050 / ?PLAYER_GetInvHeavyWeaponClipAmmo@@YAGXZ)
uint16_t PLAYER_GetInvHeavyWeaponClipAmmo()
{
    Instance* heavyInst = InvItems(gPlayer)[1].pInst;
    if (heavyInst == nullptr) {
        return 0;
    }
    void* extra = FieldAt<void*>(heavyInst, 0x23c);
    return static_cast<uint16_t>(FieldAt<uint8_t>(extra, 0x108));
}

// 0x005a17b0 (PDB: 0x005a4080 / ?PLAYER_SetInvHeavyWeaponClipAmmo@@YAXG@Z)
void PLAYER_SetInvHeavyWeaponClipAmmo(uint16_t ammo)
{
    Instance* heavyInst = InvItems(gPlayer)[1].pInst;
    if (heavyInst != nullptr) {
        void* extra = FieldAt<void*>(heavyInst, 0x23c);
        FieldAt<uint8_t>(extra, 0x108) = static_cast<uint8_t>(ammo);
    }
}

// 0x005a17d0 (PDB: 0x005a40a0 / ?PLAYER_GetInvHeavyWeaponBankAmmo@@YAGXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from playerInvUpdateUIWeaponAmmo (0x005a1850)]
uint16_t PLAYER_GetInvHeavyWeaponBankAmmo()
{
    Instance* heavyInst = InvItems(gPlayer)[1].pInst;
    if (heavyInst == nullptr) {
        return 0;
    }
    void* objData = FieldAt<void*>(heavyInst, 0x1c0);
    if (objData == nullptr) {
        return 0;
    }
    const int8_t ammoType = FieldAt<int8_t>(objData, 0x94);
    if (ammoType == -1) {
        return 0;
    }
    return gPlayer->uAmmoBank[ammoType];
}

// 0x005a1810 (PDB: 0x005a40e0 / ?PLAYER_SetInvHeavyWeaponBankAmmo@@YAXG@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from playerInvUpdateUIWeaponAmmo (0x005a1850)]
void PLAYER_SetInvHeavyWeaponBankAmmo(uint16_t ammo)
{
    Instance* heavyInst = InvItems(gPlayer)[1].pInst;
    if (heavyInst == nullptr) {
        return;
    }
    void* objData = FieldAt<void*>(heavyInst, 0x1c0);
    if (objData == nullptr) {
        return;
    }
    const int8_t ammoType = FieldAt<int8_t>(objData, 0x94);
    if (ammoType != -1) {
        gPlayer->uAmmoBank[ammoType] = ammo;
    }
}

// 0x005a1850 (PDB: 0x005a4120 / ?playerInvUpdateUIWeaponAmmo@@YAXXZ)
void playerInvUpdateUIWeaponAmmo()
{
    Instance* heavyInst = InvItems(gPlayer)[1].pInst;
    if (heavyInst != nullptr) {
        Retail_SetGameValue(0x37, 0.0f, 1);
        Retail_SetGameValue(0x3a, 0.0f, 1);
        Retail_SetGameValue(0x39, 0.0f, 1);
        Retail_SetGameValue(0x38, 0.0f, 1);
        Retail_SetGameValue(0x3b, 0.0f, 1);

        void* objData = FieldAt<void*>(heavyInst, 0x1c0);
        if (objData != nullptr) {
            if (gPlayer->iNextWeapon == 1) {
                void* extra = FieldAt<void*>(heavyInst, 0x23c);
                const int clip = static_cast<int>(FieldAt<uint8_t>(extra, 0x108));
                const int maxClip = static_cast<int>(FieldAt<uint8_t>(objData, 0x95));
                const int8_t ammoType = FieldAt<int8_t>(objData, 0x94);
                const int bank = (ammoType == -1) ? 0 : static_cast<int>(gPlayer->uAmmoBank[ammoType]);

                Retail_SetGameValue(0x31, static_cast<float>(bank), 1);
                Retail_SetGameValue(0x32, static_cast<float>(clip), 1);
                const float ratio = (maxClip > 0) ? (static_cast<float>(clip) / static_cast<float>(maxClip)) : 0.0f;
                Retail_SetGameValue(0x33, ratio, 1);
            }

            const int8_t subType = FieldAt<int8_t>(objData, 0x90);
            int gvId = -1;
            switch (subType) {
            case 0: gvId = 0x37; break;
            case 1: gvId = 0x3b; break;
            case 2: gvId = 0x3a; break;
            case 3: gvId = 0x39; break;
            case 4: gvId = 0x38; break;
            default: break;
            }
            if (gvId >= 0) {
                const int total = Retail_WeaponGetTotalAmmo(heavyInst, gPlayer->uAmmoBank, 1);
                Retail_SetGameValue(gvId, static_cast<float>(total), 1);
            }
        }
    }

    const signed char nextWep = gPlayer->iNextWeapon;
    if (nextWep == 0) {
        Instance* rh = InvItems(gPlayer)[0].pInst;
        Instance* lh = InvItems(gPlayer)[0].pInstLH;
        if (rh != nullptr && lh != nullptr) {
            uint8_t* rhData = FieldAt<uint8_t*>(rh, 0x1c0) + 0x7c;
            uint8_t* lhData = FieldAt<uint8_t*>(lh, 0x1c0) + 0x7c;
            if (rhData != nullptr && lhData != nullptr) {
                const int lhClip = static_cast<int>(FieldAt<uint8_t>(FieldAt<void*>(lh, 0x23c), 0x108));
                const int rhClip = static_cast<int>(FieldAt<uint8_t>(FieldAt<void*>(rh, 0x23c), 0x108));
                const int lhMax = static_cast<int>(lhData[0x19]);
                const int rhMax = static_cast<int>(rhData[0x19]);
                const int totalClip = rhClip + lhClip;
                const int totalMax = rhMax + lhMax;

                Retail_SetGameValue(0x31, static_cast<float>(totalMax), 1);
                Retail_SetGameValue(0x32, static_cast<float>(totalClip), 1);
                Retail_SetGameValue(0x34, static_cast<float>(lhClip), 1);

                const float totalRatio = (totalMax > 0) ? (static_cast<float>(totalClip) / static_cast<float>(totalMax)) : 0.0f;
                const float lhRatio = (lhMax > 0) ? (static_cast<float>(lhClip) / static_cast<float>(lhMax)) : 0.0f;
                Retail_SetGameValue(0x33, totalRatio, 1);
                Retail_SetGameValue(0x35, lhRatio, 1);
            }
        }
    } else if (nextWep != 1) {
        Retail_SetGameValue(0x31, 0.0f, 1);
        Retail_SetGameValue(0x32, 0.0f, 1);
        Retail_SetGameValue(0x33, 0.0f, 1);
    }

    const int pistolTotal =
        Retail_WeaponGetTotalAmmo(InvItems(gPlayer)[0].pInstLH, gPlayer->uAmmoBank, 1) +
        Retail_WeaponGetTotalAmmo(InvItems(gPlayer)[0].pInst, gPlayer->uAmmoBank, 1);
    Retail_SetGameValue(0x36, static_cast<float>(pistolTotal), 1);
}

// 0x005a1be0 (PDB: 0x005a44b0 / ?playerDoWeaponReload@@YAXXZ)
void playerDoWeaponReload()
{
    const signed char curWep = gPlayer->iCurWeapon;
    if (curWep == -1) {
        return;
    }
    Instance* rh = InvItems(gPlayer)[curWep].pInst;
    Instance* lh = InvItems(gPlayer)[curWep].pInstLH;
    if (rh == nullptr && lh == nullptr) {
        return;
    }

    gPlayer->uCombatFlags |= 0x00100000u;
    const uintptr_t weapProp = Retail_InstanceQuery(rh, 0x30);
    uint16_t* pBank = nullptr;
    if (weapProp != 0) {
        const int8_t ammoType = FieldAt<int8_t>(reinterpret_cast<void*>(weapProp), 0x18);
        if (ammoType != -1) {
            pBank = &gPlayer->uAmmoBank[ammoType];
        }
    }

    if (rh != nullptr) {
        Retail_InstancePost(rh, 0x00800127u, reinterpret_cast<uintptr_t>(pBank));
    }
    if (lh != nullptr) {
        Retail_InstancePost(lh, 0x00800127u, reinterpret_cast<uintptr_t>(pBank));
    }
    playerInvUpdateUIWeaponAmmo();
}

// 0x005a1c80 (PDB: 0x005a4550 / ?playerFinishWeaponReload@@YAXXZ)
void playerFinishWeaponReload()
{
    if ((gPlayer->uCombatFlags & 0x00100000u) == 0) {
        playerDoWeaponReload();
    }
    gPlayer->uCombatFlags &= ~0x00100000u;

    const bool keepReady =
        ((gPlayer->uCombatFlags & 0x03000000u) != 0) ||
        (RAZIEL_QueryHandler() == ID_AccurateAimState) ||
        (gPlayer->fHolsterTimer > 0.0f);

    Retail_PlayerInvSetState(keepReady ? 2 : 0x0b);
}

// 0x005a1d00 (PDB: 0x005a45d0 / ?playerInvUpdateUIGearAmmo@@YAXXZ)
void playerInvUpdateUIGearAmmo()
{
    Retail_SetGameValue(0x3d, 0.0f, 1);
    if (gPlayer == nullptr) {
        return;
    }

    if (gPlayer->iCurGear >= 2) {
        Instance* gearInst = InvItems(gPlayer)[gPlayer->iCurGear].pInst;
        if (gearInst != nullptr) {
            int count = static_cast<int>(FieldAt<int16_t>(FieldAt<void*>(gearInst, 0x23c), 0x54));
            if (count < 0) {
                count = 999;
            }
            Retail_SetGameValue(0x3d, static_cast<float>(count), 1);
        } else {
            Retail_SetGameValue(0x3d, 0.0f, 1);
        }
    }

    // Healthpacks (slot 6 -> +0x418)
    Instance* medInst = InvItems(gPlayer)[6].pInst;
    if (medInst != nullptr) {
        int count = static_cast<int>(FieldAt<int16_t>(FieldAt<void*>(medInst, 0x23c), 0x54));
        if (count < 0) {
            count = 999;
        }
        Retail_SetGameValue(0x3e, static_cast<float>(count), 1);
    } else {
        Retail_SetGameValue(0x3e, 0.0f, 1);
    }

    // Grenades (slot 3 -> +0x400)
    Instance* grenInst = InvItems(gPlayer)[3].pInst;
    if (grenInst != nullptr) {
        int count = static_cast<int>(FieldAt<int16_t>(FieldAt<void*>(grenInst, 0x23c), 0x54));
        if (count < 0) {
            count = 999;
        }
        Retail_SetGameValue(0x3f, static_cast<float>(count), 1);

        if (SaveInfoPtr() != nullptr && FieldAt<uint8_t>(SaveInfoPtr(), 0x80) == 0 && count > 0) {
            FieldAt<uint8_t>(SaveInfoPtr(), 0x80) = 1;
            Retail_SetGameValue(0x43, 1.0f, 1);
        }

        uint32_t& drawGroupFlags = FieldAt<uint32_t>(s_playerInstance, 0xdc);
        drawGroupFlags &= 0xffffff0fu;
        if (count < 4) {
            const uint32_t hideMask = static_cast<uint32_t>(static_cast<int32_t>(0xffffff80u) >> (3 - count)) & 0xf0u;
            drawGroupFlags |= hideMask;
        }
    } else {
        Retail_SetGameValue(0x3f, 0.0f, 1);
        FieldAt<uint32_t>(s_playerInstance, 0xdc) |= 0xf0u;
    }
}

// 0x005a1e90 (PDB: 0x005a4760 / ?playerInvSelectGear@@YAXD@Z)
void playerInvSelectGear(char item)
{
    if (item != -1 && InvItems(gPlayer)[static_cast<int>(item)].pInst != nullptr) {
        gPlayer->iCurGear = static_cast<signed char>(item);
#ifdef TRL_USE_RETAIL_GLOBALS
        using NotifyFn = void(__thiscall*)(void*, int);
        reinterpret_cast<NotifyFn>(0x00453ce0u)(reinterpret_cast<void*>(0x00f150e0u), static_cast<int>(item));
#endif
        playerInvUpdateUIGearAmmo();
    } else {
        gPlayer->iCurGear = -1;
    }
}

// 0x005a1ed0 (PDB: 0x005a47a0 / ?playerInvGetObj@@YAPAUObject@@DD@Z)
Object* playerInvGetObj(char itemType, char subType)
{
    int entryIdx = -1;
    switch (static_cast<int>(itemType)) {
    case 0:
        if (subType == 0) {
            entryIdx = 6;
#ifdef TRL_USE_RETAIL_GLOBALS
            void* unlocks = FieldAt<void*>(GameDBPtr(), 0x4c);
            using HasUnlockFn = bool(__thiscall*)(void*, int);
            auto hasUnlock = reinterpret_cast<HasUnlockFn>(0x0046e750u);
            if (hasUnlock(unlocks, 3)) {
                entryIdx = 9;
            } else if (hasUnlock(unlocks, 2)) {
                entryIdx = 8;
            } else if (hasUnlock(unlocks, 1)) {
                entryIdx = 7;
            }
#endif
        } else if (subType == 1) {
            entryIdx = 10;
        }
        break;
    case 1:
        if (subType >= 0 && subType <= 6) {
            entryIdx = 11 + static_cast<int>(subType);
        }
        break;
    case 2:
        entryIdx = 0x17;
        break;
    case 3:
        entryIdx = 0x12;
        break;
    case 6:
        entryIdx = 0x16;
        break;
    case 7:
        entryIdx = 0x18;
        break;
    case 8:
        if (subType == 0) entryIdx = 0x14;
        else if (subType == 1) entryIdx = 0x18;
        else if (subType == 2) entryIdx = 0x15;
        break;
    case 9:
        entryIdx = 0x13;
        break;
    default:
        break;
    }

    if (entryIdx < 0) {
        return nullptr;
    }

    InvObjEntry& entry = InvObjTable()[entryIdx];
    if (entry.obj == nullptr) {
#ifdef TRL_USE_RETAIL_GLOBALS
        using StreamObjFn = void(__cdecl*)(const char*, int);
        using GetResMgrFn = void*(__cdecl*)();
        reinterpret_cast<StreamObjFn>(0x005d3e00u)(entry.name, -1);
        void* resMgr = reinterpret_cast<GetResMgrFn>(0x0045c390u)();
        void** vtbl = *reinterpret_cast<void***>(resMgr);
        reinterpret_cast<void(__thiscall*)(void*)>(vtbl[8])(resMgr);
#endif
    }
    return entry.obj;
}

// 0x005a2060 (PDB: 0x005a4930 / ?playerInvInUse@@YA_NXZ)
bool playerInvInUse()
{
    if (gPlayer->iCurItem == -1) {
        return false;
    }
    return (gPlayer->uInvState != 0 && gPlayer->uInvState != 0x0b);
}

// 0x005a2080 (PDB: 0x005a4950 / ?playerInvDeleteItem@@YAXH@Z)
void playerInvDeleteItem(int slot)
{
    SInvItem& item = InvItems(gPlayer)[slot];
    if (item.pInst != nullptr) {
        Retail_InstanceKill(item.pInst);
        item.pInst = nullptr;
    }
    if (item.pInstLH != nullptr) {
        Retail_InstanceKill(item.pInstLH);
        item.pInstLH = nullptr;
    }

    if (slot == 1) {
        gPlayer->iCurWeaponSubType = -1;
        Retail_SetGameValue(0x2b, -1.0f, 1);
    } else if (slot == 8) {
        gPlayer->iLastGearSubType = -1;
        playerInvUpdateUIGearAmmo();
    } else if (slot == 0) {
        Retail_SetGameValue(0x29, 0.0f, 1);
        Retail_SetGameValue(0x2a, -1.0f, 1);
    } else if (slot > 1) {
        playerInvUpdateUIGearAmmo();
    }
}

// 0x005a2140 (PDB: 0x005a4a10 / ?playerInvGiveAmmo@@YA_NPAUPlayerData@@PAUInstance@@@Z)
bool playerInvGiveAmmo(PlayerData* pd, Instance* pickup)
{
    const uintptr_t weapProp = Retail_InstanceQuery(pickup, 0x30);
    if (weapProp != 0) {
        const int8_t ammoType = FieldAt<int8_t>(reinterpret_cast<void*>(weapProp), 0x18);
        if (ammoType == -1) {
            return false;
        }
        const uint16_t maxAmmo = FieldAt<uint16_t>(playerData, 0x786 + ammoType * 2);
        uint16_t& bankAmmo = pd->work.uAmmoBank[ammoType];
        if (bankAmmo >= maxAmmo) {
            return false;
        }
        const uint32_t prevAmmo = bankAmmo;
        const uint16_t addAmmo = static_cast<uint16_t>(Retail_InstanceQuery(pickup, 0x4a));
        bankAmmo = static_cast<uint16_t>(bankAmmo + addAmmo);
        if (bankAmmo > maxAmmo) {
            bankAmmo = maxAmmo;
        }
        Retail_SetGameValue(0x3c, static_cast<float>(bankAmmo - prevAmmo), 1);
        playerInvUpdateUIWeaponAmmo();
        return true;
    }

    void* objData = FieldAt<void*>(pickup, 0x1c0);
    if (objData == nullptr) {
        return false;
    }
    const int8_t slot = FieldAt<int8_t>(objData, 0x4d);
    Instance* existing = InvItems(&pd->work)[slot].pInst;
    if (existing == nullptr) {
        return false;
    }
    int16_t& curCount = FieldAt<int16_t>(FieldAt<void*>(existing, 0x23c), 0x54);
    const int16_t maxCount = FieldAt<int16_t>(objData, 0x7c);
    if (curCount >= maxCount) {
        return false;
    }
    const int16_t addCount = FieldAt<int16_t>(objData, 0x7e);
    curCount = static_cast<int16_t>(curCount + addCount);
    if (curCount > maxCount) {
        curCount = maxCount;
    }
    playerInvUpdateUIGearAmmo();
    return true;
}

// 0x005a2280 (PDB: 0x005a4b50 / ?playerCanHaveItem@@YA_NPAUInstance@@_N@Z)
bool playerCanHaveItem(Instance* pickup, bool showFullHint)
{
    if (FieldAt<uint32_t>(pickup, 0xb8) != 0 || Retail_InstanceQuery(pickup, 0x49) == 0) {
        return false;
    }

    if (Retail_ObjCheckType(pickup, 0) != 0 || Retail_ObjCheckType(pickup, 0x27) != 0) {
        const uintptr_t itemProp = Retail_InstanceQuery(pickup, 0x2f);
        const uintptr_t weapProp = Retail_InstanceQuery(pickup, 0x30);
        if (itemProp == 0 || weapProp == 0) {
            return false;
        }
        const int8_t slot = FieldAt<int8_t>(reinterpret_cast<void*>(itemProp), 0x45);
        if (slot <= -1) {
            return false;
        }
        Instance* existing = InvItems(gPlayer)[slot].pInst;
        if (existing == nullptr) {
            return true;
        }
        const uintptr_t existingWeapProp = Retail_InstanceQuery(existing, 0x30);
        if (FieldAt<int8_t>(reinterpret_cast<void*>(existingWeapProp), 0x14) !=
            FieldAt<int8_t>(reinterpret_cast<void*>(weapProp), 0x14)) {
            return true;
        }
        const int8_t ammoType = FieldAt<int8_t>(reinterpret_cast<void*>(weapProp), 0x18);
        if (ammoType == -1) {
            return false;
        }
        const bool canAdd = gPlayer->uAmmoBank[ammoType] < FieldAt<uint16_t>(playerData, 0x786 + ammoType * 2);
        if (!canAdd && showFullHint) {
            Retail_TriggerFadeGroup(3);
        }
        return canAdd;
    }

    if (Retail_ObjCheckType(pickup, 0x23) != 0) {
        const uintptr_t itemProp = Retail_InstanceQuery(pickup, 0x2f);
        void* objData = FieldAt<void*>(pickup, 0x1c0);
        if (itemProp == 0 || objData == nullptr) {
            return false;
        }
        const int8_t slot = FieldAt<int8_t>(reinterpret_cast<void*>(itemProp), 0x45);
        Instance* existing = InvItems(gPlayer)[slot].pInst;
        if (existing == nullptr) {
            return true;
        }
        const int16_t curCount = FieldAt<int16_t>(FieldAt<void*>(existing, 0x23c), 0x54);
        if (curCount < FieldAt<int16_t>(objData, 0x7c)) {
            return true;
        }
        if (showFullHint) {
            Retail_TriggerFadeGroup((slot == 6) ? 5 : 4);
        }
        return false;
    }

    if (Retail_ObjCheckType(pickup, 0x26) != 0) {
        const float effectiveHP = gPlayer->HitPoints + static_cast<float>(gPlayer->uHealEffect);
        if (Retail_GetMaxHealth() > effectiveHP) {
            return true;
        }
        if (showFullHint) {
            Retail_TriggerFadeGroup(5);
        }
    }

    return false;
}

// 0x005a2450 (PDB: 0x005a4d20 / ?razGetHeldItem@@YAPAUInstance@@_N@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from razGetCurrentItem & playerInvInUse]
Instance* razGetHeldItem(bool leftHand)
{
    if (!playerInvInUse()) {
        return nullptr;
    }
    return razGetCurrentItem(leftHand);
}

// 0x005a2490 (PDB: 0x005a4d60 / ?razGetCurrentItem@@YAPAUInstance@@_N@Z)
Instance* razGetCurrentItem(bool leftHand)
{
    const signed char curItem = gPlayer->iCurItem;
    if (curItem == -1) {
        return nullptr;
    }
    const SInvItem& item = InvItems(gPlayer)[curItem];
    return leftHand ? item.pInstLH : item.pInst;
}

// 0x005a24c0 (PDB: 0x005a4d90 / ?GetWeaponLongRangeDist@@YAMXZ)
float GetWeaponLongRangeDist()
{
    if (gPlayer->iCurWeapon == -1) {
        return 0.0f;
    }
    const int unitId = static_cast<int>(FieldAt<int16_t>(s_playerInstance, 0xb2));
    void* level = Retail_GetLevelWithID(unitId);
    if (level != nullptr) {
        const char* levelName = FieldAt<const char*>(level, 0x80);
        if (levelName != nullptr && std::memcmp(levelName, "grave9", 7) == 0) {
            return FieldAt<float>(playerData, 0x3a4);
        }
    }
    Instance* weap = InvItems(gPlayer)[gPlayer->iCurWeapon].pInst;
    void* objData = FieldAt<void*>(weap, 0x1c0);
    return FieldAt<float>(objData, 0xa0);
}

// ---------------------------------------------------------------------------
// Procs 27..40: Motion, Water, Anim Blend, Controllers
// ---------------------------------------------------------------------------

// 0x005a2540 (PDB: 0x005a4e10 / ?razApplyMotion@@YAMPAUCharacterState@@@Z)
float razApplyMotion(CharacterState* cs)
{
    cdc::Vector3 move{};
    if (gPlayer->vanim == 0x49) {
        move.y = -FieldAt<float>(playerData, 0x3c);
    } else if (gPlayer->vanim == 0x87) {
        move.y = -FieldAt<float>(playerData, 0x38);
    } else {
        const int rootSeg = FieldAt<int>(playerData, 0x1f0);
        Instance* inst = FieldAt<Instance*>(cs, 0x00);
        void* animGraph = FieldAt<void*>(FieldAt<void*>(inst, 0xf4), 0x04);
        if (Retail_AnimCtrlExists(animGraph, rootSeg, 0x22)) {
            Retail_AnimCtrlDisable(animGraph, rootSeg, 0x22);
        }
    }

    if (move.y != 0.0f) {
        const int rootSeg = FieldAt<int>(playerData, 0x1f0);
        Instance* inst = FieldAt<Instance*>(cs, 0x00);
        void* animGraph = FieldAt<void*>(FieldAt<void*>(inst, 0xf4), 0x04);
        if (!Retail_AnimCtrlExists(animGraph, rootSeg, 0x22)) {
            Retail_AnimCtrlEnable(animGraph, rootSeg, 0x22);
        }
        void* animSection = FieldAt<void*>(animGraph, 0x120);
        const float speed = FieldAt<float>(animSection, 0x50);
        float dt = 1.0f;
#ifdef TRL_USE_RETAIL_GLOBALS
        dt = reinterpret_cast<float(__cdecl*)()>(0x004e02e0u)();
#endif
        move.y = move.y * speed * dt * 0.01f;
        Retail_AnimCtrlSetVector(animGraph, rootSeg, 0x22, &move);
    }

    return -move.y;
}

// 0x005a26c0 (PDB: 0x005a4f90 / ?razResetMotion@@YAXPAUInstance@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from razApplyMotion]
void razResetMotion(Instance* instance)
{
    if (instance == nullptr || playerData == nullptr) {
        return;
    }
    const int rootSeg = FieldAt<int>(playerData, 0x1f0);
    void* animGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    if (Retail_AnimCtrlExists(animGraph, rootSeg, 0x22)) {
        Retail_AnimCtrlDisable(animGraph, rootSeg, 0x22);
    }
}

// 0x005a2730 (PDB: 0x005a5000 / ?razEnterWater@@YAXPAUPlayerData@@PAUevPhysicsSwimData@@H@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::swimStatus]
void razEnterWater(PlayerData* pd, evPhysicsSwimData* swimData, int mode)
{
    (void)mode;
    if (pd == nullptr || swimData == nullptr) {
        return;
    }
    pd->work.currentWaterZ = swimData->WaterLevel;
    pd->work.swimStatus |= 0x01u;
}

// 0x005a2870 (PDB: 0x005a5140 / ?razSetSwimVelocity@@YAXPAUInstance@@MM@Z)
void razSetSwimVelocity(Instance* instance, float targetSpeed, float speedAdjust)
{
    void* animGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    void* animSection = FieldAt<void*>(animGraph, 0x120);
    const float speedMult = FieldAt<float>(animSection, 0x50);

    std::memset(RawBytes(instance) + 0x190, 0, 16);
    gPlayer->swimTargetSpeed = targetSpeed * speedMult;
    gPlayer->swimSpeedAdjustment = speedAdjust;
}

// 0x005a28c0 (PDB: 0x005a5190 / ?GetAnimBlendIndex@@YAHPAUInstance@@H@Z)
int GetAnimBlendIndex(Instance* instance, int animIdx)
{
    (void)instance;
    int16_t** table = FieldAt<int16_t**>(playerData, 0x78);
    void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
    const int16_t charType = FieldAt<int16_t>(objData, 0x2d8);
    int16_t blendIdx = table[charType][animIdx];
    if (blendIdx < 0) {
        blendIdx = table[0][animIdx];
    }
    return static_cast<int>(blendIdx);
}

// 0x005a28f0 (PDB: 0x005a51c0 / ?PLAYER_PlayHostedAnimWithUserTransformSafely@@YAXPAUInstance@@IH@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + AnimProcessor]
void PLAYER_PlayHostedAnimWithUserTransformSafely(Instance* host, unsigned int animId, int flags)
{
    (void)host; (void)animId; (void)flags;
}

// 0x005a29b0 (PDB: 0x005a5280 / ?razQueryVAnim@@YAHPAUCharacterState@@D@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::vanim]
int razQueryVAnim(CharacterState* cs, char section)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int(__cdecl*)(CharacterState*, char);
    return reinterpret_cast<Fn>(0x005a29b0u)(cs, section);
#else
    (void)cs; (void)section;
    return (gPlayer != nullptr) ? gPlayer->vanim : -1;
#endif
}

// 0x005a29f0 (PDB: 0x005a52c0 / ?playerQueryCombatBlendIndex@@YAHPAUInstance@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::iCurWeapon]
int playerQueryCombatBlendIndex(Instance* instance)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int(__cdecl*)(Instance*);
    return reinterpret_cast<Fn>(0x005a29f0u)(instance);
#else
    (void)instance;
    return (gPlayer != nullptr) ? static_cast<int>(gPlayer->iCurWeapon) : -1;
#endif
}

// 0x005a2a50 (PDB: 0x005a5320 / ?razLaunchBubbles@@YAXHHH@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
void razLaunchBubbles(int seg, int count, int type)
{
    (void)seg; (void)count; (void)type;
}

// 0x005a2ae0 (PDB: 0x005a53b0 / ?razDetachWingControllers@@YAXXZ)
void razDetachWingControllers()
{
    const int numCloths = FieldAt<int>(s_playerInstance, 0x24c);
    uint8_t* cloths = FieldAt<uint8_t*>(s_playerInstance, 0x250);
    for (int i = 0; i < numCloths; ++i) {
        Retail_ClothSetActive(cloths + i * 0xf0, 0);
    }
    FieldAt<uint32_t>(s_playerInstance, 0xac) &= ~1u;
}

// 0x005a2b40 (PDB: 0x005a5410 / ?GetHeightBias@@YAMXZ)
float GetHeightBias()
{
    void* extra = FieldAt<void*>(s_playerInstance, 0x23c);
    void* stateInfo = FieldAt<void*>(extra, 0x04);
    const int stateId = FieldAt<int>(stateInfo, 0x04);
    const float height = FieldAt<float>(playerData, 0x08);
    if (stateId == ID_CrouchState || stateId == 0x2e) {
        return height * 0.2f;
    }
    return height * 0.7f;
}

// 0x005a2b80 (PDB: 0x005a5450 / ?razDetachControllers@@YAXXZ)
void razDetachControllers()
{
    const uint16_t rootSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x1f0));
    const uint16_t pelvisSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x1f4));
    const uint16_t headSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x22c));
    const uint16_t neckSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x228));
    const uint16_t chestSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x220));
    const uint16_t spineSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x21c));
    const uint16_t lArmSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x238));
    const uint16_t rArmSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x24c));
    const uint16_t head2Seg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x230));

    const uint16_t entries[19][2] = {
        { rootSeg,   0x26 }, { rootSeg,   0x64 }, { rootSeg,   0x20 },
        { rootSeg,   0x22 }, { rootSeg,   0x08 }, { rootSeg,   0x0e },
        { pelvisSeg, 0x26 }, { pelvisSeg, 0x0e }, { pelvisSeg, 0x0a },
        { headSeg,   0x0e }, { headSeg,   0x08 }, { neckSeg,   0x0e },
        { chestSeg,  0x0e }, { spineSeg,  0x0e }, { spineSeg,  0x08 },
        { lArmSeg,   0x0e }, { lArmSeg,   0x4c }, { rArmSeg,   0x4c },
        { head2Seg,  0x0a },
    };

    void* animGraph = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
    for (int i = 0; i < 19; ++i) {
        Retail_AnimCtrlDetach(animGraph, entries[i][0], entries[i][1]);
    }

    Retail_AnimCtrlDetach(animGraph, FieldAt<int>(playerData, 0x254), 0x80);
    Retail_AnimCtrlDetach(animGraph, FieldAt<int>(playerData, 0x214), 0x80);
    Retail_AnimCtrlDetach(animGraph, FieldAt<int>(playerData, 0x204), 0x80);

    gPlayer->footLockControllerLeft = nullptr;
    gPlayer->footLockControllerRight = nullptr;
    gPlayer->handLockControllerLeft = nullptr;
    gPlayer->handLockControllerRight = nullptr;
    gPlayer->interpoBlend = nullptr;
    gPlayer->rNodeController = nullptr;

    razDetachWingControllers();
}

// 0x005a2e60 (PDB: 0x005a5730 / ?razAttachWingControllers@@YAXHH@Z)
void razAttachWingControllers(int startIdx, int count)
{
    uint8_t* cloths = FieldAt<uint8_t*>(s_playerInstance, 0x250);
    const int numCloths = FieldAt<int>(s_playerInstance, 0x24c);

    for (int i = 0; i < startIdx; ++i) {
        Retail_ClothSetActive(cloths + i * 0xf0, 0);
    }
    const int endIdx = startIdx + count;
    for (int i = endIdx; i < numCloths; ++i) {
        Retail_ClothSetActive(cloths + i * 0xf0, 0);
    }
    for (int i = startIdx; i < endIdx; ++i) {
        Retail_ClothInitState(cloths + i * 0xf0);
    }
    FieldAt<uint32_t>(s_playerInstance, 0xac) |= 1u;
}

// 0x005a2f20 (PDB: 0x005a57f0 / ?razAttachControllers@@YAXXZ)
void razAttachControllers()
{
    const uint16_t rootSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x1f0));
    const uint16_t pelvisSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x1f4));
    const uint16_t headSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x22c));
    const uint16_t neckSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x228));
    const uint16_t chestSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x220));
    const uint16_t spineSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x21c));
    const uint16_t lArmSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x238));
    const uint16_t rArmSeg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x24c));
    const uint16_t head2Seg = static_cast<uint16_t>(FieldAt<int>(playerData, 0x230));

    const uint16_t entries[19][2] = {
        { rootSeg,   0x26 }, { rootSeg,   0x64 }, { rootSeg,   0x20 },
        { rootSeg,   0x22 }, { rootSeg,   0x08 }, { rootSeg,   0x0e },
        { pelvisSeg, 0x26 }, { pelvisSeg, 0x0e }, { pelvisSeg, 0x0a },
        { headSeg,   0x0e }, { headSeg,   0x08 }, { neckSeg,   0x0e },
        { chestSeg,  0x0e }, { spineSeg,  0x0e }, { spineSeg,  0x08 },
        { lArmSeg,   0x0e }, { lArmSeg,   0x4c }, { rArmSeg,   0x4c },
        { head2Seg,  0x0a },
    };

    void* animGraph = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
    for (int i = 0; i < 19; ++i) {
        if (!Retail_AnimCtrlHas(animGraph, entries[i][0], entries[i][1])) {
            Retail_AnimCtrlAttach(animGraph, entries[i][0], entries[i][1]);
        }
        Retail_AnimCtrlDisable(animGraph, entries[i][0], entries[i][1]);
    }

    const int ikSegs[7] = {
        FieldAt<int>(playerData, 0x208),
        FieldAt<int>(playerData, 0x218),
        FieldAt<int>(playerData, 0x240),
        FieldAt<int>(playerData, 0x254),
        FieldAt<int>(playerData, 0x234),
        FieldAt<int>(playerData, 0x248),
        FieldAt<int>(playerData, 0x1f4),
    };
    for (int i = 0; i < 7; ++i) {
        if (!Retail_AnimCtrlHas(animGraph, ikSegs[i], 0x80)) {
            Retail_AnimCtrlAttach(animGraph, ikSegs[i], 0x80);
        }
        Retail_AnimCtrlDisable(animGraph, ikSegs[i], 0x80);
    }

    if (FieldAt<int>(s_playerInstance, 0x24c) >= 1) {
        razAttachWingControllers(0, 1);
    }
}

// ---------------------------------------------------------------------------
// Procs 41..56: Player Events, Contextual Mode, Idle, Debug Switch, Segments
// ---------------------------------------------------------------------------

// 0x005a3670 (PDB: 0x005a5f40 / ?razSetPlayerEvent@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::playerEvent]
void razSetPlayerEvent()
{
    if (gPlayer != nullptr) {
        gPlayer->playerEventHistory |= gPlayer->playerEvent;
    }
}

// 0x005a3830 (PDB: 0x005a6100 / ?razClearPlayerEvent@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::playerEvent]
void razClearPlayerEvent()
{
    if (gPlayer != nullptr) {
        gPlayer->playerEvent = 0;
    }
}

// 0x005a3850 (PDB: 0x005a6120 / ?razSetPlayerEventHistory@@YAXI@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::playerEventHistory]
void razSetPlayerEventHistory(unsigned int eventBits)
{
    if (gPlayer != nullptr) {
        gPlayer->playerEventHistory |= eventBits;
    }
}

// 0x005a3870 (PDB: 0x005a6140 / ?razSetPlayerEventHistory2@@YAXI@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::playerEvent]
void razSetPlayerEventHistory2(unsigned int eventBits)
{
    if (gPlayer != nullptr) {
        gPlayer->playerEvent |= eventBits;
    }
}

// 0x005a3890 (PDB: 0x005a6160 / ?RAZIEL_StartNewGame@@YAXXZ)
void RAZIEL_StartNewGame()
{
    // Retail jumps directly to 0x004dee60 (shared no-op return)
}

// 0x005a38a0 (PDB: 0x005a6170 / ?razGetContextualMode@@YAHHH@Z)
int razGetContextualMode(int mode, int seg)
{
    (void)mode;
    void* groundMat = FieldAt<void*>(s_playerInstance, 0x1e8);
    void* waterMat = FieldAt<void*>(s_playerInstance, 0x218);
    uint8_t ctxMode = (groundMat != nullptr) ? FieldAt<uint8_t>(groundMat, 0x09) : 0;
    FieldAt<uint8_t>(s_playerInstance, 0xd7) = ctxMode;

    if (waterMat != nullptr) {
        const float waterZ = FieldAt<float>(s_playerInstance, 0x178);
        const float posZ = FieldAt<float>(s_playerInstance, 0x18);
        if (waterZ > posZ) {
            const uint8_t wType = FieldAt<uint8_t>(waterMat, 0x09);
            if (wType == 9) {
                FieldAt<uint8_t>(s_playerInstance, 0xd7) = 9;
            } else if (ctxMode == 10 || wType == 10) {
                FieldAt<uint8_t>(s_playerInstance, 0xd7) = ((waterZ - posZ) >= 32.0f) ? 3 : 2;
            }
            FieldAt<uint8_t>(s_playerInstance, 0xd7) = 2;
        }
    }

    if (gPlayer->attachedMarkup != nullptr) {
        if (seg == FieldAt<int>(playerData, 0x208) || seg == FieldAt<int>(playerData, 0x218)) {
            FieldAt<uint8_t>(s_playerInstance, 0xd7) = FieldAt<uint8_t>(gPlayer, 0xc44);
        } else {
            FieldAt<uint8_t>(s_playerInstance, 0xd7) = FieldAt<uint8_t>(gPlayer, 0xc40);
            return static_cast<int>(static_cast<int8_t>(FieldAt<uint8_t>(s_playerInstance, 0xd7)));
        }
    }

    return static_cast<int>(static_cast<int8_t>(FieldAt<uint8_t>(s_playerInstance, 0xd7)));
}

// 0x005a3970 (PDB: 0x005a6240 / ?razAdjustRoot@@YAXPAUInstance@@@Z)
void razAdjustRoot(Instance* instance)
{
    uint8_t* matrices = FieldAt<uint8_t*>(instance, 0x80);
    const float zDiff = FieldAt<float>(matrices, 0x78) - FieldAt<float>(matrices, 0x38);
    if (zDiff <= 180.0f) {
        const int pelvisSeg = FieldAt<int>(playerData, 0x1f4);
        void* animGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
        if (Retail_AnimCtrlExists(animGraph, pelvisSeg, 0x26)) {
#ifdef TRL_USE_RETAIL_GLOBALS
            using SetFloatFn = void(__thiscall*)(void*, int, int, float);
            reinterpret_cast<SetFloatFn>(0x004775f0u)(animGraph, pelvisSeg, 0x26, 300.0f);
#endif
        }
    } else {
        gPlayer->smoothMode = 1;
    }
}

// 0x005a39f0 (PDB: 0x005a62c0 / ?razIsIdleValid@@YA_NPBUIdle@@@Z)
bool razIsIdleValid(const Idle* idle)
{
    if (idle == nullptr || idle->animId == 0) {
        return false;
    }

    if (gPlayer->lastIdle != nullptr) {
        if (idle == gPlayer->lastIdle) {
            return false;
        }
        if ((gPlayer->idleTime - gPlayer->lastIdleTime) < idle->repeatDelay) {
            return false;
        }
        if (gPlayer->idleTime < idle->minIdleTime) {
            return false;
        }
        if (idle->maxIdleTime > 0.0f && gPlayer->idleTime > idle->maxIdleTime) {
            return false;
        }
    }

    if (FieldAt<int>(gPlayer, 0x23c) != static_cast<int>(idle->requiredMode)) {
        return false;
    }

    const int outfitIdx = FieldAt<int>(gPlayer, 0xcfc);
    const int outfitBit = 0x8000 >> outfitIdx;
    if ((static_cast<int>(idle->outfitMask) & outfitBit) == 0) {
        return false;
    }

    if (idle->conditionType != 0) {
        switch (idle->conditionType) {
        case 2: // Any weather active
            if (WeatherFlags()[0] == 0 && WeatherFlags()[1] == 0 && WeatherFlags()[2] == 0) {
                return false;
            }
            break;
        case 3: // Weather 0 active
            if (WeatherFlags()[0] == 0) {
                return false;
            }
            break;
        case 4: // Always valid
            break;
        case 5: // Specific player query 0x12a
            if (Retail_InstanceQueryEx(s_playerInstance, 0x12a, 8) == 0) {
                return false;
            }
            break;
        case 6: { // Level 105 or costume B
            if (Retail_GetGameValue(0x28) != 105.0f) {
                void* outfitTable = FieldAt<void*>(GameDBPtr(), 0x0c);
                if (PlayerObjId() != static_cast<int32_t>(FieldAt<int16_t>(outfitTable, 0x0a))) {
                    return false;
                }
            }
            break;
        }
        case 7: { // Level 101/102 or costume A
            const float lvl = Retail_GetGameValue(0x28);
            if (lvl != 101.0f && lvl != 102.0f) {
                void* outfitTable = FieldAt<void*>(GameDBPtr(), 0x0c);
                if (PlayerObjId() != static_cast<int32_t>(FieldAt<int16_t>(outfitTable, 0x08))) {
                    return false;
                }
            }
            break;
        }
        case 8: // Wet/dirty flag
            if (WetDirtyFlag() != 1) {
                return false;
            }
            break;
        default:
            break;
        }
    }

    const uint32_t roll = Retail_RandomU32() % 101u;
    return static_cast<int32_t>(idle->probability) >= static_cast<int32_t>(roll);
}

// 0x005a3bc0 (PDB: 0x005a6490 / ?razValidateInstances@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player pointers]
void razValidateInstances()
{
    if (gPlayer == nullptr) {
        return;
    }
    if (gPlayer->attackedBy != nullptr && (FieldAt<uint32_t>(gPlayer->attackedBy, 0xa4) & 0x20u) != 0) {
        gPlayer->attackedBy = nullptr;
    }
    if (gPlayer->blockInstance != nullptr && (FieldAt<uint32_t>(gPlayer->blockInstance, 0xa4) & 0x20u) != 0) {
        gPlayer->blockInstance = nullptr;
    }
    if (gPlayer->hitSender != nullptr && (FieldAt<uint32_t>(gPlayer->hitSender, 0xa4) & 0x20u) != 0) {
        gPlayer->hitSender = nullptr;
    }
}

// 0x005a3c10 (PDB: 0x005a64e0 / ?razGetEngagementMask@@YAIPAUInstance@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
unsigned int razGetEngagementMask(Instance* instance)
{
    if (instance == nullptr) {
        return 0;
    }
    return static_cast<unsigned int>(Retail_InstanceQuery(instance, 0x24));
}

// 0x005a3cd0 (PDB: 0x005a65a0 / ?RAZIEL_QueryHandler@@YAHXZ)
int RAZIEL_QueryHandler()
{
    void* stack = FieldAt<void*>(gPlayerSM, 0x04);
    void* topNode = FieldAt<void*>(stack, 0x00);
    void* stateInfo = FieldAt<void*>(topNode, 0x10);
    return FieldAt<int>(stateInfo, 0x04);
}

// 0x005a3cf0 (PDB: 0x005a65c0 / ?PLAYER_DebugSwitchPlayerCharacter@@YAXXZ)
void PLAYER_DebugSwitchPlayerCharacter()
{
    if (s_playerInstance == nullptr) {
        return;
    }
    int32_t nextObjId = PendingPlayerObjId();
    if (nextObjId == 0 && GameDBPtr() != nullptr) {
        void* curObj = FieldAt<void*>(s_playerInstance, 0x94);
        const int32_t curId = FieldAt<int32_t>(curObj, 0x08);
        int16_t* outfitTable = FieldAt<int16_t*>(GameDBPtr(), 0x0c);
        const int count = static_cast<int>(outfitTable[0]);
        int idx = 0;
        while (idx < count && static_cast<int32_t>(outfitTable[1 + idx]) != curId) {
            ++idx;
        }
        ++idx;
        if (idx >= count) {
            idx = 0;
        }
        nextObjId = static_cast<int32_t>(outfitTable[1 + idx]);
    }
    PlayerObjId() = nextObjId;
    PendingPlayerObjId() = 0;
}

// 0x005a3f30 (PDB: 0x005a6800 / ?razTriggerHitReactionEffects@@YAXPAUInstance@@HEH@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + OBJ_TriggerHitReactionEffects]
void razTriggerHitReactionEffects(Instance* instance, int effectId, uint8_t flags, int param)
{
    if (instance == nullptr) {
        return;
    }
#ifdef TRL_USE_RETAIL_GLOBALS
    using TriggerFn = void(__cdecl*)(Instance*, int, uint8_t, int, const cdc::Vector3*);
    const cdc::Vector3* pos = reinterpret_cast<const cdc::Vector3*>(RawBytes(instance) + 0x10);
    reinterpret_cast<TriggerFn>(0x005313b0u)(instance, effectId, flags, param, pos);
#else
    (void)effectId; (void)flags; (void)param;
#endif
}

// 0x005a4040 (PDB: 0x005a6910 / ?razFindClosestSegmentToPoint@@YAHPAUInstance@@PAVVector3@cdc@@@Z)
int razFindClosestSegmentToPoint(Instance* instance, cdc::Vector3* point)
{
    void* objData = FieldAt<void*>(instance, 0x1c0);
    void* obj = FieldAt<void*>(instance, 0x94);
    const int8_t modelIdx = FieldAt<int8_t>(instance, 0xb0);
    void** models = FieldAt<void**>(obj, 0x20);
    void* model = models[modelIdx];
    const int numSegs = FieldAt<int>(model, 0x04);

    if (point == nullptr) {
        return (numSegs > 1) ? 1 : 0;
    }

    float bestDistSq = 4294967296.0f; // 0x4f800000
    int bestSeg = -1;
    uint8_t* matrices = FieldAt<uint8_t*>(instance, 0x80);

    for (int i = 0; i < numSegs; ++i) {
        const float* segPos = reinterpret_cast<const float*>(matrices + i * 0x40 + 0x30);
        const float dx = point->x - segPos[0];
        const float dy = point->y - segPos[1];
        const float dz = point->z - segPos[2];
        const float distSq = dx * dx + dy * dy + dz * dz;

        if (bestSeg == -1 || distSq < bestDistSq) {
            const uint8_t numExcluded = FieldAt<uint8_t>(objData, 0x8c);
            const uint8_t* excluded = FieldAt<const uint8_t*>(objData, 0x88);
            bool skip = false;
            for (uint8_t e = 0; e < numExcluded; ++e) {
                if (static_cast<int>(static_cast<int8_t>(excluded[e * 4])) == i) {
                    skip = true;
                    break;
                }
            }
            if (!skip) {
                bestDistSq = distSq;
                bestSeg = i;
            }
        }
    }
    return bestSeg;
}

// 0x005a4150 (PDB: 0x005a6a20 / ?razSegmentCollisionOn@@YAXPAUInstance@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
void razSegmentCollisionOn(Instance* instance)
{
    if (instance != nullptr) {
        FieldAt<uint32_t>(instance, 0xa8) |= 0x00000100u;
    }
}

// 0x005a41a0 (PDB: 0x005a6a70 / ?razSegmentCollisionOff@@YAXPAUInstance@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
void razSegmentCollisionOff(Instance* instance)
{
    if (instance != nullptr) {
        FieldAt<uint32_t>(instance, 0xa8) &= ~0x00000100u;
    }
}

// ---------------------------------------------------------------------------
// Procs 57..70: Weapon Queries, Bonesets, Combat Movement, Ready/Away
// ---------------------------------------------------------------------------

// 0x005a41f0 (PDB: 0x005a6ac0 / ?playerWeaponSniper@@YA_NXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + playerSetWeaponIKFlags]
bool playerWeaponSniper()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x005a41f0u)();
#else
    Instance* weap = razGetCurrentItem(false);
    if (weap == nullptr) {
        return false;
    }
    const uintptr_t weapProp = Retail_InstanceQuery(weap, 0x30);
    return (weapProp != 0) && ((FieldAt<uint32_t>(reinterpret_cast<void*>(weapProp), 0xa0) & 0x00000001u) != 0);
#endif
}

// 0x005a4240 (PDB: 0x005a6b10 / ?playerWeaponAuto@@YA_NXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + playerSetWeaponIKFlags]
bool playerWeaponAuto()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x005a4240u)();
#else
    Instance* weap = razGetCurrentItem(false);
    if (weap == nullptr) {
        return false;
    }
    const uintptr_t weapProp = Retail_InstanceQuery(weap, 0x30);
    return (weapProp != 0) && ((FieldAt<uint32_t>(reinterpret_cast<void*>(weapProp), 0xa0) & 0x00000002u) != 0);
#endif
}

// 0x005a4290 (PDB: 0x005a6b60 / ?playerInvItemThrown@@YA_ND@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
bool playerInvItemThrown(char item)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)(char);
    return reinterpret_cast<Fn>(0x005a4290u)(item);
#else
    const signed char slot = (item == -1) ? gPlayer->iCurItem : static_cast<signed char>(item);
    return (slot == 3);
#endif
}

// 0x005a42f0 (PDB: 0x005a6bc0 / ?playerInvIsWeapon@@YA_ND@Z)
bool playerInvIsWeapon(char item)
{
    signed char slot = static_cast<signed char>(item);
    if (slot == -1) {
        slot = gPlayer->iCurItem;
        if (slot == -1) {
            return false;
        }
    }
    Instance* inst = InvItems(gPlayer)[slot].pInst;
    if (inst == nullptr) {
        return false;
    }
    return Retail_InstanceQuery(inst, 0x30) != 0;
}

// 0x005a4330 (PDB: 0x005a6c00 / ?playerInvIsGear@@YA_ND@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from playerInvIsWeapon (0x005a42f0)]
bool playerInvIsGear(char item)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)(char);
    return reinterpret_cast<Fn>(0x005a4330u)(item);
#else
    signed char slot = static_cast<signed char>(item);
    if (slot == -1) {
        slot = gPlayer->iCurItem;
        if (slot == -1) {
            return false;
        }
    }
    if (slot < 2) {
        return false;
    }
    Instance* inst = InvItems(gPlayer)[slot].pInst;
    return (inst != nullptr) && (Retail_InstanceQuery(inst, 0x2f) != 0);
#endif
}

// 0x005a4370 (PDB: 0x005a6c40 / ?playerInvUpdateBoneset@@YAXPAUInstance@@@Z)
void playerInvUpdateBoneset(Instance* instance)
{
    void* animGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    uint8_t* upperSection = RawBytes(animGraph) + 0x5f0;
    if (upperSection == nullptr) {
        gPlayer->uCombatFlags &= ~0x00000200u;
        return;
    }

    float*& pWeights = FieldAt<float*>(upperSection, 0x144);
    if (pWeights != BonesetWeights()) {
        return;
    }

    const float blendTimer = FieldAt<float>(gPlayer, 0x70c);
    const bool active = (gPlayer->uCombatFlags & 0x00000100u) != 0;
    if (blendTimer > 0.0f) {
        float w = blendTimer * 0.25f;
        if (!active) {
            w = 1.0f - w;
        }
        BonesetWeights()[0] = w;
        BonesetWeights()[4] = w;
    } else if (active) {
        pWeights = BonesetWeightsFull();
    } else {
        pWeights = nullptr;
        gPlayer->uCombatFlags &= ~0x00000200u;
    }
}

// 0x005a4400 (PDB: 0x005a6cd0 / ?playerInvSetBoneset@@YAXPAUInstance@@_N@Z)
void playerInvSetBoneset(Instance* instance, bool enable)
{
    void* animGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    uint8_t* upperSection = RawBytes(animGraph) + 0x5f0;
    float*& pWeights = FieldAt<float*>(upperSection, 0x144);

    if (enable) {
        if ((gPlayer->uCombatFlags & 0x00000100u) != 0) {
            return;
        }
        if (pWeights == nullptr) {
            gPlayer->uCombatFlags |= 0x00000200u;
            FieldAt<float>(gPlayer, 0x70c) = 4.0f;
            BonesetWeights()[0] = 1.0f;
            BonesetWeights()[4] = 1.0f;
            pWeights = BonesetWeights();
        } else if (pWeights == BonesetWeights()) {
            FieldAt<float>(gPlayer, 0x70c) = 4.0f - FieldAt<float>(gPlayer, 0x70c);
        }
        gPlayer->uCombatFlags |= 0x00000100u;
    } else {
        if ((gPlayer->uCombatFlags & 0x00000100u) != 0 && (gPlayer->uCombatFlags & 0x00000200u) != 0) {
            if (pWeights == BonesetWeightsFull()) {
                FieldAt<float>(gPlayer, 0x70c) = 4.0f;
                BonesetWeights()[0] = 0.0f;
                BonesetWeights()[4] = 0.0f;
                pWeights = BonesetWeights();
            } else if (pWeights == BonesetWeights()) {
                FieldAt<float>(gPlayer, 0x70c) = 4.0f - FieldAt<float>(gPlayer, 0x70c);
            }
        }
        gPlayer->uCombatFlags &= ~0x00000100u;
    }
}

// 0x005a4520 (PDB: 0x005a6df0 / ?playerInvBoneSetAnimChange@@YAXPAUInstance@@@Z)
void playerInvBoneSetAnimChange(Instance* instance)
{
    gPlayer->uCombatFlags &= ~0x00000200u;
    void* animGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    uint8_t* upperSection = RawBytes(animGraph) + 0x5f0;
    float*& pWeights = FieldAt<float*>(upperSection, 0x144);
    const float blendTimer = FieldAt<float>(gPlayer, 0x70c);

    if ((gPlayer->uCombatFlags & 0x00000100u) != 0) {
        if (pWeights == nullptr) {
            gPlayer->uCombatFlags |= 0x00000200u;
            if (blendTimer <= 0.0f) {
                pWeights = BonesetWeightsFull();
            } else {
                pWeights = BonesetWeights();
            }
        }
    } else if (blendTimer > 0.0f && pWeights == nullptr) {
        gPlayer->uCombatFlags |= 0x00000200u;
        pWeights = BonesetWeights();
    }
}

// 0x005a45c0 (PDB: 0x005a6e90 / ?playerFindIncidentalTarget@@YAPAUSenseTarget@@_N@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + playerGetCombatTarget]
SenseTarget* playerFindIncidentalTarget(bool checkActive)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = SenseTarget*(__cdecl*)(bool);
    return reinterpret_cast<Fn>(0x005a45c0u)(checkActive);
#else
    (void)checkActive;
    return playerGetCombatTarget();
#endif
}

// 0x005a4640 (PDB: 0x005a6f10 / ?playerCombatMovement@@YA_NXZ)
bool playerCombatMovement()
{
    const signed char curItem = gPlayer->iCurItem;
    if (curItem == 2 || curItem == 9) {
        return false;
    }
    if ((gPlayer->uCombatFlags & 0x03000000u) != 0) {
        return true;
    }
    if (curItem == -1) {
        return false;
    }
    const unsigned int st = gPlayer->uInvState;
    if (st == 0 || st == 0x0b) {
        return false;
    }
    if (st == 7 && gPlayer->fHolsterTimer <= 0.0f) {
        return false;
    }
    return true;
}

// 0x005a4690 (PDB: 0x005a6f60 / ?playerCombatFreeFireMode@@YA_NXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::iCombatLockMode]
bool playerCombatFreeFireMode()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x005a4690u)();
#else
    return (gPlayer != nullptr) && (gPlayer->iCombatLockMode == 0);
#endif
}

// 0x005a46d0 (PDB: 0x005a6fa0 / ?PLAYER_MoveItemToReady@@YAXD@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::invItems]
void PLAYER_MoveItemToReady(char item)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(char);
    reinterpret_cast<Fn>(0x005a46d0u)(item);
#else
    if (gPlayer == nullptr || item == -1) {
        return;
    }
    gPlayer->iCurItem = static_cast<signed char>(item);
    Retail_PlayerInvSetState(2);
#endif
}

// 0x005a48d0 (PDB: 0x005a71a0 / ?PLAYER_MoveItemToAway@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::uInvState]
void PLAYER_MoveItemToAway()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005a48d0u)();
#else
    if (gPlayer == nullptr) {
        return;
    }
    Retail_PlayerInvSetState(0);
#endif
}

// 0x005a4a20 (PDB: 0x005a72f0 / ?PLAYER_IsInWeaponCombatMode@@YA_NXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + playerInvIsWeapon/playerCombatMovement]
bool PLAYER_IsInWeaponCombatMode()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x005a4a20u)();
#else
    return playerCombatMovement() && playerInvIsWeapon(-1);
#endif
}

// ---------------------------------------------------------------------------
// Procs 71..89: Reticle, Indicators, Combat Flags, Targets, Slomo, AnimFrameRange
// ---------------------------------------------------------------------------

// 0x005a4a70 (PDB: 0x005a7340 / ?Init@ReticleDrawData@@QAEXXZ)
void ReticleDrawData::Init()
{
    for (int i = 0; i < 4; ++i) {
        const float angle = static_cast<float>(i) * kHalfPi;
        const float aPlus = angle + kQuarterPi;
        const float aMinus = angle - kQuarterPi;

        hitList[i].time = 0.0f;
        hitList[i].x0 = -std::sin(aPlus);
        hitList[i].y0 = -std::cos(aPlus);
        hitList[i].x1 = -std::sin(angle);
        hitList[i].y1 = -std::cos(angle);
        hitList[i].x2 = -std::sin(aMinus);
        hitList[i].y2 = -std::cos(aMinus);
    }

    std::memset(uImgList, 0, sizeof(uImgList));
    uNumRet = 0;
    fGrappleFadeTimer = 0.0f;
}

// 0x005a4bc0 (PDB: 0x005a7490 / ?playerInitDrawIndicator@@YAXXZ)
void playerInitDrawIndicator()
{
    ReticleDraw().Init();
}

// 0x005a4bd0 (PDB: 0x005a74a0 / ?playerPrepDrawIndicator@@YAXXZ)
void playerPrepDrawIndicator()
{
    const uint32_t flags = GameFlags();
    if ((flags & 0x04u) == 0) {
        void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
        uint8_t* reticleTable = FieldAt<uint8_t*>(objData, 0x98);
        for (int i = 0; i < 36; ++i) {
            const int32_t texId = FieldAt<int32_t>(reticleTable, 0x30 + i * 0x18);
            if (texId > 0) {
                ReticleDraw().uImgList[i] = static_cast<uint32_t>(texId);
            }
        }
        ReticleDraw().uNumRet = 0;
    }

    if ((flags & 0x2000u) == 0) {
        for (int i = 0; i < 4; ++i) {
            ReticleDraw().hitList[i].time -= s_timeScale;
        }
    }
}

// 0x005a4ca0 (PDB: 0x005a7570 / ?playerDrawSpriteScreen@@YAXABVVector3@cdc@@IMMMMM@Z)
void playerDrawSpriteScreen(
    const cdc::Vector3& pos,
    unsigned int iconIdx,
    float scaleX,
    float scaleY,
    float offX,
    float offY,
    float alpha)
{
    ReticleDrawData& rd = ReticleDraw();
    if (rd.uNumRet >= 24) {
        return;
    }

    void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
    uint8_t* reticleTable = FieldAt<uint8_t*>(objData, 0x98);
    uint8_t* entry = reticleTable + iconIdx * 0x18;
    if (FieldAt<uint32_t>(entry, 0x30) == 0) {
        return;
    }

    float sx = scaleX;
    float ox = offX;
    if (Retail_IsWideScreen()) {
        sx = static_cast<float>(static_cast<double>(sx) * 0.75);
        ox = static_cast<float>(static_cast<double>(ox) * 0.75);
    }

    const float w = sx * FieldAt<float>(entry, 0x34);
    const float h = scaleY * FieldAt<float>(entry, 0x38);
    const float x = (pos.x + 256.0f) - (w * 0.5f) + FieldAt<float>(entry, 0x3c) + ox;
    const float y = ((pos.y + 224.0f) * 0.8571428656578064f) - (h * 0.5f) + FieldAt<float>(entry, 0x40) + offY;

    ReticleData& dst = rd.ReticleList[rd.uNumRet];
    dst.texslot = static_cast<int32_t>(rd.uImgList[iconIdx]);
    dst.x = x;
    dst.y = y;
    dst.w = w;
    dst.h = h;
    dst.color = FieldAt<uint32_t>(entry, 0x44);

    if (iconIdx == 0x14) {
        uint8_t* playerRetTable = FieldAt<uint8_t*>(playerData, 0x98);
        const float maxFade = static_cast<float>(FieldAt<uint16_t>(playerRetTable, 0x0c));
        const uint32_t baseAlpha = dst.color >> 24;
        const uint32_t scaledAlpha = static_cast<uint32_t>(static_cast<float>(baseAlpha) * (rd.fGrappleFadeTimer / maxFade));
        dst.color = (dst.color & 0x00ffffffu) | (scaledAlpha << 24);
    } else if (alpha < 1.0f) {
        const uint32_t baseAlpha = dst.color >> 24;
        const uint32_t scaledAlpha = static_cast<uint32_t>(static_cast<float>(baseAlpha) * alpha);
        dst.color = (dst.color & 0x00ffffffu) | (scaledAlpha << 24);
    }

    ++rd.uNumRet;
}

// 0x005a4e10 (PDB: 0x005a76e0 / ?playerDrawHitFlashWedge@@YAXI@Z)
void playerDrawHitFlashWedge(unsigned int wedgeIdx)
{
    ReticleDrawData& rd = ReticleDraw();
    if (rd.hitList[wedgeIdx].time <= 0.0f) {
        return;
    }

    float nx = 0.5f;
    float ny = 0.1f;
    unsigned int iconIdx = 0x22;
    switch (wedgeIdx) {
    case 1:
        nx = 0.1f;
        ny = 0.5f;
        iconIdx = 0x20;
        break;
    case 2:
        nx = 0.5f;
        ny = 0.9f;
        iconIdx = 0x23;
        break;
    case 3:
        nx = 0.9f;
        ny = 0.5f;
        iconIdx = 0x21;
        break;
    default:
        break;
    }

    void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
    uint8_t* reticleTable = FieldAt<uint8_t*>(objData, 0x98);
    uint8_t* entry = reticleTable + iconIdx * 0x18;
    const float w = FieldAt<float>(entry, 0x34);
    const float h = FieldAt<float>(entry, 0x38);
    const uint32_t color = FieldAt<uint32_t>(reticleTable, 0x08);
    const uint32_t texSlot = rd.uImgList[iconIdx];

    const float x = nx * 512.0f - w * 0.5f + FieldAt<float>(entry, 0x3c);
    const float y = ny * 448.0f * 0.8571428656578064f - h * 0.5f + FieldAt<float>(entry, 0x40);

#ifdef TRL_USE_RETAIL_GLOBALS
    using DrawQuadFn = void(__thiscall*)(void*, float, float, float, float, uint32_t, uint32_t, int);
    int dummy = 0;
    reinterpret_cast<DrawQuadFn>(0x00454290u)(&dummy, x, y, w, h, texSlot, color, 0);
#else
    (void)x; (void)y; (void)color; (void)texSlot;
#endif
}

// 0x005a4f10 (PDB: 0x005a77e0 / ?playerCombatAllowed@@YA_NXZ)
bool playerCombatAllowed()
{
    return (FieldAt<uint8_t>(gPlayer, 0x751) != 0) && ((gPlayer->uCombatFlags & 0x00400000u) == 0);
}

// 0x005a4f40 (PDB: 0x005a7810 / ?playerCanAttackNow@@YA_NXZ)
bool playerCanAttackNow()
{
    if (!playerCombatAllowed()) {
        return false;
    }
    const unsigned int st = gPlayer->uInvState;
    if (st >= 3 && st < 6) {
        return false;
    }
    if (st >= 8 && st < 0x0b) {
        return false;
    }
    return true;
}

// 0x005a4f80 (PDB: 0x005a7850 / ?playerSetWeaponIKFlags@@YAXXZ)
void playerSetWeaponIKFlags()
{
    const signed char curItem = gPlayer->iCurItem;
    if (curItem == -1) {
        return;
    }
    Instance* inst = InvItems(gPlayer)[curItem].pInst;
    if (inst == nullptr) {
        return;
    }
    const uintptr_t weapProp = Retail_InstanceQuery(inst, 0x30);
    const uint32_t flags = (weapProp != 0) ? FieldAt<uint32_t>(reinterpret_cast<void*>(weapProp), 0xa0) : 0u;
    FieldAt<uint8_t>(gPlayer, 0x755) = ((flags & 0x08000000u) != 0) ? 1u : 0u;
    FieldAt<uint8_t>(gPlayer, 0x738) = ((flags & 0x04000000u) != 0) ? 1u : 0u;
}

// 0x005a5000 (PDB: 0x005a78d0 / ?playerSetForcedTarget@@YAXPAUInstance@@H_N@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from playerClearForcedTarget (0x005a5060)]
void playerSetForcedTarget(Instance* target, int subIndex, bool lock)
{
    if (gPlayer == nullptr) {
        return;
    }
    SenseTarget* forced = reinterpret_cast<SenseTarget*>(gPlayer->forcedTarget);
    forced->pTarget = target;
    forced->iSubIndex = subIndex;
    forced->bTargetActive = (target != nullptr);
    if (lock) {
        gPlayer->uCombatFlags |= 0x02000000u;
    }
}

// 0x005a5060 (PDB: 0x005a7930 / ?playerClearForcedTarget@@YAXXZ)
void playerClearForcedTarget()
{
    SenseTarget* forced = reinterpret_cast<SenseTarget*>(gPlayer->forcedTarget);
#ifdef TRL_USE_RETAIL_GLOBALS
    using SetHandleFn = void(__cdecl*)(void*, Instance*);
    reinterpret_cast<SetHandleFn>(0x00455450u)(&forced->pTarget, nullptr);
#else
    forced->pTarget = nullptr;
    forced->targetId = 0;
#endif
    forced->iSubIndex = 0;
    forced->bTargetActive = false;

    if (((gPlayer->uCombatFlags >> 25) & 1u) != 0 && gPlayer->iCombatLockMode == 0) {
        gPlayer->uCombatFlags |= 0x00040000u;
#ifdef TRL_USE_RETAIL_GLOBALS
        using GetBestFn = SenseTarget*(__thiscall*)(void*, int);
        using SetRetTargetFn = void(__thiscall*)(void*, SenseTarget*);
        SenseTarget* t = reinterpret_cast<GetBestFn>(0x0059d570u)(CombatSenseManager(), 0);
        reinterpret_cast<SetRetTargetFn>(0x00593b80u)(gPlayer->pCombatReticle, t);
#endif
    }
}

// 0x005a50e0 (PDB: 0x005a79b0 / ?playerGetCombatTarget@@YAPAUSenseTarget@@XZ)
SenseTarget* playerGetCombatTarget()
{
    if (FieldAt<float>(gPlayer, 0x6fc) >= 0.0f) {
        return reinterpret_cast<SenseTarget*>(gPlayer->forcedTarget);
    }
    SenseTarget* forced = reinterpret_cast<SenseTarget*>(gPlayer->forcedTarget);
    if (forced->bTargetActive) {
        return forced;
    }
#ifdef TRL_USE_RETAIL_GLOBALS
    using GetBestFn = SenseTarget*(__thiscall*)(void*, int);
    return reinterpret_cast<GetBestFn>(0x0059d570u)(CombatSenseManager(), 0);
#else
    return nullptr;
#endif
}

// 0x005a5120 (PDB: 0x005a79f0 / ?playerSetCombatRuleset@@YAXPAUSSenseUnitDataBlock@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
void playerSetCombatRuleset(SSenseUnitDataBlock* ruleset)
{
    (void)ruleset;
}

// 0x005a5140 (PDB: 0x005a7a10 / ?playerClearCombatRuleset@@YAXPAUSSenseUnitDataBlock@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
void playerClearCombatRuleset(SSenseUnitDataBlock* ruleset)
{
    (void)ruleset;
}

// 0x005a51a0 (PDB: 0x005a7a70 / ?PLAYER_SlomoOn@@YA_NXZ)
bool PLAYER_SlomoOn()
{
    if ((gPlayer->uCombatFlags & 0x20000000u) != 0) {
        return true;
    }
    return gPlayer->fAATransitionTimer > 0.0f;
}

// 0x005a51d0 (PDB: 0x005a7aa0 / ?ProcessTapJump@@YAXPAUPlayerData@@H@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
void ProcessTapJump(PlayerData* pd, int param)
{
    (void)pd; (void)param;
}

// 0x005a5200 (PDB: 0x005a7ad0 / ?Reset@TranslateAdjustor@@QAEXXZ)
void TranslateAdjustor::Reset()
{
    mTimer = 0.0f;
}

// 0x005a5210 (PDB: 0x005a7ae0 / ?Set@TranslateAdjustor@@QAEXABVVector3@cdc@@M@Z)
void TranslateAdjustor::Set(const cdc::Vector3& offset, float duration)
{
    mTimer = duration;
    mDuration = duration;
    mOffset = offset;
    mApplied.x = 0.0f;
    mApplied.y = 0.0f;
    mApplied.z = 0.0f;
    mApplied.w = 0.0f;
}

// 0x005a5250 (PDB: 0x005a7b20 / ?PLAYER_AnimFrameInRange@@YA_NPAPAUAnimFrameRange@@II@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + PLAYER_AnimFrameRangeFind]
bool PLAYER_AnimFrameInRange(AnimFrameRange** table, unsigned int animBlendID, unsigned int frame)
{
    return PLAYER_AnimFrameRangeFind(table, animBlendID, frame) != nullptr;
}

// 0x005a52a0 (PDB: 0x005a7b70 / ?PLAYER_AnimFrameRangeFind@@YAPAUAnimFrameRange@@PAPAU1@II@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + steering.cpp call site]
AnimFrameRange* PLAYER_AnimFrameRangeFind(AnimFrameRange** table, unsigned int animBlendID, unsigned int frame)
{
    if (table == nullptr) {
        return nullptr;
    }
    for (int i = 0; table[i] != nullptr; ++i) {
        AnimFrameRange* entry = table[i];
        if (static_cast<unsigned int>(entry->animBlendID) == animBlendID &&
            frame >= static_cast<unsigned int>(entry->startFrame) &&
            frame <= static_cast<unsigned int>(entry->endFrame)) {
            return entry;
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Procs 90..98: Ground Control Zones, Turn, AnimTarget, HitReaction, ProxyShape
// ---------------------------------------------------------------------------

// 0x005a5300 (PDB: 0x005a7bd0 / ?IsRunMag@@YA_NH@Z)
bool IsRunMag(int zone)
{
    const float mag = FieldAt<float>(gPlayerSM, 0x74);
    const float hyst = FieldAt<float>(playerData, 0x4a4) * 0.5f;
    const float thresh = FieldAt<float>(playerData, 0x498);
    if (zone < 4) {
        return mag > (thresh + hyst);
    }
    return mag >= (thresh - hyst);
}

// 0x005a5350 (PDB: 0x005a7c20 / ?IsWalkMag@@YA_NH@Z)
bool IsWalkMag(int zone)
{
    const float mag = FieldAt<float>(gPlayerSM, 0x74);
    const float loHyst = FieldAt<float>(playerData, 0x49c) * 0.5f;
    const float loThresh = FieldAt<float>(playerData, 0x490);
    if (zone < 2) {
        if (!(mag > (loThresh + loHyst))) {
            return false;
        }
    } else {
        if (!(mag >= (loThresh - loHyst))) {
            return false;
        }
    }

    const float hiHyst = FieldAt<float>(playerData, 0x4a0) * 0.5f;
    const float hiThresh = FieldAt<float>(playerData, 0x494);
    if (zone > 2) {
        return mag <= (hiThresh - hiHyst);
    }
    return mag < (hiThresh + hiHyst);
}

// 0x005a53e0 (PDB: 0x005a7cb0 / ?IsTrotMag@@YA_NH@Z)
bool IsTrotMag(int zone)
{
    const float mag = FieldAt<float>(gPlayerSM, 0x74);
    const float loHyst = FieldAt<float>(playerData, 0x4a0) * 0.5f;
    const float loThresh = FieldAt<float>(playerData, 0x494);
    if (zone < 3) {
        if (!(mag > (loThresh + loHyst))) {
            return false;
        }
    } else {
        if (!(mag >= (loThresh - loHyst))) {
            return false;
        }
    }

    const float hiHyst = FieldAt<float>(playerData, 0x4a4) * 0.5f;
    const float hiThresh = FieldAt<float>(playerData, 0x498);
    if (zone > 3) {
        return mag <= (hiThresh - hiHyst);
    }
    return mag < (hiThresh + hiHyst);
}

// 0x005a5470 (PDB: 0x005a7d40 / ?UpdateGroundControlZone@@YAXAAHAAMM@Z)
void UpdateGroundControlZone(int& zone, float& timer, float delay)
{
    const int curZone = zone;
    int desired = 1;
    if (IsWalkMag(curZone)) {
        desired = 2;
    } else if (IsTrotMag(curZone)) {
        desired = 3;
    } else if (IsRunMag(curZone)) {
        desired = 4;
    }

    if (delay == 0.0f) {
        zone = desired;
    }

    if (desired != zone) {
        if (timer != 0.0f) {
            timer -= s_timeScale;
        } else {
            timer = delay;
        }
        if (timer <= 0.0f) {
            timer = 0.0f;
            zone = desired;
        }
    } else {
        timer = 0.0f;
    }
}

// 0x005a5520 (PDB: 0x005a7df0 / ?IsTurnValid@@YA_NMMM@Z)
bool IsTurnValid(float angle, float minAngle, float maxAngle)
{
    return (angle >= minAngle) && (angle <= maxAngle);
}

// 0x005a5550 (PDB: 0x005a7e20 / ?PLAYER_SetAnimTarget@@YAXPAVAnimTarget@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
void PLAYER_SetAnimTarget(AnimTarget* target)
{
    (void)target;
}

// 0x005a5580 (PDB: 0x005a7e50 / ?PLAYER_PlayHitReaction@@YAXPAUInstance@@ABVVector3@cdc@@F@Z)
void PLAYER_PlayHitReaction(Instance* instance, const cdc::Vector3& hitPos, short animId)
{
    const cdc::Vector3* instPos = reinterpret_cast<const cdc::Vector3*>(RawBytes(instance) + 0x10);
    const float angleToHit = Retail_CalcAngleToPoint(instPos, &hitPos);
    const float diff = Retail_AngleDiff(FieldAt<float>(instance, 0x38), angleToHit);
    const float turns = diff * kInvTwoPi;
    float wrapped = (turns - std::floor(turns)) * kTwoPi;
    if (wrapped > kPi) {
        wrapped -= kTwoPi;
    }

    void* animGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    uint8_t* reactionSection = RawBytes(animGraph) + 0xbe0;
    FieldAt<float>(reactionSection, 0x140) = 1.0f;

#ifdef TRL_USE_RETAIL_GLOBALS
    using SetParamFn = void*(__thiscall*)(void*, float);
    using PlayFn = void(__thiscall*)(void*, int, bool);
    void* p = reinterpret_cast<SetParamFn>(0x00470a90u)(reactionSection, wrapped);
    p = reinterpret_cast<void*(__thiscall*)(void*)>(0x00601d30u)(p);
    reinterpret_cast<void(__thiscall*)(void*)>(0x00ec4fa0u)(p);
    reinterpret_cast<PlayFn>(0x00475460u)(reactionSection, static_cast<int>(animId), wrapped > 0.0f);
#else
    (void)animId;
#endif
}

// 0x005a5650 (PDB: 0x005a7f20 / ?PLAYER_PlaySwimChokeReaction@@YAXPAUInstance@@F@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PLAYER_PlayHitReaction]
void PLAYER_PlaySwimChokeReaction(Instance* instance, short animId)
{
    if (instance == nullptr) {
        return;
    }
    void* animGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    uint8_t* reactionSection = RawBytes(animGraph) + 0xbe0;
    FieldAt<float>(reactionSection, 0x140) = 1.0f;
#ifdef TRL_USE_RETAIL_GLOBALS
    using PlayFn = void(__thiscall*)(void*, int, bool);
    reinterpret_cast<PlayFn>(0x00475460u)(reactionSection, static_cast<int>(animId), false);
#else
    (void)animId;
#endif
}

// 0x005a56a0 (PDB: 0x005a7f70 / ?PLAYER_SetProxyShape@@YAXPAUProxyShape@@@Z)
void PLAYER_SetProxyShape(ProxyShape* shape)
{
    void* proxy = FieldAt<void*>(s_playerInstance, 0xf8);
    if (proxy == nullptr || shape == nullptr) {
        return;
    }
#ifdef TRL_USE_RETAIL_GLOBALS
    using SetDimsFn = void(__thiscall*)(void*, float, float);
    using SetOffFn = void(__thiscall*)(void*, const cdc::Vector3*);
    using EulerToQuatFn = void(__thiscall*)(void*, const cdc::Vector3*);
    using NormQuatFn = void(__thiscall*)(void*);
    using SetOriFn = void(__thiscall*)(void*, const void*);
    reinterpret_cast<SetDimsFn>(0x00550250u)(proxy, shape->radius, shape->length);
    cdc::Vector3 off = MakeVec3(shape->offset[0], shape->offset[1], shape->offset[2]);
    reinterpret_cast<SetOffFn>(0x00550270u)(proxy, &off);
    cdc::Vector3 rad = MakeVec3(shape->orientation[0] * kDegToRad, shape->orientation[1] * kDegToRad, shape->orientation[2] * kDegToRad);
    cdc::Vector3 quat{};
    reinterpret_cast<EulerToQuatFn>(0x005de3d0u)(&quat, &rad);
    reinterpret_cast<NormQuatFn>(0x005deaf0u)(&quat);
    reinterpret_cast<SetOriFn>(0x00551490u)(proxy, &quat);
#endif
}

// ---------------------------------------------------------------------------
// Procs 99..114: Aerial Assault, Slide Tackle, Quadrants, Mantle, Falling, Align
// ---------------------------------------------------------------------------

// 0x005a57b0 (PDB: 0x005a8080 / ?playerBeginAerialAssault@@YAXXZ)
void playerBeginAerialAssault()
{
    gPlayer->uCombatFlags &= ~0x10000000u;
    if ((gPlayer->uCombatFlags & 0x20000000u) != 0) {
        return;
    }
    gPlayer->uCombatFlags |= 0x20000000u;
    gPlayer->fAATransitionTimer = static_cast<float>(FieldAt<uint16_t>(playerData, 0x368));
    FieldAt<uint64_t>(gPlayer, 0x540) = Retail_GetTimerTicks();
    razTriggerHitReactionEffects(s_playerInstance, 0x96, 0xff, 0);
}

// 0x005a5840 (PDB: 0x005a8110 / ?playerEndAerialAssault@@YAXXZ)
void playerEndAerialAssault()
{
    gPlayer->uCombatFlags &= ~0x30000000u;
    gPlayer->fAATransitionTimer = static_cast<float>(FieldAt<uint16_t>(playerData, 0x36a));
    FieldAt<uint64_t>(gPlayer, 0x540) = Retail_GetTimerTicks();
    Retail_InstancePost(s_playerInstance, 0x00040048u, 0);
    razTriggerHitReactionEffects(s_playerInstance, 0x97, 0xff, 0);
}

// 0x005a58c0 (PDB: 0x005a8190 / ?playerInAerialAssault@@YA_NXZ)
bool playerInAerialAssault()
{
    return ((gPlayer->uCombatFlags >> 29) & 1u) != 0;
}

// 0x005a58e0 (PDB: 0x005a81b0 / ?playerProcessAerialAssault@@YAXXZ)
void playerProcessAerialAssault()
{
    if ((gPlayer->uCombatFlags & 0x10000000u) != 0) {
        gPlayer->fAATransitionTimer -= s_timeScale;
        if (gPlayer->fAATransitionTimer > 0.0f) {
            return;
        }
        playerBeginAerialAssault();
    }

    if (gPlayer->fAATransitionTimer > 0.0f) {
        uint64_t& lastTicks = FieldAt<uint64_t>(gPlayer, 0x540);
        const uint64_t now = Retail_GetTimerTicks();
        const uint64_t delta = now - lastTicks;
        lastTicks = now;
        gPlayer->fAATransitionTimer -= static_cast<float>(delta) * 0.03f;

        const float targetScale = FieldAt<float>(playerData, 0x364);
        if ((gPlayer->uCombatFlags & 0x20000000u) != 0) {
            if (gPlayer->fAATransitionTimer <= 0.0f) {
                AATimeScale() = targetScale;
            } else {
                const float total = static_cast<float>(FieldAt<uint16_t>(playerData, 0x368));
                AATimeScale() = targetScale + (1.0f - targetScale) * (gPlayer->fAATransitionTimer / total);
            }
        } else {
            if (gPlayer->fAATransitionTimer <= 0.0f) {
                AATimeScale() = 1.0f;
            } else {
                const float total = static_cast<float>(FieldAt<uint16_t>(playerData, 0x36a));
                AATimeScale() = 1.0f - (1.0f - targetScale) * (gPlayer->fAATransitionTimer / total);
            }
        }
    }

    if (((gPlayer->uCombatFlags >> 29) & 1u) != 0) {
        const int st = RAZIEL_QueryHandler();
        if (st != ID_MeleeState && st != ID_CompressionState &&
            st != ID_DeCompressionState && st != ID_JumpState && st != ID_FallState) {
            playerEndAerialAssault();
        }
    }
}

// 0x005a5aa0 (PDB: 0x005a8370 / ?playerHandleSlideTackleMessage@@YAXPAUMessage@@@Z)
void playerHandleSlideTackleMessage(Message* msg)
{
    Instance* target = *reinterpret_cast<Instance**>(FieldAt<uintptr_t>(msg, 0x04));
    if (Retail_InstanceQuery(target, 0x141) == 0) {
#ifdef TRL_USE_RETAIL_GLOBALS
        const float dmg = static_cast<float>(FieldAt<int16_t>(playerData, 0xc00));
        const float dir = FieldAt<float>(s_playerInstance, 0x38);
        const float knock = static_cast<float>(FieldAt<int16_t>(playerData, 0xc02)) * 0.0027777778450399637f;
        const uint32_t hitFlags = FieldAt<uint32_t>(gPlayer, 0xb50);
        using BuildDmgFn = uintptr_t(__cdecl*)(Instance*, float, float, float, uint32_t, int, int, int, int,
            float, float, float, float, float, float, float, int, int);
        const uintptr_t payload = reinterpret_cast<BuildDmgFn>(0x00469d60u)(
            s_playerInstance, dmg, dir, knock, hitFlags, 0, 0, 0, 0,
            0.125f, 400.0f, 400.0f, 0.25f, 32000.0f, -32000.0f, 32000.0f, 0, 0);
        Retail_InstancePost(target, 0x02000003u, payload);
#endif
        if (Retail_InstanceQuery(target, 0x141) == 0) {
            return;
        }
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    using EnqueueFn = void(__cdecl*)(PlayerData*, int, int);
    reinterpret_cast<EnqueueFn>(0x0046aae0u)(gPlayerSM->mPlayer, 0x17, 0);
#endif
    SlideTackleEnemyId() = -1;
}

// 0x005a5b80 (PDB: 0x005a8450 / ?playerGetAttachUp@@YA_NHABVVector3@cdc@@@Z)
bool playerGetAttachUp(int attachType, const cdc::Vector3& delta)
{
    if (attachType == 2) {
        return false;
    }
    if (gPlayer->jumpMode == 10) {
        return delta.z > 200.0f;
    }
    if (gPlayer->jumpTargetMarkup != nullptr) {
        const uint32_t muFlags = FieldAt<uint32_t>(gPlayer->jumpTargetMarkup, 0x24);
        if ((muFlags & 0x0c400000u) != 0) {
            return FieldAt<uint8_t>(gPlayer, 0xbd0) != 0;
        }
        if ((muFlags & 0x00080000u) != 0) {
            return false;
        }
    }
    const float xyLen = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    return xyLen < delta.z;
}

// 0x005a5c00 (PDB: 0x005a84d0 / ?PLAYER_CalcStickQuadrant@@YA?AW4StickQuadrant@@MABUQuadrantAngles@@@Z)
StickQuadrant PLAYER_CalcStickQuadrant(float angle, const QuadrantAngles& angles)
{
    if (angle > 0.0f) {
        if (angle <= angles.neAngle) {
            return ForwardQuadrant;
        }
        if (angle <= angles.seAngle) {
            return RightQuadrant;
        }
        return BackwardQuadrant;
    }
    if (angle > angles.nwAngle) {
        return ForwardQuadrant;
    }
    if (angle > angles.swAngle) {
        return LeftQuadrant;
    }
    return BackwardQuadrant;
}

// 0x005a5c60 (PDB: 0x005a8530 / ?PLAYER_CalcDesiredVel@@YA?AVVector3@cdc@@PAV12@MMW4StickQuadrant@@ABV12@ABUQuadrantAngles@@@Z)
cdc::Vector3 PLAYER_CalcDesiredVel(
    cdc::Vector3* outVel,
    float stickAngle,
    float speed,
    StickQuadrant quad,
    const cdc::Vector3& forward,
    const QuadrantAngles& angles)
{
    cdc::Vector3 dir = forward;
    const float crossLen = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (crossLen <= 0.05f) {
        cdc::Vector3 facing{};
        Retail_DirectionFromZRot(&facing, FieldAt<float>(s_playerInstance, 0x38));
        dir.x = -facing.x;
        dir.y = -facing.y;
        dir.z = -facing.z;
        dir.w = 0.0f;
    }

    const float stickMag = FieldAt<float>(gPlayerSM, 0x74);
    cdc::Vector3 res{};

    if (quad == ForwardQuadrant) {
        const float scale = -stickMag * speed;
        res.x = dir.x * scale;
        res.y = dir.y * scale;
        res.z = dir.z * scale;
        res.w = 0.0f;
    } else if (quad == BackwardQuadrant) {
        const float scale = stickMag * speed;
        res.x = dir.x * scale;
        res.y = dir.y * scale;
        res.z = dir.z * scale;
        res.w = 0.0f;
    } else if (quad == LeftQuadrant) {
        cdc::Vector3 scaled = MakeVec3(-dir.x * stickMag, -dir.y * stickMag, -dir.z * stickMag);
        const float t = (stickAngle - angles.nwAngle) / (angles.swAngle - angles.nwAngle);
        const float rotZ = t * (-180.0f) * (-kDegToRad);
        cdc::Vector3 rotated{};
        Retail_RotateVecByAxisAngle(rotated, scaled, rotZ);
        res.x = rotated.x * speed;
        res.y = rotated.y * speed;
        res.z = rotated.z * speed;
        res.w = 0.0f;
    } else {
        cdc::Vector3 scaled = MakeVec3(-dir.x * stickMag, -dir.y * stickMag, -dir.z * stickMag);
        const float t = (stickAngle - angles.neAngle) / (angles.seAngle - angles.neAngle);
        const float rotZ = t * 180.0f * (-kDegToRad);
        cdc::Vector3 rotated{};
        Retail_RotateVecByAxisAngle(rotated, scaled, rotZ);
        res.x = rotated.x * speed;
        res.y = rotated.y * speed;
        res.z = rotated.z * speed;
        res.w = 0.0f;
    }

    if (outVel != nullptr) {
        *outVel = res;
    }
    return res;
}

// 0x005a5f40 (PDB: 0x005a8810 / ?PLAYER_DetectMantle@@YA_NAAUMantleData@@@Z)
bool PLAYER_DetectMantle(MantleData& outMantle)
{
    if (s_playerInstance == nullptr) {
        return false;
    }

    cdc::Vector3 forward{};
    Retail_DirectionFromZRot(&forward, FieldAt<float>(s_playerInstance, 0x38));
    const float fLen = std::sqrt(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
    if (fLen > 0.0f) {
        const float inv = 1.0f / fLen;
        forward.x *= inv;
        forward.y *= inv;
        forward.z *= inv;
    }

    uint32_t collisionMask = 0x442c11e3u;
    if (MantleModeFlagA() != 0) {
        collisionMask = 0x042c11ebu;
    } else if (MantleModeFlagB() != 0) {
        collisionMask = 0x002c19e7u;
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    struct RayHit {
        uint8_t raw[0x40];
    };
    using RaycastFn = void(__cdecl*)(uint32_t, const cdc::Vector3*, const cdc::Vector3*, RayHit*, Instance*);
    auto raycast = reinterpret_cast<RaycastFn>(0x00555dd0u);

    const cdc::Vector3 playerPos = FieldAt<cdc::Vector3>(s_playerInstance, 0x10);
    uint8_t* objData = FieldAt<uint8_t*>(s_playerInstance, 0x1c0);
    const float minZ = FieldAt<float>(objData, 0xc80);
    const float maxZ = FieldAt<float>(objData, 0xc84);
    const float probeDist = FieldAt<float>(objData, 0xc7c);

    cdc::Vector3 start1 = MakeVec3(playerPos.x, playerPos.y, playerPos.z + minZ);
    cdc::Vector3 end1 = MakeVec3(start1.x + forward.x * probeDist, start1.y + forward.y * probeDist, start1.z + forward.z * probeDist);
    RayHit hit1{};
    raycast(collisionMask, &start1, &end1, &hit1, s_playerInstance);
    if (FieldAt<uint32_t>(&hit1, 0x10) == 0) {
        return false;
    }

    const cdc::Vector3 hitPos1 = FieldAt<cdc::Vector3>(&hit1, 0x10);
    const float dx = hitPos1.x - start1.x;
    const float dy = hitPos1.y - start1.y;
    const float dz = hitPos1.z - start1.z;
    const float wallDist = std::sqrt(dx * dx + dy * dy + dz * dz);

    const cdc::Vector3 offsetVec = MakeVec3(
        FieldAt<float>(objData, 0xc70),
        FieldAt<float>(objData, 0xc74),
        FieldAt<float>(objData, 0xc78));
    const float extraDist = std::sqrt(offsetVec.x * offsetVec.x + offsetVec.y * offsetVec.y + offsetVec.z * offsetVec.z);

    cdc::Vector3 start2 = MakeVec3(playerPos.x, playerPos.y, playerPos.z + maxZ);
    cdc::Vector3 end2 = MakeVec3(
        start2.x + forward.x * (wallDist + extraDist),
        start2.y + forward.y * (wallDist + extraDist),
        start2.z + forward.z * (wallDist + extraDist));
    RayHit hit2{};
    raycast(collisionMask, &start2, &end2, &hit2, s_playerInstance);
    if (FieldAt<uint32_t>(&hit2, 0x10) != 0) {
        return false;
    }

    cdc::Vector3 downEnd = MakeVec3(end2.x, end2.y, end2.z - (maxZ - minZ));
    RayHit hit3{};
    raycast(collisionMask, &end2, &downEnd, &hit3, s_playerInstance);
    const uint32_t hitType = FieldAt<uint32_t>(&hit3, 0x10);
    const uint16_t allowedMask = FieldAt<uint16_t>(objData, 0xc8c);
    bool valid = ((allowedMask & 1u) != 0 && hitType == 1u) || ((allowedMask & 2u) != 0 && hitType == 2u);
    if (!valid) {
        return false;
    }

    const float maxSlopeCos = std::cos(FieldAt<float>(objData, 0xc88) * kDegToRad);
    if (FieldAt<float>(&hit3, 0x28) < maxSlopeCos) {
        return false;
    }

    outMantle.groundPos = FieldAt<cdc::Vector3>(&hit3, 0x10);
    outMantle.interpPos.x = outMantle.groundPos.x - forward.x * extraDist;
    outMantle.interpPos.y = outMantle.groundPos.y - forward.y * extraDist;
    outMantle.interpPos.z = outMantle.groundPos.z - forward.z * extraDist;
    outMantle.interpPos.w = 0.0f;
    outMantle.attachPattern = FieldAt<int16_t>(objData, 0xc8e);
    return true;
#else
    (void)outMantle; (void)collisionMask;
    return false;
#endif
}

// 0x005a64e0 (PDB: 0x005a8db0 / ?PLAYER_CalculateFallingDamage@@YAMMM@Z)
float PLAYER_CalculateFallingDamage(float fallHeight, float multiplier)
{
    const float lethalHeight = FieldAt<float>(playerData, 0xb8);
    if (fallHeight > lethalHeight) {
        return Retail_GetMaxHealth();
    }

    const float midHeight = FieldAt<float>(playerData, 0xb4);
    if (fallHeight > midHeight) {
        const float halfMax = Retail_GetMaxHealth() * 0.5f;
        const float t = (fallHeight - midHeight) / (lethalHeight - midHeight);
        return (halfMax + halfMax * t) * multiplier;
    }

    const float safeHeight = FieldAt<float>(playerData, 0xb0);
    if (fallHeight > safeHeight) {
        const float halfMax = Retail_GetMaxHealth() * 0.5f;
        const float t = (fallHeight - safeHeight) / (midHeight - safeHeight);
        return (halfMax * t) * multiplier;
    }

    return 0.0f;
}

// 0x005a6590 (PDB: 0x005a8e60 / ?PLAYER_ApplyFallingDamage@@YA_NMM@Z)
bool PLAYER_ApplyFallingDamage(float fallHeight, float multiplier)
{
    const float dmg = PLAYER_CalculateFallingDamage(fallHeight, multiplier);
    if (dmg > 0.0f) {
        (void)Retail_GetMaxHealth();
#ifdef TRL_USE_RETAIL_GLOBALS
        using ApplyDmgFn = void(__cdecl*)(float, int, int);
        reinterpret_cast<ApplyDmgFn>(0x00576b70u)(dmg, 10, 0);
#else
        gPlayer->HitPoints -= dmg;
#endif
    }
    return gPlayer->HitPoints <= 0.0f;
}

// 0x005a65f0 (PDB: 0x005a8ec0 / ?PLAYER_ResetDeathScream@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PLAYER_StartDeathScreamIfNeeded (0x005a6620)]
void PLAYER_ResetDeathScream()
{
    if (gPlayer != nullptr) {
        gPlayer->enableDeathScream = false;
        gPlayer->isInDeathScream = false;
    }
}

// 0x005a6620 (PDB: 0x005a8ef0 / ?PLAYER_StartDeathScreamIfNeeded@@YAXXZ)
void PLAYER_StartDeathScreamIfNeeded()
{
    if (!gPlayer->enableDeathScream || gPlayer->isInDeathScream) {
        return;
    }

    const float fallDist = gPlayer->fallZ - FieldAt<float>(s_playerInstance, 0x18);
    const float rawDmg = PLAYER_CalculateFallingDamage(fallDist, 1.0f);
    float diffMult = 1.0f;
#ifdef TRL_USE_RETAIL_GLOBALS
    void* diffMgr = FieldAt<void*>(GameDBPtr(), 0x78);
    const int diffIdx = reinterpret_cast<int(__thiscall*)(void*)>(0x0044f5a0u)(diffMgr);
    diffMult = FieldAt<float>(diffMgr, diffIdx * 0x18 + 0x0c);
#endif
    if (rawDmg * diffMult < gPlayer->HitPoints) {
        return;
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    reinterpret_cast<void(__cdecl*)(int)>(0x005c93e0u)(1);
    const cdc::Vector3* pos = reinterpret_cast<const cdc::Vector3*>(RawBytes(s_playerInstance) + 0x10);
    reinterpret_cast<void(__cdecl*)(Instance*, int, int, int, const cdc::Vector3*)>(0x005313b0u)(
        s_playerInstance, 0xad, 0xff, 0, pos);
#endif
    gPlayer->isInDeathScream = true;
}

// 0x005a66d0 (PDB: 0x005a8fa0 / ?PLAYER_ResetSmoothRide@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::smoothRideState]
void PLAYER_ResetSmoothRide()
{
    if (gPlayer != nullptr) {
        std::memset(gPlayer->smoothRideState, 0, sizeof(gPlayer->smoothRideState));
    }
}

// 0x005a66f0 (PDB: 0x005a8fc0 / ?razAlignToAxis@@YAXPAVMatrix@cdc@@PAVVector3@2@PAUInstance@@2M@Z)
void razAlignToAxis(cdc::Matrix* mat, cdc::Vector3* axis, Instance* instA, Instance* instB, float dist)
{
    if (mat == nullptr || axis == nullptr || instA == nullptr || instB == nullptr) {
        return;
    }

    const float lx = -(dist * axis->x);
    const float ly = -(dist * axis->y);
    cdc::Vector3 worldOff{};
    worldOff.x = mat->col0.x * lx + mat->col1.x * ly;
    worldOff.y = mat->col0.y * lx + mat->col1.y * ly;
    worldOff.z = mat->col0.z * lx + mat->col1.z * ly;
    worldOff.w = 0.0f;

    FieldAt<float>(instA, 0x10) = worldOff.x + FieldAt<float>(instB, 0x10);
    FieldAt<float>(instA, 0x14) = worldOff.y + FieldAt<float>(instB, 0x14);

    const cdc::Vector3 zero = MakeVec3(0.0f, 0.0f, 0.0f);
    FieldAt<float>(instA, 0x38) = Retail_CalcAngleToPoint(&worldOff, &zero);
}

// 0x005a67c0 (PDB: 0x005a9090 / ?SetUserTransformFromEngagementProp@@YAXABUEngagementProp@@PAUInstance@@1M@Z)
void SetUserTransformFromEngagementProp(
    const EngagementProp& prop,
    Instance* instA,
    Instance* instB,
    float extraAngle)
{
    cdc::Vector3 userPos = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    cdc::Vector3 userRot = MakeVec3(0.0f, 0.0f, 0.0f, 1.0f);

    if (prop.autoAlignment != 2) {
        float targetYaw = 0.0f;
        cdc::Vector3 targetWorldPos = FieldAt<cdc::Vector3>(s_playerInstance, 0x10);

        if (prop.autoAlignment == 0 || prop.autoAlignment == 3) {
            float angle = extraAngle;
            if (prop.autoAlignment == 3) {
                angle += kPi;
            }
            const cdc::Vector3* posA = reinterpret_cast<const cdc::Vector3*>(RawBytes(instA) + 0x10);
            const cdc::Vector3* posB = reinterpret_cast<const cdc::Vector3*>(RawBytes(instB) + 0x10);
            targetYaw = Retail_CalcAngleToPoint(posA, posB) + prop.extraZ * kDegToRad + angle;

            cdc::Vector3 localOff = MakeVec3(0.0f, static_cast<float>(prop.alignmentDistance), 0.0f);
            cdc::Vector3 rotOff{};
            Retail_RotateVecByAxisAngle(rotOff, localOff, targetYaw);
            targetWorldPos.x = posB->x + rotOff.x;
            targetWorldPos.y = posB->y + rotOff.y;
            targetWorldPos.z = posB->z + rotOff.z;
        } else if (prop.autoAlignment == 1 || prop.autoAlignment == 4) {
            float angle = extraAngle;
            if (prop.autoAlignment == 4) {
                angle += kPi;
            }
            targetYaw = FieldAt<float>(instB, 0x38) + prop.extraZ * kDegToRad + angle + kPi;

            cdc::Vector3 localOff = MakeVec3(0.0f, static_cast<float>(-prop.alignmentDistance), 0.0f);
            cdc::Vector3 rotOff{};
            Retail_RotateVecByAxisAngle(rotOff, localOff, targetYaw + kPi);
            const cdc::Vector3* posB = reinterpret_cast<const cdc::Vector3*>(RawBytes(instB) + 0x10);
            targetWorldPos.x = posB->x + rotOff.x;
            targetWorldPos.y = posB->y + rotOff.y;
            targetWorldPos.z = posB->z + rotOff.z;
        }

        const cdc::Vector3 playerPos = FieldAt<cdc::Vector3>(s_playerInstance, 0x10);
        const cdc::Vector3 worldDelta = MakeVec3(
            targetWorldPos.x - playerPos.x,
            targetWorldPos.y - playerPos.y,
            targetWorldPos.z - playerPos.z);
        const float playerYaw = FieldAt<float>(s_playerInstance, 0x38);
        Retail_RotateVecByAxisAngle(userPos, worldDelta, -playerYaw);

        const float deltaYaw = targetYaw - playerYaw;
        userRot.x = 0.0f;
        userRot.y = 0.0f;
        userRot.z = std::sin(deltaYaw * 0.5f);
        userRot.w = std::cos(deltaYaw * 0.5f);
    }

    void* animGraph = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
    Retail_AnimSetUserTransform(animGraph, &userPos, &userRot);
}

// ---------------------------------------------------------------------------
// External retail engine helpers called by playerlib.obj Part 2
// ---------------------------------------------------------------------------
namespace {

#ifdef TRL_USE_RETAIL_GLOBALS
inline void*& PlayerStateMachinePtr() { return *reinterpret_cast<void**>(0x01117494u); }
inline float& CameraYawGlobal() { return *reinterpret_cast<float*>(0x010fc818u); }
inline float& CameraAspectGlobal() { return *reinterpret_cast<float*>(0x010fc854u); }
inline cdc::Vector3& CameraPosGlobal() { return *reinterpret_cast<cdc::Vector3*>(0x010fc5a0u); }
inline cdc::Vector3& CameraAimStartGlobal() { return *reinterpret_cast<cdc::Vector3*>(0x010fcb60u); }
inline cdc::Vector3& CameraAimEndGlobal() { return *reinterpret_cast<cdc::Vector3*>(0x010fcb80u); }
inline cdc::Matrix& CameraViewMatGlobal() { return *reinterpret_cast<cdc::Matrix*>(0x010fc6c0u); }
inline uint32_t& GlobalDebugFlags() { return *reinterpret_cast<uint32_t*>(0x01075ac8u); }
inline float& FrameDeltaTime() { return *reinterpret_cast<float*>(0x010e53d8u); }
inline uint32_t& GameTimeMs() { return *reinterpret_cast<uint32_t*>(0x010e53a8u); }
inline uint8_t& InputDeviceReadyFlag() { return *reinterpret_cast<uint8_t*>(0x00f159f4u); }
inline void*& InputDevicePtr() { return *reinterpret_cast<void**>(0x011015c0u); }
inline Object*& GrappleBlingObject() { return *reinterpret_cast<Object**>(0x00f1547cu); }
inline void*& CameraCtrlGlobalPtr() { return *reinterpret_cast<void**>(0x00f1658cu); }
inline uint8_t& ProxyAllocInitFlag() { return *reinterpret_cast<uint8_t*>(0x01159cf4u); }
inline void*& ProxyAllocatorPtr() { return *reinterpret_cast<void**>(0x01159cfcu); }
inline float& ReticleOffscreenTimer() { return *reinterpret_cast<float*>(0x011186ecu); }
#else
static void* g_playerStateMachineStorage = nullptr;
static float g_cameraYawStorage = 0.0f;
static float g_cameraAspectStorage = 1.0f;
static cdc::Vector3 g_cameraPosStorage{};
static cdc::Vector3 g_cameraAimStartStorage{};
static cdc::Vector3 g_cameraAimEndStorage{};
static cdc::Matrix g_cameraViewMatStorage{};
static uint32_t g_globalDebugFlagsStorage = 0;
static float g_frameDeltaTimeStorage = 1.0f / 60.0f;
static uint32_t g_gameTimeMsStorage = 0;
static uint8_t g_inputDeviceReadyStorage = 0;
static void* g_inputDevicePtrStorage = nullptr;
static Object* g_grappleBlingObjStorage = nullptr;
static void* g_cameraCtrlPtrStorage = nullptr;
static uint8_t g_proxyAllocInitStorage = 1;
static void* g_proxyAllocatorStorage = nullptr;
static float g_reticleOffscreenTimerStorage = 0.0f;

inline void*& PlayerStateMachinePtr() { return g_playerStateMachineStorage; }
inline float& CameraYawGlobal() { return g_cameraYawStorage; }
inline float& CameraAspectGlobal() { return g_cameraAspectStorage; }
inline cdc::Vector3& CameraPosGlobal() { return g_cameraPosStorage; }
inline cdc::Vector3& CameraAimStartGlobal() { return g_cameraAimStartStorage; }
inline cdc::Vector3& CameraAimEndGlobal() { return g_cameraAimEndStorage; }
inline cdc::Matrix& CameraViewMatGlobal() { return g_cameraViewMatStorage; }
inline uint32_t& GlobalDebugFlags() { return g_globalDebugFlagsStorage; }
inline float& FrameDeltaTime() { return g_frameDeltaTimeStorage; }
inline uint32_t& GameTimeMs() { return g_gameTimeMsStorage; }
inline uint8_t& InputDeviceReadyFlag() { return g_inputDeviceReadyStorage; }
inline void*& InputDevicePtr() { return g_inputDevicePtrStorage; }
inline Object*& GrappleBlingObject() { return g_grappleBlingObjStorage; }
inline void*& CameraCtrlGlobalPtr() { return g_cameraCtrlPtrStorage; }
inline uint8_t& ProxyAllocInitFlag() { return g_proxyAllocInitStorage; }
inline void*& ProxyAllocatorPtr() { return g_proxyAllocatorStorage; }
inline float& ReticleOffscreenTimer() { return g_reticleOffscreenTimerStorage; }
#endif

constexpr float kRadToDeg = 57.295780181884766f;
constexpr float kAnimSpeedScale = 0.000244140625f; // 1.0f / 4096.0f

inline float WrapAnglePi(float a)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(float);
    return reinterpret_cast<Fn>(0x0042b890u)(a);
#else
    while (a > kPi) a -= kTwoPi;
    while (a < -kPi) a += kTwoPi;
    return a;
#endif
}

inline float ClampFloat(float v, float lo, float hi)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(float, float, float);
    return reinterpret_cast<Fn>(0x00486420u)(v, lo, hi);
#else
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
#endif
}

inline float Vec3Length2D(const cdc::Vector3& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y);
}

inline float Vec3LengthSq(const cdc::Vector3& v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

inline float Vec3Length(const cdc::Vector3& v)
{
    return std::sqrt(Vec3LengthSq(v));
}

inline void Vec3Normalize3(cdc::Vector3& v)
{
    const float len = Vec3Length(v);
    if (len > 1e-6f) {
        const float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
}

inline void Vec3Normalize2(cdc::Vector3& v)
{
    const float len = Vec3Length2D(v);
    if (len > 1e-6f) {
        const float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
    }
}

inline cdc::Vector3 Vec3Cross(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return MakeVec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
        0.0f);
}

inline float Vec3Dot(const cdc::Vector3& a, const cdc::Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline cdc::Quat QuatConjugate(const cdc::Quat& q)
{
    cdc::Quat out;
    out.x = -q.x;
    out.y = -q.y;
    out.z = -q.z;
    out.w = q.w;
    return out;
}

inline cdc::Vector3 QuatRotateVec(const cdc::Quat& q, const cdc::Vector3& v)
{
    const cdc::Vector3 qv = MakeVec3(q.x, q.y, q.z, 0.0f);
    const cdc::Vector3 t = Vec3Cross(qv, v);
    const cdc::Vector3 t2 = MakeVec3(t.x * 2.0f, t.y * 2.0f, t.z * 2.0f, 0.0f);
    const cdc::Vector3 c = Vec3Cross(qv, t2);
    return MakeVec3(
        v.x + q.w * t2.x + c.x,
        v.y + q.w * t2.y + c.y,
        v.z + q.w * t2.z + c.z,
        0.0f);
}

inline cdc::Quat QuatFromAxisAngle(const cdc::Vector3& axis, float angle)
{
    const float half = angle * 0.5f;
    const float s = std::sin(half);
    cdc::Quat q;
    q.x = axis.x * s;
    q.y = axis.y * s;
    q.z = axis.z * s;
    q.w = std::cos(half);
    return q;
}

inline cdc::Quat QuatFromMatrix(const cdc::Matrix& m)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    cdc::Quat q{};
    using Fn = void(__thiscall*)(cdc::Quat*, const cdc::Matrix*);
    reinterpret_cast<Fn>(0x005ded10u)(&q, &m);
    return q;
#else
    cdc::Quat q{};
    const float trace = m.col0.x + m.col1.y + m.col2.z;
    if (trace > 0.0f) {
        const float s = std::sqrt(trace + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (m.col1.z - m.col2.y) / s;
        q.y = (m.col2.x - m.col0.z) / s;
        q.z = (m.col0.y - m.col1.x) / s;
    } else if (m.col0.x > m.col1.y && m.col0.x > m.col2.z) {
        const float s = std::sqrt(1.0f + m.col0.x - m.col1.y - m.col2.z) * 2.0f;
        q.w = (m.col1.z - m.col2.y) / s;
        q.x = 0.25f * s;
        q.y = (m.col1.x + m.col0.y) / s;
        q.z = (m.col2.x + m.col0.z) / s;
    } else if (m.col1.y > m.col2.z) {
        const float s = std::sqrt(1.0f + m.col1.y - m.col0.x - m.col2.z) * 2.0f;
        q.w = (m.col2.x - m.col0.z) / s;
        q.x = (m.col1.x + m.col0.y) / s;
        q.y = 0.25f * s;
        q.z = (m.col2.y + m.col1.z) / s;
    } else {
        const float s = std::sqrt(1.0f + m.col2.z - m.col0.x - m.col1.y) * 2.0f;
        q.w = (m.col0.y - m.col1.x) / s;
        q.x = (m.col2.x + m.col0.z) / s;
        q.y = (m.col2.y + m.col1.z) / s;
        q.z = 0.25f * s;
    }
    return q;
#endif
}

inline cdc::Matrix MatrixFromEuler(const cdc::Euler& e)
{
    cdc::Matrix m{};
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(cdc::Matrix*, const cdc::Euler*);
    reinterpret_cast<Fn>(0x005decb0u)(&m, &e);
#else
    const float cx = std::cos(e.x), sx = std::sin(e.x);
    const float cy = std::cos(e.y), sy = std::sin(e.y);
    const float cz = std::cos(e.z), sz = std::sin(e.z);
    m.col0 = MakeVec3(cy * cz, cy * sz, -sy, 0.0f);
    m.col1 = MakeVec3(sx * sy * cz - cx * sz, sx * sy * sz + cx * cz, sx * cy, 0.0f);
    m.col2 = MakeVec3(cx * sy * cz + sx * sz, cx * sy * sz - sx * cz, cx * cy, 0.0f);
    m.col3 = MakeVec3(0.0f, 0.0f, 0.0f, 1.0f);
#endif
    return m;
}

inline cdc::Vector3 MatrixMulVec3x4(const cdc::Matrix& m, const cdc::Vector3& v)
{
    return MakeVec3(
        m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z + m.col3.x,
        m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z + m.col3.y,
        m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z + m.col3.z,
        0.0f);
}

inline cdc::Vector3 MatrixMulVec3x3(const cdc::Matrix& m, const cdc::Vector3& v)
{
    return MakeVec3(
        m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z,
        m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z,
        m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z,
        0.0f);
}

inline cdc::Matrix MatrixTranspose3x3(const cdc::Matrix& m)
{
    cdc::Matrix out;
    out.col0 = MakeVec3(m.col0.x, m.col1.x, m.col2.x, 0.0f);
    out.col1 = MakeVec3(m.col0.y, m.col1.y, m.col2.y, 0.0f);
    out.col2 = MakeVec3(m.col0.z, m.col1.z, m.col2.z, 0.0f);
    out.col3 = MakeVec3(0.0f, 0.0f, 0.0f, 1.0f);
    return out;
}

inline float Retail_YawFromDir(const cdc::Vector3& dir)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(const cdc::Vector3*);
    return reinterpret_cast<Fn>(0x0045f800u)(&dir);
#else
    return std::atan2(-dir.x, dir.y);
#endif
}

inline void Retail_CombatReticleSetParams(void* reticle, float p1, float p2)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, float, float);
    reinterpret_cast<Fn>(0x005640a0u)(reticle, p1, p2);
#else
    (void)reticle; (void)p1; (void)p2;
#endif
}

inline void Retail_CombatReticleOnFire(void* reticle, float recoil)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, float);
    reinterpret_cast<Fn>(0x005640f0u)(reticle, recoil);
#else
    (void)reticle; (void)recoil;
#endif
}

inline bool Retail_CombatReticleIsActive(void* reticle)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x00564190u)(reticle);
#else
    (void)reticle;
    return false;
#endif
}

inline float Retail_CombatReticleGetSpread(void* reticle)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x005641a0u)(reticle);
#else
    (void)reticle;
    return 0.0f;
#endif
}

inline void Retail_CombatReticleGetSpreadOffset(void* reticle, float* outX, float* outY, uint8_t* outFlag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, float*, float*, uint8_t*);
    reinterpret_cast<Fn>(0x00564300u)(reticle, outX, outY, outFlag);
#else
    (void)reticle;
    if (outX) *outX = 0.0f;
    if (outY) *outY = 0.0f;
    if (outFlag) *outFlag = 0;
#endif
}

inline void Retail_CombatReticleResetBurst(void* reticle)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x00564430u)(reticle);
#else
    (void)reticle;
#endif
}

inline float Retail_CombatReticleGetScale(void* reticle)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x005645c0u)(reticle);
#else
    (void)reticle;
    return 1.0f;
#endif
}

inline float Retail_CombatReticleGetLockAlpha(void* reticle)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x00564620u)(reticle);
#else
    (void)reticle;
    return 0.0f;
#endif
}

inline void Retail_CombatReticleLockStatusChange(void* reticle, bool locked)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, bool);
    reinterpret_cast<Fn>(0x00579190u)(reticle, locked);
#else
    (void)reticle; (void)locked;
#endif
}

inline void Retail_ClearFadeReticles()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00579280u)();
#endif
}

inline SenseTarget* Retail_SenseGetBestTarget(void* senseMgr, uint32_t senseType)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = SenseTarget*(__thiscall*)(void*, uint32_t);
    return reinterpret_cast<Fn>(0x0059d570u)(senseMgr, senseType);
#else
    (void)senseMgr; (void)senseType;
    return nullptr;
#endif
}

inline void Retail_SenseSetLockDelay(void* senseMgr, uint32_t senseType, float delay)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, uint32_t, float);
    reinterpret_cast<Fn>(0x0059c560u)(senseMgr, senseType, delay);
#else
    (void)senseMgr; (void)senseType; (void)delay;
#endif
}

inline void Retail_SenseUnlockType(void* senseMgr, uint32_t senseType)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, uint32_t);
    reinterpret_cast<Fn>(0x0059c5a0u)(senseMgr, senseType);
#else
    (void)senseMgr; (void)senseType;
#endif
}

inline void Retail_SenseSetLockTarget(void* senseMgr, uint32_t senseType, SenseTarget* target)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, uint32_t, SenseTarget*);
    reinterpret_cast<Fn>(0x0059c5e0u)(senseMgr, senseType, target);
#else
    (void)senseMgr; (void)senseType; (void)target;
#endif
}

inline bool Retail_SenseSwitchTargetInDir(void* senseMgr, uint32_t senseType, const cdc::Vector3* dir, void* ruleBlock)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*, uint32_t, const cdc::Vector3*, void*);
    return reinterpret_cast<Fn>(0x0059c600u)(senseMgr, senseType, dir, ruleBlock);
#else
    (void)senseMgr; (void)senseType; (void)dir; (void)ruleBlock;
    return false;
#endif
}

inline void Retail_SenseSetBaseRuleSet(void* senseMgr, uint32_t senseType, void* ruleSet)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, uint32_t, void*);
    reinterpret_cast<Fn>(0x005936d0u)(senseMgr, senseType, ruleSet);
#else
    (void)senseMgr; (void)senseType; (void)ruleSet;
#endif
}

inline void Retail_SenseSetRuleSetWithTarget(void* senseMgr, uint32_t senseType, void* ruleSet, SenseTarget* target)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, uint32_t, void*, SenseTarget*);
    reinterpret_cast<Fn>(0x005936f0u)(senseMgr, senseType, ruleSet, target);
#else
    (void)senseMgr; (void)senseType; (void)ruleSet; (void)target;
#endif
}

inline void Retail_SenseResetReticle(void* reticle)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x00593ae0u)(reticle);
#else
    (void)reticle;
#endif
}

inline bool Retail_SenseCheckInstanceType(void* senseMgr, Instance* inst, uint32_t senseType)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*, Instance*, uint32_t);
    return reinterpret_cast<Fn>(0x00562fc0u)(senseMgr, inst, senseType);
#else
    (void)senseMgr; (void)inst; (void)senseType;
    return false;
#endif
}

inline void Retail_SenseClearType(void* senseMgr, uint32_t senseType)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, uint32_t);
    reinterpret_cast<Fn>(0x00563010u)(senseMgr, senseType);
#else
    (void)senseMgr; (void)senseType;
#endif
}

inline bool Retail_SenseIsTargetInRange(void* senseMgr, uint32_t senseType)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*, uint32_t);
    return reinterpret_cast<Fn>(0x00563080u)(senseMgr, senseType);
#else
    (void)senseMgr; (void)senseType;
    return false;
#endif
}

inline bool Retail_SenseIsTargetObstructed(void* senseMgr, uint32_t senseType)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*, uint32_t);
    return reinterpret_cast<Fn>(0x005630a0u)(senseMgr, senseType);
#else
    (void)senseMgr; (void)senseType;
    return false;
#endif
}

inline void Retail_SenseGetTargetWorldPos(void* senseMgr, uint32_t senseType, cdc::Vector3* outPos)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, uint32_t, cdc::Vector3*);
    reinterpret_cast<Fn>(0x005630e0u)(senseMgr, senseType, outPos);
#else
    (void)senseMgr; (void)senseType;
    if (outPos) *outPos = MakeVec3(0.0f, 0.0f, 0.0f);
#endif
}

inline bool Retail_SenseTargetIsValid(const SenseTarget* target)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)(const SenseTarget*);
    return reinterpret_cast<Fn>(0x00562c20u)(target);
#else
    return target != nullptr;
#endif
}

inline void Retail_SenseTargetGetPos(cdc::Vector3* outPos, const SenseTarget* target)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(cdc::Vector3*, const SenseTarget*);
    reinterpret_cast<Fn>(0x00588be0u)(outPos, target);
#else
    (void)target;
    if (outPos) *outPos = MakeVec3(0.0f, 0.0f, 0.0f);
#endif
}

inline Instance* Retail_ResolveInstanceRef(void* instRef)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = Instance*(__cdecl*)(void*);
    return reinterpret_cast<Fn>(0x00455430u)(instRef);
#else
    (void)instRef;
    return nullptr;
#endif
}

inline void Retail_SetInstanceRef(void* instRef, uintptr_t instVal)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(void*, uintptr_t);
    reinterpret_cast<Fn>(0x00455450u)(instRef, instVal);
#else
    (void)instRef; (void)instVal;
#endif
}

inline Instance* Retail_FindInstanceById(uint32_t id)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = Instance*(__cdecl*)(uint32_t);
    return reinterpret_cast<Fn>(0x004553f0u)(id);
#else
    (void)id;
    return nullptr;
#endif
}

inline void Retail_UIPlayHint(int hintId)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(int);
    reinterpret_cast<Fn>(0x004eae60u)(hintId);
#else
    (void)hintId;
#endif
}

inline uintptr_t Retail_PackAttachData(int a, int b, int c, Instance* parent, int seg)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = uintptr_t(__cdecl*)(int, int, int, Instance*, int);
    return reinterpret_cast<Fn>(0x00469680u)(a, b, c, parent, seg);
#else
    (void)a; (void)b; (void)c; (void)parent; (void)seg;
    return 0;
#endif
}

inline void Retail_HUDNotifyInvSlot(uint32_t slot)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, uint32_t);
    reinterpret_cast<Fn>(0x00453ce0u)(reinterpret_cast<void*>(0x00f150e0u), slot);
#else
    (void)slot;
#endif
}

inline void Retail_HUDNotifyCombatLock()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x00453dd0u)(reinterpret_cast<void*>(0x00f150e0u));
#endif
}

inline void Retail_AnimProcSwitchBlend(void* proc, AnimBlend* blend, int startFrame, int interpFrames, int loopMode, int sectionMode, int a7, void* boneWeights, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, AnimBlend*, int, int, int, int, int, void*, int);
    reinterpret_cast<Fn>(0x004770a0u)(proc, blend, startFrame, interpFrames, loopMode, sectionMode, a7, boneWeights, flag);
#else
    (void)proc; (void)blend; (void)startFrame; (void)interpFrames; (void)loopMode; (void)sectionMode; (void)a7; (void)boneWeights; (void)flag;
#endif
}

inline void Retail_AnimProcSetSpeed(void* proc, float speed)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, float);
    reinterpret_cast<Fn>(0x004709d0u)(proc, speed);
#else
    (void)proc; (void)speed;
#endif
}

inline void Retail_AnimProcSetAnimId(void* proc, int animId)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, int);
    reinterpret_cast<Fn>(0x00470800u)(proc, animId);
#else
    (void)proc; (void)animId;
#endif
}

inline void Retail_AnimProcSetUserTransform(void* proc, const cdc::Quat* rot, const cdc::Vector3* pos)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, const cdc::Quat*, const cdc::Vector3*);
    reinterpret_cast<Fn>(0x00470b20u)(proc, rot, pos);
#else
    (void)proc; (void)rot; (void)pos;
#endif
}

inline void Retail_AnimProcPlaySequence(void* proc, void* seq)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, void*);
    reinterpret_cast<Fn>(0x00477970u)(proc, seq);
#else
    (void)proc; (void)seq;
#endif
}

inline void Retail_AnimGraphPlayBlend(void* animGraph, AnimBlend* blend, int section, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, AnimBlend*, int, int);
    reinterpret_cast<Fn>(0x0041a8b0u)(animGraph, blend, section, flag);
#else
    (void)animGraph; (void)blend; (void)section; (void)flag;
#endif
}

inline void Retail_AnimGraphPlayHostedBlend(void* animGraph, Object* hostObj, AnimBlend* blend, int section, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, Object*, AnimBlend*, int, int);
    reinterpret_cast<Fn>(0x0041a8e0u)(animGraph, hostObj, blend, section, flag);
#else
    (void)animGraph; (void)hostObj; (void)blend; (void)section; (void)flag;
#endif
}

inline void Retail_AnimSeqGetAnimData(void* seq, void* outAnimData, int index)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, void*, int);
    reinterpret_cast<Fn>(0x0041a860u)(seq, outAnimData, index);
#else
    (void)seq; (void)outAnimData; (void)index;
#endif
}

inline void Retail_AnimCalcNodeTransform(AnimProcessor* proc, void* animData, cdc::Matrix* outMat, cdc::Vector3* outPos, int segIdx, int a6, int a7)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(AnimProcessor*, void*, cdc::Matrix*, cdc::Vector3*, int, int, int);
    reinterpret_cast<Fn>(0x0041b780u)(proc, animData, outMat, outPos, segIdx, a6, a7);
#else
    (void)proc; (void)animData; (void)outMat; (void)segIdx; (void)a6; (void)a7;
    if (outPos) *outPos = MakeVec3(0.0f, 0.0f, 0.0f);
#endif
}

inline void Retail_PhysicsCollideSphereRay(uint32_t mask, const cdc::Vector3* start, const cdc::Vector3* end, void* resultBuf, Instance* ignoreInst)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(uint32_t, const cdc::Vector3*, const cdc::Vector3*, void*, Instance*);
    reinterpret_cast<Fn>(0x00555dd0u)(mask, start, end, resultBuf, ignoreInst);
#else
    (void)mask; (void)start; (void)end; (void)resultBuf; (void)ignoreInst;
#endif
}

inline void Retail_PhysicsLineTrace(float radius, void* traceData, Instance* ignoreInst)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(float, void*, Instance*);
    reinterpret_cast<Fn>(0x00556060u)(radius, traceData, ignoreInst);
#else
    (void)radius; (void)traceData; (void)ignoreInst;
#endif
}

inline void Retail_TransSetViewMatrix(const cdc::Matrix* mat)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(const cdc::Matrix*);
    reinterpret_cast<Fn>(0x00402700u)(mat);
#else
    (void)mat;
#endif
}

inline void Retail_TransProjectWorldToScreen(const cdc::Vector3* worldPos, cdc::Vector3* outScreenPos)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(const cdc::Vector3*, cdc::Vector3*);
    reinterpret_cast<Fn>(0x00402710u)(worldPos, outScreenPos);
#else
    (void)worldPos;
    if (outScreenPos) *outScreenPos = MakeVec3(256.0f, 224.0f, 0.0f);
#endif
}

inline void Retail_PlayerDamage(float amount, int a2, int a3)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(float, int, int);
    reinterpret_cast<Fn>(0x00576b70u)(amount, a2, a3);
#else
    (void)amount; (void)a2; (void)a3;
#endif
}

inline void Retail_SetIdleDurationTimer(float duration)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(float);
    reinterpret_cast<Fn>(0x005656c0u)(duration);
#else
    (void)duration;
#endif
}

inline void Retail_InterpoBlendReset(void* interpo, bool flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, bool);
    reinterpret_cast<Fn>(0x005619b0u)(interpo, flag);
#else
    (void)interpo; (void)flag;
#endif
}

inline bool Retail_InterpoBlendIsActive(void* interpo)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x00561cb0u)(interpo);
#else
    (void)interpo;
    return false;
#endif
}

inline void Retail_InterpoBlendSetZone(void* interpo, int zone)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, int);
    reinterpret_cast<Fn>(0x00562270u)(interpo, zone);
#else
    (void)interpo; (void)zone;
#endif
}

inline void Retail_StateMachineSwitch(void* sm, void* stateData, int stateId, int param)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, void*, int, int);
    reinterpret_cast<Fn>(0x0046aae0u)(sm, stateData, stateId, param);
#else
    (void)sm; (void)stateData; (void)stateId; (void)param;
#endif
}

inline void Retail_StateMachinePostState(void* sm, int stateId, int param)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, int, int);
    reinterpret_cast<Fn>(0x00559470u)(sm, stateId, param);
#else
    (void)sm; (void)stateId; (void)param;
#endif
}

inline Instance* Retail_GetGrappleInstance(void* playerData)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = Instance*(__cdecl*)(void*);
    return reinterpret_cast<Fn>(0x0055a1f0u)(playerData);
#else
    (void)playerData;
    return nullptr;
#endif
}

inline void Retail_PlaySfx(void* sfxChoice)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x005c5530u)(sfxChoice);
#else
    (void)sfxChoice;
#endif
}

inline bool Retail_CheckCombatLockOverride()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using CallFn = bool(__cdecl*)(int);
    using GetFn = CallFn(__cdecl*)(int);
    CallFn fn = reinterpret_cast<GetFn>(0x004e5d00u)(0xe);
    return fn ? fn(0) : false;
#else
    return false;
#endif
}

inline float Retail_CameraGetDistToPoint(const cdc::Vector3* pt)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(const cdc::Vector3*);
    return reinterpret_cast<Fn>(0x00486780u)(pt);
#else
    (void)pt;
    return 0.0f;
#endif
}

inline bool Retail_SenseCheckLineOfSight(Instance* inst, const cdc::Vector3* fromPos, SenseTarget* target, int flags)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)(Instance*, const cdc::Vector3*, SenseTarget*, int);
    return reinterpret_cast<Fn>(0x00592fc0u)(inst, fromPos, target, flags);
#else
    (void)inst; (void)fromPos; (void)target; (void)flags;
    return false;
#endif
}

inline bool Retail_SenseTargetMatchesHandle(SenseTarget* target, void* handlePtr)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)(SenseTarget*, void*);
    return reinterpret_cast<Fn>(0x0057bcc0u)(target, handlePtr);
#else
    (void)target; (void)handlePtr;
    return false;
#endif
}

inline float Retail_InputGetAxis(void* inputDev, int axis)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__thiscall*)(void*, int);
    return reinterpret_cast<Fn>(0x004e3c50u)(inputDev, axis);
#else
    (void)inputDev; (void)axis;
    return 0.0f;
#endif
}

inline void Retail_UpdateReticleFade()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00589f10u)();
#endif
}

inline void Retail_CameraClearFirstPerson()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00486450u)();
#endif
}

inline void Retail_BinocularsExit(void* interpo)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x00585c70u)(interpo);
#else
    (void)interpo;
#endif
}

inline void Retail_CalcExcaliburArcTarget(cdc::Vector3* outPos, Instance* playerInst, SenseTarget* target, uint32_t param, int mode)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(cdc::Vector3*, Instance*, SenseTarget*, uint32_t, int);
    reinterpret_cast<Fn>(0x005762e0u)(outPos, playerInst, target, param, mode);
#else
    (void)playerInst; (void)target; (void)param; (void)mode;
    if (outPos) *outPos = MakeVec3(0.0f, 0.0f, 0.0f);
#endif
}

inline void Retail_GetInstanceSubNodePos(Instance* inst, int negIdx, cdc::Matrix* outMat, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(Instance*, int, cdc::Matrix*, int);
    reinterpret_cast<Fn>(0x00425720u)(inst, negIdx, outMat, flag);
#else
    (void)inst; (void)negIdx; (void)outMat; (void)flag;
#endif
}

inline Instance* Retail_SpawnEffectInstance(Instance* owner, Object* obj, int a3, int a4)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = Instance*(__cdecl*)(Instance*, Object*, int, int);
    return reinterpret_cast<Fn>(0x00458750u)(owner, obj, a3, a4);
#else
    (void)owner; (void)obj; (void)a3; (void)a4;
    return nullptr;
#endif
}

inline void Retail_MatrixSetTranslation(cdc::Matrix* mat, const cdc::Vector3* pos)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(cdc::Matrix*, const cdc::Vector3*);
    reinterpret_cast<Fn>(0x00407d00u)(mat, pos);
#else
    if (mat && pos) {
        mat->col3.x = pos->x;
        mat->col3.y = pos->y;
        mat->col3.z = pos->z;
    }
#endif
}

inline uint32_t Retail_RNGNext()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = uint32_t(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x005dbab0u)(reinterpret_cast<void*>(0x00f18348u));
#else
    return Retail_RandomU32();
#endif
}

inline void Retail_BodyGetVelocityAtPoint(void* body, cdc::Vector3* outVel, const cdc::Vector3* worldPt)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, cdc::Vector3*, const cdc::Vector3*);
    reinterpret_cast<Fn>(0x00503cb0u)(body, outVel, worldPt);
#else
    (void)body; (void)worldPt;
    if (outVel) *outVel = MakeVec3(0.0f, 0.0f, 0.0f);
#endif
}

inline void Retail_BodyLocalToWorldPoint(void* body, cdc::Vector3* outWorld, const cdc::Vector3* localPt)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, cdc::Vector3*, const cdc::Vector3*);
    reinterpret_cast<Fn>(0x00503be0u)(body, outWorld, localPt);
#else
    (void)body; (void)localPt;
    if (outWorld) *outWorld = MakeVec3(0.0f, 0.0f, 0.0f);
#endif
}

inline void Retail_BodyLocalToWorldDir(void* body, cdc::Vector3* outWorld, const cdc::Vector3* localDir)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, cdc::Vector3*, const cdc::Vector3*);
    reinterpret_cast<Fn>(0x00503c20u)(body, outWorld, localDir);
#else
    (void)body; (void)localDir;
    if (outWorld) *outWorld = MakeVec3(0.0f, 1.0f, 0.0f);
#endif
}

inline void* Retail_StateGetRollBody(void* stateObj)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x0056bdb0u)(stateObj);
#else
    (void)stateObj;
    return nullptr;
#endif
}

inline cdc::Vector3 Retail_BodyGetPosition(void* body)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using GetXformFn = void*(__thiscall*)(void*);
    void* xform = reinterpret_cast<GetXformFn>(0x00503a10u)(body);
    cdc::Vector3 pos{};
    using GetPosFn = void(__thiscall*)(void*, cdc::Vector3*);
    reinterpret_cast<GetPosFn>(0x005e2710u)(xform, &pos);
    return pos;
#else
    (void)body;
    return MakeVec3(0.0f, 0.0f, 0.0f);
#endif
}

inline cdc::Quat Retail_BodyGetOrientation(void* body)
{
    cdc::Quat q{};
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = cdc::Quat*(__thiscall*)(void*, cdc::Quat*);
    reinterpret_cast<Fn>(0x00503ad0u)(body, &q);
#else
    (void)body;
    q.w = 1.0f;
#endif
    return q;
}

inline float Retail_AngleBetweenVec3(const cdc::Vector3& a, const cdc::Vector3& b)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(const cdc::Vector3*, const cdc::Vector3*);
    return reinterpret_cast<Fn>(0x0045fe20u)(&a, &b);
#else
    const float denom = Vec3Length(a) * Vec3Length(b);
    if (denom <= 1e-6f) return 0.0f;
    const float c = ClampFloat(Vec3Dot(a, b) / denom, -1.0f, 1.0f);
    return std::acos(c);
#endif
}

inline uint32_t GetCurrentPlayerStateId()
{
    void* sm = PlayerStateMachinePtr();
    if (!sm) return 0;
    void* cur = FieldAt<void*>(sm, 0x04);
    if (!cur) return 0;
    void* node = FieldAt<void*>(cur, 0x00);
    if (!node) return 0;
    void* state = FieldAt<void*>(node, 0x10);
    if (!state) return 0;
    return FieldAt<uint32_t>(state, 0x04);
}

inline uint32_t GetCurrentPlayerTopStateId()
{
    void* sm = PlayerStateMachinePtr();
    if (!sm) return 0;
    void* cur = FieldAt<void*>(sm, 0x04);
    if (!cur) return 0;
    void* node = FieldAt<void*>(cur, 0x00);
    if (!node) return 0;
    return FieldAt<uint32_t>(node, 0x04);
}

} // namespace

// ===========================================================================
// playerlib.obj — Part 2 (Procs 115..176, retail 0x005a6b60..0x005ad047)
// ===========================================================================

// ---------------------------------------------------------------------------
// Proc 115: 0x005a6b60 (PDB: 0x005a9430 / ?playerInvSelectWeapon@@YAXC@Z)
// ---------------------------------------------------------------------------
void playerInvSelectWeapon(signed char slot)
{
    signed char sel = slot;
    if (sel < -1 || sel >= 11) {
        sel = -1;
    }

    Player* p = gPlayer;
    signed char checkSlot = sel;
    if (sel == -1) {
        checkSlot = static_cast<signed char>(p->iCurItem);
        if (checkSlot == -1) {
            p->iCurWeapon = -1;
            goto finish_select;
        }
    }

    {
        Instance* weap = InvItems(p)[checkSlot].pInst;
        if (weap && Retail_InstanceQuery(weap, 0x30u) != 0) {
            p->iCurWeapon = sel;
        } else {
            p->iCurWeapon = -1;
        }
    }

finish_select:
    p = gPlayer;
    FieldAt<signed char>(p, 0x3e5) = static_cast<signed char>(p->iCurWeapon);
    FieldAt<uint32_t>(p, 0x3dc) = (static_cast<signed char>(p->iCurWeapon) == 1) ? 1u : 0u;

    if (FieldAt<uint8_t>(p, 0x3e6) == 3 &&
        (p->uCombatFlags & 0x03000000u) == 0 &&
        static_cast<signed char>(p->iCurWeapon) != -1) {
        Instance* weap = InvItems(p)[static_cast<signed char>(p->iCurWeapon)].pInst;
        if (weap) {
            void* weapData = reinterpret_cast<void*>(Retail_InstanceQuery(weap, 0x30u));
            if (weapData) {
                const float p1 = FieldAt<float>(weapData, 0x1c);
                const float p2 = FieldAt<float>(weapData, 0x20);
                Retail_CombatReticleSetParams(FieldAt<void*>(p, 0x538), p2, p1);
            }
        }
    }

    playerInvUpdateUIWeaponAmmo();
}

// ---------------------------------------------------------------------------
// Proc 116: 0x005a6c50 (PDB: 0x005a9520 / ?playerInvReset@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
void playerInvReset()
{
    Player* p = gPlayer;
    if (!p) {
        return;
    }

    playerInvSetState(0);
    p->iCurItem = -1;
    p->iCurWeapon = -1;
    FieldAt<signed char>(p, 0x3e2) = -1;
    FieldAt<signed char>(p, 0x3e3) = -1;
    FieldAt<signed char>(p, 0x3e4) = -1;
    FieldAt<signed char>(p, 0x3e5) = -1;
    FieldAt<uint32_t>(p, 0x3dc) = 0;

    SInvItem* items = InvItems(p);
    for (int i = 0; i < 11; ++i) {
        items[i].pInst = nullptr;
        items[i].pInstLH = nullptr;
    }
    std::memset(RawBytes(p) + 0x444, 0, sizeof(uint16_t) * 16);

    p->uCombatFlags &= ~0x03000000u;
    playerInvUpdateUIWeaponAmmo();
    playerInvUpdateUIGearAmmo();
}

// ---------------------------------------------------------------------------
// Proc 117: 0x005a70e0 (PDB: 0x005a99b0 / ?playerInvGiveItem@@YAXPAUPlayerData@@PAUInstance@@@Z)
// ---------------------------------------------------------------------------
void playerInvGiveItem(PlayerData* pd, Instance* item)
{
    if (!item || !playerCanHaveItem(item, false)) {
        return;
    }

    void* itemProp = reinterpret_cast<void*>(Retail_InstanceQuery(item, 0x2fu));
    if (!itemProp) {
        if (Retail_ObjCheckType(item, 0x26) != 0) {
            Player* p = gPlayer;
            FieldAt<int32_t>(p, 0x548) += static_cast<int32_t>(Retail_InstanceQuery(item, 0x4au));
            const uint32_t healthAdd = static_cast<uint32_t>(Retail_InstanceQuery(item, 0x4bu));
            FieldAt<float>(p, 0x54c) += static_cast<float>(healthAdd);
            const uintptr_t attach = Retail_PackAttachData(0, 0, 0, s_playerInstance, 7);
            Retail_InstancePost(item, 0x00800002u, attach);
        }
        return;
    }

    const signed char slot = FieldAt<signed char>(itemProp, 0x45);
    if (slot == 0) {
        return;
    }

    if (slot == 3) {
        FieldAt<uint32_t>(gPlayer, 0xb2c) |= 0x400u;
    } else if (slot == 6) {
        FieldAt<uint32_t>(gPlayer, 0xb2c) |= 0x200u;
    } else if (slot == 1) {
        FieldAt<uint32_t>(gPlayer, 0xb2c) |= 0x100u;
    }

    SInvItem* pdItems = reinterpret_cast<SInvItem*>(RawBytes(pd) + 0x458);
    Instance* existing = pdItems[slot].pInst;
    if (existing) {
        if (FieldAt<Object*>(existing, 0x94) == FieldAt<Object*>(item, 0x94)) {
            if (playerInvGiveAmmo(pd, item)) {
                Retail_InstancePost(item, 0x02000001u, 0);
                if (slot == 3) {
                    Retail_UIPlayHint(0x0a);
                } else if (slot == 6) {
                    Retail_UIPlayHint(0x09);
                } else if (slot == 1) {
                    Retail_UIPlayHint(0x0b);
                }
            }
            return;
        }
        Retail_InstancePost(existing, 0x00800008u, 0);
    } else {
        const uint32_t msg = (FieldAt<uint8_t>(itemProp, 0x14) == 3) ? 0x00800022u : 0x00800021u;
        Retail_InstancePost(item, msg, 0);
    }

    pdItems[slot].pInst = item;
    const int attachSeg = static_cast<int>(FieldAt<signed char>(itemProp, 0x11));
    const uintptr_t attachData = Retail_PackAttachData(0, 0, 0, s_playerInstance, attachSeg);
    Retail_InstancePost(item, 0x00800002u, attachData);

    void* playerObjData = FieldAt<void*>(s_playerInstance, 0x1c0);
    if (playerObjData && FieldAt<uint16_t>(playerObjData, 0xd0) != 0) {
        Retail_InstancePost(item, 0x00800022u, 0);
    }

    if (playerInvIsWeapon(slot)) {
        if (slot == 1) {
            void* weapData = reinterpret_cast<void*>(Retail_InstanceQuery(item, 0x30u));
            if (weapData) {
                const signed char heavyType = FieldAt<signed char>(weapData, 0x14);
                FieldAt<signed char>(gPlayer, 0x3e4) = heavyType;
                Retail_SetGameValue(0x2b, static_cast<float>(heavyType), 1);
            }
        }
        if (FieldAt<signed char>(pd, 0x451) == slot) {
            playerInvSelectWeapon(slot);
        } else {
            playerInvUpdateUIWeaponAmmo();
            Retail_HUDNotifyInvSlot(static_cast<uint8_t>(slot));
        }
    } else {
        if (FieldAt<signed char>(pd, 0x452) == slot) {
            playerInvSelectGear(slot);
        } else {
            Retail_HUDNotifyInvSlot(static_cast<uint8_t>(slot));
            playerInvUpdateUIGearAmmo();
        }
    }
}

// ---------------------------------------------------------------------------
// Proc 118: 0x005a7390 (PDB: 0x005a9c60 / ?playerInvTestAutopickup@@YA_NPAUInstance@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
bool playerInvTestAutopickup(Instance* item)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)(Instance*);
    return reinterpret_cast<Fn>(0x005a7390u)(item);
#else
    if (!item) {
        return false;
    }
    if (!playerCanHaveItem(item, false)) {
        return false;
    }
    void* itemProp = reinterpret_cast<void*>(Retail_InstanceQuery(item, 0x2fu));
    if (!itemProp) {
        return Retail_ObjCheckType(item, 0x26) != 0;
    }
    const signed char slot = FieldAt<signed char>(itemProp, 0x45);
    if (slot <= 0 || slot >= 11) {
        return false;
    }
    return InvItems(gPlayer)[slot].pInst != nullptr;
#endif
}

// ---------------------------------------------------------------------------
// Proc 119: 0x005a7450 (PDB: 0x005a9d20 / ?razGetHeldWeapon@@YAPAUInstance@@_N@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
Instance* razGetHeldWeapon(bool leftHand)
{
    Player* p = gPlayer;
    const signed char slot = static_cast<signed char>(p->iCurItem);
    if (slot == -1 || !playerInvIsWeapon(slot)) {
        return nullptr;
    }
    const uint32_t state = FieldAt<uint32_t>(p, 0x38);
    if (state == 0 || state == 0x0b) {
        return nullptr;
    }
    SInvItem& entry = InvItems(p)[slot];
    return leftHand ? entry.pInstLH : entry.pInst;
}

// ---------------------------------------------------------------------------
// Proc 120: 0x005a74c0 (PDB: 0x005a9d90 / ?playerUpdateAnimProcInterp@@YAXXZ)
// ---------------------------------------------------------------------------
void playerUpdateAnimProcInterp()
{
    Player* p = gPlayer;
    float alpha = FieldAt<float>(p, 0x724) / FieldAt<float>(p, 0x728);
    Instance* inst = s_playerInstance;
    if (FieldAt<uint8_t>(p, 0x72c) != 0 && playerQueryCombatBlendIndex(inst) > -1) {
        alpha = 1.0f - alpha;
    }
    void* animGraph = FieldAt<void*>(FieldAt<void*>(inst, 0xf4), 0x04);
    FieldAt<float>(animGraph, 0x730) = alpha;
}

// ---------------------------------------------------------------------------
// Proc 121: 0x005a7510 (PDB: 0x005a9de0 / ?playerSetCombatProcStatus@@YAX_N@Z)
// ---------------------------------------------------------------------------
void playerSetCombatProcStatus(bool enable)
{
    Player* p = gPlayer;
    if (FieldAt<uint8_t>(p, 0x72c) == static_cast<uint8_t>(enable ? 1 : 0)) {
        return;
    }
    FieldAt<uint8_t>(p, 0x72c) = static_cast<uint8_t>(enable ? 1 : 0);

    if (enable) {
        Instance* inst = s_playerInstance;
        if (playerQueryCombatBlendIndex(inst) > -1 && FieldAt<uint8_t>(gPlayer, 0x72c) != 0) {
            void* animGraph = FieldAt<void*>(FieldAt<void*>(inst, 0xf4), 0x04);
            const float rem = 1.0f - FieldAt<float>(animGraph, 0x730);
            if (rem > 0.0f) {
                FieldAt<float>(gPlayer, 0x724) = rem * 4.0f;
                FieldAt<float>(gPlayer, 0x728) = 4.0f;
            } else {
                FieldAt<float>(gPlayer, 0x724) = 0.0f;
            }
        }
    } else {
        void* animGraph = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
        const float cur = FieldAt<float>(animGraph, 0x730);
        if (cur > 0.0f) {
            FieldAt<float>(gPlayer, 0x724) = cur * 4.0f;
            FieldAt<float>(gPlayer, 0x728) = 4.0f;
        } else {
            FieldAt<float>(gPlayer, 0x724) = 0.0f;
        }
    }
}

// ---------------------------------------------------------------------------
// Proc 122: 0x005a7600 (PDB: 0x005a9ed0 / ?razSwitchVAnim@@YAXPAUInstance@@PAUAnimBlend@@HHHHCP_N@Z)
// ---------------------------------------------------------------------------
void razSwitchVAnim(Instance* instance, AnimBlend* animBlend, int startFrame, int interpFrames, int sectionMode, int loopMode, signed char section, bool mirror)
{
    void* playerData = FieldAt<void*>(instance, 0x23c);
    if (startFrame == -1) {
        startFrame = static_cast<int>(FieldAt<uint8_t>(animBlend, 0x18));
    }
    if (interpFrames == -1) {
        void* curBlend = FieldAt<void*>(playerData, 0x2c);
        if (curBlend && FieldAt<uint8_t>(curBlend, 0x19) != 0) {
            interpFrames = static_cast<int>(FieldAt<uint8_t>(curBlend, 0x19));
        } else {
            interpFrames = static_cast<int>(FieldAt<uint8_t>(animBlend, 0x17));
        }
    }
    if (sectionMode == -1) {
        sectionMode = static_cast<int>(FieldAt<uint8_t>(animBlend, 0x1a));
    }
    if (loopMode == -1) {
        loopMode = static_cast<int>(FieldAt<uint8_t>(animBlend, 0x14));
    }

    if (section == 0) {
        FieldAt<AnimBlend*>(playerData, 0x2c) = animBlend;
    }

    const signed char boneSetIdx = FieldAt<signed char>(animBlend, 0x1d);
    void* boneWeights = nullptr;
    if (boneSetIdx != -1) {
        boneWeights = RawBytes(BonesetWeightsFull()) - 0x20 + (static_cast<int>(boneSetIdx) << 5);
    }

    void* animBase = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    void* proc = RawBytes(animBase) + static_cast<int>(section) * 0x5f0;

    const uint8_t blendMirror = (FieldAt<uint8_t>(animBlend, 0x1e) >> 7) ^ static_cast<uint8_t>(mirror ? 1 : 0);
    if (blendMirror != 0) {
        FieldAt<uint8_t>(proc, 0x14e) |= 0x20u;
    } else {
        FieldAt<uint8_t>(proc, 0x14e) &= static_cast<uint8_t>(~0x20u);
    }

    const int blendFlags = static_cast<int>(FieldAt<uint8_t>(animBlend, 0x15));
    Retail_AnimProcSwitchBlend(proc, animBlend, startFrame, interpFrames, loopMode, blendFlags, sectionMode, boneWeights, 1);

    const float speed = static_cast<float>(FieldAt<uint16_t>(animBlend, 0x12)) * kAnimSpeedScale;
    Retail_AnimProcSetSpeed(proc, speed);

    if (section == 1) {
        playerInvBoneSetAnimChange(instance);
    }
}

// ---------------------------------------------------------------------------
// Proc 123: 0x005a7700 (PDB: 0x005a9fd0 / ?razSwitchVAnim@@YAXPAUInstance@@PAUAnimBlend@@0C_N@Z)
// ---------------------------------------------------------------------------
void razSwitchVAnim(Instance* instance, AnimBlend* animBlend, Instance* hostInstance, signed char section, bool mirror)
{
    void* animGraph = FieldAt<void*>(instance, 0xf4);
    void* animBase = FieldAt<void*>(animGraph, 0x04);
    void* proc = RawBytes(animBase) + static_cast<int>(section) * 0x5f0;

    if (section == 0) {
        void* playerData = FieldAt<void*>(instance, 0x23c);
        FieldAt<AnimBlend*>(playerData, 0x2c) = animBlend;
    }

    const uint8_t blendMirror = (FieldAt<uint8_t>(animBlend, 0x1e) >> 7) ^ static_cast<uint8_t>(mirror ? 1 : 0);
    if (blendMirror != 0) {
        FieldAt<uint8_t>(proc, 0x14e) |= 0x20u;
    } else {
        FieldAt<uint8_t>(proc, 0x14e) &= static_cast<uint8_t>(~0x20u);
    }

    if (hostInstance && hostInstance != instance) {
        Object* hostObj = FieldAt<Object*>(hostInstance, 0x94);
        Retail_AnimGraphPlayHostedBlend(animGraph, hostObj, animBlend, static_cast<int>(section), 1);
    } else {
        Retail_AnimGraphPlayBlend(animGraph, animBlend, static_cast<int>(section), 1);
    }

    const float speed = static_cast<float>(FieldAt<uint16_t>(animBlend, 0x12)) * kAnimSpeedScale;
    Retail_AnimProcSetSpeed(proc, speed);

    if (section == 1) {
        playerInvBoneSetAnimChange(instance);
    }
}

// ---------------------------------------------------------------------------
// Proc 124: 0x005a77c0 (PDB: 0x005aa090 / ?razInitCollision@@YAXPAUInstance@@@Z)
// ---------------------------------------------------------------------------
void razInitCollision(Instance* instance)
{
    const int modelIdx = static_cast<int>(FieldAt<signed char>(instance, 0xb1));
    uint8_t* hModelTable = FieldAt<uint8_t*>(instance, 0x9c);
    uint8_t* hModelEntry = hModelTable + (modelIdx << 4);
    uint8_t* hPrim = FieldAt<uint8_t*>(hModelEntry, 0x00);
    const uint32_t primCount = FieldAt<uint32_t>(hModelEntry, 0x04);

    for (uint32_t i = 0; i < primCount; ++i, hPrim += 8) {
        if (hPrim[2] == 1) {
            uint8_t* primData = FieldAt<uint8_t*>(hPrim, 0x04);
            const uint8_t primType = primData[2];
            if (primType == 9 || primType == 7) {
                hPrim[0] &= static_cast<uint8_t>(~0x01u);
                hPrim[1] |= 0x34u;
            } else {
#ifdef TRL_USE_RETAIL_GLOBALS
                using Fn = void(__cdecl*)(Instance*, void*);
                reinterpret_cast<Fn>(0x00555050u)(instance, hPrim);
#endif
            }
        }
    }

    void* objData = FieldAt<void*>(instance, 0x1c0);
    const float capsuleLen = FieldAt<float>(objData, 0x08) - 200.0f - 64.0f;

#ifdef TRL_USE_RETAIL_GLOBALS
    if (!ProxyAllocInitFlag()) {
        using InitAllocFn = void(__cdecl*)();
        reinterpret_cast<InitAllocFn>(0x005d9a00u)();
    }
    void* alloc = ProxyAllocatorPtr();
    void* vtbl = FieldAt<void*>(alloc, 0x00);
    using AllocFn = void*(__thiscall*)(void*, uint32_t, uint32_t);
    void* mem = FieldAt<AllocFn>(vtbl, 0x34)(alloc, 0x710u, 0u);
    void* proxy = nullptr;
    if (mem) {
        using CtorFn = void*(__thiscall*)(void*);
        proxy = reinterpret_cast<CtorFn>(0x0054ff00u)(mem);
    }
    FieldAt<void*>(instance, 0xf8) = proxy;
    using InitProxyFn = void(__thiscall*)(void*, Instance*, float, float, float, float, float, float, uint8_t, uint32_t);
    reinterpret_cast<InitProxyFn>(0x005514b0u)(
        proxy, instance, 100.0f, capsuleLen, 28.82383f, 5.72443f, 3.4028235e38f, 3.4028235e38f, 8u, 1u);

    cdc::Vector3 zeroOff = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    using SetOffFn = void(__thiscall*)(void*, const cdc::Vector3*);
    reinterpret_cast<SetOffFn>(0x00550270u)(proxy, &zeroOff);

    cdc::Vector3 initPos = FieldAt<cdc::Vector3>(FieldAt<void*>(instance, 0x80), 0x70);
    using SetPosFn = void(__thiscall*)(void*, const cdc::Vector3*);
    reinterpret_cast<SetPosFn>(0x005502b0u)(proxy, &initPos);

    using TeleportFn = void(__thiscall*)(void*);
    reinterpret_cast<TeleportFn>(0x00551920u)(proxy);
#else
    (void)capsuleLen;
#endif
}

// ---------------------------------------------------------------------------
// Proc 125: 0x005a7920 (PDB: 0x005aa1f0 / ?playerUpdateTargetPos@@YAX_N@Z)
// ---------------------------------------------------------------------------
void playerUpdateTargetPos(bool resetYaw)
{
    const uint32_t curState = GetCurrentPlayerStateId();
    if (curState == 0x30) {
        return;
    }

    Player* p = gPlayer;
    Instance* inst = s_playerInstance;
    SenseTarget* target = nullptr;
    const uint32_t flags = p->uCombatFlags;

    if ((flags & 0x8000u) != 0) {
        target = Retail_SenseGetBestTarget(CombatSenseManager(), 6);
    } else if ((flags & 0x01000000u) != 0) {
        target = nullptr;
    } else if (playerInvItemThrown(-1) && playerInvInUse() && (flags & 0x02000000u) == 0) {
        target = nullptr;
    } else if (curState == 0x20 || (flags & 0x10000u) != 0) {
        target = nullptr;
    } else if (p->iCurItem == 2) {
        const uint32_t senseType = (flags & 0x800u) ? 3u : 2u;
        target = Retail_SenseGetBestTarget(CombatSenseManager(), senseType);
    } else {
        const uint8_t lockMode = FieldAt<uint8_t>(p, 0x3e6);
        if (lockMode == 0) {
            if (FieldAt<uint8_t>(p, 0x490) != 0) {
                target = reinterpret_cast<SenseTarget*>(RawBytes(p) + 0x480);
            }
            if (!target) {
                target = Retail_SenseGetBestTarget(CombatSenseManager(), 1);
                if (!target) {
                    target = Retail_SenseGetBestTarget(CombatSenseManager(), 0);
                }
            }
        } else {
            if (FieldAt<float>(p, 0x6fc) >= 0.0f) {
                target = reinterpret_cast<SenseTarget*>(RawBytes(p) + 0x480);
            } else if ((flags & 0x20u) != 0) {
                target = Retail_SenseGetBestTarget(CombatSenseManager(), 1);
            } else if ((flags & 0x40000u) != 0) {
                SenseTarget** lockPtr = FieldAt<SenseTarget**>(p, 0x4c0);
                target = lockPtr ? *lockPtr : nullptr;
            } else if ((flags & 0x02000000u) != 0 || (lockMode == 3 && (flags & 0x03000000u) == 0)) {
                target = Retail_SenseGetBestTarget(CombatSenseManager(), 0);
            }
        }
    }

    p = gPlayer;
    if ((p->uCombatFlags & 0x01000000u) != 0) {
        FieldAt<float>(p, 0x784) = CameraYawGlobal() + kPi;
    } else if (resetYaw) {
        FieldAt<float>(p, 0x784) = FieldAt<float>(inst, 0x38);
    }

    p = gPlayer;
    cdc::Vector3 targetPos = FieldAt<cdc::Vector3>(p, 0x760);

    if (GetCurrentPlayerStateId() == 0x20 ||
        (FieldAt<uint8_t>(p, 0x3e6) == 0 && (p->uCombatFlags & 0x01000000u) != 0)) {
        cdc::Vector3 rayDir = MakeVec3(
            CameraAimEndGlobal().x - CameraAimStartGlobal().x,
            CameraAimEndGlobal().y - CameraAimStartGlobal().y,
            CameraAimEndGlobal().z - CameraAimStartGlobal().z);
        Vec3Normalize3(rayDir);

        const float maxDist = FieldAt<float>(playerData, 0x814);
        const cdc::Vector3 aimStart = CameraAimStartGlobal();
        const cdc::Vector3 scaledDir = MakeVec3(rayDir.x * maxDist, rayDir.y * maxDist, rayDir.z * maxDist);
        const cdc::Vector3 aimEnd = MakeVec3(aimStart.x + scaledDir.x, aimStart.y + scaledDir.y, aimStart.z + scaledDir.z);

        alignas(16) uint8_t traceBuf[0x60]{};
        FieldAt<cdc::Vector3>(traceBuf, 0x30) = aimStart;
        FieldAt<cdc::Vector3>(traceBuf, 0x40) = aimEnd;
        FieldAt<uint32_t>(traceBuf, 0x50) = 0x0fu;
        FieldAt<Instance*>(traceBuf, 0x54) = inst;

        Retail_PhysicsLineTrace(5507.189f, traceBuf, inst);
        FieldAt<Instance*>(gPlayer, 0x4c4) = nullptr;

        Instance* hitInst = FieldAt<Instance*>(traceBuf, 0x1c);
        if (hitInst) {
            const cdc::Vector3 hitPos = FieldAt<cdc::Vector3>(traceBuf, 0x40);
            cdc::Vector3 delta = MakeVec3(hitPos.x - aimStart.x, hitPos.y - aimStart.y, hitPos.z - aimStart.z);
            const float minDist = FieldAt<float>(playerData, 0x810);
            if (Vec3LengthSq(delta) < minDist * minDist) {
                Vec3Normalize3(delta);
                delta.x *= minDist;
                delta.y *= minDist;
                delta.z *= minDist;
                targetPos = MakeVec3(aimStart.x + delta.x, aimStart.y + delta.y, aimStart.z + delta.z);
            } else {
                targetPos = hitPos;
            }
            FieldAt<float>(gPlayer, 0x4c8) = Vec3Length(delta);
            const uint32_t hitType = FieldAt<uint32_t>(traceBuf, 0x10);
            if (hitType == 1 || hitType == 5 || hitType == 10) {
                FieldAt<Instance*>(gPlayer, 0x4c4) = hitInst;
            }
        } else {
            targetPos = aimEnd;
            FieldAt<float>(gPlayer, 0x4c8) = FieldAt<float>(playerData, 0x814);
        }
    } else if (target) {
        if (Retail_SenseTargetIsValid(target)) {
            Retail_SenseTargetGetPos(&targetPos, target);
        } else {
            targetPos = FieldAt<cdc::Vector3>(gPlayer, 0x760);
        }
        if (FieldAt<uint8_t>(gPlayer, 0x781) != 0) {
            const cdc::Vector3* instPos = reinterpret_cast<const cdc::Vector3*>(RawBytes(inst) + 0x10);
            FieldAt<float>(gPlayer, 0x784) = Retail_CalcAngleToPoint(instPos, &targetPos);
        }
    } else {
        if ((p->uCombatFlags & 0x10000u) != 0) {
            return;
        }
        if ((p->uCombatFlags & 0x800u) != 0) {
            const float dist = std::sqrt(0.5f) * 10000.0f;
            cdc::Vector3 dir{};
            Retail_DirectionFromZRot(&dir, FieldAt<float>(inst, 0x38));
            dir.x *= dist;
            dir.y *= dist;
            dir.z = dir.z * dist + dist;
            const cdc::Vector3 instPos = FieldAt<cdc::Vector3>(inst, 0x10);
            targetPos = MakeVec3(instPos.x + dir.x, instPos.y + dir.y, instPos.z + dir.z + GetHeightBias());
        } else {
            const float yaw = ((p->uCombatFlags & 0x01000000u) != 0 || FieldAt<uint8_t>(p, 0x781) != 0)
                ? FieldAt<float>(p, 0x784)
                : FieldAt<float>(inst, 0x38);
            cdc::Vector3 dir{};
            Retail_DirectionFromZRot(&dir, yaw);
            dir.x *= 10000.0f;
            dir.y *= 10000.0f;
            dir.z *= 10000.0f;
            const cdc::Vector3 instPos = FieldAt<cdc::Vector3>(inst, 0x10);
            targetPos = MakeVec3(instPos.x + dir.x, instPos.y + dir.y, instPos.z + dir.z + GetHeightBias());
        }
    }

    FieldAt<cdc::Vector3>(gPlayer, 0x760) = targetPos;
}

// ---------------------------------------------------------------------------
// Proc 126: 0x005a7ee0 (PDB: 0x005aa7b0 / ?RAZIEL_DebugHurtRaziel@@YAXXZ)
// ---------------------------------------------------------------------------
void RAZIEL_DebugHurtRaziel()
{
    Instance* inst = s_playerInstance;
    void* objData = FieldAt<void*>(inst, 0x1c0);
    const int dmg = static_cast<int>(FieldAt<float>(objData, 0xa4) * 0.25f);
    Retail_PlayerDamage(static_cast<float>(dmg), 0, 0);

    inst = s_playerInstance;
    objData = FieldAt<void*>(inst, 0x1c0);
    const short hitAnim = FieldAt<short>(objData, 0x8aa);
    const cdc::Vector3& pos = FieldAt<cdc::Vector3>(inst, 0x10);
    PLAYER_PlayHitReaction(inst, pos, hitAnim);
}

// ---------------------------------------------------------------------------
// Proc 127: 0x005a7f40 (PDB: 0x005aa810 / ?razInitIdle@@YAXPAUIdle@@@Z)
// ---------------------------------------------------------------------------
void razInitIdle(Idle* idle)
{
    Player* p = gPlayer;
    Idle* prevIdle = FieldAt<Idle*>(p, 0x5d8);
    int interpFrames = prevIdle ? static_cast<int>(FieldAt<int16_t>(prevIdle, 0x20)) : -1;

    Instance* inst = s_playerInstance;
    AnimBlend* blend = FieldAt<AnimBlend*>(idle, 0x00);
    razSwitchVAnim(inst, blend, -1, interpFrames, -1, -1, 0, false);

    void* animBase = FieldAt<void*>(FieldAt<void*>(inst, 0xf4), 0x04);
    Retail_AnimProcSetAnimId(animBase, -1);

    PLAYER_SetProxyShape(FieldAt<ProxyShape*>(idle, 0x04));

    if (FieldAt<uint8_t>(blend, 0x14) == 2) {
        Retail_SetIdleDurationTimer(FieldAt<float>(idle, 0x18));
    }

    p = gPlayer;
    FieldAt<Idle*>(p, 0x5d8) = idle;
    FieldAt<Idle*>(p, 0x5d4) = idle;
    FieldAt<float>(p, 0x5dc) = FieldAt<float>(p, 0x5d0);
}

// ---------------------------------------------------------------------------
// Proc 128: 0x005a8080 (PDB: 0x005aa950 / ?razDefaultIdle@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
void razDefaultIdle()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005a8080u)();
#else
    void* tune = playerData;
    if (!tune) {
        return;
    }
    Idle* idleList = FieldAt<Idle*>(tune, 0x64);
    if (idleList && FieldAt<Idle*>(gPlayer, 0x5d4) != idleList) {
        razInitIdle(idleList);
    }
#endif
}

// ---------------------------------------------------------------------------
// Proc 129: 0x005a80b0 (PDB: 0x005aa980 / ?razProcessIdle@@YAXXZ)
// ---------------------------------------------------------------------------
void razProcessIdle()
{
    if ((GlobalDebugFlags() & 0x8000u) != 0) {
        return;
    }

    Player* p = gPlayer;
    Instance* inst = s_playerInstance;
    void* objData = FieldAt<void*>(inst, 0x1c0);

    if ((FieldAt<uint8_t>(p, 0xf0) & 0x08u) != 0) {
        Idle* overrideIdle = FieldAt<Idle*>(objData, 0xbd4);
        if (overrideIdle && FieldAt<Idle*>(p, 0x5d4) != overrideIdle) {
            razInitIdle(overrideIdle);
        }
        return;
    }

    const cdc::Vector3& instPos = FieldAt<cdc::Vector3>(inst, 0x10);
    const cdc::Vector3& camPos = CameraPosGlobal();
    const cdc::Vector3 diff = MakeVec3(camPos.x - instPos.x, camPos.y - instPos.y, camPos.z - instPos.z);
    const float maxCamDist = FieldAt<float>(objData, 0xbd8);
    if (Vec3LengthSq(diff) < maxCamDist * maxCamDist) {
        razDefaultIdle();
        return;
    }

    Idle* curIdle = FieldAt<Idle*>(p, 0x5d4);
    if (curIdle) {
        FieldAt<float>(p, 0x5d0) += FrameDeltaTime();
        if (FieldAt<float>(gPlayer, 0x5d0) - FieldAt<float>(gPlayer, 0x5dc) <= FieldAt<float>(curIdle, 0x18)) {
            return;
        }
    }

    Idle* idleTable = FieldAt<Idle*>(playerData, 0x64);
    const uint32_t idleCount = FieldAt<uint32_t>(playerData, 0x68);
    if (idleCount == 0 || !idleTable) {
        return;
    }

    uint32_t idx = Retail_RNGNext() % idleCount;
    for (uint32_t tried = 0; tried < idleCount; ++tried) {
        Idle* cand = &idleTable[idx];
        if (razIsIdleValid(cand)) {
            razInitIdle(cand);
            return;
        }
        idx = (idx + 1) % idleCount;
    }
}

// ---------------------------------------------------------------------------
// Proc 130: 0x005a8210 (PDB: 0x005aab10 / ?PLAYER_TestVerticalSpace@@YAMABVVector3@cdc@@MM@Z)
// ---------------------------------------------------------------------------
float PLAYER_TestVerticalSpace(const cdc::Vector3& pos, float testDist, float zOffset)
{
    cdc::Vector3 start = pos;
    cdc::Vector3 end = pos;
    start.z += zOffset;
    end.z += testDist;

    alignas(16) uint8_t resultBuf[0x40]{};
    FieldAt<uint32_t>(resultBuf, 0x00) = 0x3fu;
    Retail_PhysicsCollideSphereRay(0x002c19e7u, &start, &end, resultBuf, s_playerInstance);

    if (FieldAt<int32_t>(resultBuf, 0x10) > 0) {
        return FieldAt<float>(resultBuf, 0x14) - pos.z;
    }
    return testDist;
}

// ---------------------------------------------------------------------------
// Proc 131: 0x005a82c0 (PDB: 0x005aabc0 / ?playerOkToStand@@YA_NPAUInstance@@@Z)
// ---------------------------------------------------------------------------
bool playerOkToStand(Instance* instance)
{
    const float standHeight = FieldAt<float>(playerData, 0x08);
    const float space = PLAYER_TestVerticalSpace(FieldAt<cdc::Vector3>(instance, 0x10), standHeight, standHeight * 0.1f);
    return space == FieldAt<float>(playerData, 0x08);
}

// ---------------------------------------------------------------------------
// Proc 132: 0x005a8310 (PDB: 0x005aac10 / ?playerInvProcessAimBlend@@YAXPAUInstance@@_N@Z)
// ---------------------------------------------------------------------------
void playerInvProcessAimBlend(Instance* instance, bool ignoreCamera)
{
    void* animBase = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    uint8_t* proc1 = RawBytes(animBase) + 0x5f0;
    if (!proc1) {
        return;
    }

    Player* p = gPlayer;
    const signed char slot = static_cast<signed char>(p->iCurItem);
    if (slot == -1) {
        return;
    }
    const uint32_t invState = FieldAt<uint32_t>(p, 0x38);
    if (invState == 0 || invState == 0x0b) {
        return;
    }
    Instance* itemInst = InvItems(p)[slot].pInst;
    if (!itemInst) {
        return;
    }

    void* itemProp = reinterpret_cast<void*>(Retail_InstanceQuery(itemInst, 0x2fu));
    const uint8_t blendType = FieldAt<uint8_t>(proc1, 0x153);
    if (blendType == 0) {
        return;
    }

    cdc::Vector3 origin = FieldAt<cdc::Vector3>(instance, 0x10);
    origin.z += GetHeightBias();

    const cdc::Vector3& targetPos = FieldAt<cdc::Vector3>(gPlayer, 0x760);
    cdc::Vector3 toTarget = MakeVec3(targetPos.x - origin.x, targetPos.y - origin.y, targetPos.z - origin.z);

    float paramU = 0.5f;
    float paramV = 0.5f;

    cdc::Euler camEuler{};
    if (!ignoreCamera && CameraCtrlGlobalPtr()) {
        camEuler = FieldAt<cdc::Euler>(CameraCtrlGlobalPtr(), 0x40);
    }
    camEuler.z = 0.0f;

    cdc::Matrix camMat = MatrixFromEuler(camEuler);
    const cdc::Euler& instEuler = FieldAt<cdc::Euler>(instance, 0x30);
    cdc::Matrix instMat = MatrixFromEuler(instEuler);

    cdc::Quat qInst = QuatFromMatrix(instMat);
    cdc::Quat qCam = QuatFromMatrix(camMat);
    cdc::Quat qCombined = QuatMul(qInst, qCam);
    cdc::Quat qInv = QuatConjugate(qCombined);

    cdc::Vector3 localDir = QuatRotateVec(qInv, toTarget);

    const float rawYaw = WrapAnglePi(std::atan2(-localDir.x, -localDir.y) - kHalfPi);
    float yawLimit = 0.0f;
    float clampedYaw = 0.0f;
    if (rawYaw > 0.0f) {
        const float propMax = FieldAt<float>(itemProp, 0x28);
        yawLimit = ((propMax > 0.0f) ? propMax : FieldAt<float>(playerData, 0x350)) * kDegToRad;
        clampedYaw = ClampFloat(rawYaw, 0.0f, yawLimit);
    } else {
        const float propMin = FieldAt<float>(itemProp, 0x2c);
        yawLimit = ((propMin > 0.0f) ? propMin : FieldAt<float>(playerData, 0x354)) * kDegToRad;
        clampedYaw = ClampFloat(rawYaw, -yawLimit, 0.0f);
    }

    const float horizLen = Vec3Length2D(localDir);
    const float rawPitch = -std::atan2(localDir.z, horizLen);
    const float propPitch = FieldAt<float>(itemProp, 0x30);
    const float pitchLimit = ((propPitch > 0.0f) ? propPitch : FieldAt<float>(playerData, 0x358)) * kDegToRad;
    const float clampedPitch = ClampFloat(rawPitch, -pitchLimit, pitchLimit);

    if (blendType == 6) {
        if (GetCurrentPlayerTopStateId() == 0x2c) {
            paramU = clampedPitch / pitchLimit;
        } else {
            paramU = -(clampedYaw / yawLimit);
        }
    } else if (blendType == 5 || blendType == 8 || blendType == 0x0b) {
        paramU = -(clampedYaw / yawLimit);
        paramV = (clampedPitch + pitchLimit) / (pitchLimit * 2.0f);
    }

    FieldAt<float>(proc1, 0x130) = paramU;
    FieldAt<float>(proc1, 0x134) = paramV;
}

// ---------------------------------------------------------------------------
// Proc 133: 0x005a8640 (PDB: 0x005aaf40 / ?playerInvGetThrowData@@YAXPAUInstance@@AAVVector3@cdc@@AAMPAUSenseTarget@@@Z)
// ---------------------------------------------------------------------------
void playerInvGetThrowData(Instance* instance, cdc::Vector3& outTargetPos, float& outThrowSpeed, SenseTarget* target)
{
    float frac = 0.0f;
    void* tune = playerData;

    if (target) {
        cdc::Vector3 targetWorld{};
        Retail_SenseTargetGetPos(&targetWorld, target);
        const cdc::Vector3& instPos = FieldAt<cdc::Vector3>(instance, 0x10);
        const cdc::Vector3 delta = MakeVec3(targetWorld.x - instPos.x, targetWorld.y - instPos.y, targetWorld.z - instPos.z);
        const float dist2D = Vec3Length2D(delta);
        const float minDist = FieldAt<float>(tune, 0x7a0);
        const float maxDist = FieldAt<float>(tune, 0x7a4);

        if (dist2D <= minDist) {
            frac = 0.0f;
            const float scale = minDist / dist2D;
            outTargetPos = MakeVec3(instPos.x + delta.x * scale, instPos.y + delta.y * scale, instPos.z + delta.z * scale);
        } else if (dist2D > maxDist) {
            frac = 1.0f;
            const float scale = maxDist / dist2D;
            outTargetPos = MakeVec3(instPos.x + delta.x * scale, instPos.y + delta.y * scale, instPos.z + delta.z * scale);
        } else {
            frac = (dist2D - minDist) / (maxDist - minDist);
            outTargetPos = targetWorld;
        }
    } else {
        Player* p = gPlayer;
        const float maxCharge = (p->iCurItem == 8) ? FieldAt<float>(tune, 0x79c) : FieldAt<float>(tune, 0x798);
        frac = 1.0f + (FieldAt<float>(p, 0x708) + 1.0f) / maxCharge;
        if (frac > 1.0f) {
            frac = 1.0f;
        } else if (frac < 0.0f) {
            frac = 0.0f;
        }

        const cdc::Vector3& aimPos = FieldAt<cdc::Vector3>(p, 0x760);
        const cdc::Vector3& instPos = FieldAt<cdc::Vector3>(instance, 0x10);
        cdc::Vector3 dir = MakeVec3(aimPos.x - instPos.x, aimPos.y - instPos.y, 0.0f);
        Vec3Normalize3(dir);

        const float minDist = FieldAt<float>(tune, 0x7a0);
        const float maxDist = FieldAt<float>(tune, 0x7a4);
        const float throwDist = minDist + (maxDist - minDist) * frac;
        outTargetPos = MakeVec3(instPos.x + dir.x * throwDist, instPos.y + dir.y * throwDist, instPos.z + dir.z * throwDist);
    }

    const float minSpeed = FieldAt<float>(playerData, 0x7a8);
    const float maxSpeed = FieldAt<float>(playerData, 0x7ac);
    outThrowSpeed = minSpeed + (maxSpeed - minSpeed) * frac;
}

// ---------------------------------------------------------------------------
// Proc 134: 0x005a8840 (PDB: 0x005ab140 / ?playerGetTarget@@YAPAUSenseTarget@@XZ)
// ---------------------------------------------------------------------------
SenseTarget* playerGetTarget()
{
    void* pd = FieldAt<void*>(s_playerInstance, 0x23c);
    void* smNode = FieldAt<void*>(pd, 0x04);
    if (FieldAt<uint32_t>(smNode, 0x04) == 0x30) {
        return nullptr;
    }
    void* subState = FieldAt<void*>(smNode, 0x10);
    if (FieldAt<uint32_t>(subState, 0x04) == 0x20) {
        return nullptr;
    }

    Player* p = gPlayer;
    const uint32_t flags = p->uCombatFlags;
    if ((flags & 0x10000u) != 0) {
        return nullptr;
    }

    const signed char slot = static_cast<signed char>(p->iCurItem);
    if (slot == 2) {
        return Retail_SenseGetBestTarget(CombatSenseManager(), (flags & 0x800u) ? 3u : 2u);
    }

    if (slot != -1) {
        Instance* item = InvItems(p)[slot].pInst;
        if (item && Retail_InstanceQuery(item, 0x30u) == 0) {
            if (!playerInvItemThrown(-1)) {
                return nullptr;
            }
        }
    }

    p = gPlayer;
    const uint32_t curFlags = p->uCombatFlags;
    if ((curFlags & 0x8000u) != 0) {
        return Retail_SenseGetBestTarget(CombatSenseManager(), 6);
    }

    const uint8_t lockMode = FieldAt<uint8_t>(p, 0x3e6);
    if (lockMode == 0) {
        if (FieldAt<uint8_t>(p, 0x490) != 0) {
            return reinterpret_cast<SenseTarget*>(RawBytes(p) + 0x480);
        }
        SenseTarget* t = Retail_SenseGetBestTarget(CombatSenseManager(), 1);
        if (t) {
            return t;
        }
        return Retail_SenseGetBestTarget(CombatSenseManager(), 0);
    }

    if ((curFlags & 0x20u) != 0) {
        return Retail_SenseGetBestTarget(CombatSenseManager(), 1);
    }
    if ((curFlags & 0x40000u) != 0) {
        SenseTarget** lockPtr = FieldAt<SenseTarget**>(p, 0x4c0);
        return lockPtr ? *lockPtr : nullptr;
    }
    if (FieldAt<float>(p, 0x6fc) >= 0.0f) {
        return reinterpret_cast<SenseTarget*>(RawBytes(p) + 0x480);
    }
    return Retail_SenseGetBestTarget(CombatSenseManager(), 0);
}

// ---------------------------------------------------------------------------
// Proc 135: 0x005a8990 (PDB: 0x005ab290 / ?playerGetVictim@@YAPAUInstance@@XZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
Instance* playerGetVictim()
{
    SenseTarget* target = playerGetTarget();
    if (!target) {
        return nullptr;
    }
    return Retail_ResolveInstanceRef(RawBytes(target) + 0x04);
}

// ---------------------------------------------------------------------------
// Proc 136: 0x005a89b0 (PDB: 0x005ab2b0 / ?playerInvUseItem@@YA_NXZ)
// ---------------------------------------------------------------------------
bool playerInvUseItem()
{
    Player* p = gPlayer;
    const uint32_t flags = p->uCombatFlags;
    if ((flags & 0x40u) != 0) {
        return false;
    }
    const signed char slot = static_cast<signed char>(p->iCurItem);
    if (slot == -1) {
        return false;
    }

    Instance* playerInst = s_playerInstance;
    SInvItem& invSlot = InvItems(p)[slot];
    Instance* itemInst = ((flags & 0x80u) != 0) ? invSlot.pInstLH : invSlot.pInst;
    if (!itemInst) {
        return false;
    }

    void* itemProp = reinterpret_cast<void*>(Retail_InstanceQuery(itemInst, 0x2fu));
    void* weapProp = reinterpret_cast<void*>(Retail_InstanceQuery(itemInst, 0x30u));
    if (!itemProp) {
        return false;
    }

    SenseTarget* target = playerGetTarget();
    Instance* targetInst = nullptr;
    if (target) {
        targetInst = Retail_ResolveInstanceRef(RawBytes(target) + 0x04);
        if (targetInst && (FieldAt<uint32_t>(targetInst, 0xa4) & 0x00400000u) == 0) {
            Retail_InstancePost(targetInst, 0x01000060u, 0);
        }
    }

    cdc::Vector3 aimPos{};
    float throwSpeed = 0.0f;

    if (playerInvItemThrown(-1)) {
        SenseTarget* throwTarget = ((gPlayer->uCombatFlags & 0x00200000u) != 0) ? target : nullptr;
        playerInvGetThrowData(playerInst, aimPos, throwSpeed, throwTarget);
        FieldAt<float>(gPlayer, 0x708) = 0.0f;
    } else if (target) {
        if (gPlayer->iCurItem == 1 && FieldAt<uint8_t>(gPlayer, 0x3e4) == 2) {
            uint16_t arcParam = 0;
            const signed char wSlot = static_cast<signed char>(gPlayer->iCurWeapon);
            if (wSlot != -1) {
                Instance* wInst = InvItems(gPlayer)[wSlot].pInst;
                void* wObjData = FieldAt<void*>(wInst, 0x1c0);
                if (wObjData) {
                    arcParam = FieldAt<uint16_t>(wObjData, 0x26);
                }
            }
            Retail_CalcExcaliburArcTarget(&aimPos, s_playerInstance, target, arcParam, 6);
        } else {
            void* reticle = FieldAt<void*>(gPlayer, 0x538);
            if ((FieldAt<uint8_t>(reticle, 0x24) & 0x20u) != 0) {
                const int nodeIdx = static_cast<int>(Retail_InstanceQuery(targetInst, 0x14bu));
                if (nodeIdx > -1) {
                    uint8_t* matrices = FieldAt<uint8_t*>(targetInst, 0x80);
                    aimPos = FieldAt<cdc::Vector3>(matrices + (nodeIdx << 6), 0x30);
                } else {
                    cdc::Matrix nodeMat{};
                    Retail_GetInstanceSubNodePos(targetInst, -nodeIdx, &nodeMat, 0);
                    aimPos = MakeVec3(nodeMat.col3.x, nodeMat.col3.y, nodeMat.col3.z, nodeMat.col3.w);
                }
            } else {
                Retail_SenseTargetGetPos(&aimPos, target);
            }
        }
    } else {
        aimPos = FieldAt<cdc::Vector3>(gPlayer, 0x760);
    }

    // Build evWeaponFireData packet on stack (0x40 bytes)
    alignas(16) uint8_t fireMsg[0x40]{};
    fireMsg[0x00] = 1;
    fireMsg[0x01] = 0;
    fireMsg[0x02] = 0;
    FieldAt<cdc::Vector3>(fireMsg, 0x10) = aimPos;
    FieldAt<float>(fireMsg, 0x24) = throwSpeed;
    FieldAt<int16_t>(fireMsg, 0x3a) = -1;
    FieldAt<int16_t>(fireMsg, 0x3c) = -1;

    if (weapProp) {
        void* reticle = FieldAt<void*>(gPlayer, 0x538);
        FieldAt<float>(fireMsg, 0x20) = Retail_CombatReticleGetSpread(reticle);
        Retail_CombatReticleGetSpreadOffset(
            reticle,
            reinterpret_cast<float*>(fireMsg + 0x28),
            reinterpret_cast<float*>(fireMsg + 0x2c),
            fireMsg + 0x02);
        Retail_CombatReticleOnFire(reticle, FieldAt<float>(weapProp, 0x6c));
        if ((FieldAt<uint8_t>(reticle, 0x24) & 0x20u) != 0) {
            fireMsg[0x01] = 1;
        }
    } else {
        FieldAt<float>(fireMsg, 0x20) = 0.0f;
        FieldAt<float>(fireMsg, 0x28) = 0.0f;
        FieldAt<float>(fireMsg, 0x2c) = 0.0f;
    }

    FieldAt<float>(fireMsg, 0x30) = -1.0f;
    if (FieldAt<uint8_t>(itemProp, 0x45) == 2 && targetInst && FieldAt<void*>(gPlayer, 0x530) == nullptr) {
        FieldAt<Instance*>(fireMsg, 0x34) = targetInst;
        FieldAt<int16_t>(fireMsg, 0x38) = FieldAt<int16_t>(target, 0x0c);
    } else {
        FieldAt<Instance*>(fireMsg, 0x34) = nullptr;
        FieldAt<int16_t>(fireMsg, 0x38) = -1;
    }

    if ((gPlayer->uCombatFlags & 0x20000000u) != 0) {
        if (Retail_InstanceQuery(itemInst, 0x4au) == 0 && weapProp) {
            const signed char ammoType = FieldAt<signed char>(weapProp, 0x18);
            if (ammoType > -1) {
                uint16_t* ammoBank = reinterpret_cast<uint16_t*>(RawBytes(gPlayer) + 0x444);
                if (ammoBank[ammoType] > 0) {
                    --ammoBank[ammoType];
                }
            }
        }
    }

    FieldAt<uint32_t>(gPlayer, 0xb2c) |= 0x20000000u;
    Retail_InstancePost(itemInst, 0x00800120u, reinterpret_cast<uintptr_t>(fireMsg));

    if (weapProp) {
        playerInvUpdateUIWeaponAmmo();
    } else if (gPlayer->iCurItem == 2) {
        const uintptr_t grappleObj = Retail_InstanceQuery(itemInst, 0x32u);
        Retail_SetInstanceRef(RawBytes(gPlayer) + 0x7c0, grappleObj);
    }

    gPlayer->uCombatFlags |= 0x40u;
    return true;
}

// ---------------------------------------------------------------------------
// Proc 137: 0x005a8d80 (PDB: 0x005ab680 / ?turnTowards@@YAXPAUInstance@@MM@Z)
// ---------------------------------------------------------------------------
void turnTowards(Instance* instance, float targetYaw, float maxDelta)
{
    float diff = Retail_AngleDiff(FieldAt<float>(instance, 0x38), targetYaw);
    if (std::fabs(diff) > maxDelta) {
        diff = (diff < 0.0f) ? -maxDelta : maxDelta;
    }
    float newYaw = FieldAt<float>(instance, 0x38) + diff;
    const float turns = newYaw * kInvTwoPi;
    newYaw = (turns - std::floor(turns)) * kTwoPi;
    FieldAt<float>(instance, 0x38) = newYaw;
}

// ---------------------------------------------------------------------------
// Proc 138: 0x005a8e00 (PDB: 0x005ab700 / ?playerFindTargetPosition@@YAXPAVVector3@cdc@@PA_N1ABV12@@Z)
// ---------------------------------------------------------------------------
void playerFindTargetPosition(cdc::Vector3* outScreenPos, bool* outInFront, bool* outOnScreen, const cdc::Vector3& worldPos)
{
    void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
    void* reticleTune = FieldAt<void*>(objData, 0x98);

    *outInFront = true;
    *outOnScreen = true;

    const cdc::Vector3 viewPos = MatrixMulVec3x4(CameraViewMatGlobal(), worldPos);
    if (viewPos.z > 16.0f) {
        Retail_TransSetViewMatrix(&CameraViewMatGlobal());
        Retail_TransProjectWorldToScreen(&worldPos, outScreenPos);
        outScreenPos->x -= 256.0f;
        outScreenPos->y -= 224.0f;

        const float maxX = static_cast<float>(256 - FieldAt<int16_t>(reticleTune, 0x02));
        const float maxY = static_cast<float>(224 - FieldAt<int16_t>(reticleTune, 0x04));

        if (std::fabs(outScreenPos->x) <= maxX && std::fabs(outScreenPos->y) <= maxY) {
            return;
        }

        *outOnScreen = false;
        const float absX = std::fabs(outScreenPos->x);
        const float absY = std::fabs(outScreenPos->y);
        float clampedX = 0.0f;
        float clampedY = 0.0f;
        if (absY * maxX >= absX * maxY) {
            clampedX = (absX / absY) * maxY;
            clampedY = maxY;
        } else {
            clampedX = maxX;
            clampedY = (absY / absX) * maxX;
        }
        outScreenPos->x = (outScreenPos->x < 0.0f) ? -clampedX : clampedX;
        outScreenPos->y = (outScreenPos->y < 0.0f) ? -clampedY : clampedY;
        outScreenPos->z = static_cast<float>(1000 - FieldAt<int16_t>(reticleTune, 0x00)) * 0.01f * CameraAspectGlobal();
        return;
    }

    *outInFront = false;
    *outOnScreen = false;
    const float borderX = static_cast<float>(FieldAt<int16_t>(reticleTune, 0x02));
    outScreenPos->x = (viewPos.x > 0.0f) ? (256.0f - borderX) : (borderX - 256.0f);

    const float angleNorm = std::atan2(viewPos.y, std::fabs(viewPos.x)) * kInvTwoPi;
    const float maxY = static_cast<float>(224 - FieldAt<int16_t>(reticleTune, 0x04));
    outScreenPos->y = angleNorm * maxY * 4.0f;
    outScreenPos->z = static_cast<float>(1000 - FieldAt<int16_t>(reticleTune, 0x00)) * 0.01f * CameraAspectGlobal();
}

// ---------------------------------------------------------------------------
// Proc 139: 0x005a90e0 (PDB: 0x005ab9e0 / ?playerDrawSpriteWorld@@YAXIPAUSenseTarget@@@Z)
// ---------------------------------------------------------------------------
void playerDrawSpriteWorld(unsigned int spriteType, SenseTarget* target)
{
    void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
    void* reticleTune = FieldAt<void*>(objData, 0x98);

    cdc::Vector3 worldPos{};
    if (target) {
        Retail_SenseTargetGetPos(&worldPos, target);
    } else {
        worldPos = FieldAt<cdc::Vector3>(gPlayer, 0x760);
    }

    cdc::Vector3 screenPos{};
    bool inFront = false;
    bool onScreen = false;
    playerFindTargetPosition(&screenPos, &inFront, &onScreen, worldPos);

    uint32_t iconIdx = 0x24;
    switch (spriteType) {
    case 1: {
        if (!onScreen) {
            return;
        }
        Player* p = gPlayer;
        const int isAlt = (FieldAt<int32_t>(p, 0xd04) != 0) ? 1 : 0;
        iconIdx = static_cast<uint32_t>(0x10 + isAlt * 2);

        const signed char wSlot = static_cast<signed char>(p->iCurWeapon);
        Instance* weap = InvItems(p)[wSlot].pInst;
        void* weapObjData = FieldAt<void*>(weap, 0x1c0);
        const float range = FieldAt<float>(weapObjData, 0xc4);
        if (range > 0.0f) {
            const cdc::Vector3& instPos = FieldAt<cdc::Vector3>(s_playerInstance, 0x10);
            const cdc::Vector3 diff = MakeVec3(worldPos.x - instPos.x, worldPos.y - instPos.y, worldPos.z - instPos.z);
            if (Vec3LengthSq(diff) <= range * range) {
                iconIdx = static_cast<uint32_t>(0x11 + isAlt * 2);
            }
        }
        if (isAlt == 0) {
            const uint32_t pFlags = FieldAt<uint32_t>(p, 0x200);
            if ((pFlags & 0x00c00000u) != 0) {
                iconIdx = 0x11;
            } else if ((pFlags & 0x20u) != 0) {
                void* pData = FieldAt<void*>(p, 0x1fc);
                Instance* interactInst = FieldAt<Instance*>(pData, 0x210);
                if (playerCanHaveItem(interactInst, false)) {
                    iconIdx = 0x11;
                }
            }
        }
        break;
    }
    case 2:
        return;
    case 3: {
        if (onScreen) {
            if (ReticleOffscreenTimer() <= 0.0f) {
                return;
            }
            iconIdx = 0x14;
        } else {
            if (inFront && std::fabs(screenPos.x) * 224.0f < std::fabs(screenPos.y) * 256.0f) {
                iconIdx = (screenPos.y >= 0.0f) ? 0x17u : 0x18u;
            } else {
                iconIdx = (screenPos.x >= 0.0f) ? 0x15u : 0x16u;
            }
            ReticleOffscreenTimer() = static_cast<float>(FieldAt<uint16_t>(reticleTune, 0x0c));
        }
        break;
    }
    case 4: {
        Instance* aimInst = FieldAt<Instance*>(gPlayer, 0x4c4);
        iconIdx = 0x19;
        if (aimInst) {
            void* sm = CombatSenseManager();
            if (Retail_SenseCheckInstanceType(sm, aimInst, 0) ||
                Retail_SenseCheckInstanceType(sm, aimInst, 1) ||
                Retail_SenseCheckInstanceType(sm, aimInst, 6) ||
                Retail_SenseCheckInstanceType(sm, aimInst, 7)) {
                iconIdx = 0x1a;
                if (static_cast<signed char>(gPlayer->iCurWeapon) != -1 &&
                    GetWeaponLongRangeDist() >= FieldAt<float>(gPlayer, 0x4c8)) {
                    iconIdx = 0x1b;
                }
            } else if (Retail_SenseCheckInstanceType(sm, aimInst, 2) ||
                       Retail_SenseCheckInstanceType(sm, aimInst, 3)) {
                iconIdx = 0x1c;
            }
        }
        break;
    }
    case 5: {
        iconIdx = 0x1d;
        void* pData = FieldAt<void*>(gPlayer, 0x1fc);
        Instance* grappleInst = FieldAt<Instance*>(pData, 0x8d0);
        if (grappleInst) {
            void* gObjData = FieldAt<void*>(grappleInst, 0x1c0);
            if (FieldAt<uint8_t>(gObjData, 0x125) == 2) {
                iconIdx = (Retail_SenseGetBestTarget(CombatSenseManager(), 5) != nullptr) ? 0x1fu : 0x1eu;
            }
        }
        break;
    }
    default:
        return;
    }

    if (iconIdx < 0x24) {
        playerDrawSpriteScreen(screenPos, iconIdx, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f);
    }
}

// ---------------------------------------------------------------------------
// Proc 140: 0x005a94a0 (PDB: 0x005abda0 / ?playerDrawCombatReticle@@YAXABVVector3@cdc@@_N1MM@Z)
// ---------------------------------------------------------------------------
void playerDrawCombatReticle(const cdc::Vector3& worldPos, bool locked, bool inRange, float lockAlpha, float reticleScale)
{
    void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
    void* reticleTune = FieldAt<void*>(objData, 0x98);

    cdc::Vector3 screenPos{};
    bool inFront = false;
    bool onScreen = false;
    playerFindTargetPosition(&screenPos, &inFront, &onScreen, worldPos);

    if (!onScreen) {
        uint32_t arrowIdx = 0;
        if (inFront && std::fabs(screenPos.x) * 224.0f < std::fabs(screenPos.y) * 256.0f) {
            if (inRange) {
                arrowIdx = (screenPos.y < 0.0f) ? 7u : 6u;
            } else {
                arrowIdx = (screenPos.y < 0.0f) ? 11u : 10u;
            }
        } else {
            if (inRange) {
                arrowIdx = (screenPos.x < 0.0f) ? 5u : 4u;
            } else {
                arrowIdx = (screenPos.x < 0.0f) ? 9u : 8u;
            }
        }
        playerDrawSpriteScreen(screenPos, arrowIdx, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f);
        return;
    }

    cdc::Vector3 spreadScale = MakeVec3(
        FieldAt<float>(reticleTune, 0x1c),
        FieldAt<float>(reticleTune, 0x20),
        0.0f, 0.0f);

    void* reticle = FieldAt<void*>(gPlayer, 0x538);
    const float baseSpread = FieldAt<float>(playerData, 0x3a8);
    float spreadDelta = Retail_CombatReticleGetSpread(reticle) - baseSpread;

    if ((FieldAt<uint8_t>(reticle, 0x24) & 0x04u) != 0) {
        const signed char wSlot = static_cast<signed char>(gPlayer->iCurWeapon);
        if (wSlot != -1) {
            Instance* weap = InvItems(gPlayer)[wSlot].pInst;
            void* weapObjData = FieldAt<void*>(weap, 0x1c0);
            spreadDelta = FieldAt<float>(weapObjData, 0x98) - baseSpread;
        }
    }

    uint32_t mainIcon = 0;
    uint32_t cornerIcon = 0;
    if (locked) {
        if (inRange) {
            mainIcon = 1;
            cornerIcon = 13;
        } else {
            mainIcon = 3;
            cornerIcon = 15;
        }
    } else {
        if (inRange) {
            mainIcon = 0;
            cornerIcon = 12;
        } else {
            mainIcon = 2;
            cornerIcon = 14;
        }
    }

    const float scaleVal = (1.0f - reticleScale) * FieldAt<float>(playerData, 0x3cc) + FieldAt<float>(reticleTune, 0x28);
    float offX = FieldAt<float>(reticleTune, 0x10);
    float offY = FieldAt<float>(reticleTune, 0x14);

    if (lockAlpha > 0.0f) {
        const float lockExpand = static_cast<float>(FieldAt<uint16_t>(playerData, 0x3ca)) * (1.0f - lockAlpha);
        const float cOffX = spreadScale.x * spreadDelta + offX + lockExpand;
        const float cOffY = spreadScale.y * spreadDelta + offY + lockExpand;

        playerDrawSpriteScreen(screenPos, cornerIcon, 1.0f, 1.0f, -cOffX, -cOffY, lockAlpha);
        playerDrawSpriteScreen(screenPos, cornerIcon, -1.0f, 1.0f, cOffX, -cOffY, lockAlpha);
        playerDrawSpriteScreen(screenPos, cornerIcon, 1.0f, -1.0f, -cOffX, cOffY, lockAlpha);
        playerDrawSpriteScreen(screenPos, cornerIcon, -1.0f, -1.0f, cOffX, cOffY, lockAlpha);
    }

    uint8_t* iconEntry = RawBytes(reticleTune) + mainIcon * 0x18;
    const float scaleDelta = (scaleVal - 1.0f) * 0.5f;
    offX += scaleDelta * FieldAt<float>(iconEntry, 0x34);
    offY += scaleDelta * FieldAt<float>(iconEntry, 0x38);

    playerDrawSpriteScreen(screenPos, mainIcon, scaleVal, scaleVal, -offX, -offY, reticleScale);
    playerDrawSpriteScreen(screenPos, mainIcon, -scaleVal, scaleVal, offX, -offY, reticleScale);
    playerDrawSpriteScreen(screenPos, mainIcon, scaleVal, -scaleVal, -offX, offY, reticleScale);
    playerDrawSpriteScreen(screenPos, mainIcon, -scaleVal, -scaleVal, offX, offY, reticleScale);
}

// ---------------------------------------------------------------------------
// Proc 141: 0x005a98e0 (PDB: 0x005ac1e0 / ?playerInvEnterLockMode@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
void playerInvEnterLockMode()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005a98e0u)();
#else
    if (GetCurrentPlayerStateId() == 0x20) {
        return;
    }
    Player* p = gPlayer;
    if (static_cast<signed char>(p->iCurWeapon) == -1) {
        return;
    }
    if ((p->uCombatFlags & 0x02000000u) != 0) {
        return;
    }
    p->uCombatFlags |= 0x02000000u;
    p->uCombatFlags &= ~0x01000000u;
    Retail_CombatReticleLockStatusChange(FieldAt<void*>(p, 0x538), true);
    FieldAt<float>(p, 0x700) = 0.0f;
#endif
}

// ---------------------------------------------------------------------------
// Proc 142: 0x005a99f0 (PDB: 0x005ac2f0 / ?playerInvStartLockCameraControl@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
void playerInvStartLockCameraControl()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005a99f0u)();
#else
    Player* p = gPlayer;
    p->uCombatFlags |= 0x00040000u;
    FieldAt<float>(p, 0x710) = -1.0f;
#endif
}

// ---------------------------------------------------------------------------
// Proc 143: 0x005a9a80 (PDB: 0x005ac380 / ?playerInvEndLockCameraControl@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
void playerInvEndLockCameraControl()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005a9a80u)();
#else
    Player* p = gPlayer;
    p->uCombatFlags &= ~0x00040000u;
    FieldAt<float>(p, 0x710) = -1.0f;
#endif
}

// ---------------------------------------------------------------------------
// Proc 144: 0x005a9b40 (PDB: 0x005ac440 / ?playerTurnToSlideTackle@@YAXXZ)
// ---------------------------------------------------------------------------
void playerTurnToSlideTackle()
{
    Player* p = gPlayer;
    SenseTarget* target = nullptr;
    if (FieldAt<float>(p, 0x6fc) >= 0.0f || FieldAt<uint8_t>(p, 0x490) != 0) {
        target = reinterpret_cast<SenseTarget*>(RawBytes(p) + 0x480);
    } else {
        target = Retail_SenseGetBestTarget(CombatSenseManager(), 0);
    }

    if (!target) {
        return;
    }
    Instance* targetInst = Retail_ResolveInstanceRef(RawBytes(target) + 0x04);
    if (!targetInst) {
        return;
    }
    if (Retail_InstanceQuery(targetInst, 0x1du) == 0) {
        return;
    }

    const cdc::Vector3* fromPos = reinterpret_cast<const cdc::Vector3*>(RawBytes(s_playerInstance) + 0x10);
    const cdc::Vector3* toPos = reinterpret_cast<const cdc::Vector3*>(RawBytes(targetInst) + 0x10);
    const float desiredYaw = Retail_CalcAngleToPoint(fromPos, toPos);
    const float deltaYaw = std::fabs(WrapAnglePi(desiredYaw - FieldAt<float>(s_playerInstance, 0x38)));
    const float maxAngle = static_cast<float>(FieldAt<int16_t>(playerData, 0xc04)) * kDegToRad;
    if (deltaYaw <= maxAngle) {
        FieldAt<float>(s_playerInstance, 0x38) = desiredYaw;
    }
}

// ---------------------------------------------------------------------------
// Proc 145: 0x005a9c20 (PDB: 0x005ac520 / ?playerLookAtProcess@@YAXPAUInstance@@@Z)
// ---------------------------------------------------------------------------
void playerLookAtProcess(Instance* instance)
{
    auto wrapSignedPi = [](float a) -> float {
        const float t = a * kInvTwoPi;
        float r = (t - std::floor(t)) * kTwoPi;
        if (r > kPi) {
            r -= kTwoPi;
        }
        return r;
    };

    Player* p = gPlayer;
    const float yawDiff = wrapSignedPi(FieldAt<float>(p, 0x734) - FieldAt<float>(p, 0x730));
    if (yawDiff == 0.0f) {
        return;
    }

    float curLookYaw = wrapSignedPi(FieldAt<float>(p, 0x730) + yawDiff * FrameDeltaTime() * 0.25f);
    float relYaw = wrapSignedPi(curLookYaw - FieldAt<float>(instance, 0x38));

    if (std::fabs(relYaw) <= kDegToRad) {
        FieldAt<uint8_t>(gPlayer, 0x738) = 0;
        return;
    }

    if (relYaw > kHalfPi) {
        relYaw = kHalfPi;
        curLookYaw = WrapAnglePi(FieldAt<float>(instance, 0x38) + kHalfPi);
    } else if (relYaw < -kHalfPi) {
        relYaw = -kHalfPi;
        curLookYaw = WrapAnglePi(FieldAt<float>(instance, 0x38) - kHalfPi);
    }

    if (std::fabs(relYaw) <= kHalfPi) {
        const float sinYaw = std::sin(curLookYaw);
        const float cosYaw = std::cos(curLookYaw);
        FieldAt<float>(gPlayer, 0x730) = curLookYaw;

        const cdc::Vector3 lookOff = MakeVec3(
            sinYaw * 1000.0f,
            cosYaw * -1000.0f,
            FieldAt<float>(playerData, 0x08) * 0.75f);
        const cdc::Vector3& instPos = FieldAt<cdc::Vector3>(instance, 0x10);
        FieldAt<cdc::Vector3>(gPlayer, 0x740) = MakeVec3(
            instPos.x + lookOff.x,
            instPos.y + lookOff.y,
            instPos.z + lookOff.z);
    }
}

// ---------------------------------------------------------------------------
// Proc 146: 0x005a9e80 (PDB: 0x005ac780 / ?Update@TranslateAdjustor@@QAEXPAUPlayerData@@PAVVector3@cdc@@@Z)
// ---------------------------------------------------------------------------
void TranslateAdjustor::Update(PlayerData* pd, cdc::Vector3* targetPos)
{
    if (!targetPos) {
        Instance* inst = FieldAt<Instance*>(pd, 0x00);
        targetPos = reinterpret_cast<cdc::Vector3*>(RawBytes(inst) + 0x10);
    }
    if (mTimer == 0.0f) {
        return;
    }

    mTimer -= FrameDeltaTime();
    if (mTimer <= 0.0f) {
        mTimer = 0.0f;
        targetPos->x += mOffset.x - mApplied.x;
        targetPos->y += mOffset.y - mApplied.y;
        targetPos->z += mOffset.z - mApplied.z;
        targetPos->w += mOffset.w - mApplied.w;
        return;
    }

    const float frac = FrameDeltaTime() / mDuration;
    const cdc::Vector3 step = MakeVec3(mOffset.x * frac, mOffset.y * frac, mOffset.z * frac, mOffset.w * frac);
    mApplied.x += step.x;
    mApplied.y += step.y;
    mApplied.z += step.z;
    mApplied.w += step.w;

    targetPos->x += step.x;
    targetPos->y += step.y;
    targetPos->z += step.z;
    targetPos->w += step.w;
}

// ---------------------------------------------------------------------------
// Proc 147: 0x005a9f20 (PDB: 0x005ac820 / ?GetValue@GeneralAlphaTable@@QAEMM@Z)
// ---------------------------------------------------------------------------
float GeneralAlphaTable::GetValue(float alpha)
{
    const float sign = (alpha < 0.0f) ? -1.0f : 1.0f;
    float absVal = std::fabs(alpha);
    if (absVal > 1.0f) {
        absVal = 1.0f;
    }

    if (size == 0) {
        return sign * absVal;
    }

    const float scaled = absVal * static_cast<float>(size - 1);
    const int idx = static_cast<int>(scaled);
    const float frac = scaled - static_cast<float>(idx);

    const float v0 = data[idx];
    if (idx != size && frac != 0.0f) {
        const float v1 = data[idx + 1];
        return ((v1 - v0) * frac + v0) * sign;
    }
    return v0 * sign;
}

// ---------------------------------------------------------------------------
// Proc 148: 0x005a9fe0 (PDB: 0x005ac8e0 / ?PLAYER_GetAttachedToVelocity@@YAXPAVVector3@cdc@@PBUBaseInstance@@@Z)
// ---------------------------------------------------------------------------
void PLAYER_GetAttachedToVelocity(cdc::Vector3* outVel, const BaseInstance* inst)
{
    const BaseInstance* src = inst;
    if (!src) {
        Player* p = gPlayer;
        src = FieldAt<const BaseInstance*>(p, 0x598);
        if (src) {
            if (!FieldAt<void*>(src, 0x80) || !FieldAt<void*>(src, 0x84)) {
                FieldAt<const BaseInstance*>(p, 0x598) = nullptr;
                return;
            }
        } else {
            void* attachObj = FieldAt<void*>(p, 0xc00);
            if (attachObj) {
                src = FieldAt<const BaseInstance*>(attachObj, 0x0c);
                if (!src) {
                    return;
                }
                if (!FieldAt<void*>(src, 0x80) || !FieldAt<void*>(src, 0x84)) {
                    FieldAt<const BaseInstance*>(attachObj, 0x0c) = nullptr;
                    return;
                }
            } else {
                src = FieldAt<const BaseInstance*>(p, 0x280);
                if (src) {
                    if (!FieldAt<void*>(src, 0x80) || !FieldAt<void*>(src, 0x84)) {
                        FieldAt<const BaseInstance*>(p, 0x280) = nullptr;
                        return;
                    }
                } else {
                    const uint32_t attachId = FieldAt<uint32_t>(s_playerInstance, 0x1e4);
                    if (attachId == 0) {
                        return;
                    }
                    src = reinterpret_cast<const BaseInstance*>(Retail_FindInstanceById(attachId));
                }
            }
        }
        if (!src) {
            return;
        }
    }

    void* body = FieldAt<void*>(src, 0xe4);
    if (body) {
        const cdc::Vector3* playerPos = reinterpret_cast<const cdc::Vector3*>(RawBytes(s_playerInstance) + 0x10);
        Retail_BodyGetVelocityAtPoint(body, outVel, playerPos);
        return;
    }

    const float dt = (FrameDeltaTime() > 2.0f) ? 2.0f : FrameDeltaTime();
    const uint8_t* prevMat = FieldAt<const uint8_t*>(src, 0x84);
    const uint8_t* curMat = FieldAt<const uint8_t*>(src, 0x80);
    const cdc::Vector3& prevPos = FieldAt<cdc::Vector3>(prevMat, 0x30);
    const cdc::Vector3& curPos = FieldAt<cdc::Vector3>(curMat, 0x30);
    outVel->x = (curPos.x - prevPos.x) / dt;
    outVel->y = (curPos.y - prevPos.y) / dt;
    outVel->z = (curPos.z - prevPos.z) / dt;
    outVel->w = (curPos.w - prevPos.w) / dt;
}

// ---------------------------------------------------------------------------
// Procs 149 & 150 (MSVC COMDAT folded): 0x005aa150 (PDB: 0x005aca50)
//   ?UpdateUserTransform@PrimAirAttachAnimTarget@@QAEXPAVAnimProcessor@@ABVVector3@cdc@@1@Z
//   ?UpdateUserTransform@HPoleAirAttachAnimTarget@@QAEXPAVAnimProcessor@@ABVVector3@cdc@@1@Z
// ---------------------------------------------------------------------------
namespace {
void AirAttachUpdateUserTransformImpl(AnimProcessor* proc, const cdc::Vector3& targetPos, const cdc::Vector3& targetFacing)
{
    const cdc::Euler& playerEuler = FieldAt<cdc::Euler>(s_playerInstance, 0x30);
    const cdc::Matrix playerMat = MatrixFromEuler(playerEuler);
    const cdc::Quat qPlayer = QuatFromMatrix(playerMat);

    const float targetYaw = Retail_YawFromDir(targetFacing);
    const cdc::Vector3 zAxis = MakeVec3(0.0f, 0.0f, 1.0f, 0.0f);
    const cdc::Quat qTarget = QuatFromAxisAngle(zAxis, targetYaw);

    const cdc::Quat qPlayerInv = QuatConjugate(qPlayer);
    cdc::Quat qDelta = QuatMul(qPlayerInv, qTarget);
    if (qDelta.w < 0.0f) {
        qDelta.x = -qDelta.x;
        qDelta.y = -qDelta.y;
        qDelta.z = -qDelta.z;
        qDelta.w = -qDelta.w;
    }

    const cdc::Vector3& playerPos = FieldAt<cdc::Vector3>(s_playerInstance, 0x10);
    const cdc::Vector3 worldDelta = MakeVec3(
        targetPos.x - playerPos.x,
        targetPos.y - playerPos.y,
        targetPos.z - playerPos.z,
        targetPos.w - playerPos.w);
    const cdc::Vector3 localDelta = QuatRotateVec(qPlayerInv, worldDelta);

    Retail_AnimProcSetUserTransform(proc, &qDelta, &localDelta);
}
} // namespace

void PrimAirAttachAnimTarget::UpdateUserTransform(AnimProcessor* proc, const cdc::Vector3& targetPos, const cdc::Vector3& targetFacing)
{
    AirAttachUpdateUserTransformImpl(proc, targetPos, targetFacing);
}

void HPoleAirAttachAnimTarget::UpdateUserTransform(AnimProcessor* proc, const cdc::Vector3& targetPos, const cdc::Vector3& targetFacing)
{
    AirAttachUpdateUserTransformImpl(proc, targetPos, targetFacing);
}

// ---------------------------------------------------------------------------
// Proc 151: 0x005aa2b0 (PDB: 0x005acbb0 / ?playerInitiateAerialAssault@@YAXG@Z)
// ---------------------------------------------------------------------------
void playerInitiateAerialAssault(unsigned short frames)
{
    if (frames > 0) {
        gPlayer->uCombatFlags |= 0x10000000u;
        FieldAt<float>(gPlayer, 0x53c) = static_cast<float>(frames);
    } else {
        playerBeginAerialAssault();
    }
}

// ---------------------------------------------------------------------------
// Proc 152: 0x005aa2f0 (PDB: 0x005acbf0 / ?playerKillAerialAssault@@YAXXZ)
// ---------------------------------------------------------------------------
void playerKillAerialAssault()
{
    Player* p = gPlayer;
    if ((p->uCombatFlags & 0x20000000u) != 0) {
        playerEndAerialAssault();
        AATimeScale() = 1.0f;
        FieldAt<float>(gPlayer, 0x53c) = 0.0f;
    } else if (FieldAt<float>(p, 0x53c) > 0.0f) {
        p->uCombatFlags &= ~0x10000000u;
        AATimeScale() = 1.0f;
        FieldAt<float>(gPlayer, 0x53c) = 0.0f;
    }
}

// ---------------------------------------------------------------------------
// Proc 153: 0x005aa360 (PDB: 0x005acc60 / ?PLAYER_ProcessRunLag@@YAXPAUPlayerData@@MM@Z)
// ---------------------------------------------------------------------------
void PLAYER_ProcessRunLag(PlayerData* pd, const float delaySec, const float lagAdd)
{
    Instance* inst = FieldAt<Instance*>(pd, 0x00);
    const uint8_t* prevMat = FieldAt<const uint8_t*>(inst, 0x84);
    const uint8_t* curMat = FieldAt<const uint8_t*>(inst, 0x80);
    const cdc::Vector3& prevPos = FieldAt<cdc::Vector3>(prevMat, 0x30);
    const cdc::Vector3& curPos = FieldAt<cdc::Vector3>(curMat, 0x30);

    const float dx = curPos.x - prevPos.x;
    const float dy = curPos.y - prevPos.y;
    const float moveDist = std::sqrt(dx * dx + dy * dy);

    Player* p = gPlayer;
    if (FrameDeltaTime() * 40.0f >= moveDist) {
        const uint32_t elapsedMs = GameTimeMs() - FieldAt<uint32_t>(p, 0xf40);
        if (static_cast<float>(elapsedMs) > delaySec * 1000.0f) {
            FieldAt<uint8_t>(p, 0xf3c) = 1;
        }
    }

    p = gPlayer;
    if (FieldAt<uint8_t>(p, 0xf3d) == 0 && FieldAt<uint8_t>(p, 0xf3c) != 0) {
        FieldAt<float>(p, 0xf34) += lagAdd;
    }
    FieldAt<uint8_t>(gPlayer, 0xf3d) = FieldAt<uint8_t>(gPlayer, 0xf3c);
}

// ---------------------------------------------------------------------------
// Proc 154: 0x005aa460 (PDB: 0x005acd60 / ?GetBindPosePos@@YA?AVVector3@cdc@@PAUModel@@H@Z)
// ---------------------------------------------------------------------------
cdc::Vector3 GetBindPosePos(Model* model, int segIdx)
{
    cdc::Vector3 pos = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    if (segIdx >= 0) {
        const uint8_t* segList = FieldAt<const uint8_t*>(model, 0x0c);
        int idx = segIdx;
        while (idx >= 0) {
            const uint8_t* seg = segList + (idx << 6);
            const cdc::Vector3& segOff = FieldAt<cdc::Vector3>(seg, 0x20);
            pos.x += segOff.x;
            pos.y += segOff.y;
            pos.z += segOff.z;
            pos.w += segOff.w;
            idx = FieldAt<int32_t>(seg, 0x38);
        }
    }
    return pos;
}

// ---------------------------------------------------------------------------
// Proc 155: 0x005aa4c0 (PDB: 0x005acdc0 / ?ComputeLinearVelocity@@YA?AVVector3@cdc@@HH@Z)
// ---------------------------------------------------------------------------
cdc::Vector3 ComputeLinearVelocity(int segA, int segB)
{
    Instance* inst = s_playerInstance;
    if (!inst) {
        return MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    }
    const uint8_t* curMats = FieldAt<const uint8_t*>(inst, 0x80);
    const uint8_t* prevMats = FieldAt<const uint8_t*>(inst, 0x84);
    if (!curMats || !prevMats) {
        return MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    }

    const float dt = FrameDeltaTime();
    const cdc::Vector3& curA = FieldAt<cdc::Vector3>(curMats + (segA << 6), 0x30);
    const cdc::Vector3& prevA = FieldAt<cdc::Vector3>(prevMats + (segA << 6), 0x30);
    const cdc::Vector3& curB = FieldAt<cdc::Vector3>(curMats + (segB << 6), 0x30);
    const cdc::Vector3& prevB = FieldAt<cdc::Vector3>(prevMats + (segB << 6), 0x30);

    const cdc::Vector3 velA = MakeVec3((curA.x - prevA.x) / dt, (curA.y - prevA.y) / dt, (curA.z - prevA.z) / dt, (curA.w - prevA.w) / dt);
    const cdc::Vector3 velB = MakeVec3((curB.x - prevB.x) / dt, (curB.y - prevB.y) / dt, (curB.z - prevB.z) / dt, (curB.w - prevB.w) / dt);
    return MakeVec3(
        0.5f * (velA.x + velB.x),
        0.5f * (velA.y + velB.y),
        0.5f * (velA.z + velB.z),
        0.5f * (velA.w + velB.w));
}

// ---------------------------------------------------------------------------
// Proc 156: 0x005aa5a0 (PDB: 0x005acea0 / ?ComputeAngularVelocity@@YA?AVVector3@cdc@@HH@Z)
// ---------------------------------------------------------------------------
cdc::Vector3 ComputeAngularVelocity(int segA, int segB)
{
    Instance* inst = s_playerInstance;
    if (!inst) {
        return MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    }
    const uint8_t* curMats = FieldAt<const uint8_t*>(inst, 0x80);
    const uint8_t* prevMats = FieldAt<const uint8_t*>(inst, 0x84);
    if (!curMats || !prevMats) {
        return MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    }

    const cdc::Vector3& prevA = FieldAt<cdc::Vector3>(prevMats + (segA << 6), 0x30);
    const cdc::Vector3& prevB = FieldAt<cdc::Vector3>(prevMats + (segB << 6), 0x30);
    const cdc::Vector3 prevMid = MakeVec3(0.5f * (prevA.x + prevB.x), 0.5f * (prevA.y + prevB.y), 0.5f * (prevA.z + prevB.z));
    const cdc::Vector3 rPrev = MakeVec3(prevA.x - prevMid.x, prevA.y - prevMid.y, prevA.z - prevMid.z);

    const cdc::Vector3& curA = FieldAt<cdc::Vector3>(curMats + (segA << 6), 0x30);
    const cdc::Vector3& curB = FieldAt<cdc::Vector3>(curMats + (segB << 6), 0x30);
    const cdc::Vector3 curMid = MakeVec3(0.5f * (curA.x + curB.x), 0.5f * (curA.y + curB.y), 0.5f * (curA.z + curB.z));
    const cdc::Vector3 rCur = MakeVec3(curA.x - curMid.x, curA.y - curMid.y, curA.z - curMid.z);

    const cdc::Vector3 rAvg = MakeVec3(0.5f * (rPrev.x + rCur.x), 0.5f * (rPrev.y + rCur.y), 0.5f * (rPrev.z + rCur.z));
    const float dt = FrameDeltaTime();
    const cdc::Vector3 vRel = MakeVec3((rCur.x - rPrev.x) / dt, (rCur.y - rPrev.y) / dt, (rCur.z - rPrev.z) / dt);

    const float rLenSq = Vec3LengthSq(rAvg);
    const cdc::Vector3 cross = Vec3Cross(rAvg, vRel);
    return MakeVec3(cross.x / rLenSq, cross.y / rLenSq, cross.z / rLenSq, 0.0f);
}

// ---------------------------------------------------------------------------
// Proc 157: 0x005aa710 (PDB: 0x005ad010 / ?PLAYER_SetWorldUserTransform@@YAXABVQuat@cdc@@ABVVector3@2@@Z)
// ---------------------------------------------------------------------------
void PLAYER_SetWorldUserTransform(const cdc::Quat& worldRot, const cdc::Vector3& worldPos)
{
    Instance* inst = s_playerInstance;
    const cdc::Euler& instEuler = FieldAt<cdc::Euler>(inst, 0x30);
    const cdc::Matrix instMat = MatrixFromEuler(instEuler);
    const cdc::Quat qInst = QuatFromMatrix(instMat);
    const cdc::Quat qInstInv = QuatConjugate(qInst);

    const cdc::Vector3& instPos = FieldAt<cdc::Vector3>(inst, 0x10);
    const cdc::Vector3 deltaPos = MakeVec3(worldPos.x - instPos.x, worldPos.y - instPos.y, worldPos.z - instPos.z);
    const cdc::Vector3 localPos = QuatRotateVec(qInstInv, deltaPos);

    cdc::Quat localRot = QuatMul(worldRot, qInstInv);
    if (localRot.w < 0.0f) {
        localRot.x = -localRot.x;
        localRot.y = -localRot.y;
        localRot.z = -localRot.z;
        localRot.w = -localRot.w;
    }

    void* animProc = FieldAt<void*>(FieldAt<void*>(inst, 0xf4), 0x04);
    Retail_AnimProcSetUserTransform(animProc, &localRot, &localPos);
}

// ---------------------------------------------------------------------------
// Proc 158: 0x005aa7f0 (PDB: 0x005ad0f0 / ?PLAYER_SetWorldUserTransformAfterAnimTransform@@YAXABVQuat@cdc@@ABVVector3@2@01@Z)
// ---------------------------------------------------------------------------
void PLAYER_SetWorldUserTransformAfterAnimTransform(const cdc::Quat& animRot, const cdc::Vector3& animPos, const cdc::Quat& userRot, const cdc::Vector3& userPos)
{
    const cdc::Quat invUserRot = QuatConjugate(userRot);
    const cdc::Quat combinedRot = QuatMul(animRot, invUserRot);
    const cdc::Vector3 rotatedUserPos = QuatRotateVec(combinedRot, userPos);
    const cdc::Vector3 finalPos = MakeVec3(
        animPos.x - rotatedUserPos.x,
        animPos.y - rotatedUserPos.y,
        animPos.z - rotatedUserPos.z);
    PLAYER_SetWorldUserTransform(combinedRot, finalPos);
}

// ---------------------------------------------------------------------------
// Proc 159: 0x005aa860 (PDB: 0x005ad160 / ?PLAYER_CalcPushPullAttachment@@YAXPAVVector3@cdc@@PAVQuat@2@@Z)
// ---------------------------------------------------------------------------
void PLAYER_CalcPushPullAttachment(cdc::Vector3* outPos, cdc::Quat* outRot)
{
    Player* p = gPlayer;
    void* pushBody = FieldAt<void*>(p, 0xf78);
    cdc::Vector3 attachPt{};
    cdc::Vector3 attachNormal{};
    Retail_BodyLocalToWorldPoint(pushBody, &attachPt, reinterpret_cast<const cdc::Vector3*>(RawBytes(p) + 0xf80));
    Retail_BodyLocalToWorldDir(pushBody, &attachNormal, reinterpret_cast<const cdc::Vector3*>(RawBytes(p) + 0xf90));

    void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
    const float standOff = FieldAt<float>(objData, 0xa6c);
    *outPos = MakeVec3(
        attachPt.x + attachNormal.x * standOff,
        attachPt.y + attachNormal.y * standOff,
        attachPt.z + attachNormal.z * standOff - 290.0f);

    cdc::Vector3 facing = MakeVec3(-attachNormal.x, -attachNormal.y, 0.0f);
    if (Vec3LengthSq(facing) <= 0.0001f) {
        facing = MakeVec3(0.0f, -1.0f, 0.0f);
    }
    Vec3Normalize3(facing);

    const float yaw = Retail_YawFromDir(facing);
    const cdc::Vector3 zAxis = MakeVec3(0.0f, 0.0f, 1.0f, 0.0f);
    *outRot = QuatFromAxisAngle(zAxis, yaw);
}

// ---------------------------------------------------------------------------
// Proc 160: 0x005aaa30 (PDB: 0x005ad330 / ?PLAYER_CalcPhysicsRollAttachment@@YAXPAVVector3@cdc@@PAVQuat@2@@Z)
// ---------------------------------------------------------------------------
void PLAYER_CalcPhysicsRollAttachment(cdc::Vector3* outPos, cdc::Quat* outRot)
{
    void* sm = PlayerStateMachinePtr();
    void* stateObj = FieldAt<void*>(FieldAt<void*>(FieldAt<void*>(sm, 0x04), 0x00), 0x10);
    void* body = Retail_StateGetRollBody(stateObj);
    cdc::Vector3 pos = Retail_BodyGetPosition(body);
    pos.z = FieldAt<float>(s_playerInstance, 0x18);
    *outPos = pos;
    *outRot = Retail_BodyGetOrientation(body);
}

// ---------------------------------------------------------------------------
// Proc 161: 0x005aaab0 (PDB: 0x005ad3b0 / ?PLAYER_CalcJoyAngle@@YAMABVVector3@cdc@@00@Z)
// ---------------------------------------------------------------------------
float PLAYER_CalcJoyAngle(const cdc::Vector3& forward, const cdc::Vector3& right, const cdc::Vector3& joyDir)
{
    if (Vec3LengthSq(joyDir) <= 1e-12f) {
        return 0.0f;
    }
    const float angleDeg = Retail_AngleBetweenVec3(forward, joyDir) * kRadToDeg;
    const float sign = (Vec3Dot(right, joyDir) < 0.0f) ? -1.0f : 1.0f;
    return -(angleDeg * sign);
}

// ---------------------------------------------------------------------------
// Proc 162: 0x005aab40 (PDB: 0x005ad440 / ?razAlignYMoveRot@@YAMPAUInstance@@MPAVVector3@cdc@@PAVEuler@3@M@Z)
// ---------------------------------------------------------------------------
float razAlignYMoveRot(Instance* instance, float dist, cdc::Vector3* outPos, cdc::Euler* outRot, float extraYaw)
{
    const cdc::Euler* instRot = reinterpret_cast<const cdc::Euler*>(Retail_InstanceQuery(instance, 7u));
    const float targetYaw = instRot->z + extraYaw + kPi;
    outRot->z = targetYaw;

    const float s = std::sin(targetYaw);
    const float c = std::cos(targetYaw);
    const cdc::Vector3 localOff = MakeVec3(0.0f, -dist, 0.0f);
    // Rotation around Z by targetYaw: (x*c - y*s, x*s + y*c)
    const float rx = localOff.x * c - localOff.y * s;
    const float ry = localOff.x * s + localOff.y * c;

    outPos->x = rx + FieldAt<float>(instance, 0x10);
    outPos->y = ry + FieldAt<float>(instance, 0x14);
    return outRot->z;
}

// ---------------------------------------------------------------------------
// Proc 163: 0x005aac10 (PDB: 0x005ad510 / ?razRequestVAnimCharacterSwitch@@YAXPAUInstance@@HHHHC_N@Z)
// ---------------------------------------------------------------------------
void razRequestVAnimCharacterSwitch(Instance* instance, int animIndex, int startFrame, int interpFrames, int loopMode, signed char section, bool mirror)
{
    if (section == 1) {
        FieldAt<int32_t>(gPlayer, 0x71c) = -1;
        FieldAt<void*>(gPlayer, 0x720) = nullptr;

        if (animIndex < 0) {
            void* animGraph = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
            const float cur = FieldAt<float>(animGraph, 0x730);
            if (cur > 0.0f) {
                FieldAt<float>(gPlayer, 0x724) = cur * 4.0f;
                FieldAt<float>(gPlayer, 0x728) = 4.0f;
            } else {
                FieldAt<float>(gPlayer, 0x724) = 0.0f;
            }
            FieldAt<int32_t>(gPlayer, 0x718) = -1;
            return;
        }

        if (FieldAt<uint8_t>(gPlayer, 0x72c) != 0) {
            void* animGraph = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
            const float rem = 1.0f - FieldAt<float>(animGraph, 0x730);
            if (rem > 0.0f) {
                FieldAt<float>(gPlayer, 0x724) = rem * 4.0f;
                FieldAt<float>(gPlayer, 0x728) = 4.0f;
            } else {
                FieldAt<float>(gPlayer, 0x724) = 0.0f;
            }
        }

        void* instAnimGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
        if (FieldAt<float>(instAnimGraph, 0x730) <= 0.0f) {
            interpFrames = 0;
        }
    } else if (section == 0) {
        gPlayer->uCombatFlags &= ~0x00400000u;
        if (Retail_InterpoBlendIsActive(FieldAt<void*>(gPlayer, 0xd08))) {
            return;
        }
    }

    int16_t** animMapTable = FieldAt<int16_t**>(playerData, 0x78);
    void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
    const int charIdx = static_cast<int>(FieldAt<int16_t>(objData, 0x2d8));
    int blendIdx = static_cast<int>(animMapTable[charIdx][animIndex]);
    if (blendIdx < 0) {
        blendIdx = static_cast<int>(animMapTable[0][animIndex]);
    }

    void* obj = FieldAt<void*>(instance, 0x94);
    void* animList = FieldAt<void*>(obj, 0x40);
    AnimBlend* blend = reinterpret_cast<AnimBlend*>(FieldAt<uint8_t*>(animList, 0x00) + (blendIdx << 5));

    void* playerData = FieldAt<void*>(instance, 0x23c);
    if (section == 0) {
        FieldAt<int32_t>(playerData, 0x28) = animIndex;
        FieldAt<int32_t>(gPlayer, 0x20) = animIndex;
    } else if (section == 1) {
        FieldAt<int32_t>(gPlayer, 0x718) = animIndex;
    }

    razSwitchVAnim(instance, blend, startFrame, interpFrames, -1, loopMode, section, mirror);

    void* animBase = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    void* proc = RawBytes(animBase) + static_cast<int>(section) * 0x5f0;
    Retail_AnimProcSetAnimId(proc, blendIdx);
}

// ---------------------------------------------------------------------------
// Proc 164: 0x005aae10 (PDB: 0x005ad710 / ?razRequestVAnimCharacterSwitch@@YAXPAUInstance@@H0CH_N@Z)
// ---------------------------------------------------------------------------
void razRequestVAnimCharacterSwitch(Instance* instance, int animIndex, Instance* hostInstance, signed char section, int overrideInterp, bool mirror)
{
    int effInterp = overrideInterp;
    if (section == 1) {
        FieldAt<int32_t>(gPlayer, 0x718) = -1;
        if (animIndex <= -1 || FieldAt<void*>(hostInstance, 0x94) == nullptr) {
            void* animGraph = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
            const float cur = FieldAt<float>(animGraph, 0x730);
            if (cur > 0.0f) {
                FieldAt<float>(gPlayer, 0x724) = cur * 4.0f;
                FieldAt<float>(gPlayer, 0x728) = 4.0f;
            } else {
                FieldAt<float>(gPlayer, 0x724) = 0.0f;
            }
            FieldAt<int32_t>(gPlayer, 0x71c) = -1;
            FieldAt<void*>(gPlayer, 0x720) = nullptr;
            return;
        }

        void* instAnimGraph = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
        if (FieldAt<float>(instAnimGraph, 0x730) <= 0.0f) {
            effInterp = 0;
        }

        if (FieldAt<uint8_t>(gPlayer, 0x72c) != 0) {
            void* animGraph = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
            const float rem = 1.0f - FieldAt<float>(animGraph, 0x730);
            if (rem > 0.0f) {
                FieldAt<float>(gPlayer, 0x724) = rem * 4.0f;
                FieldAt<float>(gPlayer, 0x728) = 4.0f;
            } else {
                FieldAt<float>(gPlayer, 0x724) = 0.0f;
            }
        }

        FieldAt<int32_t>(gPlayer, 0x71c) = animIndex;
        FieldAt<void*>(gPlayer, 0x720) = FieldAt<void*>(hostInstance, 0x94);
    } else if (section == 0) {
        gPlayer->uCombatFlags &= ~0x00400000u;
        if (Retail_InterpoBlendIsActive(FieldAt<void*>(gPlayer, 0xd08))) {
            return;
        }
    }

    void* hostObj = FieldAt<void*>(hostInstance, 0x94);
    void* animList = FieldAt<void*>(hostObj, 0x40);
    AnimBlend* srcBlend = reinterpret_cast<AnimBlend*>(FieldAt<uint8_t*>(animList, 0x00) + (animIndex << 5));

    if (effInterp > -1) {
        alignas(4) uint8_t blendCopy[0x20];
        std::memcpy(blendCopy, srcBlend, 0x20);
        blendCopy[0x17] = static_cast<uint8_t>(effInterp);
        razSwitchVAnim(instance, reinterpret_cast<AnimBlend*>(blendCopy), hostInstance, section, mirror);
    } else {
        razSwitchVAnim(instance, srcBlend, hostInstance, section, mirror);
    }

    void* animBase = FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04);
    void* proc = RawBytes(animBase) + static_cast<int>(section) * 0x5f0;
    Retail_AnimProcSetAnimId(proc, animIndex);
}

// ---------------------------------------------------------------------------
// Proc 165: 0x005ab020 (PDB: 0x005ad920 / ?PLAYER_ShouldTrySafeGrab@@YA_NPAUInstance@@@Z)
// ---------------------------------------------------------------------------
bool PLAYER_ShouldTrySafeGrab(Instance* instance)
{
    if (FieldAt<void*>(instance, 0x80) == nullptr) {
        return false;
    }
    if ((gPlayer->uCombatFlags & 0x02000000u) != 0) {
        return false;
    }

    const cdc::Vector3 pos = FieldAt<cdc::Vector3>(instance, 0x10);
    const float dropDist = FieldAt<float>(playerData, 0x284);
    const float space = std::fabs(PLAYER_TestVerticalSpace(pos, -dropDist, 10.0f));
    return space > FieldAt<float>(playerData, 0x284);
}

// ---------------------------------------------------------------------------
// Proc 166: 0x005ab0c0 (PDB: 0x005ad9c0 / ?PLAYER_FindSafeGrabLedge@@YA_NPAUInstance@@AAVMarkUpInfo@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
bool PLAYER_FindSafeGrabLedge(Instance* instance, MarkUpInfo& outLedge)
{
    (void)instance;
    (void)outLedge;
    return false;
}

// ---------------------------------------------------------------------------
// Proc 167: 0x005ab0f0 (PDB: 0x005ad9f0 / ?playerInvSetState@@YAXI@Z)
// ---------------------------------------------------------------------------
void playerInvSetState(unsigned int newState)
{
    Player* p = gPlayer;
    uint32_t prevState = FieldAt<uint32_t>(p, 0x38);
    if (newState == prevState) {
        return;
    }

    uint32_t curTargetState = newState;
    for (;;) {
        p = gPlayer;
        const signed char slot = static_cast<signed char>(p->iCurItem);
        if (slot == -1) {
            FieldAt<uint32_t>(p, 0x38) = 0;
            return;
        }
        Instance* itemInst = InvItems(p)[slot].pInst;
        if (!itemInst) {
            FieldAt<uint32_t>(p, 0x38) = 0;
            return;
        }

        void* itemProp = reinterpret_cast<void*>(Retail_InstanceQuery(itemInst, 0x2fu));
        void* weapProp = reinterpret_cast<void*>(Retail_InstanceQuery(itemInst, 0x30u));
        Instance* playerInst = s_playerInstance;
        void* pd = FieldAt<void*>(playerInst, 0x23c);

        FieldAt<uint32_t>(gPlayer, 0x38) = curTargetState;

        switch (curTargetState) {
        case 0:
            // State 0 -> fall through to reset / away cleanup
            FieldAt<uint32_t>(gPlayer, 0x38) = 0;
            PLAYER_MoveItemToAway();
            razRequestVAnimCharacterSwitch(playerInst, -1, -1, -1, -1, 1, false);
            if (weapProp) {
                playerDoWeaponReload();
                gPlayer->uCombatFlags &= ~0x00100000u;
            }
            gPlayer->iCurItem = -1;
            return;

        case 1: {
            if (playerInvItemThrown(-1) &&
                (gPlayer->uCombatFlags & 0x02000000u) == 0 &&
                GetCurrentPlayerStateId() != 0x20) {
                playerUpdateTargetPos(true);
            }
            if (gPlayer->iCurItem == 9) {
                Retail_CameraClearFirstPerson();
                Retail_InterpoBlendReset(FieldAt<void*>(gPlayer, 0xd08), true);
                playerInvUseItem();
            }
            if (playerInvItemThrown(-1)) {
                if ((gPlayer->uCombatFlags & 0x02000000u) != 0 && playerGetTarget() != nullptr) {
                    gPlayer->uCombatFlags |= 0x00200000u;
                }
                const bool isGrenade = (gPlayer->iCurItem == 8);
                FieldAt<float>(gPlayer, 0x708) = isGrenade
                    ? FieldAt<float>(playerData, 0x79c)
                    : FieldAt<float>(playerData, 0x798);
                razRequestVAnimCharacterSwitch(playerInst, isGrenade ? 0x109 : 0x107, -1, -1, -1, 1, false);
                playerSetWeaponIKFlags();
                return;
            }
            const signed char drawAnim = FieldAt<signed char>(itemProp, 0x08);
            if (drawAnim != -1) {
                razRequestVAnimCharacterSwitch(playerInst, static_cast<int>(drawAnim), itemInst, 1, -1, false);
                return;
            }
            const signed char curSlot = static_cast<signed char>(gPlayer->iCurItem);
            if (curSlot != -1) {
                Instance* curInst = InvItems(gPlayer)[curSlot].pInst;
                if (curInst && Retail_InstanceQuery(curInst, 0x30u) == 0) {
                    curTargetState = 8;
                    prevState = FieldAt<uint32_t>(gPlayer, 0x38);
                    continue;
                }
            }
            FieldAt<uint32_t>(gPlayer, 0x38) = 2;
            goto enter_state_2;
        }

        case 2:
        enter_state_2: {
            Player* p2 = gPlayer;
            if ((p2->uCombatFlags & 0x400u) == 0) {
                PLAYER_MoveItemToReady(static_cast<char>(p2->iCurWeapon));
            }
            gPlayer->uCombatFlags &= 0xffff7f9fu;
            const int overrideInterp = (prevState >= 3 && prevState <= 7) ? 0 : -1;

            int readyAnim = static_cast<int>(FieldAt<signed char>(itemProp, 0x09));
            if (FieldAt<uint8_t>(gPlayer, 0x753) != 0) {
                const signed char crouchReady = FieldAt<signed char>(itemProp, 0x0e);
                if (crouchReady != -1) {
                    readyAnim = static_cast<int>(crouchReady);
                }
            }
            razRequestVAnimCharacterSwitch(playerInst, readyAnim, itemInst, 1, overrideInterp, false);
            playerSetWeaponIKFlags();
            playerInvUpdateUIWeaponAmmo();
            return;
        }

        case 3: {
            gPlayer->uCombatFlags &= ~0x40000000u;
            if ((gPlayer->uCombatFlags & 0x400u) == 0) {
                PLAYER_MoveItemToReady(static_cast<char>(gPlayer->iCurItem));
                playerSetWeaponIKFlags();
            }

            Player* p3 = gPlayer;
            float timer = 0.0f;
            if (static_cast<signed char>(p3->iCurWeapon) == 1 &&
                (FieldAt<uint8_t>(weapProp, 0x14) == 5 || FieldAt<uint8_t>(weapProp, 0x14) == 6)) {
                const uint32_t st = GetCurrentPlayerStateId();
                if (st == 0x2d || st == 0x1d || st == 0x23 || st == 0x24 || st == 0x25 || st == 0x26) {
                    Retail_InterpoBlendReset(FieldAt<void*>(p3, 0xd08), true);
                    Retail_StateMachineSwitch(PlayerStateMachinePtr(), FieldAt<void*>(s_playerInstance, 0x23c), 0x22, 0);
                    if ((gPlayer->uCombatFlags & 0x8020u) != 0) {
                        Retail_InterpoBlendSetZone(FieldAt<void*>(gPlayer, 0xd08), 0x79);
                    }
                    timer = FieldAt<float>(weapProp, 0x2c);
                    razRequestVAnimCharacterSwitch(playerInst, -1, -1, -1, -1, 1, false);
                    goto state_3_check_timer;
                }
            }

            {
                const uint32_t cf = p3->uCombatFlags;
                signed char fireAnim = -1;
                signed char fireAnimLH = -1;
                if ((cf & 0x20u) != 0) {
                    fireAnim = FieldAt<signed char>(weapProp, 0x60);
                    fireAnimLH = FieldAt<signed char>(weapProp, 0x61);
                    timer = FieldAt<float>(weapProp, 0x50);
                } else {
                    if ((FieldAt<uint8_t>(weapProp, 0x14) == 5 || FieldAt<uint8_t>(weapProp, 0x14) == 6) &&
                        (cf & 0x20000000u) != 0) {
                        fireAnim = FieldAt<signed char>(weapProp, 0x62);
                    } else if (FieldAt<uint8_t>(p3, 0x753) != 0 && FieldAt<signed char>(itemProp, 0x0f) != -1) {
                        fireAnim = FieldAt<signed char>(itemProp, 0x0f);
                    } else {
                        fireAnim = FieldAt<signed char>(itemProp, 0x0b);
                        fireAnimLH = FieldAt<signed char>(itemProp, 0x0c);
                    }
                    timer = FieldAt<float>(weapProp, 0x2c);
                    if ((cf & 0x20000000u) != 0) {
                        timer /= FieldAt<float>(weapProp, 0x8c);
                    }
                }

                if (fireAnim == -1) {
                    razRequestVAnimCharacterSwitch(playerInst, -1, -1, -1, -1, 1, false);
                } else if ((cf & 0x80u) != 0 && fireAnimLH != -1) {
                    razRequestVAnimCharacterSwitch(playerInst, static_cast<int>(fireAnimLH), itemInst, 1, -1, false);
                } else {
                    razRequestVAnimCharacterSwitch(playerInst, static_cast<int>(fireAnim), itemInst, 1, -1, false);
                }
            }

        state_3_check_timer:
            if (timer > 0.0f) {
                FieldAt<float>(gPlayer, 0x6f4) = timer;
                return;
            }
            FieldAt<uint32_t>(gPlayer, 0x38) = 4;
        }
        /* fallthrough */
        case 4: {
            void* reticle = FieldAt<void*>(gPlayer, 0x538);
            if ((FieldAt<uint8_t>(reticle, 0x24) & 0x20u) != 0) {
                if ((gPlayer->uCombatFlags & 0x80u) != 0 && FieldAt<signed char>(itemProp, 0x0c) != -1) {
                    razRequestVAnimCharacterSwitch(playerInst, static_cast<int>(FieldAt<signed char>(itemProp, 0x0c)), itemInst, 1, -1, false);
                } else {
                    razRequestVAnimCharacterSwitch(playerInst, static_cast<int>(FieldAt<signed char>(itemProp, 0x0b)), itemInst, 1, -1, false);
                }
            }
            const uint32_t cf = gPlayer->uCombatFlags;
            float t4 = ((cf & 0x20u) != 0) ? FieldAt<float>(weapProp, 0x54) : FieldAt<float>(weapProp, 0x30);
            if ((cf & 0x20000000u) != 0) {
                t4 /= FieldAt<float>(weapProp, 0x8c);
            }
            if (t4 > 0.0f) {
                FieldAt<float>(gPlayer, 0x6f4) = t4;
                return;
            }
            FieldAt<uint32_t>(gPlayer, 0x38) = 5;
        }
        /* fallthrough */
        case 5: {
            const uint32_t cf = gPlayer->uCombatFlags;
            float t5 = ((cf & 0x20u) != 0) ? FieldAt<float>(weapProp, 0x58) : FieldAt<float>(weapProp, 0x34);
            if ((cf & 0x20000000u) != 0) {
                t5 /= FieldAt<float>(weapProp, 0x8c);
            }
            if (t5 > 0.0f) {
                FieldAt<float>(gPlayer, 0x6f4) = t5;
                return;
            }
            FieldAt<uint32_t>(gPlayer, 0x38) = 6;
        }
        /* fallthrough */
        case 6: {
            Retail_CombatReticleResetBurst(FieldAt<void*>(gPlayer, 0x538));
            const uint32_t cf = gPlayer->uCombatFlags;
            float t6 = ((cf & 0x20u) != 0) ? FieldAt<float>(weapProp, 0x5c) : FieldAt<float>(weapProp, 0x38);
            if ((cf & 0x20000000u) != 0) {
                t6 /= FieldAt<float>(weapProp, 0x8c);
            }
            if (t6 > 0.0f) {
                FieldAt<float>(gPlayer, 0x6f4) = t6;
                return;
            }
            FieldAt<uint32_t>(gPlayer, 0x38) = 7;
        }
        /* fallthrough */
        case 7: {
            if (playerQueryCombatBlendIndex(playerInst) != -1) {
                return;
            }
            Player* p7 = gPlayer;
            if ((p7->uCombatFlags & 0x03000000u) == 0 &&
                FieldAt<float>(p7, 0x4cc) <= 0.0f &&
                GetCurrentPlayerStateId() != 0x20) {
                curTargetState = 0x0b;
            } else {
                curTargetState = 2;
            }
            prevState = FieldAt<uint32_t>(p7, 0x38);
            continue;
        }

        case 8: {
            Player* p8 = gPlayer;
            if ((p8->uCombatFlags & 0x400u) == 0) {
                PLAYER_MoveItemToReady(static_cast<char>(p8->iCurItem));
            }
            p8 = gPlayer;
            const signed char curSlot = static_cast<signed char>(p8->iCurItem);
            if (curSlot == 2) {
                p8->uCombatFlags &= ~0x1000u;
                if ((gPlayer->uCombatFlags & 0x800u) != 0) {
                    void* animBase = FieldAt<void*>(FieldAt<void*>(playerInst, 0xf4), 0x04);
                    const bool mirrorGrapple = ((FieldAt<uint8_t>(animBase, 0x14e) & 0x20u) != 0x20u);
                    razRequestVAnimCharacterSwitch(playerInst, 0xf7, -1, -1, -1, 1, mirrorGrapple);
                    return;
                }
                razRequestVAnimCharacterSwitch(playerInst, 0xf6, -1, -1, -1, 1, false);
                void* smNode = FieldAt<void*>(pd, 0x04);
                void* subSt = FieldAt<void*>(smNode, 0x10);
                if (FieldAt<uint32_t>(subSt, 0x04) != 0x2a) {
                    Retail_InterpoBlendReset(FieldAt<void*>(gPlayer, 0xd08), true);
                    Retail_StateMachinePostState(PlayerStateMachinePtr(), 0x2a, 0);
                }
                return;
            }
            if (curSlot == 9) {
                return;
            }
            if (playerInvItemThrown(-1)) {
                if ((gPlayer->uCombatFlags & 0x00200000u) != 0) {
                    curTargetState = 9;
                    prevState = FieldAt<uint32_t>(gPlayer, 0x38);
                    continue;
                }
                const int animId = (gPlayer->iCurItem == 8) ? 0x10a : 0x105;
                razRequestVAnimCharacterSwitch(playerInst, animId, -1, -1, -1, 1, false);
                return;
            }
            razRequestVAnimCharacterSwitch(playerInst, static_cast<int>(FieldAt<signed char>(itemProp, 0x0b)), itemInst, 1, -1, false);
            return;
        }

        case 9: {
            Player* p9 = gPlayer;
            if ((p9->uCombatFlags & 0x400u) == 0) {
                PLAYER_MoveItemToReady(static_cast<char>(p9->iCurItem));
            }
            p9 = gPlayer;
            if ((p9->uCombatFlags & 0x800u) != 0 || p9->iCurItem == 2) {
                return;
            }
            if (playerInvItemThrown(-1)) {
                const int animId = (gPlayer->iCurItem == 8) ? 0x10b : 0x106;
                razRequestVAnimCharacterSwitch(playerInst, animId, -1, -1, -1, 1, false);
            }
            return;
        }

        case 0x0a: {
            if (FieldAt<signed char>(itemProp, 0x0d) != -1) {
                if ((gPlayer->uCombatFlags & 0x400u) == 0) {
                    PLAYER_MoveItemToReady(static_cast<char>(gPlayer->iCurWeapon));
                }
                razRequestVAnimCharacterSwitch(playerInst, static_cast<int>(FieldAt<signed char>(itemProp, 0x0d)), itemInst, 1, -1, false);
                return;
            }
            playerFinishWeaponReload();
            return;
        }

        case 0x0b: {
            FieldAt<uint8_t>(gPlayer, 0x755) = 0;
            FieldAt<uint8_t>(gPlayer, 0x738) = 0;
            FieldAt<uint8_t>(gPlayer, 0x781) = 0;
            gPlayer->uCombatFlags &= 0xffdf7f9fu;

            const signed char curSlot = static_cast<signed char>(gPlayer->iCurItem);
            if (curSlot == 2) {
                Retail_SenseClearType(CombatSenseManager(), 2);
                gPlayer->uCombatFlags &= 0xfffee7ffu;
                FieldAt<Instance*>(gPlayer, 0x4c4) = nullptr;
                Instance* grappleInst = Retail_GetGrappleInstance(pd);
                if (grappleInst) {
                    Retail_InstancePost(grappleInst, 0x00800087u, 0);
                }
            } else if (curSlot == 9) {
                if (GetCurrentPlayerTopStateId() == 0x23) {
                    Retail_BinocularsExit(FieldAt<void*>(gPlayer, 0xd08));
                }
                Retail_InstancePost(itemInst, 0x00040089u, 0);
            }

            const signed char holsterAnim = FieldAt<signed char>(itemProp, 0x0a);
            if (holsterAnim != -1) {
                razRequestVAnimCharacterSwitch(playerInst, static_cast<int>(holsterAnim), itemInst, 1, -1, false);
                return;
            }
            FieldAt<uint32_t>(gPlayer, 0x38) = 0;
            PLAYER_MoveItemToAway();
            razRequestVAnimCharacterSwitch(playerInst, -1, -1, -1, -1, 1, false);
            if (weapProp) {
                playerDoWeaponReload();
                gPlayer->uCombatFlags &= ~0x00100000u;
            }
            gPlayer->iCurItem = -1;
            return;
        }

        default:
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Proc 168: 0x005abb00 (PDB: 0x005ae400 / ?playerDrawCombatLock@@YAXXZ)
// ---------------------------------------------------------------------------
void playerDrawCombatLock()
{
    if (GetCurrentPlayerTopStateId() == 0x0a || Retail_CheckCombatLockOverride()) {
        Retail_ClearFadeReticles();
        return;
    }

    void* pd = FieldAt<void*>(s_playerInstance, 0x23c);
    void* smNode = FieldAt<void*>(pd, 0x04);
    const uint32_t stateId = FieldAt<uint32_t>(smNode, 0x04);
    if (stateId == 0) {
        Retail_ClearFadeReticles();
        return;
    }

    if (stateId == 0x30) {
        Retail_ClearFadeReticles();
        playerDrawSpriteWorld(5, nullptr);
        return;
    }

    if (stateId == 0x20) {
        Retail_ClearFadeReticles();
        void* objData = FieldAt<void*>(s_playerInstance, 0x1c0);
        void* reticleTune = FieldAt<void*>(objData, 0x98);
        const float camDist = Retail_CameraGetDistToPoint(&CameraPosGlobal());
        if (camDist <= static_cast<float>(FieldAt<uint16_t>(reticleTune, 0x0e))) {
            return;
        }

        Instance* aimInst = FieldAt<Instance*>(gPlayer, 0x4c4);
        uint32_t iconIdx = 0x19;
        if (aimInst) {
            void* sm = CombatSenseManager();
            if (Retail_SenseCheckInstanceType(sm, aimInst, 0) ||
                Retail_SenseCheckInstanceType(sm, aimInst, 1) ||
                Retail_SenseCheckInstanceType(sm, aimInst, 6) ||
                Retail_SenseCheckInstanceType(sm, aimInst, 7)) {
                iconIdx = 0x1a;
                if (static_cast<signed char>(gPlayer->iCurWeapon) != -1 &&
                    GetWeaponLongRangeDist() >= FieldAt<float>(gPlayer, 0x4c8)) {
                    iconIdx = 0x1b;
                }
            } else if (Retail_SenseCheckInstanceType(sm, aimInst, 2)) {
                iconIdx = (FieldAt<float>(gPlayer, 0x4c8) <= FieldAt<float>(playerData, 0x7b4)) ? 0x1cu : 0x1bu;
            } else if (Retail_SenseCheckInstanceType(sm, aimInst, 3)) {
                iconIdx = (FieldAt<float>(gPlayer, 0x4c8) <= FieldAt<float>(playerData, 0x7bc)) ? 0x1cu : 0x1bu;
            }
        }
        const cdc::Vector3 zero = MakeVec3(0.0f, 0.0f, 0.0f);
        playerDrawSpriteScreen(zero, iconIdx, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f);
        return;
    }

    SenseTarget* combatTarget = playerGetCombatTarget();
    Player* p = gPlayer;
    if (combatTarget && (FieldAt<uint8_t>(p, 0x3e6) == 3 || (p->uCombatFlags & 0x03000000u) != 0)) {
        cdc::Vector3 targetPos{};
        Retail_SenseTargetGetPos(&targetPos, combatTarget);
        void* reticle = FieldAt<void*>(gPlayer, 0x538);
        const bool locked = ((FieldAt<uint8_t>(reticle, 0x24) & 0x04u) != 0);
        const float lockAlpha = Retail_CombatReticleGetLockAlpha(reticle);
        const float reticleScale = Retail_CombatReticleGetScale(reticle);
        const bool inRange = Retail_SenseIsTargetInRange(CombatSenseManager(), 0);
        playerDrawCombatReticle(targetPos, locked, inRange, reticleScale, lockAlpha);
    }

    p = gPlayer;
    if ((p->uCombatFlags & 0x40000u) != 0) {
        SenseTarget** lockHandle = FieldAt<SenseTarget**>(p, 0x4c0);
        if (lockHandle && *lockHandle && Retail_SenseTargetMatchesHandle(combatTarget, RawBytes(p) + 0x4c0)) {
            SenseTarget* lockedTarget = *lockHandle;
            cdc::Vector3 targetPos{};
            Retail_SenseTargetGetPos(&targetPos, lockedTarget);

            const cdc::Vector3& instPos = FieldAt<cdc::Vector3>(s_playerInstance, 0x10);
            const cdc::Vector3 delta = MakeVec3(targetPos.x - instPos.x, targetPos.y - instPos.y, targetPos.z - instPos.z);
            bool inRange = false;
            const float maxDist = GetWeaponLongRangeDist();
            if (maxDist > 0.0f && Vec3LengthSq(delta) <= maxDist * maxDist) {
                inRange = true;
            }

            cdc::Vector3 eyePos = FieldAt<cdc::Vector3>(s_playerInstance, 0x10);
            eyePos.z += FieldAt<float>(playerData, 0x430);
            const bool hasLos = Retail_SenseCheckLineOfSight(s_playerInstance, &eyePos, *FieldAt<SenseTarget**>(gPlayer, 0x4c0), 0);
            playerDrawCombatReticle(targetPos, inRange, hasLos, 1.0f, 1.0f);
        }
    }

    Retail_UpdateReticleFade();

    SenseTarget* incidental = playerFindIncidentalTarget(false);
    if (incidental && incidental != combatTarget) {
        playerDrawSpriteWorld(1, incidental);
    }

    if (FieldAt<uint8_t>(gPlayer, 0x3e2) == 2) {
        SenseTarget* grappleTarget = Retail_SenseGetBestTarget(CombatSenseManager(), 2);
        if (grappleTarget && (gPlayer->uCombatFlags & 0x800u) == 0) {
            playerDrawSpriteWorld(2, grappleTarget);
        }
    }

    SenseTarget* grappleSwing = Retail_SenseGetBestTarget(CombatSenseManager(), 3);
    if (grappleSwing) {
        playerDrawSpriteWorld(3, grappleSwing);
    }
}

// ---------------------------------------------------------------------------
// Proc 169: 0x005abf50 (PDB: 0x005ae850 / ?playerInvEnterIndicatorMode@@YAXXZ)
// ---------------------------------------------------------------------------
void playerInvEnterIndicatorMode()
{
    if (GetCurrentPlayerStateId() == 0x20) {
        return;
    }

    Player* p = gPlayer;
    if (static_cast<signed char>(p->iCurWeapon) == -1) {
        return;
    }
    if ((p->uCombatFlags & 0x01000000u) != 0) {
        return;
    }

    if ((p->uCombatFlags & 0x02000000u) != 0) {
        Retail_CombatReticleLockStatusChange(FieldAt<void*>(p, 0x538), false);
    }

    p = gPlayer;
    if (!Retail_CombatReticleIsActive(FieldAt<void*>(p, 0x538))) {
        const signed char wSlot = static_cast<signed char>(p->iCurWeapon);
        Instance* weap = InvItems(p)[wSlot].pInst;
        if (!weap) {
            return;
        }
        void* weapObjData = FieldAt<void*>(weap, 0x1c0);
        const float p1 = FieldAt<float>(weapObjData, 0x98);
        const float p2 = FieldAt<float>(weapObjData, 0x9c);
        Retail_CombatReticleSetParams(FieldAt<void*>(p, 0x538), p2, p1);
    }

    gPlayer->uCombatFlags |= 0x01000000u;
    gPlayer->uCombatFlags &= ~0x02000000u;

    if ((gPlayer->uCombatFlags & 0x40000u) != 0) {
        playerInvEndLockCameraControl();
        gPlayer->uCombatFlags &= ~0x80000u;
    }

    gPlayer->uCombatFlags &= ~0x18u;
    FieldAt<float>(gPlayer, 0x700) = -1.0f;

    if (FieldAt<float>(gPlayer, 0x6fc) >= 0.0f) {
        FieldAt<float>(gPlayer, 0x6fc) = -1.0f;
        playerClearForcedTarget();
    }

    if (FieldAt<uint8_t>(gPlayer, 0x3e6) == 3) {
        Retail_SenseSetRuleSetWithTarget(CombatSenseManager(), 0, FieldAt<void*>(playerData, 0x424), nullptr);
    }

    if (FieldAt<uint8_t>(gPlayer, 0x3e6) == 0) {
        FieldAt<float>(gPlayer, 0x4cc) = 150.0f;
    } else {
        Retail_SenseClearType(CombatSenseManager(), 0);
    }
    FieldAt<float>(gPlayer, 0x700) = 0.0f;
}

// ---------------------------------------------------------------------------
// Proc 170: 0x005ac0f0 (PDB: 0x005ae9f0 / ?playerInvEndCombatMode@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
void playerInvEndCombatMode()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005ac0f0u)();
#else
    Player* p = gPlayer;
    if ((p->uCombatFlags & 0x02000000u) != 0) {
        Retail_CombatReticleLockStatusChange(FieldAt<void*>(p, 0x538), false);
    }
    if ((p->uCombatFlags & 0x40000u) != 0) {
        playerInvEndLockCameraControl();
    }
    p->uCombatFlags &= ~0x03080018u;
    FieldAt<float>(p, 0x700) = -1.0f;
    FieldAt<float>(p, 0x714) = -1.0f;
#endif
}

// ---------------------------------------------------------------------------
// Proc 171: 0x005ac1b0 (PDB: 0x005aeab0 / ?playerProcessCombatLock@@YAXXZ)
// ---------------------------------------------------------------------------
void playerProcessCombatLock()
{
    const uint32_t curState = GetCurrentPlayerStateId();
    if (curState == 0x20 || curState == 0) {
        if ((gPlayer->uCombatFlags & 0x03000000u) != 0) {
            playerInvEndCombatMode();
        }
        return;
    }

    int desiredMode = 0;
    if (curState == 0x2f) {
        desiredMode = 1;
    } else if ((GameFlags() & 0x80000000u) != 0) {
        desiredMode = 0;
    } else {
        desiredMode = static_cast<int>(Retail_GetGameValue(0x11));
    }

    Player* p = gPlayer;
    const signed char prevMode = FieldAt<signed char>(p, 0x3e6);
    if (static_cast<int>(prevMode) != desiredMode) {
        FieldAt<signed char>(p, 0x3e6) = static_cast<signed char>(desiredMode);
        FieldAt<float>(gPlayer, 0x4cc) = -1.0f;
        FieldAt<uint32_t>(gPlayer, 0x4d4) = 0;

        switch (desiredMode) {
        case 0:
            Retail_SenseSetBaseRuleSet(CombatSenseManager(), 0, FieldAt<void*>(playerData, 0x428));
            Retail_SenseUnlockType(CombatSenseManager(), 0);
            Retail_SenseSetBaseRuleSet(CombatSenseManager(), 1, FieldAt<void*>(playerData, 0x42c));
            Retail_SenseUnlockType(CombatSenseManager(), 1);
            break;
        case 1:
        case 2:
            Retail_SenseSetBaseRuleSet(CombatSenseManager(), 0, FieldAt<void*>(playerData, 0x3e8));
            Retail_SenseClearType(CombatSenseManager(), 0);
            Retail_SenseResetReticle(FieldAt<void*>(gPlayer, 0x538));
            break;
        case 3:
            if ((gPlayer->uCombatFlags & 0x03000000u) != 0) {
                playerInvEndCombatMode();
            }
            if ((GameFlags() & 0x40000000u) != 0) {
                Retail_SenseSetBaseRuleSet(CombatSenseManager(), 0, FieldAt<void*>(playerData, 0x420));
            } else {
                Retail_SenseSetBaseRuleSet(CombatSenseManager(), 0, FieldAt<void*>(playerData, 0x41c));
            }
            break;
        default:
            break;
        }
    } else if (prevMode == 3) {
        if ((GameFlags() & 0x40000000u) != 0) {
            Retail_SenseSetBaseRuleSet(CombatSenseManager(), 0, FieldAt<void*>(playerData, 0x420));
        } else {
            Retail_SenseSetBaseRuleSet(CombatSenseManager(), 0, FieldAt<void*>(playerData, 0x41c));
        }
    }

    p = gPlayer;
    if (FieldAt<uint8_t>(p, 0x3e6) == 0 && FieldAt<uint8_t>(p, 0x490) != 0) {
        const uint32_t topState = GetCurrentPlayerTopStateId();
        if (topState != 0x18 && topState != 0x21 && (p->uCombatFlags & 0x30000000u) == 0) {
            playerClearForcedTarget();
        }
    }

    SenseTarget* target = playerGetTarget();
    Instance* targetInst = target ? Retail_ResolveInstanceRef(RawBytes(target) + 0x04) : nullptr;

    p = gPlayer;
    const uint8_t mode = FieldAt<uint8_t>(p, 0x3e6);
    if (mode == 3 || mode == 0) {
        const uint32_t cf = p->uCombatFlags;
        if ((cf & 0x02000000u) != 0) {
            if (!target) {
                playerInvEnterIndicatorMode();
            }
        } else if ((cf & 0x01000000u) != 0) {
            if (target) {
                playerInvEnterLockMode();
            }
        }
    }

    p = gPlayer;
    bool obstructedOrOutOfRange = false;
    if (target) {
        if ((p->uCombatFlags & 0x02000000u) != 0) {
            const bool inRange = Retail_SenseIsTargetInRange(CombatSenseManager(), 0);
            const bool obstructed = inRange && Retail_SenseIsTargetObstructed(CombatSenseManager(), 0) &&
                ((gPlayer->uCombatFlags & 0x40000u) == 0);
            if (!inRange || obstructed) {
                p = gPlayer;
                if (FieldAt<float>(p, 0x714) == 0.0f) {
                    Retail_SenseSetLockTarget(CombatSenseManager(), 0, nullptr);
                    FieldAt<float>(gPlayer, 0x714) = -1.0f;
                } else if (FieldAt<float>(p, 0x714) < 0.0f) {
                    FieldAt<float>(p, 0x714) = static_cast<float>(FieldAt<int16_t>(playerData, 0x344));
                }
                obstructedOrOutOfRange = true;
            }
        }

        p = gPlayer;
        if (FieldAt<float>(p, 0x6fc) > 0.0f) {
            if (!targetInst) {
                FieldAt<float>(p, 0x6fc) = -1.0f;
                playerClearForcedTarget();
                SenseTarget* newT = Retail_SenseGetBestTarget(CombatSenseManager(), 0);
                if (newT) {
                    Retail_ResolveInstanceRef(RawBytes(newT) + 0x04);
                }
            }
        } else if (FieldAt<float>(p, 0x6fc) == 0.0f) {
            p->uCombatFlags &= ~0x10u;
            FieldAt<float>(gPlayer, 0x6fc) = -1.0f;
            playerClearForcedTarget();
            SenseTarget* newT = Retail_SenseGetBestTarget(CombatSenseManager(), 0);
            if (newT) {
                Retail_ResolveInstanceRef(RawBytes(newT) + 0x04);
            }
        }
    } else {
        if (FieldAt<float>(p, 0x6fc) == 0.0f) {
            FieldAt<float>(p, 0x6fc) = -1.0f;
            playerClearForcedTarget();
        }
    }

    if (!obstructedOrOutOfRange) {
        FieldAt<float>(gPlayer, 0x714) = -1.0f;
    }

    if ((gPlayer->uCombatFlags & 0x02000000u) != 0) {
        Retail_HUDNotifyCombatLock();
    }

    cdc::Vector3 rStick = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    if (InputDeviceReadyFlag() != 0) {
        rStick.x = Retail_InputGetAxis(InputDevicePtr(), 2);
        if (InputDeviceReadyFlag() != 0) {
            rStick.y = Retail_InputGetAxis(InputDevicePtr(), 3);
        }
    }

    p = gPlayer;
    const uint32_t cf = p->uCombatFlags;
    const bool canSwitchTarget =
        ((cf & 0x02000000u) != 0 || (FieldAt<uint16_t>(playerData, 0x38e) != 0 && (cf & 0x01000000u) != 0)) &&
        FieldAt<uint8_t>(p, 0x3e6) != 0;

    if (!canSwitchTarget) {
        if (Vec3LengthSq(rStick) > 1e-12f) {
            gPlayer->uCombatFlags &= ~0x18u;
            FieldAt<float>(gPlayer, 0x700) = -1.0f;
        }
        return;
    }

    const float stickMag = Vec3Length2D(rStick);
    if ((cf & 0x10u) != 0) {
        if (stickMag == 0.0f) {
            FieldAt<float>(p, 0x700) = -1.0f;
            gPlayer->uCombatFlags &= ~0x10u;
        }
    } else if ((cf & 0x08u) != 0) {
        if (stickMag < FieldAt<float>(playerData, 0x394)) {
            p->uCombatFlags |= 0x10u;
            gPlayer->uCombatFlags &= ~0x08u;
            if ((gPlayer->uCombatFlags & 0x40000u) != 0) {
                SenseTarget** lockPtr = FieldAt<SenseTarget**>(gPlayer, 0x4c0);
                SenseTarget* lockT = lockPtr ? *lockPtr : nullptr;
                Retail_SenseSetLockTarget(CombatSenseManager(), 0, lockT);
                playerInvEndLockCameraControl();
            }
            if (Retail_SenseSwitchTargetInDir(CombatSenseManager(), 0,
                    reinterpret_cast<const cdc::Vector3*>(RawBytes(gPlayer) + 0x4e0),
                    FieldAt<void*>(playerData, 0x408))) {
                void* sfx = FieldAt<void*>(playerData, 0x398);
                if (sfx) {
                    Retail_PlaySfx(sfx);
                }
                if ((gPlayer->uCombatFlags & 0x01000000u) != 0) {
                    playerInvEnterLockMode();
                }
            }
            Retail_SenseGetBestTarget(CombatSenseManager(), 0);
            if (FieldAt<float>(gPlayer, 0x6fc) >= 0.0f) {
                FieldAt<float>(gPlayer, 0x6fc) = -1.0f;
                playerClearForcedTarget();
            }
        } else if (FieldAt<float>(p, 0x700) == 0.0f) {
            p->uCombatFlags &= ~0x08u;
        }
    } else if (FieldAt<float>(p, 0x700) == 0.0f) {
        if (stickMag == 0.0f) {
            FieldAt<float>(p, 0x700) = -1.0f;
        }
    } else if (stickMag > 0.0f) {
        if (FieldAt<float>(p, 0x700) < 0.0f) {
            const float switchWin = static_cast<float>(FieldAt<uint16_t>(playerData, 0x38c));
            FieldAt<float>(p, 0x700) = switchWin;
            if ((gPlayer->uCombatFlags & 0x01000000u) != 0) {
                Retail_SenseSetLockDelay(CombatSenseManager(), 0, switchWin);
            }
        }
        if (stickMag >= FieldAt<float>(playerData, 0x390)) {
            cdc::Vector3 switchDir = rStick;
            Vec3Normalize2(switchDir);
            FieldAt<cdc::Vector3>(gPlayer, 0x4e0) = switchDir;
            if (FieldAt<uint8_t>(gPlayer, 0x3e6) == 3) {
                gPlayer->uCombatFlags |= 0x10u;
                if (Retail_SenseSwitchTargetInDir(CombatSenseManager(), 0,
                        reinterpret_cast<const cdc::Vector3*>(RawBytes(gPlayer) + 0x4e0),
                        FieldAt<void*>(playerData, 0x408))) {
                    void* sfx = FieldAt<void*>(playerData, 0x398);
                    if (sfx) {
                        Retail_PlaySfx(sfx);
                    }
                }
                Retail_SenseGetBestTarget(CombatSenseManager(), 0);
                if (FieldAt<float>(gPlayer, 0x6fc) >= 0.0f) {
                    FieldAt<float>(gPlayer, 0x6fc) = -1.0f;
                    playerClearForcedTarget();
                }
            } else {
                gPlayer->uCombatFlags |= 0x08u;
            }
        }
    }

    p = gPlayer;
    const uint32_t cf2 = p->uCombatFlags;
    if ((cf2 & 0x02000000u) != 0 && (FieldAt<uint8_t>(p, 0x3e6) == 1 || FieldAt<uint8_t>(p, 0x3e6) == 2)) {
        if (stickMag > 0.0f) {
            if ((cf2 & 0xc0000u) == 0) {
                playerInvStartLockCameraControl();
            }
        } else {
            p->uCombatFlags &= ~0x80000u;
            if ((gPlayer->uCombatFlags & 0x40000u) != 0 && FieldAt<float>(gPlayer, 0x710) == 0.0f) {
                FieldAt<float>(gPlayer, 0x710) = static_cast<float>(FieldAt<uint16_t>(playerData, 0x39c));
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Proc 172: 0x005aca30 (PDB: 0x005af330 / ?PickSequence@PrimAirAttachAnimTarget@@UAEXPAVAnimProcessor@@@Z)
// ---------------------------------------------------------------------------
void PrimAirAttachAnimTarget::PickSequence(AnimProcessor* proc)
{
    void* seq = mSequences[0];
    float blendU = 0.0f;
    if (playerVel.z > 0.0f) {
        blendU = (playerVel.z / maxUpwardVel) * (1.0f - zeroVelBlend) + zeroVelBlend;
    } else {
        blendU = (playerVel.z / maxDownwardVel) * zeroVelBlend + zeroVelBlend;
    }
    if (blendU > 1.0f) {
        blendU = 1.0f;
    } else if (blendU < 0.0f) {
        blendU = 0.0f;
    }

    const cdc::Vector3 zUp = MakeVec3(0.0f, 0.0f, 1.0f, 0.0f);
    const cdc::Vector3 sideAxis = Vec3Cross(primNormal, zUp);
    float blendV = std::fabs(Vec3Dot(sideAxis, playerVel)) / maxSideVel;
    if (blendV > 1.0f) {
        blendV = 1.0f;
    } else if (blendV < 0.0f) {
        blendV = 0.0f;
    }

    FieldAt<float>(proc, 0x130) = blendU;
    FieldAt<float>(proc, 0x134) = blendV;

    UpdateUserTransform(proc, destTNodePos, destTNodeFacing);
    Retail_AnimProcPlaySequence(proc, seq);
}

// ---------------------------------------------------------------------------
// Proc 173: 0x005acbd0 (PDB: 0x005af4d0 / ?PickSequence@HPoleAirAttachAnimTarget@@UAEXPAVAnimProcessor@@@Z)
// ---------------------------------------------------------------------------
void HPoleAirAttachAnimTarget::PickSequence(AnimProcessor* proc)
{
    void* seq = mSequences[0];
    float blendU = 0.0f;
    if (playerVel.z > 0.0f) {
        blendU = (playerVel.z / maxUpwardVel) * (1.0f - zeroVelBlend) + zeroVelBlend;
    } else {
        blendU = (playerVel.z / maxDownwardVel) * zeroVelBlend + zeroVelBlend;
    }
    if (blendU > 1.0f) {
        blendU = 1.0f;
    } else if (blendU < 0.0f) {
        blendU = 0.0f;
    }

    const cdc::Vector3 zUp = MakeVec3(0.0f, 0.0f, 1.0f, 0.0f);
    const cdc::Vector3 sideAxis = Vec3Cross(primNormal, zUp);
    float blendV = std::fabs(Vec3Dot(sideAxis, playerVel)) / maxSideVel;
    if (blendV > 1.0f) {
        blendV = 1.0f;
    } else if (blendV < 0.0f) {
        blendV = 0.0f;
    }

    FieldAt<float>(proc, 0x130) = blendU;
    FieldAt<float>(proc, 0x134) = blendV;

    alignas(16) uint8_t animDataA[0x40]{};
    alignas(16) uint8_t animDataB[0x40]{};
    cdc::Matrix nodeMat{};
    cdc::Vector3 nodePos{};

    Retail_AnimSeqGetAnimData(seq, animDataA, 0);
    Retail_AnimCalcNodeTransform(proc, animDataA, &nodeMat, &nodePos, 0x53, 0, 0);
    Retail_AnimSeqGetAnimData(seq, animDataB, 0);

    const cdc::Vector3 negNodePos = MakeVec3(-nodePos.x, -nodePos.y, -nodePos.z, -nodePos.w);
    const cdc::Vector3 targetWorldPos = MatrixMulVec3x4(hPoleMat, negNodePos);

    UpdateUserTransform(proc, targetWorldPos, destTNodeFacing);
    Retail_AnimProcPlaySequence(proc, seq);
}

// ---------------------------------------------------------------------------
// Proc 174: 0x005ace00 (PDB: 0x005af700 / ?PLAYER_WorldToLocal@@YA?AVVector3@cdc@@ABV12@@Z)
// ---------------------------------------------------------------------------
cdc::Vector3 PLAYER_WorldToLocal(const cdc::Vector3& worldVec)
{
    const cdc::Euler& instEuler = FieldAt<cdc::Euler>(s_playerInstance, 0x30);
    const cdc::Matrix rotMat = MatrixFromEuler(instEuler);
    const cdc::Matrix invRot = MatrixTranspose3x3(rotMat);
    return MatrixMulVec3x3(invRot, worldVec);
}

// ---------------------------------------------------------------------------
// Proc 175: 0x005ace70 (PDB: 0x005af770 / ?PLAYER_LocalToWorld@@YA?AVVector3@cdc@@ABV12@@Z)
// ---------------------------------------------------------------------------
cdc::Vector3 PLAYER_LocalToWorld(const cdc::Vector3& localVec)
{
    const cdc::Euler& instEuler = FieldAt<cdc::Euler>(s_playerInstance, 0x30);
    const cdc::Matrix rotMat = MatrixFromEuler(instEuler);
    return MatrixMulVec3x3(rotMat, localVec);
}

// ---------------------------------------------------------------------------
// Proc 176: 0x005aced0 (PDB: 0x005af7d0 / ?playerInvGrappleBlingProcess@@YAXXZ)
// ---------------------------------------------------------------------------
void playerInvGrappleBlingProcess()
{
    Player* p = gPlayer;
    if (FieldAt<uint8_t>(p, 0x751) == 0) {
        FieldAt<float>(p, 0x504) = 0.0f;
        FieldAt<SenseTarget*>(gPlayer, 0x500) = nullptr;
        return;
    }

    SenseTarget* target = Retail_SenseGetBestTarget(CombatSenseManager(), 2);
    p = gPlayer;
    if (!target) {
        FieldAt<float>(p, 0x504) = 0.0f;
        FieldAt<SenseTarget*>(gPlayer, 0x500) = nullptr;
        return;
    }

    if (target != FieldAt<SenseTarget*>(p, 0x500)) {
        FieldAt<float>(p, 0x504) = FieldAt<float>(playerData, 0x7d8);
        FieldAt<SenseTarget*>(gPlayer, 0x500) = target;
        return;
    }

    if (FieldAt<float>(p, 0x504) > 0.0f) {
        FieldAt<float>(p, 0x504) -= FrameDeltaTime();
        if (FieldAt<float>(gPlayer, 0x504) <= 0.0f) {
            FieldAt<float>(gPlayer, 0x504) = FieldAt<float>(playerData, 0x7dc);
            Object* blingObj = GrappleBlingObject();
            if (blingObj) {
                Instance* blingInst = Retail_SpawnEffectInstance(s_playerInstance, blingObj, 0, 1);
                if (blingInst) {
                    cdc::Vector3* pos = reinterpret_cast<cdc::Vector3*>(RawBytes(blingInst) + 0x10);
                    Retail_SenseGetTargetWorldPos(CombatSenseManager(), 2, pos);
                    FieldAt<cdc::Vector3>(blingInst, 0x20) = *pos;

                    const int seg = static_cast<int>(FieldAt<signed char>(blingInst, 0x91));
                    uint8_t* matCur = FieldAt<uint8_t*>(blingInst, 0x80);
                    if (matCur) {
                        Retail_MatrixSetTranslation(reinterpret_cast<cdc::Matrix*>(matCur + (seg << 6)), pos);
                    }
                    uint8_t* matPrev = FieldAt<uint8_t*>(blingInst, 0x84);
                    if (matPrev) {
                        Retail_MatrixSetTranslation(reinterpret_cast<cdc::Matrix*>(matPrev + (seg << 6)), pos);
                    }
                }
            }
        }
    }

    FieldAt<SenseTarget*>(gPlayer, 0x500) = target;
}

// ---------------------------------------------------------------------------
// External retail engine helpers & globals for playerlib.obj Part 3
// ---------------------------------------------------------------------------
namespace {

struct RagdollParams {
    float f00;           // 0x00 (0.05f)
    float f04;           // 0x04 (0.005f)
    uint8_t b08;         // 0x08 (1)
    uint8_t pad09[3];    // 0x09..0x0b
    void* worldPtr;      // 0x0c (*(void**)0x1116f50)
    float f10;           // 0x10 (4.0f)
    uint32_t u14;        // 0x14 (0)
    float f18;           // 0x18 (0.01f)
    float f1c;           // 0x1c (0.05f)
    int32_t i20;         // 0x20 (10)
    int32_t i24;         // 0x24 (6)
    Instance* owner;     // 0x28
};
static_assert(sizeof(RagdollParams) == 0x2c, "RagdollParams size mismatch");

struct alignas(16) RagdollBoneParams {
    cdc::Vector3 startPos;     // 0x00
    cdc::Vector3 endPos;       // 0x10
    cdc::Vector3 jointAnchor;  // 0x20
    cdc::Vector3 jointAxis1;   // 0x30
    cdc::Vector3 jointAxis2;   // 0x40
    cdc::Vector3 linVel;       // 0x50
    cdc::Vector3 angVel;       // 0x60
    float radius;              // 0x70
    float damping;             // 0x74
    float restitution;         // 0x78
    int32_t parentBoneIdx;     // 0x7c
    float mass;                // 0x80
    int32_t jointType;         // 0x84
    float limit0;              // 0x88
    float limit1;              // 0x8c
    float limit2;              // 0x90
    float limit3;              // 0x94
    float jointStrength;       // 0x98
    Instance* owner;           // 0x9c
    void* userData;            // 0xa0
    uint32_t padA4[3];         // 0xa4..0xaf (alignment padding)
};
static_assert(offsetof(RagdollBoneParams, radius) == 0x70, "RagdollBoneParams::radius offset mismatch");
static_assert(offsetof(RagdollBoneParams, userData) == 0xa0, "RagdollBoneParams::userData offset mismatch");

#ifdef TRL_USE_RETAIL_GLOBALS
inline void*& RagdollWorldPtr() { return *reinterpret_cast<void**>(0x01116f50u); }
inline const uint8_t* RagdollSegTable() { return reinterpret_cast<const uint8_t*>(0x00f05ea4u); }
inline float& RagdollDamp0() { return *reinterpret_cast<float*>(0x00f17778u); }
inline float& RagdollDamp1() { return *reinterpret_cast<float*>(0x00f17774u); }
inline float& RagdollDamp2() { return *reinterpret_cast<float*>(0x00f17770u); }
inline float& RagdollDamp3() { return *reinterpret_cast<float*>(0x00f1776cu); }
inline float& RagdollDamp4() { return *reinterpret_cast<float*>(0x00f17768u); }
inline float& RagdollDamp5() { return *reinterpret_cast<float*>(0x00f17764u); }
inline float& RagdollDamp6() { return *reinterpret_cast<float*>(0x00f17760u); }
inline float& RagdollDamp7() { return *reinterpret_cast<float*>(0x00f1775cu); }
inline float& RagdollDampFoot() { return *reinterpret_cast<float*>(0x01118700u); }
inline uint8_t& GameModeByte() { return *reinterpret_cast<uint8_t*>(0x010e5393u); }
inline uint8_t& SavedHealthPackCount() { return *reinterpret_cast<uint8_t*>(0x011186fcu); }
inline uint8_t& GrappleBlingUsedFlag() { return *reinterpret_cast<uint8_t*>(0x011186fdu); }
inline SInvList& CheatInvList() { return *reinterpret_cast<SInvList*>(0x011186f0u); }
inline uint8_t* DefaultSaveInvData() { return reinterpret_cast<uint8_t*>(0x00f17660u); }
inline uint32_t& GlobalInputFlags() { return *reinterpret_cast<uint32_t*>(0x010e52ccu); }
inline void*& InputManagerPtr() { return *reinterpret_cast<void**>(0x011015c0u); }
inline void*& GrappleTargetGlobalPtr() { return *reinterpret_cast<void**>(0x011174a0u); }
inline void*& HandlePoolFreeList() { return *reinterpret_cast<void**>(0x0115a528u); }
#else
static void* g_ragdollWorldStorage = nullptr;
static const uint8_t g_ragdollSegTableStorage[16] = {
    0x01, 0x03, 0x04, 0x3b, 0x50, 0x3c, 0x51, 0x3d,
    0x52, 0x65, 0x69, 0x66, 0x6a, 0x67, 0x6b, 0xff
};
static float g_ragdollDamp0Storage = 2.75f;
static float g_ragdollDamp1Storage = 2.0f;
static float g_ragdollDamp2Storage = 1.0f;
static float g_ragdollDamp3Storage = 4.0f;
static float g_ragdollDamp4Storage = 10.0f;
static float g_ragdollDamp5Storage = 3.0f;
static float g_ragdollDamp6Storage = 1.0f;
static float g_ragdollDamp7Storage = 5.0f;
static float g_ragdollDampFootStorage = 0.0f;
static uint8_t g_gameModeByteStorage = 0;
static uint8_t g_savedHealthPackCountStorage = 0;
static uint8_t g_grappleBlingUsedFlagStorage = 0;
static SInvList g_cheatInvListStorage{};
static uint8_t g_defaultSaveInvDataStorage[16]{};
static uint32_t g_globalInputFlagsStorage = 0;
static void* g_inputManagerStorage = nullptr;
static void* g_grappleTargetGlobalStorage = nullptr;
static void* g_handlePoolFreeListStorage = nullptr;
inline void*& RagdollWorldPtr() { return g_ragdollWorldStorage; }
inline const uint8_t* RagdollSegTable() { return g_ragdollSegTableStorage; }
inline float& RagdollDamp0() { return g_ragdollDamp0Storage; }
inline float& RagdollDamp1() { return g_ragdollDamp1Storage; }
inline float& RagdollDamp2() { return g_ragdollDamp2Storage; }
inline float& RagdollDamp3() { return g_ragdollDamp3Storage; }
inline float& RagdollDamp4() { return g_ragdollDamp4Storage; }
inline float& RagdollDamp5() { return g_ragdollDamp5Storage; }
inline float& RagdollDamp6() { return g_ragdollDamp6Storage; }
inline float& RagdollDamp7() { return g_ragdollDamp7Storage; }
inline float& RagdollDampFoot() { return g_ragdollDampFootStorage; }
inline uint8_t& GameModeByte() { return g_gameModeByteStorage; }
inline uint8_t& SavedHealthPackCount() { return g_savedHealthPackCountStorage; }
inline uint8_t& GrappleBlingUsedFlag() { return g_grappleBlingUsedFlagStorage; }
inline SInvList& CheatInvList() { return g_cheatInvListStorage; }
inline uint8_t* DefaultSaveInvData() { return g_defaultSaveInvDataStorage; }
inline uint32_t& GlobalInputFlags() { return g_globalInputFlagsStorage; }
inline void*& InputManagerPtr() { return g_inputManagerStorage; }
inline void*& GrappleTargetGlobalPtr() { return g_grappleTargetGlobalStorage; }
inline void*& HandlePoolFreeList() { return g_handlePoolFreeListStorage; }
#endif

inline void Retail_ProxyAllocInit()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x005d9a00u)();
#endif
}

inline void* Retail_ProxyAlloc(size_t sz)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    if (!ProxyAllocInitFlag()) {
        Retail_ProxyAllocInit();
    }
    void* alloc = ProxyAllocatorPtr();
    using AllocFn = void*(__thiscall*)(void*, size_t, int);
    void** vt = *reinterpret_cast<void***>(alloc);
    return reinterpret_cast<AllocFn>(vt[0x34 / 4])(alloc, sz, 0);
#else
    return ::operator new(sz);
#endif
}

inline void Retail_ProxyFree(void* ptr)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    if (!ProxyAllocInitFlag()) {
        Retail_ProxyAllocInit();
    }
    void* alloc = ProxyAllocatorPtr();
    using FreeFn = void(__thiscall*)(void*, void*);
    void** vt = *reinterpret_cast<void***>(alloc);
    reinterpret_cast<FreeFn>(vt[0x38 / 4])(alloc, ptr);
#else
    ::operator delete(ptr);
#endif
}

inline void* Retail_RagdollInstanceCtor(void* mem, const uint8_t* segTable)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void*(__thiscall*)(void*, const uint8_t*);
    return reinterpret_cast<Fn>(0x0048e980u)(mem, segTable);
#else
    std::memset(mem, 0, 0x130);
    (void)segTable;
    return mem;
#endif
}

inline void Retail_RagdollInstanceDtor(void* ragdollInst)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x004560c0u)(ragdollInst);
#else
    (void)ragdollInst;
#endif
}

inline void Retail_RagdollInitParams(void* ragdoll, const RagdollParams* params)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, const RagdollParams*);
    reinterpret_cast<Fn>(0x0051d170u)(ragdoll, params);
#else
    (void)ragdoll; (void)params;
#endif
}

inline int Retail_RagdollAddBone(void* ragdoll, const RagdollBoneParams* bone)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int(__thiscall*)(void*, const RagdollBoneParams*);
    return reinterpret_cast<Fn>(0x0051d5b0u)(ragdoll, bone);
#else
    (void)ragdoll; (void)bone;
    return -1;
#endif
}

inline void* Retail_RagdollGetBody(void* ragdoll, int boneIdx)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void*(__thiscall*)(void*, int);
    return reinterpret_cast<Fn>(0x0051d1e0u)(ragdoll, boneIdx);
#else
    (void)ragdoll; (void)boneIdx;
    return nullptr;
#endif
}

inline void Retail_RagdollInit(void* ragdoll, const cdc::Vector3* positions, const cdc::Quat* quats)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, const cdc::Vector3*, const cdc::Quat*);
    reinterpret_cast<Fn>(0x0051d1f0u)(ragdoll, positions, quats);
#else
    (void)ragdoll; (void)positions; (void)quats;
#endif
}

inline void Retail_CharacterProxyDisable(void* proxy)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x005501f0u)(proxy);
#else
    (void)proxy;
#endif
}

inline cdc::Quat Retail_QuatFromMatrix(const cdc::Matrix* mat)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    cdc::Quat q{};
    using Fn = void(__thiscall*)(cdc::Quat*, const cdc::Matrix*);
    reinterpret_cast<Fn>(0x005ded10u)(&q, mat);
    return q;
#else
    return QuatFromMatrix(*mat);
#endif
}

inline int Retail_AnimProcGetAnimId(void* animProc)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x004707f0u)(animProc);
#else
    (void)animProc;
    return -1;
#endif
}

inline void Retail_AnimProcPlayBlendSimple(void* animProc, void* animData, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, void*, int);
    reinterpret_cast<Fn>(0x00477150u)(animProc, animData, flag);
#else
    (void)animProc; (void)animData; (void)flag;
#endif
}

inline void Retail_AnimProcClear(void* animProc, void* emptyBlend, int a3, int a4, int a5, int a6, int a7, int a8)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, void*, int, int, int, int, int, int);
    reinterpret_cast<Fn>(0x00477060u)(animProc, emptyBlend, a3, a4, a5, a6, a7, a8);
#else
    (void)animProc; (void)emptyBlend; (void)a3; (void)a4; (void)a5; (void)a6; (void)a7; (void)a8;
#endif
}

inline float Retail_AnimProcGetCurTime(void* animProc)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x00470840u)(animProc);
#else
    (void)animProc;
    return 0.0f;
#endif
}

inline void* Retail_AnimProcGetCurAnim(void* animProc)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void*(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x00470860u)(animProc);
#else
    (void)animProc;
    return nullptr;
#endif
}

inline bool Retail_AnimProcIsDone(void* animProc, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__thiscall*)(void*, int);
    return reinterpret_cast<Fn>(0x004708a0u)(animProc, flag);
#else
    (void)animProc; (void)flag;
    return false;
#endif
}

inline void Retail_DrawReticleQuad(void* ctx, float x, float y, float w, float h, int texslot, uint32_t color, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, float, float, float, float, int, uint32_t, int);
    reinterpret_cast<Fn>(0x00454290u)(ctx, x, y, w, h, texslot, color, flag);
#else
    (void)ctx; (void)x; (void)y; (void)w; (void)h; (void)texslot; (void)color; (void)flag;
#endif
}

inline void Retail_HUDNotifyWeaponChange()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x00453db0u)(reinterpret_cast<void*>(0x00f150e0u));
#endif
}

inline void Retail_SenseUpdate(void* senseMgr, float dt)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, float);
    reinterpret_cast<Fn>(0x0059c4f0u)(senseMgr, dt);
#else
    (void)senseMgr; (void)dt;
#endif
}

inline SenseTarget* Retail_SenseFindTargetByRule(void* senseMgr, uint32_t senseType, void* ruleBlock, int flag)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = SenseTarget*(__thiscall*)(void*, uint32_t, void*, int);
    return reinterpret_cast<Fn>(0x0059d580u)(senseMgr, senseType, ruleBlock, flag);
#else
    (void)senseMgr; (void)senseType; (void)ruleBlock; (void)flag;
    return nullptr;
#endif
}

inline SenseTarget* Retail_SenseFindTargetForInstance(void* senseMgr, Instance* inst, uint32_t senseType)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = SenseTarget*(__thiscall*)(void*, Instance*, uint32_t);
    return reinterpret_cast<Fn>(0x00562ff0u)(senseMgr, inst, senseType);
#else
    (void)senseMgr; (void)inst; (void)senseType;
    return nullptr;
#endif
}

inline void Retail_CombatReticleSetHasTarget(void* reticle, bool hasTarget)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, bool);
    reinterpret_cast<Fn>(0x00564120u)(reticle, hasTarget);
#else
    (void)reticle; (void)hasTarget;
#endif
}

inline void Retail_CombatReticleProcess(void* reticle)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(0x00589ae0u)(reticle);
#else
    (void)reticle;
#endif
}

inline bool Retail_GrappleCanUse(Instance* inst)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)(Instance*);
    return reinterpret_cast<Fn>(0x00565fc0u)(inst);
#else
    (void)inst;
    return false;
#endif
}

inline void Retail_GrapplePrepare()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)();
    reinterpret_cast<Fn>(0x00565eb0u)();
#endif
}

inline void* Retail_InstanceGetComponent(Instance* inst, int compId)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void*(__cdecl*)(Instance*, int);
    return reinterpret_cast<Fn>(0x00527910u)(inst, compId);
#else
    (void)inst; (void)compId;
    return nullptr;
#endif
}

inline void Retail_GrappleUpdateAttached(void* playerData)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(void*);
    reinterpret_cast<Fn>(0x0057c3f0u)(playerData);
#else
    (void)playerData;
#endif
}

inline bool Retail_GrappleShouldStartSwing(PlayerData* pd)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)(PlayerData*);
    return reinterpret_cast<Fn>(0x005677f0u)(pd);
#else
    (void)pd;
    return false;
#endif
}

inline void Retail_InterpoBlendSetYaw(void* interpo, float yaw, int a3, int a4)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, float, int, int);
    reinterpret_cast<Fn>(0x00573760u)(interpo, yaw, a3, a4);
#else
    (void)interpo; (void)yaw; (void)a3; (void)a4;
#endif
}

inline int Retail_InterpoBlendGetMode(void* interpo)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = int(__thiscall*)(void*);
    return reinterpret_cast<Fn>(0x00561cf0u)(interpo);
#else
    (void)interpo;
    return 0;
#endif
}

inline bool Retail_SaveIsReplayMode()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x005be820u)();
#else
    return false;
#endif
}

inline void Retail_PlaySfxAtPos(const cdc::Vector3* pos, void* sfxChoice)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__cdecl*)(const cdc::Vector3*, void*);
    reinterpret_cast<Fn>(0x005c5690u)(pos, sfxChoice);
#else
    (void)pos; (void)sfxChoice;
#endif
}

inline float Retail_CameraGetAccurateAimBlend(void* cam)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = float(__cdecl*)(void*);
    return reinterpret_cast<Fn>(0x00486780u)(cam);
#else
    (void)cam;
    return 0.0f;
#endif
}

inline bool Retail_CheckInputButton(uint32_t offset, uint8_t mask)
{
    if (!InputDeviceReadyFlag()) {
        return false;
    }
    void* mgr = InputManagerPtr();
    if (!mgr) {
        return false;
    }
    void* devPtr = FieldAt<void*>(mgr, 0x18);
    void* dev = FieldAt<void*>(devPtr, 0x00);
    const uint32_t state = FieldAt<uint32_t>(dev, offset);
    return (static_cast<uint8_t>(state) & mask) == mask;
}

inline bool Retail_CheckInputButtonAny(uint32_t offset, uint8_t mask)
{
    if (!InputDeviceReadyFlag()) {
        return false;
    }
    void* mgr = InputManagerPtr();
    if (!mgr) {
        return false;
    }
    void* devPtr = FieldAt<void*>(mgr, 0x18);
    void* dev = FieldAt<void*>(devPtr, 0x00);
    const uint32_t state = FieldAt<uint32_t>(dev, offset);
    return (static_cast<uint8_t>(state) & mask) != 0;
}

inline void Retail_ReleaseHandleRef(void** handleSlot)
{
    void* node = *handleSlot;
    if (node) {
        int32_t& refCount = FieldAt<int32_t>(node, 0x04);
        --refCount;
        if (refCount == 0) {
            FieldAt<void*>(node, 0x00) = HandlePoolFreeList();
            HandlePoolFreeList() = node;
        }
    }
    *handleSlot = nullptr;
}

inline void Retail_SetInstanceAttachedMatrix(Instance* inst, const cdc::Matrix* mat)
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void(__thiscall*)(void*, const cdc::Matrix*);
    reinterpret_cast<Fn>(0x00402620u)(RawBytes(inst) + 0x110, mat);
#else
    (void)inst; (void)mat;
#endif
}

inline cdc::Matrix MatrixInvertOrthonormal(const cdc::Matrix& m)
{
    cdc::Matrix inv{};
    inv.col0.x = m.col0.x; inv.col0.y = m.col1.x; inv.col0.z = m.col2.x; inv.col0.w = 0.0f;
    inv.col1.x = m.col0.y; inv.col1.y = m.col1.y; inv.col1.z = m.col2.y; inv.col1.w = 0.0f;
    inv.col2.x = m.col0.z; inv.col2.y = m.col1.z; inv.col2.z = m.col2.z; inv.col2.w = 0.0f;
    inv.col3.x = -(m.col3.x * inv.col0.x + m.col3.y * inv.col1.x + m.col3.z * inv.col2.x);
    inv.col3.y = -(m.col3.x * inv.col0.y + m.col3.y * inv.col1.y + m.col3.z * inv.col2.y);
    inv.col3.z = -(m.col3.x * inv.col0.z + m.col3.y * inv.col1.z + m.col3.z * inv.col2.z);
    inv.col3.w = 1.0f;
    return inv;
}

inline cdc::Matrix MatrixMul4x4(const cdc::Matrix& a, const cdc::Matrix& b)
{
    cdc::Matrix out{};
    auto mulCol = [&](const cdc::Vector& c) -> cdc::Vector {
        cdc::Vector r;
        r.x = a.col0.x * c.x + a.col1.x * c.y + a.col2.x * c.z + a.col3.x * c.w;
        r.y = a.col0.y * c.x + a.col1.y * c.y + a.col2.y * c.z + a.col3.y * c.w;
        r.z = a.col0.z * c.x + a.col1.z * c.y + a.col2.z * c.z + a.col3.z * c.w;
        r.w = a.col0.w * c.x + a.col1.w * c.y + a.col2.w * c.z + a.col3.w * c.w;
        return r;
    };
    out.col0 = mulCol(b.col0);
    out.col1 = mulCol(b.col1);
    out.col2 = mulCol(b.col2);
    out.col3 = mulCol(b.col3);
    return out;
}

inline cdc::Vector3 Vec3Normalize(const cdc::Vector3& v)
{
    const float lenSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (lenSq > 0.0f) {
        const float inv = 1.0f / std::sqrt(lenSq);
        return MakeVec3(v.x * inv, v.y * inv, v.z * inv);
    }
    return MakeVec3(0.0f, 0.0f, 0.0f);
}

} // namespace

// ---------------------------------------------------------------------------
// Proc 177: 0x005ad050 (PDB: 0x005af950 / ?playerDeactivateRagdoll@@YAX_N@Z)
// ---------------------------------------------------------------------------
void playerDeactivateRagdoll(bool setFlags)
{
    Instance* inst = s_playerInstance;
    void* ragdollObj = FieldAt<void*>(inst, 0x25c);
    if (ragdollObj) {
        Retail_RagdollInstanceDtor(ragdollObj);
        Retail_ProxyFree(ragdollObj);
    }
    FieldAt<void*>(inst, 0x25c) = nullptr;
    if (setFlags) {
        FieldAt<uint32_t>(inst, 0xac) |= 0x40u;
        FieldAt<uint32_t>(inst, 0xa8) |= 0x20000000u;
    }
}

// ---------------------------------------------------------------------------
// Proc 178: 0x005ad0c0 (PDB: 0x005af9c0 / ?playerActivateRagdoll@@YAXXZ)
// ---------------------------------------------------------------------------
void playerActivateRagdoll()
{
    Instance* inst = s_playerInstance;
    if (FieldAt<void*>(inst, 0x25c) != nullptr) {
        return;
    }

    void* mem = Retail_ProxyAlloc(0x130);
    void* ragdollObj = mem ? Retail_RagdollInstanceCtor(mem, RagdollSegTable()) : nullptr;
    void* ragdoll = FieldAt<void*>(ragdollObj, 0x120);
    FieldAt<void*>(inst, 0x25c) = ragdollObj;

    RagdollParams params{};
    params.f00 = 0.05f;
    params.f04 = 0.005f;
    params.b08 = 1;
    params.worldPtr = RagdollWorldPtr();
    params.f10 = 4.0f;
    params.u14 = 0;
    params.f18 = 0.01f;
    params.f1c = 0.05f;
    params.i20 = 10;
    params.i24 = 6;
    params.owner = inst;
    Retail_RagdollInitParams(ragdoll, &params);

    const int modelIdx = static_cast<int>(FieldAt<signed char>(inst, 0xb0));
    Object* obj = FieldAt<Object*>(inst, 0x94);
    Model** modelList = FieldAt<Model**>(obj, 0x20);
    Model* model = modelList[modelIdx];

    cdc::Vector3 initPos[15]{};
    cdc::Quat initQuat[15]{};
    RagdollBoneParams bone{};

    auto addBoneEntry = [&](int slot, int segIdx, int& outBoneIdx) -> bool {
        void* userSlot = RawBytes(ragdollObj) + slot * 0x10;
        FieldAt<Instance*>(userSlot, 0x00) = inst;
        FieldAt<uint32_t>(userSlot, 0x04) = 0;
        bone.owner = inst;
        bone.userData = userSlot;
        outBoneIdx = Retail_RagdollAddBone(ragdoll, &bone);
        if (outBoneIdx == -1) {
            return false;
        }
        FieldAt<void*>(userSlot, 0x08) = Retail_RagdollGetBody(ragdoll, outBoneIdx);
        uint8_t* mats = FieldAt<uint8_t*>(inst, 0x80);
        initPos[slot] = FieldAt<cdc::Vector3>(mats, static_cast<size_t>(segIdx) * 0x40 + 0x30);
        initQuat[slot] = Retail_QuatFromMatrix(reinterpret_cast<const cdc::Matrix*>(mats + static_cast<size_t>(segIdx) * 0x40));
        return true;
    };

    // Bone 0: pelvis (seg 1 -> 3)
    int pelvisIdx = -1;
    bone.parentBoneIdx = -1;
    bone.mass = 7.7f;
    bone.jointType = 0;
    bone.startPos = GetBindPosePos(model, 1);
    bone.endPos = GetBindPosePos(model, 3);
    bone.radius = 37.5f;
    bone.damping = RagdollDamp0();
    bone.restitution = 0.4f;
    bone.linVel = ComputeLinearVelocity(1, 3);
    bone.angVel = ComputeAngularVelocity(1, 3);
    if (!addBoneEntry(0, 1, pelvisIdx)) {
        Instance* pInst = s_playerInstance;
        void* rObj = FieldAt<void*>(pInst, 0x25c);
        if (rObj) {
            Retail_RagdollInstanceDtor(rObj);
            Retail_ProxyFree(rObj);
        }
        FieldAt<void*>(pInst, 0x25c) = nullptr;
        return;
    }
    FieldAt<cdc::Vector3>(ragdollObj, 0x100) = bone.startPos;
    FieldAt<cdc::Vector3>(ragdollObj, 0x110) = MakeVec3(
        (bone.endPos.x - bone.startPos.x) * 0.5f,
        (bone.endPos.y - bone.startPos.y) * 0.5f,
        (bone.endPos.z - bone.startPos.z) * 0.5f);

    // Bone 1: torso (seg 3 -> 4)
    int torsoIdx = -1;
    bone.parentBoneIdx = pelvisIdx;
    bone.mass = 9.9f;
    bone.startPos = GetBindPosePos(model, 3);
    bone.endPos = GetBindPosePos(model, 4);
    bone.radius = 37.5f;
    bone.damping = RagdollDamp1();
    bone.restitution = 0.4f;
    bone.jointType = 3;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = Vec3Normalize(MakeVec3(0.0f, -0.1f, 1.0f));
    bone.limit0 = 0.52359879f;
    bone.limit1 = -0.78539819f;
    bone.limit2 = 0.78539819f;
    bone.jointStrength = 150.0f;
    bone.linVel = ComputeLinearVelocity(3, 4);
    bone.angVel = ComputeAngularVelocity(3, 4);
    if (!addBoneEntry(1, 3, torsoIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 2: head (seg 4 + (0,0,10) -> +(0,0,40))
    int headIdx = -1;
    bone.parentBoneIdx = torsoIdx;
    bone.mass = 3.3f;
    {
        const cdc::Vector3 bp4 = GetBindPosePos(model, 4);
        bone.startPos = MakeVec3(bp4.x, bp4.y, bp4.z + 10.0f);
        bone.endPos = MakeVec3(bone.startPos.x, bone.startPos.y, bone.startPos.z + 40.0f);
    }
    bone.radius = 30.0f;
    bone.damping = RagdollDamp2();
    bone.restitution = 0.2f;
    bone.jointType = 3;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = Vec3Normalize(MakeVec3(0.0f, 0.3f, 1.0f));
    bone.limit0 = 0.34906584f;
    bone.limit1 = -0.34906584f;
    bone.limit2 = 0.34906584f;
    bone.jointStrength = 30.0f;
    bone.linVel = ComputeLinearVelocity(4, 4);
    bone.angVel = MakeVec3(0.0f, 0.0f, 0.0f);
    if (!addBoneEntry(2, 4, headIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 3: left upper arm (seg 0x3b -> 0x3c)
    int lUpperArmIdx = -1;
    bone.parentBoneIdx = torsoIdx;
    bone.mass = 3.3f;
    bone.startPos = GetBindPosePos(model, 0x3b);
    bone.endPos = GetBindPosePos(model, 0x3c);
    bone.radius = 12.5f;
    bone.damping = RagdollDamp3();
    bone.restitution = 0.2f;
    bone.jointType = 3;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = Vec3Normalize(MakeVec3(0.5f, -0.5f, 0.0f));
    bone.limit0 = 1.22173047f;
    bone.limit1 = -1.57079637f;
    bone.limit2 = 1.22173047f;
    bone.jointStrength = 80.0f;
    bone.linVel = ComputeLinearVelocity(0x3b, 0x3c);
    bone.angVel = ComputeAngularVelocity(0x3b, 0x3c);
    if (!addBoneEntry(3, 0x3b, lUpperArmIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 4: right upper arm (seg 0x50 -> 0x51)
    int rUpperArmIdx = -1;
    bone.parentBoneIdx = torsoIdx;
    bone.mass = 3.3f;
    bone.startPos = GetBindPosePos(model, 0x50);
    bone.endPos = GetBindPosePos(model, 0x51);
    bone.radius = 12.5f;
    bone.damping = RagdollDamp3();
    bone.restitution = 0.2f;
    bone.jointType = 3;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = Vec3Normalize(MakeVec3(-0.5f, -0.5f, 0.0f));
    bone.limit0 = 1.22173047f;
    bone.limit1 = -1.22173047f;
    bone.limit2 = 1.57079637f;
    bone.jointStrength = 80.0f;
    bone.linVel = ComputeLinearVelocity(0x50, 0x51);
    bone.angVel = ComputeAngularVelocity(0x50, 0x51);
    if (!addBoneEntry(4, 0x50, rUpperArmIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 5: left forearm (seg 0x3c -> 0x3d)
    int lForearmIdx = -1;
    bone.parentBoneIdx = lUpperArmIdx;
    bone.mass = 1.65f;
    bone.startPos = GetBindPosePos(model, 0x3c);
    bone.endPos = GetBindPosePos(model, 0x3d);
    bone.radius = 10.0f;
    bone.damping = RagdollDamp4();
    bone.restitution = 0.2f;
    bone.jointType = 1;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = MakeVec3(0.0f, 0.0f, 1.0f);
    bone.limit1 = -2.18166161f;
    bone.limit2 = -0.08726646f;
    bone.jointStrength = 40.0f;
    bone.linVel = ComputeLinearVelocity(0x3c, 0x3d);
    bone.angVel = ComputeAngularVelocity(0x3c, 0x3d);
    if (!addBoneEntry(5, 0x3c, lForearmIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 6: right forearm (seg 0x51 -> 0x52)
    int rForearmIdx = -1;
    bone.parentBoneIdx = rUpperArmIdx;
    bone.mass = 1.65f;
    bone.startPos = GetBindPosePos(model, 0x51);
    bone.endPos = GetBindPosePos(model, 0x52);
    bone.radius = 10.0f;
    bone.damping = RagdollDamp4();
    bone.restitution = 0.2f;
    bone.jointType = 1;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = MakeVec3(0.0f, 0.0f, 1.0f);
    bone.limit1 = 0.08726646f;
    bone.limit2 = 2.18166161f;
    bone.jointStrength = 40.0f;
    bone.linVel = ComputeLinearVelocity(0x51, 0x52);
    bone.angVel = ComputeAngularVelocity(0x51, 0x52);
    if (!addBoneEntry(6, 0x51, rForearmIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 7: left hand (seg 0x3d -> 0x41)
    int lHandIdx = -1;
    bone.parentBoneIdx = lForearmIdx;
    bone.mass = 1.1f;
    bone.startPos = GetBindPosePos(model, 0x3d);
    bone.endPos = GetBindPosePos(model, 0x41);
    bone.radius = 11.25f;
    bone.damping = RagdollDamp5();
    bone.restitution = 0.05f;
    bone.jointType = 2;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = MakeVec3(0.0f, 0.0f, 1.0f);
    bone.jointAxis2 = MakeVec3(0.0f, -1.0f, 0.0f);
    bone.limit0 = -0.26179940f;
    bone.limit1 = 0.26179940f;
    bone.limit2 = -0.78539819f;
    bone.limit3 = 0.26179940f;
    bone.jointStrength = 10.0f;
    bone.linVel = ComputeLinearVelocity(0x3d, 0x41);
    bone.angVel = ComputeAngularVelocity(0x3d, 0x41);
    if (!addBoneEntry(7, 0x3d, lHandIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 8: right hand (seg 0x52 -> 0x56)
    int rHandIdx = -1;
    bone.parentBoneIdx = rForearmIdx;
    bone.mass = 1.1f;
    bone.startPos = GetBindPosePos(model, 0x52);
    bone.endPos = GetBindPosePos(model, 0x56);
    bone.radius = 11.25f;
    bone.damping = RagdollDamp5();
    bone.restitution = 0.05f;
    bone.jointType = 2;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = MakeVec3(0.0f, 0.0f, 1.0f);
    bone.jointAxis2 = MakeVec3(0.0f, -1.0f, 0.0f);
    bone.limit0 = -0.26179940f;
    bone.limit1 = 0.26179940f;
    bone.limit2 = -0.26179940f;
    bone.limit3 = 0.78539819f;
    bone.jointStrength = 10.0f;
    bone.linVel = ComputeLinearVelocity(0x52, 0x56);
    bone.angVel = ComputeAngularVelocity(0x52, 0x56);
    if (!addBoneEntry(8, 0x52, rHandIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 9: left thigh (seg 0x65 -> 0x66)
    int lThighIdx = -1;
    bone.parentBoneIdx = pelvisIdx;
    bone.mass = 6.05f;
    bone.startPos = GetBindPosePos(model, 0x65);
    bone.endPos = GetBindPosePos(model, 0x66);
    bone.radius = 20.0f;
    bone.damping = RagdollDamp6();
    bone.restitution = 0.2f;
    bone.jointType = 3;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = Vec3Normalize(MakeVec3(0.05f, -0.3f, -0.5f));
    bone.limit0 = 0.61086524f;
    bone.limit1 = -1.04719758f;
    bone.limit2 = 0.34906584f;
    bone.jointStrength = 80.0f;
    bone.linVel = ComputeLinearVelocity(0x65, 0x66);
    bone.angVel = ComputeAngularVelocity(0x65, 0x66);
    if (!addBoneEntry(9, 0x65, lThighIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 10: right thigh (seg 0x69 -> 0x6a)
    int rThighIdx = -1;
    bone.parentBoneIdx = pelvisIdx;
    bone.mass = 6.05f;
    bone.startPos = GetBindPosePos(model, 0x69);
    bone.endPos = GetBindPosePos(model, 0x6a);
    bone.radius = 20.0f;
    bone.damping = RagdollDamp6();
    bone.restitution = 0.2f;
    bone.jointType = 3;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = Vec3Normalize(MakeVec3(-0.05f, -0.3f, -0.5f));
    bone.limit0 = 0.61086524f;
    bone.limit1 = -0.34906584f;
    bone.limit2 = 1.04719758f;
    bone.jointStrength = 80.0f;
    bone.linVel = ComputeLinearVelocity(0x69, 0x6a);
    bone.angVel = ComputeAngularVelocity(0x69, 0x6a);
    if (!addBoneEntry(10, 0x69, rThighIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 11: left shin (seg 0x66 -> 0x67)
    int lShinIdx = -1;
    bone.parentBoneIdx = lThighIdx;
    bone.mass = 3.3f;
    bone.startPos = GetBindPosePos(model, 0x66);
    bone.endPos = GetBindPosePos(model, 0x67);
    bone.radius = 18.75f;
    bone.damping = RagdollDamp7();
    bone.restitution = 0.2f;
    bone.jointType = 1;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = MakeVec3(1.0f, 0.0f, 0.0f);
    bone.limit1 = -0.17453292f;
    bone.limit2 = 1.91986215f;
    bone.jointStrength = 50.0f;
    bone.linVel = ComputeLinearVelocity(0x66, 0x67);
    bone.angVel = ComputeAngularVelocity(0x66, 0x67);
    if (!addBoneEntry(11, 0x66, lShinIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 12: right shin (seg 0x6a -> 0x6b)
    int rShinIdx = -1;
    bone.parentBoneIdx = rThighIdx;
    bone.mass = 3.3f;
    bone.startPos = GetBindPosePos(model, 0x6a);
    bone.endPos = GetBindPosePos(model, 0x6b);
    bone.radius = 18.75f;
    bone.damping = RagdollDamp7();
    bone.restitution = 0.2f;
    bone.jointType = 1;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = MakeVec3(-1.0f, 0.0f, 0.0f);
    bone.limit1 = -1.91986215f;
    bone.limit2 = 0.17453292f;
    bone.jointStrength = 50.0f;
    bone.linVel = ComputeLinearVelocity(0x6a, 0x6b);
    bone.angVel = ComputeAngularVelocity(0x6a, 0x6b);
    if (!addBoneEntry(12, 0x6a, rShinIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 13: left foot (seg 0x67 -> 0x68)
    int lFootIdx = -1;
    bone.parentBoneIdx = lShinIdx;
    bone.mass = 1.65f;
    bone.startPos = GetBindPosePos(model, 0x67);
    bone.endPos = GetBindPosePos(model, 0x68);
    bone.radius = 18.75f;
    bone.damping = RagdollDampFoot();
    bone.restitution = 0.2f;
    bone.jointType = 2;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = MakeVec3(0.0f, 0.0f, 1.0f);
    bone.jointAxis2 = MakeVec3(1.0f, 0.0f, 0.0f);
    bone.limit0 = -0.17453292f;
    bone.limit1 = 0.17453292f;
    bone.limit2 = -0.34906584f;
    bone.limit3 = 0.34906584f;
    bone.jointStrength = 20.0f;
    bone.linVel = ComputeLinearVelocity(0x67, 0x68);
    bone.angVel = ComputeAngularVelocity(0x67, 0x68);
    if (!addBoneEntry(13, 0x67, lFootIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    // Bone 14: right foot (seg 0x6b -> 0x6c)
    int rFootIdx = -1;
    bone.parentBoneIdx = rShinIdx;
    bone.mass = 1.65f;
    bone.startPos = GetBindPosePos(model, 0x6b);
    bone.endPos = GetBindPosePos(model, 0x6c);
    bone.radius = 18.75f;
    bone.damping = RagdollDampFoot();
    bone.restitution = 0.2f;
    bone.jointType = 2;
    bone.jointAnchor = bone.startPos;
    bone.jointAxis1 = MakeVec3(0.0f, 0.0f, 1.0f);
    bone.jointAxis2 = MakeVec3(-1.0f, 0.0f, 0.0f);
    bone.limit0 = -0.17453292f;
    bone.limit1 = 0.17453292f;
    bone.limit2 = -0.34906584f;
    bone.limit3 = 0.34906584f;
    bone.jointStrength = 20.0f;
    bone.linVel = ComputeLinearVelocity(0x6b, 0x6c);
    bone.angVel = ComputeAngularVelocity(0x6b, 0x6c);
    if (!addBoneEntry(14, 0x6b, rFootIdx)) {
        playerDeactivateRagdoll(false);
        return;
    }

    Retail_RagdollInit(ragdoll, initPos, initQuat);
    Retail_CharacterProxyDisable(FieldAt<void*>(inst, 0xf8));
}

// ---------------------------------------------------------------------------
// Proc 179: 0x005aefd0 (PDB: 0x005b18d0 / ?PLAYER_VectorToLinearFourBlend@@YA?AVVector3@cdc@@ABV12@M000@Z)
// ---------------------------------------------------------------------------
cdc::Vector3 PLAYER_VectorToLinearFourBlend(const cdc::Vector3& vec, float maxSpeed, const cdc::Vector3& forward, const cdc::Vector3& right, const cdc::Vector3& up)
{
    cdc::Matrix basis{};
    basis.col0 = { forward.x, forward.y, forward.z, 0.0f };
    basis.col1 = { right.x, right.y, right.z, 0.0f };
    basis.col2 = { up.x, up.y, up.z, 0.0f };
    basis.col3 = { 0.0f, 0.0f, 0.0f, 1.0f };

    // Transpose 3x3 (basis is orthonormal) -> project vec into (forward, right, up)
    const cdc::Vector3 local = MakeVec3(
        basis.col0.x * vec.x + basis.col0.y * vec.y + basis.col0.z * vec.z,
        basis.col1.x * vec.x + basis.col1.y * vec.y + basis.col1.z * vec.z,
        basis.col2.x * vec.x + basis.col2.y * vec.y + basis.col2.z * vec.z);

    // Rotate around Z by 3*pi/4? 0x407b53d2 = 3.92699099f = 5*pi/4 (225 deg)
    const float angle = 3.92699099f;
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    const cdc::Vector3 rotated = MakeVec3(
        local.x * c - local.y * s,
        local.x * s + local.y * c,
        local.z);

    const float invTwoMax = 1.0f / (maxSpeed + maxSpeed);
    float bx = rotated.x * invTwoMax + 0.5f;
    float by = rotated.y * invTwoMax + 0.5f;
    if (bx > 1.0f) bx = 1.0f;
    else if (bx < 0.0f) bx = 0.0f;
    if (by > 1.0f) by = 1.0f;
    else if (by < 0.0f) by = 0.0f;

    return MakeVec3(bx, by, rotated.z * invTwoMax);
}

// ---------------------------------------------------------------------------
// Proc 180: 0x005af1e0 (PDB: 0x005b1ae0 / ?PLAYER_UpdateLowerBodyAnimation@@YAXABVVector3@cdc@@AAV12@ABULowerBodyTuneData@@@Z)
// ---------------------------------------------------------------------------
void PLAYER_UpdateLowerBodyAnimation(const cdc::Vector3& desiredVel, cdc::Vector3& currentVel, const LowerBodyTuneData& tuneData)
{
    const cdc::Vector3 up = MakeVec3(0.0f, 0.0f, 1.0f);
    cdc::Vector3 forward{};
    Retail_DirectionFromZRot(&forward, FieldAt<float>(s_playerInstance, 0x38));

    // right = up x forward
    const cdc::Vector3 right = MakeVec3(
        up.y * forward.z - up.z * forward.y,
        up.z * forward.x - up.x * forward.z,
        up.x * forward.y - up.y * forward.x);

    cdc::Vector3 flatDesired = MakeVec3(desiredVel.x, desiredVel.y, 0.0f);
    const cdc::Vector3 targetBlend = PLAYER_VectorToLinearFourBlend(flatDesired, tuneData.PushSpeed, forward, right, up);

    cdc::Vector3 blended = targetBlend;
    const cdc::Vector3 delta = MakeVec3(targetBlend.x - currentVel.x, targetBlend.y - currentVel.y, targetBlend.z - currentVel.z);
    const float deltaLen = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    const float rate = deltaLen / s_timeScale;
    if (rate > tuneData.MaxLowerBodyBlendSpeed) {
        const float scale = tuneData.MaxLowerBodyBlendSpeed / rate;
        blended = MakeVec3(
            currentVel.x + delta.x * scale,
            currentVel.y + delta.y * scale,
            currentVel.z + delta.z * scale);
    }

    const float speed = std::sqrt(flatDesired.x * flatDesired.x + flatDesired.y * flatDesired.y + flatDesired.z * flatDesired.z);
    const float sideDot = flatDesired.x * right.x + flatDesired.y * right.y + flatDesired.z * right.z;
    const float sideAbs = (sideDot < 0.0f) ? -sideDot : sideDot;

    currentVel = blended;

    void* animProc = FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04);
    if (speed < 1.5f) {
        const int idleId = static_cast<int>(tuneData.IdleAnimBlend);
        if (Retail_AnimProcGetAnimId(animProc) != idleId) {
            Object* obj = FieldAt<Object*>(s_playerInstance, 0x94);
            uint8_t* animTable = FieldAt<uint8_t*>(FieldAt<void*>(obj, 0x40), 0x00);
            Retail_AnimProcPlayBlendSimple(animProc, animTable + (idleId << 5), 1);
            Retail_AnimProcSetAnimId(animProc, idleId);
            return;
        }
    }

    if (speed >= 1.5f) {
        const int moveId = static_cast<int>(tuneData.LowerBodyAnimBlend);
        if (Retail_AnimProcGetAnimId(animProc) != moveId) {
            Object* obj = FieldAt<Object*>(s_playerInstance, 0x94);
            uint8_t* animTable = FieldAt<uint8_t*>(FieldAt<void*>(obj, 0x40), 0x00);
            Retail_AnimProcPlayBlendSimple(animProc, animTable + (moveId << 5), 1);
            Retail_AnimProcSetAnimId(animProc, moveId);
        }
        FieldAt<float>(animProc, 0x130) = blended.x;
        FieldAt<float>(animProc, 0x134) = blended.y;
        Retail_AnimProcSetSpeed(animProc, speed * tuneData.LowerBodyAnimScale + sideAbs * tuneData.LowerBodySideAnimScale);
    }
}

// ---------------------------------------------------------------------------
// Proc 181: 0x005af540 (PDB: 0x005b1e40 / ?PLAYER_SetStandingUpon@@YAXPAUInstance@@PAUBaseInstance@@@Z)
// ---------------------------------------------------------------------------
void PLAYER_SetStandingUpon(Instance* instance, BaseInstance* standingUpon)
{
    cdc::Matrix playerMat = MatrixFromEuler(FieldAt<cdc::Euler>(instance, 0x30));
    const cdc::Vector3& playerPos = FieldAt<cdc::Vector3>(instance, 0x10);
    playerMat.col3 = { playerPos.x, playerPos.y, playerPos.z, 1.0f };

    cdc::Matrix standMat = MatrixFromEuler(FieldAt<cdc::Euler>(standingUpon, 0x30));
    const cdc::Vector3& standPos = FieldAt<cdc::Vector3>(standingUpon, 0x10);
    standMat.col3 = { standPos.x, standPos.y, standPos.z, 1.0f };

    const cdc::Matrix invStand = MatrixInvertOrthonormal(standMat);
    const cdc::Matrix relMat = MatrixMul4x4(invStand, playerMat);
    Retail_SetInstanceAttachedMatrix(s_playerInstance, &relMat);

    void* physBody = FieldAt<void*>(standingUpon, 0xe4);
    if (physBody) {
        cdc::Vector3 vel{};
        Retail_BodyGetVelocityAtPoint(physBody, &vel, &playerPos);
        const float dt = s_timeScale;
        FieldAt<cdc::Vector3>(gPlayer, 0x5f0) = MakeVec3(vel.x * dt, vel.y * dt, vel.z * dt, vel.w * dt);
    } else {
        const cdc::Vector3& prevPos = FieldAt<cdc::Vector3>(FieldAt<void*>(standingUpon, 0x84), 0x30);
        const cdc::Vector3& curPos = FieldAt<cdc::Vector3>(FieldAt<void*>(standingUpon, 0x80), 0x30);
        FieldAt<cdc::Vector3>(gPlayer, 0x5f0) = MakeVec3(
            curPos.x - prevPos.x, curPos.y - prevPos.y, curPos.z - prevPos.z, curPos.w - prevPos.w);
    }

    FieldAt<uint8_t>(s_playerInstance, 0x1e3) = 0;
    FieldAt<BaseInstance*>(gPlayer, 0x598) = standingUpon;
}

// ---------------------------------------------------------------------------
// Proc 182: 0x005af6e0 (PDB: 0x005b1fe0 / ?playerCheckWeaponReload@@YA_NXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
bool playerCheckWeaponReload()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = bool(__cdecl*)();
    return reinterpret_cast<Fn>(0x005af6e0u)();
#else
    Player* p = gPlayer;
    if (p->iCurWeapon == -1) {
        return false;
    }
    if (p->uInvState == 10 || p->uInvState == 1 || p->uInvState == 11) {
        return false;
    }

    SInvItem& item = InvItems(p)[static_cast<int>(p->iCurWeapon)];
    Instance* rightWeap = item.pInst;
    Instance* leftWeap = item.pInstLH;
    if (!rightWeap) {
        return false;
    }

    const uint32_t rightAmmo = static_cast<uint32_t>(Retail_InstanceQuery(rightWeap, 0x4a));
    const uint32_t leftAmmo = leftWeap ? static_cast<uint32_t>(Retail_InstanceQuery(leftWeap, 0x4a)) : 0;
    if (rightAmmo > 0 || leftAmmo > 0) {
        return false;
    }

    void* weapInfo = reinterpret_cast<void*>(Retail_InstanceQuery(rightWeap, 0x30));
    if (!weapInfo) {
        return false;
    }
    if ((FieldAt<uint32_t>(weapInfo, 0xa0) & 0x800000u) == 0) {
        const signed char ammoType = FieldAt<signed char>(weapInfo, 0x18);
        if (ammoType == -1 || p->uAmmoBank[static_cast<int>(ammoType)] == 0) {
            return false;
        }
    }

    playerInvSetState(10);
    return true;
#endif
}

// ---------------------------------------------------------------------------
// Proc 183: 0x005af8d0 (PDB: 0x005b21d0 / ?playerEndGearUse@@YAXC@Z)
// ---------------------------------------------------------------------------
void playerEndGearUse(signed char item)
{
    Player* p = gPlayer;
    if (item == -1) {
        item = p->iCurItem;
        if (item == -1) {
            return;
        }
    }

    if (item == 8) {
        Instance* gearInst = FieldAt<Instance*>(p, 0x428);
        if (gearInst) {
            Retail_InstancePost(gearInst, 0x800124u, 0);
        }
        return;
    }

    if (p->iCurItem == -1) {
        return;
    }
    if (p->uInvState == 0 || p->uInvState == 11) {
        return;
    }
    if (playerInvIsGear(static_cast<char>(item))) {
        playerInvSetState(11);
    }
}

// ---------------------------------------------------------------------------
// Proc 184: 0x005af940 (PDB: 0x005b2240 / ?playerInvPutItemAway@@YAXXZ)
// ---------------------------------------------------------------------------
void playerInvPutItemAway()
{
    Player* p = gPlayer;
    if (p->iCurItem == -1) {
        return;
    }

    Instance* curInst = InvItems(p)[static_cast<int>(p->iCurItem)].pInst;
    if (curInst) {
        void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(curInst, 0x2f));
        if (itemInfo && FieldAt<uint8_t>(itemInfo, 0x14) == 3) {
            Retail_InstancePost(curInst, 0x800124u, 0);
            Retail_InstancePost(curInst, 0x800022u, 0);
            playerInvSetState(0);
            return;
        }
    }

    p = gPlayer;
    if (p->iCurItem == 2) {
        Retail_SenseUnlockType(CombatSenseManager(), 2);
        gPlayer->uCombatFlags &= 0xfffee7ffu;
        FieldAt<void*>(gPlayer, 0x4c4) = nullptr;
        Instance* grappled = Retail_GetGrappleInstance(FieldAt<void*>(s_playerInstance, 0x23c));
        if (grappled) {
            Retail_InstancePost(grappled, 0x800087u, 0);
            playerInvSetState(0);
            return;
        }
    } else if (p->iCurItem == 9) {
        Retail_InstancePost(curInst, 0x40089u, 0);
        Retail_InstancePost(s_playerInstance, 0x4007au, 0);
    }

    playerInvSetState(0);
}

// ---------------------------------------------------------------------------
// Proc 185: 0x005afa50 (PDB: 0x005b2350 / ?playerInvCreateItem@@YAXCCE@Z)
// ---------------------------------------------------------------------------
void playerInvCreateItem(signed char itemType, signed char subType, unsigned char count)
{
    if (itemType <= -1 || itemType >= 11 || itemType == 7) {
        return;
    }

    Player* p = gPlayer;
    const int slot = static_cast<int>(itemType);
    if (InvItems(p)[slot].pInst != nullptr || InvItems(p)[slot].pInstLH != nullptr) {
        if (itemType == 1) {
            uint8_t* animProc = RawBytes(FieldAt<void*>(FieldAt<void*>(s_playerInstance, 0xf4), 0x04)) + 0x5f0;
            bool needClear = false;
            if ((p->uInvState != 0 && p->iCurItem == 1) || FieldAt<float>(animProc, 0x140) != 0.0f) {
                needClear = true;
            }
            if (p->iCurItem == 1) {
                playerInvEndCombatMode();
                playerInvPutItemAway();
            }
            if (needClear) {
                FieldAt<uint32_t>(animProc, 0x140) = 0;
                FieldAt<uint8_t>(gPlayer, 0x72c) = 0;
                FieldAt<uint32_t>(gPlayer, 0x724) = 0;
                uint8_t emptyBlend[20]{};
                Retail_AnimProcClear(animProc, emptyBlend, 0, 0, 0, 0, 0, 1);
            }
        }
        playerInvDeleteItem(slot);
    }

    Object* obj = playerInvGetObj(static_cast<char>(itemType), static_cast<char>(subType));
    if (!obj) {
        return;
    }

    Instance* inst = Retail_SpawnEffectInstance(s_playerInstance, obj, 0, 1);
    InvItems(gPlayer)[slot].pInst = inst;
    FieldAt<uint32_t>(inst, 0xa8) |= 0x20000u;

    if (itemType == 0) {
        Retail_SetGameValue(0x29, 1.0f, 1);
        Retail_SetGameValue(0x2a, static_cast<float>(subType), 1);
    } else if (itemType == 1) {
        Retail_SetGameValue(0x2b, static_cast<float>(subType), 1);
    }

    void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(inst, 0x2f));
    if (itemInfo) {
        const int attachSeg = static_cast<int>(FieldAt<signed char>(itemInfo, 0x11));
        const uintptr_t attachData = Retail_PackAttachData(0, 0, 0, s_playerInstance, attachSeg);
        Retail_InstancePost(inst, 0x800002u, attachData);

        const uint8_t kind = FieldAt<uint8_t>(itemInfo, 0x14);
        const bool hideInitially = (kind == 3) || (itemType == 6) || (FieldAt<uint16_t>(FieldAt<void*>(s_playerInstance, 0x1c0), 0xd0) != 0);
        Retail_InstancePost(inst, hideInitially ? 0x800022u : 0x800021u, 0);

        void* weapInfo = reinterpret_cast<void*>(Retail_InstanceQuery(inst, 0x30));
        if (weapInfo && (FieldAt<uint32_t>(weapInfo, 0xa0) & 0x40000000u) != 0) {
            Instance* lhInst = Retail_SpawnEffectInstance(s_playerInstance, obj, 0, 1);
            InvItems(gPlayer)[slot].pInstLH = lhInst;
            FieldAt<uint32_t>(lhInst, 0xa8) |= 0x20000u;
            const int lhSeg = static_cast<int>(FieldAt<signed char>(itemInfo, 0x13));
            const uintptr_t lhAttach = Retail_PackAttachData(0, 0, 0, s_playerInstance, lhSeg);
            Retail_InstancePost(lhInst, 0x800002u, lhAttach);
            const bool lhHide = (FieldAt<uint16_t>(FieldAt<void*>(s_playerInstance, 0x1c0), 0xd0) != 0);
            Retail_InstancePost(lhInst, lhHide ? 0x800022u : 0x800021u, 0);
            inst = lhInst;
        } else {
            InvItems(gPlayer)[slot].pInstLH = nullptr;
        }
    }

    if (count != 0) {
        Retail_InstancePost(inst, 0x40076u, static_cast<uintptr_t>(count));
    }

    if (itemType == 1) {
        gPlayer->iCurWeaponSubType = subType;
    } else if (itemType == 8) {
        gPlayer->iLastGearSubType = subType;
    }
}

// ---------------------------------------------------------------------------
// Proc 186: 0x005afd80 (PDB: 0x005b2680 / ?playerInvScriptGiveItem@@YAXPAUInstance@@CC@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + sibling retail functions]
// ---------------------------------------------------------------------------
void playerInvScriptGiveItem(Instance* instance, signed char itemType, signed char subType)
{
    (void)instance;
    if (itemType <= -1 || itemType >= 11) {
        return;
    }
    playerInvCreateItem(itemType, subType, 0);
    if (playerInvIsWeapon(static_cast<char>(itemType))) {
        playerInvSelectWeapon(itemType);
    } else if (playerInvIsGear(static_cast<char>(itemType))) {
        playerInvSelectGear(static_cast<char>(itemType));
    }
    playerInvUpdateUIWeaponAmmo();
    playerInvUpdateUIGearAmmo();
}

// ---------------------------------------------------------------------------
// Proc 187: 0x005afe90 (PDB: 0x005b2790 / ?PLAYER_DrawIndicators@@YAXXZ)
// ---------------------------------------------------------------------------
void PLAYER_DrawIndicators()
{
    if (GameModeByte() == 6 || s_playerInstance == nullptr) {
        return;
    }

    if (ReticleOffscreenTimer() > 0.0f) {
        ReticleOffscreenTimer() -= s_timeScale;
        if (ReticleOffscreenTimer() <= 0.0f) {
            ReticleOffscreenTimer() = 0.0f;
        }
    }

    playerDrawCombatLock();

    if ((GameFlags() & 0x04u) == 0) {
        uint32_t dummyCtx = 0;
        ReticleDrawData& rd = ReticleDraw();
        for (uint32_t i = 0; i < rd.uNumRet; ++i) {
            const ReticleData& entry = rd.ReticleList[i];
            Retail_DrawReticleQuad(&dummyCtx, entry.x, entry.y, entry.w, entry.h, entry.texslot, entry.color, 0);
        }
    }

    if ((GameFlags() & 0x2000u) == 0) {
        for (int i = 0; i < 4; ++i) {
            playerDrawHitFlashWedge(static_cast<unsigned int>(i));
        }
    }
}

// ---------------------------------------------------------------------------
// Proc 188: 0x005aff60 (PDB: 0x005b2860 / ?playerStartAttack@@YA_N_N@Z)
// ---------------------------------------------------------------------------
bool playerStartAttack(bool freeFire)
{
    Player* p = gPlayer;
    if (p->iCurWeapon == -1) {
        return false;
    }

    void* reticle = FieldAt<void*>(p, 0x538);
    if (((FieldAt<uint8_t>(reticle, 0x24) >> 5) & 1u) == 0) {
        if (p->uInvState >= 3 && p->uInvState <= 5) {
            return false;
        }
    }

    if (p->iCurItem != -1) {
        Instance* curInst = InvItems(p)[static_cast<int>(p->iCurItem)].pInst;
        if (curInst && Retail_InstanceQuery(curInst, 0x30) == 0) {
            p = gPlayer;
            if (p->iCurItem != -1 && p->uInvState != 0 && p->uInvState != 11) {
                return false;
            }
            if (p->uInvState == 11) {
                playerInvPutItemAway();
                p = gPlayer;
            }
        }
    }

    const int weapSlot = static_cast<int>(p->iCurWeapon);
    Instance* rightWeap = InvItems(p)[weapSlot].pInst;
    Instance* leftWeap = InvItems(p)[weapSlot].pInstLH;
    if (FieldAt<uint8_t>(p, 0x753) != 0) {
        leftWeap = nullptr;
    }

    uint32_t rightAmmo = rightWeap ? static_cast<uint32_t>(Retail_InstanceQuery(rightWeap, 0x4a)) : 0;
    uint32_t leftAmmo = leftWeap ? static_cast<uint32_t>(Retail_InstanceQuery(leftWeap, 0x4a)) : 0;

    p = gPlayer;
    if (leftAmmo != 0) {
        if (leftAmmo > rightAmmo) {
            p->uCombatFlags |= 0x80u;
        } else {
            p->uCombatFlags &= ~0x80u;
        }
    } else {
        if (rightAmmo == 0 && ((p->uCombatFlags >> 29) & 1u) == 0) {
            return false;
        }
        p->uCombatFlags &= ~0x80u;
    }

    p = gPlayer;
    const signed char lockMode = p->iCombatLockMode;
    if (lockMode == 0) {
        if (playerFindIncidentalTarget(true) != nullptr || Retail_SenseGetBestTarget(CombatSenseManager(), 0) != nullptr) {
            if (((gPlayer->uCombatFlags >> 25) & 1u) == 0) {
                playerInvEnterLockMode();
            }
        } else if ((FieldAt<uint8_t>(gPlayer, 0x443) & 0x01u) == 0) {
            playerInvEnterIndicatorMode();
        }
    } else if (lockMode == 1 || lockMode == 2) {
        if (Retail_SenseGetBestTarget(CombatSenseManager(), 0) != nullptr) {
            if (((gPlayer->uCombatFlags >> 25) & 1u) == 0) {
                playerInvEnterLockMode();
            }
        } else if ((FieldAt<uint8_t>(gPlayer, 0x443) & 0x01u) == 0) {
            playerInvEnterIndicatorMode();
        }
    }

    if (!freeFire) {
        gPlayer->uCombatFlags &= 0xffff7fdfu;
    }
    gPlayer->uCombatFlags &= ~0x40u;

    p = gPlayer;
    if (p->iCombatLockMode == 3 || p->iCombatLockMode == 1) {
        FieldAt<float>(p, 0x4cc) = static_cast<float>(FieldAt<uint8_t>(playerData, 0x340));
        FieldAt<float>(gPlayer, 0x4d4) = static_cast<float>(FieldAt<uint8_t>(playerData, 0x387));
    } else if (p->iCombatLockMode == 0) {
        FieldAt<float>(p, 0x4cc) = 150.0f;
    }

    p = gPlayer;
    switch (p->uInvState) {
    case 0:
        p->uCombatFlags |= 0x40000000u;
        gPlayer->iCurItem = gPlayer->iCurWeapon;
        playerInvSetState(1);
        return true;
    case 1:
        p->uCombatFlags |= 0x40000000u;
        return true;
    case 2:
    case 6:
    case 7:
    case 11:
        playerInvSetState(3);
        return true;
    case 3:
        if (((FieldAt<uint8_t>(FieldAt<void*>(p, 0x538), 0x24) >> 5) & 1u) != 0) {
            playerInvSetState(4);
        }
        return false;
    default:
        return false;
    }
}

namespace {

inline int GetPlayerSMStateId()
{
    void* sm = gPlayerSM;
    void* curNode = FieldAt<void*>(FieldAt<void*>(sm, 0x04), 0x00);
    return FieldAt<int>(curNode, 0x04);
}

inline int GetPlayerSMModeId()
{
    void* sm = gPlayerSM;
    void* curNode = FieldAt<void*>(FieldAt<void*>(sm, 0x04), 0x00);
    void* modeObj = FieldAt<void*>(curNode, 0x10);
    return FieldAt<int>(modeObj, 0x04);
}

} // namespace

// ---------------------------------------------------------------------------
// Proc 189: 0x005b0280 (PDB: 0x005b2b80 / ?playerInvHandleAnimDone@@YA_NPAUInstance@@@Z)
// ---------------------------------------------------------------------------
bool playerInvHandleAnimDone(Instance* instance)
{
    Player* p = gPlayer;
    if ((p->uCombatFlags & 2u) != 0) {
        return true;
    }

    if (p->iCurItem == -1) {
        razRequestVAnimCharacterSwitch(instance, -1, -1, -1, -1, 1, false);
    }

    p = gPlayer;
    switch (p->uInvState) {
    case 1: {
        if (p->iCurItem != -1) {
            Instance* curInst = InvItems(p)[static_cast<int>(p->iCurItem)].pInst;
            if (curInst && Retail_InstanceQuery(curInst, 0x30) == 0) {
                playerInvSetState(8);
                break;
            }
        }
        if ((gPlayer->uCombatFlags & 0x40000000u) != 0) {
            playerInvSetState(3);
        } else {
            playerInvSetState(2);
        }
        break;
    }
    case 2:
    case 4:
    case 5:
    case 6:
        break;
    case 3:
        if (razQueryVAnim(nullptr, 1) == 0x107) {
            razRequestVAnimCharacterSwitch(instance, 0x105, -1, -1, -1, 1, false);
        } else if (razQueryVAnim(nullptr, 1) == 0x109) {
            razRequestVAnimCharacterSwitch(instance, 0x10a, -1, -1, -1, 1, false);
        }
        break;
    case 7:
        if ((p->uCombatFlags & 0x3000000u) != 0 || GetPlayerSMModeId() == 0x20) {
            playerInvSetState(2);
        } else {
            playerInvSetState(11);
        }
        break;
    case 8: {
        if (p->iCurItem == 2) {
            return false;
        }
        if (playerInvItemThrown(-1)) {
            break;
        }
        p = gPlayer;
        if (p->iCurItem == 6) {
            if ((p->uCombatFlags & 0x40u) == 0) {
                playerInvUseItem();
            }
            p = gPlayer;
            if ((p->uCombatFlags & 0x20000u) != 0) {
                p->uCombatFlags &= ~0x20000u;
                playerInvPutItemAway();
                gPlayer->iCurItem = gPlayer->iCurWeapon;
                PLAYER_MoveItemToReady(static_cast<char>(gPlayer->iCurItem));
                p = gPlayer;
                if ((p->uCombatFlags & 0x40000000u) != 0) {
                    playerInvSetState(3);
                } else if ((p->uCombatFlags & 0x3000000u) != 0 || FieldAt<float>(p, 0x4cc) > 0.0f || GetPlayerSMModeId() == 0x20) {
                    playerInvSetState(2);
                } else {
                    playerInvSetState(11);
                }
            } else {
                playerInvSetState(11);
            }
        } else {
            Instance* curInst = InvItems(p)[static_cast<int>(p->iCurItem)].pInst;
            void* objData = FieldAt<void*>(curInst, 0x1c0);
            if (objData && (FieldAt<uint8_t>(objData, 0x7b) & 0x80u) != 0) {
                if ((p->uCombatFlags & 0x40u) == 0) {
                    playerInvUseItem();
                }
                playerInvSetState(11);
            }
        }
        break;
    }
    case 9:
        if (playerInvItemThrown(-1)) {
            playerInvUpdateUIGearAmmo();
            p = gPlayer;
            if ((p->uCombatFlags & 0x20000u) != 0) {
                p->uCombatFlags &= ~0x20000u;
                playerInvPutItemAway();
                gPlayer->iCurItem = gPlayer->iCurWeapon;
                PLAYER_MoveItemToReady(static_cast<char>(gPlayer->iCurItem));
                p = gPlayer;
                if ((p->uCombatFlags & 0x40000000u) != 0) {
                    playerInvSetState(3);
                } else if ((p->uCombatFlags & 0x3000000u) != 0 || FieldAt<float>(p, 0x4cc) > 0.0f || GetPlayerSMModeId() == 0x20) {
                    playerInvSetState(2);
                } else {
                    playerInvSetState(11);
                }
            } else if ((p->uCombatFlags & 0x3000000u) == 0 && FieldAt<float>(p, 0x4cc) <= 0.0f && (p->uCombatFlags & 0x40004000u) == 0) {
                playerInvSetState(11);
            } else {
                playerInvPutItemAway();
                gPlayer->iCurItem = gPlayer->iCurWeapon;
                playerInvSetState(1);
                gPlayer->uCombatFlags &= ~0x4000u;
            }
        } else {
            p = gPlayer;
            if (p->iCurItem == 2 && (p->uCombatFlags & 0x800u) != 0) {
                razRequestVAnimCharacterSwitch(instance, -1, -1, -1, -1, 1, false);
            } else {
                return false;
            }
        }
        break;
    case 10:
        playerFinishWeaponReload();
        break;
    case 11:
        playerInvSetState(0);
        break;
    default:
        break;
    }

    gPlayer->uCombatFlags |= 2u;
    return true;
}

// ---------------------------------------------------------------------------
// Proc 190: 0x005b0690 (PDB: 0x005b2f90 / ?PLAYER_GetVelocity@@YAXPAVVector3@cdc@@@Z)
// ---------------------------------------------------------------------------
void PLAYER_GetVelocity(cdc::Vector3* outVel)
{
    *outVel = PLAYER_LocalToWorld(FieldAt<cdc::Vector3>(s_playerInstance, 0x180));
    cdc::Vector3 attachedVel = MakeVec3(0.0f, 0.0f, 0.0f, 0.0f);
    PLAYER_GetAttachedToVelocity(&attachedVel, nullptr);
    outVel->x += attachedVel.x;
    outVel->y += attachedVel.y;
    outVel->z += attachedVel.z;
    outVel->w += attachedVel.w;
}

// ---------------------------------------------------------------------------
// Proc 191: 0x005b0730 (PDB: 0x005b3030 / ?PLAYER_WeaponCheat@@YAXC@Z)
// ---------------------------------------------------------------------------
void PLAYER_WeaponCheat(signed char weaponSubType)
{
    playerInvCreateItem(1, weaponSubType, 0);
    void* level = Retail_GetLevelWithID(FieldAt<int16_t>(s_playerInstance, 0xb2));
    if (!level || (FieldAt<uint32_t>(level, 0x8c) & 0x100000u) == 0) {
        if (gPlayer->uInvState == 0 || gPlayer->iCurItem != 0) {
            playerInvSelectWeapon(1);
        }
    }

    Instance* heavyWeap = InvItems(gPlayer)[1].pInst;
    void* weapInfo = reinterpret_cast<void*>(Retail_InstanceQuery(heavyWeap, 0x30));
    if (weapInfo) {
        FieldAt<uint32_t>(weapInfo, 0xa0) |= 0x800000u;
        Retail_SetGameValue(0x30, 1.0f, 1);
    }
}

// ---------------------------------------------------------------------------
// Proc 192: 0x005b07d0 (PDB: 0x005b30d0 / ?razEngageObject@@YA_NPAUPlayerData@@@Z)
// ---------------------------------------------------------------------------
bool razEngageObject(PlayerData* pd)
{
    Player* p = gPlayer;
    if ((FieldAt<int8_t>(p, 0xf0)) < 0) {
        return false;
    }

    if (p->iCurItem != -1 && p->uInvState != 0 && p->uInvState != 11) {
        Instance* curInst = InvItems(p)[static_cast<int>(p->iCurItem)].pInst;
        if (curInst && Retail_InstanceQuery(curInst, 0x30) == 0) {
            return false;
        }
        p = gPlayer;
    }

    if (FieldAt<uint32_t>(p, 0x530) == 0) {
        if (playerIsSniping()) {
            return false;
        }
        p = gPlayer;
    }

    const bool isSpecialMode = (FieldAt<uint32_t>(playerData, 0x4f4) == 3);
    const uint32_t engageMask = FieldAt<uint32_t>(p, 0x200);

    if ((engageMask & 0x08u) != 0) {
        const uint32_t interactType = FieldAt<uint32_t>(p, 0x23c);
        if (interactType != 3 && interactType != 11) {
            void* engageObj = FieldAt<void*>(p, 0x1fc);
            Instance* targetInst = FieldAt<Instance*>(engageObj, 0x150);
            const uintptr_t queryVal = Retail_InstanceQuery(targetInst, 0x04);
            Retail_StateMachinePostState(gPlayerSM, (queryVal == 9) ? 8 : 7, 0);
            playerInvEndCombatMode();
            playerInvPutItemAway();
            return true;
        }
    }

    if ((engageMask & 0x2010u) != 0) {
        Retail_StateMachineSwitch(gPlayerSM, FieldAt<void*>(gPlayerSM, 0x404), 0x31, 0);
        SlideTackleEnemyId() = -1;
        playerInvEndCombatMode();
        playerInvPutItemAway();
        return true;
    }

    if ((engageMask & 0x80u) != 0) {
        Retail_StateMachineSwitch(gPlayerSM, FieldAt<void*>(gPlayerSM, 0x404), 0x32, 1);
        SlideTackleEnemyId() = -1;
        playerInvEndCombatMode();
        playerInvPutItemAway();
        return true;
    }

    if ((engageMask & 0x800000u) != 0) {
        Retail_StateMachinePostState(gPlayerSM, 0x30, 0);
        playerInvEndCombatMode();
        playerInvPutItemAway();
        return true;
    }

    if ((engageMask & 0x4000000u) != 0) {
        Retail_StateMachinePostState(gPlayerSM, 0x29, 0);
        playerInvEndCombatMode();
        playerInvPutItemAway();
        return true;
    }

    if ((engageMask & 0x400000u) != 0) {
        Retail_StateMachinePostState(gPlayerSM, 0x1e, 0);
        playerInvEndCombatMode();
        playerInvPutItemAway();
        return true;
    }

    if ((engageMask & 0x20u) != 0) {
        void* engageObj = FieldAt<void*>(p, 0x1fc);
        Instance* pickup = FieldAt<Instance*>(engageObj, 0x210);
        if (playerCanHaveItem(pickup, false)) {
            if (playerInvTestAutopickup(FieldAt<Instance*>(pd, 0x00))) {
                return false;
            }
            Retail_StateMachinePostState(gPlayerSM, 0x09, 0);
            return true;
        }
        p = gPlayer;
    }

    const uint32_t mask2 = FieldAt<uint32_t>(p, 0x200);
    const uint32_t modeFlags = FieldAt<uint32_t>(p, 0x24);
    if ((mask2 & 0x8000000u) != 0 && (modeFlags & 0x40000u) == 0) {
        Retail_StateMachinePostState(gPlayerSM, 0x3b, 0);
        playerInvEndCombatMode();
        playerInvPutItemAway();
        return true;
    }

    if ((mask2 & 0x10000000u) != 0 && (modeFlags & 0x40000u) == 0) {
        Retail_StateMachinePostState(gPlayerSM, 0x3c, 0);
        playerInvEndCombatMode();
        playerInvPutItemAway();
        return true;
    }

    if ((mask2 & 0x1000u) != 0 && (modeFlags & 0x40000u) == 0) {
        Retail_StateMachinePostState(gPlayerSM, 0x3d, 1);
        return true;
    }

    if (!isSpecialMode && (modeFlags & 0x40000u) == 0 && playerFindIncidentalTarget(false) == nullptr) {
        if (FieldAt<float>(gPlayer, 0xfa4) == 0.0f) {
            Instance* inst = s_playerInstance;
            uint8_t* animBase = FieldAt<uint8_t*>(FieldAt<void*>(inst, 0xf4), 0x04);
            FieldAt<float>(animBase, 0xd20) = 1.0f;

            void* objData = FieldAt<void*>(inst, 0x1c0);
            const uint16_t animIdx = FieldAt<uint16_t>(objData, 0xb78);
            Object* obj = FieldAt<Object*>(inst, 0x94);
            uint8_t* animTable = FieldAt<uint8_t*>(FieldAt<void*>(obj, 0x40), 0x00);
            uint8_t* animProc = animBase + 0xbe0;
            Retail_AnimProcPlayBlendSimple(animProc, animTable + (static_cast<uint32_t>(animIdx) << 5), 1);

            const uint16_t animIdx2 = FieldAt<uint16_t>(FieldAt<void*>(s_playerInstance, 0x1c0), 0xb78);
            Retail_AnimProcSetAnimId(animProc, static_cast<int>(animIdx2));
            FieldAt<float>(gPlayer, 0xfa4) = 25.0f;
        }
    }

    return false;
}

// ---------------------------------------------------------------------------
// Proc 193: 0x005b0ac0 (PDB: 0x005b33c0 / ?playerStartGearUse@@YAXC@Z)
// ---------------------------------------------------------------------------
void playerStartGearUse(signed char item)
{
    Player* p = gPlayer;
    if (item == -1) {
        item = p->iCurGear;
        if (item == -1) {
            return;
        }
    }

    Instance* gearInst = InvItems(p)[static_cast<int>(item)].pInst;
    if (!gearInst) {
        return;
    }
    if (Retail_InstanceQuery(gearInst, 0x128) == 0) {
        return;
    }
    if (static_cast<uint16_t>(Retail_InstanceQuery(gearInst, 0x4a)) == 0 && (GameFlags() & 0x10000u) == 0) {
        return;
    }

    void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(gearInst, 0x2f));
    if (item == 7) {
        Retail_InstancePost(gearInst, 0x800120u, 1);
        return;
    }

    if (item == 8) {
        if (FieldAt<uint8_t>(itemInfo, 0x14) != 3) {
            Retail_InstancePost(gearInst, 0x800120u, 0);
            if (FieldAt<uint16_t>(FieldAt<void*>(s_playerInstance, 0x1c0), 0xd0) != 0) {
                if (Retail_InstanceQuery(gearInst, 0x129) != 0) {
                    Retail_InstancePost(gearInst, 0x800021u, 0);
                } else {
                    Retail_InstancePost(gearInst, 0x800022u, 0);
                }
            }
            return;
        }
    } else if (item == 3) {
        FieldAt<uint32_t>(gPlayer, 0xb30) |= 0x400u;
    } else if (item == 6) {
        FieldAt<uint32_t>(gPlayer, 0xb30) |= 0x200u;
        razTriggerHitReactionEffects(s_playerInstance, 0xa8, 0xff, 0);
        Retail_InstancePost(gearInst, 0x800120u, 0);
        return;
    } else if (item == 9) {
        if (!Retail_GrappleCanUse(s_playerInstance)) {
            return;
        }
    }

    if (playerInvInUse()) {
        p = gPlayer;
        if (p->iCurItem == -1) {
            return;
        }
        Instance* curInst = InvItems(p)[static_cast<int>(p->iCurItem)].pInst;
        if (!curInst || Retail_InstanceQuery(curInst, 0x30) == 0) {
            return;
        }
        if (!playerCanAttackNow()) {
            return;
        }
        if (FieldAt<uint8_t>(itemInfo, 0x14) != 3 && item != 6) {
            return;
        }
        gPlayer->uInvState = 0;
        gPlayer->uCombatFlags |= 0x20000u;
        gPlayer->uCombatFlags &= ~0x400u;
    } else if (gPlayer->iCurItem != item) {
        playerInvPutItemAway();
    }

    gPlayer->uCombatFlags &= ~0x80u;
    if (item == 2) {
        p = gPlayer;
        if (FieldAt<uint8_t>(p, 0x753) != 0) {
            return;
        }
        void* pdInst = FieldAt<void*>(s_playerInstance, 0x23c);
        void* stateObj = FieldAt<void*>(pdInst, 0x04);
        const int stateVal = FieldAt<int>(stateObj, 0x04);
        if (stateVal == 1 || stateVal == 2 || (p->uCombatFlags & 0x2000u) != 0) {
            p->uCombatFlags |= 0x800u;
        } else {
            p->uCombatFlags &= ~0x800u;
            Retail_SenseUnlockType(CombatSenseManager(), 2);
        }
    }

    if (gPlayer->iCurGear != item) {
        Retail_HUDNotifyInvSlot(static_cast<uint32_t>(static_cast<uint8_t>(item)));
    }

    gPlayer->uCombatFlags &= ~0x40u;
    gPlayer->iCurItem = item;
    playerInvSetState(1);
    playerInvUpdateUIGearAmmo();
}

// ---------------------------------------------------------------------------
// Proc 194: 0x005b0da0 (PDB: 0x005b36a0 / ?playerInvInit@@YAXXZ)
// ---------------------------------------------------------------------------
void playerInvInit()
{
    uint8_t* invData = nullptr;
    if (Retail_CheckCombatLockOverride()) {
        invData = RawBytes(SaveInfoPtr()) + 0x528;
    } else {
        uint8_t* save = RawBytes(SaveInfoPtr());
        if (FieldAt<uint16_t>(save, 0x0c) == 0 && FieldAt<int16_t>(save, 0x64) == -1) {
            invData = DefaultSaveInvData();
        } else if (Retail_SaveIsReplayMode()) {
            invData = save + 0x51c;
        } else {
            invData = save + 0x510;
        }
    }

    playerInvReset();

    for (int i = 0; i < 9; ++i) {
        gPlayer->uAmmoBank[i] = FieldAt<uint16_t>(playerData, 0x774 + static_cast<size_t>(i) * 2);
    }

    const signed char pistolSub = FieldAt<signed char>(invData, 0x01);
    Retail_SetGameValue(0x2a, static_cast<float>(pistolSub), 1);
    if (pistolSub != -1) {
        playerInvCreateItem(0, pistolSub, 0);
        playerInvSelectWeapon(0);
    }

    if ((invData[0] & 0x02u) != 0) {
        playerInvCreateItem(2, -1, 0);
        if (InvItems(gPlayer)[2].pInst != nullptr) {
            gPlayer->iCurGear = 2;
            Retail_HUDNotifyInvSlot(2);
            playerInvUpdateUIGearAmmo();
        } else {
            gPlayer->iCurGear = -1;
        }
    }

    Retail_SetGameValue(0x40, 0.0f, 1);
    const uint8_t lightBits = invData[0] & 0x0cu;
    if (lightBits == 0x08u) {
        playerInvCreateItem(8, 1, 0);
    } else if (lightBits == 0x04u) {
        playerInvCreateItem(8, 0, 0);
        Retail_SetGameValue(0x40, -1.0f, 1);
    } else if (lightBits == 0x0cu) {
        playerInvCreateItem(8, 2, 0);
        Retail_SetGameValue(0x40, -1.0f, 1);
    }

    if (invData[8] != 0) {
        playerInvCreateItem(3, -1, invData[8]);
    }

    const uint8_t hpCount = (SavedHealthPackCount() < invData[9]) ? invData[9] : SavedHealthPackCount();
    if (hpCount != 0) {
        playerInvCreateItem(6, -1, hpCount);
    }
    SavedHealthPackCount() = 0;

    if ((invData[0] & 0x10u) != 0) {
        playerInvCreateItem(9, -1, 0);
    }

    const signed char heavySub = FieldAt<signed char>(invData, 0x02);
    Retail_SetGameValue(0x2b, static_cast<float>(heavySub), 1);
    if (heavySub != -1) {
        playerInvCreateItem(1, heavySub, 0);
        Instance* heavyInst = InvItems(gPlayer)[1].pInst;
        if (heavyInst) {
            FieldAt<uint8_t>(FieldAt<void*>(heavyInst, 0x23c), 0x108) = invData[4];
        }
        heavyInst = InvItems(gPlayer)[1].pInst;
        if (heavyInst) {
            const signed char ammoType = FieldAt<signed char>(FieldAt<void*>(heavyInst, 0x1c0), 0x94);
            if (ammoType != -1) {
                gPlayer->uAmmoBank[static_cast<int>(ammoType)] = FieldAt<uint16_t>(invData, 0x06);
            }
        }
        if (invData[3] != 0) {
            playerInvSelectWeapon(1);
        }
    }

    playerInvUpdateUIWeaponAmmo();
    playerInvUpdateUIGearAmmo();
}

// ---------------------------------------------------------------------------
// Proc 195: 0x005b1000 (PDB: 0x005b3900 / ?playerInvSelectFromList@@YAXCC@Z)
// ---------------------------------------------------------------------------
void playerInvSelectFromList(signed char listIdx, signed char delta)
{
    if (listIdx < 0 || listIdx >= 5) {
        return;
    }

    Player* p = gPlayer;
    bool useCheatList = false;
    SInvList* list = nullptr;
    if (listIdx == 4 && (GameFlags() & 0x80000u) != 0) {
        useCheatList = true;
        list = &CheatInvList();
    } else {
        list = &InvLists(p)[static_cast<int>(listIdx)];
    }

    auto stepIdx = [&](uint8_t cur) -> uint8_t {
        if (cur == 0 && delta == -1) {
            return 7;
        }
        const uint8_t next = static_cast<uint8_t>(cur + delta);
        return (next < 8) ? next : 0;
    };

    const uint8_t startIdx = stepIdx(static_cast<uint8_t>(list->uCurrentIdx));
    uint8_t idx = startIdx;
    signed char item = list->iItemList[idx];

    for (;;) {
        if (item != -1) {
            if (useCheatList) {
                break;
            }
            if (InvItems(p)[static_cast<int>(item)].pInst != nullptr) {
                break;
            }
        }
        idx = stepIdx(idx);
        item = list->iItemList[idx];
        if (idx == startIdx) {
            break;
        }
    }

    if (useCheatList) {
        if (item == 1) {
            const signed char subType = static_cast<signed char>(idx - 1);
            Object* obj = playerInvGetObj(1, static_cast<char>(subType));
            if (!obj) {
                return;
            }
            Instance* heavyInst = InvItems(gPlayer)[1].pInst;
            if (!heavyInst || FieldAt<Object*>(heavyInst, 0x94) != obj) {
                playerInvCreateItem(1, subType, 0);
            }
        }
    } else {
        if (item == -1 || InvItems(p)[static_cast<int>(item)].pInst == nullptr) {
            return;
        }
    }

    list->uCurrentIdx = static_cast<uint32_t>(idx);
    if (playerInvIsWeapon(static_cast<char>(item))) {
        p = gPlayer;
        if (!useCheatList && p->iNextWeapon == item) {
            playerInvUpdateUIWeaponAmmo();
            Retail_TriggerFadeGroup(3);
            Retail_TriggerFadeGroup(1);
            return;
        }
        p->iNextWeapon = item;
        Retail_HUDNotifyInvSlot(static_cast<uint32_t>(static_cast<uint8_t>(item)));
        FieldAt<uint32_t>(gPlayer, 0xb30) |= 0x100u;
        playerInvUpdateUIWeaponAmmo();
    } else if (playerInvIsGear(static_cast<char>(item))) {
        if (item == 8 && gPlayer->iLastGearSubType == 1) {
            playerStartGearUse(8);
        }
        playerInvSelectGear(static_cast<char>(item));
    }
}

// ---------------------------------------------------------------------------
// Proc 196: 0x005b1200 (PDB: 0x005b3b00 / ?playerHandleWeaponsFire@@YAXXZ)
// ---------------------------------------------------------------------------
void playerHandleWeaponsFire()
{
    if (playerIsSniping()) {
        return;
    }

    Player* p = gPlayer;
    if (p->iCurItem != -1) {
        Instance* curInst = InvItems(p)[static_cast<int>(p->iCurItem)].pInst;
        if (curInst) {
            void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(curInst, 0x2f));
            if (itemInfo && FieldAt<uint8_t>(itemInfo, 0x14) == 3) {
                p = gPlayer;
                if (p->iCurItem != -1 && p->uInvState != 0 && p->uInvState != 11) {
                    if (FieldAt<float>(p, 0x708) > 0.0f) {
                        return;
                    }
                    if (playerInvIsGear(static_cast<char>(p->iCurItem))) {
                        playerInvSetState(9);
                        return;
                    }
                    if (playerInvIsWeapon(static_cast<char>(gPlayer->iCurItem))) {
                        playerInvSetState(4);
                        return;
                    }
                    return;
                }
            }
        }
    }

    playerCheckWeaponReload();
    p = gPlayer;
    if (p->uInvState == 10) {
        return;
    }

    bool heavyEmpty = false;
    if (p->iNextWeapon == 1) {
        Instance* heavyInst = InvItems(p)[1].pInst;
        void* weapInfo = reinterpret_cast<void*>(Retail_InstanceQuery(heavyInst, 0x30));
        const uint32_t clipAmmo = static_cast<uint32_t>(Retail_InstanceQuery(heavyInst, 0x4a));
        const signed char ammoType = FieldAt<signed char>(weapInfo, 0x18);
        p = gPlayer;
        uint16_t* bankSlot = (ammoType != -1) ? &p->uAmmoBank[static_cast<int>(ammoType)] : nullptr;
        if (clipAmmo == 0 && bankSlot && *bankSlot == 0 && (FieldAt<uint32_t>(weapInfo, 0xa0) & 0x800000u) == 0) {
            heavyEmpty = true;
        }
    }

    if ((p->uCombatFlags & 0x04u) != 0) {
        if (playerCombatAllowed()) {
            if (playerCanAttackNow()) {
                playerStartGearUse(3);
                gPlayer->uCombatFlags &= ~0x04u;
            }
            return;
        }
        p->uCombatFlags &= ~0x04u;
        p = gPlayer;
    }

    const bool altFirePressed = Retail_CheckInputButton(0x11e8, 0x10)
        || (playerWeaponAuto() && Retail_CheckInputButton(0x11e8, 0x04));
    if (altFirePressed) {
        if (heavyEmpty) {
            if (playerCombatAllowed()) {
                playerInvSelectFromList(4, 1);
            }
            return;
        }
        p = gPlayer;
        if (playerCanAttackNow() && p->iCurWeapon == p->iNextWeapon && (FieldAt<uint32_t>(p, 0x200) & 0x1c8030b8u) == 0) {
            if (playerFindIncidentalTarget(true) != nullptr) {
                p = gPlayer;
                if ((p->iCombatLockMode == 2 || p->iCombatLockMode == 0) && (p->uCombatFlags & 0x3000000u) == 0) {
                    p->uCombatFlags |= 0x800000u;
                }
                playerStartAttack(true);
            }
        }
        p = gPlayer;
    }

    if ((p->uCombatFlags & 0x8020u) != 0) {
        return;
    }

    if (!Retail_CheckInputButton(0x1188, 0x04)) {
        return;
    }
    if (!Retail_CheckInputButtonAny(0x1188, 0x10)) {
        if (!playerWeaponAuto()) {
            return;
        }
        p = gPlayer;
    }

    if (heavyEmpty) {
        if (playerCombatAllowed()) {
            playerInvSelectFromList(4, 1);
        }
        return;
    }

    if (!playerCanAttackNow()) {
        return;
    }
    if (p->iCurWeapon == -1) {
        return;
    }

    if (p->iNextWeapon != p->iCurWeapon) {
        p->uCombatFlags |= 0x40000000u;
        p = gPlayer;
        if (p->iNextWeapon == 0) {
            playerInvSetState(11);
            return;
        }
        playerInvPutItemAway();
        playerInvSelectWeapon(gPlayer->iNextWeapon);
        playerInvSetState(1);
        return;
    }

    SenseTarget* target = Retail_SenseGetBestTarget(CombatSenseManager(), 0);
    p = gPlayer;
    if (FieldAt<float>(p, 0x6fc) >= 0.0f && target != nullptr) {
        FieldAt<float>(p, 0x6fc) = -1.0f;
        playerClearForcedTarget();
        p = gPlayer;
    }

    if ((p->uCombatFlags & 0x40000u) != 0 && target != nullptr) {
        void** lockHandle = reinterpret_cast<void**>(RawBytes(p) + 0x4c0);
        if (Retail_SenseTargetMatchesHandle(target, lockHandle) && p->iCombatLockMode != 0) {
            Retail_ReleaseHandleRef(lockHandle);
            playerInvEndLockCameraControl();
            gPlayer->uCombatFlags |= 0x80000u;
        }
    }

    playerStartAttack(false);
}

// ---------------------------------------------------------------------------
// Proc 197: 0x005b1600 (PDB: 0x005b3f00 / ?playerInvProcess@@YAXPAUInstance@@@Z)
// ---------------------------------------------------------------------------
void playerInvProcess(Instance* instance)
{
    if (GetPlayerSMStateId() == 10 || FieldAt<uint32_t>(playerData, 0x4f4) == 3) {
        return;
    }

    Player* p = gPlayer;
    if (FieldAt<float>(p, 0x5a0) <= 0.0f) {
        if (p->iCurItem != -1 && p->uInvState != 0 && p->uInvState != 11) {
            playerInvPutItemAway();
        }
        return;
    }

    if ((p->uCombatFlags & 0x3000000u) != 0) {
        const uint32_t modeFlags = FieldAt<uint32_t>(p, 0x24);
        if (modeFlags == 0x40000u || modeFlags == 0x100u) {
            playerInvEndCombatMode();
            playerInvPutItemAway();
            p = gPlayer;
        }
    }

    if (p->iCombatLockMode == 3) {
        bool wantCombat = false;
        SenseTarget* target = playerGetTarget();
        SenseTarget* ruleTarget = Retail_SenseFindTargetByRule(CombatSenseManager(), 0, FieldAt<void*>(playerData, 0x424), 0);

        if (GetPlayerSMModeId() != 0x20) {
            wantCombat = Retail_CheckInputButton(0x11b8, 0x04);
            const int stateId = GetPlayerSMStateId();
            if (stateId == 0x18 || stateId == 0x21 || (FieldAt<uint8_t>(gPlayer, 0x443) & 0x30u) != 0) {
                wantCombat = true;
            } else if ((GameFlags() & 0x10000000u) != 0 && target != nullptr) {
                if (FieldAt<float>(gPlayer, 0x4d4) > 0.0f || Retail_CheckInputButton(0x1188, 0x04)) {
                    wantCombat = true;
                }
            }
        }

        if ((gPlayer->uCombatFlags & 0x3000000u) != 0) {
            if (!wantCombat) {
                playerInvEndCombatMode();
            }
        } else if (wantCombat && playerCombatAllowed()) {
            if (!target && !ruleTarget) {
                playerInvEnterIndicatorMode();
            } else if (Retail_CheckInputButton(0x11b8, 0x04) && (GameFlags() & 0x20000000u) != 0) {
                if (ruleTarget) {
                    Retail_SenseSetLockTarget(CombatSenseManager(), 0, ruleTarget);
                } else {
                    Retail_SenseUnlockType(CombatSenseManager(), 0);
                }
                playerInvEnterLockMode();
            } else {
                if (target) {
                    Retail_SenseUnlockType(CombatSenseManager(), 0);
                } else {
                    Retail_SenseSetLockTarget(CombatSenseManager(), 0, ruleTarget);
                }
                playerInvEnterLockMode();
            }
        }

        p = gPlayer;
        if ((p->uCombatFlags & 0x3000000u) == 0 && FieldAt<float>(p, 0x4cc) <= 0.0f
            && GetPlayerSMModeId() != 0x20 && p->uInvState == 2) {
            playerInvSetState(11);
        }

        if (!Retail_CombatReticleIsActive(FieldAt<void*>(gPlayer, 0x538))) {
            p = gPlayer;
            if (p->iCurWeapon != -1) {
                Instance* weapInst = InvItems(p)[static_cast<int>(p->iCurWeapon)].pInst;
                if (weapInst) {
                    void* weapInfo = reinterpret_cast<void*>(Retail_InstanceQuery(weapInst, 0x30));
                    Retail_CombatReticleSetParams(
                        FieldAt<void*>(gPlayer, 0x538),
                        FieldAt<float>(weapInfo, 0x20),
                        FieldAt<float>(weapInfo, 0x1c));
                }
            }
        }
    } else {
        bool endCombat = false;
        if (p->iCombatLockMode == 1) {
            const int stateId = GetPlayerSMStateId();
            if (stateId != 0x18 && stateId != 0x21
                && (p->uCombatFlags & 0x30000000u) == 0
                && (p->uCombatFlags & 0x3000000u) != 0
                && !Retail_CheckInputButton(0x11b8, 0x04)
                && FieldAt<float>(p, 0x4d4) == 0.0f) {
                endCombat = true;
            }
        } else {
            if (p->iCombatLockMode == 0 && (FieldAt<uint8_t>(p, 0x443) & 0x01u) != 0 && FieldAt<float>(p, 0x4cc) <= 0.0f) {
                endCombat = true;
            } else if (p->uInvState == 2 && (p->uCombatFlags & 0x800000u) != 0) {
                endCombat = true;
            }
        }

        if (endCombat) {
            playerInvEndCombatMode();
            p = gPlayer;
        }

        if (((p->uCombatFlags >> 25) & 1u) != 0) {
            if (playerGetTarget() == nullptr) {
                playerInvEnterIndicatorMode();
            }
        } else if ((p->uCombatFlags & 0x3000000u) == 0
            && GetPlayerSMModeId() != 0x20
            && (p->uCombatFlags & 0x2000u) == 0
            && p->uInvState == 2) {
            playerInvSetState(11);
        }
    }

    p = gPlayer;
    if (p->iCurWeapon != p->iNextWeapon && playerCanAttackNow()) {
        if (p->iCurItem <= 1 && p->uInvState != 0) {
            if (p->uInvState != 11) {
                playerInvSetState(11);
            }
        } else {
            playerInvSelectWeapon(p->iNextWeapon);
        }
        p = gPlayer;
    }

    p->uCombatFlags &= ~2u;
    Retail_SenseUpdate(CombatSenseManager(), s_timeScale);
    playerProcessCombatLock();
    Retail_CombatReticleProcess(FieldAt<void*>(gPlayer, 0x538));
    playerUpdateTargetPos(false);

    p = gPlayer;
    if ((p->uCombatFlags & 0x2000u) != 0) {
        const float angle = Retail_CalcAngleToPoint(
            reinterpret_cast<const cdc::Vector3*>(RawBytes(s_playerInstance) + 0x10),
            reinterpret_cast<const cdc::Vector3*>(RawBytes(p) + 0x760));
        Retail_InterpoBlendSetYaw(FieldAt<void*>(gPlayer, 0xd08), angle, 1, 0);
        if (FieldAt<float>(gPlayer, 0x4d0) == 0.0f) {
            playerStartGearUse(2);
            gPlayer->uCombatFlags &= ~0x2000u;
        }
        p = gPlayer;
    }

    uint8_t* upperProc = RawBytes(FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04)) + 0x5f0;
    const int expectedBlend = playerQueryCombatBlendIndex(instance);
    if (expectedBlend > -1) {
        if (Retail_AnimProcGetAnimId(upperProc) == expectedBlend && Retail_AnimProcIsDone(upperProc, 1)) {
            playerInvHandleAnimDone(instance);
        }
        p = gPlayer;
    }

    if (p->uInvState == 0 && p->iCurWeapon != -1) {
        const bool inCombatMode = (GetPlayerSMModeId() == 0x20)
            || ((p->uCombatFlags & 0x3000000u) != 0 && GetPlayerSMStateId() != 9);
        if (inCombatMode) {
            p->iCurWeapon = p->iNextWeapon;
            gPlayer->iCurItem = gPlayer->iCurWeapon;
            playerInvSetState(1);
            p = gPlayer;
        }
    }

    if (FieldAt<float>(p, 0x6f4) == 0.0f) {
        switch (p->uInvState) {
        case 3: playerInvSetState(4); break;
        case 4: playerInvSetState(5); break;
        case 5: playerInvSetState(6); break;
        case 6: playerInvSetState(7); break;
        default: FieldAt<float>(p, 0x6f4) = -1.0f; break;
        }
    }

    playerInvUpdateBoneset(instance);
    playerInvTestAutopickup(instance);
    playerHandleWeaponsFire();
    FieldAt<uint32_t>(gPlayer, 0x508) = 0;

    void* pdInst = FieldAt<void*>(instance, 0x23c);
    Instance* grappled = Retail_GetGrappleInstance(pdInst);
    GrappleTargetGlobalPtr() = nullptr;
    if (grappled) {
        Retail_GrappleUpdateAttached(pdInst);
        if ((gPlayer->uCombatFlags & 0x1000u) != 0) {
            bool releaseGrapple = false;
            void* comp = Retail_InstanceGetComponent(grappled, 0xd7);
            if (!comp) {
                releaseGrapple = true;
            } else {
                const uint32_t cFlags = FieldAt<uint32_t>(comp, 0xa4);
                if ((cFlags & 0x20u) != 0 || (cFlags & 0x800000u) != 0) {
                    releaseGrapple = true;
                } else if ((gPlayer->uCombatFlags & 0x800u) == 0) {
                    Instance* grapInst = InvItems(gPlayer)[2].pInst;
                    const cdc::Vector3& a = FieldAt<cdc::Vector3>(grapInst, 0x10);
                    const cdc::Vector3& b = FieldAt<cdc::Vector3>(grappled, 0x10);
                    const float dist = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y) + (b.z - a.z) * (b.z - a.z));
                    if (dist > FieldAt<float>(playerData, 0x7b4)) {
                        releaseGrapple = true;
                    }
                }
            }
            if (releaseGrapple) {
                Retail_InstancePost(grappled, 0x800087u, 0);
            }
        }
    } else if (gPlayer->iCurItem == 2 && (gPlayer->uCombatFlags & 0x40u) != 0) {
        Retail_InstancePost(instance, 0x800087u, 0);
    }

    playerProcessAerialAssault();

    if (GetPlayerSMModeId() == 0x20) {
        Instance* heavyInst = InvItems(gPlayer)[1].pInst;
        if (heavyInst) {
            FieldAt<uint8_t>(heavyInst, 0xd0) = 0;
            const float aimBlend = Retail_CameraGetAccurateAimBlend(reinterpret_cast<void*>(0x010fc5a0u));
            if (aimBlend > 0.0f) {
                if (gPlayer->iCurWeapon == 0) {
                    FieldAt<float>(heavyInst, 0xcc) = 1.0f - (aimBlend / FieldAt<float>(playerData, 0x800));
                }
            } else if (gPlayer->iCurWeapon == 1) {
                if (gPlayer->iCurItem == 1) {
                    uint8_t* proc = RawBytes(FieldAt<void*>(FieldAt<void*>(instance, 0xf4), 0x04)) + 0x5f0;
                    if (gPlayer->uInvState == 1) {
                        void* curAnim = Retail_AnimProcGetCurAnim(proc);
                        const float total = static_cast<float>(static_cast<int>(FieldAt<int16_t>(curAnim, 0x1c)) * static_cast<int>(FieldAt<int16_t>(curAnim, 0x1a)));
                        FieldAt<float>(heavyInst, 0xcc) = 1.0f - (Retail_AnimProcGetCurTime(proc) / total);
                    } else if (gPlayer->uInvState == 11) {
                        void* curAnim = Retail_AnimProcGetCurAnim(proc);
                        const float total = static_cast<float>(static_cast<int>(FieldAt<int16_t>(curAnim, 0x1c)) * static_cast<int>(FieldAt<int16_t>(curAnim, 0x1a)));
                        FieldAt<float>(heavyInst, 0xcc) = Retail_AnimProcGetCurTime(proc) / total;
                    } else {
                        FieldAt<float>(heavyInst, 0xcc) = 0.0f;
                    }
                }
            } else {
                FieldAt<float>(heavyInst, 0xcc) = 1.0f;
            }
        }
    } else {
        Instance* heavyInst = InvItems(gPlayer)[1].pInst;
        if (heavyInst) {
            FieldAt<uint8_t>(heavyInst, 0xd0) = 0;
            FieldAt<float>(heavyInst, 0xcc) = 0.0f;
        }
    }

    playerInvGrappleBlingProcess();
    if (!InputDeviceReadyFlag() && playerInvInUse() && gPlayer->iCurItem == 9) {
        playerInvPutItemAway();
    }
    GrappleBlingUsedFlag() = 0;
}

// ---------------------------------------------------------------------------
// Proc 198: 0x005b1ea0 (PDB: 0x005b47a0 / ?playerHandleCombatMessages@@YAPAUMessage@@PAUPlayerData@@PAU1@@Z)
// ---------------------------------------------------------------------------
Message* playerHandleCombatMessages(PlayerData* pd, Message* msg)
{
    const uint32_t msgId = FieldAt<uint32_t>(msg, 0x00);
    const uintptr_t msgData = FieldAt<uintptr_t>(msg, 0x04);

    switch (msgId) {
    case 0x80000056u: {
        Player* p = gPlayer;
        if ((p->uInvState < 3 || p->uInvState >= 6) && (p->uInvState == 7 || p->uInvState == 6)) {
            if ((p->uCombatFlags & 0x3000000u) != 0 || FieldAt<float>(p, 0x4cc) > 0.0f || GetPlayerSMModeId() == 0x20) {
                playerInvSetState(2);
            } else {
                playerInvSetState(11);
            }
        }
        return msg;
    }

    case 0x80000060u:
    case 0x80000061u:
    case 0x80000062u:
    case 0x80000063u: {
        const uint32_t st = gPlayer->uInvState;
        if (st >= 8 && st <= 9) {
            return nullptr;
        }
        return msg;
    }

    case 0x80000064u: {
        Player* p = gPlayer;
        if (p->iCurGear == -1) {
            return msg;
        }
        Instance* gearInst = InvItems(p)[static_cast<int>(p->iCurGear)].pInst;
        if (!gearInst) {
            return msg;
        }
        void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(gearInst, 0x2f));
        if (!playerCanAttackNow()) {
            return msg;
        }
        p = gPlayer;
        if ((p->uCombatFlags & 0x3000000u) == 0 && GetPlayerSMModeId() != 0x20) {
            if (playerInvInUse()) {
                return msg;
            }
            if (p->iCurGear == 3 && ((p->uCombatFlags >> 24) & 1u) != 0 && Retail_SenseGetBestTarget(CombatSenseManager(), 0) != nullptr) {
                gPlayer->uCombatFlags |= 0x4000u;
                playerInvEnterLockMode();
            }
            playerStartGearUse(-1);
            return nullptr;
        }

        if (itemInfo && FieldAt<uint8_t>(itemInfo, 0x14) == 3) {
            playerStartGearUse(-1);
            return nullptr;
        }

        if (GetPlayerSMModeId() != 0x20 || p->iCurGear != 2) {
            return nullptr;
        }

        p->uCombatFlags |= 0x10000u;
        Instance* grappleHint = FieldAt<Instance*>(gPlayer, 0x4c4);
        if (grappleHint && Retail_SenseCheckInstanceType(CombatSenseManager(), grappleHint, 3)
            && FieldAt<float>(gPlayer, 0x4c8) <= FieldAt<float>(playerData, 0x7bc)) {
            playerInvSetState(11);
            gPlayer->uCombatFlags |= 0x2000u;
            FieldAt<float>(gPlayer, 0x4d0) = FieldAt<float>(playerData, 0x818);
            FieldAt<uint32_t>(gPlayer, 0x28) = 1;
            Retail_InterpoBlendSetZone(FieldAt<void*>(gPlayer, 0xd08), 2);
            return nullptr;
        }
        playerInvPutItemAway();
        playerStartGearUse(-1);
        return nullptr;
    }

    case 0x800000bcu:
        Retail_HUDNotifyWeaponChange();
        return msg;

    case 0x800000bdu: {
        Player* p = gPlayer;
        if (p->iCombatLockMode != 1 && p->iCombatLockMode != 2 && p->iCombatLockMode != 0) {
            return msg;
        }
        if (!playerCombatAllowed()) {
            return nullptr;
        }
        void* pdInst = FieldAt<void*>(s_playerInstance, 0x23c);
        void* pdMode = FieldAt<void*>(FieldAt<void*>(pdInst, 0x04), 0x10);
        const int stateId = GetPlayerSMStateId();
        if (stateId == 0x18 || stateId == 0x21 || (p->uCombatFlags & 0x30000000u) != 0) {
            return msg;
        }
        if ((p->uCombatFlags & 0x3000000u) != 0) {
            playerInvEndCombatMode();
            return msg;
        }
        if (FieldAt<int>(pdMode, 0x04) == 0x20) {
            return msg;
        }
        playerInvEnterIndicatorMode();
        return msg;
    }

    case 0x800000d4u:
        return msg;

    case 0x800000ddu: {
        if ((GlobalInputFlags() & 0x800u) != 0) {
            return nullptr;
        }
        Instance* grapInst = InvItems(gPlayer)[2].pInst;
        if (!grapInst || !playerCanAttackNow() || Retail_InstanceQuery(grapInst, 0x128) == 0) {
            return msg;
        }
        if (GetPlayerSMModeId() == 0x20) {
            if (playerIsSniping()) {
                return nullptr;
            }
            Instance* grappleHint = FieldAt<Instance*>(gPlayer, 0x4c4);
            if (grappleHint && Retail_SenseCheckInstanceType(CombatSenseManager(), grappleHint, 3)
                && FieldAt<float>(gPlayer, 0x4c8) <= FieldAt<float>(playerData, 0x7bc)) {
                playerInvSetState(11);
                gPlayer->uCombatFlags |= 0x2000u;
                FieldAt<float>(gPlayer, 0x4d0) = FieldAt<float>(playerData, 0x818);
                FieldAt<uint32_t>(gPlayer, 0x28) = 1;
                Retail_InterpoBlendSetZone(FieldAt<void*>(gPlayer, 0xd08), 2);
            } else {
                playerInvPutItemAway();
                playerStartGearUse(2);
            }
            gPlayer->uCombatFlags |= 0x10000u;
            return nullptr;
        }
        if (playerInvInUse()) {
            return msg;
        }
        playerStartGearUse(2);
        return nullptr;
    }

    case 0x800000deu: {
        if ((GlobalInputFlags() & 0x800u) != 0) {
            return nullptr;
        }
        Player* p = gPlayer;
        Instance* grenadeInst = InvItems(p)[3].pInst;
        if (!grenadeInst) {
            return msg;
        }
        const int stateId = GetPlayerSMStateId();
        if (stateId == 0x18 || stateId == 0x21 || (p->uCombatFlags & 0x30000000u) != 0) {
            return nullptr;
        }
        if (playerCanAttackNow()) {
            if (GetPlayerSMModeId() == 0x20) {
                if (p->iCurWeapon != -1 && p->uInvState != 2) {
                    return nullptr;
                }
            } else if ((p->uCombatFlags & 0x3000000u) != 0) {
                if (((p->uCombatFlags >> 24) & 1u) != 0 && Retail_SenseGetBestTarget(CombatSenseManager(), 0) != nullptr) {
                    playerInvEnterLockMode();
                    playerStartGearUse(3);
                    return nullptr;
                }
            } else if (playerInvInUse()) {
                return nullptr;
            }
            playerStartGearUse(3);
            return nullptr;
        }
        if (Retail_InstanceQuery(grenadeInst, 0x4a) != 0 && playerCombatAllowed()) {
            gPlayer->uCombatFlags |= 0x04u;
        }
        return nullptr;
    }

    case 0x800000dfu: {
        if ((GlobalInputFlags() & 0x800u) != 0) {
            return nullptr;
        }
        Instance* hpInst = InvItems(gPlayer)[6].pInst;
        if (!hpInst || GetPlayerSMModeId() == 0x0a) {
            return msg;
        }
        if (Retail_GetMaxHealth() <= FieldAt<float>(gPlayer, 0x5a0)) {
            return msg;
        }
        playerStartGearUse(6);
        return nullptr;
    }

    case 0x800000e0u: {
        if ((GlobalInputFlags() & 0x800u) != 0) {
            return nullptr;
        }
        Instance* lightInst = InvItems(gPlayer)[8].pInst;
        if (!lightInst) {
            return msg;
        }
        void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(lightInst, 0x2f));
        if (itemInfo && FieldAt<uint8_t>(itemInfo, 0x14) == 3) {
            return msg;
        }
        if (GetPlayerSMModeId() == 0x0a) {
            return nullptr;
        }
        playerStartGearUse(8);
        return nullptr;
    }

    case 0x800000e1u: {
        if ((GlobalInputFlags() & 0x800u) != 0) {
            return nullptr;
        }
        Instance* lightInst = InvItems(gPlayer)[8].pInst;
        if (!lightInst) {
            return msg;
        }
        if (!playerCanAttackNow() || playerInvInUse()) {
            return nullptr;
        }
        void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(lightInst, 0x2f));
        if (itemInfo && FieldAt<uint8_t>(itemInfo, 0x14) == 3) {
            playerStartGearUse(8);
        }
        return nullptr;
    }

    case 0x800000e2u: {
        if ((GlobalInputFlags() & 0x800u) != 0) {
            return nullptr;
        }
        if (Retail_InterpoBlendGetMode(FieldAt<void*>(gPlayer, 0xd08)) == 0x20) {
            return nullptr;
        }
        if (playerInvInUse() || !playerCanAttackNow()) {
            return msg;
        }
        if (FieldAt<uint8_t>(gPlayer, 0x750) == 0 || GrappleBlingUsedFlag() != 0) {
            return msg;
        }
        Retail_GrapplePrepare();
        playerStartGearUse(9);
        return nullptr;
    }

    case 0x40027u:
        if (gPlayer->iCurItem == 9 && playerInvInUse()) {
            playerInvPutItemAway();
        }
        return msg;

    case 0x40077u: {
        const int slot = static_cast<int>(msgData);
        if (slot > -1 && slot < 11) {
            Instance* rh = InvItems(gPlayer)[slot].pInst;
            Instance* lh = InvItems(gPlayer)[slot].pInstLH;
            if (rh) FieldAt<uint32_t>(rh, 0xa4) |= 0x800u;
            if (lh) FieldAt<uint32_t>(lh, 0xa4) |= 0x800u;
        }
        return nullptr;
    }

    case 0x40078u: {
        if (FieldAt<uint16_t>(FieldAt<void*>(s_playerInstance, 0x1c0), 0xd0) == 0) {
            const int slot = static_cast<int>(msgData);
            if (slot > -1 && slot < 11) {
                Instance* rh = InvItems(gPlayer)[slot].pInst;
                Instance* lh = InvItems(gPlayer)[slot].pInstLH;
                if (rh) FieldAt<uint32_t>(rh, 0xa4) &= ~0x800u;
                if (lh) FieldAt<uint32_t>(lh, 0xa4) &= ~0x800u;
            }
        }
        return nullptr;
    }

    case 0x40079u: {
        for (int slot = 0; slot < 11; ++slot) {
            if (slot == 6) continue;
            Instance* rh = InvItems(gPlayer)[slot].pInst;
            Instance* lh = InvItems(gPlayer)[slot].pInstLH;
            if (rh) {
                void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(rh, 0x2f));
                if (itemInfo && FieldAt<uint8_t>(itemInfo, 0x14) == 3) {
                    continue;
                }
                FieldAt<uint32_t>(rh, 0xa4) |= 0x800u;
            }
            if (lh) {
                FieldAt<uint32_t>(lh, 0xa4) |= 0x800u;
            }
        }
        return nullptr;
    }

    case 0x4007au: {
        if (FieldAt<uint16_t>(FieldAt<void*>(s_playerInstance, 0x1c0), 0xd0) == 0) {
            for (int slot = 0; slot < 11; ++slot) {
                if (slot == 6) continue;
                Instance* rh = InvItems(gPlayer)[slot].pInst;
                Instance* lh = InvItems(gPlayer)[slot].pInstLH;
                if (rh) {
                    void* itemInfo = reinterpret_cast<void*>(Retail_InstanceQuery(rh, 0x2f));
                    if (itemInfo && FieldAt<uint8_t>(itemInfo, 0x14) == 3) {
                        continue;
                    }
                    FieldAt<uint32_t>(rh, 0xa4) &= ~0x800u;
                }
                if (lh) {
                    FieldAt<uint32_t>(lh, 0xa4) &= ~0x800u;
                }
            }
        }
        return nullptr;
    }

    case 0x800084u: {
        if (FieldAt<uint32_t>(gPlayer, 0x530) != 0) {
            return msg;
        }
        gPlayer->uCombatFlags |= 0x1000u;
        gPlayer->uCombatFlags &= ~0x10000u;
        FieldAt<void*>(gPlayer, 0x4c4) = nullptr;

        if (gPlayer->iCurItem != 2 || gPlayer->uInvState != 8) {
            return nullptr;
        }

        Instance* attached = reinterpret_cast<Instance*>(msgData);
        if (attached) {
            if (InvItems(gPlayer)[2].pInst == nullptr) {
                playerInvSetState(0);
                return nullptr;
            }
            if ((gPlayer->uCombatFlags & 0x800u) == 0) {
                playerInvSetState(9);
                return nullptr;
            }
            int swingParam = 0;
            void* comp = Retail_InstanceGetComponent(attached, 0xd7);
            if (comp) {
                void* p98 = FieldAt<void*>(comp, 0x98);
                if (p98) {
                    void* p64 = FieldAt<void*>(p98, 0x64);
                    if (p64) {
                        swingParam = static_cast<int>(FieldAt<float>(p64, 0x14));
                    }
                }
            }
            if (Retail_GrappleShouldStartSwing(pd)) {
                FieldAt<uint32_t>(gPlayer, 0x788) = FieldAt<uint32_t>(FieldAt<void*>(attached, 0x94), 0x08);
                playerInvSetState(9);
                Retail_StateMachinePostState(gPlayerSM, 0x3a, swingParam);
                return nullptr;
            }
        }

        FieldAt<cdc::Vector3>(gPlayer, 0xca0) = FieldAt<cdc::Vector3>(s_playerInstance, 0x180);
        Retail_StateMachinePostState(gPlayerSM, 0x02, 0);
        playerInvSetState(11);
        return nullptr;
    }

    case 0x800087u:
        if (gPlayer->iCurItem == 2) {
            playerInvSetState(11);
        }
        return msg;

    case 0x800120u:
        playerInvUseItem();
        return nullptr;

    case 0x800121u: {
        Instance* targetInst = FieldAt<Instance*>(reinterpret_cast<void*>(msgData), 0x00);
        Retail_CombatReticleSetHasTarget(FieldAt<void*>(gPlayer, 0x538), targetInst != nullptr);
        Instance* curVictim = playerGetVictim();
        if (targetInst && targetInst != curVictim && ((gPlayer->uCombatFlags >> 25) & 1u) != 0) {
            if (!Retail_SenseIsTargetObstructed(CombatSenseManager(), 0)) {
                if ((FieldAt<uint32_t>(targetInst, 0xa4) & 0x400000u) != 0) {
                    targetInst = FieldAt<Instance*>(targetInst, 0xf0);
                }
                if (targetInst) {
                    SenseTarget* st = Retail_SenseFindTargetForInstance(CombatSenseManager(), targetInst, 0);
                    if (st) {
                        Retail_SenseSetLockTarget(CombatSenseManager(), 0, st);
                        FieldAt<float>(gPlayer, 0x714) = -1.0f;
                    }
                }
            }
        }
        return nullptr;
    }

    case 0x800125u: {
        void* sfx = FieldAt<void*>(playerData, 0x3a0);
        if (sfx) {
            uint32_t hitId = FieldAt<uint32_t>(reinterpret_cast<void*>(msgData), 0x00);
            if (FieldAt<uint32_t>(gPlayer, 0x508) != hitId) {
                FieldAt<uint32_t>(gPlayer, 0x508) = hitId;
                Retail_PlaySfxAtPos(reinterpret_cast<const cdc::Vector3*>(msgData + 0x10), sfx);
            }
        }
        return nullptr;
    }

    case 0x800204u: {
        if (Retail_CombatReticleIsActive(FieldAt<void*>(gPlayer, 0x538))) {
            void* hitData = reinterpret_cast<void*>(msgData);
            if (FieldAt<uint32_t>(hitData, 0x00) == 0) {
                void* attackerRef = FieldAt<void*>(hitData, 0x04);
                if (attackerRef) {
                    Instance* attacker = Retail_ResolveInstanceRef(RawBytes(attackerRef) + 0x04);
                    if (attacker && Retail_InstanceQuery(attacker, 0x01) == 0x200u) {
                        if (((gPlayer->uCombatFlags >> 29) & 1u) != 0) {
                            FieldAt<float>(gPlayer, 0x6fc) = FieldAt<float>(playerData, 0x36c);
                        } else {
                            FieldAt<float>(gPlayer, 0x6fc) = static_cast<float>(FieldAt<uint16_t>(playerData, 0x342));
                        }
                        playerSetForcedTarget(attacker, FieldAt<int>(attackerRef, 0x0c), false);
                    }
                }
            }
        }
        return nullptr;
    }

    case 0x1000000u: {
        Instance* targetInst = FieldAt<Instance*>(reinterpret_cast<void*>(msgData), 0x28);
        if (!targetInst || targetInst == s_playerInstance) {
            if (gPlayer->iCurItem == 9 && playerInvInUse()) {
                playerInvPutItemAway();
            }
        }
        return msg;
    }

    case 0x2000005u: {
        void* handleObj = FieldAt<void*>(gPlayer, 0x510);
        Instance* tracked = Retail_ResolveInstanceRef(RawBytes(FieldAt<void*>(handleObj, 0x00)) + 0x04);
        void* evData = reinterpret_cast<void*>(msgData);
        if (tracked == FieldAt<Instance*>(evData, 0x04)) {
            FieldAt<uint32_t>(gPlayer, 0x514) = FieldAt<uint32_t>(evData, 0x08);
        }
        return nullptr;
    }

    case 0x8000011u: {
        void* animEv = reinterpret_cast<void*>(msgData);
        if (FieldAt<uint8_t>(animEv, 0x08) == 1) {
            if (playerInvHandleAnimDone(FieldAt<Instance*>(animEv, 0x00))) {
                return nullptr;
            }
        }
        return msg;
    }

    case 0x10000000u:
        if (GetPlayerSMModeId() == 0x20) {
            return nullptr;
        }
        if (gPlayer->uInvState == 7) {
            if ((gPlayer->uCombatFlags & 0x3000000u) != 0 || FieldAt<float>(gPlayer, 0x4cc) > 0.0f) {
                playerInvSetState(2);
            } else {
                playerInvSetState(11);
            }
        }
        return msg;

    case 0x200000bdu: {
        Player* p = gPlayer;
        if (p->iCombatLockMode == 1) {
            const int stateId = GetPlayerSMStateId();
            if (stateId != 0x18 && stateId != 0x21
                && (p->uCombatFlags & 0x30000000u) == 0
                && ((p->uCombatFlags >> 25) & 1u) != 0
                && playerGetTarget() == nullptr) {
                playerInvEndCombatMode();
            }
        }
        return msg;
    }

    default:
        return msg;
    }
}
