#ifndef TRL_HOOK_TIER7_D3D_WORLD_H
#define TRL_HOOK_TIER7_D3D_WORLD_H

// Tier 7 hooks: PC D3D9 world & character rendering pipeline —
// d3dinstance.cpp, d3dterrain.cpp (non-vtable helpers), pcbgobject.cpp,
// and RenderRA.cpp.
void HooksTier7_Install();
void HooksTier7_Remove();
void HooksTier7_LogSummary();

#endif // TRL_HOOK_TIER7_D3D_WORLD_H
