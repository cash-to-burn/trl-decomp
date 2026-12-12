// Retail trl.exe range: 0x0044bd90..0x0044cf65 (10 functions, 4,511 B)
// PDB module: output\win32_final\game\fxWetDirty.obj

#include "game/fxWetDirty.h"

#include <cstring>

namespace {

struct Vec4f {
    float x, y, z, w;
};

constexpr uintptr_t kWetDirtyGlobal      = 0x0107f650; // FXWetDirty g_wetDirty
constexpr uintptr_t kFrameDeltaInt       = 0x01081e78; // int32_t frame delta ticks
constexpr uintptr_t kGlobalInfoPtr       = 0x010c0998;
constexpr uintptr_t kGtPlayerInstance    = 0x010e52bc;
constexpr uintptr_t kGtDebugFlags2       = 0x010e52c8;
constexpr uintptr_t kGtRandSeed          = 0x010e591c;
constexpr uintptr_t kWaterSurfaceState   = 0x010fc8b4; // uint16_t
constexpr uintptr_t kDripSpeedFactor     = 0x010fc8e0; // float
constexpr uintptr_t kPlayerWetFlags      = 0x010fd708; // uint32_t
constexpr uintptr_t kPlayerPtr           = 0x0111707c;
constexpr uintptr_t kAllocInitFlag       = 0x01159cf4;
constexpr uintptr_t kAllocMgrPtr         = 0x01159cfc;

static inline FXWetDirty& GlobalWetDirty()
{
    return *reinterpret_cast<FXWetDirty*>(kWetDirtyGlobal);
}

static inline uint32_t& GlobalU32(uintptr_t addr) { return *reinterpret_cast<uint32_t*>(addr); }
static inline int32_t&  GlobalI32(uintptr_t addr) { return *reinterpret_cast<int32_t*>(addr); }
static inline uint16_t& GlobalU16(uintptr_t addr) { return *reinterpret_cast<uint16_t*>(addr); }
static inline uint8_t&  GlobalU8(uintptr_t addr)  { return *reinterpret_cast<uint8_t*>(addr); }
static inline float&    GlobalF32(uintptr_t addr) { return *reinterpret_cast<float*>(addr); }
static inline void*&    GlobalPtr(uintptr_t addr) { return *reinterpret_cast<void**>(addr); }

static inline uint32_t NextRand()
{
    uint32_t s = GlobalU32(kGtRandSeed) * 0x41c64e6du + 0x3039u;
    GlobalU32(kGtRandSeed) = s;
    return s;
}

static inline void* AllocMem(size_t size)
{
    if (GlobalU8(kAllocInitFlag) == 0) {
        reinterpret_cast<void (*)()>(0x005d9a00)();
    }
    void*  mgr  = GlobalPtr(kAllocMgrPtr);
    void** vtbl = *reinterpret_cast<void***>(mgr);
    return reinterpret_cast<void* (__thiscall*)(void*, size_t, int)>(vtbl[0x34 / 4])(mgr, size, 0);
}

static inline void FreeMem(void* ptr)
{
    if (GlobalU8(kAllocInitFlag) == 0) {
        reinterpret_cast<void (*)()>(0x005d9a00)();
    }
    void*  mgr  = GlobalPtr(kAllocMgrPtr);
    void** vtbl = *reinterpret_cast<void***>(mgr);
    reinterpret_cast<void (__thiscall*)(void*, void*)>(vtbl[0x38 / 4])(mgr, ptr);
}

static inline void* TempAlloc(size_t size)
{
    return reinterpret_cast<void* (*)(size_t)>(0x004019c0)(size);
}

static inline void TempFree(size_t size)
{
    reinterpret_cast<void (*)(size_t)>(0x004019f0)(size);
}

static inline Vec4f MulMatNormal(const void* mat, const Vec4f& n)
{
    Vec4f out;
    reinterpret_cast<Vec4f* (*)(Vec4f*, const void*, const Vec4f*)>(0x005dd7d0)(&out, mat, &n);
    return out;
}

static inline Vec4f MulMatPoint(const void* mat, const Vec4f& p)
{
    Vec4f out;
    reinterpret_cast<Vec4f* (*)(Vec4f*, const void*, const Vec4f*)>(0x00406d00)(&out, mat, &p);
    return out;
}

static inline Vec4f LerpVec4(const Vec4f& a, const Vec4f& b, float t)
{
    const float omt = 1.0f - t;
    Vec4f       r;
    r.x = a.x * omt + b.x * t;
    r.y = a.y * omt + b.y * t;
    r.z = a.z * omt + b.z * t;
    r.w = a.w * omt + b.w * t;
    return r;
}

} // namespace

