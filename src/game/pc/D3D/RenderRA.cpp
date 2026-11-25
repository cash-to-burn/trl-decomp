#include "game/pc/D3D/RenderRA.h"

static bool s_renderRAActive = false;
static int s_renderRAPrimCount = 0;

void RenderRA_Begin()
{
    s_renderRAActive = true;
    s_renderRAPrimCount = 0;
}

void RenderRA_End()
{
    RenderRA_Flush();
    s_renderRAActive = false;
}

void RenderRA_Flush()
{
    s_renderRAPrimCount = 0;
}

void RenderRA_DrawPrim(int primType, const void* verts, int primCount, uint32_t textureID)
{
    (void)primType;
    (void)verts;
    (void)textureID;
    if (!s_renderRAActive || primCount <= 0) {
        return;
    }
    s_renderRAPrimCount += primCount;
}
