#include "game/pc/D3D/d3dshadow.h"

#include "game/pc/D3D/isse.h"
#include "game/pc/D3D/pcbgobject.h"
#include "game/pc/transform.h"

#include <cmath>
#include <cstring>

namespace {

// Retail ModelVertex16 (16 bytes per vertex in Model::vertexList, used by TransformBoneVerticesShadow).
struct ShadowModelVertex16 {
    int16_t x;
    int16_t y;
    int16_t z;
    int16_t pad[5];
};
static_assert(sizeof(ShadowModelVertex16) == 0x10, "ShadowModelVertex16 size mismatch");

// Retail ModelStripInfo header (0x14 bytes followed by int16_t indices[]).
struct ShadowModelStripInfo {
    int16_t numIndices; // +0x00
    uint8_t drawGroup;  // +0x02
    uint8_t pad03[13];  // +0x03..0x0f
    ShadowModelStripInfo* nextStrip; // +0x10
};
static_assert(sizeof(ShadowModelStripInfo) == 0x14, "ShadowModelStripInfo size mismatch");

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

static inline cdc::Vector3 MulMatrixPoint3(const cdc::Matrix& m, const cdc::Vector3& p)
{
    cdc::Vector3 out;
    out.x = m.col0.x * p.x + m.col1.x * p.y + m.col2.x * p.z + m.col3.x;
    out.y = m.col0.y * p.x + m.col1.y * p.y + m.col2.y * p.z + m.col3.y;
    out.z = m.col0.z * p.x + m.col1.z * p.y + m.col2.z * p.z + m.col3.z;
    out.w = 0.0f;
    return out;
}

static inline int ComputeShadowOutcode(float tu, float tv, float tz, float tw)
{
    int oc = 0;
    if (tu < 0.0f)   { oc |= 0x01; }
    if (tu > tw)     { oc |= 0x02; }
    if (tv < 0.0f)   { oc |= 0x04; }
    if (tv > tw)     { oc |= 0x08; }
    if (tz < 0.0f)   { oc |= 0x10; }
    if (tw > 128.0f) { oc |= 0x20; }
    return oc;
}

#ifdef TRL_USE_RETAIL_GLOBALS
static inline BGObjectShadow* g_bgObjectShadows() { return reinterpret_cast<BGObjectShadow*>(0x00f48a50u); }
static inline CpuShadowVertex* g_shadowVertices() { return reinterpret_cast<CpuShadowVertex*>(0x00f49650u); }
static inline ShadowSphere* g_shadowSphereArray() { return reinterpret_cast<ShadowSphere*>(0x00ff9650u); }
static inline Terrain*& g_sTerrain() { return *reinterpret_cast<Terrain**>(0x00ffa650u); }
static inline uint32_t& g_numShadowSpheres() { return *reinterpret_cast<uint32_t*>(0x00ffa654u); }
static inline uint32_t& g_shadowsUsed() { return *reinterpret_cast<uint32_t*>(0x00ffa658u); }
static inline uint32_t& g_numBgObjectShadows() { return *reinterpret_cast<uint32_t*>(0x00ffa65cu); }
static inline bool g_shadowsEnabled() { return *reinterpret_cast<const uint8_t*>(0x00f11f56u) != 0; }
static inline int g_isNextGen() { return *reinterpret_cast<const int*>(0x01002428u); }
static inline const uint8_t* g_deviceManager() { return *reinterpret_cast<const uint8_t* const*>(0x01392d58u); }
static inline const cdc::Matrix& g_cameraWCTransform() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc6c0u); }

