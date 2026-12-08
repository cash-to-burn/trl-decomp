#include "game/pc/transform.h"

#include <cmath>
#include <cstring>

namespace {

#ifdef TRL_USE_RETAIL_GLOBALS

inline float& ProjDistance() {
    return *reinterpret_cast<float*>(0x00f11c4cu);
}
inline int32_t& NearClipBits2D() {
    return *reinterpret_cast<int32_t*>(0x00f11c54u);
}
inline int32_t& NearClipBits2DV4() {
    return *reinterpret_cast<int32_t*>(0x00f11c58u);
}
inline cdc::Matrix& CurrentTransformMatrix() {
    return *reinterpret_cast<cdc::Matrix*>(0x00f3c500u);
}

#else

static float s_projDistance = 512.0f;
static int32_t s_nearClipBits2D = 0x3f800000;
static int32_t s_nearClipBits2DV4 = 0x3f800000;
static cdc::Matrix s_currentTransformMatrix;

inline float& ProjDistance() { return s_projDistance; }
inline int32_t& NearClipBits2D() { return s_nearClipBits2D; }
inline int32_t& NearClipBits2DV4() { return s_nearClipBits2DV4; }
inline cdc::Matrix& CurrentTransformMatrix() { return s_currentTransformMatrix; }

#endif

inline float FloatBitsAsInt(float f) {
    return f;
}

inline int32_t ReinterpretFloatBits(float f) {
    int32_t bits = 0;
    std::memcpy(&bits, &f, sizeof(bits));
    return bits;
}

} // namespace

// Retail: 0x004026f0 | PDB: 0x00402c60
void TRANS_SetProjectionDistance(float dist) {
    ProjDistance() = dist;
}

// Retail: 0x00402700 | PDB: 0x00402c70
void TRANS_SetTransformMatrixf(cdc::Matrix* mat) {
    CurrentTransformMatrix() = *mat;
}

// Retail: 0x00402700 (ICF) | PDB: 0x00402c70
void TRANS_SetStandardTransformMatrixf(cdc::Matrix* mat) {
    CurrentTransformMatrix() = *mat;
}

// Retail: 0x00402710 | PDB: 0x00402c80
cdc::Vector3* TRANS_RotTransPersVectorf(const cdc::Vector3* vIn, cdc::Vector3* vOut) {
    const float* m = reinterpret_cast<const float*>(&CurrentTransformMatrix());
    const float x = vIn->x;
    const float y = vIn->y;
    const float z = vIn->z;

    vOut->x = m[0] * x + m[4] * y + m[8] * z + m[12];
    vOut->y = m[1] * x + m[5] * y + m[9] * z + m[13];
    const float tz = m[2] * x + m[6] * y + m[10] * z + m[14];
    vOut->z = tz;

    if (tz != 0.0f) {
        const float invZ = 1.0f / tz;
        const float pd = ProjDistance();
        vOut->x = pd * vOut->x * invZ + 256.0f;
        vOut->y = pd * vOut->y * invZ + 224.0f;
    }
    return vOut;
}

// Retail: 0x004027e0 | PDB: 0x00402d50
void TRANS_DisplaceMatrixf(cdc::Matrix* mat, const cdc::Vector3* offset) {
    float* m = reinterpret_cast<float*>(mat);
    const float ox = offset->x;
    const float oy = offset->y;
    const float oz = offset->z;

    m[12] += m[0] * ox + m[4] * oy + m[8] * oz;
    m[13] += m[1] * ox + m[5] * oy + m[9] * oz;
    m[14] += m[2] * ox + m[6] * oy + m[10] * oz;
    m[15] += m[3] * ox + m[7] * oy + m[11] * oz;
}

// Retail: 0x00402860 | PDB: 0x00402dd0
void TRANS_LoadAverageShort12(const int16_t* a, const int16_t* b,
                              int weightA, int weightB, int16_t* out) {
    out[0] = static_cast<int16_t>((static_cast<int>(a[0]) * weightA + static_cast<int>(b[0]) * weightB) >> 12);
    out[1] = static_cast<int16_t>((static_cast<int>(a[1]) * weightA + static_cast<int>(b[1]) * weightB) >> 12);
    out[2] = static_cast<int16_t>((static_cast<int>(a[2]) * weightA + static_cast<int>(b[2]) * weightB) >> 12);
}

