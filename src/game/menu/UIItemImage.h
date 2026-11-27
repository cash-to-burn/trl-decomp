#ifndef GAME_MENU_UIITEMIMAGE_H
#define GAME_MENU_UIITEMIMAGE_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIItem.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIMenu;

// PDB TI: 0x9a70 / size: 0x40 (64 bytes)
struct UIImageItem {
    char filename[32];  // +0x00
    char widename[32];  // +0x20
};

static_assert(sizeof(UIImageItem) == 0x40, "UIImageItem size mismatch");
static_assert(offsetof(UIImageItem, filename) == 0x00, "UIImageItem::filename offset mismatch");
static_assert(offsetof(UIImageItem, widename) == 0x20, "UIImageItem::widename offset mismatch");

// PDB TI: 0x9a80 / size: 0x10 (16 bytes)
struct UIItemImageRunData {
    int32_t   refCount; // +0x00
    UIAnimRun animRun;  // +0x04
};

static_assert(sizeof(UIItemImageRunData) == 0x10, "UIItemImageRunData size mismatch");
static_assert(offsetof(UIItemImageRunData, refCount) == 0x00, "UIItemImageRunData::refCount offset mismatch");
static_assert(offsetof(UIItemImageRunData, animRun)  == 0x04, "UIItemImageRunData::animRun offset mismatch");

// PDB TI: 0x9a7e / size: 0x84 (132 bytes) + trailing UIImageItem extraImages[imageListCount]
struct UIItemImage : public UIItem {
    int8_t              alignHorz;      // +0x08
    int8_t              alignVert;      // +0x09
    uint16_t            imageFlag;      // +0x0a (bit 13 = dynamicLoad, bit 14 = widescreenScale, bit 15 = alphaBlend)
    float               anchorX;        // +0x0c
    float               anchorY;        // +0x10
    float               anchorZ;        // +0x14
    float               width;          // +0x18
    float               height;         // +0x1c
    float               r;              // +0x20
    float               g;              // +0x24
    float               b;              // +0x28
    float               a;              // +0x2c
    char                filename[32];   // +0x30
    char                widename[32];   // +0x50
    uint32_t            bufferSize;     // +0x70
    void*               image;          // +0x74
    UIAnimGroupSets*    animGroup;      // +0x78
    UIItemImageRunData* runImage;       // +0x7c
    int16_t             currentImage;   // +0x80
    int16_t             imageListCount; // +0x82

    const UIImageItem* ExtraImages() const
    {
        return reinterpret_cast<const UIImageItem*>(
            reinterpret_cast<const uint8_t*>(this) + 0x84);
    }

    const char* GetCurrentImageName() const;    // Retail: 0x004ec920 | PDB: 0x004ee160
    int ProcessImage(UIMenu* menu, int ctrl);   // Retail: 0x004ec9a0 | PDB: 0x004ee1e0
    void SetVirtualTable();                     // Retail: 0x004ecd90 | PDB: 0x004ee5d0
};

static_assert(sizeof(UIItemImage) == 0x84, "UIItemImage size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemImage, alignHorz)      == 0x08, "UIItemImage::alignHorz offset mismatch");
static_assert(offsetof(UIItemImage, alignVert)      == 0x09, "UIItemImage::alignVert offset mismatch");
static_assert(offsetof(UIItemImage, imageFlag)      == 0x0a, "UIItemImage::imageFlag offset mismatch");
static_assert(offsetof(UIItemImage, anchorX)        == 0x0c, "UIItemImage::anchorX offset mismatch");
static_assert(offsetof(UIItemImage, anchorY)        == 0x10, "UIItemImage::anchorY offset mismatch");
static_assert(offsetof(UIItemImage, anchorZ)        == 0x14, "UIItemImage::anchorZ offset mismatch");
static_assert(offsetof(UIItemImage, width)          == 0x18, "UIItemImage::width offset mismatch");
static_assert(offsetof(UIItemImage, height)         == 0x1c, "UIItemImage::height offset mismatch");
static_assert(offsetof(UIItemImage, r)              == 0x20, "UIItemImage::r offset mismatch");
static_assert(offsetof(UIItemImage, g)              == 0x24, "UIItemImage::g offset mismatch");
static_assert(offsetof(UIItemImage, b)              == 0x28, "UIItemImage::b offset mismatch");
static_assert(offsetof(UIItemImage, a)              == 0x2c, "UIItemImage::a offset mismatch");
static_assert(offsetof(UIItemImage, filename)       == 0x30, "UIItemImage::filename offset mismatch");
static_assert(offsetof(UIItemImage, widename)       == 0x50, "UIItemImage::widename offset mismatch");
static_assert(offsetof(UIItemImage, bufferSize)     == 0x70, "UIItemImage::bufferSize offset mismatch");
static_assert(offsetof(UIItemImage, image)          == 0x74, "UIItemImage::image offset mismatch");
static_assert(offsetof(UIItemImage, animGroup)      == 0x78, "UIItemImage::animGroup offset mismatch");
static_assert(offsetof(UIItemImage, runImage)       == 0x7c, "UIItemImage::runImage offset mismatch");
static_assert(offsetof(UIItemImage, currentImage)   == 0x80, "UIItemImage::currentImage offset mismatch");
static_assert(offsetof(UIItemImage, imageListCount) == 0x82, "UIItemImage::imageListCount offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace UIImageManager {

struct Entry {
    const char* name;     // +0x00
    int32_t     refCount; // +0x04 (>0 active refs, <0 delayed-free countdown)
    void*       image;    // +0x08
};

static_assert(sizeof(Entry) == 0x0c, "UIImageManager::Entry size mismatch");

void  Init();                                                 // Retail: 0x004ec6e0 | PDB: 0x004edf20
void  Process();                                              // Retail: 0x004ec760 | PDB: 0x004edfa0
void* LoadImageEntry(const char* name, uint32_t bufferSize);  // Retail: 0x004ec7a0 | PDB: 0x004edfe0 (LoadImageA)
void  FreeImage(const char* name, int delayFrames);           // Retail: 0x004ec880 | PDB: 0x004ee0c0

} // namespace UIImageManager

UIAnimRun*       UIItemImage_GetAnimRun(UIItem* item);                    // Retail: 0x004ec8f0 | PDB: 0x004ee130
UIAnimGroupSets* UIItemImage_GetAnimGroupSets(UIItem* item);              // Retail: 0x004ec910 | PDB: 0x004ee150
void             UIItemImage_Draw(UIItem* item, UIDrawInfo* drawInfo);    // Retail: 0x004eca30 | PDB: 0x004ee270
bool             UIItemImage_Init(UIItem* item);                          // Retail: 0x004ecda0 | PDB: 0x004ee5e0
void             UIItemImage_Destroy(UIItem* item);                       // Retail: 0x004ece30 | PDB: 0x004ee670
int              UIItemImage_Process(UIItem* item, UIMenu* menu, int ctrl); // Retail: 0x004ecea0 | PDB: 0x004ee6e0

#endif // GAME_MENU_UIITEMIMAGE_H
