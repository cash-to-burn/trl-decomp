#include "game/terrain.h"

#include <cstring>

static const int MAX_FSFX_STACK = 16;
static TerrainFSFXEntry s_fsfxStack[MAX_FSFX_STACK];
static int s_fsfxStackCount = 0;

// PDB: 0x0046ce50
void TERRAIN_CommonRenderLevel(Level* level, GameTracker* gt)
{
    (void)gt;
    if (!level) {
        return;
    }
    TERRAIN_RenderNoCullGroups(level);
}

// PDB: 0x0046cf20
void TERRAIN_RenderNoCullGroups(Level* level)
{
    (void)level;
}

// PDB: 0x0046cfa0
void TERRAIN_GetUnitFog(StreamUnit* unit, float* fogNear, float* fogFar, uint32_t* fogColor)
{
    (void)unit;
    if (fogNear) {
        *fogNear = 1000.0f;
    }
    if (fogFar) {
        *fogFar = 20000.0f;
    }
    if (fogColor) {
        *fogColor = 0xFF000000u;
    }
}

// PDB: 0x0046d180
void TERRAIN_DrawUnitFSFX(StreamUnit* unit)
{
    (void)unit;
}

// PDB: 0x0046d1e0
void TERRAIN_FSFXStack_Init()
{
    std::memset(s_fsfxStack, 0, sizeof(s_fsfxStack));
    s_fsfxStackCount = 0;
}

// PDB: 0x0046d260
void TERRAIN_FSFXStack_Set_Primary(uint32_t dtpid, int streamUnitID, float dist)
{
    for (int i = 0; i < s_fsfxStackCount; ++i) {
        if (s_fsfxStack[i].dtpid == dtpid && s_fsfxStack[i].streamUnitID == streamUnitID) {
            s_fsfxStack[i].activeDist = dist;
            s_fsfxStack[i].active = true;
            return;
        }
    }
    if (s_fsfxStackCount < MAX_FSFX_STACK) {
        TerrainFSFXEntry& e = s_fsfxStack[s_fsfxStackCount++];
        e.dtpid = dtpid;
        e.streamUnitID = streamUnitID;
        e.activeDist = dist;
        e.alpha = 1.0f;
        e.active = true;
    }
}

// PDB: 0x0046d470
void TERRAIN_FSFXStack_Remove(uint32_t dtpid, int streamUnitID)
{
    for (int i = 0; i < s_fsfxStackCount; ++i) {
        if (s_fsfxStack[i].dtpid == dtpid &&
            (streamUnitID < 0 || s_fsfxStack[i].streamUnitID == streamUnitID)) {
            s_fsfxStack[i] = s_fsfxStack[--s_fsfxStackCount];
            return;
        }
    }
}

// PDB: 0x0046d4c0
void TERRAIN_FSFXStack_Adjust(uint32_t dtpid, int streamUnitID, float alpha)
{
    for (int i = 0; i < s_fsfxStackCount; ++i) {
        if (s_fsfxStack[i].dtpid == dtpid &&
            (streamUnitID < 0 || s_fsfxStack[i].streamUnitID == streamUnitID)) {
            s_fsfxStack[i].alpha = alpha;
            return;
        }
    }
}

// PDB: 0x0046d510
void TERRAIN_FSFXStack_Process()
{
}

// PDB: 0x0046d7b0
void TERRAIN_DrawUnits(GameTracker* gt)
{
    (void)gt;
    TERRAIN_FSFXStack_Process();
}

// PDB: 0x0046d950
void TERRAIN_IntroduceInstances(StreamUnit* unit)
{
    (void)unit;
}

// PDB: 0x0046dae0
void TERRAIN_FSFXStack_Relocate(const cdc::Vector3& offset)
{
    (void)offset;
}
