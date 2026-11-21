#pragma once

#ifndef GAME_CHRONICLE_H
#define GAME_CHRONICLE_H

#include "common.h"

struct UIScreen;

// 0x004207b0 (PDB: 0x0041f7d0)
void CHRONICLE_SlideShow(const char* name, UIScreen* screen);

// 0x004208d0 (PDB: 0x0041f8f0)
void CHRONICLE_UpdatePlayerInventory();

// 0x00420ad0 (PDB: 0x0041faf0)
void CHRONICLE_SetLoadoutChapter(int chapter);

// 0x00420af0 (PDB: 0x0041fb10)
void CHRONICLE_SwitchChapter(char* chapterName);

// 0x00420bf0 (PDB: 0x0041fc10)
void CHRONICLE_SetChapterVars(int chapter);

// 0x00420de0 (PDB: 0x0041fe00)
void CHRONICLE_ResetFlowInfo(int chapter);

// 0x00420e60 (PDB: 0x0041fe80)
void CHRONICLE_SetChapterInfo(int chapter, bool restart);

// 0x00420ef0 (PDB: 0x0041ff10)
int CHRONICLE_CheckChapter(char* name);

// 0x00420f20 (PDB: 0x0041ff40)
void CHRONICLE_SetGoalPoint(int goalPoint);

// 0x00420f40 (PDB: 0x0041ff60)
int CHRONICLE_GetGoalPoint();

// 0x00420f50 (PDB: 0x0041ff70)
void CHRONICLE_MarkCinematicViewed(unsigned int chronicleIndex);

// 0x00420f80 (PDB: 0x0041ffa0)
int CHRONICLE_GetCurrentDarkChronicle();

#endif // GAME_CHRONICLE_H