static inline void Call_D3D_GetVB(BONEVERTEX** outVerts, int* outBase, uint32_t count)
{
    reinterpret_cast<void (*)(BONEVERTEX**, int*, uint32_t)>(0x00413ef0u)(outVerts, outBase, count);
}
static inline void Call_D3D_GetShadowVB(SHADOWVERTEX** outVerts, int* outBase, uint32_t count)
{
    reinterpret_cast<void (*)(SHADOWVERTEX**, int*, uint32_t)>(0x00413f40u)(outVerts, outBase, count);
}
static inline void Call_D3D_ReturnShadowVBVertices(uint32_t unusedCount)
{
    reinterpret_cast<void (*)(uint32_t)>(0x00413f90u)(unusedCount);
}
static inline void* Call_D3D_GetShadowModelIndicesPtr(void* shadowHandle, uint32_t flags, uint32_t count, uint16_t** outPtr)
{
    return reinterpret_cast<void* (*)(void*, uint32_t, uint32_t, uint16_t**)>(0x00414670u)(shadowHandle, flags, count, outPtr);
}
static inline void* Call_D3D_GetShadowProjectionIndicesPtr(void* shadowHandle, uint32_t flags, uint32_t count, uint16_t** outPtr)
{
    return reinterpret_cast<void* (*)(void*, uint32_t, uint32_t, uint16_t**)>(0x004146d0u)(shadowHandle, flags, count, outPtr);
}
static inline void Call_D3D_SetIndicesPtr(void* handle, uint16_t* endPtr, float z0, float z1)
{
    reinterpret_cast<void (*)(void*, uint16_t*, float, float)>(0x00413eb0u)(handle, endPtr, z0, z1);
}
static inline void* Call_D3D_AllocateShadow()
{
    return reinterpret_cast<void* (*)()>(0x00415680u)();
}
static inline float Call_INSTANCE_GetFadeValue(void* instance)
{
    return reinterpret_cast<float (*)(void*)>(0x004556c0u)(instance);
}
#else
static BGObjectShadow s_bgObjectShadows[D3DSHADOW_MAX_BGOBJECTS];
static CpuShadowVertex s_shadowVertices[D3DSHADOW_MAX_VERTICES];
static ShadowSphere s_shadowSphereArray[D3DSHADOW_MAX_SPHERES];
static Terrain* s_sTerrain = nullptr;
static uint32_t s_numShadowSpheres = 0;
static uint32_t s_shadowsUsed = 0;
static uint32_t s_numBgObjectShadows = 0;
static cdc::Matrix s_cameraWCTransform;

static inline BGObjectShadow* g_bgObjectShadows() { return s_bgObjectShadows; }
static inline CpuShadowVertex* g_shadowVertices() { return s_shadowVertices; }
static inline ShadowSphere* g_shadowSphereArray() { return s_shadowSphereArray; }
static inline Terrain*& g_sTerrain() { return s_sTerrain; }
static inline uint32_t& g_numShadowSpheres() { return s_numShadowSpheres; }
static inline uint32_t& g_shadowsUsed() { return s_shadowsUsed; }
static inline uint32_t& g_numBgObjectShadows() { return s_numBgObjectShadows; }
static inline bool g_shadowsEnabled() { return true; }
static inline int g_isNextGen() { return 0; }
static inline const uint8_t* g_deviceManager() { return nullptr; }
static inline const cdc::Matrix& g_cameraWCTransform() { return s_cameraWCTransform; }

static inline void Call_D3D_GetVB(BONEVERTEX** outVerts, int* outBase, uint32_t)
{
    *outVerts = nullptr;
    *outBase = 0;
}
static inline void Call_D3D_GetShadowVB(SHADOWVERTEX** outVerts, int* outBase, uint32_t)
{
    *outVerts = nullptr;
    *outBase = 0;
}
static inline void Call_D3D_ReturnShadowVBVertices(uint32_t) {}
static inline void* Call_D3D_GetShadowModelIndicesPtr(void*, uint32_t, uint32_t, uint16_t** outPtr)
{
    *outPtr = nullptr;
    return nullptr;
}
static inline void* Call_D3D_GetShadowProjectionIndicesPtr(void*, uint32_t, uint32_t, uint16_t** outPtr)
{
    *outPtr = nullptr;
    return nullptr;
}
static inline void Call_D3D_SetIndicesPtr(void*, uint16_t*, float, float) {}
static inline void* Call_D3D_AllocateShadow() { return nullptr; }
static inline float Call_INSTANCE_GetFadeValue(void*) { return 0.0f; }
#endif

// Retail: 0x0040ce30 | PDB: 0x0040d5f0 (TransformBoneVerticesShadow)
static void TransformBoneVerticesShadow(
    const ShadowModelVertex16* startVert,
    const ShadowModelVertex16* endVert,
    const cdc::Matrix* mat,
    const cdc::Vector3* scale,
    BONEVERTEX* outVert,
    uint32_t color)
{
    for (const ShadowModelVertex16* v = startVert; v <= endVert; ++v, ++outVert) {
        const float sx = static_cast<float>(v->x) * scale->x;
        const float sy = static_cast<float>(v->y) * scale->y;
        const float sz = static_cast<float>(v->z) * scale->z;

        outVert->x = sx * mat->col0.x + sy * mat->col1.x + sz * mat->col2.x + mat->col3.x;
        outVert->y = sx * mat->col0.y + sy * mat->col1.y + sz * mat->col2.y + mat->col3.y;
        outVert->z = sx * mat->col0.w + sy * mat->col1.w + sz * mat->col2.w + mat->col3.w;
        outVert->color = color;
        outVert->u = 0.0f;
        outVert->v = 0.0f;
    }
}

