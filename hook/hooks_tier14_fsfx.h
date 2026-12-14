#ifndef TRL_HOOK_TIER14_FSFX_H
#define TRL_HOOK_TIER14_FSFX_H

// Tier 14 hooks: Fullscreen post-processing FX subsystem (cdcRender/pc/fsfx):
//   PCRenderEffect static helpers (2)
//   PCBloomEffect + 10-arg DrawQuad (6)
//   PCColorDOFEffect (5)
//   PCEffectManager (15)
//   PCFeedbackEffect (5)
//   PCFinishEffect (3)
//   PCNoiseEffect (3)
//   PCWaterEffect (5)
void HooksTier14_Install();
void HooksTier14_Remove();
void HooksTier14_LogSummary();

#endif // TRL_HOOK_TIER14_FSFX_H
