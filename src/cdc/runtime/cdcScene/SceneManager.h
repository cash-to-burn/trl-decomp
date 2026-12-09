#ifndef CDC_SCENE_SCENEMANAGER_H
#define CDC_SCENE_SCENEMANAGER_H

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace cdc {

class IRenderDevice;
class Scene;

// PDB TI: 0x12c9 / size: 0x08 (8 bytes)
struct SceneId {
    const char* m_name;  // 0x00 (nullptr => numeric ID; (const char*)-1 with m_id=-1 => unnamed)
    int32_t m_id;        // 0x04

    SceneId()
        : m_name(reinterpret_cast<const char*>(static_cast<uintptr_t>(-1)))
        , m_id(-1)
    {
    }

    explicit SceneId(const char* name)
        : m_name(name)
        , m_id(0)
    {
    }

    explicit SceneId(int32_t id)
        : m_name(nullptr)
        , m_id(id)
    {
    }

    static SceneId Unnamed() { return SceneId(); }

    bool IsUnnamed() const
    {
        return m_name == reinterpret_cast<const char*>(static_cast<uintptr_t>(-1)) && m_id == -1;
    }

    // 0x00ed6e50 (PDB: 0x00ed96f0 / ??8SceneId@cdc@@QBE_NABU01@@Z)
    bool operator==(const SceneId& rhs) const;

    // Inlined in ArrayMap<SceneId, Scene*>::lower_bound_index (0x00ed6ef0)
    bool operator<(const SceneId& rhs) const
    {
        if (m_name != nullptr) {
            if (rhs.m_name == nullptr) {
                return false;
            }
            return std::strcmp(m_name, rhs.m_name) < 0;
        }
        if (rhs.m_name != nullptr) {
            return false;
        }
        return m_id < rhs.m_id;
    }
};
static_assert(sizeof(SceneId) == 0x08, "cdc::SceneId size mismatch");

// PDB TI: 0x1030 / size: 0x01 (1 byte)
class SceneManager {
public:
    // 0x00ed6ed0 (PDB: 0x00ed9770 / ?Create@SceneManager@cdc@@SAXXZ)
    static void Create();

    // 0x00ed7010 (PDB: 0x00ed98b0 / ?Destroy@SceneManager@cdc@@SAXXZ)
    static void Destroy();

    // 0x00ed7360 (PDB: 0x00ed9c00 / ?CreateScene@SceneManager@cdc@@QAEPAVScene@2@PAVIRenderDevice@2@USceneId@2@@Z)
    Scene* CreateScene(IRenderDevice* pRenderDevice, SceneId id = SceneId::Unnamed());

    static SceneManager* GetInstance();

private:
#ifndef TRL_USE_RETAIL_GLOBALS
    static SceneManager* s_instance;
#endif
};
static_assert(sizeof(SceneManager) == 0x01, "cdc::SceneManager size mismatch");

namespace ScenePrivate {

// 0x00ed7400 (PDB: 0x00ed9ca0 / ?RemoveScene@ScenePrivate@cdc@@YAXPAVScene@2@@Z)
void RemoveScene(Scene* pScene);

} // namespace ScenePrivate

} // namespace cdc

#endif // CDC_SCENE_SCENEMANAGER_H
