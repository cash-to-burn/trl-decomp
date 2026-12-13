// Retail trl.exe range: 0x004598e0..0x0045b98c (20 functions, 8,347 B)
// PDB module: output\win32_final\game\Light3d.obj

#include "game/Light3d.h"

#include <cmath>
#include <cstring>

namespace cdc {
struct Vector3 {
    float x;
    float y;
    float z;
};
}

namespace {

constexpr int       kMaxDynamicLights        = 16;
constexpr uintptr_t kCurrentLightIDAddr      = 0x00f151a8;
constexpr uintptr_t kIRBaseAddr              = 0x00f151ac; // 27 floats: R[9], G[9], B[9]
constexpr uintptr_t kFrameMsAddr             = 0x01082080;
constexpr uintptr_t kShadowBankIdAddr        = 0x010c092c;
constexpr uintptr_t kUseDefaultSHFlagAddr    = 0x010c0994;
constexpr uintptr_t kGlobalInfoPtrAddr       = 0x010c0998;
constexpr uintptr_t kInstanceListHeadAddr    = 0x010c59e4;
constexpr uintptr_t kDynLightActiveArrAddr   = 0x010e4c50; // uint8_t[16]
constexpr uintptr_t kDynLightsArrAddr        = 0x010e4c60; // LightInstance[16]
constexpr uintptr_t kNumActiveDynLightsAddr  = 0x010e52a0;
constexpr uintptr_t kAmbientTintAddr         = 0x010e52a4; // float[3] (R, G, B)
constexpr uintptr_t kGtPlayerInstanceAddr    = 0x010e52bc;
constexpr uintptr_t kGtCurrentTimeAddr       = 0x010e536c;
constexpr uintptr_t kFillLightAngleAddr      = 0x010fc818;
constexpr uintptr_t kPlayerAmbientFlagsAddr  = 0x010fc8bc;
constexpr uintptr_t kOverrideFillRigAddr     = 0x01113088;
constexpr uintptr_t kStreamUnitLevelsAddr    = 0x01158240;
constexpr uintptr_t kStreamUnitEndAddr       = 0x01158520;
constexpr uintptr_t kRenderDevicePtrAddr     = 0x0117a44c;

static inline LightInstance* DynLights()       { return reinterpret_cast<LightInstance*>(kDynLightsArrAddr); }
static inline uint8_t*       DynLightActive()  { return reinterpret_cast<uint8_t*>(kDynLightActiveArrAddr); }
static inline float*         AmbientTint()     { return reinterpret_cast<float*>(kAmbientTintAddr); }
static inline float*         IRCoeffs()        { return reinterpret_cast<float*>(kIRBaseAddr); }
static inline uint32_t&      GlobalU32(uintptr_t a) { return *reinterpret_cast<uint32_t*>(a); }
static inline int32_t&       GlobalI32(uintptr_t a) { return *reinterpret_cast<int32_t*>(a); }
static inline uint8_t&       GlobalU8(uintptr_t a)  { return *reinterpret_cast<uint8_t*>(a); }
static inline float&         GlobalF32(uintptr_t a) { return *reinterpret_cast<float*>(a); }
static inline void*&         GlobalPtr(uintptr_t a) { return *reinterpret_cast<void**>(a); }

static inline Level* STREAM_GetLevelWithID_Retail(int streamUnitID)
{
    return reinterpret_cast<Level* (*)(int)>(0x005d43c0)(streamUnitID);
}

static inline float MATH3D_SquareLengthCheckf_Retail(float dx, float dy, float dz, float r)
{
    return reinterpret_cast<float (*)(float, float, float, float)>(0x00465de0)(dx, dy, dz, r);
}

// Retail: 0x00459e80 | PDB: 0x0045b500 (1055 B)
static float updatecoeffs(
    float dx, float dy, float dz, float radius, float weight,
    int applyAmbientTint, const LevelLight* light, float (*sh)[4])
{
    float dist = std::sqrt(dx * dx + dz * dz + dy * dy);
    if (dist >= radius) {
        return 0.0f;
    }

    float clampedDist = (dist < 1.0f) ? 1.0f : dist;
    float invDist     = 1.0f / clampedDist;
    float nx          = dx * invDist;
    float ny          = dy * invDist;
    float nz          = dz * invDist;

    float w = weight;
    if ((light->flags & 7u) != 0) {
        float spotDot  = -(static_cast<float>(light->dirX) * nx +
                           static_cast<float>(light->dirY) * ny +
                           static_cast<float>(light->dirZ) * nz);
        float outerCos = static_cast<float>(light->outerCos);
        if (spotDot <= outerCos) {
            return 0.0f;
        }
        float innerCos = static_cast<float>(light->innerCos);
        if (spotDot < innerCos) {
            w = ((spotDot - outerCos) / (innerCos - outerCos)) * weight;
        }
    }

    float atten;
    if (clampedDist <= radius * 0.5f) {
        float t = clampedDist / radius;
        atten   = 1.0f - (3.0f - 2.0f * t) * t * t;
    } else {
        float t = (radius - clampedDist) / radius;
        atten   = (3.0f - 2.0f * t) * t * t;
    }

    float intensity = w * atten * (static_cast<float>(light->intensity) * (1.0f / 4096.0f));
    float cr        = static_cast<float>(light->r) * intensity;
    float cg        = static_cast<float>(light->g) * intensity;
    float cb        = static_cast<float>(light->b) * intensity;

    if (applyAmbientTint != 0) {
        float* tint = AmbientTint();
        cr *= tint[0];
        cg *= tint[1];
        cb *= tint[2];
    }

    constexpr float kSh0 = 0.0022567599080502987f; // 0x00f00164
    constexpr float kSh1 = 0.003908824175596237f;  // 0x00f00160
    constexpr float kSh2 = 0.008740384131669998f;  // 0x00f0015c
    constexpr float kSh3 = 0.002523136092349887f;  // 0x00f00158
    constexpr float kSh4 = 0.004370192065834999f;  // 0x00f00154

    // Band 0 (L00)
    sh[0][0] += cr * kSh0;
    sh[0][1] += cg * kSh0;
    sh[0][2] += cb * kSh0;

    // Band 1 (L1-1, L10, L11)
    float r1 = cr * kSh1;
    float g1 = cg * kSh1;
    float b1 = cb * kSh1;
    sh[1][0] += r1 * nz;
    sh[1][1] += g1 * nz;
    sh[1][2] += b1 * nz;
    sh[2][0] += r1 * ny;
    sh[2][1] += g1 * ny;
    sh[2][2] += b1 * ny;
    sh[3][0] += r1 * nx;
    sh[3][1] += g1 * nx;
    sh[3][2] += b1 * nx;

    // Band 2 (L2-2, L2-1, L20, L21, L22)
    float xz = nx * nz;
    sh[4][0] += xz * cr * kSh2;
    sh[4][1] += xz * cg * kSh2;
    sh[4][2] += xz * cb * kSh2;

    float yz = ny * nz;
    sh[5][0] += yz * cr * kSh2;
    sh[5][1] += yz * cg * kSh2;
    sh[5][2] += yz * cb * kSh2;

    float xy = nx * ny;
    sh[7][0] += xy * cr * kSh2;
    sh[7][1] += xy * cg * kSh2;
    sh[7][2] += xy * cb * kSh2;

    float y2 = 3.0f * ny * ny - 1.0f;
    sh[6][0] += y2 * cr * kSh3;
    sh[6][1] += y2 * cg * kSh3;
    sh[6][2] += y2 * cb * kSh3;

    float x2z2 = nx * nx - nz * nz;
    sh[8][0] += x2z2 * cr * kSh4;
    sh[8][1] += x2z2 * cg * kSh4;
    sh[8][2] += x2z2 * cb * kSh4;

    return intensity;
}

// Retail: 0x0045a2a0 | PDB: 0x0045b920 (61 B)
static LevelLight* LIGHT_FindInLevel(Level* level, int lightId)
{
    if (level == nullptr) {
        return nullptr;
    }
    const uint8_t* levelBytes = reinterpret_cast<const uint8_t*>(level);
    const int      count      = *reinterpret_cast<const int32_t*>(levelBytes + 0xd4);
    LevelLight*    list       = *reinterpret_cast<LevelLight* const*>(levelBytes + 0xd8);
    for (int i = 0; i < count; ++i) {
        if (list[i].id == lightId) {
            return &list[i];
        }
    }
    return nullptr;
}

} // namespace

