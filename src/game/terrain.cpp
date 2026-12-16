#include "game/terrain.h"

#include "game/Pipe3d.h"
#include "game/Stream/stream.h"
#include "game/fxdraw.h"

#include <cmath>
#include <cstring>

namespace {

constexpr int kMaxFSFXStack = 4;
constexpr int kMaxStreamUnits = 8;
constexpr int kNumWindVectors = 8;

#ifdef TRL_USE_RETAIL_GLOBALS

inline uint8_t* GameTrackerBase() {
    return reinterpret_cast<uint8_t*>(0x010e52b0u);
}
inline uint8_t* CameraBase() {
    return reinterpret_cast<uint8_t*>(0x010fc5a0u);
}
inline uint8_t* StreamListBase() {
    return reinterpret_cast<uint8_t*>(0x01158238u);
}
inline TerrainFSFXStackEntry* FSFXStackSlots() {
    return reinterpret_cast<TerrainFSFXStackEntry*>(0x010fa240u);
}
inline int32_t& TerrainWindTime() {
    return *reinterpret_cast<int32_t*>(0x010fa190u);
}
inline int32_t& TerrainWindMode() {
    return *reinterpret_cast<int32_t*>(0x010fa194u);
}
inline int32_t& TerrainWindGust() {
    return *reinterpret_cast<int32_t*>(0x010fa198u);
}
inline cdc::Vector& TerrainWindMax() {
    return *reinterpret_cast<cdc::Vector*>(0x010fa1a0u);
}
inline cdc::Vector& TerrainWindMin() {
    return *reinterpret_cast<cdc::Vector*>(0x010fa1b0u);
}
inline cdc::Vector* TerrainWindVecs() {
    return reinterpret_cast<cdc::Vector*>(0x010fa1c0u);
}
inline uint32_t& RngSeed() {
    return *reinterpret_cast<uint32_t*>(0x010e591cu);
}
inline int32_t& UnderwaterEffectActive() {
    return *reinterpret_cast<int32_t*>(0x010fc874u);
}
inline int32_t& NextGenEnabled() {
    return *reinterpret_cast<int32_t*>(0x01002428u);
}
inline int32_t& WindParam0() {
    return *reinterpret_cast<int32_t*>(0x00f15a88u);
}
inline float& WindParam1() {
    return *reinterpret_cast<float*>(0x00f15a8cu);
}
inline float& WindParam2() {
    return *reinterpret_cast<float*>(0x00f15a90u);
}
inline int32_t& FlashAmount() {
    return *reinterpret_cast<int32_t*>(0x01089d4cu);
}
inline int32_t& FogFlashAmount() {
    return *reinterpret_cast<int32_t*>(0x01089d50u);
}
inline int32_t& FlashColorValue() {
    return *reinterpret_cast<int32_t*>(0x00f145c4u);
}
inline uint8_t* CineManagerPtr() {
    return *reinterpret_cast<uint8_t**>(0x010c0998u);
}
inline void* ShadowTrackerPtr() {
    return *reinterpret_cast<void**>(0x010c092cu);
}
inline uint8_t* InstanceListFirst() {
    return *reinterpret_cast<uint8_t**>(0x010c59e4u);
}

#else

static uint8_t s_gameTrackerBuf[0x200];
static uint8_t s_cameraBuf[0x500];
static uint8_t s_streamListBuf[kMaxStreamUnits * 0x5c];
static TerrainFSFXStackEntry s_fsfxStack[kMaxFSFXStack];
static int32_t s_terrainWindTime = 0;
static int32_t s_terrainWindMode = 0;
static int32_t s_terrainWindGust = 0;
static cdc::Vector s_terrainWindMax = {};
static cdc::Vector s_terrainWindMin = {};
static cdc::Vector s_terrainWindVecs[kNumWindVectors] = {};
static uint32_t s_rngSeed = 1u;
static int32_t s_underwaterEffectActive = 0;
static int32_t s_nextGenEnabled = 0;
static int32_t s_windParam0 = 0x20;
static float s_windParam1 = 0.027f;
static float s_windParam2 = 2.0f;
static int32_t s_flashAmount = 0;
static int32_t s_fogFlashAmount = 0;
static int32_t s_flashColorValue = 0xff;
static uint8_t* s_cineManager = nullptr;
static void* s_shadowTracker = nullptr;
static uint8_t* s_instanceListFirst = nullptr;

inline uint8_t* GameTrackerBase() { return s_gameTrackerBuf; }
inline uint8_t* CameraBase() { return s_cameraBuf; }
inline uint8_t* StreamListBase() { return s_streamListBuf; }
inline TerrainFSFXStackEntry* FSFXStackSlots() { return s_fsfxStack; }
inline int32_t& TerrainWindTime() { return s_terrainWindTime; }
inline int32_t& TerrainWindMode() { return s_terrainWindMode; }
inline int32_t& TerrainWindGust() { return s_terrainWindGust; }
inline cdc::Vector& TerrainWindMax() { return s_terrainWindMax; }
inline cdc::Vector& TerrainWindMin() { return s_terrainWindMin; }
inline cdc::Vector* TerrainWindVecs() { return s_terrainWindVecs; }
inline uint32_t& RngSeed() { return s_rngSeed; }
inline int32_t& UnderwaterEffectActive() { return s_underwaterEffectActive; }
inline int32_t& NextGenEnabled() { return s_nextGenEnabled; }
inline int32_t& WindParam0() { return s_windParam0; }
inline float& WindParam1() { return s_windParam1; }
inline float& WindParam2() { return s_windParam2; }
inline int32_t& FlashAmount() { return s_flashAmount; }
inline int32_t& FogFlashAmount() { return s_fogFlashAmount; }
inline int32_t& FlashColorValue() { return s_flashColorValue; }
inline uint8_t* CineManagerPtr() { return s_cineManager; }
inline void* ShadowTrackerPtr() { return s_shadowTracker; }
inline uint8_t* InstanceListFirst() { return s_instanceListFirst; }

#endif

// Retail helper: 0x00435870 (PDB: 0x00436b30 / MATH3D_rand)
inline int TerrainRand() {
    uint32_t next = RngSeed() * 0x41c64e6du + 0x3039u;
    RngSeed() = next;
    return static_cast<int>((next >> 16) & 0x7fffu);
}

inline void CallBGObjectMarkVisible(void* terrain, void* cameraCore) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*, void*);
    reinterpret_cast<Fn>(0x00412b30u)(terrain, cameraCore);
#else
    (void)terrain;
    (void)cameraCore;
#endif
}

inline void CallBGObjectProcess(void* terrain, void* cameraCore) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*, void*);
    reinterpret_cast<Fn>(0x0041da60u)(terrain, cameraCore);
#else
    (void)terrain;
    (void)cameraCore;
#endif
}

inline void CallD3DTerrainDrawGroup(void* terrain, void* group) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*, void*);
    reinterpret_cast<Fn>(0x0040c2b0u)(terrain, group);
#else
    (void)terrain;
    (void)group;
#endif
}

inline void CallDrawSetClearColor(float r, float g, float b) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(float, float, float);
    reinterpret_cast<Fn>(0x0040c590u)(r, g, b);
#else
    (void)r;
    (void)g;
    (void)b;
#endif
}

inline void CallDrawSetFog(float r, float g, float b, float fogNear, float fogFar) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(float, float, float, float, float);
    reinterpret_cast<Fn>(0x0040c600u)(r, g, b, fogNear, fogFar);
#else
    (void)r;
    (void)g;
    (void)b;
    (void)fogNear;
    (void)fogFar;
#endif
}

inline void CallDrawSetWaterEffect(int effect, int slot, int param) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(int, int, int);
    reinterpret_cast<Fn>(0x0040c6e0u)(effect, slot, param);
#else
    (void)effect;
    (void)slot;
    (void)param;
#endif
}

inline void CallDrawSetAmbientColor(const cdc::Vector* color) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(const cdc::Vector*);
    reinterpret_cast<Fn>(0x0040c820u)(color);
#else
    (void)color;
#endif
}

inline void CallDrawSetAmbientScale(const cdc::Vector* scale) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(const cdc::Vector*);
    reinterpret_cast<Fn>(0x0040c830u)(scale);
#else
    (void)scale;
#endif
}

inline void CallCameraSetClipRect(void* cameraCore) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*);
    reinterpret_cast<Fn>(0x0048e100u)(cameraCore);
#else
    (void)cameraCore;
#endif
}

inline void CallShadowDrawAll(void* shadowTracker) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*);
    reinterpret_cast<Fn>(0x0040df20u)(shadowTracker);
#else
    (void)shadowTracker;
#endif
}

inline void CallInstanceIntroduce(void* intro, int unitID, int param) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*, int, int);
    reinterpret_cast<Fn>(0x004582a0u)(intro, unitID, param);
#else
    (void)intro;
    (void)unitID;
    (void)param;
#endif
}

inline void CallInstanceMoveAttached(void* inst, const cdc::Vector* delta) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void (*)(void*, const cdc::Vector*);
    reinterpret_cast<Fn>(0x004252b0u)(inst, delta);
#else
    (void)inst;
    (void)delta;
#endif
}

inline cdc::RenderFSEffect* CallDtpGetPointer(uint32_t dtpid) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = cdc::RenderFSEffect* (*)(uint32_t);
    return reinterpret_cast<Fn>(0x005b99e0u)(dtpid);
#else
    (void)dtpid;
    return nullptr;
#endif
}

