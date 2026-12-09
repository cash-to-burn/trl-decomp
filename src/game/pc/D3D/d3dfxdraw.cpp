#include "game/pc/D3D/d3dfxdraw.h"

#include "game/fx.h"
#include "game/pc/transform.h"

#include <cmath>
#include <cstring>

namespace {

static inline cdc::Matrix MulMatrix(const cdc::Matrix& a, const cdc::Matrix& b)
{
    cdc::Matrix out;
    const float* ma = &a.col0.x;
    const float* mb = &b.col0.x;
    float* mo = &out.col0.x;
    for (int col = 0; col < 4; ++col) {
        const float bx = mb[col * 4 + 0];
        const float by = mb[col * 4 + 1];
        const float bz = mb[col * 4 + 2];
        const float bw = mb[col * 4 + 3];
        mo[col * 4 + 0] = ma[0] * bx + ma[4] * by + ma[8]  * bz + ma[12] * bw;
        mo[col * 4 + 1] = ma[1] * bx + ma[5] * by + ma[9]  * bz + ma[13] * bw;
        mo[col * 4 + 2] = ma[2] * bx + ma[6] * by + ma[10] * bz + ma[14] * bw;
        mo[col * 4 + 3] = ma[3] * bx + ma[7] * by + ma[11] * bz + ma[15] * bw;
    }
    return out;
}

static inline cdc::Vector MulMatrixPoint4(const cdc::Matrix& m, const cdc::Vector& p)
{
    cdc::Vector out;
    out.x = m.col0.x * p.x + m.col1.x * p.y + m.col2.x * p.z + m.col3.x;
    out.y = m.col0.y * p.x + m.col1.y * p.y + m.col2.y * p.z + m.col3.y;
    out.z = m.col0.z * p.x + m.col1.z * p.y + m.col2.z * p.z + m.col3.z;
    out.w = m.col0.w * p.x + m.col1.w * p.y + m.col2.w * p.z + m.col3.w;
    return out;
}

static inline uint32_t MapBlendMode(uint8_t modeBits)
{
    switch (modeBits & 7u) {
    case 0u: return 1u;
    case 1u: return 2u;
    case 2u: return 1u;
    case 3u: return 0u;
    case 4u: return 3u;
    case 5u: return 4u;
    default: return 0u;
    }
}

#ifdef TRL_USE_RETAIL_GLOBALS
static inline float& g_projectionDistance() { return *reinterpret_cast<float*>(0x00f11c4cu); }
static inline float g_predatorScaleX() { return *reinterpret_cast<const float*>(0x0100242cu); }
static inline float g_predatorScaleY() { return *reinterpret_cast<const float*>(0x01002430u); }
static inline const uint8_t* g_waterReflectInfo() { return *reinterpret_cast<const uint8_t* const*>(0x010e52bcu); }
static inline cdc::Matrix& g_cameraWCTransform() { return *reinterpret_cast<cdc::Matrix*>(0x010fc6c0u); }
static inline const cdc::Matrix& g_cameraFrustumA() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc5c0u); }
static inline const cdc::Matrix& g_cameraFrustumB() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc600u); }
static inline float g_cameraFarPlane() { return *reinterpret_cast<const float*>(0x010fc850u); }
static inline int g_drawMode() { return *reinterpret_cast<const int*>(0x01075ae8u); }
static inline int g_isNextGen() { return *reinterpret_cast<const int*>(0x01002428u); }
static inline cdc::Vector* g_fxRegList() { return reinterpret_cast<cdc::Vector*>(0x00f405d0u); }
static inline uint32_t& g_fxRegListInit() { return *reinterpret_cast<uint32_t*>(0x00f406a0u); }
static inline void* g_sceneManager() { return *reinterpret_cast<void* const*>(0x011407d0u); }

