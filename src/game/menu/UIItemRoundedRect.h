#ifndef GAME_MENU_UIITEMROUNDEDRECT_H
#define GAME_MENU_UIITEMROUNDEDRECT_H

#include "game/menu/UIItemRect.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;

// PDB TI: 0x9b45 / size: 0x4c (76 bytes)
struct UIItemRoundedRect : public UIItem {
    int8_t             alignHorz;         // +0x08
    int8_t             alignVert;         // +0x09
    uint8_t            fadeGroupID;       // +0x0a
    uint8_t            fadeGroupID2;      // +0x0b
    int8_t             regHeightAdjustID; // +0x0c
    int8_t             roundTriCount;     // +0x0d
    uint16_t           rectFlags;         // +0x0e (bit 12 = flatBottom, bit 13 = adjustY, bit 14 = noPosScale, bit 15 = noWideScale)
    uint16_t           pad;               // +0x10
    int16_t            anchorZ;           // +0x12
    float              anchorX;           // +0x14
    float              anchorY;           // +0x18
    float              wideXOffset;       // +0x1c
    float              width;             // +0x20
    float              height;            // +0x24
    float              rwidth;            // +0x28
    float              rheight;           // +0x2c
    float              topLeftU;          // +0x30
    float              topLeftV;          // +0x34
    float              bottomRightU;      // +0x38
    float              bottomRightV;      // +0x3c
    int32_t            textureID;         // +0x40
    UIStyleRect*       style;             // +0x44
    UIItemRectRunData* runRect;           // +0x48

    void SetVirtualTable();                                   // Retail: 0x004ef4e0 | PDB: 0x004f0d10
    void DrawRoundedRect(uint32_t drawFlags, float cx, float cy, float z,
                         int32_t texID, float rx, float ry, uint32_t color,
                         float cu, float cv, float urx, float ury,
                         float dirX, float dirY);             // Retail: 0x004ef4f0 | PDB: 0x004f0d20
    void DrawRect(UIDrawInfo* drawInfo);                      // Retail: 0x004ef780 | PDB: 0x004f0fb0
};

static_assert(sizeof(UIItemRoundedRect) == 0x4c, "UIItemRoundedRect size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemRoundedRect, alignHorz)         == 0x08, "UIItemRoundedRect::alignHorz offset mismatch");
static_assert(offsetof(UIItemRoundedRect, alignVert)         == 0x09, "UIItemRoundedRect::alignVert offset mismatch");
static_assert(offsetof(UIItemRoundedRect, fadeGroupID)       == 0x0a, "UIItemRoundedRect::fadeGroupID offset mismatch");
static_assert(offsetof(UIItemRoundedRect, fadeGroupID2)      == 0x0b, "UIItemRoundedRect::fadeGroupID2 offset mismatch");
static_assert(offsetof(UIItemRoundedRect, regHeightAdjustID) == 0x0c, "UIItemRoundedRect::regHeightAdjustID offset mismatch");
static_assert(offsetof(UIItemRoundedRect, roundTriCount)     == 0x0d, "UIItemRoundedRect::roundTriCount offset mismatch");
static_assert(offsetof(UIItemRoundedRect, rectFlags)         == 0x0e, "UIItemRoundedRect::rectFlags offset mismatch");
static_assert(offsetof(UIItemRoundedRect, anchorZ)           == 0x12, "UIItemRoundedRect::anchorZ offset mismatch");
static_assert(offsetof(UIItemRoundedRect, anchorX)           == 0x14, "UIItemRoundedRect::anchorX offset mismatch");
static_assert(offsetof(UIItemRoundedRect, anchorY)           == 0x18, "UIItemRoundedRect::anchorY offset mismatch");
static_assert(offsetof(UIItemRoundedRect, wideXOffset)       == 0x1c, "UIItemRoundedRect::wideXOffset offset mismatch");
static_assert(offsetof(UIItemRoundedRect, width)             == 0x20, "UIItemRoundedRect::width offset mismatch");
static_assert(offsetof(UIItemRoundedRect, height)            == 0x24, "UIItemRoundedRect::height offset mismatch");
static_assert(offsetof(UIItemRoundedRect, rwidth)            == 0x28, "UIItemRoundedRect::rwidth offset mismatch");
static_assert(offsetof(UIItemRoundedRect, rheight)           == 0x2c, "UIItemRoundedRect::rheight offset mismatch");
static_assert(offsetof(UIItemRoundedRect, topLeftU)          == 0x30, "UIItemRoundedRect::topLeftU offset mismatch");
static_assert(offsetof(UIItemRoundedRect, topLeftV)          == 0x34, "UIItemRoundedRect::topLeftV offset mismatch");
static_assert(offsetof(UIItemRoundedRect, bottomRightU)      == 0x38, "UIItemRoundedRect::bottomRightU offset mismatch");
static_assert(offsetof(UIItemRoundedRect, bottomRightV)      == 0x3c, "UIItemRoundedRect::bottomRightV offset mismatch");
static_assert(offsetof(UIItemRoundedRect, textureID)         == 0x40, "UIItemRoundedRect::textureID offset mismatch");
static_assert(offsetof(UIItemRoundedRect, style)             == 0x44, "UIItemRoundedRect::style offset mismatch");
static_assert(offsetof(UIItemRoundedRect, runRect)           == 0x48, "UIItemRoundedRect::runRect offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

bool             UIItemRoundedRect_Init(UIItem* item);                       // Retail: 0x004ef3f0 | PDB: 0x004f0c00
void             UIItemRoundedRect_Destroy(UIItem* item);                    // Retail: 0x004ef480 | PDB: 0x004f0c90
void             UIItemRoundedRect_SetColor(UIItem* item, uint32_t color);   // Retail: 0x004eede0 (ICF) | PDB: 0x004f0cb0
void             UIItemRoundedRect_ResetColor(UIItem* item);                 // Retail: 0x004eee00 (ICF) | PDB: 0x004f0cd0
void             UIItemRoundedRect_SetAlphaMod(UIItem* item, float alpha);   // Retail: 0x004ef4a0 | PDB: 0x004f0cf0
UIAnimRun*       UIItemRoundedRect_GetAnimRun(UIItem* item);                 // Retail: 0x004ef4c0 | PDB: 0x004f0ce0
UIAnimGroupSets* UIItemRoundedRect_GetAnimGroupSets(UIItem* item);           // Retail: 0x004eee20 (ICF) | PDB: 0x004f0640
void             UIItemRoundedRect_Draw(UIItem* item, UIDrawInfo* drawInfo); // Retail: 0x004eff00 | PDB: 0x004f1730

#endif // GAME_MENU_UIITEMROUNDEDRECT_H
