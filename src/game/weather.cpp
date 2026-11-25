#include "game/weather.h"

#include <cmath>

static const WeatherHeightMap* s_weatherHeightMap = nullptr;

void Weather_SetHeightMap(const WeatherHeightMap* map)
{
    s_weatherHeightMap = map;
}

// PDB: 0x00470d40
float Weather_GetHeight(float x, float y)
{
    if (!s_weatherHeightMap || !s_weatherHeightMap->heights || s_weatherHeightMap->cellSize <= 0.0f) {
        return -100000.0f;
    }
    int gx = static_cast<int>(std::floor((x - s_weatherHeightMap->minX) / s_weatherHeightMap->cellSize));
    int gy = static_cast<int>(std::floor((y - s_weatherHeightMap->minY) / s_weatherHeightMap->cellSize));
    if (gx < 0 || gy < 0 || gx >= s_weatherHeightMap->width || gy >= s_weatherHeightMap->height) {
        return -100000.0f;
    }
    return s_weatherHeightMap->heights[gy * s_weatherHeightMap->width + gx];
}

// PDB: 0x00470e70
float Weather_GetHeight_Drawn(float x, float y)
{
    return Weather_GetHeight(x, y);
}

// PDB: 0x00470e70
short Weather_GetHeight_DrawnShort(float x, float y)
{
    float h = Weather_GetHeight_Drawn(x, y);
    if (h < -32768.0f) {
        return -32768;
    }
    if (h > 32767.0f) {
        return 32767;
    }
    return static_cast<short>(h);
}
