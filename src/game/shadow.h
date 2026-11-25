#ifndef GAME_SHADOW_H
#define GAME_SHADOW_H

#include <cstdint>

struct Instance;
struct GameTracker;

void Shadow_Init();
void Shadow_Reset();
void Shadow_Update(Instance* instance);
void Shadow_Draw(GameTracker* gameTracker); // PDB: 0x0040e6e0

#endif // GAME_SHADOW_H
