#include "hooks_tier12_env_ui.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/EnvironmentalAwareness.h"
#include "game/menu/UIAnimation.h"
#include "game/menu/UIFadeGroup.h"
#include "game/menu/UIScrollbar.h"
#include "game/menu/UIStyle.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, >= 5 bytes, no relative branch in stolen bytes):
// game/EnvironmentalAwareness.cpp (7)
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
const uint8_t kPrologue_CheckSlopeSlide[7] = {
    0x8B, 0x4C, 0x24, 0x04, 0x8B, 0x51, 0x10
};
// game/menu/UIFadeGroup.cpp (5)
const uint8_t kPrologue_FadeInit[5] = {
    0xB8, 0x00, 0x00, 0x80, 0x3F
};
const uint8_t kPrologue_FadeIsZero[10] = {
    0x8B, 0x44, 0x24, 0x04, 0xD9, 0x05, 0x8C, 0xE9, 0xF0, 0x00
};
const uint8_t kPrologue_GameDBEax[5] = {
    0xA1, 0x98, 0x09, 0x0C, 0x01
};
const uint8_t kPrologue_UpdateFadeGroup[8] = {
    0x83, 0xEC, 0x10, 0x56, 0x8B, 0x74, 0x24, 0x18
};
// game/menu/UIAnimation.cpp (16)
const uint8_t kPrologue_AnimSoundDone[7] = {
    0x66, 0x8B, 0x41, 0x02, 0x66, 0x85, 0xC0
};
const uint8_t kPrologue_AnimColorGet[5] = {
    0x83, 0xEC, 0x18, 0x56, 0x57
};
const uint8_t kPrologue_AnimVecGet[5] = {
    0x83, 0xEC, 0x08, 0x56, 0x57
};
const uint8_t kPrologue_AnimSoundProc[7] = {
    0x53, 0x8B, 0xD9, 0x66, 0x8B, 0x43, 0x02
};
const uint8_t kPrologue_AnimSetDone[8] = {
    0x66, 0x8B, 0x01, 0x66, 0x3B, 0x44, 0x24, 0x08
};
const uint8_t kPrologue_AnimGroupFind[6] = {
    0x53, 0x56, 0x8B, 0x31, 0x33, 0xC0
};
const uint8_t kPrologue_AnimGroupMaxSnd[6] = {
    0x8B, 0x11, 0x33, 0xC0, 0x85, 0xD2
};
const uint8_t kPrologue_AnimRunClear[5] = {
    0x8B, 0x51, 0x08, 0x33, 0xC0
};
const uint8_t kPrologue_AnimRunHave[5] = {
    0x8B, 0x41, 0x04, 0x85, 0xC0
};
const uint8_t kPrologue_AnimRunDone[5] = {
    0x8B, 0xC1, 0x8B, 0x48, 0x04
};
const uint8_t kPrologue_AnimRunStack[6] = {
    0x57, 0x8B, 0xF9, 0x8B, 0x4F, 0x04
};
// game/menu/UIScrollbar.cpp (1) & game/menu/UIStyle.cpp (1)
const uint8_t kPrologue_ScrollbarDraw[6] = {
    0x81, 0xEC, 0xAC, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_StyleSetDefault[7] = {
    0x33, 0xC0, 0xBA, 0x00, 0x00, 0x80, 0x3F
};

struct Tier12Entry {
    const char*    name;
    uintptr_t      retailAddr;
    void*          detourFn;
    const uint8_t* prologue;
    size_t         prologueLen;
    InlineDetour   hook;
    volatile LONG  hits;
};

static inline void LogMilestone(const char* name, LONG hit)
{
    if (hit == 1000 || hit == 100000 || hit == 1000000) {
        HookLog("MILESTONE [%s]: %ld hits", name, static_cast<long>(hit));
    }
}

enum Tier12Index {
    // EnvironmentalAwareness.cpp (7)
    T12_DECOUPLE_LINKED_MOVE = 0,
    T12_APPLY_WEIGHT_TO_BODY,
    T12_CHECK_SLOPE_SLIDE,
    T12_DO_LINKED_MOVE,
    T12_CHECK_SWIM,
    T12_CHECK_EDGES_AND_WALLS,
    T12_CHECK_GRAVITY,
    // UIFadeGroup.cpp (5)
    T12_FADE_INIT,
    T12_FADE_IS_ZERO,
    T12_FADE_TRIGGER_OUT,
    T12_FADE_HIDE,
    T12_FADE_UPDATE,
    // UIAnimation.cpp (16)
    T12_ANIM_SOUND_DONE,
    T12_ANIM_COLOR_GET,
    T12_ANIM_TRANS_GET,
    T12_ANIM_SCALE_GET,
    T12_ANIM_SOUND_PROC,
    T12_ANIM_SET_DONE,
    T12_ANIM_GROUP_FIND,
    T12_ANIM_GROUP_SET_TRANS,
    T12_ANIM_GROUP_MAX_SND,
    T12_ANIM_RUN_CLEAR,
    T12_ANIM_RUN_START,
    T12_ANIM_RUN_HAVE,
    T12_ANIM_RUN_POP,
    T12_ANIM_RUN_DONE,
    T12_ANIM_RUN_USING,
    T12_ANIM_RUN_STACK,
    // UIScrollbar.cpp (1) & UIStyle.cpp (1)
    T12_SCROLLBAR_DRAW,
    T12_STYLE_SET_DEFAULT,
    T12_COUNT
};

extern Tier12Entry g_tier12Hooks[T12_COUNT];

// ---------------------------------------------------------------------------
// game/EnvironmentalAwareness.cpp wrappers (__cdecl)
// ---------------------------------------------------------------------------
static void __cdecl Detour_PhysicsDecoupleLinkedMove(Instance* instance)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_DECOUPLE_LINKED_MOVE].hits);
    PhysicsDecoupleLinkedMove(instance);
    if (hit == 1) {
        HookLog("FIRST HIT [PhysicsDecoupleLinkedMove] inst=%p", instance);
    } else {
        LogMilestone("PhysicsDecoupleLinkedMove", hit);
    }
}

