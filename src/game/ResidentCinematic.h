#pragma once

#ifndef GAME_RESIDENT_CINEMATIC_H
#define GAME_RESIDENT_CINEMATIC_H

#include "cdc/runtime/cdcCine/CineController.h"
#include "game/CinematicHandler.h"
#include <cstddef>
#include <cstdint>

struct Camera;
struct Instance;

// Size: 0x2c bytes (TI: 0xbcf1)
class ResidentCinematic : public CinematicHandlerHost {
public:
    ResidentCinematic();

    // 0x00464490 (PDB: 0x00465e50)
    float GetMediaTime() override;
    // 0x00464430 (PDB: 0x00465df0)
    bool HasCinematic() override;
    // 0x00464440 (PDB: 0x00465e00)
    bool HasSubtitles() override;
    // 0x00464750 (PDB: 0x00466110)
    void Stop() override;
    // 0x004649b0 (PDB: 0x00466370)
    void Play() override;
    // 0x004644b0 (PDB: 0x00465e70)
    bool IsPlaying() override;
    // 0x004644c0 (PDB: 0x00465e80)
    bool IsCueing() override;
    // 0x004647a0 (PDB: 0x00466160)
    void ActivateInstances() override;
    // 0x004647b0 (PDB: 0x00466170)
    bool DirectInstance(Instance* inst) override;
    // 0x004647d0 (PDB: 0x00466190)
    bool DirectCamera(Camera* camera) override;
    // 0x004647f0 (PDB: 0x004661b0)
    int GetCameraUnitId() override;
    // 0x00464450 (PDB: 0x00465e10)
    bool IsCinematicPlaying() override;
    // 0x00464470 (PDB: 0x00465e30)
    ~ResidentCinematic() override = default;

    // 0x00464800 (PDB: 0x004661c0)
    void Init(
        const char* pName,
        int streamUnitID,
        bool cameraControl,
        bool restorePositions,
        int endTriggerID,
        const char* pDataPointer,
        int dataSize);

    // 0x004644d0 (PDB: 0x00465e90)
    void FillCinematicBuffer();
    // 0x00464650 (PDB: 0x00466010)
    void PackResidentCinematic(const char* pData, int* pOutSize, int* pOutUnitID);

    /* 0x08 */ CinematicHandler* m_pCinematicHandler;
    /* 0x0c */ bool m_restorePositions;
    /* 0x10 */ int m_endTriggerID;
    /* 0x14 */ const char* m_pName;
    /* 0x18 */ const char* m_pDataPointer;
    /* 0x1c */ int m_dataSize;
    /* 0x20 */ int m_packetOffset;
    /* 0x24 */ bool m_firstPacket;
    /* 0x25 */ bool m_morePackets;
    /* 0x26 */ bool m_hasCinematic;
    /* 0x27 */ bool m_hasSubtitles;
    /* 0x28 */ bool m_isPlaying;
    /* 0x29 */ bool m_isCueing;
    /* 0x2a */ bool m_noRingBuffer;
};
static_assert(sizeof(ResidentCinematic) == 0x2c, "ResidentCinematic size mismatch");

extern ResidentCinematic* g_pResidentCinematic; // 0x010f0da0

// 0x004643d0 (PDB: 0x00465d90)
bool ResidentCinematicPlaying();
// 0x004643f0 (PDB: 0x00465db0)
void StopResidentCinematic();
// 0x00464400 (PDB: 0x00465dc0)
void StopResidentCinematicForUnit(int streamUnitID);
// 0x004648c0 (PDB: 0x00466280)
void PlayResidentCinematic(
    const char* pName,
    int streamUnitID,
    bool cameraControl,
    bool restorePositions,
    int endTriggerID,
    const char* pDataPointer,
    int dataSize);
// 0x00464960 (PDB: 0x00466320)
void ProcessResidentCinematic();

#endif // GAME_RESIDENT_CINEMATIC_H