static inline void Call_DRAW_DrawQuads(uint32_t flags, int tpage, DRAWVERTEX* verts, int count)
{
    reinterpret_cast<void (*)(uint32_t, int, DRAWVERTEX*, int)>(0x00405e30u)(flags, tpage, verts, count);
}
static inline void Call_DRAW_DrawQuads2D(uint32_t flags, int tpage, DRAWVERTEX* verts, int count)
{
    reinterpret_cast<void (*)(uint32_t, int, DRAWVERTEX*, int)>(0x00406ae0u)(flags, tpage, verts, count);
}
static inline void Call_DRAW_DrawQuads2DForceSort(uint32_t flags, int tpage, DRAWVERTEX* verts, int count, float sortZ)
{
    reinterpret_cast<void (*)(uint32_t, int, DRAWVERTEX*, int, float)>(0x00406230u)(flags, tpage, verts, count, sortZ);
}
static inline void Call_DRAW_DrawTransSprite2D(
    float x, float y, float sx, float sy, float z, int tpage, uint32_t color, int flip, uint32_t flags, float sortZ)
{
    reinterpret_cast<void (*)(float, float, float, float, float, int, uint32_t, int, uint32_t, float)>(0x00406990u)(
        x, y, sx, sy, z, tpage, color, flip, flags, sortZ);
}
static inline void Call_DRAW_DrawTransSprite2DNoZbuffer(
    float x, float y, float sx, float sy, float z, int tpage, uint32_t color, int flip, uint32_t flags, float sortZ)
{
    reinterpret_cast<void (*)(float, float, float, float, float, int, uint32_t, int, uint32_t, float)>(0x00406ac0u)(
        x, y, sx, sy, z, tpage, color, flip, flags, sortZ);
}
static inline uint32_t Call_FX_LoadAverageColI(uint32_t c0, uint32_t c1)
{
    return reinterpret_cast<uint32_t (*)(uint32_t, uint32_t)>(0x004357a0u)(c0, c1);
}
static inline void Call_LIGHT_IrradianceLightSetup(
    const cdc::Vector3* pos, cdc::Vector* regList, cdc::Vector* ambient, int a, int b, int c)
{
    reinterpret_cast<void (*)(const cdc::Vector3*, cdc::Vector*, cdc::Vector*, int, int, int)>(0x0045aab0u)(
        pos, regList, ambient, a, b, c);
}
static inline void Call_InstanceDraw(
    void* model, cdc::Vector* regList, cdc::Matrix* viewMat, cdc::Matrix* worldMat,
    uint32_t hideMask, float alpha, int a, void* b, void* c, float d, void* e)
{
    reinterpret_cast<void (*)(void*, cdc::Vector*, cdc::Matrix*, cdc::Matrix*, uint32_t, float, int, void*, void*, float, void*)>(
        0x00408900u)(model, regList, viewMat, worldMat, hideMask, alpha, a, b, c, d, e);
}
static inline void Call_BuildMatrixFromEuler(cdc::Matrix* mat, const cdc::Vector3* euler)
{
    reinterpret_cast<void (__thiscall*)(cdc::Matrix*, const cdc::Vector3*)>(0x005decb0u)(mat, euler);
}
static inline void* Call_OperatorNew(uint32_t size)
{
    return reinterpret_cast<void* (*)(uint32_t)>(0x0040eea0u)(size);
}
static inline void* Call_ConstructModelDrawable(void* mem, void* model, uint32_t hideMask)
{
    return reinterpret_cast<void* (__thiscall*)(void*, void*, uint32_t)>(0x005c1870u)(mem, model, hideMask);
}
static inline void Call_SceneLayer_AddTempEntity(void* entity)
{
    reinterpret_cast<void (*)(void*)>(0x005c3c90u)(entity);
}
#else
static float s_projectionDistance = 512.0f;
static cdc::Matrix s_cameraWCTransform;
static cdc::Matrix s_cameraFrustumA;
static cdc::Matrix s_cameraFrustumB;
static cdc::Vector s_fxRegList[13];
static uint32_t s_fxRegListInit = 0;

static inline float& g_projectionDistance() { return s_projectionDistance; }
static inline float g_predatorScaleX() { return 1.0f; }
static inline float g_predatorScaleY() { return 1.0f; }
static inline const uint8_t* g_waterReflectInfo() { return nullptr; }
static inline cdc::Matrix& g_cameraWCTransform() { return s_cameraWCTransform; }
static inline const cdc::Matrix& g_cameraFrustumA() { return s_cameraFrustumA; }
static inline const cdc::Matrix& g_cameraFrustumB() { return s_cameraFrustumB; }
static inline float g_cameraFarPlane() { return 100000.0f; }
static inline int g_drawMode() { return 0; }
static inline int g_isNextGen() { return 0; }
static inline cdc::Vector* g_fxRegList() { return s_fxRegList; }
static inline uint32_t& g_fxRegListInit() { return s_fxRegListInit; }
static inline void* g_sceneManager() { return nullptr; }

