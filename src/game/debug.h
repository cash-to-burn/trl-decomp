#ifndef GAME_DEBUG_H
#define GAME_DEBUG_H

#include <cstddef>
#include <cstdint>

#include "cdc/runtime/cdcMath/Math.h"

struct GameTracker;

// PDB TI: 0xbd6a
enum DEBUG_LINE_TYPE : int {
    DEBUG_LINE_TYPE_BIT = 0,
    DEBUG_LINE_TYPE_LONG = 1,
    DEBUG_LINE_TYPE_SHORT = 2,
    DEBUG_LINE_TYPE_BYTE = 3,
    DEBUG_LINE_TYPE_SIGNED_BYTE = 4,
    DEBUG_LINE_TYPE_SEGMENT_BYTE = 5,
    DEBUG_LINE_TYPE_ACTION = 6,
    DEBUG_LINE_TYPE_MENU = 7,
    DEBUG_LINE_TYPE_FLOAT = 8,
    DEBUG_LINE_TYPE_INDIRECT = 9,
    DEBUG_LINE_TYPE_OBJECT = 10,
    DEBUG_LINE_TYPE_ENDLIST = 11,
    DEBUG_LINE_TYPE_FORMAT = 12,
    DEBUG_LINE_TYPE_INFO = 13
};

// PDB TI: 0xbd71 / size: 0x18 (24 bytes)
struct DebugMenuLine {
    DEBUG_LINE_TYPE type; // 0x00
    int lower;            // 0x04
    int upper;            // 0x08
    const char* text;     // 0x0c
    void* var_address;    // 0x10
    int bit_mask;         // 0x14
};
static_assert(sizeof(DebugMenuLine) == 0x18, "DebugMenuLine size mismatch");
static_assert(offsetof(DebugMenuLine, type) == 0x00, "DebugMenuLine::type offset mismatch");
static_assert(offsetof(DebugMenuLine, lower) == 0x04, "DebugMenuLine::lower offset mismatch");
static_assert(offsetof(DebugMenuLine, upper) == 0x08, "DebugMenuLine::upper offset mismatch");
static_assert(offsetof(DebugMenuLine, text) == 0x0c, "DebugMenuLine::text offset mismatch");
static_assert(offsetof(DebugMenuLine, var_address) == 0x10, "DebugMenuLine::var_address offset mismatch");
static_assert(offsetof(DebugMenuLine, bit_mask) == 0x14, "DebugMenuLine::bit_mask offset mismatch");

// PDB TI: 0xc122 / size: 0x0c (12 bytes header; followed inline by m_pCheatCodes[m_numCheatCodes])
struct CheatCodes {
    // PDB TI: 0xc111
    enum CHEAT_CODE : int {
        NONE = 0,
        ONE_SHOT_KILL = 1,
        INFINITE_HEALTH = 2,
        INFINITE_ADRENALINE = 3,
        ROCKET_LAUNCHER_INFINITE_AMMO = 4,
        SHOTGUN_INFINITE_AMMO = 5,
        GRENADE_LAUNCHER_INFINITE_AMMO = 6,
        MACHINE_GUN_INFINITE_AMMO = 7,
        ASSAULT_RIFLE_INFINITE_AMMO = 8,
        WIELD_EXCALIBUR = 9,
        WIELD_SOUL_REAVER = 10,
        WIRE_FRAME_MODE = 11,
        TEXTURELESS_MODE = 12,
        DRAW_ENEMY_HEALTH = 13,
        UNLOCK_ALL_EXTRAS = 64,
        UNLOCK_ALL_LEVELS = 65
    };

    // PDB TI: 0xc124 / size: 0x0c (12 bytes)
    struct CheatCode {
        uint16_t cheat;       // 0x00
        uint8_t stage;        // 0x02
        uint8_t holdAction;   // 0x03
        int16_t unlockTextID; // 0x04
        uint16_t numActions;  // 0x06
        uint8_t* pActions;    // 0x08
    };

    uint32_t m_numAllowedActions; // 0x00
    uint8_t* m_pAllowedActions;   // 0x04
    uint32_t m_numCheatCodes;     // 0x08
    // +0x0c: CheatCode m_pCheatCodes[] (flexible array member in PDB)

    CheatCode* GetCheatCodes() { return reinterpret_cast<CheatCode*>(this + 1); }
    const CheatCode* GetCheatCodes() const { return reinterpret_cast<const CheatCode*>(this + 1); }

