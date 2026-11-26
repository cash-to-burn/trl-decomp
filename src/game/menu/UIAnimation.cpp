// ============================================================================
// game/menu/UIAnimation.cpp — Retail-verified decompilation of
// game/menu/UIAnimation.obj
// Retail trl.exe range: 0x004e7f90..0x004e899f (16 functions, 2,462 B)
// PDB module: game/menu/UIAnimation.obj (tr7.pdb stream 309, delta -0x1580)
// ============================================================================

#include "game/menu/UIAnimation.h"

#include <cmath>

namespace {

constexpr uintptr_t kAddr_FrameDeltaMicros = 0x010e53c0; // uint32_t microseconds
constexpr float kMicrosToSeconds = 1e-6f;                // 0x00f04230

// Layout of UIAnimStack entry (stride 0x34, 4 entries starting at +0x10, depth at +0x0c)
struct UIAnimStackEntry {
    int16_t colorKind; // 0x00
    int16_t pad02;     // 0x02
    float colorA;      // 0x04
    float colorR;      // 0x08
    float colorG;      // 0x0c
    float colorB;      // 0x10
    int16_t transKind; // 0x14
    int16_t pad16;     // 0x16
    float transX;      // 0x18
    float transY;      // 0x1c
    float transZ;      // 0x20
    int16_t scaleKind; // 0x24
    int16_t pad26;     // 0x26
    float scaleX;      // 0x28
    float scaleY;      // 0x2c
    float scaleZ;      // 0x30
};
static_assert(sizeof(UIAnimStackEntry) == 0x34, "UIAnimStackEntry size mismatch");

// 0x005c5530 (DYNSFX_StartSfx)
inline int32_t Call_DYNSFX_StartSfx(int32_t sfxId)
{
    return reinterpret_cast<int32_t (*)(int32_t)>(0x005c5530)(sfxId);
}

// 0x004eb380 (UIAnimStack::Pop)
inline void Call_UIAnimStack_Pop(UIAnimStack* stack)
{
    using Fn = void (__thiscall*)(UIAnimStack*);
    reinterpret_cast<Fn>(0x004eb380)(stack);
}

} // anonymous namespace

// 0x004e7f90 (PDB: 0x004e9510)
bool UIAnimSound::IsAnimDone(float time) const
{
    if (animCount == 0) {
        return true;
    }
    const UIAnimDataSound* data = GetData();
    return data[animCount - 1].startTime <= time;
}

// 0x004e7fc0 (PDB: 0x004e9540)
int16_t UIAnimColor::GetAnimationValue(float time, float* outA, float* outR, float* outG, float* outB) const
{
    if (animCount == 0) {
        return kUI_UNK_DataKind;
    }

    const UIAnimDataColor* data = GetData();
    int lastIdx = static_cast<int>(animCount) - 1;
    const UIAnimDataColor& last = data[lastIdx];

    if (time >= last.timeEnd) {
        if (lastIdx > 0 && (static_cast<uint16_t>(flags) & 0x8000u) != 0) {
            time = std::fmod(time, last.timeEnd);
        } else {
            *outA = last.alpha;
            *outR = last.red;
            *outG = last.green;
            *outB = last.blue;
            return last.dataKind;
        }
    }

    for (int i = 0; i < lastIdx; ++i) {
        float t0 = data[i].timeEnd;
        float t1 = data[i + 1].timeEnd;
        if (time >= t0 && time <= t1) {
            float frac = (time - t0) / (t1 - t0);
            float a0 = data[i].alpha;
            float r0 = data[i].red;
            float g0 = data[i].green;
            float b0 = data[i].blue;
            int16_t k0 = data[i].dataKind;

            float a1 = data[i + 1].alpha;
            float r1 = data[i + 1].red;
            float g1 = data[i + 1].green;
            float b1 = data[i + 1].blue;
            int16_t k1 = data[i + 1].dataKind;

            int16_t outKind = k0;
            if (k0 == kUI_MOD_DataKind) {
                if (k1 == kUI_ADD_DataKind) {
                    a1 = a0; r1 = r0; g1 = g0; b1 = b0;
                } else if (k1 == kUI_ABS_DataKind) {
                    a0 *= a1; r0 *= r1; g0 *= g1; b0 *= b1;
                    outKind = kUI_ABS_DataKind;
                }
            } else if (k0 == kUI_ADD_DataKind) {
                if (k1 == kUI_MOD_DataKind) {
                    a0 = a1; r0 = r1; g0 = g1; b0 = b1;
                    outKind = kUI_MOD_DataKind;
                } else if (k1 == kUI_ABS_DataKind) {
                    a0 += a1; r0 += r1; g0 += g1; b0 += b1;
                    outKind = kUI_ABS_DataKind;
                }
            } else if (k0 == kUI_ABS_DataKind) {
                if (k1 == kUI_MOD_DataKind) {
                    a1 *= a0; r1 *= r0; g1 *= g0; b1 *= b0;
                } else if (k1 == kUI_ADD_DataKind) {
                    a1 += a0; r1 += r0; g1 += g0; b1 += b0;
                }
            }

            *outA = a0 + (a1 - a0) * frac;
            *outR = r0 + (r1 - r0) * frac;
            *outG = g0 + (g1 - g0) * frac;
            *outB = b0 + (b1 - b0) * frac;
            return outKind;
        }
    }

    return kUI_UNK_DataKind;
}

