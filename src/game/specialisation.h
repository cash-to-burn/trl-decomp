#ifndef GAME_SPECIALISATION_H
#define GAME_SPECIALISATION_H

// Runtime specialisation mask switching for localized / variant resolve sections.
// Original: game/Specialisation.cpp (PDB size: 0x01, TI resolved)
class Specialisation {
public:
    // 0x00467ca0 (PDB: 0x00469660 / ?ContinueChange@Specialisation@@SAXXZ)
    static void ContinueChange();

    // 0x00467d10 (PDB: 0x004696d0 / ?BlockingChange@Specialisation@@SAXI@Z)
    static void BlockingChange(unsigned int specMask);

    // 0x00f15a60: 0 = idle, 1 = draining/applying, 2 = complete
    static int s_state;
    // 0x010f0f2c: pending specialisation bitmask
    static unsigned int s_targetMask;
};

#endif // GAME_SPECIALISATION_H
