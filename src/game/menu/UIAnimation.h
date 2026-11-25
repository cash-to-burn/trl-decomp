#ifndef GAME_MENU_UIANIMATION_H
#define GAME_MENU_UIANIMATION_H

#include <cstddef>
#include <cstdint>

struct UIAnimColor {
    float m_duration;
    uint32_t m_startColor;
    uint32_t m_endColor;
    bool m_loop;

    uint32_t GetAnimationValue(float time) const; // PDB: 0x004e9540
};

struct UIAnimTrans {
    float m_duration;
    float m_startX;
    float m_startY;
    float m_endX;
    float m_endY;
    bool m_loop;

    void GetAnimationValue(float time, float* outX, float* outY) const; // PDB: 0x004e9810
};

struct UIAnimScale {
    float m_duration;
    float m_startSX;
    float m_startSY;
    float m_endSX;
    float m_endSY;
    bool m_loop;

    void GetAnimationValue(float time, float* outSX, float* outSY) const; // PDB: 0x004e9980
};

struct UIAnimSound {
    float m_triggerTime;
    int m_soundID;

    bool IsAnimDone(float time) const;   // PDB: 0x004e9510
    void Process(float time, int* handle) const; // PDB: 0x004e9ac0
};

struct UIAnimSet {
    int m_id;
    UIAnimColor* m_colorAnim;
    UIAnimTrans* m_transAnim;
    UIAnimScale* m_scaleAnim;
    UIAnimSound* m_soundAnims;
    int m_numSounds;

    bool IsAnimDone(float time) const; // PDB: 0x004e9b50
};

struct UIAnimGroupSets {
    UIAnimSet* m_sets;
    int m_numSets;

    UIAnimSet* FindAnim(int id) const; // PDB: 0x004e9bf0
    void SetTransAnimData(int id, float sx, float sy, float ex, float ey); // PDB: 0x004e9c30
    int MaxPlayedSounds() const; // PDB: 0x004e9ca0
};

// PDB TI: 0x8479 / size: 0x0c (12 bytes)
struct UIAnimRun {
    float timer;        // 0x00
    UIAnimSet* animSet; // 0x04
    int soundCount;     // 0x08

    UIAnimRun() : timer(0.0f), animSet(nullptr), soundCount(0) {}

    void ClearAnimation();              // PDB: 0x004e9cd0
    void StartAnimSet(UIAnimSet* set);  // PDB: 0x004e9d10
    bool HaveAnim() const;              // PDB: 0x004e9d60
    void PopAnimation();                // PDB: 0x004e9d90
    bool IsAnimDone() const;            // PDB: 0x004e9dc0
    bool IsUsingAnim(const UIAnimSet* set) const; // PDB: 0x004e9de0
};
static_assert(sizeof(UIAnimRun) == 0x0c, "UIAnimRun size mismatch");

#endif // GAME_MENU_UIANIMATION_H
