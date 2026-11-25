#include "game/pc/D3D/isse.h"

static bool s_isseEnabled = true;

bool ISSE_Init()
{
    s_isseEnabled = true;
    return s_isseEnabled;
}

void ISSE_TransformVerts(
    const cdc::Matrix* mat,
    const cdc::Vector3* srcVerts,
    cdc::Vector3* dstVerts,
    int vertCount)
{
    if (!mat || !srcVerts || !dstVerts || vertCount <= 0) {
        return;
    }
    for (int i = 0; i < vertCount; ++i) {
        const cdc::Vector3& v = srcVerts[i];
        dstVerts[i].x = mat->col0.x * v.x + mat->col1.x * v.y + mat->col2.x * v.z + mat->col3.x;
        dstVerts[i].y = mat->col0.y * v.x + mat->col1.y * v.y + mat->col2.y * v.z + mat->col3.y;
        dstVerts[i].z = mat->col0.z * v.x + mat->col1.z * v.y + mat->col2.z * v.z + mat->col3.z;
        dstVerts[i].w = 1.0f;
    }
}

void ISSE_SkinVerts(
    const cdc::Matrix* matrices,
    const void* srcVerts,
    void* dstVerts,
    int vertCount)
{
    (void)matrices;
    (void)srcVerts;
    (void)dstVerts;
    (void)vertCount;
}