    bool IsActionAllowed() const; // 0x004257c0 (PDB: 0x004248d0)
    int Process();                // 0x00425800 (PDB: 0x00424910)
};
static_assert(sizeof(CheatCodes) == 0x0c, "CheatCodes size mismatch");
static_assert(sizeof(CheatCodes::CheatCode) == 0x0c, "CheatCodes::CheatCode size mismatch");
static_assert(offsetof(CheatCodes, m_numAllowedActions) == 0x00, "CheatCodes::m_numAllowedActions offset mismatch");
static_assert(offsetof(CheatCodes, m_pAllowedActions) == 0x04, "CheatCodes::m_pAllowedActions offset mismatch");
static_assert(offsetof(CheatCodes, m_numCheatCodes) == 0x08, "CheatCodes::m_numCheatCodes offset mismatch");
static_assert(offsetof(CheatCodes::CheatCode, cheat) == 0x00, "CheatCode::cheat offset mismatch");
static_assert(offsetof(CheatCodes::CheatCode, stage) == 0x02, "CheatCode::stage offset mismatch");
static_assert(offsetof(CheatCodes::CheatCode, holdAction) == 0x03, "CheatCode::holdAction offset mismatch");
static_assert(offsetof(CheatCodes::CheatCode, unlockTextID) == 0x04, "CheatCode::unlockTextID offset mismatch");
static_assert(offsetof(CheatCodes::CheatCode, numActions) == 0x06, "CheatCode::numActions offset mismatch");
static_assert(offsetof(CheatCodes::CheatCode, pActions) == 0x08, "CheatCode::pActions offset mismatch");

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif

// PDB TI: 0x69d8 / size: 0x10 (16 bytes)
class DebugSimObj {
public:
    DebugSimObj* prev; // 0x04
    DebugSimObj* next; // 0x08
    uint32_t flags;    // 0x0c

    DebugSimObj() : prev(nullptr), next(nullptr), flags(0) {}
    virtual ~DebugSimObj() = default;
    virtual void Process(float dt) { (void)dt; }
    virtual void Draw() {}
};
static_assert(sizeof(DebugSimObj) == 0x10, "DebugSimObj size mismatch");
static_assert(offsetof(DebugSimObj, prev) == 0x04, "DebugSimObj::prev offset mismatch");
static_assert(offsetof(DebugSimObj, next) == 0x08, "DebugSimObj::next offset mismatch");
static_assert(offsetof(DebugSimObj, flags) == 0x0c, "DebugSimObj::flags offset mismatch");

// PDB TI: 0x669f / size: 0x14 (20 bytes)
class DebugTimedSimObj : public DebugSimObj {
public:
    float mTime; // 0x10

    explicit DebugTimedSimObj(float timeSec = 0.0f) : DebugSimObj(), mTime(timeSec) {}
};
static_assert(sizeof(DebugTimedSimObj) == 0x14, "DebugTimedSimObj size mismatch");
static_assert(offsetof(DebugTimedSimObj, mTime) == 0x10, "DebugTimedSimObj::mTime offset mismatch");

// PDB TI: 0x661a / size: 0x24 (36 bytes)
class DebugColorCycler : public DebugSimObj {
public:
    uint32_t mFreq;        // 0x10
    uint32_t mNumColors;   // 0x14
    uint32_t* mColorTable; // 0x18
    uint32_t mFrame;       // 0x1c
    uint32_t c;            // 0x20

    DebugColorCycler()
        : DebugSimObj()
        , mFreq(0)
        , mNumColors(0)
        , mColorTable(nullptr)
        , mFrame(0)
        , c(0)
    {}
};
static_assert(sizeof(DebugColorCycler) == 0x24, "DebugColorCycler size mismatch");
static_assert(offsetof(DebugColorCycler, mFreq) == 0x10, "DebugColorCycler::mFreq offset mismatch");
static_assert(offsetof(DebugColorCycler, mNumColors) == 0x14, "DebugColorCycler::mNumColors offset mismatch");
static_assert(offsetof(DebugColorCycler, mColorTable) == 0x18, "DebugColorCycler::mColorTable offset mismatch");
static_assert(offsetof(DebugColorCycler, mFrame) == 0x1c, "DebugColorCycler::mFrame offset mismatch");
static_assert(offsetof(DebugColorCycler, c) == 0x20, "DebugColorCycler::c offset mismatch");

// PDB TI: 0x65fa / size: 0x50 (80 bytes)
class DebugSpot : public DebugTimedSimObj {
public:
    uint8_t m_pad14[0x0c];  // 0x14
    cdc::Vector3 pos;       // 0x20
    cdc::Vector3 pos2;      // 0x30
    float radius;           // 0x40
    uint32_t flags;         // 0x44
    DebugColorCycler* cc;   // 0x48
    uint32_t m_pad4c;       // 0x4c

