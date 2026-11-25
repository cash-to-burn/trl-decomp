#include "game/drawgroupcontroller.h"

#include "game/instance.h"

#include <cstdlib>

// PDB: 0x0052dab0
void DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData(Instance* instance, Intro* intro)
{
    if (!instance || !intro) {
        return;
    }
}

// PDB: 0x0052dae0
void DRAWGROUPCONTROLLER_UnhideRandomDrawgroup(Instance* instance, DrawGroupControllerProp* prop)
{
    if (!instance || !prop || prop->numDrawgroupSets == 0) {
        return;
    }
    int chosen = std::rand() % static_cast<int>(prop->numDrawgroupSets);
    (void)chosen;
}

// PDB: 0x0052dbb0
void DRAWGROUPCONTROLLER_ProcessDrawgroupData(Instance* instance, DrawGroupControllerProp* prop)
{
    if (!instance || !prop || prop->numDrawgroupSets == 0) {
        return;
    }
    DRAWGROUPCONTROLLER_UnhideRandomDrawgroup(instance, prop);
}