// Retail: 0x0044bd90 | PDB: 0x0044d0b0 (110 B)
void FX_EndWetDirty(FXWetDirty* fx)
{
    if (fx->perVertexColor != nullptr) {
        FreeMem(fx->perVertexColor);
    }
    if (fx->virtSegments != nullptr) {
        FreeMem(fx->virtSegments);
    }
    fx->perVertexColor = nullptr;
    fx->virtSegments   = nullptr;
    fx->numVerts       = 0;

    uint8_t* playerInst = static_cast<uint8_t*>(GlobalPtr(kGtPlayerInstance));
    if (playerInst != nullptr) {
        playerInst[0xd1] = 0;
    }
    fx->active    = 0;
    fx->runFrames = 0;
}

// Retail: 0x0044be00 | PDB: 0x0044d120 (158 B)
void FX_Add_Dirt(FXWetDirty* fx, int segment, int amount)
{
    const uint8_t* modelBytes = reinterpret_cast<const uint8_t*>(fx->model);
    const int      numVerts   = *reinterpret_cast<const int32_t*>(modelBytes + 0x20);
    const uint8_t* verts      = *reinterpret_cast<const uint8_t* const*>(modelBytes + 0x24);

    int firstIdx = -1;
    int lastIdx  = -1;
    int i        = 0;
    for (; i < numVerts; ++i) {
        const int16_t vSeg = *reinterpret_cast<const int16_t*>(verts + i * 0x10 + 0x0a);
        if (firstIdx != -1 && vSeg != segment) {
            lastIdx = i - 1;
            break;
        }
        if (vSeg == segment) {
            firstIdx = i;
        }
    }
    if (lastIdx == -1) {
        lastIdx = i - 1;
    }

    int targetIdx;
    int diff = firstIdx - lastIdx;
    if (diff == 0) {
        targetIdx = firstIdx;
    } else {
        int r     = static_cast<int>((NextRand() >> 16) & 0x7fffu);
        targetIdx = firstIdx + (r % diff);
    }

    int val = static_cast<int>(fx->perVertexColor[targetIdx]) - amount;
    if (val < 0) {
        val = 0;
    } else if (val > 0x7f) {
        val = 0x7f;
    }
    fx->perVertexColor[targetIdx] = static_cast<uint8_t>(val);
}

// Retail: 0x0044bea0 | PDB: 0x0044d1c0 (167 B)
void FX_WetDirtyBuildVirtualTransforms(BaseInstance* inst, Model* model, cdc::Matrix* virtSegments)
{
    if (virtSegments == nullptr) {
        return;
    }

    uint8_t*       instBytes  = reinterpret_cast<uint8_t*>(inst);
    uint8_t*       matBase    = *reinterpret_cast<uint8_t**>(instBytes + 0x80);
    const uint8_t* modelBytes = reinterpret_cast<const uint8_t*>(model);
    const int      numSegs    = *reinterpret_cast<const int32_t*>(modelBytes + 0x04);
    const int      numVirt    = *reinterpret_cast<const int32_t*>(modelBytes + 0x08);
    const uint8_t* segBase    = *reinterpret_cast<const uint8_t* const*>(modelBytes + 0x0c) + numSegs * 0x40;

    uint8_t* dst = reinterpret_cast<uint8_t*>(virtSegments);
    for (int i = 0; i < numVirt; ++i) {
        const uint8_t* vseg = segBase + i * 0x40;
        const int      segA = *reinterpret_cast<const int16_t*>(vseg + 0x38);
        const int      segB = *reinterpret_cast<const int16_t*>(vseg + 0x3a);
        const float    w    = ((GlobalU32(kGtDebugFlags2) & 0x08000000u) != 0)
                                  ? 0.0f
                                  : *reinterpret_cast<const float*>(vseg + 0x3c);

        void* matA = matBase + segA * 0x40;
        void* matB = matBase + segB * 0x40;
        reinterpret_cast<void (*)(void*, void*, void*, float)>(0x00402e90)(matA, matB, dst, w);
        reinterpret_cast<void (*)(void*, void*, const void*, float)>(0x00402f90)(dst, matB, vseg + 0x20, w);
        dst += 0x40;
    }
}

