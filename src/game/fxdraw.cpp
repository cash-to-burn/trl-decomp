#include "game/fxdraw.h"

#include "game/Draw2D.h"

void FX_DrawSprite(_FX_PRIM* prim)
{
    if (!prim || prim->timeToLive == 0) {
        return;
    }
}

void FX_DrawModel(_FX_PRIM* prim)
{
    if (!prim || prim->timeToLive == 0) {
        return;
    }
}

void FX_DrawBlastring(_FXBlastringEffect* effect)
{
    if (!effect || effect->header.lifeTime == 0) {
        return;
    }
}

void FX_DrawRibbon(_FXRibbon* ribbon)
{
    if (!ribbon || ribbon->header.lifeTime == 0 || ribbon->numberVerts < 2) {
        return;
    }
}

void FX_DrawLightning(_FXLightning* lightning)
{
    if (!lightning || lightning->header.lifeTime == 0) {
        return;
    }
}

// PDB: 0x00437ac0
void FX_DrawWeather()
{
}

void FX_DrawScreenFlash(unsigned int color, float alpha)
{
    if (alpha <= 0.0f) {
        return;
    }
    unsigned int a = static_cast<unsigned int>(alpha * 255.0f);
    if (a > 255u) {
        a = 255u;
    }
    Draw2D_FullRect(0.0f, (color & 0x00FFFFFFu) | (a << 24));
}

void FX_DrawList(_FXTracker* fxTracker)
{
    if (!fxTracker) {
        return;
    }
    NodeType* node = fxTracker->usedPrimListSprite.next;
    while (node) {
        FX_DrawSprite(reinterpret_cast<_FX_PRIM*>(node));
        node = node->next;
    }
    node = fxTracker->usedPrimListModel.next;
    while (node) {
        FX_DrawModel(reinterpret_cast<_FX_PRIM*>(node));
        node = node->next;
    }
}

void FX_DrawAllGeneralEffects(_FXTracker* fxTracker)
{
    if (!fxTracker) {
        return;
    }
    FX_DrawList(fxTracker);
    _FXGeneralEffect* curr = FX_GeneralEffectTracker;
    while (curr) {
        if (curr->lifeTime > 0) {
            switch (curr->effectType) {
            case 1:
                FX_DrawRibbon(reinterpret_cast<_FXRibbon*>(curr));
                break;
            case 2:
                FX_DrawLightning(reinterpret_cast<_FXLightning*>(curr));
                break;
            case 3:
                FX_DrawBlastring(reinterpret_cast<_FXBlastringEffect*>(curr));
                break;
            default:
                break;
            }
        }
        curr = curr->next;
    }
    FX_DrawWeather();
}
