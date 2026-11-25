#ifndef GAME_WEATHER_H
#define GAME_WEATHER_H

#include <cstdint>

struct WeatherHeightMap {
    float minX;
    float minY;
    float cellSize;
    int width;
    int height;
    const float* heights;
};

float Weather_GetHeight(float x, float y);              // PDB: 0x00470d40
float Weather_GetHeight_Drawn(float x, float y);        // PDB: 0x00470e70
short Weather_GetHeight_DrawnShort(float x, float y);   // PDB: 0x00470e70
void Weather_SetHeightMap(const WeatherHeightMap* map);

#endif // GAME_WEATHER_H
