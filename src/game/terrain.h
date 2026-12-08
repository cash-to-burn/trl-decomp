#ifndef GAME_TERRAIN_H
#define GAME_TERRAIN_H

#include "cdc/runtime/cdcMath/Math.h"

#include <cstddef>
#include <cstdint>

struct Level;
struct StreamUnit;
struct StreamUnitPortal;
struct Terrain;

// PSX-style 2D integer clip rectangle stored inside StreamUnit (+0x3c)
struct RECT_PSX {
    /* 0x00 */ int16_t x;
    /* 0x02 */ int16_t y;
    /* 0x04 */ int16_t w;
    /* 0x06 */ int16_t h;
};
static_assert(sizeof(RECT_PSX) == 0x08, "RECT_PSX size mismatch");
static_assert(offsetof(RECT_PSX, w) == 0x04, "RECT_PSX::w offset mismatch");

// Fullscreen effect stack slot at retail 0x010fa240 (4 entries, stride 0x30)
struct TerrainFSFXStackEntry {
    /* 0x00 */ cdc::Vector pos;
    /* 0x10 */ float weight;
    /* 0x14 */ float prevWeight;
    /* 0x18 */ float startWeight;
    /* 0x1c */ float activeDist;
    /* 0x20 */ uint32_t dtpid;
    /* 0x24 */ int32_t streamUnitID;
    /* 0x28 */ uint32_t pad28[2];
};
static_assert(sizeof(TerrainFSFXStackEntry) == 0x30, "TerrainFSFXStackEntry size mismatch");
static_assert(offsetof(TerrainFSFXStackEntry, weight) == 0x10, "TerrainFSFXStackEntry::weight offset mismatch");
static_assert(offsetof(TerrainFSFXStackEntry, activeDist) == 0x1c, "TerrainFSFXStackEntry::activeDist offset mismatch");
static_assert(offsetof(TerrainFSFXStackEntry, dtpid) == 0x20, "TerrainFSFXStackEntry::dtpid offset mismatch");
static_assert(offsetof(TerrainFSFXStackEntry, streamUnitID) == 0x24, "TerrainFSFXStackEntry::streamUnitID offset mismatch");

// Retail: 0x0046b3b0 | PDB: 0x0046cd60
int OLDCOLLIDE_PointInTriangle2D(float x0, float y0, float x1, float y1,
                                 float x2, float y2, float px, float py);

// Retail: 0x0046b4a0 | PDB: 0x0046ce50
void TERRAIN_CommonRenderLevel(StreamUnit* unit);

// Retail: 0x0046b560 | PDB: 0x0046cf20
void TERRAIN_RenderNoCullGroups(StreamUnit* unit);

// Retail: 0x0046b5d0 | PDB: 0x0046cfa0
void TERRAIN_GetUnitFog(StreamUnit* unit, float* r, float* g, float* b,
                        float* fogNear, float* fogFar, float* fogMax);

// Retail: 0x0046b820 | PDB: 0x0046d180
void TERRAIN_DrawUnitFSFX(StreamUnit* unit, float weight);

// Retail: 0x0046b880 | PDB: 0x0046d1e0
void TERRAIN_FSFXStack_Init();

// Retail: 0x0046b900 | PDB: 0x0046d260
void TERRAIN_FSFXStack_Set_Primary(uint32_t dtpid, int streamUnitID, float dist);

// Retail: 0x0046bb10 | PDB: 0x0046d470
void TERRAIN_FSFXStack_Remove(uint32_t dtpid, int streamUnitID);

// Retail: 0x0046bb60 | PDB: 0x0046d4c0
void TERRAIN_FSFXStack_Adjust(uint32_t dtpid, int streamUnitID, float weight);

// Retail: 0x0046bbb0 | PDB: 0x0046d510
void TERRAIN_FSFXStack_Process();

// Retail: 0x0046be50 | PDB: 0x0046d7b0
void TERRAIN_DrawUnits(StreamUnit* unit);

// Retail: 0x0046bff0 | PDB: 0x0046d950
void TERRAIN_IntroduceInstances(Terrain* terrain, int unitID);

// Retail: 0x0046c030 | PDB: 0x0046d990
int OLDCOLLIDE_PointInTrianglef(const cdc::Vector* v0, const cdc::Vector* v1,
                                const cdc::Vector* v2, const cdc::Vector* pt,
                                const cdc::Vector* normal);

// Retail: 0x0046c180 | PDB: 0x0046dae0
void TERRAIN_FSFXStack_Relocate(const cdc::Vector3& offset);

// Retail: 0x0046c1c0 | PDB: 0x0046db20
void TERRAIN_CalculateFogging(StreamUnit* unit);

// Retail: 0x0046cd70 | PDB: 0x0046e6d0
int TERRAIN_GetClipRect(StreamUnitPortal* portal, RECT_PSX* rect);

// Retail: 0x0046cea0 | PDB: 0x0046e800
void TERRAIN_DeterminePortals(StreamUnit* unit);

// Retail: 0x0046cfa0 | PDB: 0x0046e900
void TERRAIN_PrepareDraw();

// Retail: 0x0046dee0 | PDB: 0x0046f840
void TERRAIN_Process(StreamUnit* unit);

#endif // GAME_TERRAIN_H