// Retail: 0x0040d060 | PDB: 0x0040d820 (ShadowToBoneVert)
static void ShadowToBoneVert(const CpuShadowVertex* src, SHADOWVERTEX* dst, uint32_t baseColor)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    dst->u = src->tu;
    dst->v = src->tv;
    dst->tz = 0.0f;
    dst->tw = src->tw;

    int alpha = static_cast<int>(128.0f - src->tw);
    if (alpha < 0) {
        alpha = 0;
    } else if (alpha > 0x80) {
        alpha = 0x80;
    }
    dst->color = (static_cast<uint32_t>(alpha) << 24) | baseColor;
}

// Shared triangle clip-against-tz>=0 and emit logic used by both ProcessShadowStrip and ShadowBGObjectDraw.
static void ClipAndEmitShadowTriangles(
    int vertexCount,
    void* shadowHandle,
    uint32_t baseColor,
    const cdc::Vector3& lightDir)
{
    const uint32_t maxOutVerts = static_cast<uint32_t>(vertexCount + vertexCount / 3);
    SHADOWVERTEX* vbPtr = nullptr;
    int baseVertex = 0;
    Call_D3D_GetShadowVB(&vbPtr, &baseVertex, maxOutVerts);

    uint16_t* idxPtr = nullptr;
    void* idxHandle = Call_D3D_GetShadowProjectionIndicesPtr(
        shadowHandle, 0x64fcu, static_cast<uint32_t>(vertexCount * 2), &idxPtr);

    if (vertexCount > D3DSHADOW_MAX_VERTICES) {
        return;
    }

    const CpuShadowVertex* verts = g_shadowVertices();
    uint32_t writtenVerts = 0u;

    for (int i = 0; i < vertexCount; i += 3) {
        const CpuShadowVertex* tri[3] = { &verts[i], &verts[i + 1], &verts[i + 2] };
        if ((tri[0]->outcode & tri[1]->outcode & tri[2]->outcode) != 0) {
            continue;
        }

        // Backface cull against light direction using world-space triangle normal.
        const float e1x = tri[0]->wx - tri[1]->wx;
        const float e1y = tri[0]->wy - tri[1]->wy;
        const float e1z = tri[0]->wz - tri[1]->wz;
        const float e2x = tri[0]->wx - tri[2]->wx;
        const float e2y = tri[0]->wy - tri[2]->wy;
        const float e2z = tri[0]->wz - tri[2]->wz;

        float nx = e1y * e2z - e1z * e2y;
        float ny = e1z * e2x - e1x * e2z;
        float nz = e1x * e2y - e1y * e2x;
        const float nLenSq = nx * nx + ny * ny + nz * nz;
        if (nLenSq == 0.0f) {
            continue;
        }
        const float invLen = 1.0f / std::sqrt(nLenSq);
        nx *= invLen;
        ny *= invLen;
        nz *= invLen;

        const float ndotl = nx * lightDir.x + ny * lightDir.y + nz * lightDir.z;
        if (ndotl >= 0.0f) {
            continue;
        }

        // Clip triangle against tz >= 0 (outcode bit 0x10).
        int polyVerts = 0;
        int prev = 2;
        for (int curr = 0; curr < 3; ++curr) {
            const CpuShadowVertex* vc = tri[curr];
            const CpuShadowVertex* vp = tri[prev];
            const int ocCurr = vc->outcode & 0x10;
            const int ocPrev = vp->outcode & 0x10;

            if (ocCurr != ocPrev) {
                const CpuShadowVertex* vOut = ocCurr ? vc : vp;
                const CpuShadowVertex* vIn  = ocCurr ? vp : vc;
                const float t = vOut->tz / (vOut->tz - vIn->tz);

                CpuShadowVertex interp = {};
                interp.x  = vOut->x  + (vIn->x  - vOut->x)  * t;
                interp.y  = vOut->y  + (vIn->y  - vOut->y)  * t;
                interp.z  = vOut->z  + (vIn->z  - vOut->z)  * t;
                interp.tu = vOut->tu + (vIn->tu - vOut->tu) * t;
                interp.tv = vOut->tv + (vIn->tv - vOut->tv) * t;
                interp.tw = vOut->tw + (vIn->tw - vOut->tw) * t;

                if (idxPtr != nullptr) {
                    *idxPtr++ = static_cast<uint16_t>(baseVertex + static_cast<int>(writtenVerts));
                }
                if (vbPtr != nullptr) {
                    ShadowToBoneVert(&interp, &vbPtr[writtenVerts], baseColor);
                }
                ++writtenVerts;
                ++polyVerts;
            }

            if (ocCurr == 0) {
                if (idxPtr != nullptr) {
                    *idxPtr++ = static_cast<uint16_t>(baseVertex + static_cast<int>(writtenVerts));
                }
                if (vbPtr != nullptr) {
                    ShadowToBoneVert(vc, &vbPtr[writtenVerts], baseColor);
                }
                ++writtenVerts;
                ++polyVerts;
            }
            prev = curr;
        }

        if (polyVerts == 4 && idxPtr != nullptr) {
            // Triangulate quad (0,1,2,3) by appending second triangle indices (0, 2) after (0,1,2,3 -> ...).
            idxPtr[0] = static_cast<uint16_t>(baseVertex + static_cast<int>(writtenVerts) - 4);
            idxPtr[1] = static_cast<uint16_t>(baseVertex + static_cast<int>(writtenVerts) - 2);
            idxPtr += 2;
        }
    }

    Call_D3D_ReturnShadowVBVertices(maxOutVerts - writtenVerts);
    Call_D3D_SetIndicesPtr(idxHandle, idxPtr, 0.0f, 0.0f);
}

