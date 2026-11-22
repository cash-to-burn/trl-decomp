#ifndef GAME_DEMO_H
#define GAME_DEMO_H

#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

// Single frame of recorded player/controller state.
// Original: game/demo.cpp (PDB size: 0x14)
struct _ControllerRecord {
    /* 0x000 */ float lagZ;
    /* 0x004 */ int buttonData;
    /* 0x008 */ int analogueX;
    /* 0x00c */ int analogueY;
    /* 0x010 */ unsigned int frames;
};
static_assert(sizeof(_ControllerRecord) == 0x14, "_ControllerRecord size mismatch");

// Demo recording file header followed by variable-length _ControllerRecord array.
// Original: game/demo.cpp (PDB size: 0x40)
struct _RecordedDemo {
    /* 0x000 */ char unitName[20];
    /* 0x014 */ int numFrames;
    /* 0x018 */ uint8_t pad018[8];
    /* 0x020 */ cdc::Vector3 position;
    /* 0x030 */ cdc::Euler rotation;
};
static_assert(sizeof(_RecordedDemo) == 0x40, "_RecordedDemo size mismatch");
static_assert(offsetof(_RecordedDemo, position) == 0x20, "_RecordedDemo::position offset mismatch");
static_assert(offsetof(_RecordedDemo, rotation) == 0x30, "_RecordedDemo::rotation offset mismatch");

extern int g_demoRecordingEnabled;        // 0x01075bb8
extern int g_demoPlaybackEnabled;         // 0x01075bbc
extern _RecordedDemo* demoRecording;      // 0x01075bc8
extern _ControllerRecord* demoRecordingPtr; // 0x01075bcc
extern int demoRecordingFrames;           // 0x01075bd0
extern unsigned int demoPlaybackFrames;   // 0x01075bd4
extern int resetRand;                     // 0x01075bd8
extern unsigned int gDemoLastData;        // 0x01075bdc

// 0x00426a00 (PDB: 0x004277b0 / ?DEMO_Load@@YA_NPBD@Z)
bool DEMO_Load(const char* name);

// 0x0061c550 (PDB: 0x0061c550 / ?DEMO_Save@@YA_NPBD@Z)
bool DEMO_Save(const char* name);

// 0x00426a70 (PDB: 0x00427820 / ?DEMO_Init@@YAXXZ)
void DEMO_Init();

#endif // GAME_DEMO_H
