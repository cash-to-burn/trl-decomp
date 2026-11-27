#ifndef GAME_MENU_UIITEMRECT_H
#define GAME_MENU_UIITEMRECT_H

#include "game/menu/UIAnimation.h"
#include "game/menu/UIItem.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;
struct UIMenu;

// PDB TI: 0x9b3c / size: 0x08 (8 bytes)
struct UIStyleRect {
    uint32_t         color;     // +0x00
    UIAnimGroupSets* animGroup; // +0x04
};

static_assert(sizeof(UIStyleRect) == 0x08, "UIStyleRect size mismatch");
static_assert(offsetof(UIStyleRect, color)     == 0x00, "UIStyleRect::color offset mismatch");
static_assert(offsetof(UIStyleRect, animGroup) == 0x04, "UIStyleRect::animGroup offset mismatch");

// PDB TI: 0x9b2d / size: 0x20 (32 bytes)
struct UIItemRectRunData {
    int32_t   refCount;           // +0x00
    uint32_t  resetColor;         // +0x04
    uint32_t  currColor;          // +0x08
    float     alphaMod;           // +0x0c
    float     frameTimeRemaining; // +0x10
    UIAnimRun animRun;            // +0x14
};

static_assert(sizeof(UIItemRectRunData) == 0x20, "UIItemRectRunData size mismatch");
static_assert(offsetof(UIItemRectRunData, refCount)           == 0x00, "UIItemRectRunData::refCount offset mismatch");
static_assert(offsetof(UIItemRectRunData, resetColor)         == 0x04, "UIItemRectRunData::resetColor offset mismatch");
static_assert(offsetof(UIItemRectRunData, currColor)          == 0x08, "UIItemRectRunData::currColor offset mismatch");
static_assert(offsetof(UIItemRectRunData, alphaMod)           == 0x0c, "UIItemRectRunData::alphaMod offset mismatch");
static_assert(offsetof(UIItemRectRunData, frameTimeRemaining) == 0x10, "UIItemRectRunData::frameTimeRemaining offset mismatch");
static_assert(offsetof(UIItemRectRunData, animRun)            == 0x14, "UIItemRectRunData::animRun offset mismatch");

// PDB TI: 0x9b4c / size: 0x50 (80 bytes) + trailing int32_t textureAnims[textureListCount]
struct UIItemRect : public UIItem {
    int8_t             alignHorz;          // +0x08
    int8_t             alignVert;          // +0x09
    int8_t             regHeightAdjustID;  // +0x0a
    int8_t             textureListCount;   // +0x0b
    int8_t             textureIndex;       // +0x0c
    uint8_t            fadeGroupID;        // +0x0d
    uint8_t            fadeGroupID2;       // +0x0e
    int8_t             pad1;               // +0x0f
    uint16_t           rectFlags;          // +0x10
    int16_t            anchorZ;            // +0x12
    uint16_t           hideFnID;           // +0x14
    uint16_t           hideFnGameValue;    // +0x16
    int32_t            hideFnParam;        // +0x18
    float              anchorX;            // +0x1c
    float              anchorY;            // +0x20
    float              wideXOffset;        // +0x24
    float              width;              // +0x28
    float              height;             // +0x2c
    float              topLeftU;           // +0x30
    float              topLeftV;           // +0x34
    float              bottomRightU;       // +0x38
    float              bottomRightV;       // +0x3c
    int32_t            textureID;          // +0x40
    UIStyleRect*       style;              // +0x44
    UIItemRectRunData* runRect;            // +0x48
    float              textureAnimSpeed;   // +0x4c

    const int32_t* TextureAnims() const
    {
        return reinterpret_cast<const int32_t*>(
            reinterpret_cast<const uint8_t*>(this) + 0x50);
    }

    void SetVirtualTable();                       // Retail: 0x004eee30 | PDB: 0x004f0640
    int  ProcessRect(UIMenu* menu, int ctrl);     // Retail: 0x004eee40 | PDB: 0x004f0650
    void DrawRect(UIDrawInfo* drawInfo);          // Retail: 0x004eeeb0 | PDB: 0x004f06c0
};