// Retail: 0x0040d0d0 | PDB: 0x0040d890 (ProcessShadowStrip)
static void ProcessShadowStrip(
    TerrainGroup* terrainGroup,
    TerrainTextureStripInfo* strip,
    void* shadowHandle,
    uint32_t baseColor,
    const cdc::Vector3& lightDir)
{
    const uint8_t* tgRaw = reinterpret_cast<const uint8_t*>(terrainGroup);
    const uint8_t* matTable = *reinterpret_cast<const uint8_t* const*>(tgRaw + 0x90);
    const uint32_t matFlags = *reinterpret_cast<const uint32_t*>(matTable + strip->matIdx * 20 + 4);
    const uint32_t alphaClass = matFlags & 0xe0000u;

    if (alphaClass != 0x40000u && alphaClass != 0x60000u && (matFlags & 0x1e000u) != 0u) {
        return;
    }

    ClipAndEmitShadowTriangles(strip->vertexCount, shadowHandle, baseColor, lightDir);
}

} // namespace

// Retail: 0x0040c990 | PDB: 0x0040d150
int TransformTerrainVertices_shadow_x87(
    int16_t* indices,
    int count,
    cdc::Matrix* viewMat,
    cdc::Matrix* shadowMat,
    CpuShadowVertex* outVerts,
    TerrainRenderVertex* srcVerts)
{
    int andOutcode = 0x3f;
    for (int i = 0; i < count; ++i) {
        const TerrainRenderVertex& sv = srcVerts[static_cast<uint16_t>(indices[i])];
        const float wx = static_cast<float>(sv.x);
        const float wy = static_cast<float>(sv.y);
        const float wz = static_cast<float>(sv.z);

        CpuShadowVertex& dst = outVerts[i];
        dst.wx = wx;
        dst.wy = wy;
        dst.wz = wz;

        dst.x = wx * viewMat->col0.x + wy * viewMat->col1.x + wz * viewMat->col2.x + viewMat->col3.x;
        dst.y = wx * viewMat->col0.y + wy * viewMat->col1.y + wz * viewMat->col2.y + viewMat->col3.y;
        dst.z = wx * viewMat->col0.z + wy * viewMat->col1.z + wz * viewMat->col2.z + viewMat->col3.z;

        const float tu = wx * shadowMat->col0.x + wy * shadowMat->col1.x + wz * shadowMat->col2.x + shadowMat->col3.x;
        const float tv = wx * shadowMat->col0.y + wy * shadowMat->col1.y + wz * shadowMat->col2.y + shadowMat->col3.y;
        const float tz = wx * shadowMat->col0.z + wy * shadowMat->col1.z + wz * shadowMat->col2.z + shadowMat->col3.z;
        const float tw = wx * shadowMat->col0.w + wy * shadowMat->col1.w + wz * shadowMat->col2.w + shadowMat->col3.w;

        dst.tu = tu;
        dst.tv = tv;
        dst.tz = tz;
        dst.tw = tw;

        const int oc = ComputeShadowOutcode(tu, tv, tz, tw);
        dst.outcode = oc;
        andOutcode &= oc;
    }
    return andOutcode;
}

