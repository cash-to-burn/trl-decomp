#ifndef GAME_MENU_UIDEBUG_H
#define GAME_MENU_UIDEBUG_H

// Both DrawTVSafe (PDB: 0x004ec1b0, 494 B) and UIDebug_Draw (PDB: 0x004ec3a0, 337 B)
// are debug-only functions completely dead-stripped by /OPT:REF in retail trl.exe
// (verified: UIDataList::Open at 0x004eac90 is immediately followed by
// UIFadeGroupInit at 0x004eacc0, shifting PDB->retail delta by -0x340 = 832 B).
void UIDebug_Draw();

#endif // GAME_MENU_UIDEBUG_H
