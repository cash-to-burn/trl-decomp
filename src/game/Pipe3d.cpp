#include "game/Pipe3d.h"

#include "game/instance.h"

// PDB: 0x00464410
void PIPE3D_LabelInstanceListsInvisible(InstanceList* list)
{
    if (!list) {
        return;
    }
    Instance* inst = list->first;
    while (inst) {
        inst->iflags2 &= ~0x00000001u;
        inst = inst->next;
    }
}

// PDB: 0x00464460
void PIPE3D_InstanceShowObjectsWithStrName(InstanceList* list, const char* name)
{
    if (!list || !name) {
        return;
    }
}

// PDB: 0x004644d0
void PIPE3D_SetLODModel(Instance* instance, float distance)
{
    (void)distance;
    if (!instance) {
        return;
    }
}

// PDB: 0x00464600
bool PIPE3D_CheckInstanceVisibility(Instance* instance, GameTracker* gt)
{
    (void)gt;
    if (!instance) {
        return false;
    }
    return (instance->iflags & 0x00000800u) == 0;
}

// PDB: 0x00464900
void PIPE3D_InstanceListMarkVisible(InstanceList* list, GameTracker* gt)
{
    if (!list) {
        return;
    }
    Instance* inst = list->first;
    while (inst) {
        if (PIPE3D_CheckInstanceVisibility(inst, gt)) {
            inst->iflags2 |= 0x00000001u;
        }
        inst = inst->next;
    }
}

// PDB: 0x004649c0
void PIPE3D_InstanceListMarkCostumesVisible(InstanceList* list, GameTracker* gt)
{
    PIPE3D_InstanceListMarkVisible(list, gt);
}

// PDB: 0x00464a50
void PIPE3D_InstanceListTransformAndDraw(InstanceList* list, GameTracker* gt)
{
    if (!list) {
        return;
    }
    PIPE3D_InstanceListMarkVisible(list, gt);
}