// Retail: 0x0040cba0 | PDB: 0x0040d360
int TransformVMOVertices_shadow_x87(
    int16_t* indices,
    int count,
    cdc::Matrix* viewMat,
    cdc::Matrix* shadowMat,
    CpuShadowVertex* outVerts,
    TerrainVMORenderVertex* srcVerts,
    int vmoObjectIndex)
{
    const uint8_t* terrainRaw = reinterpret_cast<const uint8_t*>(g_sTerrain());
    const uint8_t* vmoList = *reinterpret_cast<const uint8_t* const*>(terrainRaw + 0x3c);
    const uint8_t* vmoObj = vmoList + vmoObjectIndex * 0x70;
    const float* vmoWeights = reinterpret_cast<const float*>(vmoObj);
    const int weightSetOffset = static_cast<int>(vmoObj[0x54]) << 3;

    int andOutcode = 0x3f;
    for (int i = 0; i < count; ++i) {
        const TerrainVMORenderVertex& sv = srcVerts[static_cast<uint16_t>(indices[i])];
        const float frac = static_cast<float>(sv.vmoFrac) * (1.0f / 256.0f);
        const int base0 = static_cast<int>(sv.vmoBase);
        const int base1 = (base0 + 1) & 7;
        const float morph =
            (1.0f - frac) * vmoWeights[base0 + weightSetOffset] +
            frac * vmoWeights[base1 + weightSetOffset];

        const float wx = static_cast<float>(sv.x) + static_cast<float>(sv.vx) * morph;
        const float wy = static_cast<float>(sv.y) + static_cast<float>(sv.vy) * morph;
        const float wz = static_cast<float>(sv.z) + static_cast<float>(sv.vz) * morph;

        CpuShadowVertex& dst = outVerts[i];
        dst.wx = wx;
        dst.wy = wy;
        dst.wz = wz;

        dst.x = wx * viewMat->col0.x + wy * viewMat->col1.x + wz * viewMat->col2.x + viewMat->col3.x;
        dst.y = wx * viewMat->col0.y + wy * viewMat->col1.y + wz * viewMat->col2.y + viewMat->col3.y;
        dst.z = wx * viewMat->col0.z + wy * viewMat->col1.z + wz * viewMat->col2.z + viewMat->col3.z;

        const float tu = wx * shadowMat->col0.x + wy * shadowMat->col1.x + wz * shadowMat->col2.x + shadowMat->col3.x;
        const float tv = wx * shadowMat->col0.y + wy * shadowMat->col1.y + wz * shadowMat->col2.y + shadowMat->col3.y;
        const float tz = wx * shadowMat->col0.z + wy * shadowMat->col1.z + wz * shadowMat->col2.z + shadowMat->col3.z;
        const float tw = wx * shadowMat->col0.w + wy * shadowMat->col1.w + wz * shadowMat->col2.w + shadowMat->col3.w;

        dst.tu = tu;
        dst.tv = tv;
        dst.tz = tz;
        dst.tw = tw;

        const int oc = ComputeShadowOutcode(tu, tv, tz, tw);
        dst.outcode = oc;
        andOutcode &= oc;
    }
    return andOutcode;
}

// Retail: 0x0040cef0 | PDB: 0x0040d6b0
void ShadowInstanceDraw(
    void* shadowHandle,
    Model* model,
    uint32_t color,
    const cdc::Matrix& shadowMat,
    cdc::Matrix* boneMatrices,
    uint32_t hideGroupMask)
{
    const uint8_t* dm = g_deviceManager();
    if (dm != nullptr && *reinterpret_cast<const int*>(dm + 0x10) != 0) {
        return;
    }

    const uint8_t* mRaw = reinterpret_cast<const uint8_t*>(model);
    const uint32_t numVerts = *reinterpret_cast<const uint32_t*>(mRaw + 0x20);
    BONEVERTEX* vbVerts = nullptr;
    int baseVertex = 0;
    Call_D3D_GetVB(&vbVerts, &baseVertex, numVerts);

    const int numSegments = *reinterpret_cast<const int*>(mRaw + 0x04) +
                            *reinterpret_cast<const int*>(mRaw + 0x08);
    const uint8_t* segList = *reinterpret_cast<const uint8_t* const*>(mRaw + 0x0c);
    const cdc::Vector3* modelScale = reinterpret_cast<const cdc::Vector3*>(mRaw + 0x10);
    const ShadowModelVertex16* vertList = *reinterpret_cast<const ShadowModelVertex16* const*>(mRaw + 0x24);

    if (vbVerts != nullptr) {
        for (int s = 0; s < numSegments; ++s) {
            const uint8_t* seg = segList + s * 0x40;
            const int16_t lastVert = *reinterpret_cast<const int16_t*>(seg + 0x36);
            if (lastVert == -1) {
                continue;
            }
            const int16_t firstVert = *reinterpret_cast<const int16_t*>(seg + 0x34);
            const cdc::Matrix combined = MulMatrix(shadowMat, boneMatrices[s]);
            TransformBoneVerticesShadow(
                &vertList[firstVert],
                &vertList[lastVert],
                &combined,
                modelScale,
                &vbVerts[firstVert],
                color);
        }
    }

    ShadowModelStripInfo* strip = *reinterpret_cast<ShadowModelStripInfo* const*>(mRaw + 0x58);
    while (strip != nullptr && strip->numIndices != 0) {
        if ((hideGroupMask & (1u << strip->drawGroup)) == 0u) {
            uint16_t* dstIndices = nullptr;
            void* handle = Call_D3D_GetShadowModelIndicesPtr(
                shadowHandle, 0x100000u, static_cast<uint32_t>(strip->numIndices), &dstIndices);
            const uint16_t* srcIndices = reinterpret_cast<const uint16_t*>(strip + 1);
            uint16_t* endIndices = dstIndices;
            if (dstIndices != nullptr) {
                endIndices = WriteTerrainIndices_ISSE(
                    srcIndices,
                    dstIndices,
                    static_cast<uint32_t>(strip->numIndices),
                    static_cast<uint32_t>(baseVertex));
            }
            Call_D3D_SetIndicesPtr(handle, endIndices, 0.0f, 0.0f);
        }
        strip = strip->nextStrip;
    }
}

