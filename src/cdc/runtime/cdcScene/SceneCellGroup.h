#ifndef CDC_SCENE_SCENECELLGROUP_H
#define CDC_SCENE_SCENECELLGROUP_H

#include "cdc/runtime/cdcScene/SceneCellContainer.h"

namespace cdc {

class SceneCell;

class ISceneCellGroup {
public:
    virtual ~ISceneCellGroup() = default;
    virtual uint32_t GetCellCount() const = 0;
    virtual SceneCell* GetCell(uint32_t index) const = 0;
};
static_assert(sizeof(ISceneCellGroup) == 0x04, "cdc::ISceneCellGroup size mismatch");

// PDB TI: 0x1be2 / size: 0xd0 (208 bytes)
class SceneCellGroup : public ISceneCellGroup, public SceneCellContainer {
public:
    SceneCellGroup();
    ~SceneCellGroup() override = default;

    uint32_t GetCellCount() const override { return m_cellCount; }
    SceneCell* GetCell(uint32_t index) const override;
    void SetName(const char* name);
    const char* GetName() const { return m_name; }

private:
    SceneCell** m_cells;     // 0x18
    uint32_t m_cellCount;    // 0x1c
    uint32_t m_groupFlags;   // 0x20
    char m_name[64];         // 0x24
    uint8_t m_pad64[0x6c];   // 0x64..0xcf
};
static_assert(sizeof(SceneCellGroup) == 0xd0, "cdc::SceneCellGroup size mismatch");

} // namespace cdc

#endif // CDC_SCENE_SCENECELLGROUP_H
