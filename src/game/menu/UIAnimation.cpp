#include "game/menu/UIAnimation.h"

#include <cmath>

namespace {

static float ComputeNormTime(float time, float duration, bool loop)
{
    if (duration <= 1e-5f) {
        return 1.0f;
    }
    if (loop) {
        float t = std::fmod(time, duration);
        return (t < 0.0f) ? (t + duration) / duration : (t / duration);
    }
    float t = time / duration;
    if (t < 0.0f) {
        return 0.0f;
    }
    if (t > 1.0f) {
        return 1.0f;
    }
    return t;
}

} // anonymous namespace

// PDB: 0x004e9540
uint32_t UIAnimColor::GetAnimationValue(float time) const
{
    float t = ComputeNormTime(time, m_duration, m_loop);
    uint8_t a0 = static_cast<uint8_t>((m_startColor >> 24) & 0xFFu);
    uint8_t r0 = static_cast<uint8_t>((m_startColor >> 16) & 0xFFu);
    uint8_t g0 = static_cast<uint8_t>((m_startColor >> 8) & 0xFFu);
    uint8_t b0 = static_cast<uint8_t>(m_startColor & 0xFFu);

    uint8_t a1 = static_cast<uint8_t>((m_endColor >> 24) & 0xFFu);
    uint8_t r1 = static_cast<uint8_t>((m_endColor >> 16) & 0xFFu);
    uint8_t g1 = static_cast<uint8_t>((m_endColor >> 8) & 0xFFu);
    uint8_t b1 = static_cast<uint8_t>(m_endColor & 0xFFu);

    uint8_t a = static_cast<uint8_t>(a0 + (a1 - a0) * t);
    uint8_t r = static_cast<uint8_t>(r0 + (r1 - r0) * t);
    uint8_t g = static_cast<uint8_t>(g0 + (g1 - g0) * t);
    uint8_t b = static_cast<uint8_t>(b0 + (b1 - b0) * t);
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(b);
}

// PDB: 0x004e9810
void UIAnimTrans::GetAnimationValue(float time, float* outX, float* outY) const
{
    float t = ComputeNormTime(time, m_duration, m_loop);
    if (outX) {
        *outX = m_startX + (m_endX - m_startX) * t;
    }
    if (outY) {
        *outY = m_startY + (m_endY - m_startY) * t;
    }
}

// PDB: 0x004e9980
void UIAnimScale::GetAnimationValue(float time, float* outSX, float* outSY) const
{
    float t = ComputeNormTime(time, m_duration, m_loop);
    if (outSX) {
        *outSX = m_startSX + (m_endSX - m_startSX) * t;
    }
    if (outSY) {
        *outSY = m_startSY + (m_endSY - m_startSY) * t;
    }
}

// PDB: 0x004e9510
bool UIAnimSound::IsAnimDone(float time) const
{
    return time >= m_triggerTime;
}

// PDB: 0x004e9ac0
void UIAnimSound::Process(float time, int* handle) const
{
    if (handle && *handle == 0 && time >= m_triggerTime) {
        *handle = m_soundID;
    }
}

// PDB: 0x004e9b50
bool UIAnimSet::IsAnimDone(float time) const
{
    if (m_colorAnim && !m_colorAnim->m_loop && time < m_colorAnim->m_duration) {
        return false;
    }
    if (m_transAnim && !m_transAnim->m_loop && time < m_transAnim->m_duration) {
        return false;
    }
    if (m_scaleAnim && !m_scaleAnim->m_loop && time < m_scaleAnim->m_duration) {
        return false;
    }
    for (int i = 0; i < m_numSounds; ++i) {
        if (m_soundAnims && !m_soundAnims[i].IsAnimDone(time)) {
            return false;
        }
    }
    return true;
}

// PDB: 0x004e9bf0
UIAnimSet* UIAnimGroupSets::FindAnim(int id) const
{
    if (!m_sets) {
        return nullptr;
    }
    for (int i = 0; i < m_numSets; ++i) {
        if (m_sets[i].m_id == id) {
            return &m_sets[i];
        }
    }
    return nullptr;
}

// PDB: 0x004e9c30
void UIAnimGroupSets::SetTransAnimData(int id, float sx, float sy, float ex, float ey)
{
    UIAnimSet* set = FindAnim(id);
    if (set && set->m_transAnim) {
        set->m_transAnim->m_startX = sx;
        set->m_transAnim->m_startY = sy;
        set->m_transAnim->m_endX = ex;
        set->m_transAnim->m_endY = ey;
    }
}

// PDB: 0x004e9ca0
int UIAnimGroupSets::MaxPlayedSounds() const
{
    int maxS = 0;
    if (!m_sets) {
        return 0;
    }
    for (int i = 0; i < m_numSets; ++i) {
        if (m_sets[i].m_numSounds > maxS) {
            maxS = m_sets[i].m_numSounds;
        }
    }
    return maxS;
}

// PDB: 0x004e9cd0
void UIAnimRun::ClearAnimation()
{
    timer = 0.0f;
    animSet = nullptr;
    soundCount = 0;
}

// PDB: 0x004e9d10
void UIAnimRun::StartAnimSet(UIAnimSet* set)
{
    timer = 0.0f;
    animSet = set;
    soundCount = set ? set->m_numSounds : 0;
}

// PDB: 0x004e9d60
bool UIAnimRun::HaveAnim() const
{
    return animSet != nullptr;
}

// PDB: 0x004e9d90
void UIAnimRun::PopAnimation()
{
    ClearAnimation();
}

// PDB: 0x004e9dc0
bool UIAnimRun::IsAnimDone() const
{
    return !animSet || animSet->IsAnimDone(timer);
}

// PDB: 0x004e9de0
bool UIAnimRun::IsUsingAnim(const UIAnimSet* set) const
{
    return animSet != nullptr && animSet == set;
}
