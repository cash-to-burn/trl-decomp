#include "game/Scene/Scene.h"

#include "game/BGObjectDrawable.h"

#include <cstring>

static const int MAX_GAME_SCENE_DRAWABLES = 512;
static cdc::IDrawable* s_sceneDrawables[MAX_GAME_SCENE_DRAWABLES];
static int s_sceneDrawableCount = 0;

void GameScene_Init()
{
    std::memset(s_sceneDrawables, 0, sizeof(s_sceneDrawables));
    s_sceneDrawableCount = 0;
}

void GameScene_Destroy()
{
    s_sceneDrawableCount = 0;
}

void GameScene_Update(GameTracker* gameTracker)
{
    (void)gameTracker;
}

void GameScene_Draw(GameTracker* gameTracker)
{
    (void)gameTracker;
    cdc::Matrix identity;
    identity.Identity();
    for (int i = 0; i < s_sceneDrawableCount; ++i) {
        if (s_sceneDrawables[i]) {
            s_sceneDrawables[i]->Draw(identity, false);
        }
    }
}

void GameScene_AddDrawable(cdc::IDrawable* drawable)
{
    if (!drawable || s_sceneDrawableCount >= MAX_GAME_SCENE_DRAWABLES) {
        return;
    }
    s_sceneDrawables[s_sceneDrawableCount++] = drawable;
}

void GameScene_RemoveDrawable(cdc::IDrawable* drawable)
{
    if (!drawable) {
        return;
    }
    for (int i = 0; i < s_sceneDrawableCount; ++i) {
        if (s_sceneDrawables[i] == drawable) {
            s_sceneDrawables[i] = s_sceneDrawables[--s_sceneDrawableCount];
            s_sceneDrawables[s_sceneDrawableCount] = nullptr;
            return;
        }
    }
}
