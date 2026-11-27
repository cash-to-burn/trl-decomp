// Retail trl.exe range: 0x0046f3d0..0x0046f561 (2 live functions + 1 ICF = 3 PDB procs, 390 B)
// PDB module: output\win32_final\game\weather.obj

#include "game/weather.h"

#include <cstddef>

namespace cdc {
struct Vector3 {
    float x;
    float y;
    float z;
};
}

namespace {

constexpr int       kWeatherNoHeight  = -32767; // 0xffff8001
constexpr int       kWeatherHalfRange = 0x0000a000;
constexpr int       kWeatherFullRange = 0x00014000;
constexpr uintptr_t kStreamUnitLevels = 0x01158240; // &StreamTracker.StreamList[0].level
constexpr uintptr_t kStreamUnitEnd    = 0x01158520; // 8 StreamUnits * 0x5c stride
constexpr size_t    kStreamUnitStride = 0x5c;

} // namespace

// Retail: 0x0046f3d0 | PDB: 0x00470d40 (292 B)
int Weather_GetHeight(Level* level, const cdc::Vector3* pos)
{
    const uint8_t* levelBytes = reinterpret_cast<const uint8_t*>(level);
    int16_t* const* blockGrid = *reinterpret_cast<int16_t* const* const*>(levelBytes + 0xc4);
    if (blockGrid == nullptr) {
        return kWeatherNoHeight;
    }

    const uint8_t* terrain = *reinterpret_cast<const uint8_t* const*>(levelBytes + 0x00);
    const float*   offset  = *reinterpret_cast<const float* const*>(terrain + 0x1c);

    int ix;
    int iy;
    int izOffset;
    if (offset != nullptr) {
        ix       = static_cast<int>(pos->x - offset[0]) + kWeatherHalfRange;
        iy       = static_cast<int>(pos->y - offset[1]) + kWeatherHalfRange;
        izOffset = static_cast<int>(offset[2]);
    } else {
        ix       = static_cast<int>(pos->x) + kWeatherHalfRange;
        iy       = static_cast<int>(pos->y) + kWeatherHalfRange;
        izOffset = 0;
    }

    if (ix < 0 || ix >= kWeatherFullRange || iy < 0 || iy >= kWeatherFullRange) {
        return kWeatherNoHeight;
    }

    const int cx = ix / 256;
    const int cy = iy / 256;
    const int bx = cx / 8;
    const int by = cy / 8;

    const int16_t* block = blockGrid[by * 40 + bx];
    if (block == nullptr) {
        return kWeatherNoHeight;
    }

    const int lx = cx - bx * 8;
    const int ly = cy - by * 8;
    const int h  = static_cast<int>(block[ly * 8 + lx]);
    if (h == kWeatherNoHeight) {
        return kWeatherNoHeight;
    }
    return h + izOffset;
}

// Retail: ICF 0x0046f500 | PDB: 0x00470e70 (98 B)
int Weather_GetHeight_Drawn(Level* level, const cdc::Vector3* pos)
{
    int best = kWeatherNoHeight;
    if (level != nullptr) {
        best = Weather_GetHeight(level, pos);
    }

    for (uintptr_t cur = kStreamUnitLevels; cur < kStreamUnitEnd; cur += kStreamUnitStride) {
        const uint8_t used  = *reinterpret_cast<const uint8_t*>(cur - 4);
        const uint32_t drawn = *reinterpret_cast<const uint32_t*>(cur + 0x3c);
        if (used != 2 || drawn == 0) {
            continue;
        }
        Level* unitLevel = *reinterpret_cast<Level* const*>(cur);
        if (unitLevel == level) {
            continue;
        }
        const int h = Weather_GetHeight(unitLevel, pos);
        if (h > best) {
            best = h;
        }
        if (h != kWeatherNoHeight) {
            break;
        }
    }
    return best;
}

// Retail: ICF 0x0046f500 | PDB: 0x00470e70 (98 B)
int Weather_GetHeight_DrawnShort(Level* level, const cdc::Vector3* pos)
{
    return Weather_GetHeight_Drawn(level, pos);
}
