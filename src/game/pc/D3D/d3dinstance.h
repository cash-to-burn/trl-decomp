#ifndef GAME_PC_D3D_D3DINSTANCE_H
#define GAME_PC_D3D_D3DINSTANCE_H

#include <cstdint>

struct Model;
struct Instance;

void D3DInstance_PrepareModel(Model* model);
void D3DInstance_ReleaseModel(Model* model);
void D3DInstance_Draw(Instance* instance, uint32_t flags);
void D3DInstance_DrawShadow(Instance* instance);

#endif // GAME_PC_D3D_D3DINSTANCE_H
