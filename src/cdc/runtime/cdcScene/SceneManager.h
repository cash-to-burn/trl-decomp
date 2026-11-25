#ifndef CDC_SCENE_SCENEMANAGER_H
#define CDC_SCENE_SCENEMANAGER_H

#include <cstddef>

namespace cdc {

class Scene;

// PDB TI: 0x1030 / size: 0x01 (1 byte)
class SceneManager {
public:
    static Scene* CreateScene();
    static void DestroyScene(Scene* scene);
};
static_assert(sizeof(SceneManager) == 0x01, "cdc::SceneManager size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENEMANAGER_H
