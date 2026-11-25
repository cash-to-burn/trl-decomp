#ifndef GAME_PC_SHADERS_DOFSHADER_H
#define GAME_PC_SHADERS_DOFSHADER_H

bool DOFShader_Init();
void DOFShader_Shutdown();
void DOFShader_Bind(float nearFocus, float farFocus);

#endif // GAME_PC_SHADERS_DOFSHADER_H