    DebugSpot()
        : DebugTimedSimObj()
        , m_pad14{}
        , pos(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , pos2(cdc::Vector3::Make(0.0f, 0.0f, 0.0f))
        , radius(0.0f)
        , flags(0)
        , cc(nullptr)
        , m_pad4c(0)
    {}
};
static_assert(sizeof(DebugSpot) == 0x50, "DebugSpot size mismatch");
static_assert(offsetof(DebugSpot, pos) == 0x20, "DebugSpot::pos offset mismatch");
static_assert(offsetof(DebugSpot, pos2) == 0x30, "DebugSpot::pos2 offset mismatch");
static_assert(offsetof(DebugSpot, radius) == 0x40, "DebugSpot::radius offset mismatch");
static_assert(offsetof(DebugSpot, flags) == 0x44, "DebugSpot::flags offset mismatch");
static_assert(offsetof(DebugSpot, cc) == 0x48, "DebugSpot::cc offset mismatch");

// PDB TI: 0xc130 / size: 0x14 (20 bytes)
class DebugCheatToMarkupSimObj : public DebugSimObj {
public:
    bool active;          // 0x10
    uint8_t m_pad11[3];   // 0x11

    DebugCheatToMarkupSimObj() : DebugSimObj(), active(false), m_pad11{} {}
};
static_assert(sizeof(DebugCheatToMarkupSimObj) == 0x14, "DebugCheatToMarkupSimObj size mismatch");
static_assert(offsetof(DebugCheatToMarkupSimObj, active) == 0x10, "DebugCheatToMarkupSimObj::active offset mismatch");

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// ============================================================================
// Live Retail Debug, Cheat & Camera API (trl.exe 0x00425750..0x004269fc)
// ============================================================================

void DEBUG_UpdateLang();                         // 0x004258e0 (PDB: 0x004249f0)
void DEBUG_GiveAllCinematics();                  // 0x004258f0 (PDB: 0x00424a20)
void DEBUG_EndGameNow();                         // 0x00425910 (PDB: 0x00424a40)
void DEBUG_SetCommonEnemyDebugFlags();           // 0x00425920 (PDB: 0x00424a50)
void DEBUG_ExitMenus();                          // 0x00425940 (PDB: 0x00424bb0)
void DEBUG_ApplyCheatCode(int cheatID);          // 0x00425970 (PDB: 0x00424a70)
void DEBUG_Process(GameTracker* gt);             // 0x00425ab0 (PDB: 0x00427600)
void DEBUG_ContinueGame();                       // 0x00426220 (PDB: 0x00425720)
void DEBUG_SkipCinematic();                      // 0x00426230 (PDB: 0x00425730)
void DEBUG_ReloadCurrentLevel();                 // 0x00426280 (PDB: 0x00425780)
void DEBUG_ChapterSelect();                      // 0x004262c0 (PDB: 0x004257c0)
void DEBUG_FatalError(const char* fmt, ...);     // 0x004262f0 (PDB: 0x005cb2f0)
void DEBUG_TriggerAllFadeGroups();               // 0x00426320 (PDB: 0x00425870)
void DEBUG_UpdateFog(void* unused);              // 0x00426350 (PDB: 0x004258a0)
void DEBUG_FogRestore();                         // 0x004263f0 (PDB: 0x004259b0)
void DEBUG_DisplayStatus(GameTracker* gt);       // 0x00426440 (PDB: 0x00425a40)
void DEBUG_ViewChapters();                       // 0x004264e0 (PDB: 0x00426490)
void DEBUG_ToggleWideScreen();                   // 0x004265e0 (PDB: 0x00426900)
void DEBUG_Draw(GameTracker* gt);                // 0x00426600 (PDB: 0x00426960)
void DEBUG_FlyCam();                             // 0x00426660 (PDB: 0x00426ab0)

// Retail ICF no-ops (folded to 0x004dee60 / PDB: 0x004702f0)
void DEBUG_DrawLineQueue();
void DEBUG_DrawRectQueue();
void DEBUG_ResetDraw();
void DEBUG_DrawAxisMatrix(const cdc::Matrix& mat, float scale);
void DEBUG_DrawLine(int r, int g, int b, const cdc::Vector3& start, const cdc::Vector3& end);
void DEBUG_DrawLine(uint32_t color, const cdc::Vector3& start, const cdc::Vector3& end);
void DEBUG_DrawLineCameraSpace(uint32_t color, const cdc::Vector3& start, const cdc::Vector3& end);

#endif // GAME_DEBUG_H
