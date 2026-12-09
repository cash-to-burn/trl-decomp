#ifndef CDC_SCENE_SCENECELLCONTAINER_H
#define CDC_SCENE_SCENECELLCONTAINER_H

#include "cdc/runtime/cdcMath/Math.h"
#include "cdc/runtime/cdcScene/CookedBSP.h"
#include "cdc/runtime/cdcScene/CullingVolume.h"

#include <cstddef>
#include <cstdint>

namespace cdc {

class Scene;
class SceneCell;
class SceneEntity;
class SceneLight;

// PDB TI: 0x1aed / size: 0x14 (20 bytes)
class SceneCellContainer {
public:
    // PDB TI: 0x1adc
    struct CellReceiver {
        virtual void ReceiveCell(uint32_t cellIndex) = 0;
    };

    // PDB TI: 0x1c8e / size: 0x40 (64 bytes)
    struct alignas(16) TransformedBox {
        Vector x;  // 0x00
        Vector y;  // 0x10
        Vector z;  // 0x20
        Vector t;  // 0x30

        // 0x00ed6550 (PDB: 0x00ed8df0)
        explicit TransformedBox(const CullingBox& box);

        // 0x00ed6660 (PDB: 0x00ed8f00)
        void GetMinMax(const Vector& axis, float* outMin, float* outMax) const;
    };

    // 0x00ed6280 (PDB: 0x00ed8b20 / ??0SceneCellContainer@cdc@@QAE@PAVScene@1@@Z)
    explicit SceneCellContainer(Scene* pScene);

    // 0x00ed62a0 (PDB: 0x00ed8b40 / ??1SceneCellContainer@cdc@@QAE@XZ)
    ~SceneCellContainer();

    // 0x00ed62b0 (PDB: 0x00ed8b50 / ?Init@SceneCellContainer@cdc@@QAEXPAPAVSceneCell@2@IPAUNode@CookedBSP@2@I@Z)
    void Init(SceneCell** pChildren, uint32_t numChildren, CookedBSP::Node* pBSPNodes, uint32_t numBSPNodes);

    // 0x00ed62e0 (PDB: 0x00ed8b80 / ?Uninit@SceneCellContainer@cdc@@QAEXXZ)
    void Uninit();

    // 0x00ed6300 (PDB: 0x00ed8ba0 / ?GetCellFromPoint@SceneCellContainer@cdc@@QAEPAVSceneCell@2@ABVVector@2@@Z)
    SceneCell* GetCellFromPoint(const Vector& point);

    // 0x00ed6360 (PDB: 0x00ed8c00)
    static void TraverseNodeUsingSphere(
        CellReceiver* pReceiver,
        CookedBSP::Node* pNode,
        const CullingSphere* pSphere,
        bool* pHitVoid);

    // 0x00ed6420 (PDB: 0x00ed8cc0)
    static void TraverseNodeUsingCone(
        CellReceiver* pReceiver,
        CookedBSP::Node* pNode,
        const Vector* p0,
        float r0,
        const Vector* p1,
        float r1,
        bool* pHitVoid);

    // 0x00ed6880 (PDB: 0x00ed9120)
    static void TraverseNodeUsingBox(
        CellReceiver* pReceiver,
        CookedBSP::Node* pNode,
        const TransformedBox* pBox,
        bool* pHitVoid);

    // 0x00ed6770 (PDB: 0x00ed9010 / ?ProcessLight@SceneCellContainer@cdc@@QAE_NPAVSceneLight@2@@Z)
    bool ProcessLight(SceneLight* pLight);

    // 0x00ed6930 (PDB: 0x00ed91d0 / ?ProcessEntity@SceneCellContainer@cdc@@QAE_NPAVSceneEntity@2@@Z)
    bool ProcessEntity(SceneEntity* pEntity);

    Scene* GetScenePtr() const { return m_pScene; }
    SceneCell** GetChildren() const { return m_pChildren; }
    uint32_t GetNumChildren() const { return m_numChildren; }
    const CookedBSP& GetBSP() const { return m_bsp; }

protected:
    Scene* m_pScene;          // 0x00
    SceneCell** m_pChildren;  // 0x04
    uint32_t m_numChildren;   // 0x08
    CookedBSP m_bsp;          // 0x0c
};

static_assert(sizeof(SceneCellContainer::TransformedBox) == 0x40, "cdc::SceneCellContainer::TransformedBox size mismatch");
static_assert(sizeof(SceneCellContainer) == 0x14, "cdc::SceneCellContainer size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENECELLCONTAINER_H
