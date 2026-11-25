#ifndef GAME_PC_D3D_ISSE_H
#define GAME_PC_D3D_ISSE_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstdint>

bool ISSE_Init();
void ISSE_TransformVerts(
    const cdc::Matrix* mat,
    const cdc::Vector3* srcVerts,
    cdc::Vector3* dstVerts,
    int vertCount);
void ISSE_SkinVerts(
    const cdc::Matrix* matrices,
    const void* srcVerts,
    void* dstVerts,
    int vertCount);

#endif // GAME_PC_D3D_ISSE_H
