#ifndef GAME_PC_D3D_ISSE_H
#define GAME_PC_D3D_ISSE_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstdint>

// Retail: 0x0041a2f0 | PDB: 0x004192a0 (_TRANS_MulMatrix4f_ISSE, 118 B)
// Computes outMat = matB * matA (4x4 row-major matrix multiply; safe if outMat aliases matA or matB).
extern "C" void TRANS_MulMatrix4f_ISSE(
    const cdc::Matrix* matA,
    const cdc::Matrix* matB,
    cdc::Matrix* outMat);

// Retail: 0x0041a366 | PDB: 0x00419316 (_WriteTerrainIndices_ISSE, 157 B)
// Copies `count` 16-bit indices from `src` to `dst`, adding `offset` (mod 65536) to each index,
// and returns the advanced destination pointer (`dst + count`).
extern "C" uint16_t* WriteTerrainIndices_ISSE(
    const uint16_t* src,
    uint16_t* dst,
    uint32_t count,
    uint32_t offset);

#endif // GAME_PC_D3D_ISSE_H
