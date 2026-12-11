#ifndef TRL_HOOK_TIER5_RENDER_PLAYER_H
#define TRL_HOOK_TIER5_RENDER_PLAYER_H

// Tier 5 hooks: PC 3D Transform pipeline (transform.cpp), PC RenderLayer
// (RenderLayer.cpp), 3D visibility/draw pipeline (Pipe3d.cpp), and remaining
// non-SecuROM combat/movement helpers from playerlib.cpp.
void HooksTier5_Install();
void HooksTier5_Remove();
void HooksTier5_LogSummary();

#endif // TRL_HOOK_TIER5_RENDER_PLAYER_H
