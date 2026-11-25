#ifndef GAME_DEBUG_H
#define GAME_DEBUG_H

#include <cstddef>
#include <cstdint>

#include "cdc/runtime/cdcMath/Math.h"

enum DebugMenuLineType : int {
    DEBUG_LINE_TYPE_BIT = 0,
    DEBUG_LINE_TYPE_LONG = 1,
    DEBUG_LINE_TYPE_ACTION = 2,
    DEBUG_LINE_TYPE_ACTION_WITH_LINE = 3,
    DEBUG_LINE_TYPE_MENU = 4,
    DEBUG_LINE_TYPE_ENDLIST = 5,
    DEBUG_LINE_TYPE_FORMAT = 6,
    DEBUG_LINE_TYPE_INFO = 7,
    DEBUG_LINE_TYPE_FLOAT = 8,
    DEBUG_LINE_TYPE_SHORT = 9,
    DEBUG_LINE_TYPE_BYTE = 10,
    DEBUG_LINE_TYPE_SIGNED_BYTE = 11,
    DEBUG_LINE_TYPE_SEGMENT_BYTE = 12,
    DEBUG_LINE_TYPE_INDIRECT = 13
};

// PDB TI: 0xbd71 / size: 0x18 (24 bytes)
struct DebugMenuLine {
    DebugMenuLineType type; // 0x00
    int lower;              // 0x04
    int upper;              // 0x08
    const char* text;       // 0x0c
    void* var_address;      // 0x10
    int bit_mask;           // 0x14
};
static_assert(sizeof(DebugMenuLine) == 0x18, "DebugMenuLine size mismatch");

// PDB TI: 0xc122 / size: 0x0c (12 bytes header)
struct CheatCodes {
    struct CheatCode {
        const int* m_sequence;
        int m_length;
        int m_cheatID;
    };

    unsigned int m_numAllowedActions; // 0x00
    const int* m_pAllowedActions;     // 0x04
    unsigned int m_numCheatCodes;     // 0x08

    bool IsActionAllowed(int action) const;   // PDB: 0x004248d0
    int Process(int action);                  // PDB: 0x00424910
};
static_assert(sizeof(CheatCodes) == 0x0c, "CheatCodes size mismatch");

// PDB TI: 0x69d8 / size: 0x10 (16 bytes)
class DebugSimObj {
public:
    DebugSimObj* m_prev;    // 0x04
    DebugSimObj* m_next;    // 0x08
    bool m_active;          // 0x0c
    uint8_t m_pad0d[3];     // 0x0d

    DebugSimObj() : m_prev(nullptr), m_next(nullptr), m_active(true), m_pad0d{} {}
    virtual ~DebugSimObj() = default;
    virtual void Process(float dt) { (void)dt; }
    virtual void Draw() {}
};
static_assert(sizeof(DebugSimObj) == 0x10, "DebugSimObj size mismatch");

// PDB TI: 0x669f / size: 0x14 (20 bytes)
class DebugTimedSimObj : public DebugSimObj {
public:
    float mTime; // 0x10

    explicit DebugTimedSimObj(float timeSec = 0.0f) : DebugSimObj(), mTime(timeSec) {}
    void Process(float dt) override; // PDB: 0x00424880
};
static_assert(sizeof(DebugTimedSimObj) == 0x14, "DebugTimedSimObj size mismatch");

// PDB TI: 0x661a / size: 0x24 (36 bytes)
class DebugColorCycler : public DebugSimObj {
public:
    float m_phase;          // 0x10
    float m_speed;          // 0x14
    uint32_t m_colorA;      // 0x18
    uint32_t m_colorB;      // 0x1c
    uint32_t m_current;     // 0x20

    DebugColorCycler()
        : DebugSimObj()
        , m_phase(0.0f)
        , m_speed(1.0f)
        , m_colorA(0xFFFFFFFFu)
        , m_colorB(0xFF000000u)
        , m_current(0xFFFFFFFFu)
    {}

    uint32_t CurrentColor(); // PDB: 0x00426770
};
static_assert(sizeof(DebugColorCycler) == 0x24, "DebugColorCycler size mismatch");

// PDB TI: 0x65fa / size: 0x50 (80 bytes)
class DebugSpot : public DebugTimedSimObj {
public:
    uint8_t m_pad14[0x0c];  // 0x14
    cdc::Vector3 m_pos;     // 0x20
    cdc::Vector3 m_dir;     // 0x30
    float m_radius;         // 0x40
    uint32_t m_color;       // 0x44
    uint32_t m_pad48[2];    // 0x48

    DebugSpot()
        : DebugTimedSimObj()
        , m_pad14{}
        , m_pos(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , m_dir(cdc::Vector3::Make(0.0f, 0.0f, 1.0f))
        , m_radius(10.0f)
        , m_color(0xFFFFFFFFu)
        , m_pad48{}
    {}
};
static_assert(sizeof(DebugSpot) == 0x50, "DebugSpot size mismatch");

// Global Debug Menu, Status, Camera & Cheat API
void DEBUG_UpdateLang();                                 // PDB: 0x004249f0
void DEBUG_UpdateHealth();                               // PDB: 0x00424a00
void DEBUG_FillUpAll();                                  // PDB: 0x00424a10
void DEBUG_GiveAllCinematics();                          // PDB: 0x00424a20
void DEBUG_EndGameNow();                                 // PDB: 0x00424a40
void DEBUG_SetCommonEnemyDebugFlags(uint32_t flags);     // PDB: 0x00424a50
void DEBUG_ApplyCheatCode(int cheatID);                  // PDB: 0x00424a70
void DEBUG_ExitMenus();                                  // PDB: 0x00424bb0
void DEBUG_Menu();                                       // PDB: 0x00425680
void DEBUG_ContinueGame();                               // PDB: 0x00425720
void DEBUG_SkipCinematic();                              // PDB: 0x00425730
void DEBUG_ReloadCurrentLevel();                         // PDB: 0x00425780
void DEBUG_UpdateFog();                                  // PDB: 0x004258a0
void DEBUG_DisplayStatus();                              // PDB: 0x00425a40
void DEBUG_BuildUnitList();                              // PDB: 0x004260d0
void DEBUG_ViewChapters();                               // PDB: 0x00426490
void DEBUG_Draw();                                       // PDB: 0x00426960
void DEBUG_FlyCam();                                     // PDB: 0x00426ab0
void DEBUG_ProcessDebugCameraControls();                 // PDB: 0x00426ee0
void DEBUG_ProcessDebugTopdownCameraControls();          // PDB: 0x00427140
void DEBUG_ProcessCheat();                               // PDB: 0x00427260
void DEBUG_Process();                                    // PDB: 0x00427600

#endif // GAME_DEBUG_H
