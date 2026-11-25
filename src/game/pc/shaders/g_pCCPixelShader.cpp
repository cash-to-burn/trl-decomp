#include "game/pc/shaders/g_pCCPixelShader.h"

void* g_pCCPixelShader = nullptr;

bool CCPixelShader_Init()
{
    return true;
}

void CCPixelShader_Shutdown()
{
    g_pCCPixelShader = nullptr;
}
