#include "game/pc/image.h"

#include "game/HUDMeter.h"

#include <cstdlib>
#include <cstring>

static uint32_t s_nextImageTPageID = 1;

// PDB: 0x00401020
PCImageHandle* IMAGE_CreateImage(int width, int height)
{
    if (width <= 0 || height <= 0) {
        return nullptr;
    }
    PCImageHandle* img = static_cast<PCImageHandle*>(std::malloc(sizeof(PCImageHandle)));
    if (!img) {
        return nullptr;
    }
    img->tpageID = s_nextImageTPageID++;
    img->width = width;
    img->height = height;
    size_t bytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
    img->pixelData = std::calloc(1, bytes);
    return img;
}

// PDB: 0x004011e0
bool IMAGE_WriteImage(PCImageHandle* image, const void* srcPixels, int pitch)
{
    if (!image || !image->pixelData || !srcPixels || pitch <= 0) {
        return false;
    }
    size_t rowBytes = static_cast<size_t>(image->width) * 4u;
    const uint8_t* src = static_cast<const uint8_t*>(srcPixels);
    uint8_t* dst = static_cast<uint8_t*>(image->pixelData);
    for (int y = 0; y < image->height; ++y) {
        std::memcpy(dst + static_cast<size_t>(y) * rowBytes, src + static_cast<size_t>(y) * static_cast<size_t>(pitch), rowBytes);
    }
    return true;
}

// PDB: 0x00401410
void IMAGE_FreeImage(PCImageHandle* image)
{
    if (!image) {
        return;
    }
    std::free(image->pixelData);
    std::free(image);
}

// PDB: 0x00401480
PCImageHandle* IMAGE_LoadImage(const char* filename)
{
    if (!filename || !filename[0]) {
        return nullptr;
    }
    return IMAGE_CreateImage(64, 64);
}

// PDB: 0x00401510
uint32_t IMAGE_GetTPageID(const PCImageHandle* image)
{
    return image ? image->tpageID : 0u;
}

// PDB: 0x00401520
void IMAGE_DrawImageAlpha(const PCImageHandle* image, float x, float y, float w, float h, float alpha)
{
    if (!image || alpha <= 0.0f) {
        return;
    }
    unsigned int a = static_cast<unsigned int>(alpha * 255.0f);
    if (a > 255u) {
        a = 255u;
    }
    HUDMeter meter;
    meter.DrawRectARGB(x, y, w, h, 0x00FFFFFFu | (a << 24), nullptr, 0.0f);
}

// PDB: 0x004018e0
void IMAGE_GetSize(const PCImageHandle* image, int* outWidth, int* outHeight)
{
    if (outWidth) {
        *outWidth = image ? image->width : 0;
    }
    if (outHeight) {
        *outHeight = image ? image->height : 0;
    }
}

// PDB: 0x00401900
void IMAGE_DrawImage(const PCImageHandle* image, float x, float y, float w, float h)
{
    IMAGE_DrawImageAlpha(image, x, y, w, h, 1.0f);
}
