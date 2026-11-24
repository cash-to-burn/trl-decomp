#include "game/Monster/monlib.h"

#include "game/instance.h"
#include "game/math3d.h"

extern uint32_t g_gameTime; // 0x010e53ac

// 0x004702f0 (PDB: 0x004702f0 / ICF no-op)
void MON_ProcessIntro(Instance* /*instance*/, Intro* /*intro*/)
{
}

// 0x004f90d0 (PDB: 0x004fac00)
unsigned long MON_GetTime()
{
    return static_cast<unsigned long>(g_gameTime);
}

// 0x004f90e0 (PDB: 0x004fac10)
float MON_FacingOffset(Instance* target, Instance* instance)
{
    return MATH3D_AngleFromPosToPosf(&instance->position, &target->position) - instance->rotation.z;
}