// Retail: 0x004028c0 | PDB: 0x00402e30
void TRANS_TransToDrawVertex2D(DRAWVERTEX* dst, float x, float y, float z) {
    const float* m = reinterpret_cast<const float*>(&CurrentTransformMatrix());
    dst->x = m[0] * x + m[4] * y + m[8] * z + m[12];
    dst->y = m[1] * x + m[5] * y + m[9] * z + m[13];
    const float tz = m[2] * x + m[6] * y + m[10] * z + m[14];
    dst->z = tz;

    if (ReinterpretFloatBits(tz) >= NearClipBits2D()) {
        const float invZ = 1.0f / tz;
        const float pd = ProjDistance();
        dst->x = 2.0f * (pd * (1.0f / 512.0f) * dst->x * invZ);
        dst->y = 2.0f * (pd * (1.0f / 448.0f) * dst->y * invZ);
    }
}

// Retail: 0x00402990 | PDB: 0x00402f00
void TRANS_TransToDrawVertex2DV4f(DRAWVERTEX* dst, const cdc::Vector* v) {
    const float* m = reinterpret_cast<const float*>(&CurrentTransformMatrix());
    const float x = v->x;
    const float y = v->y;
    const float z = v->z;
    dst->x = m[0] * x + m[4] * y + m[8] * z + m[12];
    dst->y = m[1] * x + m[5] * y + m[9] * z + m[13];
    const float tz = m[2] * x + m[6] * y + m[10] * z + m[14];
    dst->z = tz;

    if (ReinterpretFloatBits(tz) >= NearClipBits2DV4()) {
        const float invZ = 1.0f / tz;
        const float pd = ProjDistance();
        dst->x = 2.0f * (pd * (1.0f / 512.0f) * dst->x * invZ);
        dst->y = 2.0f * (pd * (1.0f / 448.0f) * dst->y * invZ);
    }
}

// Retail: 0x00402a50 | PDB: 0x00402fc0
void TRANS_TransToDrawVertex(DRAWVERTEX* dst, float x, float y, float z) {
    const float* m = reinterpret_cast<const float*>(&CurrentTransformMatrix());
    dst->x = m[0] * x + m[4] * y + m[8] * z + m[12];
    dst->y = m[1] * x + m[5] * y + m[9] * z + m[13];
    dst->z = m[2] * x + m[6] * y + m[10] * z + m[14];
}

// Retail: 0x00402ae0 | PDB: 0x00403050
void TRANS_TransToDrawVertexV4f(DRAWVERTEX* dst, const cdc::Vector* v) {
    const float* m = reinterpret_cast<const float*>(&CurrentTransformMatrix());
    const float x = v->x;
    const float y = v->y;
    const float z = v->z;
    dst->x = m[0] * x + m[4] * y + m[8] * z + m[12];
    dst->y = m[1] * x + m[5] * y + m[9] * z + m[13];
    dst->z = m[2] * x + m[6] * y + m[10] * z + m[14];
}

// Retail: 0x00402b60 | PDB: 0x004030d0
void TRANS_RotMatrixZYXf(const cdc::Vector3* euler, cdc::Matrix* out) {
    const float cx = std::cos(euler->x);
    const float cy = std::cos(euler->y);
    const float cz = std::cos(euler->z);
    const float sx = std::sin(euler->x);
    const float sy = std::sin(euler->y);
    const float sz = std::sin(euler->z);

    float* m = reinterpret_cast<float*>(out);
    m[0] = cz * cy;
    m[1] = sz * cy;
    m[2] = -sy;
    m[3] = 0.0f;

    m[4] = sy * sx * cz - sz * cx;
    m[5] = sz * sy * sx + cz * cx;
    m[6] = sx * cy;
    m[7] = 0.0f;

    m[8] = sy * cz * cx + sz * sx;
    m[9] = sz * sy * cx - cz * sx;
    m[10] = cy * cx;
    m[11] = 0.0f;
    m[15] = 1.0f;
}

// Retail: 0x00402c00 | PDB: 0x00403170
void TRANS_ScaleMatrixf(cdc::Matrix* mat, const cdc::Vector3* scale) {
    float* m = reinterpret_cast<float*>(mat);
    const float sx = scale->x;
    const float sy = scale->y;
    const float sz = scale->z;

    m[0] *= sx; m[1] *= sx; m[2] *= sx;
    m[4] *= sy; m[5] *= sy; m[6] *= sy;
    m[8] *= sz; m[9] *= sz; m[10] *= sz;
}