static void __cdecl Detour_PhysicsApplyWeightToBody(
    unsigned int flags, Instance* instance, BaseInstance* target, float weight, const cdc::Vector3& pos)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_APPLY_WEIGHT_TO_BODY].hits);
    PhysicsApplyWeightToBody(flags, instance, target, weight, pos);
    if (hit == 1) {
        HookLog("FIRST HIT [PhysicsApplyWeightToBody] inst=%p target=%p w=%.2f",
                instance, target, static_cast<double>(weight));
    } else {
        LogMilestone("PhysicsApplyWeightToBody", hit);
    }
}

static int __cdecl Detour_PHYSICS_CheckSlopeSlide(PCollideInfo* pcollide)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_CHECK_SLOPE_SLIDE].hits);
    int res = PHYSICS_CheckSlopeSlide(pcollide);
    if (hit == 1) {
        HookLog("FIRST HIT [PHYSICS_CheckSlopeSlide] -> %d", res);
    } else {
        LogMilestone("PHYSICS_CheckSlopeSlide", hit);
    }
    return res;
}

static void __cdecl Detour_PhysicsDoLinkedMove(Instance* instance)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_DO_LINKED_MOVE].hits);
    PhysicsDoLinkedMove(instance);
    if (hit == 1) {
        HookLog("FIRST HIT [PhysicsDoLinkedMove] inst=%p", instance);
    } else {
        LogMilestone("PhysicsDoLinkedMove", hit);
    }
}

static int __cdecl Detour_PhysicsCheckSwim(Instance* instance, int Data, short Mode)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_CHECK_SWIM].hits);
    int res = PhysicsCheckSwim(instance, Data, Mode);
    if (hit == 1) {
        HookLog("FIRST HIT [PhysicsCheckSwim] inst=%p mode=%d -> 0x%X",
                instance, static_cast<int>(Mode), static_cast<unsigned>(res));
    } else {
        LogMilestone("PhysicsCheckSwim", hit);
    }
    return res;
}