// Retail: 0x0044bf50 | PDB: 0x0044d270 (317 B)
void FX_WetDirtyDraw(BaseInstance* inst, void* arg1, void* arg2, void* arg3)
{
    uint8_t*       instBytes  = reinterpret_cast<uint8_t*>(inst);
    const uint32_t savedFlags = *reinterpret_cast<uint32_t*>(instBytes + 0xdc);
    *reinterpret_cast<uint32_t*>(instBytes + 0xdc) = 0;

    FXWetDirty& wd       = GlobalWetDirty();
    uint8_t*    colorBuf = (instBytes[0xd1] != 0) ? wd.perVertexColor : nullptr;

    if (wd.active == 1) {
        const uint32_t pflags = GlobalU32(kPlayerWetFlags);
        if ((pflags & 0x00010000u) != 0) {
            *reinterpret_cast<uint32_t*>(instBytes + 0xdc) = 0x70;
        } else {
            const uint16_t surf = GlobalU16(kWaterSurfaceState);
            if (surf == 4 || surf == 11) {
                uint8_t* player = static_cast<uint8_t*>(GlobalPtr(kPlayerPtr));
                bool     inDeep = false;
                if (player != nullptr) {
                    uint8_t* waterVol = *reinterpret_cast<uint8_t**>(player + 0x804);
                    if (waterVol != nullptr &&
                        (*reinterpret_cast<uint32_t*>(waterVol + 0xa8) & 0x20000000u) == 0) {
                        uint8_t* pInst = static_cast<uint8_t*>(GlobalPtr(kGtPlayerInstance));
                        if (*reinterpret_cast<float*>(player + 0x808) >= *reinterpret_cast<float*>(pInst + 0x18)) {
                            inDeep = true;
                        }
                    }
                }
                *reinterpret_cast<uint32_t*>(instBytes + 0xdc) = inDeep ? 0x70u : 0x20u;
            } else if ((pflags & 0x00008000u) != 0) {
                *reinterpret_cast<uint32_t*>(instBytes + 0xdc) = 0x40;
            }
        }
    }

    if ((savedFlags & 0x0002u) != 0) {
        *reinterpret_cast<uint32_t*>(instBytes + 0xdc) |= 0x0002u;
    }
    if ((savedFlags & 0x0200u) != 0) {
        *reinterpret_cast<uint32_t*>(instBytes + 0xdc) |= 0x0200u;
    }

    FX_WetDirtyBuildVirtualTransforms(inst, wd.model, wd.virtSegments);

    const float scale = (wd.active == 1) ? 8.0f : 16.0f;
    reinterpret_cast<void (*)(BaseInstance*, void*, void*, int, void*, Model*, float, uint8_t*, cdc::Matrix*)>(
        0x0040a040)(
        inst, arg1, arg2, static_cast<int16_t>(wd.fade), arg3, wd.model, scale, colorBuf, wd.virtSegments);

    *reinterpret_cast<uint32_t*>(instBytes + 0xdc) = savedFlags;
}

