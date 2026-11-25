#include "game/hudlayer.h"

#include <cstring>

extern float g_frameDelta; // 0x010e53d8

namespace hudLayer {

Hud theHud; // 0x00f150e0

Hud::Hud()
    : m_healthValue(1.0f)
    , m_breathValue(1.0f)
    , m_bossHealthValue(0.0f)
    , m_bossHealthCb(nullptr)
    , m_bossInstance(nullptr)
    , m_bossUserData(nullptr)
    , m_ammoInClip(0)
    , m_ammoReserve(0)
    , m_grenadeCount(0)
    , m_medkitCount(0)
    , m_selectedWeapon(0)
    , m_activeInventoryItem(-1)
    , m_hudFadeAlpha(1.0f)
    , m_weaponDisplayTimer(0.0f)
    , m_healthDisplayTimer(0.0f)
    , m_binocularZoom(1.0f)
    , m_flags(0)
    , m_binocularActive(false)
    , m_combatLockActive(false)
    , m_vehicleHudWanted(false)
    , m_controllerImageVisible(false)
    , m_controllerImageTimer(0.0f)
    , m_controllerImageType(0)
    , m_lastState(0xFFu)
    , m_pad51{}
{
}

// 0x00453c80 (PDB: 0x00455280 / hudLayer::Hud::init)
void Hud::init()
{
    m_lastState = 0xFFu;
    m_hudFadeAlpha = 1.0f;
    m_binocularActive = false;
    m_combatLockActive = false;
    m_controllerImageVisible = false;
    m_controllerImageTimer = 0.0f;
}

// 0x00453ca0 (PDB: 0x004552a0 / hudLayer::Hud::cleanup)
void Hud::cleanup()
{
    m_bossHealthCb = nullptr;
    m_bossInstance = nullptr;
    m_bossUserData = nullptr;
}

// 0x00453cb0 (PDB: 0x004552b0 / hudLayer::Hud::SetBossHealthMeterCallback)
void Hud::SetBossHealthMeterCallback(BossHealthCallbackFn cb, Instance* boss, void* userData)
{
    m_bossHealthCb = cb;
    m_bossInstance = boss;
    m_bossUserData = userData;
}

// 0x00453cd0 (PDB: 0x004552d0 / hudLayer::Hud::draw)
void Hud::draw()
{
    if (m_bossHealthCb && m_bossHealthValue > 0.0f) {
        DrawRectARGB(0.30f, 0.05f, 0.40f * m_bossHealthValue, 0.02f, 0xFFFF2020u, nullptr, 0.1f);
    }
}

// 0x0046ecf0 (PDB: 0x004702f0 / hudLayer::Hud::noDraw)
void Hud::noDraw()
{
}

// 0x00453ce0 (PDB: 0x004552e0 / hudLayer::Hud::InvItemSelected)
void Hud::InvItemSelected(int itemID)
{
    m_activeInventoryItem = itemID;
    m_weaponDisplayTimer = 3.0f;
}

// 0x00453d40 (PDB: 0x00455340 / hudLayer::Hud::ShowBinocularHUD)
void Hud::ShowBinocularHUD()
{
    m_binocularActive = true;
}

// 0x00453d70 (PDB: 0x00455370 / hudLayer::Hud::ClearBinocularHUD)
void Hud::ClearBinocularHUD()
{
    m_binocularActive = false;
}

// 0x00453db0 (PDB: 0x004553b0 / hudLayer::Hud::CenterCamera)
void Hud::CenterCamera()
{
    m_flags |= 1u;
}

// 0x00453dd0 (PDB: 0x004553d0 / hudLayer::Hud::CombatLockMode)
void Hud::CombatLockMode(bool active)
{
    m_combatLockActive = active;
}

// 0x0044ed70 (PDB: 0x00450370 / hudLayer::Hud::WantVehicleHUD)
bool Hud::WantVehicleHUD() const
{
    return m_vehicleHudWanted;
}

// 0x00453e20 (PDB: 0x00455420 / hudLayer::Hud::update)
void Hud::update()
{
    if (m_bossHealthCb) {
        m_bossHealthValue = m_bossHealthCb(m_bossInstance, m_bossUserData);
    } else {
        m_bossHealthValue = 0.0f;
    }

    if (m_weaponDisplayTimer > 0.0f) {
        m_weaponDisplayTimer -= g_frameDelta;
        if (m_weaponDisplayTimer < 0.0f) {
            m_weaponDisplayTimer = 0.0f;
        }
    }
    if (m_healthDisplayTimer > 0.0f) {
        m_healthDisplayTimer -= g_frameDelta;
        if (m_healthDisplayTimer < 0.0f) {
            m_healthDisplayTimer = 0.0f;
        }
    }
    if (m_controllerImageTimer > 0.0f) {
        m_controllerImageTimer -= g_frameDelta;
        if (m_controllerImageTimer <= 0.0f) {
            m_controllerImageTimer = 0.0f;
            m_controllerImageVisible = false;
        }
    }
}

} // namespace hudLayer

// 0x00453df0 (PDB: 0x004553f0 / HUD_ShowControllerImage)
void HUD_ShowControllerImage(int imageType, float duration)
{
    hudLayer::theHud.m_controllerImageType = imageType;
    hudLayer::theHud.m_controllerImageTimer = duration;
    hudLayer::theHud.m_controllerImageVisible = (duration > 0.0f);
}
