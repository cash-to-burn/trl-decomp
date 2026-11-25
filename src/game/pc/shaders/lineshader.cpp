#include "game/pc/shaders/lineshader.h"

static bool s_lineShaderReady = false;

bool LineShader_Init()
{
    s_lineShaderReady = true;
    return s_lineShaderReady;
}

void LineShader_Shutdown()
{
    s_lineShaderReady = false;
}

void LineShader_Bind()
{
    (void)s_lineShaderReady;
}
