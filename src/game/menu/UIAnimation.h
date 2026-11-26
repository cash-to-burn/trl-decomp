#ifndef GAME_MENU_UIANIMATION_H
#define GAME_MENU_UIANIMATION_H

#include <cstddef>
#include <cstdint>

struct UIAnimRun;
struct UIAnimStack;

// PDB TI: 0x8375
enum UIAnimSetType : int16_t {
    kUIInvalidAnimSet = -1,
    kUIDefaultAnimSet = 0,
    kUIOpenScreenAnimSet = 1,
    kUICloseScreenAnimSet = 2,
    kUIOpenMenuAnimSet = 3,
    kUICloseMenuAnimSet = 4,
    kUIOpenDataListAnimSet = 5,
    kUICloseDataListAnimSet = 6,
    kUISelectItemAnimSet = 7,
    kUIDeselectItemAnimSet = 8,
    kUIPressItemAnimSet = 9,
    kUISelectorAnimSet = 10,
    kUICloseSubScreenAnimSet = 11,
    kUIReopenSubScreenAnimSet = 12,
    kUIAnimSetTypeCount = 13
};

// PDB TI: 0x9ba3
enum UIAnimDataKind : int16_t {
    kUI_UNK_DataKind = -1,
    kUI_MOD_DataKind = 0,
    kUI_ADD_DataKind = 1,
    kUI_ABS_DataKind = 2
};

// PDB TI: 0x8392 / size: 0x18 (24 bytes)
struct UIAnimDataColor {
    int16_t dataKind; // 0x00
    int16_t pad;      // 0x02
    float timeEnd;    // 0x04
    float alpha;      // 0x08
    float red;        // 0x0c
    float green;      // 0x10
    float blue;       // 0x14
};
static_assert(sizeof(UIAnimDataColor) == 0x18, "UIAnimDataColor size mismatch");

// PDB TI: 0x83c1 / size: 0x14 (20 bytes)
struct UIAnimDataTrans {
    int16_t dataKind; // 0x00
    int16_t pad;      // 0x02
    float timeEnd;    // 0x04
    float x;          // 0x08
    float y;          // 0x0c
    float z;          // 0x10
};
static_assert(sizeof(UIAnimDataTrans) == 0x14, "UIAnimDataTrans size mismatch");

// PDB TI: 0x8384 / size: 0x14 (20 bytes)
struct UIAnimDataScale {
    int16_t dataKind; // 0x00
    int16_t pad;      // 0x02
    float timeEnd;    // 0x04
    float x;          // 0x08
    float y;          // 0x0c
    float z;          // 0x10
};
static_assert(sizeof(UIAnimDataScale) == 0x14, "UIAnimDataScale size mismatch");

// PDB TI: 0x8468 / size: 0x08 (8 bytes)
struct UIAnimDataSound {
    float startTime; // 0x00
    int32_t soundID; // 0x04
};
static_assert(sizeof(UIAnimDataSound) == 0x08, "UIAnimDataSound size mismatch");

// PDB TI: 0x844e / size: 0x04 header + inline UIAnimDataColor animData[animCount]
struct UIAnimColor {
    int16_t flags;     // 0x00 (bit 0x8000 = loop)
    int16_t animCount; // 0x02

    UIAnimDataColor* GetData() { return reinterpret_cast<UIAnimDataColor*>(this + 1); }
    const UIAnimDataColor* GetData() const { return reinterpret_cast<const UIAnimDataColor*>(this + 1); }

    int16_t GetAnimationValue(float time, float* outA, float* outR, float* outG, float* outB) const; // 0x004e7fc0 (PDB: 0x004e9540)
};
static_assert(sizeof(UIAnimColor) == 0x04, "UIAnimColor size mismatch");

// PDB TI: 0x848b / size: 0x04 header + inline UIAnimDataTrans animData[animCount]
struct UIAnimTrans {
    int16_t flags;     // 0x00 (bit 0x8000 = loop)
    int16_t animCount; // 0x02

    UIAnimDataTrans* GetData() { return reinterpret_cast<UIAnimDataTrans*>(this + 1); }
    const UIAnimDataTrans* GetData() const { return reinterpret_cast<const UIAnimDataTrans*>(this + 1); }

    int16_t GetAnimationValue(float time, float* outX, float* outY, float* outZ) const; // 0x004e8290 (PDB: 0x004e9810)
};
static_assert(sizeof(UIAnimTrans) == 0x04, "UIAnimTrans size mismatch");

// PDB TI: 0x8390 / size: 0x04 header + inline UIAnimDataScale animData[animCount]
struct UIAnimScale {
    int16_t flags;     // 0x00 (bit 0x8000 = loop)
    int16_t animCount; // 0x02

    UIAnimDataScale* GetData() { return reinterpret_cast<UIAnimDataScale*>(this + 1); }
    const UIAnimDataScale* GetData() const { return reinterpret_cast<const UIAnimDataScale*>(this + 1); }

