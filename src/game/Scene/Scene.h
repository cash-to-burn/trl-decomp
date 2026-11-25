#ifndef GAME_SCENE_SCENE_H
#define GAME_SCENE_SCENE_H

#include <cstdint>

namespace cdc { class IDrawable; }
struct GameTracker;

void GameScene_Init();
void GameScene_Destroy();
void GameScene_Update(GameTracker* gameTracker);
void GameScene_Draw(GameTracker* gameTracker);
void GameScene_AddDrawable(cdc::IDrawable* drawable);
void GameScene_RemoveDrawable(cdc::IDrawable* drawable);

#endif // GAME_SCENE_SCENE_H
