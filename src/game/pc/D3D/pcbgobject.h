#ifndef GAME_PC_D3D_PCBGOBJECT_H
#define GAME_PC_D3D_PCBGOBJECT_H

#include <cstdint>

struct BGObject;
struct BGInstance;

void PCBGObject_Prepare(BGObject* bgObj);
void PCBGObject_Release(BGObject* bgObj);
void PCBGObject_Draw(BGInstance* bgInst, uint32_t flags);

#endif // GAME_PC_D3D_PCBGOBJECT_H