// Retail: 0x0040d440 | PDB: 0x0040dc00
void ShadowTerrainDraw(void* shadowHandle, uint32_t shadowIndex, _ShadowData* shadowData)
{
    const uint8_t* sdRaw = reinterpret_cast<const uint8_t*>(shadowData);
    const uint32_t shadowBit = 1u << shadowIndex;
    const int intensity = static_cast<int>(*reinterpret_cast<const float*>(sdRaw + 0x128) * 64.0f);
    const uint32_t baseColor = static_cast<uint32_t>(intensity) * 0x010101u;

    cdc::Vector3 lightDir;
    lightDir.x = *reinterpret_cast<const float*>(sdRaw + 0xc0);
    lightDir.y = *reinterpret_cast<const float*>(sdRaw + 0xd0);
    lightDir.z = *reinterpret_cast<const float*>(sdRaw + 0xe0);
    lightDir.w = 0.0f;

    const cdc::Matrix& shadowProjMat = *reinterpret_cast<const cdc::Matrix*>(sdRaw + 0x40);
    const uint32_t count = g_numShadowSpheres();
    ShadowSphere* spheres = g_shadowSphereArray();

    for (uint32_t i = 0; i < count; ++i) {
        if ((spheres[i].shadows & shadowBit) == 0u) {
            continue;
        }

        TerrainGroup* tg = spheres[i].terrainGroup;
        const uint8_t* tgRaw = reinterpret_cast<const uint8_t*>(tg);

        // Displace shadow projection matrix by terrain group offset (at tg + 0x00).
        cdc::Matrix groupShadowMat = shadowProjMat;
        TRANS_DisplaceMatrixf(&groupShadowMat, reinterpret_cast<const cdc::Vector3*>(tgRaw));

        cdc::Matrix groupViewMat = *reinterpret_cast<const cdc::Matrix*>(tgRaw + 0x50);
        g_sTerrain() = spheres[i].terrain;

        TerrainTextureStripInfo* strip = spheres[i].strip;
        while (strip != nullptr && strip->vertexCount != 0) {
            const uint8_t* matTable = *reinterpret_cast<const uint8_t* const*>(tgRaw + 0x90);
            const uint8_t* matEntry = matTable + strip->matIdx * 20 + 4;
            const uint8_t matFlagsByte = matEntry[4];
            const uint32_t vertOffset = *reinterpret_cast<const uint32_t*>(matEntry + 8);

            const uint8_t* terrRaw = reinterpret_cast<const uint8_t*>(g_sTerrain());
            int16_t* stripIndices = reinterpret_cast<int16_t*>(strip + 1);
            int andOutcode;

            if ((matFlagsByte & 0x1cu) != 0u) {
                TerrainVMORenderVertex* vmoBase = *reinterpret_cast<TerrainVMORenderVertex* const*>(terrRaw + 0x48);
                andOutcode = TransformVMOVertices_shadow_x87(
                    stripIndices,
                    strip->vertexCount,
                    &groupViewMat,
                    &groupShadowMat,
                    g_shadowVertices(),
                    vmoBase + vertOffset,
                    strip->vmoObjectIndex);
            } else {
                TerrainRenderVertex* vertBase = *reinterpret_cast<TerrainRenderVertex* const*>(terrRaw + 0x44);
                andOutcode = TransformTerrainVertices_shadow_x87(
                    stripIndices,
                    strip->vertexCount,
                    &groupViewMat,
                    &groupShadowMat,
                    g_shadowVertices(),
                    vertBase + vertOffset);
            }

            if (andOutcode == 0) {
                ProcessShadowStrip(tg, strip, shadowHandle, baseColor, lightDir);
            }
            strip = strip->nextTexture;
        }
    }
}

// Retail: 0x0040d5f0 | PDB: 0x0040ddb0
void D3DShadow_ResetShadowLists()
{
    g_numShadowSpheres() = 0u;
    g_numBgObjectShadows() = 0u;
    g_shadowsUsed() = 0u;
}

