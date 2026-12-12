#ifndef TRL_HOOK_TIER6_SHADOW_D3D_H
#define TRL_HOOK_TIER6_SHADOW_D3D_H

// Tier 6 hooks: Real-time shadow logic (shadow.cpp), PC D3D shadow renderer
// (d3dshadow.cpp + isse.cpp), PC D3D texture/state cache (d3dtextr.cpp),
// PC D3D FX/particle renderer (d3dfxdraw.cpp), and DrawGroupController.
void HooksTier6_Install();
void HooksTier6_Remove();
void HooksTier6_LogSummary();

#endif // TRL_HOOK_TIER6_SHADOW_D3D_H
