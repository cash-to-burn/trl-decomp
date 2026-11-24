#pragma once

#include <cstdint>

struct Instance;
struct Intro;

// Original: game/Monster/monlib.cpp
void MON_ProcessIntro(Instance* instance, Intro* intro);            // 0x004702f0 (ICF no-op)
unsigned long MON_GetTime();                                        // 0x004f90d0 (PDB: 0x004fac00)
float MON_FacingOffset(Instance* target, Instance* instance);       // 0x004f90e0 (PDB: 0x004fac10)
