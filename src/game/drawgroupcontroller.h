#ifndef GAME_DRAWGROUPCONTROLLER_H
#define GAME_DRAWGROUPCONTROLLER_H

#include "game/Objects/animated.h"

struct Instance;

// Retail: 0x0052be00 | PDB: 0x0052dab0 (48 B)
void DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData(Instance* instance, DrawgroupIntroProp* prop);

// Retail: 0x0052be30 | PDB: 0x0052dae0 (195 B)
void DRAWGROUPCONTROLLER_UnhideRandomDrawgroup(Instance* instance, DrawGroupSetProp* prop);

// Retail: 0x0052bf00 | PDB: 0x0052dbb0 (72 B)
void DRAWGROUPCONTROLLER_ProcessDrawgroupData(Instance* instance, DrawGroupControllerProp* prop);

#endif // GAME_DRAWGROUPCONTROLLER_H
