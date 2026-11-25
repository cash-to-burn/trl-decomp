#ifndef GAME_HINTS_H
#define GAME_HINTS_H

#include <cstdint>

// PDB TI: 0x8352 / size: 0x10 (16 bytes)
class HintSystem {
public:
    int m_currentHint;      // 0x00
    int m_hintMode;         // 0x04 (0=none, 1=normal, 2=important, 3=modal, 4=query)
    int m_queryResult;      // 0x08
    float m_timer;          // 0x0c

    HintSystem();

    void ShowHint(int hintID);                       // 0x00453c40 (PDB: 0x00455240)
    void ShowImportantHint(int hintID);              // 0x00453710 (PDB: 0x00454c50)
    void ShowModalHint(int hintID, bool force);      // 0x004537d0 (PDB: 0x00454d10)
    void ShowQueryHint(int hintID, bool force);      // 0x00453840 (PDB: 0x00454d80)
    void HideCurrentHint();                          // 0x00453740 (PDB: 0x00454c80)
    void HideCurrentHintInstantly();                 // 0x00453780 (PDB: 0x00454cc0)
    int GetCurrentHint() const;                      // 0x00617210 (PDB: 0x00618d40)
    int GetQueryHintResult() const;                  // 0x0041eef0 (PDB: 0x00420a20)
    void Update();                                   // 0x00453900 (PDB: 0x00454f00)
    void Draw();                                     // 0x004539f0 (PDB: 0x00454ff0)
    void DrawHint(const char* text);                 // 0x004537f0 (PDB: 0x00454df0)
};
static_assert(sizeof(HintSystem) == 0x10, "HintSystem size mismatch");

extern HintSystem theHintSystem; // 0x00f150bc (PDB: 0x00f153bc)

const char* TranslateHint(const char* src); // 0x00453a80 (PDB: 0x00455080)

#endif // GAME_HINTS_H