static int __cdecl Detour_PhysicsCheckEdgesAndWalls(Instance* instance, int Data, short Mode, int flags)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_CHECK_EDGES_AND_WALLS].hits);
    int res = PhysicsCheckEdgesAndWalls(instance, Data, Mode, flags);
    if (hit == 1) {
        HookLog("FIRST HIT [PhysicsCheckEdgesAndWalls] inst=%p mode=%d -> 0x%X",
                instance, static_cast<int>(Mode), static_cast<unsigned>(res));
    } else {
        LogMilestone("PhysicsCheckEdgesAndWalls", hit);
    }
    return res;
}

static int __cdecl Detour_PhysicsCheckGravity(
    Instance* instance, int Data, short Mode, float weight, unsigned int weightFlags, int flags)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_CHECK_GRAVITY].hits);
    int res = PhysicsCheckGravity(instance, Data, Mode, weight, weightFlags, flags);
    if (hit == 1) {
        HookLog("FIRST HIT [PhysicsCheckGravity] inst=%p mode=%d -> 0x%X",
                instance, static_cast<int>(Mode), static_cast<unsigned>(res));
    } else {
        LogMilestone("PhysicsCheckGravity", hit);
    }
    return res;
}

// ---------------------------------------------------------------------------
// game/menu/UIFadeGroup.cpp wrappers (__cdecl)
// ---------------------------------------------------------------------------
static void __cdecl Detour_UIFadeGroupInit()
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_FADE_INIT].hits);
    UIFadeGroupInit();
    if (hit == 1) {
        HookLog("FIRST HIT [UIFadeGroupInit]");
    } else {
        LogMilestone("UIFadeGroupInit", hit);
    }
}

static bool __cdecl Detour_UIFadeGroupIsZero(UIFadeGroupType group)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_FADE_IS_ZERO].hits);
    bool res = UIFadeGroupIsZero(group);
    if (hit == 1) {
        HookLog("FIRST HIT [UIFadeGroupIsZero] grp=%d -> %d", static_cast<int>(group), res ? 1 : 0);
    } else {
        LogMilestone("UIFadeGroupIsZero", hit);
    }
    return res;
}

static void __cdecl Detour_UIFadeGroupTriggerFadeOut(UIFadeGroupType group)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_FADE_TRIGGER_OUT].hits);
    UIFadeGroupTriggerFadeOut(group);
    if (hit == 1) {
        HookLog("FIRST HIT [UIFadeGroupTriggerFadeOut] grp=%d", static_cast<int>(group));
    } else {
        LogMilestone("UIFadeGroupTriggerFadeOut", hit);
    }
}

static void __cdecl Detour_UIFadeGroupHide(UIFadeGroupType group)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_FADE_HIDE].hits);
    UIFadeGroupHide(group);
    if (hit == 1) {
        HookLog("FIRST HIT [UIFadeGroupHide] grp=%d", static_cast<int>(group));
    } else {
        LogMilestone("UIFadeGroupHide", hit);
    }
}

static void __cdecl Detour_UpdateFadeGroup(UIFadeGroupData* data)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_FADE_UPDATE].hits);
    UpdateFadeGroup(data);
    if (hit == 1) {
        HookLog("FIRST HIT [UpdateFadeGroup] id=%u", data ? static_cast<unsigned>(data->fadeGroupID) : 0u);
    } else {
        LogMilestone("UpdateFadeGroup", hit);
    }
}

// ---------------------------------------------------------------------------
// game/menu/UIAnimation.cpp wrappers (__thiscall)
// ---------------------------------------------------------------------------
static bool __thiscall Detour_UIAnimSound_IsAnimDone(const UIAnimSound* self, float time)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_SOUND_DONE].hits);
    bool res = self->IsAnimDone(time);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimSound::IsAnimDone] t=%.3f -> %d", static_cast<double>(time), res ? 1 : 0);
    } else {
        LogMilestone("UIAnimSound::IsAnimDone", hit);
    }
    return res;
}

