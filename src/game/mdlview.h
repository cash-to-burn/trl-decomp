#ifndef GAME_MDLVIEW_H
#define GAME_MDLVIEW_H

struct Instance;

// Live retail functions in trl.exe:
// 0x004605b0 (PDB: 0x00461d60 / ?MDLVIEW_InitInstance@@YAXPAUInstance@@@Z)
void MDLVIEW_InitInstance(Instance* inst);

// 0x00460680 (PDB: 0x00461e30 / ?MDLVIEW_IntroduceInstance@@YAPAUInstance@@PBD@Z)
Instance* MDLVIEW_IntroduceInstance(const char* name);

// 0x004607e0 (PDB: 0x00461fb0 / ?MDLVIEW_Camera@@YAXXZ)
void MDLVIEW_Camera();

// Note: MDLVIEW_StartHelp (PDB: 0x00461f90), MDLVIEW_TakeScreenShot (PDB: 0x00461fa0),
// MDLVIEW_MoveModelToFloor (PDB: 0x004620c0), and MDLVIEW_ResetToCenter (PDB: 0x00462190)
// were dead-stripped by /OPT:REF in retail trl.exe.

#endif // GAME_MDLVIEW_H