// Retail: 0x0040d610 | PDB: 0x0040ddd0
void D3DShadow_AddTerrainStrip(
    TerrainTextureStripInfo* strip,
    uint32_t shadowMask,
    TerrainGroup* terrainGroup,
    Terrain* terrain)
{
    g_shadowsUsed() |= shadowMask;
    const uint32_t idx = g_numShadowSpheres();
    ShadowSphere& dst = g_shadowSphereArray()[idx];
    dst.strip = strip;
    dst.shadows = shadowMask;
    dst.terrainGroup = terrainGroup;
    dst.terrain = terrain;
    g_numShadowSpheres() = idx + 1u;
}

// Retail: 0x0040d660 | PDB: 0x0040de20
void D3DShadow_AddBgInstance(
    BGObjectStripInfo* strip,
    BGInstance* bgInstance,
    uint32_t shadowMask)
{
    g_shadowsUsed() |= shadowMask;
    const uint32_t idx = g_numBgObjectShadows();
    BGObjectShadow& dst = g_bgObjectShadows()[idx];
    dst.bgObjectStrips = strip;
    dst.bgInstance = bgInstance;
    dst.shadows = shadowMask;
    g_numBgObjectShadows() = idx + 1u;
}

// Retail: 0x0040d6a0 | PDB: 0x0040de60
void ShadowBGObjectDraw(void* shadowHandle, uint32_t shadowIndex, _ShadowData* shadowData)
{
    const uint8_t* sdRaw = reinterpret_cast<const uint8_t*>(shadowData);
    const uint32_t shadowBit = 1u << shadowIndex;
    const int intensity = static_cast<int>(*reinterpret_cast<const float*>(sdRaw + 0x128) * 64.0f);
    const uint32_t baseColor = static_cast<uint32_t>(intensity) * 0x010101u;

    cdc::Vector3 lightDir;
    lightDir.x = *reinterpret_cast<const float*>(sdRaw + 0xc0);
    lightDir.y = *reinterpret_cast<const float*>(sdRaw + 0xd0);
    lightDir.z = *reinterpret_cast<const float*>(sdRaw + 0xe0);
    lightDir.w = 0.0f;

    const cdc::Matrix& shadowProjMat = *reinterpret_cast<const cdc::Matrix*>(sdRaw + 0x40);
    const cdc::Matrix& wcTransform = g_cameraWCTransform();
    const uint32_t count = g_numBgObjectShadows();
    BGObjectShadow* list = g_bgObjectShadows();

    for (uint32_t i = 0; i < count; ++i) {
        if ((list[i].shadows & shadowBit) == 0u) {
            continue;
        }

        BGInstance* bgInst = list[i].bgInstance;
        BGObject* bgObj = bgInst->bgObject;

        cdc::Matrix scaledWorld = bgInst->matrix;
        TRANS_ScaleMatrixf(&scaledWorld, &bgObj->objectScale);
        const cdc::Matrix worldView = MulMatrix(wcTransform, scaledWorld);
        const cdc::Matrix worldShadow = MulMatrix(shadowProjMat, scaledWorld);

        BGObjectStripInfo* strip = list[i].bgObjectStrips;
        while (strip != nullptr && strip->numVertices != 0) {
            if ((static_cast<uint32_t>(strip->tpageid) & 0x100fe000u) == 0u && strip->numVertices > 0) {
                const PcBgoVertex12* srcVerts = bgObj->vertexList;
                const uint16_t* indices = reinterpret_cast<const uint16_t*>(strip + 1);
                CpuShadowVertex* outVerts = g_shadowVertices();

                int andOutcode = 0x3f;
                for (int v = 0; v < strip->numVertices; ++v) {
                    const PcBgoVertex12& sv = srcVerts[indices[v]];
                    cdc::Vector3 localPt;
                    localPt.x = static_cast<float>(sv.x);
                    localPt.y = static_cast<float>(sv.y);
                    localPt.z = static_cast<float>(sv.z);
                    localPt.w = 0.0f;

                    const cdc::Vector3 worldPt = MulMatrixPoint3(scaledWorld, localPt);
                    CpuShadowVertex& dst = outVerts[v];
                    dst.wx = worldPt.x;
                    dst.wy = worldPt.y;
                    dst.wz = worldPt.z;

                    dst.x = localPt.x * worldView.col0.x + localPt.y * worldView.col1.x + localPt.z * worldView.col2.x + worldView.col3.x;
                    dst.y = localPt.x * worldView.col0.y + localPt.y * worldView.col1.y + localPt.z * worldView.col2.y + worldView.col3.y;
                    dst.z = localPt.x * worldView.col0.z + localPt.y * worldView.col1.z + localPt.z * worldView.col2.z + worldView.col3.z;

                    const float tu = localPt.x * worldShadow.col0.x + localPt.y * worldShadow.col1.x + localPt.z * worldShadow.col2.x + worldShadow.col3.x;
                    const float tv = localPt.x * worldShadow.col0.y + localPt.y * worldShadow.col1.y + localPt.z * worldShadow.col2.y + worldShadow.col3.y;
                    const float tz = localPt.x * worldShadow.col0.z + localPt.y * worldShadow.col1.z + localPt.z * worldShadow.col2.z + worldShadow.col3.z;
                    const float tw = localPt.x * worldShadow.col0.w + localPt.y * worldShadow.col1.w + localPt.z * worldShadow.col2.w + worldShadow.col3.w;

                    dst.tu = tu;
                    dst.tv = tv;
                    dst.tz = tz;
                    dst.tw = tw;

                    const int oc = ComputeShadowOutcode(tu, tv, tz, tw);
                    dst.outcode = oc;
                    andOutcode &= oc;
                }

                if (andOutcode == 0) {
                    ClipAndEmitShadowTriangles(strip->numVertices, shadowHandle, baseColor, lightDir);
                }
            }
            strip = strip->nextTexture;
        }
    }
}