static_assert(sizeof(UIItemRect) == 0x50, "UIItemRect size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemRect, alignHorz)         == 0x08, "UIItemRect::alignHorz offset mismatch");
static_assert(offsetof(UIItemRect, alignVert)         == 0x09, "UIItemRect::alignVert offset mismatch");
static_assert(offsetof(UIItemRect, regHeightAdjustID) == 0x0a, "UIItemRect::regHeightAdjustID offset mismatch");
static_assert(offsetof(UIItemRect, textureListCount)  == 0x0b, "UIItemRect::textureListCount offset mismatch");
static_assert(offsetof(UIItemRect, textureIndex)      == 0x0c, "UIItemRect::textureIndex offset mismatch");
static_assert(offsetof(UIItemRect, fadeGroupID)       == 0x0d, "UIItemRect::fadeGroupID offset mismatch");
static_assert(offsetof(UIItemRect, fadeGroupID2)      == 0x0e, "UIItemRect::fadeGroupID2 offset mismatch");
static_assert(offsetof(UIItemRect, rectFlags)         == 0x10, "UIItemRect::rectFlags offset mismatch");
static_assert(offsetof(UIItemRect, anchorZ)           == 0x12, "UIItemRect::anchorZ offset mismatch");
static_assert(offsetof(UIItemRect, hideFnID)          == 0x14, "UIItemRect::hideFnID offset mismatch");
static_assert(offsetof(UIItemRect, hideFnGameValue)   == 0x16, "UIItemRect::hideFnGameValue offset mismatch");
static_assert(offsetof(UIItemRect, hideFnParam)       == 0x18, "UIItemRect::hideFnParam offset mismatch");
static_assert(offsetof(UIItemRect, anchorX)           == 0x1c, "UIItemRect::anchorX offset mismatch");
static_assert(offsetof(UIItemRect, anchorY)           == 0x20, "UIItemRect::anchorY offset mismatch");
static_assert(offsetof(UIItemRect, wideXOffset)       == 0x24, "UIItemRect::wideXOffset offset mismatch");
static_assert(offsetof(UIItemRect, width)             == 0x28, "UIItemRect::width offset mismatch");
static_assert(offsetof(UIItemRect, height)            == 0x2c, "UIItemRect::height offset mismatch");
static_assert(offsetof(UIItemRect, topLeftU)          == 0x30, "UIItemRect::topLeftU offset mismatch");
static_assert(offsetof(UIItemRect, topLeftV)          == 0x34, "UIItemRect::topLeftV offset mismatch");
static_assert(offsetof(UIItemRect, bottomRightU)      == 0x38, "UIItemRect::bottomRightU offset mismatch");
static_assert(offsetof(UIItemRect, bottomRightV)      == 0x3c, "UIItemRect::bottomRightV offset mismatch");
static_assert(offsetof(UIItemRect, textureID)         == 0x40, "UIItemRect::textureID offset mismatch");
static_assert(offsetof(UIItemRect, style)             == 0x44, "UIItemRect::style offset mismatch");
static_assert(offsetof(UIItemRect, runRect)           == 0x48, "UIItemRect::runRect offset mismatch");
static_assert(offsetof(UIItemRect, textureAnimSpeed)  == 0x4c, "UIItemRect::textureAnimSpeed offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

bool             UIItemRect_Init(UIItem* item);                             // Retail: 0x004eece0 | PDB: 0x004f0510
void             UIItemRect_Destroy(UIItem* item);                          // Retail: 0x004eed90 | PDB: 0x004f05c0
void             UIItemRect_SetColor(UIItem* item, uint32_t color);         // Retail: 0x004eede0 | PDB: 0x004f0cc0
void             UIItemRect_ResetColor(UIItem* item);                       // Retail: 0x004eee00 | PDB: 0x004f0600
void             UIItemRect_SetAlphaMod(UIItem* item, float alpha);         // Retail: 0x004ef4a0 (ICF) | PDB: 0x004f0620
UIAnimRun*       UIItemRect_GetAnimRun(UIItem* item);                       // Retail: 0x004ef4c0 (ICF) | PDB: 0x004f0610
UIAnimGroupSets* UIItemRect_GetAnimGroupSets(UIItem* item);                 // Retail: 0x004eee20 | PDB: 0x004f0640
void             UIItemRect_Draw(UIItem* item, UIDrawInfo* drawInfo);       // Retail: 0x004ef350 | PDB: 0x004f0b60
int              UIItemRect_Process(UIItem* item, UIMenu* menu, int ctrl);  // Retail: 0x004ef3c0 | PDB: 0x004f0bd0

#endif // GAME_MENU_UIITEMRECT_H
