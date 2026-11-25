#include "cdc/runtime/cdcScene/SceneManager.h"

#include "cdc/runtime/cdcScene/Scene.h"

namespace cdc {

Scene* SceneManager::CreateScene()
{
    return new Scene();
}

void SceneManager::DestroyScene(Scene* scene)
{
    delete scene;
}

} // namespace cdc
