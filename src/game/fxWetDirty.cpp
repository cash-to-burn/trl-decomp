#include "game/fxWetDirty.h"

#include <cstring>

static const int MAX_WET_DIRTY_FX = 8;
static FXWetDirty s_wetDirtyPool[MAX_WET_DIRTY_FX];
static bool s_playerWet = false;

// PDB: 0x0044d0b0
void FX_EndWetDirty(FXWetDirty* fx)
{
    if (!fx) {
        return;
    }
    fx->active = 0;
    fx->fxInstance = nullptr;
    fx->model = nullptr;
    fx->perVertexColor = nullptr;
    fx->virtSegments = nullptr;
    fx->numVerts = 0;
}

// PDB: 0x0044d1c0
void FX_WetDirtyBuildVirtualTransforms(FXWetDirty* fx)
{
    if (!fx || !fx->active) {
        return;
    }
    fx->updated = 1;
}

// PDB: 0x0044d270
void FX_WetDirtyDraw(FXWetDirty* fx)
{
    if (!fx || !fx->active) {
        return;
    }
}

// PDB: 0x0044d3b0
void FX_StartWetDirty(int a, int b, int c, int d, int e)
{
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    (void)e;
    for (int i = 0; i < MAX_WET_DIRTY_FX; ++i) {
        if (!s_wetDirtyPool[i].active) {
            std::memset(&s_wetDirtyPool[i], 0, sizeof(FXWetDirty));
            s_wetDirtyPool[i].active = 1;
            s_wetDirtyPool[i].burn_speed = static_cast<uint16_t>(b > 0 ? b : 1);
            s_wetDirtyPool[i].burn_threshold = static_cast<uint16_t>(c);
            s_wetDirtyPool[i].fade = 255;
            break;
        }
    }
}

// PDB: 0x0044dc50
void FX_Update_WetDirty(FXWetDirty* fx)
{
    if (!fx || !fx->active) {
        return;
    }
    ++fx->time;
    ++fx->runFrames;
    if (fx->fade > fx->burn_speed) {
        fx->fade = static_cast<uint16_t>(fx->fade - fx->burn_speed);
    } else if (fx->burn_speed > 0) {
        fx->fade = 0;
        FX_EndWetDirty(fx);
    }
}

// PDB: 0x0044e080
void FX_WetDirty_Make_Wet(bool wet)
{
    s_playerWet = wet;
}

// PDB: 0x0044e180
void FX_Process_WetDirty()
{
    for (int i = 0; i < MAX_WET_DIRTY_FX; ++i) {
        if (s_wetDirtyPool[i].active) {
            FX_Update_WetDirty(&s_wetDirtyPool[i]);
        }
    }
    (void)s_playerWet;
}