// Retail: 0x0045fb40 (MATH3D_NearestPointOnPlane) + 0x00426b00 (3D Euclidean distance)
inline float NearestPointOnPortalPlane(const cdc::Vector& v0, const cdc::Vector& normal,
                                       const cdc::Vector& pt, cdc::Vector* outNearest) {
    const float planeD = normal.x * v0.x + normal.y * v0.y + normal.z * v0.z;
    const float signedDist = (normal.x * pt.x + normal.y * pt.y + normal.z * pt.z) - planeD;
    outNearest->x = pt.x - normal.x * signedDist;
    outNearest->y = pt.y - normal.y * signedDist;
    outNearest->z = pt.z - normal.z * signedDist;
    outNearest->w = pt.w;
    const float dx = outNearest->x - pt.x;
    const float dy = outNearest->y - pt.y;
    const float dz = outNearest->z - pt.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// Retail: 0x0045fdb0 — Euclidean distance from point `pt` to 3D line segment [a, b]
inline float DistPointToSegment3D(const cdc::Vector& a, const cdc::Vector& b, const cdc::Vector& pt) {
    const float abx = b.x - a.x;
    const float aby = b.y - a.y;
    const float abz = b.z - a.z;
    const float apx = pt.x - a.x;
    const float apy = pt.y - a.y;
    const float apz = pt.z - a.z;
    const float lenSq = abx * abx + aby * aby + abz * abz;
    float t = 0.0f;
    if (lenSq > 0.0f) {
        t = (apx * abx + apy * aby + apz * abz) / lenSq;
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
    }
    const float dx = (a.x + abx * t) - pt.x;
    const float dy = (a.y + aby * t) - pt.y;
    const float dz = (a.z + abz * t) - pt.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// Retail: 0x0046bdc0 | PDB: 0x0046d720
static float GetPlaneDist(int planeSet, int planeIdx, const cdc::Vector* pt) {
    const uint8_t* cam = CameraBase();
    const float* planesBase = reinterpret_cast<const float*>(cam + 0x20);
    const int offset = planeSet * 16 + planeIdx;
    const float nx = planesBase[offset];
    const float ny = planesBase[offset + 4];
    const float nz = planesBase[offset + 8];
    const cdc::Vector& camPos = *reinterpret_cast<const cdc::Vector*>(cam + 0x10);
    const float dx = pt->x - camPos.x;
    const float dy = pt->y - camPos.y;
    const float dz = pt->z - camPos.z;
    return dx * nx + dy * ny + dz * nz;
}

// Retail: 0x0046c990 | PDB: 0x0046e2f0
static void AddVertex(const cdc::Vector* v, RECT_PSX* rect) {
    const uint8_t* cam = CameraBase();
    const float* m = reinterpret_cast<const float*>(cam + 0x120); // 0x010fc6c0
    const float vx = m[0] * v->x + m[4] * v->y + m[8] * v->z + m[12];
    const float vy = m[1] * v->x + m[5] * v->y + m[9] * v->z + m[13];
    const float vz = m[2] * v->x + m[6] * v->y + m[10] * v->z + m[14];
    if (vz <= 0.0f) {
        return;
    }
    const float projDist = *reinterpret_cast<const float*>(cam + 0x2b4); // 0x010fc854
    const float invZ = projDist / vz;
    const int sx = static_cast<int>(vx * invZ + 256.0f);
    const int sy = static_cast<int>(vy * invZ + 224.0f);

    if (sx < static_cast<int>(rect->x)) {
        rect->x = static_cast<int16_t>(sx);
    }
    if (static_cast<int>(rect->w) < sx) {
        rect->w = static_cast<int16_t>(sx);
    }
    if (sy < static_cast<int>(rect->y)) {
        rect->y = static_cast<int16_t>(sy);
    }
    if (static_cast<int>(rect->h) < sy) {
        rect->h = static_cast<int16_t>(sy);
    }
}

// Retail: 0x0046cae0 | PDB: 0x0046e440
static void AddClippedTri(const cdc::Vector* v0, const cdc::Vector* v1,
                          const cdc::Vector* v2, RECT_PSX* rect) {
    cdc::Vector bufA[16];
    cdc::Vector bufB[16];
    bufA[0] = *v0;
    bufA[1] = *v1;
    bufA[2] = *v2;

    cdc::Vector* inBuf = bufA;
    cdc::Vector* outBuf = bufB;
    int inCount = 3;

    for (int plane = 0; plane < 5; ++plane) {
        const int planeSet = (plane < 3) ? 0 : 1;
        const int planeIdx = (plane < 3) ? plane : (plane - 3);
        int outCount = 0;

        float dPrev = GetPlaneDist(planeSet, planeIdx, &inBuf[0]);
        for (int i = 0; i < inCount; ++i) {
            const int nextIdx = (i + 1 < inCount) ? (i + 1) : 0;
            const cdc::Vector& p0 = inBuf[i];
            const cdc::Vector& p1 = inBuf[nextIdx];
            const float dCurr = GetPlaneDist(planeSet, planeIdx, &p1);

            if (dPrev > 0.0f && dCurr <= 0.0f) {
                outBuf[outCount++] = p0;
                const float t = dPrev / (-(dPrev - dCurr));
                outBuf[outCount].x = (p0.x - p1.x) * t + p0.x;
                outBuf[outCount].y = (p0.y - p1.y) * t + p0.y;
                outBuf[outCount].z = (p0.z - p1.z) * t + p0.z;
                outBuf[outCount].w = (p0.w - p1.w) * t + p0.w;
                ++outCount;
            } else if (dPrev <= 0.0f && dCurr > 0.0f) {
                const float t = dCurr / (-(dCurr - dPrev));
                outBuf[outCount].x = (p1.x - p0.x) * t + p1.x;
                outBuf[outCount].y = (p1.y - p0.y) * t + p1.y;
                outBuf[outCount].z = (p1.z - p0.z) * t + p1.z;
                outBuf[outCount].w = (p1.w - p0.w) * t + p1.w;
                ++outCount;
            } else if (dPrev > 0.0f && dCurr > 0.0f) {
                outBuf[outCount++] = p0;
            }

            dPrev = dCurr;
        }

        if (outCount == 0) {
            return;
        }

        cdc::Vector* tmp = inBuf;
        inBuf = outBuf;
        outBuf = tmp;
        inCount = outCount;
    }

    for (int i = 0; i < inCount; ++i) {
        AddVertex(&inBuf[i], rect);
    }
}

} // namespace

// Retail: 0x0046b3b0 | PDB: 0x0046cd60
int OLDCOLLIDE_PointInTriangle2D(float x0, float y0, float x1, float y1,
                                 float x2, float y2, float px, float py) {
    const float c0 = (px - x0) * (y0 - y1) - (x0 - x1) * (py - y0);
    const float c1 = (px - x1) * (y1 - y2) - (x1 - x2) * (py - y1);
    const float c2 = (px - x2) * (y2 - y0) - (x2 - x0) * (py - y2);

    if (c0 >= 0.0f && c1 >= 0.0f && c2 >= 0.0f) {
        return 1;
    }
    if (c0 <= 0.0f && c1 <= 0.0f && c2 <= 0.0f) {
        return 1;
    }
    return 0;
}

// Retail: 0x0046b4a0 | PDB: 0x0046ce50
void TERRAIN_CommonRenderLevel(StreamUnit* unit) {
    uint8_t* gt = GameTrackerBase();
    uint8_t* cam = CameraBase();
    uint8_t* unitBytes = reinterpret_cast<uint8_t*>(unit);
    uint8_t* level = *reinterpret_cast<uint8_t**>(unitBytes + 0x08);
    uint8_t* terrain = *reinterpret_cast<uint8_t**>(level + 0x00);

    const uint32_t debugFlags = *reinterpret_cast<uint32_t*>(gt + 0x14);
    uint8_t* mainLevel = *reinterpret_cast<uint8_t**>(gt + 0xc8);
    if ((debugFlags & 0x8000u) != 0 && level == mainLevel) {
        return;
    }

    *reinterpret_cast<uint32_t*>(unitBytes + 0x38) = *reinterpret_cast<uint32_t*>(gt + 0xb4);
    PIPE3D_InstanceListMarkVisible(unit,
                                   reinterpret_cast<GameTracker*>(gt),
                                   reinterpret_cast<CameraCore*>(cam));
    CallBGObjectMarkVisible(terrain, cam);

    const int32_t numGroups = *reinterpret_cast<int32_t*>(terrain + 0x14);
    for (int32_t i = 0; i < numGroups; ++i) {
        uint8_t* group = *reinterpret_cast<uint8_t**>(terrain + 0x18) + i * 0xb0;
        const uint32_t flags = *reinterpret_cast<uint32_t*>(group + 0x20);
        if ((flags & 0x1u) != 0 || (flags & 0x20000u) != 0) {
            continue;
        }
        if ((flags & 0x200000u) != 0) {
            uint8_t* curLevel = *reinterpret_cast<uint8_t**>(unitBytes + 0x08);
            if (curLevel != *reinterpret_cast<uint8_t**>(gt + 0xc8)) {
                continue;
            }
            const cdc::Vector& camPos = *reinterpret_cast<const cdc::Vector*>(cam + 0x10);
            const cdc::Vector& basePos = *reinterpret_cast<const cdc::Vector*>(group + 0x10);
            cdc::Vector& outPos = *reinterpret_cast<cdc::Vector*>(group + 0x00);
            outPos.x = basePos.x + camPos.x;
            outPos.y = basePos.y + camPos.y;
            outPos.z = basePos.z + camPos.z;
            outPos.w = basePos.w + camPos.w;
        }
        CallD3DTerrainDrawGroup(terrain, group);
    }
}

// Retail: 0x0046b560 | PDB: 0x0046cf20
void TERRAIN_RenderNoCullGroups(StreamUnit* unit) {
    uint8_t* gt = GameTrackerBase();
    uint8_t* unitBytes = reinterpret_cast<uint8_t*>(unit);
    uint8_t* level = *reinterpret_cast<uint8_t**>(unitBytes + 0x08);
    uint8_t* terrain = *reinterpret_cast<uint8_t**>(level + 0x00);

    const uint32_t debugFlags = *reinterpret_cast<uint32_t*>(gt + 0x14);
    uint8_t* mainLevel = *reinterpret_cast<uint8_t**>(gt + 0xc8);
    if ((debugFlags & 0x8000u) != 0 && level == mainLevel) {
        return;
    }

    *reinterpret_cast<uint32_t*>(unitBytes + 0x38) = *reinterpret_cast<uint32_t*>(gt + 0xb4);
    const int32_t numGroups = *reinterpret_cast<int32_t*>(terrain + 0x14);
    for (int32_t i = 0; i < numGroups; ++i) {
        uint8_t* group = *reinterpret_cast<uint8_t**>(terrain + 0x18) + i * 0xb0;
        const uint32_t flags = *reinterpret_cast<uint32_t*>(group + 0x20);
        if ((flags & 0x400000u) != 0 && (flags & 0x20001u) == 0) {
            CallD3DTerrainDrawGroup(terrain, group);
        }
    }
}

// Retail: 0x0046b5d0 | PDB: 0x0046cfa0
void TERRAIN_GetUnitFog(StreamUnit* unit, float* r, float* g, float* b,
                        float* fogNear, float* fogFar, float* fogMax) {
    uint8_t* unitBytes = reinterpret_cast<uint8_t*>(unit);
    uint8_t* level = *reinterpret_cast<uint8_t**>(unitBytes + 0x08);
    const uint8_t* cam = CameraBase();

    if (unitBytes[0x37] != 0) {
        *r = static_cast<float>(unitBytes[0x34]);
        *g = static_cast<float>(unitBytes[0x35]);
        *b = static_cast<float>(unitBytes[0x36]);
        *fogNear = *reinterpret_cast<const float*>(unitBytes + 0x28);
        *fogMax = *reinterpret_cast<const float*>(unitBytes + 0x30);
        const float farOverride = *reinterpret_cast<const float*>(unitBytes + 0x2c);
        *fogFar = (farOverride != 0.0f) ? farOverride : *fogMax;
    } else if ((cam[0x31c] & 0xf0u) != 0) {
        *r = static_cast<float>(level[0x10]);
        *g = static_cast<float>(level[0x11]);
        *b = static_cast<float>(level[0x12]);
        *fogNear = *reinterpret_cast<const float*>(level + 0x34);
        *fogMax = *reinterpret_cast<const float*>(level + 0x2c);
        const float waterFarAlt = *reinterpret_cast<const float*>(level + 0x30);
        *fogFar = (waterFarAlt != 0.0f) ? waterFarAlt : *fogMax;

        if (UnderwaterEffectActive() == 0) {
            const int8_t waterFx = static_cast<int8_t>(level[0x13]);
            CallDrawSetWaterEffect(static_cast<int>(waterFx), 3, 0);
            UnderwaterEffectActive() = 1;
        }
        if (*fogNear >= *fogFar) {
            *fogNear = *fogFar - 1.0f;
        }
        return;
    } else {
        if (UnderwaterEffectActive() == 1) {
            CallDrawSetWaterEffect(0, 3, 0);
            UnderwaterEffectActive() = 0;
        }
        *r = static_cast<float>(level[0x08]);
        *g = static_cast<float>(level[0x09]);
        *b = static_cast<float>(level[0x0a]);
        *fogNear = *reinterpret_cast<const float*>(level + 0x1c);
        *fogMax = *reinterpret_cast<const float*>(level + 0x14);
        const float farAlt = *reinterpret_cast<const float*>(level + 0x18);
        *fogFar = (farAlt != 0.0f) ? farAlt : *fogMax;
    }

    if (NextGenEnabled() != 0) {
        const uint8_t* env = *reinterpret_cast<const uint8_t* const*>(level + 0xfc);
        if (env[0x1bc] != 0) {
            *r = static_cast<float>(env[0x1bd]);
            *g = static_cast<float>(env[0x1be]);
            *b = static_cast<float>(env[0x1bf]);
            *fogNear = *reinterpret_cast<const float*>(env + 0x1c0);
            *fogFar = *reinterpret_cast<const float*>(env + 0x1c4);
        }
    }

    if (*fogNear >= *fogFar) {
        *fogNear = *fogFar - 1.0f;
    }
}

// Retail: 0x0046b820 | PDB: 0x0046d180
void TERRAIN_DrawUnitFSFX(StreamUnit* unit, float weight) {
    const uint8_t* unitBytes = reinterpret_cast<const uint8_t*>(unit);
    const uint8_t* level = *reinterpret_cast<const uint8_t* const*>(unitBytes + 0x08);
    const uint8_t* env = *reinterpret_cast<const uint8_t* const*>(level + 0xfc);
    const uint32_t count = *reinterpret_cast<const uint32_t*>(env + 0x00);
    const uint8_t* entries = *reinterpret_cast<const uint8_t* const*>(env + 0x04);

    for (uint32_t i = 0; i < count; ++i) {
        const uint8_t* entry = entries + i * 0x0c;
        if (entry[0x08] != 0) {
            const uint32_t dtpid = *reinterpret_cast<const uint32_t*>(entry + 0x00);
            const float strength = *reinterpret_cast<const float*>(entry + 0x04);
            FXDRAW_DrawFSFX(CallDtpGetPointer(dtpid), weight * strength);
        }
    }
}

// Retail: 0x0046b880 | PDB: 0x0046d1e0
void TERRAIN_FSFXStack_Init() {
    TerrainFSFXStackEntry* slots = FSFXStackSlots();
    for (int i = 0; i < kMaxFSFXStack; ++i) {
        slots[i].dtpid = 0;
        slots[i].streamUnitID = 0;
        slots[i].weight = 0.0f;
        slots[i].prevWeight = 0.0f;
        slots[i].startWeight = 0.0f;
        slots[i].activeDist = 0.0f;
    }
}

// Retail: 0x0046b900 | PDB: 0x0046d260
void TERRAIN_FSFXStack_Set_Primary(uint32_t dtpid, int streamUnitID, float dist) {
    if (dtpid == 0) {
        return;
    }

    TerrainFSFXStackEntry* slots = FSFXStackSlots();
    float sumOtherWeights = 0.0f;
    float remaining = 0.0f;
    int targetIdx = -1;

    for (int i = 0; i < kMaxFSFXStack; ++i) {
        if (slots[i].dtpid == dtpid && slots[i].streamUnitID == streamUnitID) {
            if (slots[i].activeDist != 0.0f) {
                return;
            }
            slots[i].startWeight = slots[i].prevWeight;
            remaining = 1.0f - slots[i].prevWeight;
            targetIdx = i;
        } else if (slots[i].dtpid != 0) {
            sumOtherWeights += slots[i].weight;
        }
        if (slots[i].dtpid == 0 && targetIdx == -1) {
            targetIdx = i;
        }
    }

    for (int i = 0; i < kMaxFSFXStack; ++i) {
        if (slots[i].dtpid != 0 && i != targetIdx) {
            slots[i].activeDist = 0.0f;
            if (remaining != 0.0f) {
                slots[i].weight = (slots[i].prevWeight / remaining) * sumOtherWeights;
            }
        }
    }

    if (targetIdx == -1) {
        return;
    }

    TerrainFSFXStackEntry& dst = slots[targetIdx];
    dst.dtpid = dtpid;
    dst.streamUnitID = streamUnitID;

    uint8_t* player = *reinterpret_cast<uint8_t**>(GameTrackerBase() + 0x0c);
    if (player != nullptr) {
        dst.pos = *reinterpret_cast<const cdc::Vector*>(player + 0x10);
    }

    dst.activeDist = dist;
    dst.weight = (dist == -1.0f) ? 1.0f : 0.0f;
}

// Retail: 0x0046bb10 | PDB: 0x0046d470
void TERRAIN_FSFXStack_Remove(uint32_t dtpid, int streamUnitID) {
    TerrainFSFXStackEntry* slots = FSFXStackSlots();
    for (int i = 0; i < kMaxFSFXStack; ++i) {
        if (slots[i].dtpid == dtpid && slots[i].streamUnitID == streamUnitID) {
            slots[i].dtpid = 0;
            slots[i].streamUnitID = 0;
            return;
        }
    }
}

// Retail: 0x0046bb60 | PDB: 0x0046d4c0
void TERRAIN_FSFXStack_Adjust(uint32_t dtpid, int streamUnitID, float weight) {
    TerrainFSFXStackEntry* slots = FSFXStackSlots();
    for (int i = 0; i < kMaxFSFXStack; ++i) {
        if (slots[i].dtpid == dtpid &&
            slots[i].streamUnitID == streamUnitID &&
            slots[i].activeDist == -1.0f) {
            slots[i].weight = weight;
            return;
        }
    }
}

// Retail: 0x0046bbb0 | PDB: 0x0046d510
void TERRAIN_FSFXStack_Process() {
    uint8_t* gt = GameTrackerBase();
    uint8_t* cam = CameraBase();
    uint8_t* player = *reinterpret_cast<uint8_t**>(gt + 0x0c);
    TerrainFSFXStackEntry* slots = FSFXStackSlots();

    float sumInactiveWeights = 0.0f;
    float otherScale = 0.0f;
    int completedTransition = 0;

    for (int i = 0; i < kMaxFSFXStack; ++i) {
        if (slots[i].activeDist != 0.0f) {
            const cdc::Vector& playerPos = *reinterpret_cast<const cdc::Vector*>(player + 0x10);
            const float dx = slots[i].pos.x - playerPos.x;
            const float dy = slots[i].pos.y - playerPos.y;
            const float dz = slots[i].pos.z - playerPos.z;
            const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);

            if (dist >= slots[i].activeDist) {
                if (slots[i].activeDist != -1.0f) {
                    slots[i].activeDist = -1.0f;
                    slots[i].weight = 1.0f;
                    completedTransition = 1;
                }
                otherScale = 0.0f;
            } else {
                slots[i].weight = slots[i].startWeight +
                    ((1.0f - slots[i].startWeight) / slots[i].activeDist) * dist;
                otherScale = 1.0f - slots[i].weight;
            }
        } else if (slots[i].dtpid != 0) {
            sumInactiveWeights += slots[i].weight;
        }
    }

    bool useCineFSFX = false;
    uint32_t cineFsfxId = 0;
    const int32_t gameFlags = *reinterpret_cast<const int32_t*>(gt + 0xc0);
    if (gameFlags < 0) {
        uint8_t* cineMgr = CineManagerPtr();
        if (cineMgr != nullptr) {
            uint8_t* curCine = *reinterpret_cast<uint8_t**>(cineMgr + 0x80);
            if (curCine != nullptr) {
                cineFsfxId = *reinterpret_cast<uint32_t*>(curCine + 0x18);
                if (cineFsfxId != 0) {
                    useCineFSFX = true;
                }
            }
        }
    }

    uint32_t waterFsfxId = 0;
    if ((cam[0x31c] & 0xf0u) != 0) {
        uint8_t* focusInst = *reinterpret_cast<uint8_t**>(cam + 0x488);
        const int unitID = static_cast<int>(*reinterpret_cast<const int16_t*>(focusInst + 0xb2));
        Level* lvl = STREAM_GetLevelWithID(unitID);
        if (lvl != nullptr) {
            waterFsfxId = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(lvl) + 0x5c);
        }
    }

    for (int i = 0; i < kMaxFSFXStack; ++i) {
        const uint32_t id = slots[i].dtpid;
        if (id == 0) {
            continue;
        }

        float drawWeight = 0.0f;
        if (slots[i].activeDist == 0.0f && sumInactiveWeights != 0.0f) {
            drawWeight = (slots[i].weight / sumInactiveWeights) * otherScale;
            if (completedTransition != 0) {
                slots[i].dtpid = 0;
                slots[i].streamUnitID = 0;
                slots[i].activeDist = 0.0f;
                slots[i].weight = 0.0f;
                slots[i].prevWeight = 0.0f;
                slots[i].startWeight = 0.0f;
            }
        } else {
            drawWeight = slots[i].weight;
            slots[i].prevWeight = slots[i].weight;
        }

        if (!useCineFSFX && waterFsfxId == 0) {
            FXDRAW_DrawFSFX(CallDtpGetPointer(id), drawWeight);
        }
    }

    if (useCineFSFX) {
        FXDRAW_DrawFSFX(CallDtpGetPointer(cineFsfxId), 1.0f);
    } else if (waterFsfxId != 0) {
        FXDRAW_DrawFSFX(CallDtpGetPointer(waterFsfxId), 1.0f);
    }
}

