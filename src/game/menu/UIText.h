#ifndef GAME_MENU_UITEXT_H
#define GAME_MENU_UITEXT_H

#include "game/menu/UIStyle.h"

void SecondsToHoursMinsSecs(int totalSeconds, int* outHours, int* outMins, int* outSecs); // PDB: 0x004fa560

namespace UIText {

int GetEndOfLine(const char* text, const UIStyleText* style, float maxWidth); // PDB: 0x004fa5d0
void Draw(const char* text, float x, float y, const UIStyleText* style);      // PDB: 0x004fa7a0

} // namespace UIText

#endif // GAME_MENU_UITEXT_H