// Retail: 0x0044c090 | PDB: 0x0044d3b0 (472 B)
void FX_StartWetDirty(int startSeg, int startVal, int burnSpeed, int facesPerFrame, int mode)
{
    FXWetDirty& wd = GlobalWetDirty();
    if (wd.perVertexColor != nullptr) {
        return;
    }

    uint8_t* playerInst = static_cast<uint8_t*>(GlobalPtr(kGtPlayerInstance));
    uint8_t* obj        = *reinterpret_cast<uint8_t**>(playerInst + 0x94);
    uint8_t* modelBytes = nullptr;

    if (mode == 1) {
        if (*reinterpret_cast<int16_t*>(obj + 0x18) <= 3) {
            FX_EndWetDirty(&wd);
            return;
        }
        uint8_t** models = *reinterpret_cast<uint8_t***>(obj + 0x20);
        modelBytes       = models[3];
        if (*reinterpret_cast<void**>(modelBytes + 0x34) == nullptr ||
            *reinterpret_cast<void**>(modelBytes + 0x24) == nullptr) {
            FX_EndWetDirty(&wd);
            return;
        }
        playerInst[0xd1] = 3;
        wd.Max           = 1;
    } else {
        if (*reinterpret_cast<int16_t*>(obj + 0x18) <= 4) {
            FX_EndWetDirty(&wd);
            return;
        }
        uint8_t** models = *reinterpret_cast<uint8_t***>(obj + 0x20);
        modelBytes       = models[4];
        playerInst[0xd1] = 4;
        wd.Max           = 0;
    }

    wd.active     = static_cast<uint8_t>(mode);
    wd.fade       = 0;
    wd.model      = reinterpret_cast<Model*>(modelBytes);
    wd.fxInstance = reinterpret_cast<BaseInstance*>(GlobalPtr(kGtPlayerInstance));
    wd.time       = 0;

    const int numVerts = *reinterpret_cast<int32_t*>(modelBytes + 0x20);
    const int numVirt  = *reinterpret_cast<int32_t*>(modelBytes + 0x08);

    wd.perVertexColor = static_cast<uint8_t*>(AllocMem(static_cast<size_t>(numVerts)));
    wd.virtSegments   = static_cast<cdc::Matrix*>(AllocMem(static_cast<size_t>(numVirt) * 0x40));
    wd.numVerts       = numVerts;

    if (numVerts > 0) {
        std::memset(wd.perVertexColor, 0x7f, static_cast<size_t>(numVerts));
    }

    if (startSeg == -127) {
        int r                 = static_cast<int>((NextRand() >> 16) & 0x7fffu);
        wd.perVertexColor[r % numVerts] = static_cast<uint8_t>(startVal);
    } else if (startSeg < 0) {
        reinterpret_cast<void (*)(void*, int, uint8_t*, int, void*, int)>(0x0043d070)(
            GlobalPtr(kGtPlayerInstance), -startSeg, wd.perVertexColor, startVal, modelBytes, 0);
    } else {
        const uint8_t* verts = *reinterpret_cast<const uint8_t* const*>(modelBytes + 0x24);
        for (int i = 0; i < numVerts; ++i) {
            if (*reinterpret_cast<const int16_t*>(verts + i * 0x10 + 0x0a) == startSeg) {
                wd.perVertexColor[i] = static_cast<uint8_t>(startVal);
                break;
            }
        }
    }

    wd.currentFace    = 0;
    wd.toggle         = 0x80;
    wd.facesPerFrame  = static_cast<uint16_t>(facesPerFrame);
    wd.updated        = 0;
    wd.burn_speed     = static_cast<uint16_t>(burnSpeed);
    wd.burn_threshold = static_cast<uint16_t>(startVal);
}