// Retail: 0x0046be50 | PDB: 0x0046d7b0
void TERRAIN_DrawUnits(StreamUnit* unit) {
    (void)unit;
    uint8_t* gt = GameTrackerBase();
    uint8_t* cam = CameraBase();
    uint8_t* streamList = StreamListBase();

    float& clipLeft = *reinterpret_cast<float*>(cam + 0x2a0);   // 0x010fc840
    float& clipRight = *reinterpret_cast<float*>(cam + 0x2a4);  // 0x010fc844
    float& clipTop = *reinterpret_cast<float*>(cam + 0x2a8);    // 0x010fc848
    float& clipBottom = *reinterpret_cast<float*>(cam + 0x2ac); // 0x010fc84c
    const float minClipW = *reinterpret_cast<const float*>(cam + 0x2c0); // 0x010fc860
    const float minClipH = *reinterpret_cast<const float*>(cam + 0x2c4); // 0x010fc864

    constexpr float kInv512 = 1.0f / 512.0f;
    constexpr float kInv448 = 1.0f / 448.0f;

    for (int i = 0; i < kMaxStreamUnits; ++i) {
        uint8_t* u = streamList + i * 0x5c;
        if ((u[0x06] & 0x08u) == 0 || u[0x05] != 0) {
            continue;
        }

        const int32_t drawState = *reinterpret_cast<const int32_t*>(u + 0x44);
        if (drawState == 1) {
            const int x = static_cast<int>(*reinterpret_cast<const int16_t*>(u + 0x3c));
            const int y = static_cast<int>(*reinterpret_cast<const int16_t*>(u + 0x3e));
            const int w = static_cast<int>(*reinterpret_cast<const int16_t*>(u + 0x40));
            const int h = static_cast<int>(*reinterpret_cast<const int16_t*>(u + 0x42));

            clipLeft = static_cast<float>(x) * 512.0f * kInv512;
            clipTop = static_cast<float>(y) * 384.0f * kInv448;
            clipRight = static_cast<float>(x + w) * 512.0f * kInv512;
            clipBottom = static_cast<float>(y + h) * 384.0f * kInv448;

            if ((clipRight - clipLeft) >= minClipW && (clipBottom - clipTop) >= minClipH) {
                CallCameraSetClipRect(cam);
                TERRAIN_CommonRenderLevel(reinterpret_cast<StreamUnit*>(u));
            }
        } else if (drawState == 2) {
            clipLeft = 0.0f;
            clipRight = 512.0f;
            clipTop = 0.0f;
            clipBottom = 384.0f;
            CallCameraSetClipRect(cam);
            TERRAIN_RenderNoCullGroups(reinterpret_cast<StreamUnit*>(u));
        }
    }

    clipLeft = 0.0f;
    clipRight = 512.0f;
    clipTop = 0.0f;
    clipBottom = 384.0f;
    CallCameraSetClipRect(cam);

    PIPE3D_InstanceListTransformAndDraw(reinterpret_cast<GameTracker*>(gt),
                                        reinterpret_cast<CameraCore*>(cam));
    CallShadowDrawAll(ShadowTrackerPtr());
}

