#include "game/debug.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "game/font.h"

extern float g_frameDelta; // 0x010e53d8

namespace {

static DebugMenuLine* s_currentMenu = nullptr;
static int s_currentMenuLine = 0;
static bool s_debugMenuOpen = false;
static bool s_flyCamActive = false;
static uint32_t s_commonEnemyDebugFlags = 0;

static void ClampInt(int& val, int lo, int hi)
{
    if (val < lo) {
        val = lo;
    } else if (val > hi) {
        val = hi;
    }
}

static void handle_line_type_float(DebugMenuLine* line, int delta)
{
    if (!line || !line->var_address || delta == 0) {
        return;
    }
    float* ptr = static_cast<float*>(line->var_address);
    float v = *ptr + static_cast<float>(delta) * 0.1f;
    float lo = static_cast<float>(line->lower);
    float hi = static_cast<float>(line->upper);
    if (v < lo) {
        v = lo;
    } else if (v > hi) {
        v = hi;
    }
    *ptr = v;
}

static void handle_line_type_long(DebugMenuLine* line, int delta)
{
    if (!line || !line->var_address || delta == 0) {
        return;
    }
    int* ptr = static_cast<int*>(line->var_address);
    int v = *ptr + delta;
    ClampInt(v, line->lower, line->upper);
    *ptr = v;
}

static void handle_line_type_short(DebugMenuLine* line, int delta)
{
    if (!line || !line->var_address || delta == 0) {
        return;
    }
    int16_t* ptr = static_cast<int16_t*>(line->var_address);
    int v = static_cast<int>(*ptr) + delta;
    ClampInt(v, line->lower, line->upper);
    *ptr = static_cast<int16_t>(v);
}

static void handle_line_type_byte(DebugMenuLine* line, int delta)
{
    if (!line || !line->var_address || delta == 0) {
        return;
    }
    uint8_t* ptr = static_cast<uint8_t*>(line->var_address);
    int v = static_cast<int>(*ptr) + delta;
    ClampInt(v, line->lower, line->upper);
    *ptr = static_cast<uint8_t>(v);
}

static void handle_line_type_signed_byte(DebugMenuLine* line, int delta)
{
    if (!line || !line->var_address || delta == 0) {
        return;
    }
    int8_t* ptr = static_cast<int8_t*>(line->var_address);
    int v = static_cast<int>(*ptr) + delta;
    ClampInt(v, line->lower, line->upper);
    *ptr = static_cast<int8_t>(v);
}

static void handle_line_type_bit(DebugMenuLine* line, int delta)
{
    if (!line || !line->var_address || delta == 0) {
        return;
    }
    uint32_t* ptr = static_cast<uint32_t*>(line->var_address);
    *ptr ^= static_cast<uint32_t>(line->bit_mask);
}

static void handle_line_type_action(DebugMenuLine* line)
{
    if (!line || !line->var_address) {
        return;
    }
    typedef void (*ActionFn)();
    ActionFn fn = reinterpret_cast<ActionFn>(line->var_address);
    fn();
}

static void handle_line_type_menu(DebugMenuLine* line)
{
    if (!line || !line->var_address) {
        return;
    }
    s_currentMenu = static_cast<DebugMenuLine*>(line->var_address);
    s_currentMenuLine = 0;
}

static void draw_menu_item(const DebugMenuLine* line, int row, bool selected)
{
    if (!line || !line->text) {
        return;
    }
    Font::SetCursor(40.0f, 40.0f + static_cast<float>(row) * 16.0f);
    Font::SetRGBA(selected ? 0xFFFFFF00u : 0xFFFFFFFFu);
    FONT_Print("%s%s", selected ? "> " : "  ", line->text);
}

static void draw_menu(DebugMenuLine* menu)
{
    if (!menu) {
        return;
    }
    for (int i = 0; menu[i].type != DEBUG_LINE_TYPE_ENDLIST; ++i) {
        draw_menu_item(&menu[i], i, i == s_currentMenuLine);
    }
}

} // anonymous namespace

// ============================================================================
// DebugTimedSimObj & DebugColorCycler & CheatCodes
// ============================================================================

// PDB: 0x00424880
void DebugTimedSimObj::Process(float dt)
{
    mTime -= dt;
    if (mTime <= 0.0f) {
        mTime = 0.0f;
        m_active = false;
    }
}

