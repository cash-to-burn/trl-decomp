#include "game/menu/UIDebug.h"

#include "game/HUDMeter.h"

static bool s_drawTVSafe = false;

static void DrawRectOutline(float x, float y, float w, float h, unsigned int color)
{
    HUDMeter meter;
    const float t = 2.0f;
    const float z = 0.0f;
    meter.DrawRectARGB(x, y, w, t, color, nullptr, z);
    meter.DrawRectARGB(x, y + h - t, w, t, color, nullptr, z);
    meter.DrawRectARGB(x, y, t, h, color, nullptr, z);
    meter.DrawRectARGB(x + w - t, y, t, h, color, nullptr, z);
}

void DrawTVSafe()
{
    const float w = 640.0f;
    const float h = 480.0f;
    const float ax = w * 0.05f;
    const float ay = h * 0.05f;
    const float tx = w * 0.10f;
    const float ty = h * 0.10f;

    DrawRectOutline(ax, ay, w - 2.0f * ax, h - 2.0f * ay, 0x8000FF00u);
    DrawRectOutline(tx, ty, w - 2.0f * tx, h - 2.0f * ty, 0x80FFFF00u);
}

// PDB: 0x004ec3a0
void UIDebug_Draw()
{
    if (s_drawTVSafe) {
        DrawTVSafe();
    }
}