static int16_t __thiscall Detour_UIAnimColor_GetAnimationValue(
    const UIAnimColor* self, float time, float* outA, float* outR, float* outG, float* outB)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_COLOR_GET].hits);
    int16_t res = self->GetAnimationValue(time, outA, outR, outG, outB);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimColor::GetAnimationValue] t=%.3f -> %d",
                static_cast<double>(time), static_cast<int>(res));
    } else {
        LogMilestone("UIAnimColor::GetAnimationValue", hit);
    }
    return res;
}

static int16_t __thiscall Detour_UIAnimTrans_GetAnimationValue(
    const UIAnimTrans* self, float time, float* outX, float* outY, float* outZ)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_TRANS_GET].hits);
    int16_t res = self->GetAnimationValue(time, outX, outY, outZ);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimTrans::GetAnimationValue] t=%.3f -> %d",
                static_cast<double>(time), static_cast<int>(res));
    } else {
        LogMilestone("UIAnimTrans::GetAnimationValue", hit);
    }
    return res;
}

static int16_t __thiscall Detour_UIAnimScale_GetAnimationValue(
    const UIAnimScale* self, float time, float* outX, float* outY, float* outZ)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_SCALE_GET].hits);
    int16_t res = self->GetAnimationValue(time, outX, outY, outZ);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimScale::GetAnimationValue] t=%.3f -> %d",
                static_cast<double>(time), static_cast<int>(res));
    } else {
        LogMilestone("UIAnimScale::GetAnimationValue", hit);
    }
    return res;
}

static void __thiscall Detour_UIAnimSound_Process(const UIAnimSound* self, UIAnimRun* run, float time)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_SOUND_PROC].hits);
    self->Process(run, time);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimSound::Process] t=%.3f", static_cast<double>(time));
    } else {
        LogMilestone("UIAnimSound::Process", hit);
    }
}

static bool __thiscall Detour_UIAnimSet_IsAnimDone(const UIAnimSet* self, float time, int16_t expectedType)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_SET_DONE].hits);
    bool res = self->IsAnimDone(time, expectedType);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimSet::IsAnimDone] t=%.3f type=%d -> %d",
                static_cast<double>(time), static_cast<int>(expectedType), res ? 1 : 0);
    } else {
        LogMilestone("UIAnimSet::IsAnimDone", hit);
    }
    return res;
}

static UIAnimSet* __thiscall Detour_UIAnimGroupSets_FindAnim(const UIAnimGroupSets* self, int16_t animType)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_GROUP_FIND].hits);
    UIAnimSet* res = self->FindAnim(animType);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimGroupSets::FindAnim] type=%d -> %p",
                static_cast<int>(animType), res);
    } else {
        LogMilestone("UIAnimGroupSets::FindAnim", hit);
    }
    return res;
}

static bool __thiscall Detour_UIAnimGroupSets_SetTransAnimData(
    UIAnimGroupSets* self, int16_t animType, int keyIdx, float x, float y, float z)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_GROUP_SET_TRANS].hits);
    bool res = self->SetTransAnimData(animType, keyIdx, x, y, z);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimGroupSets::SetTransAnimData] type=%d key=%d -> %d",
                static_cast<int>(animType), keyIdx, res ? 1 : 0);
    } else {
        LogMilestone("UIAnimGroupSets::SetTransAnimData", hit);
    }
    return res;
}

static int __thiscall Detour_UIAnimGroupSets_MaxPlayedSounds(const UIAnimGroupSets* self)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_GROUP_MAX_SND].hits);
    int res = self->MaxPlayedSounds();
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimGroupSets::MaxPlayedSounds] -> %d", res);
    } else {
        LogMilestone("UIAnimGroupSets::MaxPlayedSounds", hit);
    }
    return res;
}

static void __thiscall Detour_UIAnimRun_ClearAnimation(UIAnimRun* self)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_RUN_CLEAR].hits);
    self->ClearAnimation();
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimRun::ClearAnimation]");
    } else {
        LogMilestone("UIAnimRun::ClearAnimation", hit);
    }
}

