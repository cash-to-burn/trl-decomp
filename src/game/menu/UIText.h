#ifndef GAME_MENU_UITEXT_H
#define GAME_MENU_UITEXT_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/menu/UIStyle.h"

void SecondsToHoursMinsSecs(int totalSeconds, int* outHours, int* outMins, int* outSecs); // 0x004f8a30 (PDB: 0x004fa560)

namespace UIText {

int GetEndOfLine(const char* text, const UIStyleText* style, bool applyWidescreen); // 0x004f8aa0 (PDB: 0x004fa5d0)
float Draw(const char* text, const cdc::Vector3* pos, const UIStyleText* style, bool applyWidescreen); // 0x004f8c70 (PDB: 0x004fa7a0)

// Compatibility wrapper for scaffolding callers in Batch 4 (UIItemText / UIItemTextLog)
inline void Draw(const char* text, float x, float y, const UIStyleText* style)
{
    cdc::Vector3 p = cdc::Vector3::Make(x, y, 0.0f);
    (void)Draw(text, &p, style, false);
}

} // namespace UIText

#endif // GAME_MENU_UITEXT_H