// Retail: 0x004598e0 | PDB: 0x0045af60 (55 B)
void LIGHT_InitDynamicLights()
{
    std::memset(DynLightActive(), 0, kMaxDynamicLights);
    LightInstance* lights = DynLights();
    for (int i = 0; i < kMaxDynamicLights; ++i) {
        lights[i].lightNumber   = static_cast<int8_t>(i);
        lights[i].lightInstance = nullptr;
        lights[i].lightID       = 0;
    }
}

// Retail: 0x00459920 | PDB: 0x0045afa0 (301 B)
void LIGHT_KillDynamicLightInstanceFadeoutWithGroup(BaseInstance* inst, int fadeout, int groupID)
{
    LightInstance* lights = DynLights();
    for (int i = 0; i < kMaxDynamicLights; ++i) {
        LightInstance& l = lights[i];
        if (l.lightInstance != inst) {
            continue;
        }
        if (groupID != -1 && static_cast<int16_t>(l.group_id) != groupID) {
            continue;
        }
        if (fadeout != 0) {
            l.fadeout  = static_cast<uint16_t>(fadeout);
            l.lifeTime = fadeout;
        } else {
            int16_t fo = static_cast<int16_t>(l.fadeout);
            if (l.lifeTime == -1 || l.lifeTime > fo) {
                l.lifeTime = fo;
            }
        }
    }
}

// Retail: 0x00459a50 | PDB: 0x0045b0d0 (21 B)
void LIGHT_KillDynamicLightInstanceFadeout(BaseInstance* inst, int fadeout)
{
    LIGHT_KillDynamicLightInstanceFadeoutWithGroup(inst, fadeout, -1);
}

// Retail: 0x00459a70 | PDB: 0x0045b0f0 (29 B)
void LIGHT_SetDynamicLightPosition(LightInstance* light, const float* pos)
{
    if (light != nullptr) {
        light->x = pos[0];
        light->y = pos[1];
        light->z = pos[2];
    }
}

// Retail: 0x00459a90 | PDB: 0x0045b110 (93 B)
LightInstance* LIGHT_SetDynamicLightColorAndRadius(uint32_t lightID, int r, int g, int b, int radius)
{
    LightInstance* lights = DynLights();
    for (int i = 0; i < kMaxDynamicLights; ++i) {
        if (lights[i].lightID == lightID && lights[i].segment == -127) {
            int rad           = (radius < 1) ? 1 : radius;
            float frad        = static_cast<float>(rad);
            lights[i].radius  = frad;
            lights[i].cRadius = frad;
            lights[i].mr      = static_cast<float>(r);
            lights[i].mg      = static_cast<float>(g);
            lights[i].mb      = static_cast<float>(b);
            return &lights[i];
        }
    }
    return nullptr;
}

