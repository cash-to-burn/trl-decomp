#include "game/fxdraw.h"

#include "cdc/runtime/cdcRender/RenderFSEffect.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/particle/ParticleString.h"
#include "game/Physics/Rope.h"
#include "game/camera/camera.h"
#include "game/gameloop.h"
#include "game/instance.h"
#include "game/math3d.h"
#include "game/obtable.h"

#include <cmath>
#include <cstring>

// ============================================================================
// External Retail Runtime Declarations & Globals
// ============================================================================

extern GameTracker gameTrackerX;       // 0x010e52b0
extern Camera theCamera;               // 0x010fc5a0

// Global pointers/state verified against retail trl.exe
namespace {

// Weather prim array (0x0107f678..0x01081e78, 512 entries, stride 0x14)
struct WeatherPrim {
    int16_t x;        // 0x00
    int16_t y;        // 0x02
    int16_t z;        // 0x04
    int16_t life;     // 0x06
    int16_t angle;    // 0x08
    int16_t screen;   // 0x0a
    int16_t unused0c; // 0x0c
    int16_t groundZ;  // 0x0e
    uint8_t sizeX;    // 0x10
    uint8_t sizeY;    // 0x11
    uint16_t pad12;   // 0x12
};
static_assert(sizeof(WeatherPrim) == 0x14, "WeatherPrim size mismatch");

// Minimal PDB-verified layouts for Model / MVertex / MFace / Segment used by fxdraw.obj
struct FXMVertex {
    int16_t x;
    int16_t y;
    int16_t z;
    int16_t normal;
};
static_assert(sizeof(FXMVertex) == 0x08, "FXMVertex size mismatch");

struct FXMFace {
    uint16_t v0;
    uint16_t v1;
    uint16_t v2;
    uint8_t flags;
    uint8_t pad07;
    uint32_t color;
};
static_assert(sizeof(FXMFace) == 0x0c, "FXMFace size mismatch");

struct FXSegment {
    int32_t flags;
    int16_t firstVertex;
    int16_t lastVertex;
    int16_t firstNormal;
    int16_t lastNormal;
    int16_t px;
    int16_t py;
    int16_t pz;
    int16_t parent;
    uint32_t hInfo;
};
static_assert(sizeof(FXSegment) == 0x18, "FXSegment size mismatch");

struct FXModelLayout {
    int version;           // 0x00
    int numSegments;       // 0x04
    int numVirtSegments;   // 0x08
    FXSegment* segmentList;// 0x0c
    cdc::Vector3 modelScale; // 0x10
    int numVertices;       // 0x20
    FXMVertex* vertexList; // 0x24
    int numNormals;        // 0x28
    void* normalList;      // 0x2c
    int numFaces;          // 0x30
    FXMFace* faceList;     // 0x34
};
static_assert(offsetof(FXModelLayout, segmentList) == 0x0c, "FXModelLayout::segmentList offset mismatch");
static_assert(offsetof(FXModelLayout, numVertices) == 0x20, "FXModelLayout::numVertices offset mismatch");
static_assert(offsetof(FXModelLayout, vertexList) == 0x24, "FXModelLayout::vertexList offset mismatch");
static_assert(offsetof(FXModelLayout, numFaces) == 0x30, "FXModelLayout::numFaces offset mismatch");
static_assert(offsetof(FXModelLayout, faceList) == 0x34, "FXModelLayout::faceList offset mismatch");

struct FSFXQueueEntry {
    cdc::RenderFSEffect* effect;
    float intensity;
};

constexpr int kMaxFSFXEntries = 5;

#ifdef TRL_USE_RETAIL_GLOBALS
#define s_fsfxQueue       (reinterpret_cast<FSFXQueueEntry*>(0x010c08f4u))
#define s_fsfxCount       (*reinterpret_cast<int*>(0x010c0920u))
#define s_waterFXMode     (*reinterpret_cast<int*>(0x010c091cu))
#define s_waterPhase0     (*reinterpret_cast<float*>(0x00f1462cu))
#define s_waterPhase1     (*reinterpret_cast<float*>(0x00f14630u))
#define s_waterPhase2     (*reinterpret_cast<float*>(0x00f14634u))
#define s_waterPhase3     (*reinterpret_cast<float*>(0x00f14638u))
#define s_predatorUScale  (*reinterpret_cast<float*>(0x0100242cu))
#define s_predatorVScale  (*reinterpret_cast<float*>(0x01002430u))
#define s_fxObject        (*reinterpret_cast<Object**>(0x00f15464u))
#define s_grappleInstance (*reinterpret_cast<Instance**>(0x011174a0u))
#define s_grappleColor    (*reinterpret_cast<unsigned int*>(0x011174a4u))
#define s_weatherPrims    (reinterpret_cast<WeatherPrim*>(0x0107f678u))
#define s_numSnowPrims    (*reinterpret_cast<int*>(0x01089d80u))
#define s_numRainPrims    (*reinterpret_cast<int*>(0x01089d84u))

void* SCRATCHPAD_Alloc(uint32_t size)
{
    return reinterpret_cast<void* (*)(int)>(0x004019c0u)(static_cast<int>(size));
}

void SCRATCHPAD_Free(uint32_t size)
{
    reinterpret_cast<void (*)(int)>(0x004019f0u)(static_cast<int>(size));
}

void TRANS_SetMatrix(const cdc::Matrix* mat)
{
    if (mat != nullptr) {
        reinterpret_cast<void (*)(const cdc::Matrix*)>(0x00402700u)(mat);
    }
}

void TRANS_TransToDrawVertex(DRAWVERTEX* dst, float x, float y, float z)
{
    reinterpret_cast<void (*)(DRAWVERTEX*, float, float, float)>(0x004028c0u)(dst, x, y, z);
}

void TRANS_TransToDrawVertexVec(DRAWVERTEX* dst, const cdc::Vector3* v)
{
    reinterpret_cast<void (*)(DRAWVERTEX*, const cdc::Vector3*)>(0x00402990u)(dst, v);
}

void TRANS_TransToDrawSprite(DRAWSPRITE* dst, float x, float y, float z)
{
    const cdc::Matrix& m = *reinterpret_cast<const cdc::Matrix*>(0x00f3c500u);
    const float tx = m.col0.x * x + m.col1.x * y + m.col2.x * z + m.col3.x;
    const float ty = m.col0.y * x + m.col1.y * y + m.col2.y * z + m.col3.y;
    const float tz = m.col0.z * x + m.col1.z * y + m.col2.z * z + m.col3.z;
    dst->z = tz;
    if (tz > 0.0f) {
        const float invZ = theCamera.core.projDistance / tz;
        dst->x = tx * invZ * theCamera.core.screenXRatio * (1.0f / 256.0f);
        dst->y = -ty * invZ * theCamera.core.screenYRatio * (1.0f / 224.0f);
    } else {
        dst->x = 0.0f;
        dst->y = 0.0f;
    }
}

void TRANS_InvertMatrix(cdc::Matrix* out, const cdc::Matrix* in)
{
    reinterpret_cast<void (*)(cdc::Matrix*, const cdc::Matrix*)>(0x00402da0u)(out, in);
}

void Call_FX_Die(_FX_PRIM* prim, _FXTracker* fxTracker)
{
    reinterpret_cast<void (*)(_FX_PRIM*, _FXTracker*)>(0x00435d80u)(prim, fxTracker);
}
#else
FSFXQueueEntry s_fsfxQueue[kMaxFSFXEntries]; // 0x010c08f4
int s_fsfxCount = 0;                         // 0x010c0920
int s_waterFXMode = 1;                       // 0x010c091c

// Water distortion phase accumulators (0x00f1462c..0x00f14638)
float s_waterPhase0 = 0.047f;
float s_waterPhase1 = 0.479f;
float s_waterPhase2 = 0.763f;
float s_waterPhase3 = 0.997f;

// Predator refraction UV scale (0x0100242c, 0x01002430)
float s_predatorUScale = 1.0f;
float s_predatorVScale = 1.0f;

// Grapple state globals (0x00f15464, 0x011174a0, 0x011174a4)
Object* s_fxObject = nullptr;
Instance* s_grappleInstance = nullptr;
unsigned int s_grappleColor = 0x00ffffffu;

// Weather globals (0x0107f678, 0x01089d80, 0x01089d84)
WeatherPrim s_weatherPrims[512];
int s_numSnowPrims = 0;
int s_numRainPrims = 0;

// Scratchpad bump allocator (retail 0x004019c0 / 0x004019f0)
uint8_t s_scratchpad[0x10000];
uint32_t s_scratchpadOffset = 0;

void* SCRATCHPAD_Alloc(uint32_t size)
{
    void* ptr = s_scratchpad + s_scratchpadOffset;
    s_scratchpadOffset += size;
    return ptr;
}

void SCRATCHPAD_Free(uint32_t size)
{
    s_scratchpadOffset -= size;
}

// Current transform matrix (retail 0x00402700 / 0x00f3c500)
cdc::Matrix s_transMatrix;

void TRANS_SetMatrix(const cdc::Matrix* mat)
{
    if (mat != nullptr) {
        s_transMatrix = *mat;
    }
}

void TRANS_TransToDrawVertex(DRAWVERTEX* dst, float x, float y, float z)
{
    const float tx = s_transMatrix.col0.x * x + s_transMatrix.col1.x * y + s_transMatrix.col2.x * z + s_transMatrix.col3.x;
    const float ty = s_transMatrix.col0.y * x + s_transMatrix.col1.y * y + s_transMatrix.col2.y * z + s_transMatrix.col3.y;
    const float tz = s_transMatrix.col0.z * x + s_transMatrix.col1.z * y + s_transMatrix.col2.z * z + s_transMatrix.col3.z;

    dst->z = tz;
    if (tz > 0.0f) {
        const float invZ = theCamera.core.projDistance / tz;
        dst->x = tx * invZ * theCamera.core.screenXRatio * (1.0f / 256.0f);
        dst->y = -ty * invZ * theCamera.core.screenYRatio * (1.0f / 224.0f);
    } else {
        dst->x = 0.0f;
        dst->y = 0.0f;
    }
}

void TRANS_TransToDrawVertexVec(DRAWVERTEX* dst, const cdc::Vector3* v)
{
    TRANS_TransToDrawVertex(dst, v->x, v->y, v->z);
}

void TRANS_TransToDrawSprite(DRAWSPRITE* dst, float x, float y, float z)
{
    const float tx = s_transMatrix.col0.x * x + s_transMatrix.col1.x * y + s_transMatrix.col2.x * z + s_transMatrix.col3.x;
    const float ty = s_transMatrix.col0.y * x + s_transMatrix.col1.y * y + s_transMatrix.col2.y * z + s_transMatrix.col3.y;
    const float tz = s_transMatrix.col0.z * x + s_transMatrix.col1.z * y + s_transMatrix.col2.z * z + s_transMatrix.col3.z;

    dst->z = tz;
    if (tz > 0.0f) {
        const float invZ = theCamera.core.projDistance / tz;
        dst->x = tx * invZ * theCamera.core.screenXRatio * (1.0f / 256.0f);
        dst->y = -ty * invZ * theCamera.core.screenYRatio * (1.0f / 224.0f);
    } else {
        dst->x = 0.0f;
        dst->y = 0.0f;
    }
}

void TRANS_InvertMatrix(cdc::Matrix* out, const cdc::Matrix* in)
{
    // Rigid-body inverse matching retail 0x00402da0
    out->col0.x = in->col0.x;
    out->col0.y = in->col1.x;
    out->col0.z = in->col2.x;
    out->col0.w = 0.0f;

    out->col1.x = in->col0.y;
    out->col1.y = in->col1.y;
    out->col1.z = in->col2.y;
    out->col1.w = 0.0f;

    out->col2.x = in->col0.z;
    out->col2.y = in->col1.z;
    out->col2.z = in->col2.z;
    out->col2.w = 0.0f;

    const float tx = in->col3.x;
    const float ty = in->col3.y;
    const float tz = in->col3.z;
    out->col3.x = -(out->col0.x * tx + out->col1.x * ty + out->col2.x * tz);
    out->col3.y = -(out->col0.y * tx + out->col1.y * ty + out->col2.y * tz);
    out->col3.z = -(out->col0.z * tx + out->col1.z * ty + out->col2.z * tz);
    out->col3.w = 1.0f;
}

void Call_FX_Die(_FX_PRIM* prim, _FXTracker* fxTracker)
{
    FX_Die(prim, fxTracker);
}
#endif

// Fixed-point 12-bit trig (0..4095 -> 0..2*pi, output scaled by 4096)
// Retail 0x00402480 / 0x004024d0
int MATH3D_rcos(int angle)
{
    const float rad = static_cast<float>(angle & 0xfff) * (6.2831853071795864769f / 4096.0f);
    return static_cast<int>(std::cos(rad) * 4096.0f);
}

int MATH3D_rsin(int angle)
{
    const float rad = static_cast<float>(angle & 0xfff) * (6.2831853071795864769f / 4096.0f);
    return static_cast<int>(std::sin(rad) * 4096.0f);
}

// Retail 0x004357a0 / PDB FX_LoadAverageColI (ICF)
unsigned int FX_LoadAverageColI(unsigned int col0, unsigned int col1, int factor)
{
    const int inv = 4096 - factor;
    const unsigned int r = ((((col0 >> 0) & 0xffu) * static_cast<unsigned int>(inv) + ((col1 >> 0) & 0xffu) * static_cast<unsigned int>(factor)) >> 12) & 0xffu;
    const unsigned int g = ((((col0 >> 8) & 0xffu) * static_cast<unsigned int>(inv) + ((col1 >> 8) & 0xffu) * static_cast<unsigned int>(factor)) >> 12) & 0xffu;
    const unsigned int b = ((((col0 >> 16) & 0xffu) * static_cast<unsigned int>(inv) + ((col1 >> 16) & 0xffu) * static_cast<unsigned int>(factor)) >> 12) & 0xffu;
    const unsigned int a = ((((col0 >> 24) & 0xffu) * static_cast<unsigned int>(inv) + ((col1 >> 24) & 0xffu) * static_cast<unsigned int>(factor)) >> 12) & 0xffu;
    return r | (g << 8) | (b << 16) | (a << 24);
}

// Retail 0x00446550 / PDB 0x00447870 (PredatorUVConvertXY)
void PredatorUVConvertXY(DRAWVERTEX* v, float uOff, float vOff)
{
    float u = (v->x * 0.5f + uOff * (1.0f / 512.0f) + 0.5f) * s_predatorUScale;
    float vv = (v->y * 0.5f + vOff * (1.0f / 512.0f) + 0.5f) * s_predatorVScale;
    if (u > s_predatorUScale) {
        u = s_predatorUScale;
    }
    if (vv > s_predatorVScale) {
        vv = s_predatorVScale;
    }
    v->u = u;
    v->v = vv;
}

// Retail 0x00447530 / PDB 0x00448850 (Interp / InterpGrapple — ICF)
cdc::Vector3 Interp(float t, const cdc::Vector3& p0, const cdc::Vector3& p1, const cdc::Vector3& p2)
{
    const float tMinusHalf = t - 0.5f;
    const float tMinusOne = t - 1.0f;
    const float w0 = 2.0f * tMinusHalf * tMinusOne;
    const float w1 = -4.0f * t * tMinusOne;
    const float w2 = 2.0f * t * tMinusHalf;
    cdc::Vector3 out;
    out.x = p0.x * w0 + p1.x * w1 + p2.x * w2;
    out.y = p0.y * w0 + p1.y * w1 + p2.y * w2;
    out.z = p0.z * w0 + p1.z * w1 + p2.z * w2;
    out.w = 1.0f;
    return out;
}

// Retail 0x004476d0 / PDB 0x004489f0 (TransformSplitInstanceVertices)
void TransformSplitInstanceVertices(
    const FXMVertex* srcVerts,
    VertexPool* vpool,
    const FXModelLayout* model,
    const cdc::Matrix* worldToSplit,
    const cdc::Matrix* boneMatrices)
{
    if (model == nullptr || vpool == nullptr || srcVerts == nullptr || boneMatrices == nullptr) {
        return;
    }
    for (int segIdx = 0; segIdx < model->numSegments; ++segIdx) {
        const FXSegment& seg = model->segmentList[segIdx];
        if (seg.lastVertex < seg.firstVertex) {
            continue;
        }
        const cdc::Matrix segToSplit = (*worldToSplit) * boneMatrices[segIdx];
        for (int vi = seg.firstVertex; vi <= seg.lastVertex; ++vi) {
            const FXMVertex& mv = srcVerts[vi];
            const float x = static_cast<float>(mv.x);
            const float y = static_cast<float>(mv.y);
            const float z = static_cast<float>(mv.z);
            vpool->vertex[vi].x = segToSplit.col0.x * x + segToSplit.col1.x * y + segToSplit.col2.x * z + segToSplit.col3.x;
            vpool->vertex[vi].y = segToSplit.col0.y * x + segToSplit.col1.y * y + segToSplit.col2.y * z + segToSplit.col3.y;
            vpool->vertex[vi].z = segToSplit.col0.z * x + segToSplit.col1.z * y + segToSplit.col2.z * z + segToSplit.col3.z;
            vpool->vertex[vi].pad = 1.0f;
        }
    }
}

inline float Vec3Length(const cdc::Vector3& v)
{
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

// Retail 0x0044a4e0 / PDB 0x0044b800 (TransformFromZAxis)
void TransformFromZAxis(cdc::Matrix* out, const cdc::Vector3* zAxis)
{
    out->Identity();
    const float absX = std::fabs(zAxis->x);
    const float absY = std::fabs(zAxis->y);
    if (absX <= (1.0f / 1024.0f) && absY <= (1.0f / 1024.0f)) {
        if (zAxis->z < 0.0f) {
            out->col1.y = -1.0f;
            out->col2.z = -1.0f;
        }
        return;
    }

    cdc::Vector3 xAxis;
    xAxis.x = -zAxis->y;
    xAxis.y = zAxis->x;
    xAxis.z = 0.0f;
    xAxis.w = 0.0f;
    xAxis.Normalize3();

    cdc::Vector3 yAxis;
    yAxis.x = xAxis.z * zAxis->y - xAxis.y * zAxis->z;
    yAxis.y = -(xAxis.z * zAxis->x) - xAxis.x * zAxis->z;
    yAxis.z = xAxis.y * zAxis->x - xAxis.x * zAxis->y;
    yAxis.w = 0.0f;
    yAxis.Normalize3();

    // Basis matrix (rows/cols matching retail 0x0044a5c1..0x0044a5f4)
    out->col0.x = xAxis.x;
    out->col1.x = xAxis.y;
    out->col2.x = xAxis.z;
    out->col0.y = yAxis.x;
    out->col1.y = yAxis.y;
    out->col2.y = yAxis.z;
    out->col0.z = zAxis->x;
    out->col1.z = zAxis->y;
    out->col2.z = zAxis->z;

    // Extract XYZ Euler (order 0x15) and rebuild via Build_XYZOrder (0x004e0120 / 0x005decb0)
    const float sy = -out->col0.z;
    cdc::Euler euler;
    if (std::fabs(sy) < 0.99999f) {
        euler.y = std::asin(sy);
        euler.x = std::atan2(out->col1.z, out->col2.z);
        euler.z = std::atan2(out->col0.y, out->col0.x);
    } else {
        euler.y = (sy >= 0.0f) ? 1.57079632679f : -1.57079632679f;
        euler.x = std::atan2(-out->col2.y, out->col1.y);
        euler.z = 0.0f;
    }
    euler.w = 0.0f;
    out->Build_XYZOrder(euler);
}

// Retail 0x0044a630 / PDB 0x0044b950 (CalcWorldToSplitPlaneTransform)
void CalcWorldToSplitPlaneTransform(
    cdc::Matrix* out,
    const cdc::Vector3* normal,
    const cdc::Vector3* pointOnPlane)
{
    TransformFromZAxis(out, normal);
    const float nx = -pointOnPlane->x;
    const float ny = -pointOnPlane->y;
    const float nz = -pointOnPlane->z;
    out->col3.x = out->col0.x * nx + out->col1.x * ny + out->col2.x * nz;
    out->col3.y = out->col0.y * nx + out->col1.y * ny + out->col2.y * nz;
    out->col3.z = out->col0.z * nx + out->col1.z * ny + out->col2.z * nz;
    out->col3.w = 1.0f;
}

} // namespace

// External draw/engine entry points resolved by link/hook layer
extern void DRAW_DrawQuads(int blendMode, int tpageid, DRAWVERTEX* verts, int count);            // 0x00405e30
extern void DRAW_DrawSprites(int blendMode, int tpageid, DRAWSPRITE* sprites, int count);        // 0x00405fe0
extern void DRAW_DrawQuads2DForceSort(int blendMode, int tpageid, DRAWVERTEX* verts, int count, float sortZ); // 0x00406230
extern void DRAW_DrawTriangles(int blendMode, int tpageid, DRAWVERTEX* verts, int count);        // 0x00406630
extern void DRAW_DrawFSFX(cdc::RenderFSEffect* effect, float intensity);                         // 0x00406930
extern void DRAW_DrawQuads2D(int blendMode, int tpageid, DRAWVERTEX* verts, int count);          // 0x00406ae0
extern void DRAW_DrawQuads2DNoZbuffer(int blendMode, int tpageid, DRAWVERTEX* verts, int count); // 0x00406b10
extern int FX_GetTexture(Object* obj, int modelIdx, int texIdx);                                 // 0x004368f0
extern int INSTANCE_Query(Instance* instance, int query);                                        // 0x00455130
extern void INSTANCE_GetMarkerMatrix(Instance* instance, int markerId, cdc::Matrix* out, int flags); // 0x00425720

// ============================================================================
// Public Functions (game/fxdraw.obj — 29 PDB procs, 23,082 B)
// ============================================================================

// Retail 0x004462b0 / PDB 0x004475d0
float MATH3D_RandFloat(float minVal, float maxVal)
{
    const int r = MATH3D_rand();
    return static_cast<float>(r) * (maxVal - minVal) * (1.0f / 32767.0f) + minVal;
}

// Retail 0x004462f0 / PDB 0x00447610
void FXDRAW_DrawGlowQuad(
    DRAWVERTEX* center,
    float zOverride,
    float halfW,
    float halfH,
    float angle,
    unsigned int color,
    int tpageid,
    int scaleByScreenRatio,
    unsigned int blendMode,
    int noZBuffer)
{
    DRAWVERTEX quad[4];
    const float cx = center->x;
    const float cy = center->y;
    const float cz = center->z;

    quad[0].z = cz;
    quad[1].z = cz;
    quad[2].z = zOverride;
    quad[3].z = zOverride;

    quad[0].color = color;
    quad[1].color = color;
    quad[2].color = color;
    quad[3].color = color;

    const float s = std::sin(angle);
    const float c = std::cos(angle);

    float cw = c * halfW;
    float sw = s * halfW;
    float ch = c * halfH;
    float sh = s * halfH;

    if (scaleByScreenRatio != 0) {
        cw *= theCamera.core.screenFullXRatio;
        sh *= theCamera.core.screenFullXRatio;
        sw *= theCamera.core.screenFullYRatio;
        ch *= theCamera.core.screenFullYRatio;
    }

    quad[0].x = -cw - sh + cx;
    quad[0].y = ch - sw + cy;
    quad[0].u = 0.0f;
    quad[0].v = 1.0f;

    quad[1].x = cw - sh + cx;
    quad[1].y = ch + sw + cy;
    quad[1].u = 1.0f;
    quad[1].v = 1.0f;

    quad[2].x = sh - cw + cx;
    quad[2].y = -sw - ch + cy;
    quad[2].u = 0.0f;
    quad[2].v = 0.0f;

    quad[3].x = sh + cw + cx;
    quad[3].y = sw - ch + cy;
    quad[3].u = 1.0f;
    quad[3].v = 0.0f;

    if (noZBuffer != 0) {
        DRAW_DrawQuads2DNoZbuffer(static_cast<int>(blendMode), tpageid, quad, 1);
    } else {
        DRAW_DrawQuads2D(static_cast<int>(blendMode), tpageid, quad, 1);
    }
}

// Retail 0x00446490 / PDB 0x004477b0
void FXDRAW_DrawScreenPoly(int blendMode, unsigned int color, int /*sortPush*/)
{
    DRAWVERTEX quad[4];
    for (int i = 0; i < 4; ++i) {
        quad[i].color = color;
        quad[i].z = 16.0f;
        quad[i].u = 0.0f;
        quad[i].v = 0.0f;
    }

    quad[0].x = -1.0f;
    quad[0].y = -1.0f;
    quad[1].x = 1.0f;
    quad[1].y = -1.0f;
    quad[2].x = -1.0f;
    quad[2].y = 1.0f;
    quad[3].x = 1.0f;
    quad[3].y = 1.0f;

    DRAW_DrawQuads2D(blendMode == 1 ? 1 : 2, 0, quad, 1);
}

// Retail 0x004465d0 / PDB 0x004478f0
void FXDRAW_DrawSnow()
{
    int remaining = s_numSnowPrims;
    const float projSizeScale = theCamera.core.projDistance * 12.0f;
    const float minSizeScale = projSizeScale * (1.0f / 1024.0f);
    const int tpageid = FX_GetTexture(s_fxObject, 0, 3);

    TRANS_SetMatrix(&theCamera.core.wcTransformf);

    for (int i = 0; i < 512 && remaining > 0; ++i) {
        WeatherPrim& wp = s_weatherPrims[i];
        if (wp.life == 0) {
            continue;
        }
        --remaining;

        DRAWVERTEX center;
        if (wp.screen == 0) {
            const float sway = static_cast<float>(MATH3D_rcos(wp.angle)) * (1.0f / 128.0f);
            TRANS_TransToDrawVertex(
                &center,
                static_cast<float>(wp.x) + sway,
                static_cast<float>(wp.y) - sway,
                static_cast<float>(wp.z));
        } else {
            center.x = static_cast<float>(wp.x);
            center.y = static_cast<float>(wp.y);
            center.z = static_cast<float>(wp.z);
        }

        float size = (center.z <= 1024.0f) ? minSizeScale : (projSizeScale / center.z);
        size += 0.5f;
        if (size > 2.5f) {
            size = 2.5f;
        }

        if (center.y > 1.1f || center.y < -1.1f ||
            center.x > 1.1f || center.x < -1.1f ||
            center.z < 1024.0f || center.z > 12288.0f) {
            wp.z = wp.groundZ;
            continue;
        }

        float sizeX = size;
        if (wp.sizeX != 0) {
            float sx = static_cast<float>(wp.sizeX);
            if (sx > 127.0f) {
                sx = 255.0f - sx;
            }
            if (center.z < 1536.0f) {
                sx += (1536.0f - center.z) * 0.0625f;
                if (sx > 128.0f) {
                    sx = 128.0f;
                }
            } else if (sx < 16.0f) {
                sx = 16.0f;
            }
            sizeX = sx * size * (1.0f / 128.0f);
        }

        float sizeY = size;
        if (wp.sizeY != 0) {
            float sy = static_cast<float>(wp.sizeY);
            if (sy > 127.0f) {
                sy = 255.0f - sy;
            }
            if (center.z < 1536.0f) {
                sy += (1536.0f - center.z) * 0.0625f;
                if (sy > 128.0f) {
                    sy = 128.0f;
                }
            } else if (sy < 16.0f) {
                sy = 16.0f;
            }
            sizeY = sy * size * (1.0f / 128.0f);
        }

        const float halfW = sizeX * theCamera.core.screenXRatio * (1.0f / 256.0f);
        const float halfH = sizeY * theCamera.core.screenYRatio * (1.0f / 224.0f);

        int alpha = 64;
        const float heightAboveGround = static_cast<float>(wp.z - wp.groundZ);
        if (heightAboveGround < 128.0f) {
            alpha = static_cast<int>(heightAboveGround * 0.5f);
        }
        if (wp.life < 2) {
            alpha = (wp.life * alpha) / 2;
        } else {
            const int fade = 300 - wp.life;
            if (fade < 8) {
                alpha = (fade * alpha) / 8;
            }
        }
        const unsigned int col = (static_cast<unsigned int>(alpha) * 0x010101u) | 0x80000000u;

        DRAWVERTEX quad[4];
        quad[0].x = center.x + halfW;
        quad[0].y = center.y + halfH;
        quad[0].z = center.z;
        quad[0].color = col;
        quad[0].u = 0.0f;
        quad[0].v = 0.0f;

        quad[1].x = center.x - halfW;
        quad[1].y = center.y + halfH;
        quad[1].z = center.z;
        quad[1].color = col;
        quad[1].u = 1.0f;
        quad[1].v = 0.0f;

        quad[2].x = center.x + halfW;
        quad[2].y = center.y - halfH;
        quad[2].z = center.z;
        quad[2].color = col;
        quad[2].u = 0.0f;
        quad[2].v = 1.0f;

        quad[3].x = center.x - halfW;
        quad[3].y = center.y - halfH;
        quad[3].z = center.z;
        quad[3].color = col;
        quad[3].u = 1.0f;
        quad[3].v = 1.0f;

        DRAW_DrawQuads2D(1, tpageid, quad, 1);
    }
}

// Retail 0x00446a40 / PDB 0x00447d60
void FXDRAW_WaterFX(bool underwater)
{
    if (s_waterFXMode == 0) {
        return;
    }

    // Check camera underwater state (0x010fd708 flags & 0x18000, player water height)
    bool isUnderwater = false;
    if (underwater) {
        if (isUnderwater) {
            return;
        }
        isUnderwater = true;
    }

    // Read level water effect parameters from player's stream unit (when available)
    if (gameTrackerX.playerInstance == nullptr) {
        return;
    }

    // Default water distortion params matching retail grid layout (52x45 verts, 51x44 quads)
    const int kCols = 51; // 0x33
    const int kRows = 44; // 0x2c
    const float dt = gameTrackerX.timeMult * 2.0f;

    if (gameTrackerX.gameMode != 6) {
        s_waterPhase3 += dt * 0.0101f;
        s_waterPhase2 += dt * 0.0102f;
        s_waterPhase1 += dt * 0.0099f;
        s_waterPhase0 += dt * 0.0098f;
    }

    const unsigned int savedSeed = gRndSeed;
    gRndSeed = 0x4d2u; // 1234

    cdc::Allocator* alloc = cdc::Alloc::Default();
    if (alloc == nullptr) {
        gRndSeed = savedSeed;
        return;
    }

    const size_t gridVertsBytes = static_cast<size_t>((kCols + 1) * (kRows + 1)) * sizeof(DRAWVERTEX); // 0x12480
    const size_t quadVertsBytes = static_cast<size_t>(kCols * kRows * 4) * sizeof(DRAWVERTEX);         // 0x46200
    DRAWVERTEX* gridVerts = static_cast<DRAWVERTEX*>(alloc->Alloc(gridVertsBytes, cdc::kMemTagDefault));
    if (gridVerts == nullptr) {
        gRndSeed = savedSeed;
        return;
    }

    const unsigned int color = isUnderwater ? 0x80204060u : 0x80406080u;
    const float ampScale = 0.2f * 2.441406286379788e-05f;
    const float freqScale = 1.0f;
    const float jitterScale = 1.0f;
    const int tpageid = isUnderwater ? 0x4fe : 0x4fb;
    const int blendFlags = 0x201;

    DRAWVERTEX* dst = gridVerts;
    float baseV = 0.0f;
    for (int row = 0; row <= kRows; ++row) {
        const float yNdc = static_cast<float>(row) * (2.0f / static_cast<float>(kRows)) - 1.0f;
        float baseU = 0.0f;
        const float phaseY = baseV * freqScale + s_waterPhase2;

        for (int col = 0; col <= kCols; ++col) {
            const int r0 = MATH3D_rand() & 0xfff;
            const int r1 = MATH3D_rand() & 0xfff;
            const int r2 = (MATH3D_rand() & 0x7ff) + 0xa000;

            const float amp = static_cast<float>(r2) * ampScale;
            const float xNdc = static_cast<float>(col) * (2.0f / static_cast<float>(kCols)) - 1.0f;

            dst->x = xNdc;
            dst->y = yNdc;
            dst->z = 16.0f;
            dst->color = color;
            dst->u = baseU + std::sin(phaseY + static_cast<float>(r1) * jitterScale * 0.0015339808305725455f) * amp;
            dst->v = baseV + std::cos(baseU * freqScale + s_waterPhase3 + static_cast<float>(r0) * jitterScale * 0.0015339808305725455f) * amp;
            ++dst;
            baseU += (1.0f / static_cast<float>(kCols));
        }
        baseV += (1.0f / static_cast<float>(kRows));
    }

    DRAWVERTEX* quadVerts = static_cast<DRAWVERTEX*>(alloc->Alloc(quadVertsBytes, cdc::kMemTagDefault));
    if (quadVerts != nullptr) {
        DRAWVERTEX* qOut = quadVerts;
        const int stride = kCols + 1;
        for (int col = 0; col < kCols; ++col) {
            for (int row = 0; row < kRows; ++row) {
                const DRAWVERTEX* topRow = gridVerts + row * stride + col;
                const DRAWVERTEX* botRow = topRow + stride;
                qOut[0] = topRow[0];
                qOut[1] = topRow[1];
                qOut[2] = botRow[0];
                qOut[3] = botRow[1];
                qOut += 4;
            }
        }

        float sortZ = -1000000.0f;
        if (isUnderwater) {
            sortZ -= 500.0f;
        }
        DRAW_DrawQuads2DForceSort(blendFlags, tpageid, quadVerts, kCols * kRows, sortZ);
        alloc->Free(quadVerts);
    }

    alloc->Free(gridVerts);
    gRndSeed = savedSeed;
}

// Retail 0x00446f10 / PDB 0x00448230
void FXDRAW_Get_Rope_Edge_Points(
    DRAWVERTEX* p0,
    DRAWVERTEX* p1,
    DRAWVERTEX* p2,
    DRAWVERTEX* outLeft,
    DRAWVERTEX* outRight,
    float halfWidth,
    float zScale)
{
    const float dx = p2->x - p0->x;
    const float dy = p2->y - p0->y;
    const float len = std::sqrt(dx * dx + dy * dy);

    float nx = 0.0f;
    float ny = 0.0f;
    if (len > 0.0001220703125f) {
        const float scale = (halfWidth * zScale) / (len * p1->z);
        nx = -dy * scale * theCamera.core.screenXRatio * (1.0f / 256.0f);
        ny = dx * scale * theCamera.core.screenYRatio * (1.0f / 224.0f);
    }

    outLeft->x = p1->x - nx;
    outLeft->y = p1->y - ny;
    outLeft->z = p1->z;

    outRight->x = p1->x + nx;
    outRight->y = p1->y + ny;
    outRight->z = p1->z;
}

// Retail 0x00446fe0 / PDB 0x00448300
void FXDRAW_Add_Rope_Seg(cdc::Vector3* pt, ropeRenderInfo* info, int isLast)
{
    const int idx = info->currentPt;
    if (idx < 2) {
        info->ptCache[idx] = *pt;
        TRANS_TransToDrawVertexVec(&info->ps2PtCache[idx], pt);
        info->currentPt = idx + 1;
        return;
    }

    if (idx == 2) {
        info->ptCache[2] = *pt;
        TRANS_TransToDrawVertexVec(&info->ps2PtCache[2], pt);

        FXDRAW_Get_Rope_Edge_Points(
            &info->ps2PtCache[0],
            &info->ps2PtCache[0],
            &info->ps2PtCache[1],
            &info->quadPts[0],
            &info->quadPts[1],
            info->width,
            theCamera.core.projDistance);

        info->quadPts[0].v = info->baseV;
        info->quadPts[1].v = info->baseV;
        info->currentPt = 3;
    } else {
        info->ptCache[0] = info->ptCache[1];
        info->ptCache[1] = info->ptCache[2];
        info->ptCache[2] = *pt;

        info->ps2PtCache[0] = info->ps2PtCache[1];
        info->ps2PtCache[1] = info->ps2PtCache[2];
        TRANS_TransToDrawVertexVec(&info->ps2PtCache[2], pt);
    }

    const cdc::Vector3 diff = info->ptCache[1] - info->ptCache[0];
    const float segLen = Vec3Length(diff);
    const float nextV = info->baseV + segLen / info->lengthPerV;

    if (isLast != 0) {
        FXDRAW_Get_Rope_Edge_Points(
            &info->ps2PtCache[0],
            &info->ps2PtCache[1],
            &info->ps2PtCache[1],
            &info->quadPts[2],
            &info->quadPts[3],
            info->width,
            theCamera.core.projDistance);
    } else {
        FXDRAW_Get_Rope_Edge_Points(
            &info->ps2PtCache[0],
            &info->ps2PtCache[1],
            &info->ps2PtCache[2],
            &info->quadPts[2],
            &info->quadPts[3],
            info->width,
            theCamera.core.projDistance);
    }

    info->quadPts[2].v = nextV;
    info->quadPts[3].v = nextV;

    if (info->ps2PtCache[0].z > 20.0f && info->ps2PtCache[1].z > 20.0f) {
        int tex = info->tex;
        if (info->currentPt == 3 && info->texTop != 0) {
            tex = info->texTop;
        } else if (isLast != 0 && info->texBottom != 0) {
            tex = info->texBottom;
        }
        DRAW_DrawQuads2D(static_cast<int>(info->attr), tex, info->quadPts, 1);
    }

    info->quadPts[0] = info->quadPts[2];
    info->quadPts[1] = info->quadPts[3];
    info->baseV = nextV;
    ++info->currentPt;
}

// Retail 0x004472b0 / PDB 0x004485d0
void FXDRAW_ZipLine(
    RopeRenderParameters* introParams,
    RopeRenderParameters* objParams,
    Object* obj,
    cdc::Vector3* startPt,
    cdc::Vector3* endPt,
    cdc::Vector3* midPt)
{
    const RopeRenderParameters* p = (introParams != nullptr) ? introParams : objParams;
    const int texMainIdx = (p->renderTextureMain == -1) ? objParams->renderTextureMain : p->renderTextureMain;
    const int texTopIdx = (p->renderTextureTop == -1) ? objParams->renderTextureTop : p->renderTextureTop;
    const int texBotIdx = (p->renderTextureBottom == -1) ? objParams->renderTextureBottom : p->renderTextureBottom;
    const int modelIdx = (p->renderModel == -1) ? objParams->renderModel : p->renderModel;

    const float width = (p->renderWidth == -1.0f) ? objParams->renderWidth : p->renderWidth;
    const float lengthPerV = (p->renderLengthPerV == -1.0f) ? objParams->renderLengthPerV : p->renderLengthPerV;
    const float uWidth = (p->renderUWidth == -1.0f) ? objParams->renderUWidth : p->renderUWidth;
    const unsigned int color = ((p->renderColor & 0x00ffffffu) == 0) ? objParams->renderColor : p->renderColor;

    if ((color & 0xff000000u) == 0) {
        return;
    }

    ropeRenderInfo info;
    info.tex = FX_GetTexture(obj, modelIdx, texMainIdx);
    info.texTop = FX_GetTexture(obj, modelIdx, texTopIdx);
    info.texBottom = FX_GetTexture(obj, modelIdx, texBotIdx);
    info.attr = 0;
    info.width = width;
    info.baseV = 0.0f;
    info.lengthPerV = lengthPerV;
    info.currentPt = 0;

    if (uWidth != 0.0f) {
        const float u0 = theCamera.core.Rotation.z * 0.15915493667125702f;
        const float u1 = u0 - uWidth;
        info.quadPts[0].u = u0;
        info.quadPts[1].u = u1;
        info.quadPts[2].u = u0;
        info.quadPts[3].u = u1;
    } else {
        info.quadPts[0].u = 0.0f;
        info.quadPts[1].u = 1.0f;
        info.quadPts[2].u = 0.0f;
        info.quadPts[3].u = 1.0f;
    }

    for (int i = 0; i < 4; ++i) {
        info.quadPts[i].color = color;
    }

    TRANS_SetMatrix(&theCamera.core.wcTransformf);

    if (midPt != nullptr) {
        cdc::Vector3 q0 = Interp(0.25f, *startPt, *midPt, *endPt);
        cdc::Vector3 q1 = Interp(0.75f, *startPt, *midPt, *endPt);
        FXDRAW_Add_Rope_Seg(startPt, &info, 0);
        FXDRAW_Add_Rope_Seg(&q0, &info, 0);
        FXDRAW_Add_Rope_Seg(midPt, &info, 0);
        FXDRAW_Add_Rope_Seg(&q1, &info, 0);
        FXDRAW_Add_Rope_Seg(endPt, &info, 0);
        FXDRAW_Add_Rope_Seg(endPt, &info, 1);
    } else {
        cdc::Vector3 mid = (*startPt + *endPt) * 0.5f;
        FXDRAW_Add_Rope_Seg(startPt, &info, 0);
        FXDRAW_Add_Rope_Seg(&mid, &info, 0);
        FXDRAW_Add_Rope_Seg(endPt, &info, 0);
        FXDRAW_Add_Rope_Seg(endPt, &info, 1);
    }
}

// Retail 0x004475c0 / PDB 0x004488e0
void FXDRAW_ResetFSFX()
{
    s_fsfxCount = 0;
}

// Retail 0x004475d0 / PDB 0x004488f0
void FXDRAW_DrawFSFX(cdc::RenderFSEffect* effect, float intensity)
{
    if (s_fsfxCount < kMaxFSFXEntries) {
        s_fsfxQueue[s_fsfxCount].effect = effect;
        s_fsfxQueue[s_fsfxCount].intensity = intensity;
        ++s_fsfxCount;
    }
}

// Retail 0x00447600 / PDB 0x00448920
void FXDRAW_RenderFSFX()
{
    for (int i = 0; i < s_fsfxCount; ++i) {
        if (s_fsfxQueue[i].effect != nullptr) {
            DRAW_DrawFSFX(s_fsfxQueue[i].effect, s_fsfxQueue[i].intensity);
        }
    }
    s_fsfxCount = 0;
}

// Retail 0x00447850 / PDB 0x00448b70
void FXDRAW_Lightning(
    _FXLightning* lightning,
    cdc::Matrix* wcTransform,
    cdc::Matrix* /*instMatrix*/,
    cdc::Vector3* startPos,
    cdc::Vector3* endPos)
{
    if (lightning == nullptr || startPos == nullptr || endPos == nullptr) {
        return;
    }

    int numSegs = lightning->segs;
    if (numSegs <= 0) {
        return;
    }
    if (numSegs > 64) {
        numSegs = 64;
    }

    cdc::Vector3 segStart = *startPos;
    cdc::Vector3 segEnd = *endPos;

    // Optional tracer segment window along the bolt
    if (lightning->tracer_length > 0) {
        const float tEnd = lightning->tracerTime;
        const float tSpan = static_cast<float>(lightning->tracer_length) * (1.0f / 4096.0f);
        float t0 = tEnd - tSpan;
        float t1 = tEnd;
        if (t0 < 0.0f) {
            t0 = 0.0f;
        }
        if (t1 > 1.0f) {
            t1 = 1.0f;
        }
        if (t1 <= t0) {
            return;
        }
        const cdc::Vector3 fullDelta = segEnd - segStart;
        segEnd = segStart + fullDelta * t1;
        segStart = segStart + fullDelta * t0;
    }

    TRANS_SetMatrix(wcTransform);

    const float invSegs = 1.0f / static_cast<float>(numSegs);
    const cdc::Vector3 delta = segEnd - segStart;
    const float boltLen = Vec3Length(delta);
    if (boltLen < 0.0001220703125f) {
        return;
    }

    // Build orthonormal basis around bolt axis for sine/variation displacement
    cdc::Vector3 dir = delta * (1.0f / boltLen);
    cdc::Vector3 up;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 1.0f;
    up.w = 0.0f;
    if (std::fabs(dir.z) > 0.95f) {
        up.x = 1.0f;
        up.z = 0.0f;
    }
    cdc::Vector3 side1;
    side1.x = dir.y * up.z - dir.z * up.y;
    side1.y = dir.z * up.x - dir.x * up.z;
    side1.z = dir.x * up.y - dir.y * up.x;
    side1.w = 0.0f;
    side1.Normalize3();

    cdc::Vector3 side2;
    side2.x = dir.y * side1.z - dir.z * side1.y;
    side2.y = dir.z * side1.x - dir.x * side1.z;
    side2.z = dir.x * side1.y - dir.y * side1.x;
    side2.w = 0.0f;
    side2.Normalize3();

    // Generate projected spine vertices on scratchpad
    const uint32_t spineBytes = static_cast<uint32_t>(numSegs + 1) * sizeof(DRAWVERTEX);
    DRAWVERTEX* spine = static_cast<DRAWVERTEX*>(SCRATCHPAD_Alloc(spineBytes));

    int angle = static_cast<int>(lightning->deg);
    const int angleStep = static_cast<int>(lightning->deg_inc);
    const float sineAmp = static_cast<float>(lightning->sine_size);
    const float varAmp = static_cast<float>(lightning->variation);

    for (int i = 0; i <= numSegs; ++i) {
        const float frac = static_cast<float>(i) * invSegs;
        cdc::Vector3 p = segStart + delta * frac;

        if (i > 0 && i < numSegs) {
            const float envelope = std::sin(frac * 3.14159265358979323846f);
            const float sVal = static_cast<float>(MATH3D_rsin(angle)) * (1.0f / 4096.0f);
            const float cVal = static_cast<float>(MATH3D_rcos(angle)) * (1.0f / 4096.0f);
            const float disp1 = (sVal * sineAmp + MATH3D_RandFloat(-varAmp, varAmp)) * envelope;
            const float disp2 = (cVal * sineAmp + MATH3D_RandFloat(-varAmp, varAmp)) * envelope;
            p.x += side1.x * disp1 + side2.x * disp2;
            p.y += side1.y * disp1 + side2.y * disp2;
            p.z += side1.z * disp1 + side2.z * disp2;
        }

        TRANS_TransToDrawVertexVec(&spine[i], &p);
        angle = (angle + angleStep) & 0xfff;
    }

    const int blendCore = (lightning->predator_offset != 0) ? 0x82 : 1;
    const int blendGlow = 1;
    const float vTile = (lightning->textureTile > 0) ? static_cast<float>(lightning->textureTile) : 1.0f;
    const float projDist = theCamera.core.projDistance;

    // Helper lambda to emit a ribbon pass (core or glow)
    auto emitPass = [&](
        int16_t startW,
        int16_t endW,
        unsigned int col0,
        unsigned int col1,
        int baseTPage,
        int* beginTex,
        int* mainTex,
        int* endTex,
        int blendMode,
        bool isPredator)
    {
        if (startW == 0 && endW == 0) {
            return;
        }
        const uint32_t quadBytes = static_cast<uint32_t>(numSegs * 4) * sizeof(DRAWVERTEX);
        DRAWVERTEX* quads = static_cast<DRAWVERTEX*>(SCRATCHPAD_Alloc(quadBytes));
        int validQuads = 0;

        DRAWVERTEX prevL, prevR;
        bool hasPrev = false;

        for (int i = 0; i <= numSegs; ++i) {
            const float frac = static_cast<float>(i) * invSegs;
            const float halfW = static_cast<float>(startW) + static_cast<float>(endW - startW) * frac;
            const int prevIdx = (i > 0) ? (i - 1) : 0;
            const int nextIdx = (i < numSegs) ? (i + 1) : numSegs;

            DRAWVERTEX curL, curR;
            FXDRAW_Get_Rope_Edge_Points(
                &spine[prevIdx],
                &spine[i],
                &spine[nextIdx],
                &curL,
                &curR,
                halfW,
                projDist);

            unsigned int c = FX_LoadAverageColI(col0, col1, static_cast<int>(frac * 4096.0f));
            if (lightning->fade_edges != 0 && (i == 0 || i == numSegs)) {
                c &= 0x00ffffffu;
            }
            curL.color = c;
            curR.color = c;

            if (isPredator) {
                const float off = static_cast<float>(lightning->predator_offset * 2);
                PredatorUVConvertXY(&curL, off, off);
                PredatorUVConvertXY(&curR, off, off);
            } else {
                curL.u = 0.0f;
                curR.u = 1.0f;
                curL.v = frac * vTile;
                curR.v = frac * vTile;
            }

            if (hasPrev && spine[i - 1].z > 20.0f && spine[i].z > 20.0f) {
                DRAWVERTEX* q = quads + validQuads * 4;
                q[0] = prevL;
                q[1] = prevR;
                q[2] = curL;
                q[3] = curR;

                int segTex = baseTPage;
                if (i == 1 && beginTex != nullptr) {
                    segTex = *beginTex;
                } else if (i == numSegs && endTex != nullptr) {
                    segTex = *endTex;
                } else if (mainTex != nullptr) {
                    segTex = *mainTex;
                }

                if (beginTex != nullptr || endTex != nullptr) {
                    DRAW_DrawQuads2D(blendMode, segTex, q, 1);
                } else {
                    ++validQuads;
                }
            }

            prevL = curL;
            prevR = curR;
            hasPrev = true;
        }

        if (validQuads > 0) {
            const int tpage = (mainTex != nullptr) ? *mainTex : baseTPage;
            DRAW_DrawQuads2D(blendMode, tpage, quads, validQuads);
        }

        SCRATCHPAD_Free(quadBytes);
    };

    // Pass 1: Core lightning bolt
    emitPass(
        lightning->small_width != 0 ? lightning->small_width : lightning->width,
        lightning->small_endwidth != 0 ? lightning->small_endwidth : lightning->endwidth,
        lightning->color,
        lightning->endcolor,
        lightning->tpageid,
        lightning->begin_core_texturelist,
        lightning->main_core_texturelist,
        lightning->end_core_texturelist,
        blendCore,
        lightning->predator_offset != 0);

    // Pass 2: Optional outer glow
    if (lightning->glow_tpageid != 0 || lightning->main_glow_texturelist != nullptr) {
        emitPass(
            lightning->width,
            lightning->endwidth,
            lightning->glow_color,
            lightning->glow_endcolor,
            lightning->glow_tpageid,
            lightning->begin_glow_texturelist,
            lightning->main_glow_texturelist,
            lightning->end_glow_texturelist,
            blendGlow,
            false);
    }

    SCRATCHPAD_Free(spineBytes);
}

// Retail 0x00448c20 / PDB 0x00449f40
void FXDRAW_Draw_Particle_Ribbon(
    cdc::Matrix* /*wcTransform*/,
    FXParticleGen* gen,
    _FXTracker* fxTracker)
{
    const float halfProjDist = theCamera.core.projDistance * 0.5f;
    if (gen == nullptr || gen->prim_ptr == nullptr) {
        return;
    }

    _FX_PRIM* prim = gen->prim_ptr;
    int canDraw = 1;
    int hasBladeStart = 0;

    const unsigned int flagBits = gen->flag_bits;
    DRAWVERTEX* quad = static_cast<DRAWVERTEX*>(SCRATCHPAD_Alloc(0x200u));
    const unsigned int startColor = gen->currentStartColor;

    int blendMode;
    switch (gen->colorSizeList[0x0a] & 0x0fu) {
    case 1:
        blendMode = 2;
        break;
    case 4:
        blendMode = 3;
        break;
    case 5:
        blendMode = 4;
        break;
    default:
        blendMode = 1;
        break;
    }

    BaseInstance* inst = gen->header.fxInstance;
    const int startSeg = static_cast<int>(gen->startSegment);
    cdc::Matrix startMarkerMat;
    const cdc::Matrix* startMat = nullptr;
    if (startSeg < 0) {
        INSTANCE_GetMarkerMatrix(reinterpret_cast<Instance*>(inst), -startSeg, &startMarkerMat, 0);
        startMat = &startMarkerMat;
    } else {
        startMat = &inst->matrix[startSeg];
    }

    DRAWVERTEX prevCenter;
    if (gen->header.lifeTime == 0) {
        TRANS_TransToDrawVertex(&quad[0], prim->position.x, prim->position.y, prim->position.z);
        const unsigned int fadeCol = gen->currentStartColor & 0x00ffffffu;
        quad[0].color = fadeCol;
        quad[2].color = fadeCol;
        prevCenter = quad[0];
    } else if (gen->endSegment != static_cast<int8_t>(0x81) && (flagBits & 0x10000u) == 0) {
        hasBladeStart = 1;
        TRANS_TransToDrawVertex(&quad[0], startMat->col3.x, startMat->col3.y, startMat->col3.z);

        const int endSeg = static_cast<int>(gen->endSegment);
        cdc::Matrix endMarkerMat;
        const cdc::Matrix* endMat = nullptr;
        if (endSeg < 0) {
            INSTANCE_GetMarkerMatrix(reinterpret_cast<Instance*>(inst), -endSeg, &endMarkerMat, 0);
            endMat = &endMarkerMat;
        } else {
            endMat = &inst->matrix[endSeg];
        }

        TRANS_TransToDrawVertex(&quad[2], endMat->col3.x, endMat->col3.y, endMat->col3.z);
        quad[2].color = startColor;
        quad[0].color = startColor;

        cdc::Vector3 mid;
        mid.x = (startMat->col3.x + endMat->col3.x) * 0.5f + gen->lastStartingOffset.x;
        mid.y = (startMat->col3.y + endMat->col3.y) * 0.5f + gen->lastStartingOffset.y;
        mid.z = (startMat->col3.z + endMat->col3.z) * 0.5f + gen->lastStartingOffset.z;
        mid.w = 1.0f;
        TRANS_TransToDrawVertexVec(&prevCenter, &mid);

        if (gen->header.lifeTime == 0) {
            canDraw = 0;
        }
    } else {
        cdc::Vector3 startPos;
        startPos.x = startMat->col3.x + gen->lastStartingOffset.x;
        startPos.y = startMat->col3.y + gen->lastStartingOffset.y;
        startPos.z = startMat->col3.z + gen->lastStartingOffset.z;
        startPos.w = startMat->col3.w;
        TRANS_TransToDrawVertexVec(&prevCenter, &startPos);
        quad[0].color = gen->currentStartColor;
        quad[2].color = gen->currentStartColor;
    }

    quad[0].u = 0.0f;
    quad[0].v = 0.0f;
    quad[1].u = 0.0f;
    quad[1].v = 1.0f;
    quad[2].u = 1.0f;
    quad[2].v = 0.0f;
    quad[3].u = 1.0f;
    quad[3].v = 1.0f;

    int segIdx = 0;
    _FX_PRIM* prevPrim = nullptr;
    const bool axisX = (flagBits & 0x10u) != 0;
    const bool axisY = (flagBits & 0x20u) != 0;

    do {
        _FX_PRIM* nextPrim = static_cast<_FX_PRIM*>(prim->ptrs.raw);

        DRAWVERTEX targetProj;
        if (nextPrim != nullptr) {
            TRANS_TransToDrawVertexVec(&targetProj, &nextPrim->position);
        } else {
            TRANS_TransToDrawVertexVec(&targetProj, &prim->position);
        }

        float scaledWidth = halfProjDist * prim->v0.x;
        const unsigned int primColor = prim->color;
        if ((prim->flags & 0x80u) != 0 && prim->v0.y != 1.0f) {
            scaledWidth *= prim->v0.y;
        }

        float offX = 0.0f;
        float offY = 0.0f;
        if (axisX) {
            offX = scaledWidth / (targetProj.z * 320.0f);
            offY = 0.0f;
        } else if (axisY) {
            offX = 0.0f;
            offY = scaledWidth / (targetProj.z * 320.0f);
        } else {
            const float dx = targetProj.x - prevCenter.x;
            const float dy = targetProj.y - prevCenter.y;
            const float denom = std::sqrt(dx * dx + dy * dy) * targetProj.z * 320.0f;
            if (denom != 0.0f) {
                const float invDenom = 1.0f / denom;
                offX = dy * scaledWidth * invDenom;
                offY = dx * scaledWidth * invDenom;
            }
        }

        DRAWVERTEX curCenter;
        TRANS_TransToDrawVertexVec(&curCenter, &prim->position);

        quad[3].x = curCenter.x - offX;
        quad[3].y = curCenter.y + offY;
        quad[3].z = curCenter.z;
        quad[1].x = curCenter.x + offX;
        quad[1].y = curCenter.y - offY;
        quad[1].z = curCenter.z;
        quad[1].color = primColor;
        quad[3].color = primColor;

        if (segIdx == 0) {
            if (hasBladeStart != 0) {
                const int ax = static_cast<int>(quad[3].x - quad[2].x);
                const int by = static_cast<int>(quad[1].y - quad[0].y);
                const int bx = static_cast<int>(quad[1].x - quad[0].x);
                const int ay = static_cast<int>(quad[3].y - quad[2].y);
                if (ax * by - bx * ay < 0) {
                    const float tmpX = static_cast<float>(static_cast<int>(quad[0].x));
                    const float tmpY = static_cast<float>(static_cast<int>(quad[0].y));
                    const float tmpZ = static_cast<float>(static_cast<int>(quad[0].z));
                    quad[0].x = quad[2].x;
                    quad[0].y = quad[2].y;
                    quad[0].z = quad[2].z;
                    quad[2].x = tmpX;
                    quad[2].y = tmpY;
                    quad[2].z = tmpZ;
                }
            } else {
                quad[2].x = prevCenter.x - offX;
                quad[2].y = prevCenter.y + offY;
                quad[2].z = prevCenter.z;
                quad[0].x = prevCenter.x + offX;
                quad[0].y = prevCenter.y - offY;
                quad[0].z = prevCenter.z;
                quad[2].color = primColor;
                quad[0].color = primColor;
            }
        }

        if (canDraw != 0 && curCenter.z > 20.0f) {
            DRAW_DrawQuads2D(blendMode, static_cast<int>(prim->tpageid), quad, 1);
            canDraw = 1;
        } else {
            canDraw = (curCenter.z > 20.0f) ? 1 : 0;
        }

        if (prim->timeToLive == 0) {
            if (prevPrim != nullptr) {
                prevPrim->ptrs.raw = nextPrim;
            } else {
                gen->prim_ptr = nextPrim;
            }
            Call_FX_Die(prim, fxTracker);
        } else {
            prevPrim = prim;
        }

        prevCenter.x = curCenter.x;
        prevCenter.y = curCenter.y;
        prevCenter.z = curCenter.z;

        quad[2] = quad[3];
        quad[0] = quad[1];
        quad[2].u = 1.0f;
        quad[2].v = 0.0f;
        quad[0].u = 0.0f;
        quad[0].v = 0.0f;

        prim = nextPrim;
        ++segIdx;
    } while (prim != nullptr);

    SCRATCHPAD_Free(0x200u);
}

// Retail 0x00449270 / PDB 0x0044a590
void FXDRAW_DrawRain()
{
    int remaining = s_numRainPrims;
    if (remaining <= 0) {
        return;
    }

    TRANS_SetMatrix(&theCamera.core.wcTransformf);
    const int tpageid = FX_GetTexture(s_fxObject, 0, 2);

    for (int i = 0; i < 512 && remaining > 0; ++i) {
        const WeatherPrim& wp = s_weatherPrims[i];
        if (wp.life == 0) {
            continue;
        }
        --remaining;

        DRAWVERTEX topV, botV;
        TRANS_TransToDrawVertex(
            &topV,
            static_cast<float>(wp.x),
            static_cast<float>(wp.y),
            static_cast<float>(wp.z) + 128.0f);
        TRANS_TransToDrawVertex(
            &botV,
            static_cast<float>(wp.x),
            static_cast<float>(wp.y),
            static_cast<float>(wp.z));

        if (topV.z <= 20.0f || botV.z <= 20.0f || topV.z > 14336.0f) {
            continue;
        }

        const float halfW = (2.0f * theCamera.core.projDistance / botV.z) * theCamera.core.screenXRatio * (1.0f / 256.0f);
        const unsigned int topCol = 0x00808080u;
        const unsigned int botCol = 0x80808080u;

        DRAWVERTEX quad[4];
        quad[0].x = topV.x - halfW;
        quad[0].y = topV.y;
        quad[0].z = topV.z;
        quad[0].color = topCol;
        quad[0].u = 0.0f;
        quad[0].v = 0.0f;

        quad[1].x = topV.x + halfW;
        quad[1].y = topV.y;
        quad[1].z = topV.z;
        quad[1].color = topCol;
        quad[1].u = 1.0f;
        quad[1].v = 0.0f;

        quad[2].x = botV.x - halfW;
        quad[2].y = botV.y;
        quad[2].z = botV.z;
        quad[2].color = botCol;
        quad[2].u = 0.0f;
        quad[2].v = 1.0f;

        quad[3].x = botV.x + halfW;
        quad[3].y = botV.y;
        quad[3].z = botV.z;
        quad[3].color = botCol;
        quad[3].u = 1.0f;
        quad[3].v = 1.0f;

        DRAW_DrawQuads2D(1, tpageid, quad, 1);
    }
}

// Retail 0x00449440 / PDB 0x0044a760
void FXDRAW_DrawRingPoints(
    Model* modelPtr,
    VertexPool* vpool,
    cdc::Matrix* /*mat*/,
    int color,
    int type,
    int maxQuads)
{
    const FXModelLayout* model = reinterpret_cast<const FXModelLayout*>(modelPtr);
    if (model == nullptr || vpool == nullptr || model->numFaces <= 0 || maxQuads <= 0) {
        return;
    }

    const uint32_t quadBytes = static_cast<uint32_t>(maxQuads * 4) * sizeof(DRAWVERTEX);
    DRAWVERTEX* quads = static_cast<DRAWVERTEX*>(SCRATCHPAD_Alloc(quadBytes));
    int quadCount = 0;

    const float halfThickness = (type == 1) ? 4.0f : 3.0f;
    const unsigned int col = static_cast<unsigned int>(color);

    for (int fi = 0; fi < model->numFaces && quadCount < maxQuads; ++fi) {
        const FXMFace& face = model->faceList[fi];
        const VertexPool::Vtx& v0 = vpool->vertex[face.v0];
        const VertexPool::Vtx& v1 = vpool->vertex[face.v1];
        const VertexPool::Vtx& v2 = vpool->vertex[face.v2];

        // 3-bit sign mask against z = 0 plane (6-case jump table at 0x00449c40: masks 1..6)
        const int mask =
            ((v0.z >= 0.0f) ? 1 : 0) |
            ((v1.z >= 0.0f) ? 2 : 0) |
            ((v2.z >= 0.0f) ? 4 : 0);

        if (mask == 0 || mask == 7) {
            continue;
        }

        const VertexPool::Vtx* a0 = nullptr;
        const VertexPool::Vtx* b0 = nullptr;
        const VertexPool::Vtx* a1 = nullptr;
        const VertexPool::Vtx* b1 = nullptr;

        switch (mask - 1) {
        case 0: // mask 1: v0 >= 0, v1 < 0, v2 < 0
            a0 = &v0; b0 = &v1;
            a1 = &v0; b1 = &v2;
            break;
        case 1: // mask 2: v1 >= 0, v0 < 0, v2 < 0
            a0 = &v1; b0 = &v0;
            a1 = &v1; b1 = &v2;
            break;
        case 2: // mask 3: v0 >= 0, v1 >= 0, v2 < 0
            a0 = &v2; b0 = &v0;
            a1 = &v2; b1 = &v1;
            break;
        case 3: // mask 4: v2 >= 0, v0 < 0, v1 < 0
            a0 = &v2; b0 = &v0;
            a1 = &v2; b1 = &v1;
            break;
        case 4: // mask 5: v0 >= 0, v2 >= 0, v1 < 0
            a0 = &v1; b0 = &v0;
            a1 = &v1; b1 = &v2;
            break;
        case 5: // mask 6: v1 >= 0, v2 >= 0, v0 < 0
            a0 = &v0; b0 = &v1;
            a1 = &v0; b1 = &v2;
            break;
        default:
            continue;
        }

        const float dz0 = b0->z - a0->z;
        const float dz1 = b1->z - a1->z;
        if (std::fabs(dz0) < 1e-6f || std::fabs(dz1) < 1e-6f) {
            continue;
        }

        const float t0 = -a0->z / dz0;
        const float t1 = -a1->z / dz1;

        const float p0x = a0->x + (b0->x - a0->x) * t0;
        const float p0y = a0->y + (b0->y - a0->y) * t0;
        const float p1x = a1->x + (b1->x - a1->x) * t1;
        const float p1y = a1->y + (b1->y - a1->y) * t1;

        DRAWVERTEX* q = quads + quadCount * 4;
        TRANS_TransToDrawVertex(&q[0], p0x, p0y, -halfThickness);
        TRANS_TransToDrawVertex(&q[1], p1x, p1y, -halfThickness);
        TRANS_TransToDrawVertex(&q[2], p0x, p0y, halfThickness);
        TRANS_TransToDrawVertex(&q[3], p1x, p1y, halfThickness);

        if (q[0].z <= 20.0f || q[1].z <= 20.0f || q[2].z <= 20.0f || q[3].z <= 20.0f) {
            continue;
        }

        for (int k = 0; k < 4; ++k) {
            q[k].color = col;
            q[k].u = (k & 1) ? 1.0f : 0.0f;
            q[k].v = (k >= 2) ? 1.0f : 0.0f;
        }
        ++quadCount;
    }

    if (quadCount > 0) {
        DRAW_DrawQuads2D(1, 0, quads, quadCount);
    }

    SCRATCHPAD_Free(quadBytes);
}

// Retail 0x00449c60 / PDB 0x0044af80
void FXDRAW_DrawMiniParticles(FXMiniParticleSystem* sys)
{
    if (sys == nullptr || sys->activePrims <= 0) {
        return;
    }

    TRANS_SetMatrix(&theCamera.core.wcTransformf);

    const int maxCount = static_cast<int>(sys->numParticles);
    const uint32_t spriteBytes = static_cast<uint32_t>(sys->activePrims) * sizeof(DRAWSPRITE);
    DRAWSPRITE* sprites = static_cast<DRAWSPRITE*>(SCRATCHPAD_Alloc(spriteBytes));

    int outCount = 0;
    for (int i = 0; i < maxCount && outCount < sys->activePrims; ++i) {
        const FXMiniParticle& mp = sys->particles[i];
        if (mp.lifetime == 0) {
            continue;
        }

        DRAWSPRITE& sp = sprites[outCount];
        TRANS_TransToDrawSprite(
            &sp,
            sys->offset.x + static_cast<float>(mp.x),
            sys->offset.y + static_cast<float>(mp.y),
            sys->offset.z + static_cast<float>(mp.z));

        if (sp.z <= 20.0f) {
            continue;
        }

        sp.color = static_cast<int>(sys->color);
        sp.size = static_cast<float>(mp.size);
        ++outCount;
    }

    if (outCount > 0) {
        int blendMode = 1;
        switch (sys->transparencyType) {
        case 1: blendMode = 2; break;
        case 4: blendMode = 3; break;
        case 5: blendMode = 4; break;
        default: blendMode = 1; break;
        }
        DRAW_DrawSprites(blendMode, sys->tpageid, sprites, outCount);
    }

    SCRATCHPAD_Free(spriteBytes);
}

// Retail 0x00449ed0 / PDB 0x0044b1f0
void FXDRAW_Rope(
    RopeRenderParameters* introParams,
    RopeRenderParameters* objParams,
    Object* obj,
    ParticleString* ps,
    cdc::Vector3* p1,
    cdc::Vector3* p2)
{
    const RopeRenderParameters* p = (introParams != nullptr) ? introParams : objParams;
    const int texMainIdx = (p->renderTextureMain == -1) ? objParams->renderTextureMain : p->renderTextureMain;
    const int texTopIdx = (p->renderTextureTop == -1) ? objParams->renderTextureTop : p->renderTextureTop;
    const int texBotIdx = (p->renderTextureBottom == -1) ? objParams->renderTextureBottom : p->renderTextureBottom;
    const int modelIdx = (p->renderModel == -1) ? objParams->renderModel : p->renderModel;

    const float width = (p->renderWidth == -1.0f) ? objParams->renderWidth : p->renderWidth;
    const float lengthPerV = (p->renderLengthPerV == -1.0f) ? objParams->renderLengthPerV : p->renderLengthPerV;
    const float uWidth = (p->renderUWidth == -1.0f) ? objParams->renderUWidth : p->renderUWidth;
    const unsigned int color = ((p->renderColor & 0x00ffffffu) == 0) ? objParams->renderColor : p->renderColor;

    if ((color & 0xff000000u) == 0) {
        return;
    }

    ropeRenderInfo info;
    info.tex = FX_GetTexture(obj, modelIdx, texMainIdx);
    info.texTop = FX_GetTexture(obj, modelIdx, texTopIdx);
    info.texBottom = FX_GetTexture(obj, modelIdx, texBotIdx);
    info.attr = 0;
    info.width = width;
    info.baseV = 0.0f;
    info.lengthPerV = lengthPerV;
    info.currentPt = 0;

    if (uWidth != 0.0f) {
        const float u0 = theCamera.core.Rotation.z * 0.15915493667125702f;
        const float u1 = u0 - uWidth;
        info.quadPts[0].u = u0;
        info.quadPts[1].u = u1;
        info.quadPts[2].u = u0;
        info.quadPts[3].u = u1;
    } else {
        info.quadPts[0].u = 0.0f;
        info.quadPts[1].u = 1.0f;
        info.quadPts[2].u = 0.0f;
        info.quadPts[3].u = 1.0f;
    }

    for (int i = 0; i < 4; ++i) {
        info.quadPts[i].color = color;
    }

    TRANS_SetMatrix(&theCamera.core.wcTransformf);

    if (p1 != nullptr && p2 != nullptr) {
        cdc::Vector3 start = *p1;
        cdc::Vector3 dir = *p2 - *p1;
        const float dist = Vec3Length(dir);
        const int numSegs = 1 - static_cast<int>(dist * -0.0007812500116415322f);
        dir.Normalize3();
        const cdc::Vector3 step = dir * (dist / static_cast<float>(numSegs));
        cdc::Vector3 cur = start;
        cdc::Vector3 next = start + step;

        for (int s = 0; s < numSegs; ++s) {
            cdc::Vector3 mid = (cur + next) * 0.5f;
            FXDRAW_Add_Rope_Seg(&cur, &info, 0);
            FXDRAW_Add_Rope_Seg(&mid, &info, 0);
            FXDRAW_Add_Rope_Seg(&next, &info, 0);
            cur = next;
            next = next + step;
        }
        FXDRAW_Add_Rope_Seg(&cur, &info, 1);
        return;
    }

    const int n = ps->GetNumParticles();
    if (n == 2) {
        cdc::Vector3 a = ps->GetPosition(0);
        cdc::Vector3 b = ps->GetPosition(1);
        cdc::Vector3 mid = (a + b) * 0.5f;
        FXDRAW_Add_Rope_Seg(&a, &info, 0);
        FXDRAW_Add_Rope_Seg(&mid, &info, 0);
        FXDRAW_Add_Rope_Seg(&b, &info, 0);
        FXDRAW_Add_Rope_Seg(&b, &info, 1);
        return;
    }

    if (n < 3) {
        return;
    }

    for (int i = 0; i < n - 2; ++i) {
        cdc::Vector3 a = ps->GetPosition(i);
        cdc::Vector3 b = ps->GetPosition(i + 1);
        cdc::Vector3 c = ps->GetPosition(i + 2);
        cdc::Vector3 q1 = Interp(0.125f, a, b, c);
        cdc::Vector3 q2 = Interp(0.375f, a, b, c);
        FXDRAW_Add_Rope_Seg(&a, &info, 0);
        FXDRAW_Add_Rope_Seg(&q1, &info, 0);
        FXDRAW_Add_Rope_Seg(&q2, &info, 0);
    }

    {
        cdc::Vector3 a = ps->GetPosition(n - 3);
        cdc::Vector3 b = ps->GetPosition(n - 2);
        cdc::Vector3 c = ps->GetPosition(n - 1);
        cdc::Vector3 q3 = Interp(0.625f, a, b, c);
        cdc::Vector3 q4 = Interp(0.875f, a, b, c);
        FXDRAW_Add_Rope_Seg(&b, &info, 0);
        FXDRAW_Add_Rope_Seg(&q3, &info, 0);
        FXDRAW_Add_Rope_Seg(&q4, &info, 0);
        FXDRAW_Add_Rope_Seg(&c, &info, 0);
        FXDRAW_Add_Rope_Seg(&c, &info, 1);
    }
}

// Retail 0x0044a6c0 / PDB 0x0044b9e0
void FXDRAW_HalvePlaneGetRingPoints(
    Instance* inst,
    cdc::Matrix* wcTransform,
    VertexPool* vpool,
    _FXCutplane* cutplane)
{
    if (inst == nullptr || inst->matrix == nullptr || inst->object == nullptr || cutplane == nullptr) {
        return;
    }

    Model* model = inst->object->modelList[inst->currentRenderModel];
    const FXModelLayout* modelLayout = reinterpret_cast<const FXModelLayout*>(model);
    if (modelLayout == nullptr) {
        return;
    }

    cdc::Matrix splitToWorld;
    splitToWorld.Identity();

    // Select plane: cutplane->ringPlane if type == 1, else inst->splitPlane at +0x21c
    const int16_t* planeSrc = nullptr;
    int planeD = 0;
    if (cutplane->header.type == 1) {
        planeSrc = &cutplane->ringPlane.a;
        planeD = cutplane->ringPlane.d;
    } else {
        const uint8_t* instBytes = reinterpret_cast<const uint8_t*>(inst);
        planeSrc = reinterpret_cast<const int16_t*>(instBytes + 0x21c);
        planeD = *reinterpret_cast<const int*>(instBytes + 0x224);
    }

    cdc::Vector3 normal;
    normal.x = static_cast<float>(planeSrc[0]) * (1.0f / 4096.0f);
    normal.y = static_cast<float>(planeSrc[1]) * (1.0f / 4096.0f);
    normal.z = static_cast<float>(planeSrc[2]) * (1.0f / 4096.0f);
    normal.w = 0.0f;

    cdc::Vector3 ptOnPlane;
    const float dFloat = static_cast<float>(planeD);
    ptOnPlane.x = -(normal.x * dFloat);
    ptOnPlane.y = -(normal.y * dFloat);
    ptOnPlane.z = -(normal.z * dFloat);
    ptOnPlane.w = 1.0f;

    cdc::Matrix worldToSplit;
    CalcWorldToSplitPlaneTransform(&worldToSplit, &normal, &ptOnPlane);
    TRANS_InvertMatrix(&splitToWorld, &worldToSplit);

    TransformSplitInstanceVertices(
        modelLayout->vertexList,
        vpool,
        modelLayout,
        &worldToSplit,
        inst->matrix);

    cdc::Matrix ringMat;
    if ((cutplane->header.type & 0xfbu) != 0) {
        ringMat = (*wcTransform) * splitToWorld;
        TRANS_SetMatrix(&ringMat);
    }
    if ((cutplane->header.type & 0x04u) != 0) {
        TRANS_InvertMatrix(&ringMat, &worldToSplit);
    }

    const int maxQuads = (inst == gameTrackerX.playerInstance) ? 40 : 64;
    FXDRAW_DrawRingPoints(
        model,
        vpool,
        &ringMat,
        static_cast<int>(cutplane->currentColor),
        static_cast<int>(cutplane->header.type),
        maxQuads);
}

// Retail 0x0044a850 / PDB 0x0044bb70
void FXDRAW_DrawRing2(
    cdc::Matrix* wcTransform,
    const cdc::Vector3& pos,
    cdc::Matrix* ringMat,
    int r1,
    int r2,
    int r3,
    int h1,
    int h2,
    int h3,
    int predX,
    int predY,
    int zCheck,
    int color,
    int tpageid,
    _FXBlastringEffect* effect)
{
    const unsigned int edgeColor = static_cast<unsigned int>(color) & 0x00ffffffu;
    const unsigned int midColor = static_cast<unsigned int>(color);

    if (tpageid != 0) {
        r2 = r3;
    }

    const bool isPredator = (predX != 0 || predY != 0);
    float uvStep = 1.0f;
    float xScale = 1.0f;
    float yScale = 1.0f;
    int blendMode = 1;

    if (effect != nullptr) {
        xScale = effect->xScale;
        yScale = effect->yScale;
        uvStep = effect->uvScale * (1.0f / 32.0f);
        switch (effect->transparencyType) {
        case 1: blendMode = 2; break;
        case 4: blendMode = 3; break;
        case 5: blendMode = 4; break;
        default: blendMode = 1; break;
        }
        if (isPredator) {
            blendMode |= 0x80;
        }
    } else if (isPredator) {
        blendMode = 0x82;
    }

    const uint32_t bufSize = (tpageid != 0) ? 0x1080u : 0x2100u;
    DRAWVERTEX* verts = static_cast<DRAWVERTEX*>(SCRATCHPAD_Alloc(bufSize));

    const cdc::Vector3 viewPos = (*wcTransform) * pos;
    ringMat->col3.x = viewPos.x;
    ringMat->col3.y = viewPos.y;
    ringMat->col3.z = viewPos.z;
    ringMat->col3.w = 1.0f;
    TRANS_SetMatrix(ringMat);

    // Initial vertices at angle = 0
    const int c0 = static_cast<int>(static_cast<float>(MATH3D_rcos(0)) * xScale);
    const int s0 = static_cast<int>(static_cast<float>(MATH3D_rsin(0)) * yScale);

    const float fH1 = static_cast<float>(h1);
    const float fH2 = static_cast<float>(h2);
    const float fH3 = static_cast<float>(h3);

    TRANS_TransToDrawVertex(&verts[0], static_cast<float>((c0 * r1) >> 12), static_cast<float>((s0 * r1) >> 12), fH1);
    verts[0].color = edgeColor;

    const int midR = (tpageid != 0) ? r3 : r2;
    TRANS_TransToDrawVertex(&verts[2], static_cast<float>((c0 * midR) >> 12), static_cast<float>((s0 * midR) >> 12), fH2);
    verts[2].color = midColor;

    int predX2 = predX;
    int predY2 = predY;
    if (tpageid != 0) {
        if (isPredator) {
            predX2 = predX * 2;
            predY2 = predY * 2;
            PredatorUVConvertXY(&verts[0], static_cast<float>(predX2), static_cast<float>(predY2));
            PredatorUVConvertXY(&verts[2], static_cast<float>(predX2), static_cast<float>(predY2));
        }
    } else {
        verts[4] = verts[2];
        TRANS_TransToDrawVertex(&verts[6], static_cast<float>((c0 * r3) >> 12), static_cast<float>((s0 * r3) >> 12), fH3);
        verts[6].color = edgeColor;
    }

    if (zCheck == 0) {
        verts[0].z = 20.0f;
        verts[2].z = 20.0f;
        verts[4].z = 20.0f;
        verts[6].z = 20.0f;
    }

    int quadCount = 0;
    float curU = 0.0f;
    int angle = 0;
    DRAWVERTEX* curQuad = verts;

    for (int seg = 0; seg < 32; ++seg) {
        angle += 0x80;
        const int cs = static_cast<int>(static_cast<float>(MATH3D_rcos(angle)) * xScale);
        const int sn = static_cast<int>(static_cast<float>(MATH3D_rsin(angle)) * yScale);

        if (tpageid != 0) {
            TRANS_TransToDrawVertex(&curQuad[1], static_cast<float>((cs * r1) >> 12), static_cast<float>((sn * r1) >> 12), fH1);
            curQuad[1].color = edgeColor;

            TRANS_TransToDrawVertex(&curQuad[3], static_cast<float>((cs * r3) >> 12), static_cast<float>((sn * r3) >> 12), fH2);
            curQuad[3].color = midColor;

            if (zCheck == 0) {
                curQuad[1].z = 20.0f;
                curQuad[3].z = 20.0f;
            } else if (curQuad[0].z <= 20.0f || curQuad[1].z <= 20.0f || curQuad[2].z <= 20.0f || curQuad[3].z <= 20.0f) {
                continue;
            }

            if (isPredator) {
                PredatorUVConvertXY(&curQuad[1], static_cast<float>(predX2), static_cast<float>(predY2));
                PredatorUVConvertXY(&curQuad[3], static_cast<float>(predX2), static_cast<float>(predY2));
            } else {
                const float nextU = curU + uvStep;
                curQuad[0].u = curU;
                curQuad[1].u = nextU;
                curQuad[2].u = curU;
                curQuad[3].u = nextU;
                curQuad[0].v = 1.0f;
                curQuad[1].v = 1.0f;
                curQuad[2].v = 0.0f;
                curQuad[3].v = 0.0f;

                curU = nextU;
                while (curU <= 0.0f) {
                    curU += 1.0f;
                }
                while (curU >= 1.0f) {
                    curU -= 1.0f;
                }
            }

            curQuad[4] = curQuad[1];
            curQuad[6] = curQuad[3];
            curQuad += 4;
            ++quadCount;
        } else {
            TRANS_TransToDrawVertex(&curQuad[1], static_cast<float>((cs * r1) >> 12), static_cast<float>((sn * r1) >> 12), fH1);
            curQuad[1].color = edgeColor;

            TRANS_TransToDrawVertex(&curQuad[3], static_cast<float>((cs * r2) >> 12), static_cast<float>((sn * r2) >> 12), fH2);
            curQuad[3].color = midColor;

            curQuad[5] = curQuad[3];

            TRANS_TransToDrawVertex(&curQuad[7], static_cast<float>((cs * r3) >> 12), static_cast<float>((sn * r3) >> 12), fH3);
            curQuad[7].color = edgeColor;

            if (zCheck == 0) {
                curQuad[1].z = 20.0f;
                curQuad[3].z = 20.0f;
                curQuad[5].z = 20.0f;
                curQuad[7].z = 20.0f;
            } else if (
                curQuad[0].z <= 20.0f || curQuad[1].z <= 20.0f ||
                curQuad[2].z <= 20.0f || curQuad[3].z <= 20.0f ||
                curQuad[4].z <= 20.0f || curQuad[5].z <= 20.0f ||
                curQuad[6].z <= 20.0f || curQuad[7].z <= 20.0f) {
                continue;
            }

            curQuad[8] = curQuad[1];
            curQuad[10] = curQuad[3];
            curQuad[12] = curQuad[5];
            curQuad[14] = curQuad[7];
            curQuad += 8;
            ++quadCount;
        }
    }

    TRANS_SetMatrix(wcTransform);

    if (quadCount > 0) {
        if (tpageid != 0) {
            DRAW_DrawQuads2D(blendMode, tpageid, verts, quadCount);
        } else {
            DRAW_DrawQuads2D(blendMode, 0, verts, quadCount * 2);
        }
    }

    SCRATCHPAD_Free(bufSize);
}

// Retail 0x0044b450 / PDB 0x0044c770
void FXDRAW_Grapple()
{
    Instance* grapple = s_grappleInstance;
    if (grapple == nullptr || grapple->parent == nullptr) {
        return;
    }

    cdc::Vector3 endPos = grapple->position;
    bool useCtrlA = true;
    bool useCtrlB = true;

    const int tex = FX_GetTexture(s_fxObject, 0, 1);
    const unsigned int color = s_grappleColor | 0x80000000u;

    ropeRenderInfo info;
    info.tex = tex;
    info.texTop = tex;
    info.texBottom = tex;
    info.attr = 0;
    info.width = 5.0f;
    info.baseV = 0.0f;
    info.lengthPerV = 32.0f;
    info.currentPt = 0;

    const float u0 = theCamera.core.Rotation.z * 0.15915493667125702f;
    const float u1 = u0 - 0.6000000238418579f;
    info.quadPts[0].u = u0;
    info.quadPts[1].u = u1;
    info.quadPts[2].u = u0;
    info.quadPts[3].u = u1;
    for (int i = 0; i < 4; ++i) {
        info.quadPts[i].color = color;
    }

    cdc::Matrix mat5, mat7;
    mat5.Identity();
    INSTANCE_GetMarkerMatrix(grapple->parent, 5, &mat5, 0);
    cdc::Vector3 pt5;
    pt5.x = mat5.col3.x;
    pt5.y = mat5.col3.y;
    pt5.z = mat5.col3.z;
    pt5.w = mat5.col3.w;

    mat7.Identity();
    INSTANCE_GetMarkerMatrix(grapple->parent, 7, &mat7, 0);
    cdc::Vector3 pt7;
    pt7.x = mat7.col3.x;
    pt7.y = mat7.col3.y;
    pt7.z = mat7.col3.z;
    pt7.w = mat7.col3.w;

    cdc::Vector3 d5 = pt5 - grapple->position;
    d5.z *= 0.1f;
    cdc::Vector3 d7 = pt7 - grapple->position;
    d7.z *= 0.1f;

    cdc::Vector3 startPos = grapple->parent->position;

    const float d5Sq = d5.x * d5.x + d5.y * d5.y + d5.z * d5.z;
    const float d7Sq = d7.x * d7.x + d7.y * d7.y + d7.z * d7.z;

    cdc::Vector3 nearCtrl, farCtrl;
    if (d5Sq <= d7Sq) {
        nearCtrl = pt5;
        farCtrl = pt7;
    } else {
        nearCtrl = pt7;
        farCtrl = pt5;
    }

    if (INSTANCE_Query(grapple, 0xda) != 0) {
        useCtrlA = false;
        useCtrlB = false;
    }

    TRANS_SetMatrix(&theCamera.core.wcTransformf);

    if (useCtrlA && useCtrlB) {
        // Two-control-point curved grapple cable
        cdc::Vector3 p0 = Interp(0.25f, startPos, nearCtrl, farCtrl);
        cdc::Vector3 p1 = Interp(0.35f, startPos, nearCtrl, farCtrl);
        cdc::Vector3 p2 = Interp(0.425f, startPos, nearCtrl, farCtrl);
        cdc::Vector3 p3 = Interp(0.475f, startPos, nearCtrl, farCtrl);
        cdc::Vector3 p4 = Interp(0.625f, startPos, nearCtrl, farCtrl);
        cdc::Vector3 p5 = Interp(0.875f, startPos, nearCtrl, farCtrl);
        cdc::Vector3 p6 = Interp(0.6f, startPos, nearCtrl, endPos);

        FXDRAW_Add_Rope_Seg(&startPos, &info, 0);
        FXDRAW_Add_Rope_Seg(&p0, &info, 0);
        FXDRAW_Add_Rope_Seg(&p1, &info, 0);
        FXDRAW_Add_Rope_Seg(&p2, &info, 0);
        FXDRAW_Add_Rope_Seg(&p3, &info, 0);
        FXDRAW_Add_Rope_Seg(&p6, &info, 0);
        FXDRAW_Add_Rope_Seg(&p4, &info, 0);
        FXDRAW_Add_Rope_Seg(&p5, &info, 0);
        FXDRAW_Add_Rope_Seg(&nearCtrl, &info, 0);
        FXDRAW_Add_Rope_Seg(&farCtrl, &info, 0);
        FXDRAW_Add_Rope_Seg(&endPos, &info, 0);
        FXDRAW_Add_Rope_Seg(&endPos, &info, 1);
        return;
    }

    cdc::Vector3 midCtrl;
    if (useCtrlA) {
        midCtrl = nearCtrl;
    } else if (useCtrlB) {
        midCtrl = farCtrl;
    } else {
        const cdc::Vector3 diff = endPos - startPos;
        const float jitter = Vec3Length(diff) * 0.05f;
        cdc::Vector3 randOff;
        randOff.x = MATH3D_RandFloat(-jitter, jitter);
        randOff.y = MATH3D_RandFloat(-jitter, jitter);
        randOff.z = MATH3D_RandFloat(-jitter, jitter);
        randOff.w = 0.0f;
        midCtrl = startPos + diff * 0.5f + randOff;
    }

    cdc::Vector3 q0 = Interp(0.15f, startPos, midCtrl, endPos);
    cdc::Vector3 q1 = Interp(0.35f, startPos, midCtrl, endPos);
    cdc::Vector3 q2 = Interp(0.65f, startPos, midCtrl, endPos);
    cdc::Vector3 q3 = Interp(0.85f, startPos, midCtrl, endPos);

    FXDRAW_Add_Rope_Seg(&startPos, &info, 0);
    FXDRAW_Add_Rope_Seg(&q0, &info, 0);
    FXDRAW_Add_Rope_Seg(&q1, &info, 0);
    FXDRAW_Add_Rope_Seg(&midCtrl, &info, 0);
    FXDRAW_Add_Rope_Seg(&q2, &info, 0);
    FXDRAW_Add_Rope_Seg(&q3, &info, 0);
    FXDRAW_Add_Rope_Seg(&endPos, &info, 0);
    FXDRAW_Add_Rope_Seg(&endPos, &info, 1);
}

// Retail 0x0044bd40 / PDB 0x0044d060
void FXDRAW_DrawRing(
    cdc::Matrix* wcTransform,
    const cdc::Vector3& pos,
    cdc::Matrix* ringMat,
    int r1,
    int r2,
    int r3,
    int h1,
    int h2,
    int h3,
    int zCheck,
    int color,
    _FXBlastringEffect* effect)
{
    FXDRAW_DrawRing2(
        wcTransform,
        pos,
        ringMat,
        r1,
        r2,
        r3,
        h1,
        h2,
        h3,
        0,
        0,
        zCheck,
        color,
        0,
        effect);
}