// Retail: 0x0046bff0 | PDB: 0x0046d950
void TERRAIN_IntroduceInstances(Terrain* terrain, int unitID) {
    uint8_t* terrainBytes = reinterpret_cast<uint8_t*>(terrain);
    const int32_t numIntros = *reinterpret_cast<const int32_t*>(terrainBytes + 0x04);
    uint8_t* intro = *reinterpret_cast<uint8_t**>(terrainBytes + 0x08);

    for (int32_t i = 0; i < numIntros; ++i) {
        const uint32_t flags = *reinterpret_cast<const uint32_t*>(intro + 0x5c);
        if ((flags & 0x82000000u) == 0) {
            CallInstanceIntroduce(intro, unitID, 0);
        }
        intro += 0x70;
    }
}

// Retail: 0x0046c030 | PDB: 0x0046d990
int OLDCOLLIDE_PointInTrianglef(const cdc::Vector* v0, const cdc::Vector* v1,
                                const cdc::Vector* v2, const cdc::Vector* pt,
                                const cdc::Vector* normal) {
    const float ax = std::fabs(normal->x);
    const float ay = std::fabs(normal->y);
    const float az = std::fabs(normal->z);

    if (ax > ay && ax > az) {
        return OLDCOLLIDE_PointInTriangle2D(v0->y, v0->z, v1->y, v1->z, v2->y, v2->z, pt->y, pt->z);
    }
    if (ay > az) {
        return OLDCOLLIDE_PointInTriangle2D(v0->x, v0->z, v1->x, v1->z, v2->x, v2->z, pt->x, pt->z);
    }
    return OLDCOLLIDE_PointInTriangle2D(v0->x, v0->y, v1->x, v1->y, v2->x, v2->y, pt->x, pt->y);
}

// Retail: 0x0046c180 | PDB: 0x0046dae0
void TERRAIN_FSFXStack_Relocate(const cdc::Vector3& offset) {
    TerrainFSFXStackEntry* slots = FSFXStackSlots();
    for (int i = 0; i < kMaxFSFXStack; ++i) {
        if (slots[i].activeDist > 0.0f) {
            slots[i].pos.x += offset.x;
            slots[i].pos.y += offset.y;
            slots[i].pos.z += offset.z;
        }
    }
}

