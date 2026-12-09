#include "cdc/runtime/cdcScene/SceneManager.h"

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcScene/Scene.h"

#include <cstring>

namespace cdc {

namespace {

typedef Array<Scene*> ScenePtrArray;
typedef ArrayMap<SceneId, Scene*> SceneIdMap;

#ifdef TRL_USE_RETAIL_GLOBALS
inline SceneManager*& SceneManagerInstanceRef()
{
    return *reinterpret_cast<SceneManager**>(0x01392df8);
}
inline ScenePtrArray& UnnamedScenesRef()
{
    return *reinterpret_cast<ScenePtrArray*>(0x01392dfc);
}
inline SceneIdMap& NamedScenesRef()
{
    return *reinterpret_cast<SceneIdMap*>(0x01392e08);
}
#else
ScenePtrArray s_unnamedScenes;
SceneIdMap s_namedScenes;

inline ScenePtrArray& UnnamedScenesRef() { return s_unnamedScenes; }
inline SceneIdMap& NamedScenesRef() { return s_namedScenes; }
#endif

} // namespace

#ifndef TRL_USE_RETAIL_GLOBALS
SceneManager* SceneManager::s_instance = nullptr;
#endif

SceneManager* SceneManager::GetInstance()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    return SceneManagerInstanceRef();
#else
    return s_instance;
#endif
}

// 0x00ed6e50 (PDB: 0x00ed96f0 / ??8SceneId@cdc@@QBE_NABU01@@Z)
bool SceneId::operator==(const SceneId& rhs) const
{
    if (IsUnnamed()) {
        return false;
    }
    if (m_name != nullptr) {
        if (rhs.m_name == nullptr) {
            return false;
        }
        return std::strcmp(m_name, rhs.m_name) == 0;
    }
    if (rhs.m_name != nullptr) {
        return false;
    }
    return m_id == rhs.m_id;
}

// 0x00ed6ed0 (PDB: 0x00ed9770 / ?Create@SceneManager@cdc@@SAXXZ)
void SceneManager::Create()
{
    SceneManager* pMgr = new SceneManager();
    if (pMgr != nullptr) {
#ifdef TRL_USE_RETAIL_GLOBALS
        SceneManagerInstanceRef() = pMgr;
#else
        s_instance = pMgr;
#endif
    }
}

// 0x00ed7010 (PDB: 0x00ed98b0 / ?Destroy@SceneManager@cdc@@SAXXZ)
void SceneManager::Destroy()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    SceneManager*& inst = SceneManagerInstanceRef();
#else
    SceneManager*& inst = s_instance;
#endif
    if (inst != nullptr) {
        delete inst;
    }
    inst = nullptr;
}

// 0x00ed7360 (PDB: 0x00ed9c00 / ?CreateScene@SceneManager@cdc@@QAEPAVScene@2@PAVIRenderDevice@2@USceneId@2@@Z)
Scene* SceneManager::CreateScene(IRenderDevice* pRenderDevice, SceneId id)
{
    Scene* pScene = new Scene(pRenderDevice);
    if (id.IsUnnamed()) {
        UnnamedScenesRef().push_back(pScene);
    } else {
        NamedScenesRef()[id] = pScene;
    }
    return pScene;
}

namespace ScenePrivate {

// 0x00ed7400 (PDB: 0x00ed9ca0 / ?RemoveScene@ScenePrivate@cdc@@YAXPAVScene@2@@Z)
void RemoveScene(Scene* pScene)
{
    SceneIdMap& named = NamedScenesRef();
    for (Pair<SceneId, Scene*>* it = named.begin(); it != named.end(); ++it) {
        if (it->second == pScene) {
            named.m_cont.erase(it, it + 1);
            return;
        }
    }

    ScenePtrArray& unnamed = UnnamedScenesRef();
    for (Scene** it = unnamed.begin(); it != unnamed.end(); ++it) {
        if (*it == pScene) {
            unnamed.erase(it, it + 1);
            return;
        }
    }
}

} // namespace ScenePrivate

} // namespace cdc
