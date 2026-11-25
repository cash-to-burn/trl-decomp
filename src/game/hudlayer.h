#ifndef GAME_HUDLAYER_H
#define GAME_HUDLAYER_H

#include <cstddef>
#include <cstdint>

#include "game/HUDMeter.h"

struct Instance;

namespace hudLayer {

typedef float (*BossHealthCallbackFn)(Instance* boss, void* userData);

// PDB TI: 0x6b65 / size: 0x58 (88 bytes)
class Hud : public HUDMeter {
public:
    float m_healthValue;                    // 0x00
    float m_breathValue;                    // 0x04
    float m_bossHealthValue;                // 0x08
    BossHealthCallbackFn m_bossHealthCb;    // 0x0c
    Instance* m_bossInstance;               // 0x10
    void* m_bossUserData;                   // 0x14
    int m_ammoInClip;                       // 0x18
    int m_ammoReserve;                      // 0x1c
    int m_grenadeCount;                     // 0x20
    int m_medkitCount;                      // 0x24
    int m_selectedWeapon;                   // 0x28
    int m_activeInventoryItem;              // 0x2c
    float m_hudFadeAlpha;                   // 0x30
    float m_weaponDisplayTimer;             // 0x34
    float m_healthDisplayTimer;             // 0x38
    float m_binocularZoom;                  // 0x3c
    uint32_t m_flags;                       // 0x40
    bool m_binocularActive;                 // 0x44
    bool m_combatLockActive;                // 0x45
    bool m_vehicleHudWanted;                // 0x46
    bool m_controllerImageVisible;          // 0x47
    float m_controllerImageTimer;           // 0x48
    int m_controllerImageType;              // 0x4c
    uint8_t m_lastState;                    // 0x50
    uint8_t m_pad51[7];                     // 0x51

    Hud();

    void init();                                                                    // 0x00453c80 (PDB: 0x00455280)
    void cleanup();                                                                 // 0x00453ca0 (PDB: 0x004552a0)
    void SetBossHealthMeterCallback(BossHealthCallbackFn cb, Instance* boss, void* userData); // 0x00453cb0 (PDB: 0x004552b0)
    void draw();                                                                    // 0x00453cd0 (PDB: 0x004552d0)
    void noDraw();                                                                  // 0x0046ecf0 (PDB: 0x004702f0)
    void InvItemSelected(int itemID);                                               // 0x00453ce0 (PDB: 0x004552e0)
    void ShowBinocularHUD();                                                        // 0x00453d40 (PDB: 0x00455340)
    void ClearBinocularHUD();                                                       // 0x00453d70 (PDB: 0x00455370)
    void CenterCamera();                                                            // 0x00453db0 (PDB: 0x004553b0)
    void CombatLockMode(bool active);                                               // 0x00453dd0 (PDB: 0x004553d0)
    bool WantVehicleHUD() const;                                                    // 0x0044ed70 (PDB: 0x00450370)
    void update();                                                                  // 0x00453e20 (PDB: 0x00455420)
};
static_assert(sizeof(Hud) == 0x58, "hudLayer::Hud size mismatch");

extern Hud theHud; // 0x00f150e0

} // namespace hudLayer

// 0x00453df0 (PDB: 0x004553f0)
void HUD_ShowControllerImage(int imageType, float duration);

#endif // GAME_HUDLAYER_H
