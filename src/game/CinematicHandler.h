#pragma once

#ifndef GAME_CINEMATIC_HANDLER_H
#define GAME_CINEMATIC_HANDLER_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include <cstddef>
#include <cstdint>

struct Camera;
struct Instance;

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

// Size: 0x04 bytes (TI: 0xbcde) — game/CinematicHandler.obj
// Retail vtable 0x00efe4f8: [0] SetBufferPointer (purecall), [1] ~CinematicHandler.
class CinematicHandler {
public:
    virtual void SetBufferPointer(unsigned char* pBuffer) = 0;
    // 0x00421b90 (PDB: 0x00420c00)
    virtual ~CinematicHandler() = default;

    // 0x00422810 (PDB: 0x00421880)
    static CinematicHandler* Create(
        CinematicHandlerHost* pHost,
        bool cameraControl,
        bool restorePositions,
        int endTriggerID);

    // 0x00421920 (PDB: 0x00420940)
    static void Destroy(CinematicHandler* pHandler);

    // 0x00421930 (PDB: 0x00420950)
    void Start();
    // 0x00423650 (PDB: 0x004226c0)
    void Stop();
    // 0x00421940 (PDB: 0x00420960)
    void ActivateInstances();
    // 0x00422860 (PDB: 0x004218d0)
    bool DirectInstance(Instance* inst);
    // 0x00422870 (PDB: 0x004218e0)
    bool DirectCamera(Camera* camera);
    // 0x00421950 (PDB: 0x00420970)
    int GetCameraUnitId();
    // 0x00423fb0 (PDB: 0x00423020)
    void NextFrame();

    // 0x00421960 (PDB: 0x00420980)
    void SetWriteOffsetLowerLimit(int offset);
    // 0x00421980 (PDB: 0x004209b0)
    int GetWriteOffsetLowerLimit();
    // 0x00421990 (PDB: 0x004209c0)
    int GetFreeSpaceLowerLimit();
    // 0x004219b0 (PDB: 0x004209e0)
    void SetWriteOffsetUpperLimit(int offset);
    // 0x004219d0 (PDB: 0x00420a10)
    int GetWriteOffsetUpperLimit();
    // 0x004219e0 (PDB: 0x00420a20)
    unsigned char* GetBuffer();
    // 0x004219f0 (PDB: 0x00420a30)
    int GetBufferSize();
    // 0x00421a00 (PDB: 0x00420a40)
    bool ReadyToPlay();
    // 0x00421a10 (PDB: 0x00420a50)
    bool AllDataProcessed();
    // 0x00421a20 (PDB: 0x00420a60)
    bool IsCinematicPlaying();
};
static_assert(sizeof(CinematicHandler) == 0x04, "CinematicHandler size mismatch");

// Size: 0xf0 bytes (TI: 0xc19d)
class CinematicHandlerImpl : public CinematicHandler {
public:
    // Size: 0x10 bytes (TI: 0xc1af)
    struct FloatChannel {
        /* 0x00 */ float oldValue;
        /* 0x04 */ float newValue;
        /* 0x08 */ unsigned int runLength;
        /* 0x0c */ unsigned int runType;
    };

    // Size: 0x08 bytes (TI: 0xc1ad)
    struct IntroEntry {
        /* 0x00 */ int introId;
        /* 0x04 */ int16_t size;
        /* 0x06 */ int16_t offset;
    };

    // Size: 0x0c bytes (TI: 0xc1ab)
    struct Anchor {
        /* 0x00 */ unsigned int areaID;
        /* 0x04 */ unsigned int markerID;
        /* 0x08 */ int channel;
    };

    // Size: 0x80 bytes (TI: 0xc1a9)
    struct Skeleton {
        /* 0x00 */ int instanceID;
        /* 0x04 */ int boneCount;
        /* 0x08 */ int channel;
        /* 0x0c */ cdc::Matrix* boneDefault;
        /* 0x10 */ int currentCloth;
        /* 0x14 */ int savedRootMatrix;
        /* 0x18 */ int cineBone;
        /* 0x1c */ Instance* instance;
        /* 0x20 */ bool destroyWhenDone;
        /* 0x21 */ bool savedNoCollide;
        /* 0x24 */ int syncCloth;
        /* 0x28 */ bool clothWaitingForAnimation;
        /* 0x30 */ cdc::Vector3 position;
        /* 0x40 */ int savedStreamingUnitID;
        /* 0x50 */ cdc::Vector3 endPosition;
        /* 0x60 */ cdc::Euler endOrientation;
        /* 0x70 */ unsigned int finalUnitID;
        /* 0x74 */ cdc::Array<int> clothIndices;
    };