// Retail: 0x0046c1c0 | PDB: 0x0046db20
void TERRAIN_CalculateFogging(StreamUnit* unit) {
    (void)unit;
    uint8_t* gt = GameTrackerBase();
    uint8_t* cam = CameraBase();
    uint8_t* player = *reinterpret_cast<uint8_t**>(gt + 0x0c);
    uint8_t* focusInst = *reinterpret_cast<uint8_t**>(cam + 0x488);

    StreamUnit* activeUnit = nullptr;
    const int focusUnitID = static_cast<int>(*reinterpret_cast<const int16_t*>(focusInst + 0xb2));
    const int gtUnitID = *reinterpret_cast<const int32_t*>(gt + 0xe8);
    if (focusInst == player && gtUnitID != focusUnitID) {
        activeUnit = STREAM_GetStreamUnitWithID(focusUnitID);
        if (activeUnit == nullptr) {
            activeUnit = STREAM_GetStreamUnitWithID(gtUnitID);
        }
    } else {
        activeUnit = STREAM_GetStreamUnitWithID(focusUnitID);
    }

    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float fogNear = 0.0f;
    float fogFar = 0.0f;
    float fogMax = 0.0f;
    TERRAIN_GetUnitFog(activeUnit, &r, &g, &b, &fogNear, &fogFar, &fogMax);

    uint8_t* activeLevel = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(activeUnit) + 0x08);
    const uint8_t* activeEnv = *reinterpret_cast<const uint8_t* const*>(activeLevel + 0xfc);

    float totalWeight = 1.0f;
    float windAccum0 = static_cast<float>(*reinterpret_cast<const int32_t*>(activeLevel + 0x50));
    float windAccum1 = *reinterpret_cast<const float*>(activeLevel + 0x54);
    float windAccum2 = *reinterpret_cast<const float*>(activeLevel + 0x58);

    const float envScale = *reinterpret_cast<const float*>(activeEnv + 0x1b8);
    cdc::Vector ambientColor;
    ambientColor.x = static_cast<float>(activeEnv[0x1b4]) * envScale;
    ambientColor.y = static_cast<float>(activeEnv[0x1b5]) * envScale;
    ambientColor.z = static_cast<float>(activeEnv[0x1b6]) * envScale;
    ambientColor.w = 0.0f;

    const float envScalar = *reinterpret_cast<const float*>(activeEnv + 0x1b0);
    cdc::Vector ambientScale;
    ambientScale.x = envScalar;
    ambientScale.y = envScalar;
    ambientScale.z = envScalar;
    ambientScale.w = 0.0f;

    uint8_t* terrain = *reinterpret_cast<uint8_t**>(activeLevel + 0x00);
    const int32_t numPortals = *reinterpret_cast<const int32_t*>(terrain + 0x0c);
    uint8_t* portal = *reinterpret_cast<uint8_t**>(terrain + 0x10);
    const cdc::Vector& focusPos = *reinterpret_cast<const cdc::Vector*>(focusInst + 0x10);

    for (int32_t i = 0; i < numPortals; ++i, portal += 0xa0) {
        uint8_t* neighbor = *reinterpret_cast<uint8_t**>(portal + 0x2c);
        if (neighbor == nullptr) {
            continue;
        }
        if (*reinterpret_cast<uint8_t**>(neighbor + 0x08) == nullptr) {
            continue;
        }
        if (neighbor[0x04] != 2 || (neighbor[0x06] & 0x08u) == 0) {
            continue;
        }

        const float blendDist = *reinterpret_cast<const float*>(portal + 0x28);
        const float minX = *reinterpret_cast<const float*>(portal + 0x30) - blendDist;
        const float minY = *reinterpret_cast<const float*>(portal + 0x34) - blendDist;
        const float minZ = *reinterpret_cast<const float*>(portal + 0x38) - blendDist;
        const float maxX = *reinterpret_cast<const float*>(portal + 0x40) + blendDist;
        const float maxY = *reinterpret_cast<const float*>(portal + 0x44) + blendDist;
        const float maxZ = *reinterpret_cast<const float*>(portal + 0x48) + blendDist;

        if (focusPos.x < minX || focusPos.y < minY || focusPos.z < minZ ||
            focusPos.x > maxX || focusPos.y > maxY || focusPos.z > maxZ) {
            continue;
        }

        const cdc::Vector& v0 = *reinterpret_cast<const cdc::Vector*>(portal + 0x50);
        const cdc::Vector& v1 = *reinterpret_cast<const cdc::Vector*>(portal + 0x60);
        const cdc::Vector& v2 = *reinterpret_cast<const cdc::Vector*>(portal + 0x70);
        const cdc::Vector& v3 = *reinterpret_cast<const cdc::Vector*>(portal + 0x80);
        const cdc::Vector& normal = *reinterpret_cast<const cdc::Vector*>(portal + 0x90);

        cdc::Vector nearestPt;
        const float planeDist = NearestPointOnPortalPlane(v0, normal, focusPos, &nearestPt);
        float rem = blendDist - planeDist;
        if (rem <= 0.0f) {
            continue;
        }

        if (!OLDCOLLIDE_PointInTrianglef(&v0, &v1, &v3, &nearestPt, &normal) &&
            !OLDCOLLIDE_PointInTrianglef(&v1, &v2, &v3, &nearestPt, &normal)) {
            float minEdgeDist = blendDist + 1.0f;
            float d = DistPointToSegment3D(v0, v1, focusPos);
            if (d < minEdgeDist) {
                minEdgeDist = d;
            }
            d = DistPointToSegment3D(v1, v2, focusPos);
            if (d < minEdgeDist) {
                minEdgeDist = d;
            }
            d = DistPointToSegment3D(v2, v3, focusPos);
            if (d < minEdgeDist) {
                minEdgeDist = d;
            }
            d = DistPointToSegment3D(v3, v0, focusPos);
            if (d < minEdgeDist) {
                minEdgeDist = d;
            }
            rem = blendDist - minEdgeDist;
        }

        if (rem <= 0.0f) {
            continue;
        }

        float nr = 0.0f, ng = 0.0f, nb = 0.0f;
        float nNear = 0.0f, nFar = 0.0f, nMax = 0.0f;
        TERRAIN_GetUnitFog(reinterpret_cast<StreamUnit*>(neighbor), &nr, &ng, &nb, &nNear, &nFar, &nMax);

        const float w = rem / blendDist;
        totalWeight += w;
        r += nr * w;
        g += ng * w;
        b += nb * w;
        fogNear += nNear * w;
        fogFar += nFar * w;
        fogMax += nMax * w;

        const uint8_t* nLevel = *reinterpret_cast<const uint8_t* const*>(neighbor + 0x08);
        windAccum0 += static_cast<float>(*reinterpret_cast<const int32_t*>(nLevel + 0x50)) * w;
        windAccum1 += *reinterpret_cast<const float*>(nLevel + 0x54) * w;
        windAccum2 += *reinterpret_cast<const float*>(nLevel + 0x58) * w;

        const uint8_t* nEnv = *reinterpret_cast<const uint8_t* const*>(nLevel + 0xfc);
        const float nEnvScale = *reinterpret_cast<const float*>(nEnv + 0x1b8) * w;
        ambientColor.x += static_cast<float>(nEnv[0x1b4]) * nEnvScale;
        ambientColor.y += static_cast<float>(nEnv[0x1b5]) * nEnvScale;
        ambientColor.z += static_cast<float>(nEnv[0x1b6]) * nEnvScale;

        const float nScalar = *reinterpret_cast<const float*>(nEnv + 0x1b0) * w;
        ambientScale.x += nScalar;
        ambientScale.y += nScalar;
        ambientScale.z += nScalar;
    }

    const float invWeight = 1.0f / totalWeight;
    r *= invWeight;
    g *= invWeight;
    b *= invWeight;
    fogNear *= invWeight;
    fogFar *= invWeight;
    fogMax *= invWeight;

    WindParam0() = static_cast<int32_t>(windAccum0 * invWeight);
    WindParam1() = windAccum1 * invWeight;
    WindParam2() = windAccum2 * invWeight;

    ambientColor.x *= invWeight;
    ambientColor.y *= invWeight;
    ambientColor.z *= invWeight;
    ambientColor.w *= invWeight;
    ambientScale.x *= invWeight;
    ambientScale.y *= invWeight;
    ambientScale.z *= invWeight;
    ambientScale.w *= invWeight;

    CallDrawSetAmbientColor(&ambientColor);
    CallDrawSetAmbientScale(&ambientScale);
    TERRAIN_FSFXStack_Process();

    const int32_t flash = FlashAmount();
    const uint32_t levelFlags = *reinterpret_cast<const uint32_t*>(activeLevel + 0x8c);
    if (flash != 0 && (levelFlags & 0x8000u) == 0) {
        constexpr float kInv4096 = 1.0f / 4096.0f;
        const float keepColor = static_cast<float>(4096 - flash);
        const float addColor = static_cast<float>(FlashColorValue() * flash);
        const float fr = (keepColor * r + addColor) * kInv4096;
        const float fg = (keepColor * g + addColor) * kInv4096;
        const float fb = (keepColor * b + addColor) * kInv4096;

        const int32_t fogFlash = FogFlashAmount();
        const float keepFog = static_cast<float>(4096 - fogFlash);
        const float fNear = (keepFog * fogNear + static_cast<float>(-fogFlash * 4096)) * kInv4096;
        float fFar = fogFar;
        if (fogFar > 32700.0f) {
            fFar = (keepFog * fogFar + static_cast<float>(fogFlash * 0xb798)) * kInv4096;
        }

        if ((levelFlags & 0x10000u) != 0) {
            CallDrawSetClearColor(fr, fg, fb);
            CallDrawSetFog(fr, fg, fb, fogNear, fogFar);
        } else {
            CallDrawSetClearColor(fr, fg, fb);
            CallDrawSetFog(fr, fg, fb, fNear, fFar);
        }
    } else {
        CallDrawSetClearColor(r, g, b);
        CallDrawSetFog(r, g, b, fogNear, fogFar);
    }

    *reinterpret_cast<float*>(cam + 0x2b0) = fogMax; // 0x010fc850
}

