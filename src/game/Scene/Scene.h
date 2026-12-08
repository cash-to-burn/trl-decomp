#ifndef GAME_SCENE_SCENE_H
#define GAME_SCENE_SCENE_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct GameTracker;
struct StreamUnit;
struct TerrainGroup;

namespace cdc {
class IDrawable;
class IRenderTerrain;
class ISceneCell;
} // namespace cdc

// PDB size: 0x08 (8 bytes)
struct TerrainUserData {
    /* 0x00 */ TerrainGroup* group;
    /* 0x04 */ StreamUnit* unit;
};
static_assert(sizeof(TerrainUserData) == 0x08, "TerrainUserData size mismatch");

// PDB size: 0x10 (16 bytes)
struct CellTerrainDataEntry {
    /* 0x00 */ void* renderTerrain; // cdc::IRenderTerrain*
    /* 0x04 */ uint32_t flags;
    /* 0x08 */ uint32_t lightMask;
    /* 0x0c */ TerrainGroup* group;
};
static_assert(sizeof(CellTerrainDataEntry) == 0x10, "CellTerrainDataEntry size mismatch");

namespace SceneLayer {

enum StreamMode {
    STREAM_MODE_NORMAL = 0,
    STREAM_MODE_TRACK = 1,
};

// Retail: 0x005c1b00 | PDB: 0x005c3df0
void Init();

// Retail: 0x005c1c10 | PDB: 0x005c3ef0
void Destroy();

// Retail: 0x005c1c60 | PDB: 0x005c3f20
void SetEnabled(bool enabled);

// Retail: 0x005c1c70 | PDB: 0x005c3f30
void SetStreamMode(StreamMode mode);
void SetStreamMode(bool mode);

// Retail: 0x005c1c80 | PDB: 0x005c3f40
void StreamUnitDataDumped(StreamUnit* unit);

// Retail: 0x005c1d00 | PDB: 0x005c3fc0
void AddInstance(BaseInstance* instance);

// Retail: 0x005c1d80 | PDB: 0x005c4040
void RemoveInstance(BaseInstance* instance);

// Retail: 0x005c2090 | PDB: 0x005c4380
void RelocateWorld(const cdc::Vector3& offset);

// Retail: 0x005c20d0 | PDB: 0x005c43c0
void RelocateUnit(StreamUnit* unit, const cdc::Vector3& offset);

// Retail: 0x005c2360 | PDB: 0x005c4650
void StreamOut(StreamUnit* unit);

// Retail: 0x005c2f70 | PDB: 0x005c5330
void PreStreamIn(StreamUnit* unit);

// Retail: 0x005c33e0 | PDB: 0x005c5780
void PostStreamIn(StreamUnit* unit);

// Retail: 0x005c37f0 | PDB: 0x005c5b60
void StreamUnitDataLoaded(StreamUnit* unit);

// Retail: 0x005c3820 | PDB: 0x005c4300
void Render(cdc::ISceneCell* startCell);

// Retail: 0x005c38e0 | PDB: 0x005c5b90
void HookPortal(StreamUnit* fromUnit, uint32_t portalIndex, StreamUnit* toUnit);

// Retail: 0x005c3c40 | PDB: 0x005c5f20
void Update();

} // namespace SceneLayer

// Legacy thin wrappers
void GameScene_Init();
void GameScene_Destroy();
void GameScene_Update(GameTracker* gameTracker);
void GameScene_Draw(GameTracker* gameTracker);
void GameScene_AddDrawable(cdc::IDrawable* drawable);
void GameScene_RemoveDrawable(cdc::IDrawable* drawable);

#endif // GAME_SCENE_SCENE_H