// 0x004e8290 (PDB: 0x004e9810)
int16_t UIAnimTrans::GetAnimationValue(float time, float* outX, float* outY, float* outZ) const
{
    if (animCount == 0) {
        return kUI_UNK_DataKind;
    }

    const UIAnimDataTrans* data = GetData();
    int lastIdx = static_cast<int>(animCount) - 1;
    const UIAnimDataTrans& last = data[lastIdx];

    if (time >= last.timeEnd) {
        if (lastIdx > 0 && (static_cast<uint16_t>(flags) & 0x8000u) != 0) {
            time = std::fmod(time, last.timeEnd);
        } else {
            *outX = last.x;
            *outY = last.y;
            *outZ = last.z;
            return last.dataKind;
        }
    }

    for (int i = 0; i < lastIdx; ++i) {
        float t0 = data[i].timeEnd;
        float t1 = data[i + 1].timeEnd;
        if (time >= t0 && time <= t1) {
            float frac = (time - t0) / (t1 - t0);
            float x0 = data[i].x;
            float y0 = data[i].y;
            float z0 = data[i].z;
            int16_t k0 = data[i].dataKind;

            float x1 = data[i + 1].x;
            float y1 = data[i + 1].y;
            float z1 = data[i + 1].z;
            int16_t k1 = data[i + 1].dataKind;

            int16_t outKind = k0;
            if (k0 == kUI_ADD_DataKind && k1 == kUI_ABS_DataKind) {
                x0 += x1;
                y0 += y1;
                z0 += z1;
                outKind = kUI_ABS_DataKind;
            }

            *outX = x0 + (x1 - x0) * frac;
            *outY = y0 + (y1 - y0) * frac;
            *outZ = z0 + (z1 - z0) * frac;
            return outKind;
        }
    }

    return kUI_UNK_DataKind;
}

// 0x004e8400 (PDB: 0x004e9980)
int16_t UIAnimScale::GetAnimationValue(float time, float* outX, float* outY, float* outZ) const
{
    if (animCount == 0) {
        return kUI_UNK_DataKind;
    }

    const UIAnimDataScale* data = GetData();
    int lastIdx = static_cast<int>(animCount) - 1;
    const UIAnimDataScale& last = data[lastIdx];

    if (time >= last.timeEnd) {
        if (lastIdx > 0 && (static_cast<uint16_t>(flags) & 0x8000u) != 0) {
            time = std::fmod(time, last.timeEnd);
        } else {
            *outX = last.x;
            *outY = last.y;
            *outZ = last.z;
            return last.dataKind;
        }
    }

    for (int i = 0; i < lastIdx; ++i) {
        float t0 = data[i].timeEnd;
        float t1 = data[i + 1].timeEnd;
        if (time >= t0 && time <= t1) {
            float frac = (time - t0) / (t1 - t0);
            float x0 = data[i].x;
            float y0 = data[i].y;
            float z0 = data[i].z;

            float x1 = data[i + 1].x;
            float y1 = data[i + 1].y;
            float z1 = data[i + 1].z;

            *outX *= (x0 + (x1 - x0) * frac);
            *outY *= (y0 + (y1 - y0) * frac);
            *outZ *= (z0 + (z1 - z0) * frac);
            return data[i + 1].dataKind;
        }
    }

    return kUI_UNK_DataKind;
}

// 0x004e8540 (PDB: 0x004e9ac0)
void UIAnimSound::Process(UIAnimRun* run, float time) const
{
    if (animCount == 0) {
        return;
    }

    const UIAnimDataSound* data = GetData();
    int lastIdx = static_cast<int>(animCount) - 1;

    if (time >= data[lastIdx].startTime) {
        if (lastIdx <= 0) {
            return;
        }
        if ((static_cast<uint16_t>(flags) & 0x8000u) != 0) {
            time = std::fmod(time, data[lastIdx].startTime);
        }
    }

    int32_t* handles = run->GetSoundHandles();
    for (int i = lastIdx; i >= 0; --i) {
        if (time >= data[i].startTime && handles[i] == 0) {
            handles[i] = Call_DYNSFX_StartSfx(data[i].soundID);
            return;
        }
    }
}

// 0x004e85d0 (PDB: 0x004e9b50)
bool UIAnimSet::IsAnimDone(float time, int16_t expectedType) const
{
    if (type != expectedType) {
        return true;
    }

    if (colorAnim && colorAnim->animCount != 0) {
        if (colorAnim->GetData()[colorAnim->animCount - 1].timeEnd > time) {
            return false;
        }
    }
    if (transAnim && transAnim->animCount != 0) {
        if (transAnim->GetData()[transAnim->animCount - 1].timeEnd > time) {
            return false;
        }
    }
    if (scaleAnim && scaleAnim->animCount != 0) {
        if (scaleAnim->GetData()[scaleAnim->animCount - 1].timeEnd > time) {
            return false;
        }
    }
    if (soundAnim && !soundAnim->IsAnimDone(time)) {
        return false;
    }
    return true;
}

