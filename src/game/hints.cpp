#include "game/hints.h"

#include <cstring>

#include "game/font.h"

extern const char* localstr_get(int strID);              // 0x004e4050
extern void UISystem_SetText(int slot, const char* txt); // 0x004f7570
extern void UISystem_ShowLayer(int layer);               // 0x004eae60
extern void UISystem_HideLayer(int layer);               // 0x004eaf10
extern void UISystem_HideLayerInstantly(int layer);      // 0x004eaf80
extern void INPUT_PushModalMode();                       // 0x004e0590
extern void INPUT_PopModalMode();                        // 0x004e05c0

extern uint8_t g_gameMode;          // 0x010e5393
extern uint32_t g_gameFlags;        // 0x010e5374
extern float g_frameDelta;          // 0x010e53d8

HintSystem theHintSystem;           // 0x00f150bc

static char s_translatedHintBuf[512];

// 0x00453a80 (PDB: 0x00455080 / TranslateHint)
const char* TranslateHint(const char* src)
{
    if (!src) {
        s_translatedHintBuf[0] = '\0';
        return s_translatedHintBuf;
    }
    size_t len = std::strlen(src);
    if (len >= sizeof(s_translatedHintBuf)) {
        len = sizeof(s_translatedHintBuf) - 1;
    }
    std::memcpy(s_translatedHintBuf, src, len);
    s_translatedHintBuf[len] = '\0';
    return s_translatedHintBuf;
}

HintSystem::HintSystem()
    : m_currentHint(-1)
    , m_hintMode(0)
    , m_queryResult(0)
    , m_timer(0.0f)
{
}

// 0x00453c40 (PDB: 0x00455240 / HintSystem::ShowHint)
void HintSystem::ShowHint(int hintID)
{
    m_hintMode = 1;
    m_currentHint = hintID;
    const char* raw = localstr_get(hintID);
    const char* translated = TranslateHint(raw);
    UISystem_SetText(0x16, translated);
    UISystem_ShowLayer(7);
}

// 0x00453710 (PDB: 0x00454c50 / HintSystem::ShowImportantHint)
void HintSystem::ShowImportantHint(int hintID)
{
    m_hintMode = 2;
    m_currentHint = hintID;
    const char* raw = localstr_get(hintID);
    UISystem_SetText(0x16, raw);
    UISystem_ShowLayer(7);
}

// 0x004537d0 (PDB: 0x00454d10 / HintSystem::ShowModalHint)
void HintSystem::ShowModalHint(int hintID, bool force)
{
    (void)force;
    m_hintMode = 3;
    m_currentHint = hintID;
    const char* raw = localstr_get(hintID);
    UISystem_SetText(0x16, raw);
    UISystem_ShowLayer(8);
    g_gameFlags |= 0x1000u;
    g_gameMode = 1;
    INPUT_PushModalMode();
}

// 0x00453840 (PDB: 0x00454d80 / HintSystem::ShowQueryHint)
void HintSystem::ShowQueryHint(int hintID, bool force)
{
    (void)force;
    m_hintMode = 4;
    m_currentHint = hintID;
    m_queryResult = 0;
    const char* raw = localstr_get(hintID);
    UISystem_SetText(0x16, raw);
    UISystem_ShowLayer(8);
    g_gameFlags |= 0x1000u;
    g_gameMode = 1;
    INPUT_PushModalMode();
}

// 0x00453740 (PDB: 0x00454c80 / HintSystem::HideCurrentHint)
void HintSystem::HideCurrentHint()
{
    if (g_gameMode == 1) {
        g_gameFlags &= ~0x1000u;
        g_gameMode = 0;
        INPUT_PopModalMode();
        UISystem_HideLayer(8);
    } else {
        UISystem_HideLayer(7);
    }
}

// 0x00453780 (PDB: 0x00454cc0 / HintSystem::HideCurrentHintInstantly)
void HintSystem::HideCurrentHintInstantly()
{
    if (g_gameMode == 1) {
        g_gameFlags &= ~0x1000u;
        g_gameMode = 0;
        INPUT_PopModalMode();
        UISystem_HideLayerInstantly(8);
    } else {
        UISystem_HideLayerInstantly(7);
    }
    m_hintMode = 0;
}

// 0x00617210 (PDB: 0x00618d40 / HintSystem::GetCurrentHint)
int HintSystem::GetCurrentHint() const
{
    return m_currentHint;
}

// 0x0041eef0 (PDB: 0x00420a20 / HintSystem::GetQueryHintResult)
int HintSystem::GetQueryHintResult() const
{
    return m_queryResult;
}

// 0x00453900 (PDB: 0x00454f00 / HintSystem::Update)
void HintSystem::Update()
{
    if (m_hintMode == 0) {
        return;
    }
    if (m_timer > 0.0f) {
        m_timer -= g_frameDelta;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            HideCurrentHint();
        }
    }
}

// 0x004539f0 (PDB: 0x00454ff0 / HintSystem::Draw)
void HintSystem::Draw()
{
    if (m_hintMode != 0 && s_translatedHintBuf[0] != '\0') {
        DrawHint(s_translatedHintBuf);
    }
}

// 0x004537f0 (PDB: 0x00454df0 / HintSystem::DrawHint)
void HintSystem::DrawHint(const char* text)
{
    if (!text || text[0] == '\0') {
        return;
    }
    FONT_PrintCentered(g_mainFont, text, 60.0f, true);
}