// Retail: 0x0044c270 | PDB: 0x0044d590 (1715 B)
int FX_Pick_DripPoint(BaseInstance* inst, Object* obj, const uint16_t* face, int modelIdx)
{
    const uint8_t*        objBytes   = reinterpret_cast<const uint8_t*>(obj);
    const uint8_t* const* models     = *reinterpret_cast<const uint8_t* const* const*>(objBytes + 0x20);
    const uint8_t*        modelBytes = models[modelIdx];
    const uint8_t* verts      = *reinterpret_cast<const uint8_t* const*>(modelBytes + 0x24);

    const uint16_t idx0 = face[0];
    const uint16_t idx1 = face[1];
    const uint16_t idx2 = face[2];

    const int seg0 = *reinterpret_cast<const int16_t*>(verts + idx0 * 0x10 + 0x0a);
    if (seg0 == 5) {
        return 0;
    }

    const float u = static_cast<float>((NextRand() >> 16) & 0xfffu) * (1.0f / 4096.0f);
    const float v = static_cast<float>((NextRand() >> 16) & 0xfffu) * (1.0f / 4096.0f);

    const int seg1 = *reinterpret_cast<const int16_t*>(verts + idx1 * 0x10 + 0x0a);
    const int seg2 = *reinterpret_cast<const int16_t*>(verts + idx2 * 0x10 + 0x0a);

    const float kInv127 = 1.0f / 127.0f;
    const uint8_t* v0   = verts + idx0 * 0x10;
    const uint8_t* v1   = verts + idx1 * 0x10;
    const uint8_t* v2   = verts + idx2 * 0x10;

    Vec4f n0 = {
        static_cast<int8_t>(v0[6]) * kInv127,
        static_cast<int8_t>(v0[7]) * kInv127,
        static_cast<int8_t>(v0[8]) * kInv127,
        0.0f};
    Vec4f n1 = {
        static_cast<int8_t>(v1[6]) * kInv127,
        static_cast<int8_t>(v1[7]) * kInv127,
        static_cast<int8_t>(v1[8]) * kInv127,
        0.0f};
    Vec4f n2 = {
        static_cast<int8_t>(v2[6]) * kInv127,
        static_cast<int8_t>(v2[7]) * kInv127,
        static_cast<int8_t>(v2[8]) * kInv127,
        0.0f};

    const uint8_t* instBytes = reinterpret_cast<const uint8_t*>(inst);
    const uint8_t* matBase   = *reinterpret_cast<const uint8_t* const*>(instBytes + 0x80);

    Vec4f wn0 = MulMatNormal(matBase + seg0 * 0x40, n0);
    Vec4f wn1 = MulMatNormal(matBase + seg1 * 0x40, n1);
    Vec4f wn2 = MulMatNormal(matBase + seg2 * 0x40, n2);

    Vec4f n01 = LerpVec4(wn0, wn1, u);
    Vec4f n02 = LerpVec4(wn0, wn2, u);
    Vec4f n   = LerpVec4(n01, n02, v);

    if (n.z > -0.25f) {
        return 0;
    }

    const float sx = *reinterpret_cast<const float*>(modelBytes + 0x10);
    const float sy = *reinterpret_cast<const float*>(modelBytes + 0x14);
    const float sz = *reinterpret_cast<const float*>(modelBytes + 0x18);

    Vec4f p0 = {
        *reinterpret_cast<const int16_t*>(v0 + 0) * sx,
        *reinterpret_cast<const int16_t*>(v0 + 2) * sy,
        *reinterpret_cast<const int16_t*>(v0 + 4) * sz,
        1.0f};
    Vec4f p1 = {
        *reinterpret_cast<const int16_t*>(v1 + 0) * sx,
        *reinterpret_cast<const int16_t*>(v1 + 2) * sy,
        *reinterpret_cast<const int16_t*>(v1 + 4) * sz,
        1.0f};
    Vec4f p2 = {
        *reinterpret_cast<const int16_t*>(v2 + 0) * sx,
        *reinterpret_cast<const int16_t*>(v2 + 2) * sy,
        *reinterpret_cast<const int16_t*>(v2 + 4) * sz,
        1.0f};

    Vec4f wp0 = MulMatPoint(matBase + seg0 * 0x40, p0);
    Vec4f wp1 = MulMatPoint(matBase + seg1 * 0x40, p1);
    Vec4f wp2 = MulMatPoint(matBase + seg2 * 0x40, p2);

    Vec4f p01      = LerpVec4(wp0, wp1, u);
    Vec4f p02      = LerpVec4(wp0, wp2, u);
    Vec4f dripPos  = LerpVec4(p01, p02, v);
    Vec4f dripAcc  = {0.0f, 0.0f, -1.75f, 0.0f};

    const uint8_t* oldMatBase = *reinterpret_cast<const uint8_t* const*>(instBytes + 0x84);
    const float*   curPos     = reinterpret_cast<const float*>(matBase + seg0 * 0x40 + 0x30);
    const float*   oldPos     = reinterpret_cast<const float*>(oldMatBase + seg0 * 0x40 + 0x30);

    const uint8_t* globalInfo = static_cast<const uint8_t*>(GlobalPtr(kGlobalInfoPtr));
    const uint8_t* dripCfg    = *reinterpret_cast<const uint8_t* const*>(globalInfo + 0x68);
    const float    velScale   = *reinterpret_cast<const float*>(dripCfg + 0x04);

    Vec4f dripVel = {
        (curPos[0] - oldPos[0]) * velScale,
        (curPos[1] - oldPos[1]) * velScale,
        (curPos[2] - oldPos[2]) * velScale,
        (curPos[3] - oldPos[3]) * velScale};

    float size = static_cast<float>(static_cast<int>(
                     GlobalF32(kDripSpeedFactor) / *reinterpret_cast<const float*>(dripCfg + 0x0c))) +
                 *reinterpret_cast<const float*>(dripCfg + 0x08);
    const float maxSize = *reinterpret_cast<const float*>(dripCfg + 0x10);
    if (size > maxSize) {
        size = maxSize;
    }

    uint32_t texId = *reinterpret_cast<const uint32_t*>(dripCfg + 0x20);
    uint32_t color = *reinterpret_cast<const uint32_t*>(dripCfg + 0x24);
    uint8_t* part  = reinterpret_cast<uint8_t* (*)(
        const Vec4f*, const Vec4f*, const Vec4f*, int, uint32_t, int, uint32_t, int)>(0x00444390)(
        &dripPos, &dripVel, &dripAcc, 0, color, static_cast<int>(size), texId, 7);
    if (part != nullptr) {
        *reinterpret_cast<float*>(part + 0x20)    = size;
        *reinterpret_cast<uint32_t*>(part + 0x5c) = *reinterpret_cast<const uint32_t*>(dripCfg + 0x28);
    }
    return 1;
}

