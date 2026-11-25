#ifndef GAME_PC_SHADERS_BONESHADER_H
#define GAME_PC_SHADERS_BONESHADER_H

#include <cstdint>

bool BoneShader_Init();
void BoneShader_Shutdown();
void BoneShader_Bind(int boneCount);

#endif // GAME_PC_SHADERS_BONESHADER_H
