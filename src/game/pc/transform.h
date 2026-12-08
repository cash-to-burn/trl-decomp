#ifndef GAME_PC_TRANSFORM_H
#define GAME_PC_TRANSFORM_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/fxdraw.h"

#include <cstdint>

// Retail: 0x004026f0 | PDB: 0x00402c60
void TRANS_SetProjectionDistance(float dist);

// Retail: 0x00402700 | PDB: 0x00402c70
void TRANS_SetTransformMatrixf(cdc::Matrix* mat);

// Retail: 0x00402700 (ICF) | PDB: 0x00402c70
void TRANS_SetStandardTransformMatrixf(cdc::Matrix* mat);

// Retail: 0x00402710 | PDB: 0x00402c80
cdc::Vector3* TRANS_RotTransPersVectorf(const cdc::Vector3* vIn, cdc::Vector3* vOut);

// Retail: 0x004027e0 | PDB: 0x00402d50
void TRANS_DisplaceMatrixf(cdc::Matrix* mat, const cdc::Vector3* offset);

// Retail: 0x00402860 | PDB: 0x00402dd0
void TRANS_LoadAverageShort12(const int16_t* a, const int16_t* b,
                              int weightA, int weightB, int16_t* out);

// Retail: 0x004028c0 | PDB: 0x00402e30
void TRANS_TransToDrawVertex2D(DRAWVERTEX* dst, float x, float y, float z);

// Retail: 0x00402990 | PDB: 0x00402f00
void TRANS_TransToDrawVertex2DV4f(DRAWVERTEX* dst, const cdc::Vector* v);

// Retail: 0x00402a50 | PDB: 0x00402fc0
void TRANS_TransToDrawVertex(DRAWVERTEX* dst, float x, float y, float z);

// Retail: 0x00402ae0 | PDB: 0x00403050
void TRANS_TransToDrawVertexV4f(DRAWVERTEX* dst, const cdc::Vector* v);

// Retail: 0x00402b60 | PDB: 0x004030d0
void TRANS_RotMatrixZYXf(const cdc::Vector3* euler, cdc::Matrix* out);

// Retail: 0x00402c00 | PDB: 0x00403170
void TRANS_ScaleMatrixf(cdc::Matrix* mat, const cdc::Vector3* scale);

// Retail: 0x00402c60 | PDB: 0x004031d0
void TRANS_NormalizeMatrixf(cdc::Matrix* out, const cdc::Matrix* in);

// Retail: 0x00402da0 | PDB: 0x00403310
void TRANS_InvertTransformf(cdc::Matrix* out, const cdc::Matrix* in);

// Retail: 0x00402e90 | PDB: 0x00403400
void TRANS_BuildWeightedMatrix(const cdc::Matrix* a, const cdc::Matrix* b,
                               cdc::Matrix* out, float weight);

// Retail: 0x00402f90 | PDB: 0x00403500
void TRANS_ApplyWeightedOffset(cdc::Matrix* out, const cdc::Matrix* rot,
                               const cdc::Vector3* offset, float weight);

// Retail: 0x00403000 | PDB: 0x00403570
void TRANS_LoadAveragef(const cdc::Vector3* a, const cdc::Vector3* b,
                        float weightA, cdc::Vector3* out);

// PDB: 0x004035c0
void TRANS_RotMatrixZf(float angle, cdc::Matrix* out);

#endif // GAME_PC_TRANSFORM_H