// Retail: 0x0044c930 | PDB: 0x0044dc50 (1066 B)
void FX_Update_WetDirty(FXWetDirty* fx)
{
    if (fx->active == 0 || fx->runFrames == 0) {
        return;
    }

    const uint8_t  toggle     = fx->toggle;
    const int      frameDelta = GlobalI32(kFrameDeltaInt);
    BaseInstance*  inst       = fx->fxInstance;
    const uint8_t* modelBytes = reinterpret_cast<const uint8_t*>(fx->model);
    uint8_t*       colorBuf   = fx->perVertexColor;

    fx->time += frameDelta;
    if (colorBuf == nullptr) {
        FX_EndWetDirty(&GlobalWetDirty());
        return;
    }

    const int numFaces = *reinterpret_cast<const int32_t*>(modelBytes + 0x30);
    const int numVerts = *reinterpret_cast<const int32_t*>(modelBytes + 0x20);
    uint8_t*  scratch  = static_cast<uint8_t*>(TempAlloc(static_cast<size_t>(numVerts)));
    std::memcpy(scratch, colorBuf, static_cast<size_t>(numVerts));

    const int       step      = static_cast<int16_t>(fx->burn_speed) * frameDelta;
    const int       threshold = static_cast<int16_t>(fx->burn_threshold);
    const int       startFace = static_cast<int16_t>(fx->currentFace);
    const uint16_t* faces     = *reinterpret_cast<const uint16_t* const*>(modelBytes + 0x34);
    int             faceCount = static_cast<int16_t>(fx->facesPerFrame);
    if (startFace + faceCount > numFaces) {
        faceCount = numFaces - startFace;
    }
    fx->currentFace = static_cast<uint16_t>(startFace + faceCount);

    int  dripProb  = 0;
    bool canDrip   = false;
    if (fx->active == 1) {
        const uint8_t* globalInfo = static_cast<const uint8_t*>(GlobalPtr(kGlobalInfoPtr));
        const uint8_t* dripCfg    = *reinterpret_cast<const uint8_t* const*>(globalInfo + 0x68);
        const int      fullTime   = *reinterpret_cast<const int32_t*>(dripCfg + 0x14);
        const int      fadeTime   = *reinterpret_cast<const int32_t*>(dripCfg + 0x18);
        const int      maxProb    = *reinterpret_cast<const int32_t*>(dripCfg + 0x1c);
        canDrip                   = true;
        if (fx->time < fullTime) {
            dripProb = maxProb;
        } else {
            dripProb = maxProb - ((fx->time - fullTime) * maxProb) / fadeTime;
            if (dripProb <= 0) {
                dripProb = 0;
                canDrip  = false;
            }
        }
    }

    int anyUpdated = 0;
    for (int f = 0; f < faceCount; ++f) {
        const uint16_t* face = faces + (startFace + f) * 4;
        const uint16_t  i0   = face[0];
        const uint16_t  i1   = face[1];
        const uint16_t  i2   = face[2];
        const uint16_t  pack = face[3];

        const uint8_t raw0 = scratch[i0];
        const uint8_t raw1 = scratch[i1];
        const uint8_t raw2 = scratch[i2];
        if (((raw0 | raw1 | raw2) & 0x7fu) == 0) {
            continue;
        }

        int v0 = raw0 & 0x7f;
        int v1 = raw1 & 0x7f;
        int v2 = raw2 & 0x7f;

        if (!(v0 > threshold && v1 > threshold && v2 > threshold)) {
            if ((raw0 & 0x80u) != toggle && v0 != 0) {
                v0 -= step;
                if (v0 < 0) v0 = 0;
                else if (v0 > 0x7f) v0 = 0x7f;
                const int cnt = pack & 0x1f;
                if (cnt != 0) {
                    std::memset(scratch + i0, static_cast<uint8_t>(v0 | toggle), static_cast<size_t>(cnt));
                }
            }
            if ((raw1 & 0x80u) != toggle && v1 != 0) {
                v1 -= step;
                if (v1 < 0) v1 = 0;
                else if (v1 > 0x7f) v1 = 0x7f;
                const int cnt = (pack >> 5) & 0x1f;
                if (cnt != 0) {
                    std::memset(scratch + i1, static_cast<uint8_t>(v1 | toggle), static_cast<size_t>(cnt));
                }
            }
            if ((raw2 & 0x80u) != toggle && v2 != 0) {
                v2 -= step;
                if (v2 < 0) v2 = 0;
                else if (v2 > 0x7f) v2 = 0x7f;
                const int cnt = pack >> 10;
                if (cnt != 0) {
                    std::memset(scratch + i2, static_cast<uint8_t>(v2 | toggle), static_cast<size_t>(cnt));
                }
            }
            anyUpdated = 1;
        }

        if (canDrip && (v0 > 0x40 || v1 > 0x40 || v2 > 0x40)) {
            int r = static_cast<int>((NextRand() >> 18) & 0xfffu);
            if (r < dripProb) {
                Object* obj = *reinterpret_cast<Object**>(reinterpret_cast<uint8_t*>(inst) + 0x94);
                FX_Pick_DripPoint(inst, obj, face, 3);
            }
        }
    }

    fx->updated |= static_cast<int8_t>(anyUpdated);
    if (anyUpdated != 0) {
        fx->Max = 0;
    }

    if (static_cast<int16_t>(fx->currentFace) >= numFaces) {
        if (fx->updated == 0) {
            if (fx->active == 2) {
                fx->runFrames                                  = 0;
                reinterpret_cast<uint8_t*>(inst)[0xd1]         = 0;
                fx->Max                                        = 1;
            } else {
                FX_EndWetDirty(fx);
            }
        } else {
            fx->toggle      = (fx->toggle != 0) ? 0x00u : 0x80u;
            fx->updated     = 0;
            fx->currentFace = 0;
            if (fx->runFrames > 0) {
                --fx->runFrames;
            }
        }
    }

    if (fx->perVertexColor != nullptr) {
        std::memcpy(colorBuf, scratch, static_cast<size_t>(numVerts));
    }
    TempFree(static_cast<size_t>(numVerts));
}

