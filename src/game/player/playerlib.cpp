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
    (void)cs; (void)section;
    return (gPlayer != nullptr) ? gPlayer->vanim : -1;
}

// 0x005a29f0 (PDB: 0x005a52c0 / ?playerQueryCombatBlendIndex@@YAHPAUInstance@@@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::iCurWeapon]
int playerQueryCombatBlendIndex(Instance* instance)
{
    (void)instance;
    return (gPlayer != nullptr) ? static_cast<int>(gPlayer->iCurWeapon) : -1;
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
    Instance* weap = razGetCurrentItem(false);
    if (weap == nullptr) {
        return false;
    }
    const uintptr_t weapProp = Retail_InstanceQuery(weap, 0x30);
    return (weapProp != 0) && ((FieldAt<uint32_t>(reinterpret_cast<void*>(weapProp), 0xa0) & 0x00000001u) != 0);
}

// 0x005a4240 (PDB: 0x005a6b10 / ?playerWeaponAuto@@YA_NXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + playerSetWeaponIKFlags]
bool playerWeaponAuto()
{
    Instance* weap = razGetCurrentItem(false);
    if (weap == nullptr) {
        return false;
    }
    const uintptr_t weapProp = Retail_InstanceQuery(weap, 0x30);
    return (weapProp != 0) && ((FieldAt<uint32_t>(reinterpret_cast<void*>(weapProp), 0xa0) & 0x00000002u) != 0);
}

// 0x005a4290 (PDB: 0x005a6b60 / ?playerInvItemThrown@@YA_ND@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB]
bool playerInvItemThrown(char item)
{
    const signed char slot = (item == -1) ? gPlayer->iCurItem : static_cast<signed char>(item);
    return (slot == 3);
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
    (void)checkActive;
    return playerGetCombatTarget();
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
    return (gPlayer != nullptr) && (gPlayer->iCombatLockMode == 0);
}

// 0x005a46d0 (PDB: 0x005a6fa0 / ?PLAYER_MoveItemToReady@@YAXD@Z)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::invItems]
void PLAYER_MoveItemToReady(char item)
{
    if (gPlayer == nullptr || item == -1) {
        return;
    }
    gPlayer->iCurItem = static_cast<signed char>(item);
    Retail_PlayerInvSetState(2);
}

// 0x005a48d0 (PDB: 0x005a71a0 / ?PLAYER_MoveItemToAway@@YAXXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + Player::uInvState]
void PLAYER_MoveItemToAway()
{
    if (gPlayer == nullptr) {
        return;
    }
    Retail_PlayerInvSetState(0);
}

// 0x005a4a20 (PDB: 0x005a72f0 / ?PLAYER_IsInWeaponCombatMode@@YA_NXZ)
// [SecuROM-wrapped in retail trl.exe — reconstructed from PDB + playerInvIsWeapon/playerCombatMovement]
bool PLAYER_IsInWeaponCombatMode()
{
    return playerCombatMovement() && playerInvIsWeapon(-1);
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
// TODO(playerlib Part 2): Procs 115..176 (PDB 0x005a9430..0x005af94f)
// TODO(playerlib Part 3): Procs 177..198 (PDB 0x005af950..0x005b56a8)
// ---------------------------------------------------------------------------
