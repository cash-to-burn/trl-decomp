#ifndef TRL_HOOK_TIER8_TERRAIN_FX_VRAM_H
#define TRL_HOOK_TIER8_TERRAIN_FX_VRAM_H

// Tier 8 hooks: Terrain/portal/fog/FSFX pipeline (terrain.cpp),
// wet & dirty character FX (fxWetDirty.cpp), and PC VRAM cache (vram.cpp).
void HooksTier8_Install();
void HooksTier8_Remove();
void HooksTier8_LogSummary();

#endif // TRL_HOOK_TIER8_TERRAIN_FX_VRAM_H