// Retail: 0x0044cd60 | PDB: 0x0044e080 (247 B)
void FX_WetDirty_Make_Wet(bool fullWet)
{
    FXWetDirty& wd = GlobalWetDirty();
    if (wd.active == 0 || wd.active == 2) {
        FX_EndWetDirty(&wd);
        FX_StartWetDirty(-127, 0x40, 1, 0x262, 1);
        reinterpret_cast<void (*)(void*, Model*, uint8_t*, int, int, int)>(0x0043d5f0)(
            GlobalPtr(kGtPlayerInstance), wd.model, wd.perVertexColor, 5, 0x40, 0);
    } else if (wd.Max == 0) {
        if (wd.perVertexColor != nullptr) {
            const int numVerts = *reinterpret_cast<const int32_t*>(
                reinterpret_cast<const uint8_t*>(wd.model) + 0x20);
            if (numVerts > 0) {
                std::memset(wd.perVertexColor, 0x7f, static_cast<size_t>(numVerts));
            }
        }
        wd.Max = 1;
        reinterpret_cast<void (*)(void*, Model*, uint8_t*, int, int, int)>(0x0043d5f0)(
            GlobalPtr(kGtPlayerInstance), wd.model, wd.perVertexColor, 5, 0x40, 0);
        reinterpret_cast<void (*)(void*, Model*, uint8_t*, int, int, int)>(0x0043d5f0)(
            GlobalPtr(kGtPlayerInstance), wd.model, wd.perVertexColor, -127, 0x40, 0);
    }

    wd.runFrames = -1;
    wd.time      = fullWet ? 0 : 1800;
}