// PDB: 0x00426770
uint32_t DebugColorCycler::CurrentColor()
{
    float t = 0.5f * (1.0f + std::sin(m_phase));
    uint8_t a0 = static_cast<uint8_t>((m_colorA >> 24) & 0xFFu);
    uint8_t r0 = static_cast<uint8_t>((m_colorA >> 16) & 0xFFu);
    uint8_t g0 = static_cast<uint8_t>((m_colorA >> 8) & 0xFFu);
    uint8_t b0 = static_cast<uint8_t>(m_colorA & 0xFFu);

    uint8_t a1 = static_cast<uint8_t>((m_colorB >> 24) & 0xFFu);
    uint8_t r1 = static_cast<uint8_t>((m_colorB >> 16) & 0xFFu);
    uint8_t g1 = static_cast<uint8_t>((m_colorB >> 8) & 0xFFu);
    uint8_t b1 = static_cast<uint8_t>(m_colorB & 0xFFu);

    uint8_t a = static_cast<uint8_t>(a0 + (a1 - a0) * t);
    uint8_t r = static_cast<uint8_t>(r0 + (r1 - r0) * t);
    uint8_t g = static_cast<uint8_t>(g0 + (g1 - g0) * t);
    uint8_t b = static_cast<uint8_t>(b0 + (b1 - b0) * t);
    m_current = (static_cast<uint32_t>(a) << 24) |
                (static_cast<uint32_t>(r) << 16) |
                (static_cast<uint32_t>(g) << 8) |
                static_cast<uint32_t>(b);
    return m_current;
}

// PDB: 0x004248d0
bool CheatCodes::IsActionAllowed(int action) const
{
    if (!m_pAllowedActions) {
        return false;
    }
    for (unsigned int i = 0; i < m_numAllowedActions; ++i) {
        if (m_pAllowedActions[i] == action) {
            return true;
        }
    }
    return false;
}

// PDB: 0x00424910
int CheatCodes::Process(int action)
{
    if (!IsActionAllowed(action)) {
        return -1;
    }
    return -1;
}

// ============================================================================
// Global Debug Functions
// ============================================================================

void DEBUG_UpdateLang() {}
void DEBUG_UpdateHealth() {}
void DEBUG_FillUpAll() {}
void DEBUG_GiveAllCinematics() {}
void DEBUG_EndGameNow() {}

void DEBUG_SetCommonEnemyDebugFlags(uint32_t flags)
{
    s_commonEnemyDebugFlags = flags;
}

void DEBUG_ApplyCheatCode(int cheatID)
{
    (void)cheatID;
}

void DEBUG_ExitMenus()
{
    s_debugMenuOpen = false;
    s_currentMenu = nullptr;
    s_currentMenuLine = 0;
}

void DEBUG_Menu()
{
    if (!s_debugMenuOpen || !s_currentMenu) {
        return;
    }
    DebugMenuLine* line = &s_currentMenu[s_currentMenuLine];
    switch (line->type) {
        case DEBUG_LINE_TYPE_FLOAT:
            handle_line_type_float(line, 0);
            break;
        case DEBUG_LINE_TYPE_LONG:
            handle_line_type_long(line, 0);
            break;
        case DEBUG_LINE_TYPE_SHORT:
            handle_line_type_short(line, 0);
            break;
        case DEBUG_LINE_TYPE_BYTE:
            handle_line_type_byte(line, 0);
            break;
        case DEBUG_LINE_TYPE_SIGNED_BYTE:
            handle_line_type_signed_byte(line, 0);
            break;
        case DEBUG_LINE_TYPE_BIT:
            handle_line_type_bit(line, 0);
            break;
        case DEBUG_LINE_TYPE_ACTION:
        case DEBUG_LINE_TYPE_ACTION_WITH_LINE:
            handle_line_type_action(line);
            break;
        case DEBUG_LINE_TYPE_MENU:
            handle_line_type_menu(line);
            break;
        default:
            break;
    }
    draw_menu(s_currentMenu);
}

void DEBUG_ContinueGame() {}
void DEBUG_SkipCinematic() {}
void DEBUG_ReloadCurrentLevel() {}
void DEBUG_UpdateFog() {}
void DEBUG_DisplayStatus() {}
void DEBUG_BuildUnitList() {}
void DEBUG_ViewChapters() {}

void DEBUG_Draw()
{
    if (s_debugMenuOpen) {
        DEBUG_Menu();
    }
}

void DEBUG_FlyCam()
{
    if (!s_flyCamActive) {
        return;
    }
}

void DEBUG_ProcessDebugCameraControls() {}
void DEBUG_ProcessDebugTopdownCameraControls() {}
void DEBUG_ProcessCheat() {}

void DEBUG_Process()
{
    DEBUG_ProcessCheat();
    if (s_flyCamActive) {
        DEBUG_FlyCam();
    }
}
