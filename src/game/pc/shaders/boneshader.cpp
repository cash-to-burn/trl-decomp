#include "game/pc/shaders/boneshader.h"

static bool s_boneShaderReady = false;

bool BoneShader_Init()
{
    s_boneShaderReady = true;
    return s_boneShaderReady;
}

void BoneShader_Shutdown()
{
    s_boneShaderReady = false;
}

void BoneShader_Bind(int boneCount)
{
    (void)boneCount;
    (void)s_boneShaderReady;
}