// Retail: 0x0044ce60 | PDB: 0x0044e180 (61 B)
void FX_Process_WetDirty(FXWetDirty* fx)
{
    uint8_t* player   = static_cast<uint8_t*>(GlobalPtr(kPlayerPtr));
    void*    waterVol = *reinterpret_cast<void**>(player + 0x804);
    if (waterVol != nullptr) {
        uint8_t* playerInst = static_cast<uint8_t*>(GlobalPtr(kGtPlayerInstance));
        if (*reinterpret_cast<float*>(playerInst + 0x18) + 64.0f <= *reinterpret_cast<float*>(player + 0x808)) {
            FX_WetDirty_Make_Wet(true);
            return;
        }
    }
    FX_Update_WetDirty(fx);
}

// Retail: 0x0044cea0 | PDB: 0x0044e1c0 (198 B)
void FX_Increase_Dirty(int segment, int amount, int frames)
{
    FXWetDirty& wd = GlobalWetDirty();
    if (wd.active == 1) {
        reinterpret_cast<void (*)(void*, Model*, uint8_t*, int, int, int)>(0x0043d5f0)(
            GlobalPtr(kGtPlayerInstance), wd.model, wd.perVertexColor, segment, 0, amount);
        return;
    }

    if (wd.Max != 0 || (wd.active != 2 && wd.active != 0)) {
        return;
    }

    if (wd.active == 0) {
        FX_StartWetDirty(segment, 0x40, 1, 400, 2);
    } else {
        wd.burn_speed = 2;
        if (segment < 0) {
            reinterpret_cast<void (*)(void*, Model*, uint8_t*, int, int, int)>(0x0043d5f0)(
                GlobalPtr(kGtPlayerInstance), wd.model, wd.perVertexColor, segment, 0, amount);
        } else {
            FX_Add_Dirt(&wd, segment, amount);
        }
    }

    if (wd.runFrames < frames) {
        wd.runFrames = static_cast<int16_t>(frames);
    }
}