// 0x004e8670 (PDB: 0x004e9bf0)
UIAnimSet* UIAnimGroupSets::FindAnim(int16_t animType) const
{
    UIAnimSet* const* sets = GetAnimSets();
    for (int32_t i = 0; i < animSetCount; ++i) {
        if (sets[i]->type == animType) {
            return sets[i];
        }
    }
    return nullptr;
}

// 0x004e86b0 (PDB: 0x004e9c30)
bool UIAnimGroupSets::SetTransAnimData(int16_t animType, int keyIdx, float x, float y, float z)
{
    UIAnimSet* set = FindAnim(animType);
    if (!set) {
        return false;
    }
    if (keyIdx >= static_cast<int>(set->transAnim->animCount)) {
        return false;
    }
    UIAnimDataTrans& entry = set->transAnim->GetData()[keyIdx];
    entry.x = x;
    entry.y = y;
    entry.z = z;
    return true;
}

// 0x004e8720 (PDB: 0x004e9ca0)
int UIAnimGroupSets::MaxPlayedSounds() const
{
    int maxSounds = 0;
    UIAnimSet* const* sets = GetAnimSets();
    for (int32_t i = 0; i < animSetCount; ++i) {
        if (sets[i]->soundAnim) {
            int count = static_cast<int>(sets[i]->soundAnim->animCount);
            if (count > maxSounds) {
                maxSounds = count;
            }
        }
    }
    return maxSounds;
}

// 0x004e8750 (PDB: 0x004e9cd0)
void UIAnimRun::ClearAnimation()
{
    timer = -1.0f;
    animSet = nullptr;
    int32_t* handles = GetSoundHandles();
    for (int32_t i = 0; i < soundCount; ++i) {
        handles[i] = 0;
    }
}

// 0x004e8790 (PDB: 0x004e9d10)
void UIAnimRun::StartAnimSet(UIAnimSet* set)
{
    timer = -1.0f;
    animSet = nullptr;
    int32_t* handles = GetSoundHandles();
    for (int32_t i = 0; i < soundCount; ++i) {
        handles[i] = 0;
    }
    animSet = set;
}

// 0x004e87e0 (PDB: 0x004e9d60)
bool UIAnimRun::HaveAnim() const
{
    if (!animSet) {
        return false;
    }
    return (animSet->colorAnim != nullptr ||
            animSet->transAnim != nullptr ||
            animSet->scaleAnim != nullptr ||
            animSet->soundAnim != nullptr);
}

// 0x004e8810 (PDB: 0x004e9d90)
void UIAnimRun::PopAnimation(UIAnimStack* stack)
{
    if (HaveAnim()) {
        Call_UIAnimStack_Pop(stack);
    }
}

// 0x004e8840 (PDB: 0x004e9dc0)
bool UIAnimRun::IsAnimDone(int16_t expectedType) const
{
    if (!animSet) {
        return true;
    }
    return animSet->IsAnimDone(timer, expectedType);
}

// 0x004e8860 (PDB: 0x004e9de0)
bool UIAnimRun::IsUsingAnim(int16_t animType) const
{
    return animSet != nullptr && animSet->type == animType;
}

// 0x004e8880 (PDB: 0x004e9e00)
void UIAnimRun::StackAnimation(UIAnimStack* stack, bool advanceTime)
{
    if (!HaveAnim()) {
        return;
    }

    if (timer <= 0.0f) {
        timer = 0.0f;
    } else if (advanceTime) {
        uint32_t us = *reinterpret_cast<const uint32_t*>(kAddr_FrameDeltaMicros);
        timer += static_cast<float>(us) * kMicrosToSeconds;
    }

    uint8_t* stackBytes = reinterpret_cast<uint8_t*>(stack);
    int32_t& depth = *reinterpret_cast<int32_t*>(stackBytes + 0x0c);
    if (depth < 4) {
        UIAnimStackEntry* entry = reinterpret_cast<UIAnimStackEntry*>(stackBytes + 0x10 + depth * sizeof(UIAnimStackEntry));
        if (animSet->colorAnim) {
            entry->colorKind = animSet->colorAnim->GetAnimationValue(
                timer, &entry->colorA, &entry->colorR, &entry->colorG, &entry->colorB);
        }
        if (animSet->transAnim) {
            entry->transKind = animSet->transAnim->GetAnimationValue(
                timer, &entry->transX, &entry->transY, &entry->transZ);
        }
        if (animSet->scaleAnim) {
            entry->scaleKind = animSet->scaleAnim->GetAnimationValue(
                timer, &entry->scaleX, &entry->scaleY, &entry->scaleZ);
        }
        ++depth;
    }

    if (animSet && animSet->soundAnim) {
        animSet->soundAnim->Process(this, timer);
    }
}
