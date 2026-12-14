#ifndef TRL_HOOK_TIER13_UI_CORE_H
#define TRL_HOOK_TIER13_UI_CORE_H

// Tier 13 hooks: Core UI text, button config, command stack, linear memory
// manager, and mouse region helpers:
//   game/menu/UIText.cpp (3)
//   game/menu/UIButtonConfig.cpp (7)
//   game/menu/UICommandManager.cpp (7)
//   game/menu/UIMemoryManager.cpp (12; skips SecuROM-wrapped DestroyHUD)
//   game/menu/UIMouse.cpp (8; skips SecuROM-wrapped + rel-call-prologue funcs)
void HooksTier13_Install();
void HooksTier13_Remove();
void HooksTier13_LogSummary();

#endif // TRL_HOOK_TIER13_UI_CORE_H