    // Size: 0x08 bytes (TI: 0xc19f)
    struct Trigger {
        /* 0x00 */ int triggerID;
        /* 0x04 */ int channel;
    };

    // 0x00421c50 (PDB: 0x00420cc0)
    CinematicHandlerImpl(
        CinematicHandlerHost* pHost,
        bool cameraControl,
        bool restorePositions,
        int endTriggerID);

    // 0x00423680 (PDB: 0x004226f0)
    ~CinematicHandlerImpl() override;

    // 0x00421050 (PDB: 0x00420070)
    void SetBufferPointer(unsigned char* pBuffer) override;

    // 0x00421930 (PDB: 0x00420950)
    void Start();
    // 0x00423650 (PDB: 0x004226c0)
    void Stop();
    // 0x004210b0 (PDB: 0x004200d0)
    void ActivateInstances();
    // 0x00421d90 (PDB: 0x00420e00)
    bool DirectInstance(Instance* inst);
    // 0x00422420 (PDB: 0x00421490)
    bool DirectCamera(Camera* camera);
    // 0x00421950 (PDB: 0x00420970)
    int GetCameraUnitId();
    // 0x00423790 (PDB: 0x00422800)
    void NextFrame();

    int GetPlayOffset();
    // 0x00421960 (PDB: 0x00420980)
    void SetWriteOffsetLowerLimit(int offset);
    // 0x00421980 (PDB: 0x004209b0)
    int GetWriteOffsetLowerLimit();
    // 0x00421990 (PDB: 0x004209c0)
    int GetFreeSpaceLowerLimit();
    // 0x00421060 (PDB: 0x00420080)
    int GetUsedSpaceLowerLimit();
    // 0x004219b0 (PDB: 0x004209e0)
    void SetWriteOffsetUpperLimit(int offset);
    // 0x004219d0 (PDB: 0x00420a10)
    int GetWriteOffsetUpperLimit();
    int GetFreeSpaceUpperLimit();
    int GetUsedSpaceUpperLimit();
    // 0x004219e0 (PDB: 0x00420a20)
    unsigned char* GetBuffer();
    // 0x004219f0 (PDB: 0x00420a30)
    int GetBufferSize();
    // 0x00421160 (PDB: 0x00420180)
    bool ReadyToPlay();
    // 0x00421a10 (PDB: 0x00420a50)
    bool AllDataProcessed();
    // 0x00421a20 (PDB: 0x00420a60)
    bool IsCinematicPlaying();

private:
    // 0x00422ef0+ inline stream helpers
    int ReadInt32();
    unsigned int ReadUInt32();
    float ReadFloat32();
    // 0x004211f0 (PDB: 0x00420210)
    void ReadRawData(void* pDest, int size);
    // 0x004212a0 (PDB: 0x004202c0)
    void ReadMatrix(cdc::Matrix* pDest);
    int PeekInt32();
    // 0x004213c0 (PDB: 0x004203e0)
    void ReadPreamble();
    // 0x00422ee0 (PDB: 0x00421f50)
    void ReadHeader();
    void BufferRead(void* pDest, int size);
    void BufferAlign(int alignment);
    void ProcessStreamLoadCallback(void* pData, int size);
    // 0x00421a40 (PDB: 0x00420ab0)
    void BuildWeightedMatrixFromChannels(cdc::Matrix* pDest, unsigned int baseChannel);
    // 0x00421430 (PDB: 0x00420450)
    void BuildMatrixFromChannels(cdc::Matrix* pDest, unsigned int baseChannel);
    // 0x00421500 (PDB: 0x00420520)
    float GetWeightedChannelAngle(unsigned int channel);
    float GetChannelAngle(unsigned int channel);
    // 0x00421080 (PDB: 0x004200a0)
    float GetWeightedChannelValue(unsigned int channel);
    float GetChannelValue(unsigned int channel);
    float GetNewChannelValue(unsigned int channel);
    float GetOldChannelValue(unsigned int channel);
    // 0x00421380 (PDB: 0x004203a0)
    Skeleton* FindSkeleton(int instanceID);
    // 0x00422c50 (PDB: 0x00421cc0)
    void TakeControl();
    // 0x00422880 (PDB: 0x004218f0)
    void ReleaseControl();
    // 0x00421590 (PDB: 0x004205b0)
    int GetStreamingUnitIDFromPoint(const cdc::Vector3& point);
    // 0x00421750 (PDB: 0x00420770)
    void ProcessSubtitle(const char* pSubtitle);

public:
    /* 0x004 */ CinematicHandlerHost* mMultiplexStream;
    /* 0x008 */ unsigned char* mEERingBuffer;
    /* 0x00c */ int mEERingBufferSize;
    /* 0x010 */ int mEERingBufferMask;
    /* 0x014 */ int mEERingBufferPlayOffset;
    /* 0x018 */ int mEERingBufferWriteOffsetLowerLimit;
    /* 0x01c */ int mEERingBufferWriteOffsetUpperLimit;
    /* 0x020 */ int mMainUnitID;
    /* 0x024 */ int mNumIntros;
    /* 0x028 */ int mIntroTableOffset;
    /* 0x02c */ int mFrame;
    /* 0x030 */ int mFrameSize;
    /* 0x034 */ bool mFirstFrame;
    /* 0x038 */ int mAnchorCount;
    /* 0x03c */ Anchor* mAnchorTable;
    /* 0x040 */ int mSkeletonCount;
    /* 0x044 */ Skeleton* mSkeletonTable;
    /* 0x048 */ int mCameraCount;
    /* 0x04c */ int mCameraChannel[8];
    /* 0x06c */ int mCurrentCameraChannel;
    /* 0x070 */ int mTriggerCount;
    /* 0x074 */ int mTriggerUnitID;
    /* 0x078 */ Trigger* mTriggerTable;
    /* 0x07c */ float mFov;
    /* 0x080 */ cdc::Matrix mCinematicToUnitTransform;
    /* 0x0c0 */ bool mIsCinematicToUnitTransformIdentity;
    /* 0x0c4 */ int mHeaderSize;
    /* 0x0c8 */ bool mHeaderValid;
    /* 0x0cc */ int mFloatChannelCount;
    /* 0x0d0 */ FloatChannel* mFloatChannelTable;
    /* 0x0d4 */ float mInterFrameWeight;
    /* 0x0d8 */ bool mIsRunning;
    /* 0x0dc */ int mCameraUnitId;
    /* 0x0e0 */ bool mSavedSoulReaverNoDraw;
    /* 0x0e1 */ bool mIsPlayerHidden;
    /* 0x0e2 */ bool m_cameraControl;
    /* 0x0e3 */ bool m_restorePositions;
    /* 0x0e4 */ int m_endTriggerID;
    /* 0x0e8 */ unsigned char* m_pBufferPointer;
    /* 0x0ec */ int m_postHeaderOffset;
};
static_assert(sizeof(CinematicHandlerImpl::FloatChannel) == 0x10, "FloatChannel size mismatch");
static_assert(sizeof(CinematicHandlerImpl::IntroEntry) == 0x08, "IntroEntry size mismatch");
static_assert(sizeof(CinematicHandlerImpl::Anchor) == 0x0c, "Anchor size mismatch");
static_assert(sizeof(CinematicHandlerImpl::Skeleton) == 0x80, "Skeleton size mismatch");
static_assert(offsetof(CinematicHandlerImpl::Skeleton, position) == 0x30, "Skeleton::position offset mismatch");
static_assert(offsetof(CinematicHandlerImpl::Skeleton, clothIndices) == 0x74, "Skeleton::clothIndices offset mismatch");
static_assert(sizeof(CinematicHandlerImpl::Trigger) == 0x08, "Trigger size mismatch");
static_assert(sizeof(CinematicHandlerImpl) == 0xf0, "CinematicHandlerImpl size mismatch");

// 0x004210f0
void CAMERA_UpdateZoomGameValue(float projDist, float minProjDist);

#endif // GAME_CINEMATIC_HANDLER_H