// Retail: 0x0046cd70 | PDB: 0x0046e6d0
int TERRAIN_GetClipRect(StreamUnitPortal* portal, RECT_PSX* rect) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(portal);
    const cdc::Vector& camPos = *reinterpret_cast<const cdc::Vector*>(CameraBase() + 0x10);
    const cdc::Vector& v0 = *reinterpret_cast<const cdc::Vector*>(p + 0x50);
    const cdc::Vector& v1 = *reinterpret_cast<const cdc::Vector*>(p + 0x60);
    const cdc::Vector& v2 = *reinterpret_cast<const cdc::Vector*>(p + 0x70);
    const cdc::Vector& v3 = *reinterpret_cast<const cdc::Vector*>(p + 0x80);
    const cdc::Vector& normal = *reinterpret_cast<const cdc::Vector*>(p + 0x90);

    const float dist = -((v0.x - camPos.x) * normal.x +
                         (v0.y - camPos.y) * normal.y +
                         (v0.z - camPos.z) * normal.z);
    if (dist < 0.0f) {
        return 0;
    }

    rect->w = static_cast<int16_t>(rect->w + rect->x);
    rect->h = static_cast<int16_t>(rect->h + rect->y);

    AddClippedTri(&v0, &v1, &v3, rect);
    AddClippedTri(&v1, &v2, &v3, rect);

    if (rect->x < 0) {
        rect->x = 0;
    }
    if (rect->y < 0) {
        rect->y = 0;
    }
    if (rect->w > 512) {
        rect->w = 512;
    }
    if (rect->h > 448) {
        rect->h = 448;
    }

    rect->w = static_cast<int16_t>(rect->w - rect->x);
    rect->h = static_cast<int16_t>(rect->h - rect->y);

    if (dist == 0.0f && rect->w == 0) {
        rect->w = static_cast<int16_t>(512 - rect->x);
    }

    return (rect->w > 0 && rect->h > 0) ? 1 : 0;
}

// Retail: 0x0046cea0 | PDB: 0x0046e800
void TERRAIN_DeterminePortals(StreamUnit* unit) {
    uint8_t* streamList = StreamListBase();
    for (int i = 0; i < kMaxStreamUnits; ++i) {
        uint8_t* u = streamList + i * 0x5c;
        RECT_PSX* r = reinterpret_cast<RECT_PSX*>(u + 0x3c);
        r->x = 512;
        r->y = 448;
        r->w = -512;
        r->h = -448;
        *reinterpret_cast<int32_t*>(u + 0x44) = 0;
        *reinterpret_cast<int32_t*>(u + 0x48) = 0;
    }

    uint8_t* unitBytes = reinterpret_cast<uint8_t*>(unit);
    *reinterpret_cast<int32_t*>(unitBytes + 0x44) = 1;
    RECT_PSX* unitRect = reinterpret_cast<RECT_PSX*>(unitBytes + 0x3c);
    unitRect->x = 0;
    unitRect->y = 0;
    unitRect->w = 512;
    unitRect->h = 448;

    uint8_t* level = *reinterpret_cast<uint8_t**>(unitBytes + 0x08);
    uint8_t* terrain = *reinterpret_cast<uint8_t**>(level + 0x00);
    const int32_t numPortals = *reinterpret_cast<const int32_t*>(terrain + 0x0c);
    uint8_t* portal = *reinterpret_cast<uint8_t**>(terrain + 0x10);

    for (int32_t i = 0; i < numPortals; ++i, portal += 0xa0) {
        uint8_t* neighbor = *reinterpret_cast<uint8_t**>(portal + 0x2c);
        if (neighbor != nullptr &&
            *reinterpret_cast<uint8_t**>(neighbor + 0x08) != nullptr &&
            neighbor[0x04] == 2 &&
            (neighbor[0x06] & 0x08u) != 0) {
            const int vis = TERRAIN_GetClipRect(reinterpret_cast<StreamUnitPortal*>(portal),
                                                reinterpret_cast<RECT_PSX*>(neighbor + 0x3c));
            *reinterpret_cast<int32_t*>(neighbor + 0x44) |= vis;
        }
    }

    for (int i = 0; i < kMaxStreamUnits; ++i) {
        uint8_t* u = streamList + i * 0x5c;
        if (*reinterpret_cast<int32_t*>(u + 0x44) != 0) {
            continue;
        }
        if (u[0x04] != 2 || (u[0x06] & 0x08u) == 0) {
            continue;
        }
        uint8_t* uLevel = *reinterpret_cast<uint8_t**>(u + 0x08);
        uint8_t* uTerrain = *reinterpret_cast<uint8_t**>(uLevel + 0x00);
        const int32_t numGroups = *reinterpret_cast<const int32_t*>(uTerrain + 0x14);
        uint8_t* group = *reinterpret_cast<uint8_t**>(uTerrain + 0x18);
        for (int32_t g = 0; g < numGroups; ++g, group += 0xb0) {
            if ((*reinterpret_cast<const uint32_t*>(group + 0x20) & 0x400000u) != 0) {
                *reinterpret_cast<int32_t*>(u + 0x44) = 2;
                break;
            }
        }
    }
}