// Retail: 0x00459af0 | PDB: 0x0045b170 (27 B)
void LIGHT_SetDynamicLightFadeTimes(LightInstance* light, uint16_t fadein, uint16_t fadeout)
{
    if (light != nullptr) {
        light->fadein  = fadein;
        light->fadeout = fadeout;
    }
}

// Retail: 0x00459b10 | PDB: 0x0045b190 (329 B)
int LIGHT_SetLightTable(const LightTable* table, LightInstance* light, int radiusScale, int colorScale)
{
    if (light == nullptr) {
        return 0;
    }

    const float colorMul  = static_cast<float>(colorScale) * (1.0f / 4096.0f);
    const float radiusMul = static_cast<float>(radiusScale) * (1.0f / 4096.0f);

    const int count    = static_cast<int>(table->count);
    const int timeStep = ((GlobalI32(kGtCurrentTimeAddr) >> 12) & 0xffff) * static_cast<int>(table->speed);
    const int period   = count << 12;
    const int phase    = timeStep % period;

    const float frac = static_cast<float>(phase & 0xfff) * (1.0f / 4096.0f);
    const int   idx0 = phase >> 12;
    const int   idx1 = (idx0 + 1 == count) ? 0 : (idx0 + 1);

    light->segment = static_cast<int16_t>(table->segment);

    const LightTableEntry& e0 = table->entries[idx0];
    const LightTableEntry& e1 = table->entries[idx1];

    float r = (static_cast<float>(e0.radius) + static_cast<float>(e1.radius - e0.radius) * frac) * radiusMul;
    if (r < 1.0f) {
        r = 1.0f;
    }
    light->radius = r;

    const float cFrac = frac * colorMul;
    light->mr         = static_cast<float>(e0.r) * colorMul + static_cast<float>(e1.r - e0.r) * cFrac;
    light->mg         = static_cast<float>(e0.g) * colorMul + static_cast<float>(e1.g - e0.g) * cFrac;
    light->mb         = static_cast<float>(e0.b) * colorMul + static_cast<float>(e1.b - e0.b) * cFrac;
    return 1;
}

// Retail: 0x00459c60 | PDB: 0x0045b2e0 (43 B)
int LIGHT_SetLightTableInstance(const LightTable* table, BaseInstance* inst, int radiusScale, int colorScale)
{
    LightInstance* lights = DynLights();
    for (int i = 0; i < kMaxDynamicLights; ++i) {
        if (lights[i].lightInstance == inst) {
            return LIGHT_SetLightTable(table, &lights[i], radiusScale, colorScale);
        }
    }
    return 0;
}

// Retail: 0x00459c90 | PDB: 0x0045b310 (491 B)
void LIGHT_RelocateDynamicLights(const cdc::Vector3& offset)
{
    LightInstance* lights = DynLights();
    for (int i = 0; i < kMaxDynamicLights; ++i) {
        if (lights[i].lightInstance != nullptr && lights[i].segment == -127) {
            lights[i].x += offset.x;
            lights[i].y += offset.y;
            lights[i].z += offset.z;
        }
    }
}

// Retail: 0x0045a2e0 | PDB: 0x0045b960 (60 B)
LevelLight* LIGHT_Find(int streamUnitID, int lightId)
{
    Level*      level = STREAM_GetLevelWithID_Retail(streamUnitID);
    LevelLight* found = LIGHT_FindInLevel(level, lightId);
    if (found != nullptr) {
        return found;
    }
    uint8_t* playerInst = static_cast<uint8_t*>(GlobalPtr(kGtPlayerInstanceAddr));
    int      playerUnit = *reinterpret_cast<int16_t*>(playerInst + 0xb2);
    return LIGHT_FindInLevel(STREAM_GetLevelWithID_Retail(playerUnit), lightId);
}

// Retail: 0x0045a320 | PDB: 0x0045b9a0 (110 B)
void LIGHT_AddLightResource(LightInstance* light, const void* resourceDesc)
{
    if (resourceDesc == nullptr) {
        light->pLightResource = nullptr;
        return;
    }

    uint32_t localDesc[0x631];
    std::memcpy(localDesc, resourceDesc, sizeof(localDesc));

    uint32_t& texHandle = localDesc[0xc30 / 4];
    if (texHandle != 0) {
        texHandle = reinterpret_cast<uint32_t (*)(uint32_t)>(0x0040e200)(texHandle);
    }

    void*  dev  = GlobalPtr(kRenderDevicePtrAddr);
    void** vtbl = *reinterpret_cast<void***>(dev);
    light->pLightResource =
        reinterpret_cast<void* (__thiscall*)(void*, void*)>(vtbl[0xc4 / 4])(dev, localDesc);
}

