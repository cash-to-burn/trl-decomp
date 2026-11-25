#ifndef GAME_PC_SHADERS_GPCCPIXELSHADER_H
#define GAME_PC_SHADERS_GPCCPIXELSHADER_H

#include <cstdint>

extern void* g_pCCPixelShader;

bool CCPixelShader_Init();
void CCPixelShader_Shutdown();

#endif // GAME_PC_SHADERS_GPCCPIXELSHADER_H
