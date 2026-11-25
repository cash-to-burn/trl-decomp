#ifndef GAME_PC_TRANSFORM_H
#define GAME_PC_TRANSFORM_H

#include "cdc/runtime/cdcMath/Math.h"

void TRANSFORM_SetWorldMatrix(const cdc::Matrix* world);
void TRANSFORM_SetViewMatrix(const cdc::Matrix* view);
void TRANSFORM_SetProjectionMatrix(const cdc::Matrix* proj);
const cdc::Matrix* TRANSFORM_GetWorldMatrix();
const cdc::Matrix* TRANSFORM_GetViewMatrix();
const cdc::Matrix* TRANSFORM_GetProjectionMatrix();

#endif // GAME_PC_TRANSFORM_H