// Retail: 0x0045a390 | PDB: 0x0045b9b0 (699 B)
void LIGHT_CalcShadowPositions()
{
    reinterpret_cast<void (*)(uint32_t)>(0x00465f30)(GlobalU32(kShadowBankIdAddr));

    uint8_t* inst = static_cast<uint8_t*>(GlobalPtr(kInstanceListHeadAddr));
    while (inst != nullptr) {
        const uint32_t flags  = *reinterpret_cast<uint32_t*>(inst + 0xa4);
        const uint32_t flags2 = *reinterpret_cast<uint32_t*>(inst + 0xa8);
        if ((flags & 0x20u) == 0) {
            if ((flags & 0x10000000u) != 0 && (flags2 & 0x00010000u) == 0) {
                reinterpret_cast<void (*)(void*)>(0x00466d80)(inst);
            }

            if ((inst[0xac] & 0x08u) != 0 &&
                (flags & 0x0200u) != 0 &&
                (flags & 0x0800u) == 0 &&
                (flags2 & 0x00110000u) == 0) {
                inst[0xd2] = 0;
                if ((flags & 0x08000000u) == 0) {
                    alignas(16) struct ShadowRay {
                        uint8_t pad00[0x18];
                        void*   hitPoly;    // +0x18
                        int     hitType;    // +0x1c
                        uint8_t pad20[0x10];
                        float   start[4];   // +0x30
                        float   end[4];     // +0x40
                        uint32_t collideFlags; // +0x50
                        void*   ignoreInst; // +0x54
                    } ray;
                    std::memcpy(ray.start, inst + 0x10, 16);
                    std::memcpy(ray.end, inst + 0x10, 16);
                    ray.start[2]     += 32.0f;
                    ray.end[2]       -= 960.0f;
                    ray.collideFlags  = 0x37;
                    ray.ignoreInst    = inst;
                    reinterpret_cast<void (*)(uint32_t, void*, int)>(0x00556060)(0x052c11a3u, &ray, 0);
                    if (ray.hitType == 3) {
                        std::memcpy(inst + 0x60, ray.end, 16);
                        if ((static_cast<uint8_t*>(ray.hitPoly)[8] & 1u) != 0) {
                            inst[0xd2] = 1;
                        }
                    }
                }
            } else {
                if (inst == GlobalPtr(kGtPlayerInstanceAddr) && (flags & 0x08000000u) == 0) {
                    *reinterpret_cast<uint32_t*>(inst + 0xa4) = flags | 0x08000000u;
                    alignas(16) struct PlayerShadowRay {
                        uint8_t pad00[0x18];
                        void*   hitPoly;    // +0x18
                        int     hitType;    // +0x1c
                        uint8_t pad20[0x08];
                        uint32_t field28;   // +0x28
                        uint8_t pad2c[0x04];
                        float   start[4];   // +0x30
                        float   end[4];     // +0x40
                        uint32_t collideFlags; // +0x50
                        uint32_t extra54;   // +0x54
                        uint32_t hitUnit;   // +0x58
                        uint32_t field5c;   // +0x5c
                        uint32_t field60;   // +0x60
                    } ray;
                    const uint8_t* mat = *reinterpret_cast<const uint8_t* const*>(inst + 0x80);
                    std::memcpy(ray.start, mat + 0x70, 16);
                    std::memcpy(ray.end, ray.start, 16);
                    ray.end[2]       -= 960.0f;
                    ray.collideFlags  = 0x201;
                    ray.field28       = 0;
                    ray.field5c       = 0;
                    ray.field60       = 0;
                    reinterpret_cast<void (*)(uint32_t, void*, int)>(0x00556060)(3u, &ray, 0);
                    if (ray.hitType == 3) {
                        std::memcpy(inst + 0x60, ray.end, 16);
                        *reinterpret_cast<void**>(inst + 0x1fc)    = ray.hitPoly;
                        *reinterpret_cast<void**>(inst + 0x1e8)    = ray.hitPoly;
                        *reinterpret_cast<uint32_t*>(inst + 0x200) = ray.hitUnit;
                    } else {
                        *reinterpret_cast<void**>(inst + 0x1fc) = nullptr;
                        *reinterpret_cast<void**>(inst + 0x1e8) = nullptr;
                    }
                }

                if ((*reinterpret_cast<uint32_t*>(inst + 0xa4) & 0x08000000u) != 0) {
                    uint8_t* poly = *reinterpret_cast<uint8_t**>(inst + 0x1e8);
                    if (poly != nullptr && (poly[8] & 1u) != 0) {
                        inst[0xd2] = 1;
                    } else {
                        inst[0xd2] = 0;
                    }
                } else {
                    *reinterpret_cast<void**>(inst + 0x1e8) = nullptr;
                    inst[0xd2]                              = 0;
                }
            }

            *reinterpret_cast<uint32_t*>(inst + 0xa4) &= ~0x08000000u;
        }
        inst = *reinterpret_cast<uint8_t**>(inst + 0x08);
    }
}