static inline void Call_DRAW_DrawQuads(uint32_t, int, DRAWVERTEX*, int) {}
static inline void Call_DRAW_DrawQuads2D(uint32_t, int, DRAWVERTEX*, int) {}
static inline void Call_DRAW_DrawQuads2DForceSort(uint32_t, int, DRAWVERTEX*, int, float) {}
static inline void Call_DRAW_DrawTransSprite2D(float, float, float, float, float, int, uint32_t, int, uint32_t, float) {}
static inline void Call_DRAW_DrawTransSprite2DNoZbuffer(float, float, float, float, float, int, uint32_t, int, uint32_t, float) {}
static inline uint32_t Call_FX_LoadAverageColI(uint32_t c0, uint32_t c1) { return ((c0 & 0xfefefefeu) >> 1) + ((c1 & 0xfefefefeu) >> 1); }
static inline void Call_LIGHT_IrradianceLightSetup(const cdc::Vector3*, cdc::Vector*, cdc::Vector*, int, int, int) {}
static inline void Call_InstanceDraw(void*, cdc::Vector*, cdc::Matrix*, cdc::Matrix*, uint32_t, float, int, void*, void*, float, void*) {}
static inline void Call_BuildMatrixFromEuler(cdc::Matrix* mat, const cdc::Vector3*) { mat->Identity(); }
static inline void* Call_OperatorNew(uint32_t) { return nullptr; }
static inline void* Call_ConstructModelDrawable(void*, void*, uint32_t) { return nullptr; }
static inline void Call_SceneLayer_AddTempEntity(void*) {}
#endif

// Retail: 0x00406bd0 | PDB: 0x004073b0 (PredatorUVConvertXY)
static void PredatorUVConvertXY(DRAWVERTEX* v, float offsetX, float offsetY)
{
    const float sx = g_predatorScaleX();
    const float sy = g_predatorScaleY();
    float u = (v->x * 0.5f + offsetX * (1.0f / 512.0f) + 0.5f) * sx;
    float vv = (v->y * 0.5f + offsetY * (1.0f / 512.0f) + 0.5f) * sy;
    if (u > sx) { u = sx; }
    if (vv > sy) { vv = sy; }
    v->u = u;
    v->v = vv;
}

// Retail: 0x00406c50 | PDB: 0x00407430 (PredatorUVConvert)
static void PredatorUVConvert(DRAWVERTEX* v, int offset)
{
    if (v->z <= 0.0f) {
        v->z -= 1.0f;
    }
    const float proj = (1.0f / v->z) * g_projectionDistance();
    const float offF = static_cast<float>(offset);
    const float sx = g_predatorScaleX();
    const float sy = g_predatorScaleY();

    float u = ((proj * v->x + offF) * (1.0f / 512.0f) + 0.5f) * sx;
    float vv = ((proj * v->y + offF) * (1.0f / 448.0f) + 0.5f) * sy;
    if (u > sx) { u = sx; }
    if (vv > sy) { vv = sy; }
    v->u = u;
    v->v = vv;
}

} // namespace

// Retail: 0x00406b90 | PDB: 0x00407370
void FXDRAW_InitSun()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    *reinterpret_cast<uint32_t*>(0x00f405acu) = 0u;
    *reinterpret_cast<uint32_t*>(0x00f405b0u) = 0u;
    *reinterpret_cast<uint32_t*>(0x00f405b4u) = 0u;
    *reinterpret_cast<uint16_t*>(0x00f405b8u) = 0u;
    *reinterpret_cast<uint16_t*>(0x00f405bcu) = 0u;
    *reinterpret_cast<uint32_t*>(0x01075ae0u) = 0u;
#endif
}

// Retail: 0x004dee60 | PDB: 0x004702f0
void FXDRAW_DrawSun()
{
}

