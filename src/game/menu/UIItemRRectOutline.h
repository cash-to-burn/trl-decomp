#ifndef GAME_MENU_UIITEMRRECTOUTLINE_H
#define GAME_MENU_UIITEMRRECTOUTLINE_H

#include "game/menu/UIItemRect.h"

#include <cstddef>
#include <cstdint>

struct UIDrawInfo;

// PDB TI: 0x9b3a / size: 0x50 (80 bytes)
struct UIItemRRectOutline : public UIItem {
    int8_t             alignHorz;         // +0x08
    int8_t             alignVert;         // +0x09
    uint8_t            fadeGroupID;       // +0x0a
    uint8_t            fadeGroupID2;      // +0x0b
    int8_t             regHeightAdjustID; // +0x0c
    int8_t             roundQuadCount;    // +0x0d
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
    float              thickness;         // +0x30
    float              topLeftU;          // +0x34
    float              topLeftV;          // +0x38
    float              bottomRightU;      // +0x3c
    float              bottomRightV;      // +0x40
    int32_t            textureID;         // +0x44
    UIStyleRect*       style;             // +0x48
    UIItemRectRunData* runRect;           // +0x4c

    void SetVirtualTable();               // Retail: 0x004f0080 | PDB: 0x004f18b0
    void DrawRoundedRect(uint32_t drawFlags, float cx, float cy, float z,
                         int32_t texID, float rx, float ry, uint32_t color,
                         float thickY, float thickX, float cu, float cv,
                         float urx, float ury, float uthickX, float uthickY,
                         float dirX, float dirY); // Retail: 0x004f0090 | PDB: 0x004f18c0
    void DrawRect(UIDrawInfo* drawInfo);  // Retail: 0x004f0440 | PDB: 0x004f1c70
};

static_assert(sizeof(UIItemRRectOutline) == 0x50, "UIItemRRectOutline size mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UIItemRRectOutline, alignHorz)         == 0x08, "UIItemRRectOutline::alignHorz offset mismatch");
static_assert(offsetof(UIItemRRectOutline, alignVert)         == 0x09, "UIItemRRectOutline::alignVert offset mismatch");
static_assert(offsetof(UIItemRRectOutline, fadeGroupID)       == 0x0a, "UIItemRRectOutline::fadeGroupID offset mismatch");
static_assert(offsetof(UIItemRRectOutline, fadeGroupID2)      == 0x0b, "UIItemRRectOutline::fadeGroupID2 offset mismatch");
static_assert(offsetof(UIItemRRectOutline, regHeightAdjustID) == 0x0c, "UIItemRRectOutline::regHeightAdjustID offset mismatch");
static_assert(offsetof(UIItemRRectOutline, roundQuadCount)    == 0x0d, "UIItemRRectOutline::roundQuadCount offset mismatch");
static_assert(offsetof(UIItemRRectOutline, rectFlags)         == 0x0e, "UIItemRRectOutline::rectFlags offset mismatch");
static_assert(offsetof(UIItemRRectOutline, anchorZ)           == 0x12, "UIItemRRectOutline::anchorZ offset mismatch");
static_assert(offsetof(UIItemRRectOutline, anchorX)           == 0x14, "UIItemRRectOutline::anchorX offset mismatch");
static_assert(offsetof(UIItemRRectOutline, anchorY)           == 0x18, "UIItemRRectOutline::anchorY offset mismatch");
static_assert(offsetof(UIItemRRectOutline, wideXOffset)       == 0x1c, "UIItemRRectOutline::wideXOffset offset mismatch");
static_assert(offsetof(UIItemRRectOutline, width)             == 0x20, "UIItemRRectOutline::width offset mismatch");
static_assert(offsetof(UIItemRRectOutline, height)            == 0x24, "UIItemRRectOutline::height offset mismatch");
static_assert(offsetof(UIItemRRectOutline, rwidth)            == 0x28, "UIItemRRectOutline::rwidth offset mismatch");
static_assert(offsetof(UIItemRRectOutline, rheight)           == 0x2c, "UIItemRRectOutline::rheight offset mismatch");
static_assert(offsetof(UIItemRRectOutline, thickness)         == 0x30, "UIItemRRectOutline::thickness offset mismatch");
static_assert(offsetof(UIItemRRectOutline, topLeftU)          == 0x34, "UIItemRRectOutline::topLeftU offset mismatch");
static_assert(offsetof(UIItemRRectOutline, topLeftV)          == 0x38, "UIItemRRectOutline::topLeftV offset mismatch");
static_assert(offsetof(UIItemRRectOutline, bottomRightU)      == 0x3c, "UIItemRRectOutline::bottomRightU offset mismatch");
static_assert(offsetof(UIItemRRectOutline, bottomRightV)      == 0x40, "UIItemRRectOutline::bottomRightV offset mismatch");
static_assert(offsetof(UIItemRRectOutline, textureID)         == 0x44, "UIItemRRectOutline::textureID offset mismatch");
static_assert(offsetof(UIItemRRectOutline, style)             == 0x48, "UIItemRRectOutline::style offset mismatch");
static_assert(offsetof(UIItemRRectOutline, runRect)           == 0x4c, "UIItemRRectOutline::runRect offset mismatch");
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

bool             UIItemRRectOutline_Init(UIItem* item);                       // Retail: 0x004eff40 | PDB: 0x004f1770
void             UIItemRRectOutline_Destroy(UIItem* item);                    // Retail: 0x004effd0 | PDB: 0x004f1800
void             UIItemRRectOutline_SetColor(UIItem* item, uint32_t color);   // Retail: 0x004efff0 | PDB: 0x004f1820
void             UIItemRRectOutline_ResetColor(UIItem* item);                 // Retail: 0x004f0010 | PDB: 0x004f1840
void             UIItemRRectOutline_SetAlphaMod(UIItem* item, float alpha);   // Retail: 0x004f0030 | PDB: 0x004f1860
UIAnimRun*       UIItemRRectOutline_GetAnimRun(UIItem* item);                 // Retail: 0x004f0050 | PDB: 0x004f1880
UIAnimGroupSets* UIItemRRectOutline_GetAnimGroupSets(UIItem* item);           // Retail: 0x004f0070 | PDB: 0x004f18a0
void             UIItemRRectOutline_Draw(UIItem* item, UIDrawInfo* drawInfo); // Retail: 0x004f0da0 | PDB: 0x004f25d0

#endif // GAME_MENU_UIITEMRRECTOUTLINE_H