static void __thiscall Detour_UIAnimRun_StartAnimSet(UIAnimRun* self, UIAnimSet* set)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_RUN_START].hits);
    self->StartAnimSet(set);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimRun::StartAnimSet] set=%p", set);
    } else {
        LogMilestone("UIAnimRun::StartAnimSet", hit);
    }
}

static bool __thiscall Detour_UIAnimRun_HaveAnim(const UIAnimRun* self)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_RUN_HAVE].hits);
    bool res = self->HaveAnim();
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimRun::HaveAnim] -> %d", res ? 1 : 0);
    } else {
        LogMilestone("UIAnimRun::HaveAnim", hit);
    }
    return res;
}

static void __thiscall Detour_UIAnimRun_PopAnimation(UIAnimRun* self, UIAnimStack* stack)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_RUN_POP].hits);
    self->PopAnimation(stack);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimRun::PopAnimation] stack=%p", stack);
    } else {
        LogMilestone("UIAnimRun::PopAnimation", hit);
    }
}

static bool __thiscall Detour_UIAnimRun_IsAnimDone(const UIAnimRun* self, int16_t expectedType)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_RUN_DONE].hits);
    bool res = self->IsAnimDone(expectedType);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimRun::IsAnimDone] type=%d -> %d",
                static_cast<int>(expectedType), res ? 1 : 0);
    } else {
        LogMilestone("UIAnimRun::IsAnimDone", hit);
    }
    return res;
}

static bool __thiscall Detour_UIAnimRun_IsUsingAnim(const UIAnimRun* self, int16_t animType)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_RUN_USING].hits);
    bool res = self->IsUsingAnim(animType);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimRun::IsUsingAnim] type=%d -> %d",
                static_cast<int>(animType), res ? 1 : 0);
    } else {
        LogMilestone("UIAnimRun::IsUsingAnim", hit);
    }
    return res;
}

static void __thiscall Detour_UIAnimRun_StackAnimation(UIAnimRun* self, UIAnimStack* stack, bool advanceTime)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_ANIM_RUN_STACK].hits);
    self->StackAnimation(stack, advanceTime);
    if (hit == 1) {
        HookLog("FIRST HIT [UIAnimRun::StackAnimation] adv=%d", advanceTime ? 1 : 0);
    } else {
        LogMilestone("UIAnimRun::StackAnimation", hit);
    }
}

// ---------------------------------------------------------------------------
// game/menu/UIScrollbar.cpp & UIStyle.cpp wrappers (__thiscall)
// ---------------------------------------------------------------------------
static void __thiscall Detour_UIScrollbar_Draw(
    const UIScrollbar* self, UIItem* owner, int startIndex, int endIndex, int totalItems)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_SCROLLBAR_DRAW].hits);
    self->Draw(owner, startIndex, endIndex, totalItems);
    if (hit == 1) {
        HookLog("FIRST HIT [UIScrollbar::Draw] [%d..%d / %d]", startIndex, endIndex, totalItems);
    } else {
        LogMilestone("UIScrollbar::Draw", hit);
    }
}

static void __thiscall Detour_UIStyleText_SetDefault(UIStyleText* self)
{
    LONG hit = InterlockedIncrement(&g_tier12Hooks[T12_STYLE_SET_DEFAULT].hits);
    self->SetDefault();
    if (hit == 1) {
        HookLog("FIRST HIT [UIStyleText::SetDefault]");
    } else {
        LogMilestone("UIStyleText::SetDefault", hit);
    }
}