// Retail: 0x0046cfa0 | PDB: 0x0046e900
void TERRAIN_PrepareDraw() {
    const uint8_t* gt = GameTrackerBase();
    const uint8_t* cam = CameraBase();

    if (gt[0xe3] == 6 || (*reinterpret_cast<const uint32_t*>(gt + 0xc4) & 0x1000u) != 0) {
        return;
    }

    const int32_t mode = TerrainWindMode();
    const int32_t timeStep = *reinterpret_cast<const int32_t*>(gt + 0x100);
    cdc::Vector* vecs = TerrainWindVecs();

    if (mode == 8) {
        const uint8_t* focusInst = *reinterpret_cast<const uint8_t* const*>(cam + 0x488);
        const int unitID = (focusInst != nullptr)
            ? static_cast<int>(*reinterpret_cast<const int16_t*>(focusInst + 0xb2))
            : *reinterpret_cast<const int32_t*>(gt + 0xe8);
        Level* lvl = STREAM_GetLevelWithID(unitID);
        if (lvl == nullptr) {
            return;
        }
        const uint8_t* env = *reinterpret_cast<const uint8_t* const*>(
            reinterpret_cast<const uint8_t*>(lvl) + 0xfc);
        if (env == nullptr) {
            return;
        }

        const int r = TerrainRand();
        TerrainWindTime() = TerrainWindTime() + (r & 7) + timeStep * 2 - 4;
        const float t = static_cast<float>(TerrainWindTime());

        const uint8_t* entry = env + 0x6c; // amp(+0x00..0x08), phase(+0x0c..0x14), freq(+0x18..0x20)
        for (int i = 0; i < kNumWindVectors; ++i, entry += 0x24) {
            const float fx = *reinterpret_cast<const float*>(entry + 0x18);
            const float fy = *reinterpret_cast<const float*>(entry + 0x1c);
            const float fz = *reinterpret_cast<const float*>(entry + 0x20);
            if (fx != 0.0f) {
                vecs[i].x = std::cos(t / fx + *reinterpret_cast<const float*>(entry + 0x0c)) *
                            *reinterpret_cast<const float*>(entry + 0x00);
            }
            if (fy != 0.0f) {
                vecs[i].y = std::cos(t / fy + *reinterpret_cast<const float*>(entry + 0x10)) *
                            *reinterpret_cast<const float*>(entry + 0x04);
            }
            if (fz != 0.0f) {
                vecs[i].z = std::cos(t / fz + *reinterpret_cast<const float*>(entry + 0x14)) *
                            *reinterpret_cast<const float*>(entry + 0x08);
            }
        }
    } else if (mode == 3) {
        float amp = static_cast<float>(TerrainWindTime()) * (1.0f / 150.0f) + 50.0f;
        if (amp > 158.0f) {
            amp = 158.0f;
        }
        const int r = TerrainRand();
        const int32_t t = TerrainWindTime() + (r & 7) + timeStep * 2 - 4;
        TerrainWindTime() = t;

        const float a0 = static_cast<float>(t) * (1.0f / 3000.0f);
        const float a1 = static_cast<float>(t + 2000) * (1.0f / 3500.0f);
        const float a2 = static_cast<float>(t + 5) * (1.0f / 5000.0f);
        const float a3 = static_cast<float>(t + 4000) * (1.0f / 5500.0f);
        const float a5 = static_cast<float>(t + 3000) * (1.0f / 3500.0f);
        const float a6 = static_cast<float>(t - 10) * (1.0f / 4000.0f);
        const float a7 = static_cast<float>(t + 4000) * (1.0f / 4200.0f);

        vecs[0].x = std::sin(a0) * 5.0f;
        vecs[0].y = std::cos(a0) * amp;
        vecs[0].z = 0.0f;
        vecs[1].x = std::sin(a1) * 5.0f;
        vecs[1].y = std::cos(a1) * amp;
        vecs[1].z = 0.0f;
        vecs[2].x = std::sin(a2) * 5.0f;
        vecs[2].y = std::cos(a2) * amp;
        vecs[2].z = 0.0f;
        vecs[3].x = std::sin(a3) * 5.0f;
        vecs[3].y = std::cos(a3) * amp;
        vecs[3].z = 0.0f;
        vecs[4].x = vecs[0].x;
        vecs[4].y = vecs[0].y;
        vecs[4].z = 0.0f;
        vecs[5].x = std::sin(a5) * 5.0f;
        vecs[5].y = std::cos(a5) * amp;
        vecs[5].z = 0.0f;
        vecs[6].x = std::sin(a6) * 5.0f;
        vecs[6].y = std::cos(a6) * amp;
        vecs[6].z = 0.0f;
        vecs[7].x = std::sin(a7) * 5.0f;
        vecs[7].y = std::cos(a7) * amp;
        vecs[7].z = 0.0f;

        int32_t gust = TerrainWindGust() + static_cast<int32_t>((static_cast<uint32_t>(timeStep * 5)) >> 1);
        if (gust > 750) {
            gust = 750;
        }
        TerrainWindGust() = gust;
        const float gustVal = std::fabs(std::sin(static_cast<float>(gust - 10) * (1.0f / 3000.0f)) * 2400.0f);
        for (int i = 0; i < kNumWindVectors; ++i) {
            vecs[i].y += gustVal;
        }
    } else if (mode == 2) {
        const float amp = static_cast<float>(TerrainWindTime()) * (1.0f / 150.0f) + 50.0f;
        TerrainWindGust() += timeStep;
        const int r = TerrainRand();
        const int32_t t = TerrainWindTime() + (TerrainWindGust() / 800) + (r & 7) + timeStep - 4;
        TerrainWindTime() = t;

        const float a0 = static_cast<float>(t) * (1.0f / 3000.0f);
        const float a1 = static_cast<float>(t + 2000) * (1.0f / 3500.0f);
        const float a2 = static_cast<float>(t + 5) * (1.0f / 5000.0f);
        const float a3 = static_cast<float>(t + 4000) * (1.0f / 5500.0f);
        const float a5 = static_cast<float>(t + 3000) * (1.0f / 3500.0f);
        const float a6 = static_cast<float>(t - 10) * (1.0f / 4000.0f);
        const float a7 = static_cast<float>(t + 4000) * (1.0f / 4200.0f);

        vecs[0].x = std::sin(a0) * 5.0f;
        vecs[0].y = std::cos(a0) * amp;
        vecs[0].z = 0.0f;
        vecs[1].x = std::sin(a1) * 5.0f;
        vecs[1].y = std::cos(a1) * amp;
        vecs[1].z = 0.0f;
        vecs[2].x = std::sin(a2) * 5.0f;
        vecs[2].y = std::cos(a2) * amp;
        vecs[2].z = 0.0f;
        vecs[3].x = std::sin(a3) * 5.0f;
        vecs[3].y = std::cos(a3) * amp;
        vecs[3].z = 0.0f;
        vecs[4].x = vecs[0].x;
        vecs[4].y = vecs[0].y;
        vecs[4].z = 0.0f;
        vecs[5].x = std::sin(a5) * 5.0f;
        vecs[5].y = std::cos(a5) * amp;
        vecs[5].z = 0.0f;
        vecs[6].x = std::sin(a6) * 5.0f;
        vecs[6].y = std::cos(a6) * amp;
        vecs[6].z = 0.0f;
        vecs[7].x = std::sin(a7) * 5.0f;
        vecs[7].y = std::cos(a7) * amp;
        vecs[7].z = 0.0f;
    } else if (mode == 1) {
        const int r = TerrainRand();
        const int32_t t = TerrainWindTime() + (r & 7) + timeStep - 4;
        TerrainWindTime() = t;

        const float a0 = static_cast<float>(t) * (1.0f / 3000.0f);
        const float a1 = static_cast<float>(t + 2000) * (1.0f / 3500.0f);
        const float a2 = static_cast<float>(t + 5) * (1.0f / 5000.0f);
        const float a3 = static_cast<float>(t + 4000) * (1.0f / 5500.0f);
        const float a5 = static_cast<float>(t + 3000) * (1.0f / 3500.0f);
        const float a6 = static_cast<float>(t - 10) * (1.0f / 4000.0f);
        const float a7 = static_cast<float>(t + 4000) * (1.0f / 4200.0f);

        vecs[0].x = std::sin(a0) * 5.0f;
        vecs[0].y = std::cos(a0) * 50.0f;
        vecs[0].z = 0.0f;
        vecs[1].x = std::sin(a1) * 5.0f;
        vecs[1].y = std::cos(a1) * 50.0f;
        vecs[1].z = 0.0f;
        vecs[2].x = std::sin(a2) * 5.0f;
        vecs[2].y = std::cos(a2) * 50.0f;
        vecs[2].z = 0.0f;
        vecs[3].x = std::sin(a3) * 5.0f;
        vecs[3].y = std::cos(a3) * 50.0f;
        vecs[3].z = 0.0f;
        vecs[4].x = vecs[0].x;
        vecs[4].y = vecs[0].y;
        vecs[4].z = 0.0f;
        vecs[5].x = std::sin(a5) * 5.0f;
        vecs[5].y = std::cos(a5) * 50.0f;
        vecs[5].z = 0.0f;
        vecs[6].x = std::sin(a6) * 5.0f;
        vecs[6].y = std::cos(a6) * 50.0f;
        vecs[6].z = 0.0f;
        vecs[7].x = std::sin(a7) * 5.0f;
        vecs[7].y = std::cos(a7) * 50.0f;
        vecs[7].z = 0.0f;
    } else if (mode == 0 || mode == 4) {
        const int r = TerrainRand();
        const int32_t t = TerrainWindTime() + (r & 7) + timeStep * 4 - 4;
        TerrainWindTime() = t;

        const float a0 = static_cast<float>(t) * (1.0f / 5000.0f);
        const float a1 = static_cast<float>(t + 2000) * (1.0f / 5500.0f);
        const float a2 = static_cast<float>(t + 5) * (1.0f / 8000.0f);
        const float a3 = static_cast<float>(t + 4000) * (1.0f / 8500.0f);
        const float a4 = static_cast<float>(t + 4000) * (1.0f / 6000.0f);
        const float a5 = static_cast<float>(t + 3000) * (1.0f / 6500.0f);
        const float a6 = static_cast<float>(t - 10) * (1.0f / 7000.0f);
        const float a7 = static_cast<float>(t) * (1.0f / 7200.0f);

        vecs[0].x = std::sin(a0) * 5.0f;
        vecs[0].y = std::cos(a0) * 50.0f;
        vecs[0].z = 0.0f;
        vecs[1].x = std::sin(a1) * 5.0f;
        vecs[1].y = std::cos(a1) * 50.0f;
        vecs[1].z = 0.0f;
        vecs[2].x = std::sin(a2) * 5.0f;
        vecs[2].y = std::cos(a2) * 50.0f;
        vecs[2].z = 0.0f;
        vecs[3].x = std::sin(a3) * 5.0f;
        vecs[3].y = std::cos(a3) * 50.0f;
        vecs[3].z = 0.0f;
        vecs[4].x = std::sin(a4) * 5.0f;
        vecs[4].y = std::cos(a4) * 50.0f;
        vecs[4].z = 0.0f;
        vecs[5].x = std::sin(a5) * 5.0f;
        vecs[5].y = std::cos(a5) * 50.0f;
        vecs[5].z = 0.0f;
        vecs[6].x = std::sin(a6) * 5.0f;
        vecs[6].y = std::cos(a6) * 50.0f;
        vecs[6].z = 0.0f;
        vecs[7].x = std::sin(a7) * 5.0f;
        vecs[7].y = std::cos(a7) * 50.0f;
        vecs[7].z = 0.0f;
    } else if (mode == 5) {
        const int r = TerrainRand();
        const int32_t t = TerrainWindTime() + (r & 7) + timeStep - 4;
        TerrainWindTime() = t;

        const float a0 = static_cast<float>(t) * (1.0f / 5000.0f);
        const float a1 = static_cast<float>(t + 2000) * (1.0f / 5500.0f);
        const float a2 = static_cast<float>(t + 5) * (1.0f / 8000.0f);
        const float a3 = static_cast<float>(t + 4000) * (1.0f / 8500.0f);
        const float a4 = static_cast<float>(t + 4000) * (1.0f / 6000.0f);
        const float a5 = static_cast<float>(t + 3000) * (1.0f / 6500.0f);
        const float a6 = static_cast<float>(t - 10) * (1.0f / 7000.0f);
        const float a7 = static_cast<float>(t) * (1.0f / 7200.0f);

        vecs[0].x = std::sin(a0) * 5.0f;
        vecs[0].y = std::cos(a0) * 50.0f;
        vecs[0].z = 0.0f;
        vecs[1].x = std::cos(a1) * 50.0f;
        vecs[1].y = std::sin(a1) * 5.0f;
        vecs[1].z = 0.0f;
        vecs[2].x = std::sin(a2) * 5.0f;
        vecs[2].y = std::cos(a2) * 50.0f;
        vecs[2].z = 0.0f;
        vecs[3].x = std::cos(a3) * 50.0f;
        vecs[3].y = std::sin(a3) * 5.0f;
        vecs[3].z = 0.0f;
        vecs[4].x = std::sin(a4) * 5.0f;
        vecs[4].y = std::cos(a4) * 50.0f;
        vecs[4].z = 0.0f;
        vecs[5].x = std::cos(a5) * 50.0f;
        vecs[5].y = std::sin(a5) * 5.0f;
        vecs[5].z = 0.0f;
        vecs[6].x = std::sin(a6) * 5.0f;
        vecs[6].y = std::cos(a6) * 50.0f;
        vecs[6].z = 0.0f;
        vecs[7].x = std::cos(a7) * 50.0f;
        vecs[7].y = std::sin(a7) * 5.0f;
        vecs[7].z = 0.0f;
    } else if (mode == 6) {
        const int r = TerrainRand();
        const int32_t t = TerrainWindTime() + (r & 7) + timeStep - 4;
        TerrainWindTime() = t;

        const float a0 = static_cast<float>(t) * (1.0f / 5000.0f);
        const float a1 = static_cast<float>(t + 2000) * (1.0f / 5500.0f);
        const float a2 = static_cast<float>(t + 5) * (1.0f / 8000.0f);
        const float a3 = static_cast<float>(t + 4000) * (1.0f / 8500.0f);
        const float a4 = static_cast<float>(t + 4000) * (1.0f / 6000.0f);
        const float a5 = static_cast<float>(t + 3000) * (1.0f / 6500.0f);
        const float a6 = static_cast<float>(t - 10) * (1.0f / 7000.0f);
        const float a7 = static_cast<float>(t) * (1.0f / 7200.0f);

        vecs[0].x = std::sin(a0) * 5.0f;
        vecs[0].y = std::cos(a0) * 50.0f;
        vecs[0].z = 0.0f;
        vecs[1].x = 0.0f;
        vecs[1].y = 0.0f;
        vecs[1].z = std::cos(a1) * 100.0f;
        vecs[2].x = 0.0f;
        vecs[2].y = std::sin(a2) * 100.0f;
        vecs[2].z = 0.0f;
        const float c3 = std::cos(a3);
        vecs[3].x = 0.0f;
        vecs[3].y = c3 * -100.0f;
        vecs[3].z = c3 * 100.0f;
        vecs[4].x = std::cos(a4) * 100.0f;
        vecs[4].y = 0.0f;
        vecs[4].z = 0.0f;
        const float s5 = std::sin(a5);
        vecs[5].x = s5 * -100.0f;
        vecs[5].y = 0.0f;
        vecs[5].z = s5 * 100.0f;
        const float c6 = std::cos(a6);
        vecs[6].x = c6 * -100.0f;
        vecs[6].y = c6 * 100.0f;
        vecs[6].z = 0.0f;
        const float s7 = std::sin(a7);
        vecs[7].x = s7 * 100.0f;
        vecs[7].y = s7 * -100.0f;
        vecs[7].z = s7 * -100.0f;
    } else if (mode == 7) {
        const int r = TerrainRand();
        const int32_t t = TerrainWindTime() + (r & 7) + timeStep - 4;
        TerrainWindTime() = t;

        const float a0 = static_cast<float>(t) * (1.0f / 500.0f);
        const float a1 = static_cast<float>(t + 2000) * (1.0f / 500.0f);
        const float a2 = static_cast<float>(t + 5) * (1.0f / 500.0f);
        const float a3 = static_cast<float>(t + 4000) * (1.0f / 500.0f);
        const float a4 = static_cast<float>(t + 4000) * (1.0f / 6000.0f);
        const float a5 = static_cast<float>(t + 3000) * (1.0f / 500.0f);
        const float a6 = static_cast<float>(t - 10) * (1.0f / 500.0f);
        const float a7 = static_cast<float>(t) * (1.0f / 400.0f);

        vecs[0].x = std::sin(a0) * 5.0f;
        vecs[0].y = std::cos(a0) * 100.0f;
        vecs[0].z = 0.0f;
        vecs[1].x = 0.0f;
        vecs[1].y = 0.0f;
        vecs[1].z = std::cos(a1) * 100.0f;
        vecs[2].x = 0.0f;
        vecs[2].y = std::sin(a2) * 100.0f;
        vecs[2].z = 0.0f;
        const float c3 = std::cos(a3);
        vecs[3].x = 0.0f;
        vecs[3].y = c3 * -100.0f;
        vecs[3].z = c3 * 100.0f;
        vecs[4].x = std::cos(a4) * 100.0f;
        vecs[4].y = 0.0f;
        vecs[4].z = 0.0f;
        const float s5 = std::sin(a5);
        vecs[5].x = s5 * -100.0f;
        vecs[5].y = 0.0f;
        vecs[5].z = s5 * 100.0f;
        const float c6 = std::cos(a6);
        vecs[6].x = c6 * -100.0f;
        vecs[6].y = c6 * 100.0f;
        vecs[6].z = 0.0f;
        const float s7 = std::sin(a7);
        vecs[7].x = s7 * 100.0f;
        vecs[7].y = s7 * -100.0f;
        vecs[7].z = s7 * -100.0f;
    }

    cdc::Vector vmax = vecs[0];
    cdc::Vector vmin = vecs[0];
    for (int i = 1; i < kNumWindVectors; ++i) {
        if (vecs[i].x < vmin.x) vmin.x = vecs[i].x;
        if (vecs[i].y < vmin.y) vmin.y = vecs[i].y;
        if (vecs[i].z < vmin.z) vmin.z = vecs[i].z;
        if (vecs[i].w < vmin.w) vmin.w = vecs[i].w;
        if (vecs[i].x > vmax.x) vmax.x = vecs[i].x;
        if (vecs[i].y > vmax.y) vmax.y = vecs[i].y;
        if (vecs[i].z > vmax.z) vmax.z = vecs[i].z;
        if (vecs[i].w > vmax.w) vmax.w = vecs[i].w;
    }
    TerrainWindMax() = vmax;
    TerrainWindMin() = vmin;
}