    int16_t GetAnimationValue(float time, float* outX, float* outY, float* outZ) const; // 0x004e8400 (PDB: 0x004e9980)
};
static_assert(sizeof(UIAnimScale) == 0x04, "UIAnimScale size mismatch");

// PDB TI: 0x8482 / size: 0x04 header + inline UIAnimDataSound animData[animCount]
struct UIAnimSound {
    int16_t flags;     // 0x00 (bit 0x8000 = loop)
    int16_t animCount; // 0x02

    UIAnimDataSound* GetData() { return reinterpret_cast<UIAnimDataSound*>(this + 1); }
    const UIAnimDataSound* GetData() const { return reinterpret_cast<const UIAnimDataSound*>(this + 1); }

    bool IsAnimDone(float time) const;               // 0x004e7f90 (PDB: 0x004e9510)
    void Process(UIAnimRun* run, float time) const;  // 0x004e8540 (PDB: 0x004e9ac0)
};
static_assert(sizeof(UIAnimSound) == 0x04, "UIAnimSound size mismatch");

// PDB TI: 0x83ce / size: 0x14 (20 bytes)
struct UIAnimSet {
    int16_t type;           // 0x00
    int16_t pad;            // 0x02
    UIAnimColor* colorAnim; // 0x04
    UIAnimTrans* transAnim; // 0x08
    UIAnimScale* scaleAnim; // 0x0c
    UIAnimSound* soundAnim; // 0x10

    bool IsAnimDone(float time, int16_t expectedType) const; // 0x004e85d0 (PDB: 0x004e9b50)
};
static_assert(sizeof(UIAnimSet) == 0x14, "UIAnimSet size mismatch");
static_assert(offsetof(UIAnimSet, type) == 0x00, "UIAnimSet::type offset mismatch");
static_assert(offsetof(UIAnimSet, colorAnim) == 0x04, "UIAnimSet::colorAnim offset mismatch");
static_assert(offsetof(UIAnimSet, transAnim) == 0x08, "UIAnimSet::transAnim offset mismatch");
static_assert(offsetof(UIAnimSet, scaleAnim) == 0x0c, "UIAnimSet::scaleAnim offset mismatch");
static_assert(offsetof(UIAnimSet, soundAnim) == 0x10, "UIAnimSet::soundAnim offset mismatch");

// PDB TI: 0x839d / size: 0x04 header + inline UIAnimSet* animSets[animSetCount]
struct UIAnimGroupSets {
    int32_t animSetCount; // 0x00

    UIAnimSet** GetAnimSets() { return reinterpret_cast<UIAnimSet**>(this + 1); }
    UIAnimSet* const* GetAnimSets() const { return reinterpret_cast<UIAnimSet* const*>(this + 1); }

    UIAnimSet* FindAnim(int16_t animType) const;                                      // 0x004e8670 (PDB: 0x004e9bf0)
    bool SetTransAnimData(int16_t animType, int keyIdx, float x, float y, float z);   // 0x004e86b0 (PDB: 0x004e9c30)
    int MaxPlayedSounds() const;                                                      // 0x004e8720 (PDB: 0x004e9ca0)
};
static_assert(sizeof(UIAnimGroupSets) == 0x04, "UIAnimGroupSets size mismatch");

// PDB TI: 0x8479 / size: 0x0c header + inline int32_t soundHandle[soundCount]
struct UIAnimRun {
    float timer;        // 0x00
    UIAnimSet* animSet; // 0x04
    int32_t soundCount; // 0x08

    UIAnimRun() : timer(0.0f), animSet(nullptr), soundCount(0) {}

    int32_t* GetSoundHandles() { return reinterpret_cast<int32_t*>(this + 1); }
    const int32_t* GetSoundHandles() const { return reinterpret_cast<const int32_t*>(this + 1); }

    void ClearAnimation();                                    // 0x004e8750 (PDB: 0x004e9cd0)
    void StartAnimSet(UIAnimSet* set);                        // 0x004e8790 (PDB: 0x004e9d10)
    bool HaveAnim() const;                                    // 0x004e87e0 (PDB: 0x004e9d60)
    void PopAnimation(UIAnimStack* stack);                    // 0x004e8810 (PDB: 0x004e9d90)
    bool IsAnimDone(int16_t expectedType = 0) const;          // 0x004e8840 (PDB: 0x004e9dc0)
    bool IsUsingAnim(int16_t animType) const;                 // 0x004e8860 (PDB: 0x004e9de0)
    void StackAnimation(UIAnimStack* stack, bool advanceTime);// 0x004e8880 (PDB: 0x004e9e00)
};
static_assert(sizeof(UIAnimRun) == 0x0c, "UIAnimRun size mismatch");
static_assert(offsetof(UIAnimRun, timer) == 0x00, "UIAnimRun::timer offset mismatch");
static_assert(offsetof(UIAnimRun, animSet) == 0x04, "UIAnimRun::animSet offset mismatch");
static_assert(offsetof(UIAnimRun, soundCount) == 0x08, "UIAnimRun::soundCount offset mismatch");

#endif // GAME_MENU_UIANIMATION_H
