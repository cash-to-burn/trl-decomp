#include "game/pc/transform.h"

static cdc::Matrix s_worldMatrix;
static cdc::Matrix s_viewMatrix;
static cdc::Matrix s_projMatrix;

void TRANSFORM_SetWorldMatrix(const cdc::Matrix* world)
{
    if (world) {
        s_worldMatrix = *world;
    }
}

void TRANSFORM_SetViewMatrix(const cdc::Matrix* view)
{
    if (view) {
        s_viewMatrix = *view;
    }
}

void TRANSFORM_SetProjectionMatrix(const cdc::Matrix* proj)
{
    if (proj) {
        s_projMatrix = *proj;
    }
}

const cdc::Matrix* TRANSFORM_GetWorldMatrix()
{
    return &s_worldMatrix;
}

const cdc::Matrix* TRANSFORM_GetViewMatrix()
{
    return &s_viewMatrix;
}

const cdc::Matrix* TRANSFORM_GetProjectionMatrix()
{
    return &s_projMatrix;
}