// Retail: 0x0046dee0 | PDB: 0x0046f840
void TERRAIN_Process(StreamUnit* unit) {
    uint8_t* unitBytes = reinterpret_cast<uint8_t*>(unit);
    uint8_t* level = *reinterpret_cast<uint8_t**>(unitBytes + 0x08);
    uint8_t* terrain = *reinterpret_cast<uint8_t**>(level + 0x00);
    uint8_t* gt = GameTrackerBase();
    uint8_t* cam = CameraBase();

    CallBGObjectProcess(terrain, cam);

    const int32_t numGroups = *reinterpret_cast<const int32_t*>(terrain + 0x14);
    const int32_t unitID = *reinterpret_cast<const int32_t*>(unitBytes + 0x00);

    for (int32_t i = 0; i < numGroups; ++i) {
        uint8_t* group = *reinterpret_cast<uint8_t**>(terrain + 0x18) + i * 0xb0;
        *reinterpret_cast<uint32_t*>(group + 0x20) &= ~0x400u;

        const int32_t sortKey = *reinterpret_cast<const int32_t*>(group + 0x24);
        if (sortKey < 0) {
            continue;
        }

        uint8_t* attachedInst = *reinterpret_cast<uint8_t**>(group + 0x30);
        if (attachedInst != nullptr) {
            const cdc::Vector& pos = *reinterpret_cast<const cdc::Vector*>(attachedInst + 0x10);
            const cdc::Vector& oldPos = *reinterpret_cast<const cdc::Vector*>(attachedInst + 0x20);
            cdc::Vector delta;
            delta.x = pos.x - oldPos.x;
            delta.y = pos.y - oldPos.y;
            delta.z = pos.z - oldPos.z;
            delta.w = pos.w - oldPos.w;

            if (delta.x != 0.0f || delta.y != 0.0f || delta.z != 0.0f) {
                cdc::Vector& gPos = *reinterpret_cast<cdc::Vector*>(group + 0x00);
                cdc::Vector& gBase = *reinterpret_cast<cdc::Vector*>(group + 0x10);
                gPos.x += delta.x;
                gPos.y += delta.y;
                gPos.z += delta.z;
                gPos.w += delta.w;
                gBase.x += delta.x;
                gBase.y += delta.y;
                gBase.z += delta.z;
                gBase.w += delta.w;

                terrain[0x00] |= 0x02u;

                for (uint8_t* inst = InstanceListFirst(); inst != nullptr;
                     inst = *reinterpret_cast<uint8_t**>(inst + 0x08)) {
                    if (*reinterpret_cast<const uint32_t*>(inst + 0x1e4) != 0) {
                        continue;
                    }
                    if (*reinterpret_cast<const uint32_t*>(inst + 0x1e8) == 0) {
                        continue;
                    }
                    if (static_cast<int32_t>(*reinterpret_cast<const int16_t*>(inst + 0xb2)) != unitID) {
                        continue;
                    }
                    if (*reinterpret_cast<uint8_t**>(inst + 0x1f0) != group) {
                        continue;
                    }
                    cdc::Vector& instPos = *reinterpret_cast<cdc::Vector*>(inst + 0x10);
                    instPos.x += delta.x;
                    instPos.y += delta.y;
                    instPos.z += delta.z;
                    instPos.w += delta.w;
                    CallInstanceMoveAttached(inst, &delta);
                }
            }
        }

        float& fadeRate = *reinterpret_cast<float*>(group + 0x40);
        if (fadeRate != 0.0f) {
            const float timeMult = *reinterpret_cast<const float*>(gt + 0x128); // 0x010e53d8
            const float step = timeMult * fadeRate;
            float& fade = *reinterpret_cast<float*>(group + 0x3c);
            if (step < 0.0f) {
                if (-step < fade) {
                    fade += step;
                } else {
                    fade = 0.0f;
                    fadeRate = 0.0f;
                }
            } else {
                if ((4096.0f - step) > fade) {
                    fade += step;
                } else {
                    fade = 4096.0f;
                    fadeRate = 0.0f;
                }
            }
        }
    }
}