// Retail: 0x00406d90 | PDB: 0x00407570
void DRAW_FXDrawList(_FXTracker* fxTracker)
{
    const uint8_t* trackerRaw = reinterpret_cast<const uint8_t*>(fxTracker);
    const uint8_t* waterInfo = g_waterReflectInfo();
    float reflectZ = 0.0f;
    if (waterInfo != nullptr && waterInfo[0xd2] != 0) {
        reflectZ = *reinterpret_cast<const float*>(waterInfo + 0x68) * 2.0f;
        if (reflectZ == 0.0f) {
            reflectZ = 0.0001f;
        }
    }

    cdc::Matrix& wcTransform = g_cameraWCTransform();
    int usingCameraMat = 0;

    // Pass 1: 3D Poly / Quad / Ribbon / Line primitives (fxTracker + 0x24)
    uint8_t* prim = *reinterpret_cast<uint8_t* const*>(trackerRaw + 0x24);
    while (prim != nullptr) {
        uint8_t* nextPrim = *reinterpret_cast<uint8_t* const*>(prim + 0x04);
        const uint32_t flags = *reinterpret_cast<const uint32_t*>(prim + 0x08);
        if ((flags & 0x10u) != 0u) {
            prim = nextPrim;
            continue;
        }

        if ((flags & 0x400u) == 0u) {
            uint8_t* matHolder = *reinterpret_cast<uint8_t* const*>(prim + 0x8c);
            *reinterpret_cast<float*>(matHolder + 0x40) = *reinterpret_cast<const float*>(prim + 0x10);
            *reinterpret_cast<float*>(matHolder + 0x44) = *reinterpret_cast<const float*>(prim + 0x14);
            *reinterpret_cast<float*>(matHolder + 0x48) = *reinterpret_cast<const float*>(prim + 0x18);
            *reinterpret_cast<float*>(matHolder + 0x4c) = 1.0f;

            const cdc::Matrix& localMat = *reinterpret_cast<const cdc::Matrix*>(matHolder + 0x10);
            cdc::Matrix combined = MulMatrix(wcTransform, localMat);
            TRANS_SetTransformMatrixf(&combined);
            usingCameraMat = 0;
        } else if (usingCameraMat == 0) {
            TRANS_SetTransformMatrixf(&wcTransform);
            usingCameraMat = 1;
        }

        if ((flags & 0x8000u) != 0u) {
            // 2D screen-space line quad
            DRAWVERTEX verts[4] = {};
            TRANS_TransToDrawVertex2DV4f(&verts[0], reinterpret_cast<const cdc::Vector*>(prim + 0x20));
            verts[3] = verts[0];
            TRANS_TransToDrawVertex2DV4f(&verts[1], reinterpret_cast<const cdc::Vector*>(prim + 0x30));
            verts[2] = verts[1];

            if (verts[0].z > 16.0f && verts[1].z > 16.0f) {
                const uint32_t col = (*reinterpret_cast<const uint32_t*>(prim + 0x3c) & 0x00ffffffu) | 0x10000000u;
                verts[0].color = col;
                verts[1].color = col;
                verts[2].color = col;
                verts[3].color = col;
                verts[2].x += (1.0f / 256.0f);
                verts[2].y += (1.0f / 240.0f);
                verts[3].x -= (1.0f / 256.0f);
                verts[3].y += (1.0f / 240.0f);
                Call_DRAW_DrawQuads2D(1u, 0, verts, 1);
            }
            prim = nextPrim;
            continue;
        }

        DRAWVERTEX verts[4] = {};
        if ((flags & 0x04u) != 0u) {
            float sz = *reinterpret_cast<const float*>(prim + 0x20);
            if ((flags & 0x80u) != 0u) {
                sz *= *reinterpret_cast<const float*>(prim + 0x24);
            }
            float dx, dy;
            if ((flags & 0x10000u) != 0u) {
                const float angle = 0.625f - *reinterpret_cast<const float*>(prim + 0x38);
                dx = std::sin(angle) * sz;
                dy = std::cos(angle) * sz;
            } else {
                dx = sz * 0.7071067690849304f;
                dy = dx;
            }

            const cdc::Vector& center = *reinterpret_cast<const cdc::Vector*>(prim + 0x10);
            cdc::Vector c0 = center, c1 = center, c2 = center, c3 = center;
            c0.x -= dx; c0.y -= dy;
            c1.x -= dy; c1.y += dx;
            c2.x += dy; c2.y -= dx;
            c3.x += dx; c3.y += dy;

            TRANS_TransToDrawVertexV4f(&verts[0], &c3);
            TRANS_TransToDrawVertexV4f(&verts[1], &c2);
            TRANS_TransToDrawVertexV4f(&verts[2], &c1);
            TRANS_TransToDrawVertexV4f(&verts[3], &c0);
        } else {
            TRANS_TransToDrawVertexV4f(&verts[0], reinterpret_cast<const cdc::Vector*>(prim + 0x20));
            TRANS_TransToDrawVertexV4f(&verts[1], reinterpret_cast<const cdc::Vector*>(prim + 0x30));
            TRANS_TransToDrawVertexV4f(&verts[2], reinterpret_cast<const cdc::Vector*>(prim + 0x50));
            TRANS_TransToDrawVertexV4f(&verts[3], reinterpret_cast<const cdc::Vector*>(prim + 0x80));
        }

        verts[0].v = 0.0f;
        verts[1].v = 0.0f;
        verts[2].v = 1.0f;
        verts[3].v = 1.0f;
        if ((flags & 0x40u) != 0u) {
            verts[0].u = 1.0f; verts[1].u = 0.0f; verts[2].u = 1.0f; verts[3].u = 0.0f;
        } else {
            verts[0].u = 0.0f; verts[1].u = 1.0f; verts[2].u = 0.0f; verts[3].u = 1.0f;
        }

        const uint16_t flags2 = *reinterpret_cast<const uint16_t*>(prim + 0x2e);
        int tpage = static_cast<int>(*reinterpret_cast<const int16_t*>(prim + 0x0c));

        if ((flags2 & 0x80u) != 0u) {
            const int predOff = static_cast<int>(*reinterpret_cast<const int8_t*>(prim + 0xb7));
            for (int k = 0; k < 4; ++k) {
                PredatorUVConvert(&verts[k], predOff);
            }
        }

        if ((flags & 0x1000u) != 0u) {
            const uint32_t col0 = *reinterpret_cast<const uint32_t*>(prim + 0x3c);
            const uint32_t avgCol = Call_FX_LoadAverageColI(
                *reinterpret_cast<const uint32_t*>(prim + 0x4c),
                *reinterpret_cast<const uint32_t*>(prim + 0x5c));
            const int fade0 = 0x2000 - static_cast<int>(*reinterpret_cast<const int16_t*>(prim + 0x90));
            const int fade1 = 0x2000 - static_cast<int>(*reinterpret_cast<const int16_t*>(prim + 0x92));
            const uint8_t a0 = static_cast<uint8_t>((fade0 * static_cast<int>(avgCol >> 24)) / 0x2000);
            const uint8_t a1 = static_cast<uint8_t>((fade1 * static_cast<int>(col0 >> 24)) / 0x2000);

            verts[0].color = (avgCol & 0x00ffffffu) | (static_cast<uint32_t>(a0) << 24);
            verts[1].color = verts[0].color;
            verts[2].color = (col0 & 0x00ffffffu) | (static_cast<uint32_t>(a1) << 24);
            verts[3].color = verts[2].color;

            if ((flags2 & 0x80u) == 0u) {
                const float v0 = static_cast<float>(*reinterpret_cast<const int16_t*>(prim + 0x94)) * (1.0f / 8192.0f);
                const float v1 = static_cast<float>(*reinterpret_cast<const int16_t*>(prim + 0x7c)) * (1.0f / 8192.0f);
                verts[0].v = v0; verts[1].v = v0;
                verts[2].v = v1; verts[3].v = v1;
            } else {
                tpage = 0x4ff;
            }
        } else {
            const uint32_t col = *reinterpret_cast<const uint32_t*>(prim + 0x3c);
            verts[0].color = col;
            verts[1].color = col;
            verts[2].color = col;
            verts[3].color = col;
        }

        if ((flags2 & 0x80u) == 0u || (flags & 0x1000u) != 0u) {
            uint32_t drawFlags = MapBlendMode(static_cast<uint8_t>(flags2));
            if ((flags & 0x200u) != 0u && *reinterpret_cast<const int16_t*>(prim + 0xbc) > 20000) {
                drawFlags |= 0x40u;
            }
            Call_DRAW_DrawQuads(drawFlags, tpage, verts, 1);
        }

        prim = nextPrim;
    }

    // Pass 2: 2D Sprite / Particle primitives (fxTracker + 0x2c)
    TRANS_SetTransformMatrixf(&wcTransform);
    bool projOverridden = false;
    float savedProjDist = 0.0f;
    float spriteSizeScale = g_projectionDistance() * (1.0f / 512.0f);
    if (g_drawMode() == 1 || g_drawMode() == 9) {
        TRANS_SetTransformMatrixf(&wcTransform);
        savedProjDist = g_projectionDistance();
        g_projectionDistance() = 512.0f;
        spriteSizeScale = 1.0f;
        projOverridden = true;
    }

    uint8_t* sp = *reinterpret_cast<uint8_t* const*>(trackerRaw + 0x2c);
    while (sp != nullptr) {
        uint8_t* nextSp = *reinterpret_cast<uint8_t* const*>(sp + 0x04);
        const uint32_t flags = *reinterpret_cast<const uint32_t*>(sp + 0x08);
        const uint16_t flags2 = *reinterpret_cast<const uint16_t*>(sp + 0x2e);

        int iterations = 1;
        int trailTotal = 0;
        if (reflectZ != 0.0f && (flags2 & 0x4000u) != 0u) {
            iterations = 2;
        }

        if ((flags & 0x10u) != 0u) {
            sp = nextSp;
            continue;
        }

        cdc::Vector3 pos = *reinterpret_cast<const cdc::Vector3*>(sp + 0x10);
        cdc::Vector3 vel = {};
        cdc::Vector3 acc = {};
        if ((flags & 0x2000u) != 0u) {
            vel = *reinterpret_cast<const cdc::Vector3*>(sp + 0x60);
            acc = *reinterpret_cast<const cdc::Vector3*>(sp + 0x70);
            const float f0 = *reinterpret_cast<const float*>(sp + 0x30);
            const float f1 = *reinterpret_cast<const float*>(sp + 0x34);
            trailTotal = static_cast<int>((f1 < f0) ? f1 : f0);
            iterations = trailTotal;
        }

        uint32_t color = *reinterpret_cast<const uint32_t*>(sp + 0x3c);
        while (iterations > 0) {
            --iterations;
            DRAWVERTEX screenPt = {};

            if ((flags & 0x2000u) != 0u) {
                const uint32_t origCol = *reinterpret_cast<const uint32_t*>(sp + 0x3c);
                const uint32_t a = ((origCol >> 24) * static_cast<uint32_t>(iterations + 1) * 1024u) /
                                   (static_cast<uint32_t>(trailTotal) * 1024u);
                color = (origCol & 0x00ffffffu) | (a << 24);
                pos.x -= vel.x; pos.y -= vel.y; pos.z -= vel.z;
                vel.x -= acc.x; vel.y -= acc.y; vel.z -= acc.z;
                TRANS_TransToDrawVertex2DV4f(&screenPt, reinterpret_cast<const cdc::Vector*>(&pos));
            } else if (iterations != 0) {
                cdc::Vector reflPos;
                reflPos.x = *reinterpret_cast<const float*>(sp + 0x10);
                reflPos.y = *reinterpret_cast<const float*>(sp + 0x14);
                reflPos.z = reflectZ - *reinterpret_cast<const float*>(sp + 0x18);
                reflPos.w = 0.0f;
                if (reflPos.z >= *reinterpret_cast<const float*>(sp + 0x18)) {
                    continue;
                }
                TRANS_TransToDrawVertex2DV4f(&screenPt, &reflPos);
            } else {
                TRANS_TransToDrawVertex2DV4f(&screenPt, reinterpret_cast<const cdc::Vector*>(sp + 0x10));
            }

            if (screenPt.z <= 16.0f || screenPt.z >= g_cameraFarPlane()) {
                continue;
            }

            float sx = (*reinterpret_cast<const float*>(sp + 0x20) / screenPt.z) * 2.0f;
            float sy = sx;
            if (screenPt.x + sx < -1.0f || screenPt.y + sy < -1.0f ||
                screenPt.x - sx >  1.0f || screenPt.y - sy >  1.0f) {
                continue;
            }

            if ((flags & 0x80u) != 0u) {
                const float scale = *reinterpret_cast<const float*>(sp + 0x24);
                if (scale != 1.0f) {
                    sx *= scale * spriteSizeScale;
                    sy *= scale * spriteSizeScale;
                }
            }

            float sortZ = screenPt.z;
            if ((flags & 0x200u) != 0u) {
                sortZ += *reinterpret_cast<const float*>(sp + 0x28) * 0.0625f;
                if (sortZ < 16.0f) {
                    sortZ = 16.0f;
                }
            }

            if (sx < (1.0f / 256.0f)) { sx = (1.0f / 256.0f); }
            if (sy < (1.0f / 256.0f)) { sy = (1.0f / 256.0f); }

            if (iterations != 0 && (flags2 & 0x4000u) != 0u) {
                sortZ += 5000.0f;
            }

            uint32_t drawFlags = MapBlendMode(static_cast<uint8_t>(flags2));
            const int tpage = static_cast<int>(*reinterpret_cast<const int16_t*>(sp + 0x0c));

            if ((flags & 0x10000u) == 0u && (flags2 & 0x80u) == 0u) {
                const int flip = static_cast<int>(flags & 0x40u);
                if ((flags2 & 0x1000u) != 0u) {
                    Call_DRAW_DrawTransSprite2DNoZbuffer(
                        screenPt.x, screenPt.y, sx, sy, screenPt.z, tpage, color, flip, drawFlags | 0x400u, sortZ);
                } else {
                    Call_DRAW_DrawTransSprite2D(
                        screenPt.x, screenPt.y, sx, sy, screenPt.z, tpage, color, flip, drawFlags, sortZ);
                }
            } else {
                DRAWVERTEX q[4] = {};
                for (int k = 0; k < 4; ++k) {
                    q[k].z = screenPt.z;
                    q[k].color = color;
                }

                if ((flags & 0x10000u) != 0u) {
                    const float angle = *reinterpret_cast<const float*>(sp + 0x38) * 6.2831854820251465f;
                    const float ca = std::cos(angle);
                    const float sa = std::sin(angle);
                    const float cxsx = ca * sx;
                    const float sxsx = sa * sx;
                    const float cysy = ca * sy;
                    const float sysy = sa * sy;

                    q[0].x = (cxsx + sysy) * 0.75f + screenPt.x;
                    q[0].y = (sxsx - cysy) + screenPt.y;
                    q[1].x = (-cxsx + sysy) * 0.75f + screenPt.x;
                    q[1].y = (-sxsx - cysy) + screenPt.y;
                    q[2].x = (cxsx - sysy) * 0.75f + screenPt.x;
                    q[2].y = (sxsx + cysy) + screenPt.y;
                    q[3].x = (-cxsx - sysy) * 0.75f + screenPt.x;
                    q[3].y = (-sxsx + cysy) + screenPt.y;
                } else {
                    const float xOff = sx * 0.75f;
                    q[0].x = screenPt.x + xOff; q[0].y = screenPt.y - sy;
                    q[1].x = screenPt.x - xOff; q[1].y = screenPt.y - sy;
                    q[2].x = screenPt.x + xOff; q[2].y = screenPt.y + sy;
                    q[3].x = screenPt.x - xOff; q[3].y = screenPt.y + sy;
                }

                if ((flags2 & 0x80u) != 0u) {
                    const float predOff = static_cast<float>(*reinterpret_cast<const int8_t*>(sp + 0xb7));
                    for (int k = 0; k < 4; ++k) {
                        PredatorUVConvertXY(&q[k], predOff, predOff);
                    }
                } else {
                    q[0].v = 0.0f; q[1].v = 0.0f; q[2].v = 1.0f; q[3].v = 1.0f;
                    if ((flags & 0x40u) != 0u) {
                        q[0].u = 1.0f; q[1].u = 0.0f; q[2].u = 1.0f; q[3].u = 0.0f;
                    } else {
                        q[0].u = 0.0f; q[1].u = 1.0f; q[2].u = 0.0f; q[3].u = 1.0f;
                    }
                    if ((flags2 & 0x1000u) != 0u) {
                        drawFlags |= 0x400u;
                    }
                    Call_DRAW_DrawQuads2DForceSort(drawFlags, tpage, q, 1, sortZ);
                }
            }
        }
        sp = nextSp;
    }

    if (projOverridden) {
        g_projectionDistance() = savedProjDist;
        TRANS_SetTransformMatrixf(&wcTransform);
    }
}

