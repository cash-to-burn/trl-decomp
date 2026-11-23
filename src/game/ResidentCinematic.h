#pragma once

#ifndef GAME_RESIDENT_CINEMATIC_H
#define GAME_RESIDENT_CINEMATIC_H

#include "cdc/runtime/cdcCine/CineController.h"
#include <cstddef>
#include <cstdint>

struct Camera;
struct Instance;

// Size: 0x04 bytes (TI: 0xbcde) — Batch 13: game/CinematicHandler.obj
class CinematicHandler {
public:
    virtual void SetBufferPointer(const void* pBuffer) = 0;

    // 0x00422810 (PDB: 0x00421880)
    static CinematicHandler* Create(
        class CinematicHandlerHost* pHost,
        const char* pName,
        bool restorePositions,
        int endTriggerID,
        bool noRingBuffer);

    // 0x00421920 (PDB: 0x00420940)
    static void Destroy(CinematicHandler* pHandler);

    // 0x00421930 (PDB: 0x00420950)
    void Start();
    // 0x00421940 (PDB: 0x00420960)
    void ActivateInstances();
    // 0x00421950 (PDB: 0x00420970)
    int GetCameraUnitId() const;
    // 0x00421960 (PDB: 0x00420980)
    void SetWriteOffsetLowerLimit(int offset);
    // 0x00421980 / 0x00ed6b10 (PDB: 0x004209b0)
    int GetWriteOffsetLowerLimit() const;
    // 0x00421990 (PDB: 0x004209c0)
    int GetFreeSpaceLowerLimit() const;
    // 0x004219b0 (PDB: 0x004209e0)
    void SetWriteOffsetUpperLimit(int offset);
    // 0x004219d0 / 0x00ed6c90 (PDB: 0x00420a10)
    int GetWriteOffsetUpperLimit() const;
    // 0x004219e0 (PDB: 0x00420a20)
    char* GetBuffer() const;
    // 0x004219f0 (PDB: 0x00420a30)
    int GetBufferSize() const;
    // 0x00421a10 (PDB: 0x00420a40)
    bool ReadyToPlay() const;
    // 0x00421a20 (PDB: 0x00420a50)
    bool AllDataProcessed() const;
    // 0x00421a30 (PDB: 0x00420a60)
    bool IsCinematicPlaying() const;

    // 0x00422860 (PDB: 0x004218d0)
    bool DirectInstance(Instance* inst);
    // 0x00422870 (PDB: 0x004218e0)
    bool DirectCamera(Camera* camera);
    // 0x00423650 (PDB: 0x004226c0)
    void Stop();
    // 0x00423fb0 (PDB: 0x00423020)
    void NextFrame();
};
static_assert(sizeof(CinematicHandler) == 0x04, "CinematicHandler size mismatch");

// Size: 0x08 bytes (TI: 0x65d1)
// Vtable order verified against retail 0x00f00a74:
//   [0] GetMediaTime, [1] HasCinematic, [2] HasSubtitles, [3] Stop, [4] Play,
//   [5] IsPlaying, [6] IsCueing, [7] ActivateInstances, [8] DirectInstance,
//   [9] DirectCamera, [10] GetCameraUnitId, [11] IsCinematicPlaying, [12] ~CinematicHandlerHost.
class CinematicHandlerHost {
public:
    enum SubtitleMode : uint8_t {
        SM_DEFAULT = 0,
        SM_ALWAYS = 1,
        SM_NEVER = 2,
    };

    CinematicHandlerHost() : mSubtitleMode(SM_DEFAULT) {}

    virtual float GetMediaTime() = 0;
    virtual bool HasCinematic() = 0;
    virtual bool HasSubtitles() = 0;
    virtual void Stop() = 0;
    virtual void Play() = 0;
    virtual bool IsPlaying() = 0;
    virtual bool IsCueing() = 0;
    virtual void ActivateInstances() = 0;
    virtual bool DirectInstance(Instance* inst) = 0;
    virtual bool DirectCamera(Camera* camera) = 0;
    virtual int GetCameraUnitId() = 0;
    virtual bool IsCinematicPlaying() = 0;
    virtual ~CinematicHandlerHost() = default;

    void DefaultSubtitles() { mSubtitleMode = SM_DEFAULT; }
    bool HasDefaultSubtitles() const { return mSubtitleMode == SM_DEFAULT; }
    void ForceSubtitles() { mSubtitleMode = SM_ALWAYS; }
    bool HasForcedSubtitles() const { return mSubtitleMode == SM_ALWAYS; }
    void NoSubtitles() { mSubtitleMode = SM_NEVER; }
    bool HasNoSubtitles() const { return mSubtitleMode == SM_NEVER; }

    /* 0x04 */ uint8_t mSubtitleMode;
};
static_assert(sizeof(CinematicHandlerHost) == 0x08, "CinematicHandlerHost size mismatch");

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
