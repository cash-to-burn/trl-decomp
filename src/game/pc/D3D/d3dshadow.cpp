#include "game/pc/D3D/d3dshadow.h"

static const int MAX_SHADOW_STRIPS = 256;
static const int MAX_SHADOW_BG = 128;

static const void* s_shadowTerrainStrips[MAX_SHADOW_STRIPS];
static int s_shadowTerrainStripCount = 0;
static BGInstance* s_shadowBgInstances[MAX_SHADOW_BG];
static int s_shadowBgInstanceCount = 0;

// PDB: 0x0040ddb0
void D3DShadow_ResetShadowLists()
{
    s_shadowTerrainStripCount = 0;
    s_shadowBgInstanceCount = 0;
}

// PDB: 0x0040ddd0
void D3DShadow_AddTerrainStrip(const void* strip)
{
    if (!strip || s_shadowTerrainStripCount >= MAX_SHADOW_STRIPS) {
        return;
    }
    s_shadowTerrainStrips[s_shadowTerrainStripCount++] = strip;
}

// PDB: 0x0040de20
void D3DShadow_AddBgInstance(BGInstance* bgInstance)
{
    if (!bgInstance || s_shadowBgInstanceCount >= MAX_SHADOW_BG) {
        return;
    }
    s_shadowBgInstances[s_shadowBgInstanceCount++] = bgInstance;
}

void D3DShadow_Render()
{
    D3DShadow_ResetShadowLists();
}
