#ifndef GAME_PC_SHADERS_GPDTCPIXELSHADER_H
#define GAME_PC_SHADERS_GPDTCPIXELSHADER_H

#include <cstdint>

extern void* g_pDTCPixelShader;

bool DTCPixelShader_Init();
void DTCPixelShader_Shutdown();

#endif // GAME_PC_SHADERS_GPDTCPIXELSHADER_H
