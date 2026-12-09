#include "game/pc/D3D/isse.h"

// Retail: 0x0041a2f0 | PDB: 0x004192a0 (_TRANS_MulMatrix4f_ISSE)
extern "C" void TRANS_MulMatrix4f_ISSE(
    const cdc::Matrix* matA,
    const cdc::Matrix* matB,
    cdc::Matrix* outMat)
{
    const float* a = &matA->col0.x;
    const float* b = &matB->col0.x;
    float* out = &outMat->col0.x;

    // Load all 4 rows of matA upfront (matching retail xmm4..xmm7 so aliasing outMat == matA is safe).
    const float a00 = a[0],  a01 = a[1],  a02 = a[2],  a03 = a[3];
    const float a10 = a[4],  a11 = a[5],  a12 = a[6],  a13 = a[7];
    const float a20 = a[8],  a21 = a[9],  a22 = a[10], a23 = a[11];
    const float a30 = a[12], a31 = a[13], a32 = a[14], a33 = a[15];

    for (int row = 0; row < 4; ++row) {
        const float b0 = b[row * 4 + 0];
        const float b1 = b[row * 4 + 1];
        const float b2 = b[row * 4 + 2];
        const float b3 = b[row * 4 + 3];

        out[row * 4 + 0] = b0 * a00 + b1 * a10 + b2 * a20 + b3 * a30;
        out[row * 4 + 1] = b0 * a01 + b1 * a11 + b2 * a21 + b3 * a31;
        out[row * 4 + 2] = b0 * a02 + b1 * a12 + b2 * a22 + b3 * a32;
        out[row * 4 + 3] = b0 * a03 + b1 * a13 + b2 * a23 + b3 * a33;
    }
}

// Retail: 0x0041a366 | PDB: 0x00419316 (_WriteTerrainIndices_ISSE)
extern "C" uint16_t* WriteTerrainIndices_ISSE(
    const uint16_t* src,
    uint16_t* dst,
    uint32_t count,
    uint32_t offset)
{
    const uint16_t off16 = static_cast<uint16_t>(offset);
    for (uint32_t i = 0; i < count; ++i) {
        dst[i] = static_cast<uint16_t>(src[i] + off16);
    }
    return dst + count;
}