// Retail: 0x0045a650 | PDB: 0x0045bc70 (451 B)
void LIGHT_UpdateDynamicLightPositions()
{
    GlobalI32(kNumActiveDynLightsAddr) = 0;
    LightInstance* lights              = DynLights();
    const int      frameMs             = GlobalI32(kFrameMsAddr);

    for (int i = 0; i < kMaxDynamicLights; ++i) {
        LightInstance& l = lights[i];
        if (l.lightInstance == nullptr) {
            continue;
        }
        ++GlobalI32(kNumActiveDynLightsAddr);

        uint8_t* instBytes = reinterpret_cast<uint8_t*>(l.lightInstance);
        if (l.segment != -127) {
            if (l.segment >= 0) {
                const uint8_t* mat = *reinterpret_cast<const uint8_t* const*>(instBytes + 0x80) +
                                     static_cast<int>(l.segment) * 0x40;
                l.x = *reinterpret_cast<const float*>(mat + 0x30);
                l.y = *reinterpret_cast<const float*>(mat + 0x34);
                l.z = *reinterpret_cast<const float*>(mat + 0x38);
            } else {
                alignas(16) float markerMat[16];
                reinterpret_cast<void (*)(BaseInstance*, int, float*, int)>(0x00425720)(
                    l.lightInstance, -static_cast<int>(l.segment), markerMat, 0);
                l.x = markerMat[12];
                l.y = markerMat[13];
                l.z = markerMat[14];
            }
        }

        l.px = l.x;
        l.py = l.y;
        l.pz = l.z;
        l.r  = l.mr;
        l.g  = l.mg;
        l.b  = l.mb;

        int fadeNum = 0;
        int fadeDen = 0;
        if (l.diffTime < static_cast<int16_t>(l.fadein)) {
            fadeNum = l.diffTime;
            fadeDen = static_cast<int16_t>(l.fadein);
        } else if (l.lifeTime != -1 && l.lifeTime < static_cast<int16_t>(l.fadeout)) {
            fadeNum = l.lifeTime;
            fadeDen = static_cast<int16_t>(l.fadeout);
        }

        if (fadeDen != 0) {
            float scale = static_cast<float>((fadeNum << 12) / fadeDen) * (1.0f / 4096.0f);
            l.r         = l.mr * scale;
            l.g         = l.mg * scale;
            l.b         = l.mb * scale;
        }

        if ((*reinterpret_cast<uint32_t*>(instBytes + 0xa4) & 0x00400000u) == 0) {
            float fadeAmt = 4096.0f - reinterpret_cast<float (*)(BaseInstance*)>(0x004556c0)(l.lightInstance);
            if (fadeAmt != 4096.0f) {
                float fScale = fadeAmt * (1.0f / 4096.0f);
                l.r *= fScale;
                l.g *= fScale;
                l.b *= fScale;
            }
        }

        if ((*reinterpret_cast<uint32_t*>(instBytes + 0xa4) & 0x0800u) != 0) {
            l.r = 0.0f;
            l.g = 0.0f;
            l.b = 0.0f;
        }

        l.diffTime += frameMs;
        if (l.lifeTime != -1) {
            l.lifeTime -= frameMs;
            if (l.lifeTime <= 0) {
                void* res       = l.pLightResource;
                l.lightInstance = nullptr;
                l.lightID       = 0;
                if (res != nullptr) {
                    void** vtbl = *reinterpret_cast<void***>(res);
                    reinterpret_cast<void (__thiscall*)(void*)>(vtbl[0x08 / 4])(res);
                }
                l.pLightResource = nullptr;
            }
        }
    }
}

// Retail: 0x0045a820 | PDB: 0x0045be40 (477 B)
LightInstance* LIGHT_CreateDynamicLight(
    BaseInstance* inst, int segment, int r, int g, int b,
    int radius, int priority, int lifeTime,
    uint8_t activeFlag, uint8_t castShadow, int checkPlayerDist)
{
    LightInstance* lights   = DynLights();
    LightInstance* chosen   = nullptr;
    int            slotIdx  = 0;
    bool           found    = false;

    for (int i = 0; i < kMaxDynamicLights; ++i) {
        if (lights[i].lightInstance == nullptr) {
            slotIdx = i;
            chosen  = &lights[i];
            found   = true;
            break;
        }
    }

    if (!found) {
        for (int i = 0; i < kMaxDynamicLights; ++i) {
            if (lights[i].Priority > priority) {
                chosen = &lights[i];
                found  = true;
                break;
            }
            if (lights[i].Priority == priority) {
                chosen = &lights[i];
                found  = true;
            }
        }
    }

    int rad = (radius < 1) ? 1 : radius;
    if (!found) {
        return nullptr;
    }

    chosen->Priority      = static_cast<int8_t>(priority);
    chosen->radius        = static_cast<float>(rad);
    chosen->cRadius       = static_cast<float>(rad);
    chosen->lifeTime      = lifeTime;
    chosen->castShadow    = static_cast<int8_t>(castShadow);
    chosen->mr            = static_cast<float>(r);
    chosen->mg            = static_cast<float>(g);
    chosen->mb            = static_cast<float>(b);
    chosen->lightID       = GlobalU32(kCurrentLightIDAddr)++;
    chosen->lightInstance = inst;
    chosen->segment       = static_cast<int16_t>(segment);
    chosen->diffTime      = 0;
    chosen->fadein        = 0;
    chosen->fadeout       = 0;
    chosen->group_id      = 0;
    chosen->falloffAngle  = 0;
    chosen->hotspotAngle  = 0;

    uint8_t* instBytes = reinterpret_cast<uint8_t*>(inst);
    if (segment == -127) {
        chosen->x = *reinterpret_cast<float*>(instBytes + 0x10);
        chosen->y = *reinterpret_cast<float*>(instBytes + 0x14);
        chosen->z = *reinterpret_cast<float*>(instBytes + 0x18);
    } else if (static_cast<int16_t>(segment) >= 0) {
        const uint8_t* mat = *reinterpret_cast<const uint8_t* const*>(instBytes + 0x80) +
                             static_cast<int16_t>(segment) * 0x40;
        chosen->x = *reinterpret_cast<const float*>(mat + 0x30);
        chosen->y = *reinterpret_cast<const float*>(mat + 0x34);
        chosen->z = *reinterpret_cast<const float*>(mat + 0x38);
    } else {
        alignas(16) float markerMat[16];
        reinterpret_cast<void (*)(BaseInstance*, int, float*, int)>(0x00425720)(
            inst, -static_cast<int16_t>(segment), markerMat, 0);
        chosen->x = markerMat[12];
        chosen->y = markerMat[13];
        chosen->z = markerMat[14];
    }

    DynLightActive()[slotIdx] = activeFlag;
    if (checkPlayerDist != 0) {
        const uint8_t* player = static_cast<const uint8_t*>(GlobalPtr(kGtPlayerInstanceAddr));
        float          dx     = chosen->x - *reinterpret_cast<const float*>(player + 0x10);
        float          dy     = chosen->y - *reinterpret_cast<const float*>(player + 0x14);
        float          dz     = chosen->z - *reinterpret_cast<const float*>(player + 0x18);
        if (std::sqrt(dx * dx + dy * dy + dz * dz) <= chosen->radius) {
            DynLightActive()[slotIdx] = 0;
        }
    }

    return chosen;
}