// Retail: 0x0040df20 | PDB: 0x0040e6e0
void Shadow_Draw(_ShadowTracker* shadowTracker)
{
    if (!g_shadowsEnabled() || g_isNextGen() != 0) {
        return;
    }

    const uint8_t* trackerRaw = reinterpret_cast<const uint8_t*>(shadowTracker);
    const uint32_t numShadows = *reinterpret_cast<const uint32_t*>(trackerRaw);
    uint8_t* sdRaw = const_cast<uint8_t*>(trackerRaw + 0x10);

    for (uint32_t i = 0; i < numShadows; ++i, sdRaw += 0x130) {
        if ((g_shadowsUsed() & (1u << i)) == 0u) {
            continue;
        }

        uint8_t* inst = *reinterpret_cast<uint8_t**>(sdRaw + 0x110);
        if (inst == nullptr) {
            continue;
        }

        void* shadowHandle = Call_D3D_AllocateShadow();
        while (inst != nullptr) {
            const uint8_t* obj = *reinterpret_cast<const uint8_t* const*>(inst + 0x94);
            const int8_t shadowModelIdx = static_cast<int8_t>(obj[0x76]);
            const uint32_t flags = *reinterpret_cast<const uint32_t*>(inst + 0xa4);
            const uint32_t flags2 = *reinterpret_cast<const uint32_t*>(inst + 0xa8);

            if (shadowModelIdx != -1 && (flags & 0x0800u) == 0u && (flags2 & 0x10000u) == 0u) {
                Model* const* modelList = *reinterpret_cast<Model* const* const*>(obj + 0x20);
                Model* shadowModel = modelList[shadowModelIdx];
                cdc::Matrix* boneMatrices = *reinterpret_cast<cdc::Matrix* const*>(inst + 0x80);

                float strength = *reinterpret_cast<const float*>(sdRaw + 0x12c);
                if (strength > 2.0f) {
                    strength = 2.0f;
                }

                const float fadeScale = (1.0f - Call_INSTANCE_GetFadeValue(inst)) * strength;
                if (fadeScale >= 0.001f) {
                    float cVal = fadeScale * 127.5f;
                    if (cVal > 255.0f) {
                        cVal = 255.0f;
                    }
                    const uint32_t cByte = static_cast<uint32_t>(static_cast<int>(cVal)) & 0xffu;
                    const uint32_t shadowColor = 0x80000000u | (cByte << 16) | (cByte << 8) | cByte;

                    const uint32_t hideMask =
                        *reinterpret_cast<const uint32_t*>(inst + 0xdc) |
                        *reinterpret_cast<const uint32_t*>(inst + 0xe0);
                    const cdc::Matrix& casterMat = *reinterpret_cast<const cdc::Matrix*>(sdRaw + 0x80);
                    ShadowInstanceDraw(shadowHandle, shadowModel, shadowColor, casterMat, boneMatrices, hideMask);
                }
            }

            uint8_t* child = *reinterpret_cast<uint8_t**>(inst + 0x228);
            inst = (child != nullptr) ? child : *reinterpret_cast<uint8_t**>(inst + 0x22c);
        }

        _ShadowData* sd = reinterpret_cast<_ShadowData*>(sdRaw);
        ShadowTerrainDraw(shadowHandle, i, sd);
        ShadowBGObjectDraw(shadowHandle, i, sd);
    }
}