// Retail: 0x00407d70 | PDB: 0x00408550
void FXDRAW_DrawModelParticles(cdc::Matrix* viewMat, _FXTracker* fxTracker)
{
    const uint8_t* trackerRaw = reinterpret_cast<const uint8_t*>(fxTracker);
    uint8_t* mp = *reinterpret_cast<uint8_t* const*>(trackerRaw + 0x34);

    while (mp != nullptr) {
        uint8_t* model = *reinterpret_cast<uint8_t* const*>(mp + 0x8c);
        const cdc::Vector pos = *reinterpret_cast<const cdc::Vector*>(mp + 0x10);
        const float radius = *reinterpret_cast<const float*>(model + 0x3c);
        const float negRadius = -radius;

        const cdc::Vector clipA = MulMatrixPoint4(g_cameraFrustumA(), pos);
        if (clipA.x > negRadius &&
            (g_cameraFarPlane() + radius) > clipA.x &&
            clipA.y > negRadius &&
            clipA.z > negRadius) {
            const cdc::Vector clipB = MulMatrixPoint4(g_cameraFrustumB(), pos);
            if (clipB.x > negRadius && clipB.y > negRadius) {
                const float scaleVal = *reinterpret_cast<const float*>(mp + 0x24) *
                                       *reinterpret_cast<const float*>(mp + 0x20);
                cdc::Vector3 scaleVec;
                scaleVec.x = scaleVal;
                scaleVec.y = scaleVal;
                scaleVec.z = scaleVal;
                scaleVec.w = 1.0f;

                cdc::Vector3 euler;
                euler.x = *reinterpret_cast<const float*>(mp + 0x30);
                euler.y = *reinterpret_cast<const float*>(mp + 0x34);
                euler.z = *reinterpret_cast<const float*>(mp + 0x38);
                euler.w = 0.0f;

                cdc::Matrix worldMat;
                Call_BuildMatrixFromEuler(&worldMat, &euler);

                const int8_t drawGroup = *reinterpret_cast<const int8_t*>(mp + 0x97);
                if (drawGroup > 0) {
                    const uint8_t* segPivotTable = *reinterpret_cast<const uint8_t* const*>(model + 0x78);
                    const int16_t* pivot = reinterpret_cast<const int16_t*>(segPivotTable + (drawGroup - 1) * 8);
                    cdc::Matrix pivotMat;
                    pivotMat.Identity();
                    pivotMat.col3.x = -static_cast<float>(pivot[0]);
                    pivotMat.col3.y = -static_cast<float>(pivot[1]);
                    pivotMat.col3.z = -static_cast<float>(pivot[2]);
                    worldMat.col3.x = 0.0f;
                    worldMat.col3.y = 0.0f;
                    worldMat.col3.z = 0.0f;
                    worldMat.col3.w = 1.0f;
                    worldMat = MulMatrix(worldMat, pivotMat);
                    worldMat.col3.x += pos.x;
                    worldMat.col3.y += pos.y;
                    worldMat.col3.z += pos.z;
                } else {
                    worldMat.col3.x = pos.x;
                    worldMat.col3.y = pos.y;
                    worldMat.col3.z = pos.z;
                    worldMat.col3.w = 1.0f;
                }

                if ((g_fxRegListInit() & 1u) == 0u) {
                    g_fxRegListInit() |= 1u;
                }

                cdc::Vector* regList = g_fxRegList();
                if (g_isNextGen() == 0) {
                    const uint32_t flags = *reinterpret_cast<const uint32_t*>(mp + 0x08);
                    if ((flags & 0x40000000u) != 0u) {
                        Call_LIGHT_IrradianceLightSetup(
                            reinterpret_cast<const cdc::Vector3*>(mp + 0x10),
                            regList,
                            &regList[12],
                            0, 0, -1);
                    } else {
                        std::memset(regList, 0, sizeof(cdc::Vector) * 12);
                        regList[12].x = static_cast<float>(mp[0x3c]) * (1.0f / 128.0f);
                        regList[12].y = static_cast<float>(mp[0x3d]) * (1.0f / 128.0f);
                        regList[12].z = static_cast<float>(mp[0x3e]) * (1.0f / 128.0f);
                    }
                    regList[12].w = static_cast<float>(mp[0x3f]) * (1.0f / 128.0f);
                }

                TRANS_ScaleMatrixf(&worldMat, &scaleVec);

                uint32_t hideMask = 0u;
                if (drawGroup != 0) {
                    int grp = (drawGroup < 0) ? -static_cast<int>(drawGroup) : static_cast<int>(drawGroup);
                    hideMask = ~(1u << (grp - 1));
                }

                if (g_isNextGen() == 0) {
                    Call_InstanceDraw(
                        model, regList, viewMat, &worldMat, hideMask, 1.0f, 0, nullptr, nullptr, 0.0f, nullptr);
                } else {
                    void* drawableMem = Call_OperatorNew(0x1cu);
                    void* drawable = drawableMem ? Call_ConstructModelDrawable(drawableMem, model, hideMask) : nullptr;
                    void* scene = g_sceneManager();
                    if (scene != nullptr) {
                        void** sceneVtbl = *reinterpret_cast<void***>(scene);
                        using CreateEntityFn = void* (__thiscall*)(void*);
                        void* entity = reinterpret_cast<CreateEntityFn>(sceneVtbl[0x14 / 4])(scene);
                        if (entity != nullptr) {
                            void** entVtbl = *reinterpret_cast<void***>(entity);
                            reinterpret_cast<void (__thiscall*)(void*, int)>(entVtbl[0x14 / 4])(entity, 2);
                            reinterpret_cast<void (__thiscall*)(void*, const cdc::Matrix*)>(entVtbl[0])(entity, &worldMat);
                            reinterpret_cast<void (__thiscall*)(void*, void*)>(entVtbl[0x08 / 4])(entity, drawable);
                            reinterpret_cast<void (__thiscall*)(void*, int)>(entVtbl[0x1c / 4])(entity, 1);
                            Call_SceneLayer_AddTempEntity(entity);
                        }
                    }
                }
            }
        }

        mp = *reinterpret_cast<uint8_t* const*>(mp + 0x04);
    }
}