// Retail: 0x0045aa00 | PDB: 0x0045c020 (44 B)
void LIGHT_KillDynamicLightWithID(uint32_t lightID)
{
    LightInstance* lights = DynLights();
    for (int i = 0; i < kMaxDynamicLights; ++i) {
        if (lights[i].lightID == lightID) {
            void* res               = lights[i].pLightResource;
            lights[i].lightInstance = nullptr;
            lights[i].lightID       = 0;
            if (res != nullptr) {
                void** vtbl = *reinterpret_cast<void***>(res);
                reinterpret_cast<void (__thiscall*)(void*)>(vtbl[0x08 / 4])(res);
            }
            lights[i].pLightResource = nullptr;
            return;
        }
    }
}

// Retail: 0x0045aa50 | PDB: 0x0045c050 (181 B)
void LIGHT_KillAllDynamicLightsWithGroup(BaseInstance* inst, int groupID)
{
    LightInstance* lights = DynLights();
    for (int i = 0; i < kMaxDynamicLights; ++i) {
        if (lights[i].lightInstance != inst) {
            continue;
        }
        if (groupID != -1 && static_cast<int16_t>(lights[i].group_id) != groupID) {
            continue;
        }
        void* res               = lights[i].pLightResource;
        lights[i].lightInstance = nullptr;
        lights[i].lightID       = 0;
        if (res != nullptr) {
            void** vtbl = *reinterpret_cast<void***>(res);
            reinterpret_cast<void (__thiscall*)(void*)>(vtbl[0x08 / 4])(res);
        }
        lights[i].pLightResource = nullptr;
    }
}

// Retail: 0x0045aaa0 | PDB: 0x0045c110 (113 B)
void LIGHT_KillAllDynamicLights(BaseInstance* inst)
{
    LIGHT_KillAllDynamicLightsWithGroup(inst, -1);
}

