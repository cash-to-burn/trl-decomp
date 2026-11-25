#ifndef GAME_DRAWGROUPCONTROLLER_H
#define GAME_DRAWGROUPCONTROLLER_H

#include "game/Objects/animated.h"

struct Instance;
struct Intro;

void DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData(Instance* instance, Intro* intro);            // PDB: 0x0052dab0
void DRAWGROUPCONTROLLER_UnhideRandomDrawgroup(Instance* instance, DrawGroupControllerProp* prop);// PDB: 0x0052dae0
void DRAWGROUPCONTROLLER_ProcessDrawgroupData(Instance* instance, DrawGroupControllerProp* prop); // PDB: 0x0052dbb0

#endif // GAME_DRAWGROUPCONTROLLER_H
