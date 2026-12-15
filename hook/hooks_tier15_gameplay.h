#ifndef TRL_HOOK_TIER15_GAMEPLAY_H
#define TRL_HOOK_TIER15_GAMEPLAY_H

// Tier 15 hooks: Core gameplay systems & progression modules:
//   game/List.cpp (3)
//   game/GameValue.cpp (26; skips 6 rel-call-at-byte-4 setters + shared ICF ret)
//   game/Rewards.cpp (16; skips SecuROM-wrapped Reward_GetLevelBronzeCollected)
//   game/stats.cpp (2; skips rel-call-at-byte-4 STATS_UpdateCurrentPercentComplete)
//   game/unlocks.cpp (7; skips SecuROM UnlockItem::IsUnlocked + rel-call UpdateGameValues)
//   game/chronicle.cpp (12)
//   game/TimeTrial.cpp (1; skips rel-call-at-byte-2 TimeTrial_OKDialog)
void HooksTier15_Install();
void HooksTier15_Remove();
void HooksTier15_LogSummary();

#endif // TRL_HOOK_TIER15_GAMEPLAY_H