// Retail: 0x00402c60 | PDB: 0x004031d0
void TRANS_NormalizeMatrixf(cdc::Matrix* out, const cdc::Matrix* in) {
    *out = *in;
    const float* s = reinterpret_cast<const float*>(in);
    const float len0 = std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
    const float len1 = std::sqrt(s[4] * s[4] + s[5] * s[5] + s[6] * s[6]);
    const float len2 = std::sqrt(s[8] * s[8] + s[9] * s[9] + s[10] * s[10]);

    cdc::Vector3 invScale;
    invScale.x = 1.0f / len0;
    invScale.y = 1.0f / len1;
    invScale.z = 1.0f / len2;
    TRANS_ScaleMatrixf(out, &invScale);
}

// Retail: 0x00402da0 | PDB: 0x00403310
void TRANS_InvertTransformf(cdc::Matrix* out, const cdc::Matrix* in) {
    cdc::Matrix norm;
    TRANS_NormalizeMatrixf(&norm, in);

    const float* n = reinterpret_cast<const float*>(&norm);
    float* o = reinterpret_cast<float*>(out);

    o[0] = n[0]; o[4] = n[1]; o[8]  = n[2];
    o[1] = n[4]; o[5] = n[5]; o[9]  = n[6];
    o[2] = n[8]; o[6] = n[9]; o[10] = n[10];
    o[3] = n[3]; o[7] = n[7]; o[11] = n[11];

    const float* s = reinterpret_cast<const float*>(in);
    const float nx = -s[12];
    const float ny = -s[13];
    const float nz = -s[14];

    o[12] = nx * o[0] + ny * o[4] + nz * o[8];
    o[13] = nx * o[1] + ny * o[5] + nz * o[9];
    o[14] = nx * o[2] + ny * o[6] + nz * o[10];
    o[15] = 1.0f;
}

// Retail: 0x00402e90 | PDB: 0x00403400
void TRANS_BuildWeightedMatrix(const cdc::Matrix* a, const cdc::Matrix* b,
                               cdc::Matrix* out, float weight) {
    const float w0 = 1.0f - weight;
    const float* fa = reinterpret_cast<const float*>(a);
    const float* fb = reinterpret_cast<const float*>(b);
    float* fo = reinterpret_cast<float*>(out);

    for (int row = 0; row < 4; ++row) {
        const int base = row * 4;
        fo[base + 0] = w0 * fa[base + 0] + weight * fb[base + 0];
        fo[base + 1] = w0 * fa[base + 1] + weight * fb[base + 1];
        fo[base + 2] = w0 * fa[base + 2] + weight * fb[base + 2];
        fo[base + 3] = (row == 3) ? 1.0f : 0.0f;
    }
}

// Retail: 0x00402f90 | PDB: 0x00403500
void TRANS_ApplyWeightedOffset(cdc::Matrix* out, const cdc::Matrix* rot,
                               const cdc::Vector3* offset, float weight) {
    const float* r = reinterpret_cast<const float*>(rot);
    float* o = reinterpret_cast<float*>(out);
    const float ox = offset->x;
    const float oy = offset->y;
    const float oz = offset->z;

    o[12] += (r[0] * ox + r[4] * oy + r[8] * oz) * weight;
    o[13] += (r[1] * ox + r[5] * oy + r[9] * oz) * weight;
    o[14] += (r[2] * ox + r[6] * oy + r[10] * oz) * weight;
}

// Retail: 0x00403000 | PDB: 0x00403570
void TRANS_LoadAveragef(const cdc::Vector3* a, const cdc::Vector3* b,
                        float weightA, cdc::Vector3* out) {
    const float weightB = 1.0f - weightA;
    out->x = weightA * a->x + weightB * b->x;
    out->y = weightA * a->y + weightB * b->y;
    out->z = weightA * a->z + weightB * b->z;
}

// PDB: 0x004035c0
void TRANS_RotMatrixZf(float angle, cdc::Matrix* out) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    float* m = reinterpret_cast<float*>(out);

    m[0] = c;    m[1] = s;    m[2] = 0.0f; m[3] = 0.0f;
    m[4] = -s;   m[5] = c;    m[6] = 0.0f; m[7] = 0.0f;
    m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f; m[11] = 0.0f;
    m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
}