// Retail: 0x0045aab0 | PDB: 0x0045c190 (3805 B)
void LIGHT_IrradianceLightSetup(
    const float* pos, float* outMatrices, float* outAmbient,
    int isPlayer, int mode, int streamUnitID)
{
    int   lightCount  = 0;
    float totalWeight = 0.0f;
    float ambR        = 0.0f;
    float ambG        = 0.0f;
    float ambB        = 0.0f;
    int   useTint     = isPlayer;

    if (useTint != 0 && (GlobalU8(kPlayerAmbientFlagsAddr) & 0xf0u) == 0) {
        useTint = 0;
    }

    float sh[9][4];
    std::memset(sh, 0, sizeof(sh));

    if (mode != 2) {
        for (uintptr_t cur = kStreamUnitLevelsAddr; cur < kStreamUnitEndAddr; cur += 0x5c) {
            if (*reinterpret_cast<const uint8_t*>(cur - 4) != 2) {
                continue;
            }
            const int      unitId     = *reinterpret_cast<const int32_t*>(cur - 8);
            const uint8_t* levelBytes = *reinterpret_cast<const uint8_t* const*>(cur);

            if (unitId == streamUnitID && levelBytes != nullptr) {
                const uint8_t* ambData = *reinterpret_cast<const uint8_t* const*>(levelBytes + 0xfc);
                if (ambData != nullptr) {
                    if (mode == 1 || isPlayer != 0) {
                        ambR = static_cast<float>(ambData[0x16]) * (1.0f / 256.0f);
                        ambG = static_cast<float>(ambData[0x17]) * (1.0f / 256.0f);
                        ambB = static_cast<float>(ambData[0x18]) * (1.0f / 256.0f);
                    } else {
                        ambR = static_cast<float>(ambData[0x19]) * (1.0f / 256.0f);
                        ambG = static_cast<float>(ambData[0x1a]) * (1.0f / 256.0f);
                        ambB = static_cast<float>(ambData[0x1b]) * (1.0f / 256.0f);
                    }
                }
            }

            if (useTint != 0 && levelBytes != nullptr) {
                const uint8_t* ambData = *reinterpret_cast<const uint8_t* const*>(levelBytes + 0xfc);
                if (ambData != nullptr) {
                    float* tint = AmbientTint();
                    tint[0]     = static_cast<float>(ambData[0x50]) * (1.0f / 128.0f);
                    tint[1]     = static_cast<float>(ambData[0x51]) * (1.0f / 128.0f);
                    tint[2]     = static_cast<float>(ambData[0x52]) * (1.0f / 128.0f);
                }
            }

            if (levelBytes == nullptr || *reinterpret_cast<const int32_t*>(levelBytes + 0xd4) == 0) {
                continue;
            }

            const LevelLight* levelLights = *reinterpret_cast<const LevelLight* const*>(levelBytes + 0xd8);
            float             lx          = pos[0];
            float             ly          = pos[1];
            float             lz          = pos[2];

            const uint8_t* terrain = *reinterpret_cast<const uint8_t* const*>(levelBytes + 0x00);
            const float*   offset  = *reinterpret_cast<const float* const*>(terrain + 0x1c);
            lightCount             = 1;
            if (offset != nullptr) {
                lx -= offset[0];
                ly -= offset[1];
                lz -= offset[2];
            }

            const int gx = static_cast<int>(lx) + 0x10000;
            const int gy = static_cast<int>(ly) + 0x10000;
            if (gx < 0 || gx >= 0x20000 || gy < 0 || gy >= 0x20000) {
                continue;
            }

            const uint16_t* const* grid = *reinterpret_cast<const uint16_t* const* const*>(levelBytes + 0xdc);
            const uint16_t*        cell = grid[((gy / 4096) << 5) + (gx / 4096)];
            if (cell == nullptr) {
                continue;
            }

            while (*cell != 0xffffu) {
                uint16_t idx = *cell++;
                if ((idx & 0x8000u) != 0) {
                    continue;
                }
                const LevelLight& ll = levelLights[idx];
                if ((ll.flags & 0x20u) != 0 || (ll.flags & 0x08u) == 0) {
                    continue;
                }
                if (ll.r == 0 && ll.g == 0 && ll.b == 0) {
                    continue;
                }

                float dx = static_cast<float>(ll.x) - lx;
                float dy = static_cast<float>(ll.y) - ly;
                float dz = static_cast<float>(ll.z) - lz;
                float r  = static_cast<float>(ll.radius);
                if (MATH3D_SquareLengthCheckf_Retail(dx, dy, dz, r) > 0.0f) {
                    continue;
                }

                float w = updatecoeffs(dx, dy, dz, r, 1.0f, useTint, &ll, sh);
                if (w != 0.0f) {
                    totalWeight += w;
                    if ((ll.flags & 7u) == 0) {
                        updatecoeffs(-dx, -dy, -dz, r, 0.4f, useTint, &ll, sh);
                        updatecoeffs(dx, dy, dz, r, 0.4f, useTint, &ll, sh);
                    }
                }
            }
        }
    } else {
        lightCount = 1;
        ambR       = 1.0f;
        ambG       = 1.0f;
        ambB       = 1.0f;
    }

    int activeDyn = GlobalI32(kNumActiveDynLightsAddr);
    if (activeDyn != 0) {
        LightInstance* dyn = DynLights();
        LevelLight     tmp;
        std::memset(&tmp, 0, sizeof(tmp));
        tmp.intensity = 0x1000;

        for (int i = 0; i < kMaxDynamicLights && activeDyn > 0; ++i) {
            const LightInstance& dl = dyn[i];
            if (dl.lightInstance == nullptr) {
                continue;
            }
            float dx = dl.px - pos[0];
            float dy = dl.py - pos[1];
            float dz = dl.pz - pos[2];
            float r  = dl.cRadius;
            if (dx * dx + dy * dy + dz * dz <= r * r) {
                if (dl.falloffAngle == 0) {
                    tmp.flags = 0;
                } else {
                    tmp.flags    = 1;
                    tmp.outerCos = static_cast<int16_t>(dl.falloffAngle);
                    tmp.innerCos = static_cast<int16_t>(dl.hotspotAngle);
                    tmp.dirX     = static_cast<int16_t>(dl.nx);
                    tmp.dirY     = static_cast<int16_t>(dl.ny);
                    tmp.dirZ     = static_cast<int16_t>(dl.nz);
                }
                tmp.r = static_cast<uint8_t>((dl.r > 255.0f) ? 255 : static_cast<int>(dl.r));
                tmp.g = static_cast<uint8_t>((dl.g > 255.0f) ? 255 : static_cast<int>(dl.g));
                tmp.b = static_cast<uint8_t>((dl.b > 255.0f) ? 255 : static_cast<int>(dl.b));

                float w = updatecoeffs(dx, dy, dz, r, 1.0f, 0, &tmp, sh);
                if (w != 0.0f) {
                    if (w > 0.5f) {
                        w = 0.5f;
                    }
                    totalWeight += w;
                }
                ++lightCount;
            }
            --activeDyn;
        }
    }

    const uint8_t* fillRig = nullptr;
    if (isPlayer != 0) {
        const uint8_t* globalInfo = static_cast<const uint8_t*>(GlobalPtr(kGlobalInfoPtrAddr));
        fillRig                   = *reinterpret_cast<const uint8_t* const*>(globalInfo + 0x60);
    } else if (GlobalPtr(kOverrideFillRigAddr) != nullptr) {
        fillRig = static_cast<const uint8_t*>(GlobalPtr(kOverrideFillRigAddr));
    }

    if (mode != 2) {
        ambR *= totalWeight;
        ambG *= totalWeight;
        ambB *= totalWeight;
    }

    if (fillRig != nullptr) {
        alignas(16) float rotMat[16];
        reinterpret_cast<void (__thiscall*)(float*)>(0x00403050)(rotMat);
        float angle = GlobalF32(kFillLightAngleAddr);
        reinterpret_cast<void (__thiscall*)(float*, float, float)>(0x005dda20)(
            rotMat, std::sin(angle), std::cos(angle));

        float clampedW = totalWeight;
        if (clampedW < 0.0f) clampedW = 0.0f;
        else if (clampedW > 1.0f) clampedW = 1.0f;
        float blend = std::fabs(clampedW - 0.5f) * 2.0f;
        float rigW  = blend * (*reinterpret_cast<const float*>(fillRig + 0x00)) +
                      (1.0f - blend) * (*reinterpret_cast<const float*>(fillRig + 0x04));

        const uint32_t         rigCount = *reinterpret_cast<const uint32_t*>(fillRig + 0x08);
        const uint8_t* const*  rigList  = reinterpret_cast<const uint8_t* const*>(fillRig + 0x0c);
        LevelLight             tmp;
        std::memset(&tmp, 0, sizeof(tmp));

        for (uint32_t i = 0; i < rigCount; ++i) {
            const uint8_t* fl = rigList[i];
            float          r  = static_cast<float>(*reinterpret_cast<const int32_t*>(fl + 0x0c));
            tmp.intensity     = static_cast<int16_t>((*reinterpret_cast<const float*>(fl + 0x14)) * 4096.0f);

            alignas(16) float dirIn[4] = {
                static_cast<float>(*reinterpret_cast<const int32_t*>(fl + 0x00)),
                static_cast<float>(*reinterpret_cast<const int32_t*>(fl + 0x04)),
                static_cast<float>(*reinterpret_cast<const int32_t*>(fl + 0x08)),
                0.0f};
            alignas(16) float dirOut[4];
            reinterpret_cast<float* (*)(float*, const float*, const float*)>(0x005dd7d0)(
                dirOut, rotMat, dirIn);

            if (dirOut[0] * dirOut[0] + dirOut[1] * dirOut[1] + dirOut[2] * dirOut[2] <= r * r) {
                tmp.r     = fl[0x10];
                tmp.g     = fl[0x11];
                tmp.b     = fl[0x12];
                tmp.flags = 0;
                updatecoeffs(dirOut[0], dirOut[1], dirOut[2], r, rigW, 0, &tmp, sh);
                ++lightCount;
            }
        }
    }

    float* ir = IRCoeffs();
    if (lightCount != 0 && GlobalI32(kUseDefaultSHFlagAddr) == 0) {
        for (int b = 0; b < 9; ++b) {
            ir[b]      = sh[b][0]; // R
            ir[9 + b]  = sh[b][1]; // G
            ir[18 + b] = sh[b][2]; // B
        }
    } else {
        // Default fallback SH coefficients (retail 0x0045b5da..0x0045b6e5)
        static const float kDefaultIR[27] = {
            /* R */  0.38f,  0.29f,  0.04f, -0.10f, -0.06f,  0.01f, -0.09f, -0.06f,  0.02f,
            /* G */  0.43f,  0.36f,  0.03f, -0.10f, -0.06f, -0.01f, -0.13f, -0.05f,  0.00f,
            /* B */  0.45f,  0.41f,  0.01f, -0.09f, -0.04f, -0.05f, -0.15f, -0.04f, -0.05f,
        };
        std::memcpy(ir, kDefaultIR, sizeof(kDefaultIR));
    }

    constexpr float kC1 =  0.4290429949760437f; // 0x00f00180
    constexpr float kN1 = -0.4290429949760437f; // 0x00f00178
    constexpr float kC2 =  1.0233279466629028f; // 0x00f0017c (2 * 0.511664)
    constexpr float kC3 =  0.7431250214576721f; // 0x00f00174
    constexpr float kC4 =  0.886227011680603f;  // 0x00f00170
    constexpr float kC5 =  0.24770799279212952f; // 0x00f0016c

    // Pack 3 irradiance 4x4 matrices (column-major RGB slices at +0x00, +0x40, +0x80)
    for (int ch = 0; ch < 3; ++ch) {
        const float* c = ir + ch * 9;
        // Matrix 0 (X row)
        outMatrices[0x00 / 4 + ch] = c[8] * kC1;
        outMatrices[0x10 / 4 + ch] = c[7] * kC1;
        outMatrices[0x20 / 4 + ch] = c[4] * kC1;
        outMatrices[0x30 / 4 + ch] = c[3] * kC2;

        // Matrix 1 (Y row)
        outMatrices[0x40 / 4 + ch] = c[7] * kC1;
        outMatrices[0x50 / 4 + ch] = c[6] * kC3;
        outMatrices[0x60 / 4 + ch] = c[5] * kC1;
        outMatrices[0x70 / 4 + ch] = c[2] * kC2;

        // Matrix 2 (Z row)
        outMatrices[0x80 / 4 + ch] = c[4] * kC1;
        outMatrices[0x90 / 4 + ch] = c[5] * kC1;
        outMatrices[0xa0 / 4 + ch] = c[8] * kN1;
        outMatrices[0xb0 / 4 + ch] = c[1] * kC2;
    }

    outMatrices[0x0c / 4] = 0.0f;
    outMatrices[0x1c / 4] = 0.0f;
    outMatrices[0x2c / 4] = 0.0f;
    outMatrices[0x3c / 4] = 0.0f;
    outMatrices[0x4c / 4] = 0.0f;
    outMatrices[0x5c / 4] = 0.0f;
    outMatrices[0x6c / 4] = 0.0f;
    outMatrices[0x7c / 4] = 0.0f;
    outMatrices[0x8c / 4] = 0.0f;
    outMatrices[0x9c / 4] = 0.0f;
    outMatrices[0xac / 4] = 0.0f;
    outMatrices[0xbc / 4] = 0.0f;

    outAmbient[0] = (ir[0] * kC4 - ir[6] * kC5) + ambR;
    outAmbient[1] = (ir[9] * kC4 - ir[15] * kC5) + ambG;
    outAmbient[2] = (ir[18] * kC4 - ir[24] * kC5) + ambB;
    outAmbient[3] = 1.0f;
}
