#include "game/demo.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/main.h"
#include <cstdio>
#include <cstring>

// 0x0054fb00 (clears demo/padshock state flag 0x00f17234)
extern void DEMO_ResetPlaybackState();

int g_demoRecordingEnabled = 0;           // 0x01075bb8
int g_demoPlaybackEnabled = 0;            // 0x01075bbc
_RecordedDemo* demoRecording = nullptr;   // 0x01075bc8
_ControllerRecord* demoRecordingPtr = nullptr; // 0x01075bcc
int demoRecordingFrames = 0;              // 0x01075bd0
unsigned int demoPlaybackFrames = 0;      // 0x01075bd4
int resetRand = 0;                        // 0x01075bd8
unsigned int gDemoLastData = 0;           // 0x01075bdc

// 0x00426a00 (PDB: 0x004277b0 / ?DEMO_Load@@YA_NPBD@Z)
bool DEMO_Load(const char* name)
{
    char path[80];
    std::sprintf(path, "\\TR7\\%s", name);

    demoRecording = static_cast<_RecordedDemo*>(FSHelper_ReadFile(path, 0, nullptr));
    if (demoRecording == nullptr) {
        return false;
    }

    demoRecordingPtr = reinterpret_cast<_ControllerRecord*>(
        reinterpret_cast<uint8_t*>(demoRecording) + sizeof(_RecordedDemo));
    demoRecordingFrames = 0;
    std::strcpy(g_baseAreaName, demoRecording->unitName);
    return true;
}

// 0x0061c550 (PDB: 0x0061c550 / ?DEMO_Save@@YA_NPBD@Z)
bool DEMO_Save(const char* /*name*/)
{
    return false;
}

// 0x00426a70 (PDB: 0x00427820 / ?DEMO_Init@@YAXXZ)
void DEMO_Init()
{
    if (g_demoRecordingEnabled != 0) {
        constexpr unsigned int kMaxDemoRecords = 900;
        constexpr unsigned int kDemoBufferBytes =
            sizeof(_RecordedDemo) + kMaxDemoRecords * sizeof(_ControllerRecord); // 0x4690
        demoRecording = static_cast<_RecordedDemo*>(
            cdc::Alloc::Default()->Alloc(kDemoBufferBytes, cdc::kMemTagDefault));
        std::strcpy(demoRecording->unitName, g_baseAreaName);
        demoRecordingPtr = nullptr;
        demoRecordingFrames = 0;
        resetRand = 1;
    }

    if (g_demoPlaybackEnabled != 0) {
        DEMO_Load("demo.dat");
        DEMO_ResetPlaybackState();
        resetRand = 1;
        g_demoPlaybackEnabled = 1;
    }
}
