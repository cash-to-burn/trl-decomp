#include "game/pc/shaders/g_pDTCPixelShader.h"

void* g_pDTCPixelShader = nullptr;

bool DTCPixelShader_Init()
{
    return true;
}

void DTCPixelShader_Shutdown()
{
    g_pDTCPixelShader = nullptr;
}