Tier12Entry g_tier12Hooks[T12_COUNT] = {
    // EnvironmentalAwareness.cpp (7)
    { "PhysicsDecoupleLinkedMove",         0x00427680, reinterpret_cast<void*>(&Detour_PhysicsDecoupleLinkedMove),          kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16),    {}, 0 },
    { "PhysicsApplyWeightToBody",          0x00427720, reinterpret_cast<void*>(&Detour_PhysicsApplyWeightToBody),           kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16),    {}, 0 },
    { "PHYSICS_CheckSlopeSlide",           0x00427A00, reinterpret_cast<void*>(&Detour_PHYSICS_CheckSlopeSlide),            kPrologue_CheckSlopeSlide, sizeof(kPrologue_CheckSlopeSlide), {}, 0 },
    { "PhysicsDoLinkedMove",               0x00427A40, reinterpret_cast<void*>(&Detour_PhysicsDoLinkedMove),                kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16),    {}, 0 },
    { "PhysicsCheckSwim",                  0x00427B60, reinterpret_cast<void*>(&Detour_PhysicsCheckSwim),                   kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16),    {}, 0 },
    { "PhysicsCheckEdgesAndWalls",         0x00427F70, reinterpret_cast<void*>(&Detour_PhysicsCheckEdgesAndWalls),          kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16),    {}, 0 },
    { "PhysicsCheckGravity",               0x0042AF90, reinterpret_cast<void*>(&Detour_PhysicsCheckGravity),                kPrologue_FrameAlign16,    sizeof(kPrologue_FrameAlign16),    {}, 0 },
    // UIFadeGroup.cpp (5)
    { "UIFadeGroupInit",                   0x004EACC0, reinterpret_cast<void*>(&Detour_UIFadeGroupInit),                    kPrologue_FadeInit,        sizeof(kPrologue_FadeInit),        {}, 0 },
    { "UIFadeGroupIsZero",                 0x004EAE30, reinterpret_cast<void*>(&Detour_UIFadeGroupIsZero),                  kPrologue_FadeIsZero,      sizeof(kPrologue_FadeIsZero),      {}, 0 },
    { "UIFadeGroupTriggerFadeOut",         0x004EAF10, reinterpret_cast<void*>(&Detour_UIFadeGroupTriggerFadeOut),          kPrologue_GameDBEax,       sizeof(kPrologue_GameDBEax),       {}, 0 },
    { "UIFadeGroupHide",                   0x004EAF80, reinterpret_cast<void*>(&Detour_UIFadeGroupHide),                    kPrologue_GameDBEax,       sizeof(kPrologue_GameDBEax),       {}, 0 },
    { "UpdateFadeGroup",                   0x004EAFD0, reinterpret_cast<void*>(&Detour_UpdateFadeGroup),                    kPrologue_UpdateFadeGroup, sizeof(kPrologue_UpdateFadeGroup), {}, 0 },
    // UIAnimation.cpp (16)
    { "UIAnimSound::IsAnimDone",           0x004E7F90, reinterpret_cast<void*>(&Detour_UIAnimSound_IsAnimDone),             kPrologue_AnimSoundDone,   sizeof(kPrologue_AnimSoundDone),   {}, 0 },
    { "UIAnimColor::GetAnimationValue",    0x004E7FC0, reinterpret_cast<void*>(&Detour_UIAnimColor_GetAnimationValue),      kPrologue_AnimColorGet,    sizeof(kPrologue_AnimColorGet),    {}, 0 },
    { "UIAnimTrans::GetAnimationValue",    0x004E8290, reinterpret_cast<void*>(&Detour_UIAnimTrans_GetAnimationValue),      kPrologue_AnimVecGet,      sizeof(kPrologue_AnimVecGet),      {}, 0 },
    { "UIAnimScale::GetAnimationValue",    0x004E8400, reinterpret_cast<void*>(&Detour_UIAnimScale_GetAnimationValue),      kPrologue_AnimVecGet,      sizeof(kPrologue_AnimVecGet),      {}, 0 },
    { "UIAnimSound::Process",              0x004E8540, reinterpret_cast<void*>(&Detour_UIAnimSound_Process),                kPrologue_AnimSoundProc,   sizeof(kPrologue_AnimSoundProc),   {}, 0 },
    { "UIAnimSet::IsAnimDone",             0x004E85D0, reinterpret_cast<void*>(&Detour_UIAnimSet_IsAnimDone),               kPrologue_AnimSetDone,     sizeof(kPrologue_AnimSetDone),     {}, 0 },
    { "UIAnimGroupSets::FindAnim",         0x004E8670, reinterpret_cast<void*>(&Detour_UIAnimGroupSets_FindAnim),           kPrologue_AnimGroupFind,   sizeof(kPrologue_AnimGroupFind),   {}, 0 },
    { "UIAnimGroupSets::SetTransAnimData", 0x004E86B0, reinterpret_cast<void*>(&Detour_UIAnimGroupSets_SetTransAnimData),   kPrologue_AnimGroupFind,   sizeof(kPrologue_AnimGroupFind),   {}, 0 },
    { "UIAnimGroupSets::MaxPlayedSounds",  0x004E8720, reinterpret_cast<void*>(&Detour_UIAnimGroupSets_MaxPlayedSounds),    kPrologue_AnimGroupMaxSnd, sizeof(kPrologue_AnimGroupMaxSnd), {}, 0 },
    { "UIAnimRun::ClearAnimation",         0x004E8750, reinterpret_cast<void*>(&Detour_UIAnimRun_ClearAnimation),           kPrologue_AnimRunClear,    sizeof(kPrologue_AnimRunClear),    {}, 0 },
    { "UIAnimRun::StartAnimSet",           0x004E8790, reinterpret_cast<void*>(&Detour_UIAnimRun_StartAnimSet),             kPrologue_AnimRunClear,    sizeof(kPrologue_AnimRunClear),    {}, 0 },
    { "UIAnimRun::HaveAnim",               0x004E87E0, reinterpret_cast<void*>(&Detour_UIAnimRun_HaveAnim),                 kPrologue_AnimRunHave,     sizeof(kPrologue_AnimRunHave),     {}, 0 },
    { "UIAnimRun::PopAnimation",           0x004E8810, reinterpret_cast<void*>(&Detour_UIAnimRun_PopAnimation),             kPrologue_AnimRunHave,     sizeof(kPrologue_AnimRunHave),     {}, 0 },
    { "UIAnimRun::IsAnimDone",             0x004E8840, reinterpret_cast<void*>(&Detour_UIAnimRun_IsAnimDone),               kPrologue_AnimRunDone,     sizeof(kPrologue_AnimRunDone),     {}, 0 },
    { "UIAnimRun::IsUsingAnim",            0x004E8860, reinterpret_cast<void*>(&Detour_UIAnimRun_IsUsingAnim),              kPrologue_AnimRunHave,     sizeof(kPrologue_AnimRunHave),     {}, 0 },
    { "UIAnimRun::StackAnimation",         0x004E8880, reinterpret_cast<void*>(&Detour_UIAnimRun_StackAnimation),           kPrologue_AnimRunStack,    sizeof(kPrologue_AnimRunStack),    {}, 0 },
    // UIScrollbar.cpp (1) & UIStyle.cpp (1)
    { "UIScrollbar::Draw",                 0x004F8040, reinterpret_cast<void*>(&Detour_UIScrollbar_Draw),                   kPrologue_ScrollbarDraw,   sizeof(kPrologue_ScrollbarDraw),   {}, 0 },
    { "UIStyleText::SetDefault",           0x004F8380, reinterpret_cast<void*>(&Detour_UIStyleText_SetDefault),             kPrologue_StyleSetDefault, sizeof(kPrologue_StyleSetDefault), {}, 0 },
};

} // namespace

void HooksTier12_Install()
{
    HookLog("--- Installing Tier 12 EnvironmentalAwareness & Core UI Hooks ---");
    int installed = 0;
    for (int i = 0; i < T12_COUNT; ++i) {
        Tier12Entry& e = g_tier12Hooks[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("--- Tier 12 Hook Install Complete: %d / %d active ---", installed, T12_COUNT);
}

void HooksTier12_Remove()
{
    for (int i = T12_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier12Hooks[i].hook);
    }
}

void HooksTier12_LogSummary()
{
    HookLog("=== Tier 12 EnvironmentalAwareness & Core UI Summary ===");
    for (int i = 0; i < T12_COUNT; ++i) {
        const Tier12Entry& e = g_tier12Hooks[i];
        HookLog("  %-38s @ 0x%08lX [%s]: %8ld hits",
                e.name,
                static_cast<unsigned long>(e.retailAddr),
                e.hook.installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(e.hits));
    }
}
