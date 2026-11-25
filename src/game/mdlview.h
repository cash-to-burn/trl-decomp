#ifndef GAME_MDLVIEW_H
#define GAME_MDLVIEW_H

struct Instance;
struct Object;

void MDLVIEW_InitInstance(Instance* inst);                 // PDB: 0x00461d60
Instance* MDLVIEW_IntroduceInstance(Object* obj);          // PDB: 0x00461e30
void MDLVIEW_StartHelp();                                  // PDB: 0x00461f90
void MDLVIEW_TakeScreenShot();                             // PDB: 0x00461fa0
void MDLVIEW_Camera();                                     // PDB: 0x00461fb0
void MDLVIEW_MoveModelToFloor(Instance* inst);             // PDB: 0x004620c0
void MDLVIEW_ResetToCenter(Instance* inst);                // PDB: 0x00462190

#endif // GAME_MDLVIEW_H
