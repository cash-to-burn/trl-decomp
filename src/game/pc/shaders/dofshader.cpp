#include "game/pc/shaders/dofshader.h"

static bool s_dofShaderReady = false;

bool DOFShader_Init()
{
    s_dofShaderReady = true;
    return s_dofShaderReady;
}

void DOFShader_Shutdown()
{
    s_dofShaderReady = false;
}

void DOFShader_Bind(float nearFocus, float farFocus)
{
    (void)nearFocus;
    (void)farFocus;
    (void)s_dofShaderReady;
}
