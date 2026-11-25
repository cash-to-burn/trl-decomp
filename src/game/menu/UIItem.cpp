#include "game/menu/UIItem.h"

#include "game/menu/UIItemGroupSelector.h"
#include "game/menu/UIItemImage.h"
#include "game/menu/UIItemMeter.h"
#include "game/menu/UIItemModel.h"
#include "game/menu/UIItemRRectOutline.h"
#include "game/menu/UIItemRect.h"
#include "game/menu/UIItemRoundedRect.h"
#include "game/menu/UIItemSlider.h"
#include "game/menu/UIItemText.h"
#include "game/menu/UIItemTextLog.h"
#include "game/menu/UIItemTextSelector.h"

// PDB: 0x004ed2f0
void UIItem::SetVirtualTable()
{
    switch (itemType) {
    case UIITEM_RECT:
        static_cast<UIItemRect*>(this)->SetVirtualTable();
        break;
    case UIITEM_ROUNDED_RECT:
        static_cast<UIItemRoundedRect*>(this)->SetVirtualTable();
        break;
    case UIITEM_RRECT_OUTLINE:
        static_cast<UIItemRRectOutline*>(this)->SetVirtualTable();
        break;
    case UIITEM_STATIC_TEXT:
        static_cast<UIItemStaticText*>(this)->SetVirtualTable();
        break;
    case UIITEM_DYNAMIC_TEXT:
        static_cast<UIItemDynamicText*>(this)->SetVirtualTable();
        break;
    case UIITEM_TEXT_LOG:
        static_cast<UIItemTextLog*>(this)->SetVirtualTable();
        break;
    case UIITEM_TEXT_SELECTOR:
        static_cast<UIItemTextSelector*>(this)->SetVirtualTable();
        break;
    case UIITEM_GROUP_SELECTOR:
        static_cast<UIItemGroupSelector*>(this)->SetVirtualTable();
        break;
    case UIITEM_IMAGE:
        static_cast<UIItemImage*>(this)->SetVirtualTable();
        break;
    case UIITEM_MODEL:
        static_cast<UIItemModel*>(this)->SetVirtualTable();
        break;
    case UIITEM_METER:
        static_cast<UIItemMeter*>(this)->SetVirtualTable();
        break;
    case UIITEM_SLIDER:
        static_cast<UIItemSlider*>(this)->SetVirtualTable();
        break;
    default:
        break;
    }
}

// PDB: 0x004ed3a0
void UIItem::GetAnchor(float* outX, float* outY) const
{
    float x = 0.0f;
    float y = 0.0f;
    switch (itemType) {
    case UIITEM_RECT:
        x = static_cast<const UIItemRect*>(this)->anchorX;
        y = static_cast<const UIItemRect*>(this)->anchorY;
        break;
    case UIITEM_ROUNDED_RECT:
        x = static_cast<const UIItemRoundedRect*>(this)->anchorX;
        y = static_cast<const UIItemRoundedRect*>(this)->anchorY;
        break;
    case UIITEM_RRECT_OUTLINE:
        x = static_cast<const UIItemRRectOutline*>(this)->anchorX;
        y = static_cast<const UIItemRRectOutline*>(this)->anchorY;
        break;
    case UIITEM_STATIC_TEXT:
    case UIITEM_DYNAMIC_TEXT:
        x = static_cast<const UIItemStaticText*>(this)->anchorX;
        y = static_cast<const UIItemStaticText*>(this)->anchorY;
        break;
    case UIITEM_TEXT_SELECTOR:
        x = static_cast<const UIItemTextSelector*>(this)->anchorX;
        y = static_cast<const UIItemTextSelector*>(this)->anchorY;
        break;
    case UIITEM_GROUP_SELECTOR:
        x = static_cast<const UIItemGroupSelector*>(this)->anchorX;
        y = static_cast<const UIItemGroupSelector*>(this)->anchorY;
        break;
    case UIITEM_IMAGE:
        x = static_cast<const UIItemImage*>(this)->anchorX;
        y = static_cast<const UIItemImage*>(this)->anchorY;
        break;
    case UIITEM_MODEL:
        x = static_cast<const UIItemModel*>(this)->anchorX;
        y = static_cast<const UIItemModel*>(this)->anchorY;
        break;
    case UIITEM_METER:
        x = static_cast<const UIItemMeter*>(this)->anchorX;
        y = static_cast<const UIItemMeter*>(this)->anchorY;
        break;
    case UIITEM_SLIDER:
        x = static_cast<const UIItemSlider*>(this)->startAnchorX;
        y = static_cast<const UIItemSlider*>(this)->startAnchorY;
        break;
    default:
        break;
    }
    if (outX) {
        *outX = x;
    }
    if (outY) {
        *outY = y;
    }
}
