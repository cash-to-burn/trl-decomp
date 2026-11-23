#include "game/CinematicHandler.h"
#include "cdc/cdcSys/Allocator.h"
#include "game/CDCCine.h"
#include "game/GameValue.h"
#include "game/Multibody/src/Body.h"
#include "game/Physics/CharacterProxy.h"
#include "game/Physics/MultibodyClient.h"
#include "game/Save/SaveInfo.h"
#include "game/Stream/stream.h"
#include "game/anim/anim.h"
#include "game/anim/footlockcontroller.h"
#include "game/camera/camera.h"
#include "game/camera/cameracollide.h"
#include "game/camera/cameravv.h"
#include "game/collide.h"
#include "game/event.h"
#include "game/forwarddynamics.h"
#include "game/g2/quatg2.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/player/player.h"
#include "game/signal.h"
#include "game/state.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct Font;

extern GameTracker gameTrackerX;                                                                   // 0x010e52b0
extern Camera theCamera;                                                                           // 0x010fc5a0
extern Player* gPlayer;                                                                            // 0x0111707c
extern GlobalSaveTracker* GlobalSave;                                                              // 0x0113f794
extern Font* g_mainFont;                                                                           // 0x0107f5c0
extern bool g_useSecondaryIK;                                                                      // 0x010fc358

extern void CAMERA_Adjust_rotation(Camera* camera, int rot);                                       // 0x0047c780
extern void CAMERA_RestoreMode(Camera* camera);                                                    // 0x0047ff50
extern void CAMERA_SetMode(Camera* camera, int mode);                                              // 0x0047b240
extern void CAMERA_SetProjDistance(CameraCore* camera, float projDist);                            // 0x0048e210
extern bool UIScreenManager_HasStackedScreen(int screenId);                                        // 0x004f7340
extern void SetGameValue(GameValueType valueType, float value, bool apply);                        // 0x00452570
extern void FX_EndFXInstanceEffects(BaseInstance* instance, int mask);                             // 0x004382e0
extern void FX_KillCinematicParticles();                                                           // 0x00436580
extern void SAVE_SetDeadDeadBit(int uniqueID, bool flag);                                          // 0x005be320
extern void SAVE_RememberDialogue(const char* text);                                               // 0x005bfa50
extern Instance* INSTANCE_IntroduceInstance(Intro* intro, short streamUnitID, bool force);         // 0x004582a0
extern void INSTANCE_Reactivate(Instance* instance);                                               // 0x00454540
extern void INSTANCE_SetCurrentStreamUnitID(Instance* instance, int streamUnitID);                 // 0x00455db0
extern void INSTANCE_SetPositionPlayerFindGround(Instance* instance, const cdc::Vector3& pos);     // 0x00457130
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);               // 0x005d3740
extern void MULTIBODY_LegacyLineProbe(unsigned int flags, PCollideInfo* info, BaseInstance* p);    // 0x00556060
extern void Font_SetCursor(float x, float y);                                                      // 0x00431320 (Font::SetCursor)
extern void Font_GetCursor(float* x, float* y);                                                    // 0x00431340 (Font::GetCursor)
extern void Font_SetCursorOffset(float x, float y);                                                // 0x00431370 (Font::SetCursorOffset)
extern void Font_GetCursorOffset(float* x, float* y);                                              // 0x00431390 (Font::GetCursorOffset)
extern void Font_SetScale(float x, float y);                                                       // 0x00431510 (Font::SetScale)
extern void Font_GetScale(float* x, float* y);                                                     // 0x00431530 (Font::GetScale)
extern void FONT_PrintCentered(Font* font, const char* text, float y, bool shadowed);              // 0x004323e0 (Font::PrintCentered)
extern void FONT_Print(const char* fmt, ...);                                                      // 0x00432510 (Font::Print)
extern void Subtitle_Add(const char* text, int duration);                                          // 0x0046af00 (Subtitle::Add on gSubtitleHandler @ 0x010f8fb8)

static constexpr int kRingBufferSize = 0x40000;
static constexpr int kSubtitleBufferSize = 0x4000;
static constexpr float kPi = 3.1415927410125732f;
static constexpr float kTwoPi = 6.2831854820251465f;
static constexpr float kHalfPi = 1.5707963705062866f;
static constexpr float kInvTwoPi = 0.15915493667125702f;

static inline cdc::Vector3 ToVec3(const cdc::Vector& v)
{
    return cdc::Vector3::Make(v.x, v.y, v.z, v.w);
}

static unsigned char s_cinematicRingBuffer[kRingBufferSize] = {}; // 0x01035600
static char s_subtitleScratch[1024] = {};                         // 0x01075600
static int s_noCinematicInterp = 0;                               // 0x010355f8

// 0x00421010
static void SetNoDrawRecursive(Instance* instance)
{
    if ((instance->iflags2 & 0x2) == 0) {
        instance->iflags &= ~0x800;
    }
    for (Instance* child = instance->LinkChild; child != nullptr; child = child->LinkSibling) {
        SetNoDrawRecursive(child);
    }
}

// 0x004210f0
void CAMERA_UpdateZoomGameValue(float projDist, float minProjDist)
{
    if (!UIScreenManager_HasStackedScreen(0x1389)) {
        return;
    }

    const float maxZoomDist = minProjDist * 0.032074928283691406f * 512.0f;
    float clamped = projDist;
    if (clamped < 512.0f) {
        clamped = 512.0f;
    } else if (clamped > maxZoomDist) {
        clamped = maxZoomDist;
    }

    const float zoomPct = ((clamped - 512.0f) * 100.0f) / (maxZoomDist - 512.0f);
    SetGameValue(kCameraZoomPercentValue, zoomPct, true);
}

// 0x00422810 (PDB: 0x00421880)
CinematicHandler* CinematicHandler::Create(
    CinematicHandlerHost* pHost,
    bool cameraControl,
    bool restorePositions,
    int endTriggerID)
{
    return new CinematicHandlerImpl(pHost, cameraControl, restorePositions, endTriggerID);
}

// 0x00421920 (PDB: 0x00420940)
void CinematicHandler::Destroy(CinematicHandler* pHandler)
{
    delete pHandler;
}

// 0x00421930 (PDB: 0x00420950)
void CinematicHandler::Start()
{
    static_cast<CinematicHandlerImpl*>(this)->Start();
}

// 0x00423650 (PDB: 0x004226c0)
void CinematicHandler::Stop()
{
    static_cast<CinematicHandlerImpl*>(this)->Stop();
}

// 0x00421940 (PDB: 0x00420960)
void CinematicHandler::ActivateInstances()
{
    static_cast<CinematicHandlerImpl*>(this)->ActivateInstances();
}

// 0x00422860 (PDB: 0x004218d0)
bool CinematicHandler::DirectInstance(Instance* inst)
{
    return static_cast<CinematicHandlerImpl*>(this)->DirectInstance(inst);
}

// 0x00422870 (PDB: 0x004218e0)
bool CinematicHandler::DirectCamera(Camera* camera)
{
    return static_cast<CinematicHandlerImpl*>(this)->DirectCamera(camera);
}

// 0x00421950 (PDB: 0x00420970)
int CinematicHandler::GetCameraUnitId()
{
    return static_cast<CinematicHandlerImpl*>(this)->GetCameraUnitId();
}

// 0x00423fb0 (PDB: 0x00423020)
void CinematicHandler::NextFrame()
{
    static_cast<CinematicHandlerImpl*>(this)->NextFrame();
}

// 0x00421960 (PDB: 0x00420980)
void CinematicHandler::SetWriteOffsetLowerLimit(int offset)
{
    static_cast<CinematicHandlerImpl*>(this)->SetWriteOffsetLowerLimit(offset);
}

// 0x00421980 (PDB: 0x004209b0)
int CinematicHandler::GetWriteOffsetLowerLimit()
{
    return static_cast<CinematicHandlerImpl*>(this)->GetWriteOffsetLowerLimit();
}

// 0x00421990 (PDB: 0x004209c0)
int CinematicHandler::GetFreeSpaceLowerLimit()
{
    return static_cast<CinematicHandlerImpl*>(this)->GetFreeSpaceLowerLimit();
}

// 0x004219b0 (PDB: 0x004209e0)
void CinematicHandler::SetWriteOffsetUpperLimit(int offset)
{
    static_cast<CinematicHandlerImpl*>(this)->SetWriteOffsetUpperLimit(offset);
}

// 0x004219d0 (PDB: 0x00420a10)
int CinematicHandler::GetWriteOffsetUpperLimit()
{
    return static_cast<CinematicHandlerImpl*>(this)->GetWriteOffsetUpperLimit();
}

// 0x004219e0 (PDB: 0x00420a20)
unsigned char* CinematicHandler::GetBuffer()
{
    return static_cast<CinematicHandlerImpl*>(this)->GetBuffer();
}

// 0x004219f0 (PDB: 0x00420a30)
int CinematicHandler::GetBufferSize()
{
    return static_cast<CinematicHandlerImpl*>(this)->GetBufferSize();
}

// 0x00421a00 (PDB: 0x00420a40)
bool CinematicHandler::ReadyToPlay()
{
    return static_cast<CinematicHandlerImpl*>(this)->ReadyToPlay();
}

// 0x00421a10 (PDB: 0x00420a50)
bool CinematicHandler::AllDataProcessed()
{
    return static_cast<CinematicHandlerImpl*>(this)->AllDataProcessed();
}

// 0x00421a20 (PDB: 0x00420a60)
bool CinematicHandler::IsCinematicPlaying()
{
    return static_cast<CinematicHandlerImpl*>(this)->IsCinematicPlaying();
}

// 0x00421c50 (PDB: 0x00420cc0)
CinematicHandlerImpl::CinematicHandlerImpl(
    CinematicHandlerHost* pHost,
    bool cameraControl,
    bool restorePositions,
    int endTriggerID)
    : mMultiplexStream(pHost)
    , mEERingBuffer(nullptr)
    , mEERingBufferSize(0)
    , mEERingBufferMask(0)
    , mEERingBufferPlayOffset(0)
    , mEERingBufferWriteOffsetLowerLimit(0)
    , mEERingBufferWriteOffsetUpperLimit(0)
    , mMainUnitID(0)
    , mNumIntros(0)
    , mIntroTableOffset(0)
    , mFrame(0)
    , mFrameSize(0)
    , mFirstFrame(true)
    , mAnchorCount(0)
    , mAnchorTable(nullptr)
    , mSkeletonCount(0)
    , mSkeletonTable(nullptr)
    , mCameraCount(0)
    , mCameraChannel{}
    , mCurrentCameraChannel(0)
    , mTriggerCount(0)
    , mTriggerUnitID(0)
    , mTriggerTable(nullptr)
    , mFov(0.0f)
    , mIsCinematicToUnitTransformIdentity(false)
    , mHeaderSize(0)
    , mHeaderValid(false)
    , mFloatChannelCount(0)
    , mFloatChannelTable(nullptr)
    , mInterFrameWeight(0.0f)
    , mIsRunning(false)
    , mCameraUnitId(0)
    , mSavedSoulReaverNoDraw(false)
    , mIsPlayerHidden(false)
    , m_cameraControl(cameraControl)
    , m_restorePositions(restorePositions)
    , m_endTriggerID(endTriggerID)
    , m_pBufferPointer(nullptr)
    , m_postHeaderOffset(0)
{
    if (mMultiplexStream->HasCinematic()) {
        mEERingBuffer = s_cinematicRingBuffer;
        mEERingBufferSize = kRingBufferSize;
        mEERingBufferMask = kRingBufferSize - 1;
    } else if (mMultiplexStream->HasSubtitles()) {
        mEERingBuffer = static_cast<unsigned char*>(
            cdc::Alloc::Default()->Alloc(kSubtitleBufferSize, cdc::kMemTagDefault));
        mEERingBufferSize = kSubtitleBufferSize;
        mEERingBufferMask = kSubtitleBufferSize - 1;
    }

    mCinematicToUnitTransform.Identity();
}

// 0x00423680 (PDB: 0x004226f0)
CinematicHandlerImpl::~CinematicHandlerImpl()
{
    if (mEERingBuffer != nullptr && mEERingBuffer != s_cinematicRingBuffer) {
        cdc::Alloc::Default()->Free(mEERingBuffer);
    }

    delete[] mAnchorTable;
    mAnchorTable = nullptr;

    for (int i = 0; i < mSkeletonCount; ++i) {
        delete[] mSkeletonTable[i].boneDefault;
        mSkeletonTable[i].boneDefault = nullptr;
    }

    delete[] mSkeletonTable;
    mSkeletonTable = nullptr;

    delete[] mTriggerTable;
    mTriggerTable = nullptr;

    delete[] mFloatChannelTable;
    mFloatChannelTable = nullptr;
}

// 0x00421050 (PDB: 0x00420070)
void CinematicHandlerImpl::SetBufferPointer(unsigned char* pBuffer)
{
    m_pBufferPointer = pBuffer;
}

void CinematicHandlerImpl::Start()
{
    mIsRunning = true;
}

// 0x00423650 (PDB: 0x004226c0)
void CinematicHandlerImpl::Stop()
{
    if (mIsRunning) {
        if (!mFirstFrame && mAnchorCount != 0) {
            ReleaseControl();
        }
        mIsRunning = false;
    }
}

// 0x004210b0 (PDB: 0x004200d0)
void CinematicHandlerImpl::ActivateInstances()
{
    for (int i = 0; i < mSkeletonCount; ++i) {
        Instance* inst = mSkeletonTable[i].instance;
        if (inst != nullptr && (inst->iflags2 & 0x1) != 0) {
            INSTANCE_Reactivate(inst);
        }
    }
}

int CinematicHandlerImpl::GetCameraUnitId()
{
    return mCameraUnitId;
}

int CinematicHandlerImpl::GetPlayOffset()
{
    return mEERingBufferPlayOffset;
}

// 0x00421960 (PDB: 0x00420980)
void CinematicHandlerImpl::SetWriteOffsetLowerLimit(int offset)
{
    mEERingBufferWriteOffsetLowerLimit = (m_pBufferPointer != nullptr) ? offset : (offset & mEERingBufferMask);
}

// 0x00421980 (PDB: 0x004209b0)
int CinematicHandlerImpl::GetWriteOffsetLowerLimit()
{
    return mEERingBufferWriteOffsetLowerLimit;
}

// 0x00421990 (PDB: 0x004209c0)
int CinematicHandlerImpl::GetFreeSpaceLowerLimit()
{
    if (m_pBufferPointer != nullptr) {
        return 0;
    }
    int diff = mEERingBufferPlayOffset - mEERingBufferWriteOffsetUpperLimit;
    if (diff <= 0) {
        diff += mEERingBufferSize;
    }
    return diff - 1;
}

// 0x00421060 (PDB: 0x00420080)
int CinematicHandlerImpl::GetUsedSpaceLowerLimit()
{
    if (m_pBufferPointer != nullptr) {
        return 0;
    }
    int diff = mEERingBufferWriteOffsetLowerLimit - mEERingBufferPlayOffset;
    if (diff < 0) {
        diff += mEERingBufferSize;
    }
    return diff;
}

// 0x004219b0 (PDB: 0x004209e0)
void CinematicHandlerImpl::SetWriteOffsetUpperLimit(int offset)
{
    mEERingBufferWriteOffsetUpperLimit = (m_pBufferPointer != nullptr) ? offset : (offset & mEERingBufferMask);
}

// 0x004219d0 (PDB: 0x00420a10)
int CinematicHandlerImpl::GetWriteOffsetUpperLimit()
{
    return mEERingBufferWriteOffsetUpperLimit;
}

int CinematicHandlerImpl::GetFreeSpaceUpperLimit()
{
    if (m_pBufferPointer != nullptr) {
        return 0;
    }
    int diff = mEERingBufferPlayOffset - mEERingBufferWriteOffsetLowerLimit;
    if (diff <= 0) {
        diff += mEERingBufferSize;
    }
    return diff - 1;
}

int CinematicHandlerImpl::GetUsedSpaceUpperLimit()
{
    if (m_pBufferPointer != nullptr) {
        return 0;
    }
    int diff = mEERingBufferWriteOffsetUpperLimit - mEERingBufferPlayOffset;
    if (diff < 0) {
        diff += mEERingBufferSize;
    }
    return diff;
}

unsigned char* CinematicHandlerImpl::GetBuffer()
{
    return mEERingBuffer;
}

int CinematicHandlerImpl::GetBufferSize()
{
    return mEERingBufferSize;
}

// 0x00421160 (PDB: 0x00420180)
bool CinematicHandlerImpl::ReadyToPlay()
{
    if (!mHeaderValid) {
        return false;
    }

    for (int i = 0; i < mSkeletonCount; ++i) {
        const int instID = mSkeletonTable[i].instanceID;
        if (INSTANCE_Find(instID) == nullptr) {
            if (instID == -1 || INSTANCE_FindIntro(mMainUnitID, instID) == nullptr) {
                return false;
            }
        }
    }
    return true;
}

bool CinematicHandlerImpl::AllDataProcessed()
{
    return mFrame == -1;
}

bool CinematicHandlerImpl::IsCinematicPlaying()
{
    return mIsRunning && mFrame != -1;
}

int CinematicHandlerImpl::ReadInt32()
{
    int val = 0;
    if (m_pBufferPointer != nullptr) {
        std::memcpy(&val, m_pBufferPointer + mEERingBufferPlayOffset, sizeof(val));
        mEERingBufferPlayOffset += 4;
    } else {
        std::memcpy(&val, mEERingBuffer + mEERingBufferPlayOffset, sizeof(val));
        mEERingBufferPlayOffset = (mEERingBufferPlayOffset + 4) & mEERingBufferMask;
    }
    return val;
}

unsigned int CinematicHandlerImpl::ReadUInt32()
{
    return static_cast<unsigned int>(ReadInt32());
}

float CinematicHandlerImpl::ReadFloat32()
{
    float val = 0.0f;
    if (m_pBufferPointer != nullptr) {
        std::memcpy(&val, m_pBufferPointer + mEERingBufferPlayOffset, sizeof(val));
        mEERingBufferPlayOffset += 4;
    } else {
        std::memcpy(&val, mEERingBuffer + mEERingBufferPlayOffset, sizeof(val));
        mEERingBufferPlayOffset = (mEERingBufferPlayOffset + 4) & mEERingBufferMask;
    }
    return val;
}

// 0x004211f0 (PDB: 0x00420210)
void CinematicHandlerImpl::ReadRawData(void* pDest, int size)
{
    BufferRead(pDest, size);
}

void CinematicHandlerImpl::BufferRead(void* pDest, int size)
{
    if (size <= 0) {
        return;
    }

    if (m_pBufferPointer != nullptr) {
        std::memcpy(pDest, m_pBufferPointer + mEERingBufferPlayOffset, static_cast<size_t>(size));
        mEERingBufferPlayOffset += size;
        return;
    }

    const int tailSpace = mEERingBufferSize - mEERingBufferPlayOffset;
    if (size <= tailSpace) {
        std::memcpy(pDest, mEERingBuffer + mEERingBufferPlayOffset, static_cast<size_t>(size));
        mEERingBufferPlayOffset = (mEERingBufferPlayOffset + size) & mEERingBufferMask;
    } else {
        auto* outBytes = static_cast<unsigned char*>(pDest);
        std::memcpy(outBytes, mEERingBuffer + mEERingBufferPlayOffset, static_cast<size_t>(tailSpace));
        const int remain = size - tailSpace;
        std::memcpy(outBytes + tailSpace, mEERingBuffer, static_cast<size_t>(remain));
        mEERingBufferPlayOffset = remain & mEERingBufferMask;
    }
}

void CinematicHandlerImpl::BufferAlign(int alignment)
{
    const int rem = mEERingBufferPlayOffset & (alignment - 1);
    if (rem == 0) {
        return;
    }
    const int delta = alignment - rem;
    if (m_pBufferPointer != nullptr) {
        mEERingBufferPlayOffset += delta;
    } else {
        mEERingBufferPlayOffset = (mEERingBufferPlayOffset + delta) & mEERingBufferMask;
    }
}

void CinematicHandlerImpl::ProcessStreamLoadCallback(void* pData, int size)
{
    (void)pData;
    (void)size;
}

int CinematicHandlerImpl::PeekInt32()
{
    int val = 0;
    const unsigned char* base = (m_pBufferPointer != nullptr) ? m_pBufferPointer : mEERingBuffer;
    std::memcpy(&val, base + mEERingBufferPlayOffset, sizeof(val));
    return val;
}

// 0x004212a0 (PDB: 0x004202c0)
void CinematicHandlerImpl::ReadMatrix(cdc::Matrix* pDest)
{
    pDest->col0.x = ReadFloat32();
    pDest->col0.y = ReadFloat32();
    pDest->col0.z = ReadFloat32();
    pDest->col0.w = 0.0f;

    pDest->col1.x = ReadFloat32();
    pDest->col1.y = ReadFloat32();
    pDest->col1.z = ReadFloat32();
    pDest->col1.w = 0.0f;

    pDest->col2.x = ReadFloat32();
    pDest->col2.y = ReadFloat32();
    pDest->col2.z = ReadFloat32();
    pDest->col2.w = 0.0f;

    pDest->col3.x = ReadFloat32();
    pDest->col3.y = ReadFloat32();
    pDest->col3.z = ReadFloat32();
    pDest->col3.w = 1.0f;
}

// 0x00421380 (PDB: 0x004203a0)
CinematicHandlerImpl::Skeleton* CinematicHandlerImpl::FindSkeleton(int instanceID)
{
    for (int i = 0; i < mSkeletonCount; ++i) {
        if (mSkeletonTable[i].instanceID == instanceID) {
            return &mSkeletonTable[i];
        }
    }
    return nullptr;
}

// 0x004213c0 (PDB: 0x004203e0)
void CinematicHandlerImpl::ReadPreamble()
{
    ReadInt32();
    ReadInt32();
    mHeaderSize = ReadInt32();
}

// 0x00421080 (PDB: 0x004200a0)
float CinematicHandlerImpl::GetWeightedChannelValue(unsigned int channel)
{
    const FloatChannel& ch = mFloatChannelTable[channel];
    return (1.0f - mInterFrameWeight) * ch.oldValue + mInterFrameWeight * ch.newValue;
}

float CinematicHandlerImpl::GetChannelValue(unsigned int channel)
{
    return GetWeightedChannelValue(channel);
}

float CinematicHandlerImpl::GetOldChannelValue(unsigned int channel)
{
    return mFloatChannelTable[channel].oldValue;
}

float CinematicHandlerImpl::GetNewChannelValue(unsigned int channel)
{
    return mFloatChannelTable[channel].newValue;
}

// 0x00421500 (PDB: 0x00420520)
float CinematicHandlerImpl::GetWeightedChannelAngle(unsigned int channel)
{
    float a = mFloatChannelTable[channel].oldValue;
    float b = mFloatChannelTable[channel].newValue;
    if (a - b > kPi) {
        b += kTwoPi;
    } else if (b - a > kPi) {
        a += kTwoPi;
    }

    const float blended = (1.0f - mInterFrameWeight) * a + mInterFrameWeight * b;
    const float turns = blended * kInvTwoPi;
    return (turns - std::floor(turns)) * kTwoPi;
}

float CinematicHandlerImpl::GetChannelAngle(unsigned int channel)
{
    return GetWeightedChannelAngle(channel);
}

// 0x00421430 (PDB: 0x00420450)
void CinematicHandlerImpl::BuildMatrixFromChannels(cdc::Matrix* pDest, unsigned int baseChannel)
{
    const FloatChannel* ch = &mFloatChannelTable[baseChannel];
    const cdc::Vector3 scaleVec = cdc::Vector3::Make(ch[0].oldValue, ch[1].oldValue, ch[2].oldValue, 1.0f);
    cdc::Euler rotEuler;
    rotEuler.x = ch[3].oldValue;
    rotEuler.y = ch[4].oldValue;
    rotEuler.z = ch[5].oldValue;
    rotEuler.w = 1.0f;

    pDest->Build(rotEuler);
    pDest->Scale(scaleVec);
    pDest->col3.x = ch[6].oldValue;
    pDest->col3.y = ch[7].oldValue;
    pDest->col3.z = ch[8].oldValue;
}

// 0x00421a40 (PDB: 0x00420ab0)
void CinematicHandlerImpl::BuildWeightedMatrixFromChannels(cdc::Matrix* pDest, unsigned int baseChannel)
{
    const float w = mInterFrameWeight;
    const float iw = 1.0f - w;
    const FloatChannel* ch = &mFloatChannelTable[baseChannel];

    const cdc::Vector3 scaleVec = cdc::Vector3::Make(
        iw * ch[0].oldValue + w * ch[0].newValue,
        iw * ch[1].oldValue + w * ch[1].newValue,
        iw * ch[2].oldValue + w * ch[2].newValue,
        1.0f);

    cdc::Euler rotEuler;
    rotEuler.x = GetWeightedChannelAngle(baseChannel + 3);
    rotEuler.y = GetWeightedChannelAngle(baseChannel + 4);
    rotEuler.z = GetWeightedChannelAngle(baseChannel + 5);
    rotEuler.w = 1.0f;

    pDest->Build(rotEuler);
    pDest->Scale(scaleVec);
    pDest->col3.x = iw * ch[6].oldValue + w * ch[6].newValue;
    pDest->col3.y = iw * ch[7].oldValue + w * ch[7].newValue;
    pDest->col3.z = iw * ch[8].oldValue + w * ch[8].newValue;
}

// 0x00421590 (PDB: 0x004205b0)
int CinematicHandlerImpl::GetStreamingUnitIDFromPoint(const cdc::Vector3& point)
{
    PCollideInfo info = {};
    info.startPoint = point;
    info.endPoint = point;
    info.endPoint.z -= 65536.0f;
    info.collideType = 0x201;

    float bestZ = 1.0e9f;
    Level* bestLevel = nullptr;

    MULTIBODY_LegacyLineProbe(3, &info, nullptr);
    if (info.prim != nullptr) {
        TerrainGroup* tg = info.terrainGroup;
        bestZ = info.endPoint.z;
        bestLevel = (tg != nullptr) ? tg->level : nullptr;
    }

    SignalResults results[16] = {};
    const cdc::Vector3 probeEnd = cdc::Vector3::Make(point.x, point.y, point.z - 65536.0f, point.w);
    const int count = COLLIDE_Signals(results, point, probeEnd);
    for (int i = 0; i < count; ++i) {
        if (SIGNAL_IsStreamSignal(results[i].signal) != 0) {
            const float hitZ = point.z + (probeEnd.z - point.z) * results[i].lambda;
            if (hitZ >= bestZ) {
                bestZ = hitZ;
                bestLevel = results[i].level;
            }
        }
    }

    if (bestLevel != nullptr) {
        return bestLevel->streamUnitID;
    }
    return 0;
}

// 0x00421750 (PDB: 0x00420770)
void CinematicHandlerImpl::ProcessSubtitle(const char* pSubtitle)
{
    const char* cur = pSubtitle;
    while (std::isspace(static_cast<unsigned char>(*cur))) {
        ++cur;
    }

    while (*cur != '\0') {
        const int langCode = std::atoi(cur);
        while (*cur != '\0' && *cur != '\r') {
            ++cur;
        }
        if (*cur != '\0') {
            ++cur;
        }

        char lineBuf[256];
        int len = 0;
        while (*cur != '\0' && *cur != '\r' && len < 255) {
            lineBuf[len++] = *cur++;
        }
        if (len >= 255) {
            while (*cur != '\0' && *cur != '\r') {
                ++cur;
            }
        }
        lineBuf[len] = '\0';

        bool addSubtitle = false;
        bool rememberDialogue = false;
        const uint8_t subMode = mMultiplexStream->mSubtitleMode;
        const int16_t subLang = GlobalSave->subtitleLanguage;

        if (subMode == CinematicHandlerHost::SM_NEVER) {
            if (subLang < 0) {
                rememberDialogue = (langCode == GlobalSave->language);
            }
        } else if (langCode == subLang ||
                   (subLang == -1 && langCode == GlobalSave->language &&
                    subMode == CinematicHandlerHost::SM_ALWAYS)) {
            addSubtitle = true;
            rememberDialogue = true;
        } else if (subLang < 0) {
            rememberDialogue = (langCode == GlobalSave->language);
        }

        char* tok = std::strtok(lineBuf, "\n");
        while ((addSubtitle || rememberDialogue) && tok != nullptr) {
            if (addSubtitle) {
                const char* text = tok;
                for (int i = 0; tok[i] != '\0' && tok[i + 1] != '\0' && tok[i + 2] != '\0'; ++i) {
                    if (tok[i] == ':' && tok[i + 1] == ' ') {
                        text = tok + i + 2;
                        break;
                    }
                }
                Subtitle_Add(text, 90);
            }
            if (rememberDialogue) {
                SAVE_RememberDialogue(tok);
            }
            tok = std::strtok(nullptr, "\n");
        }

        while (std::isspace(static_cast<unsigned char>(*cur))) {
            ++cur;
        }
    }
}

// 0x00422ee0 (PDB: 0x00421f50)
void CinematicHandlerImpl::ReadHeader()
{
    char headerTag[64];
    mFloatChannelCount = 0;
    ReadRawData(headerTag, sizeof(headerTag));

    mMainUnitID = ReadInt32();
    mAnchorCount = ReadInt32();
    if (mAnchorCount != 0) {
        mAnchorTable = new Anchor[mAnchorCount];
        for (int i = 0; i < mAnchorCount; ++i) {
            mAnchorTable[i].areaID = ReadUInt32();
            mAnchorTable[i].markerID = ReadUInt32();
            mAnchorTable[i].channel = ReadInt32();
            mFloatChannelCount += 9;
        }
    }

    mSkeletonCount = ReadInt32();
    if (mSkeletonCount != 0) {
        mSkeletonTable = new Skeleton[mSkeletonCount];
        for (int i = 0; i < mSkeletonCount; ++i) {
            Skeleton& skel = mSkeletonTable[i];
            skel.position = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            skel.endPosition = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
            skel.endOrientation.SetZero();

            skel.instanceID = ReadInt32();
            const int fileBoneCount = ReadInt32();
            skel.boneCount = fileBoneCount;
            skel.channel = ReadInt32();

            skel.boneDefault = new cdc::Matrix[fileBoneCount];
            skel.currentCloth = -1;
            skel.syncCloth = -1;
            skel.clothWaitingForAnimation = true;

            for (int b = 0; b < fileBoneCount; ++b) {
                cdc::Matrix mat;
                ReadMatrix(&mat);
                mat.col3 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 1.0f);
                cdc::OrthonormalInverse3x4(&skel.boneDefault[b], mat);
            }

            mFloatChannelCount += skel.boneCount * 10 + 2;
            skel.destroyWhenDone = false;
            skel.savedNoCollide = false;
            skel.instance = nullptr;

            if (skel.instanceID == -1 && gameTrackerX.playerInstance != nullptr) {
                Instance* playerInst = static_cast<Instance*>(gameTrackerX.playerInstance);
                const int modelSegs = playerInst->animComponent->mModel->numSegments;
                skel.boneCount = (modelSegs < fileBoneCount) ? modelSegs : fileBoneCount;
            }
            skel.finalUnitID = 0;
        }
    }

    mCameraCount = ReadInt32();
    for (int i = 0; i < mCameraCount; ++i) {
        mCameraChannel[i] = ReadInt32();
        mFloatChannelCount += 11;
    }

    mTriggerUnitID = ReadInt32();
    mTriggerCount = ReadInt32();
    if (mTriggerCount != 0) {
        mTriggerTable = new Trigger[mTriggerCount];
        for (int i = 0; i < mTriggerCount; ++i) {
            mTriggerTable[i].triggerID = ReadInt32();
            mTriggerTable[i].channel = ReadInt32();
            ++mFloatChannelCount;
        }
    }

    ReadInt32();

    if (mFloatChannelCount > 0) {
        mFloatChannelTable = new FloatChannel[mFloatChannelCount];
        std::memset(mFloatChannelTable, 0, static_cast<size_t>(mFloatChannelCount) * sizeof(FloatChannel));
    }

    if (mEERingBufferPlayOffset < mHeaderSize) {
        for (int i = 0; i < mSkeletonCount; ++i) {
            Skeleton& skel = mSkeletonTable[i];
            const float px = ReadFloat32();
            const float py = ReadFloat32();
            const float pz = ReadFloat32();
            skel.endPosition = cdc::Vector3::Make(px, py, pz, 0.0f);

            skel.endOrientation.x = ReadFloat32();
            skel.endOrientation.y = ReadFloat32();
            skel.endOrientation.z = ReadFloat32();
            skel.endOrientation.w = 0.0f;

            skel.finalUnitID = ReadUInt32();
        }
    }
}

// 0x00422c50 (PDB: 0x00421cc0)
void CinematicHandlerImpl::TakeControl()
{
    for (int i = 0; i < mSkeletonCount; ++i) {
        Skeleton& skel = mSkeletonTable[i];
        Instance* inst = INSTANCE_Find(skel.instanceID);
        if (inst == nullptr) {
            Intro* intro = INSTANCE_FindIntro(mMainUnitID, skel.instanceID);
            SAVE_SetDeadDeadBit(skel.instanceID, false);
            inst = INSTANCE_IntroduceInstance(intro, static_cast<short>(mMainUnitID), false);
            INSTANCE_Post(inst, 0x4000e, 1);
            skel.destroyWhenDone = true;
        }
        skel.instance = inst;

        if ((inst->iflags2 & 0x1) != 0) {
            skel.savedNoCollide = ((inst->iflags >> 18) & 1) != 0;
            inst->iflags |= 0x40000;
        } else {
            skel.savedNoCollide = ((inst->iflags2 >> 29) & 1) != 0;
            inst->iflags2 |= 0x20000000;
            if (inst->characterProxy != nullptr) {
                inst->characterProxy->DisableCollision();
            }
            if ((INSTANCE_Query(inst, 1) & 0x200) != 0) {
                INSTANCE_Post(inst, 0x4004a, 1);
            }
        }

        skel.clothIndices.size = 0;
        for (int c = 0; c < inst->clothCount; ++c) {
            if ((inst->clothList[c].flags & 1) != 0) {
                skel.clothIndices.push_back(c);
            }
            CLOTH_TurnOffCloth(&inst->clothList[c], 0);
            inst->iflags3 &= ~1u;
        }

        inst->iflags |= 0x200000;
        if (inst->body != nullptr) {
            inst->body->Disable();
        }

        skel.position = inst->position;
        skel.savedRootMatrix = inst->rootMatrix;
        skel.savedStreamingUnitID = inst->currentStreamUnitID;

        if (inst == gameTrackerX.playerInstance) {
            if (gPlayer->footLockControllerLeft != nullptr) {
                gPlayer->footLockControllerLeft->DeactivateWithoutInterp();
            }
            if (gPlayer->footLockControllerRight != nullptr) {
                gPlayer->footLockControllerRight->DeactivateWithoutInterp();
            }
            g_useSecondaryIK = false;
        }
    }

    mIsPlayerHidden = false;
    if (mCameraCount != 0 && m_cameraControl) {
        CAMERA_SetMode(&theCamera, 11);
    }
}

// 0x00422880 (PDB: 0x004218f0)
void CinematicHandlerImpl::ReleaseControl()
{
    FX_EndFXInstanceEffects(nullptr, 0x8000);
    FX_KillCinematicParticles();

    for (int i = mSkeletonCount - 1; i >= 0; --i) {
        Skeleton& skel = mSkeletonTable[i];
        Instance* inst = INSTANCE_Find(skel.instanceID);
        if (inst == nullptr) {
            continue;
        }

        if (m_restorePositions) {
            inst->rootMatrix = static_cast<signed char>(skel.savedRootMatrix);
            if (inst == gameTrackerX.playerInstance) {
                INSTANCE_SetPositionPlayerFindGround(inst, skel.position);
            } else {
                STREAM_SetInstancePosition(inst, skel.position);
            }
            INSTANCE_SetCurrentStreamUnitID(inst, skel.savedStreamingUnitID);
        } else if (!skel.endPosition.IsZero3()) {
            cdc::Vector3 targetPos = skel.endPosition;
            for (int a = 0; a < mAnchorCount; ++a) {
                if (mAnchorTable[a].areaID == skel.finalUnitID) {
                    Intro* intro = INSTANCE_FindIntro(
                        static_cast<int>(mAnchorTable[a].areaID),
                        static_cast<int>(mAnchorTable[a].markerID));
                    if (intro != nullptr) {
                        targetPos += intro->position;
                    }
                    break;
                }
            }
            if (inst == gameTrackerX.playerInstance) {
                INSTANCE_SetPositionPlayerFindGround(inst, targetPos);
            } else {
                STREAM_SetInstancePosition(inst, targetPos);
            }
            inst->rotation = skel.endOrientation;
        } else {
            inst->position.x = 0.0f;
            inst->position.y = 0.0f;
        }

        if (skel.currentCloth >= 0) {
            CLOTH_TurnOffCloth(&inst->clothList[skel.currentCloth], 0);
            inst->iflags3 &= ~1u;
            skel.currentCloth = -1;
        }

        for (uint32_t k = 0; k < skel.clothIndices.size; ++k) {
            CLOTH_TurnOnCloth(&inst->clothList[skel.clothIndices[k]]);
            inst->iflags3 |= 1u;
        }

        if (skel.savedNoCollide) {
            inst->iflags2 |= 0x20000000;
        } else {
            inst->iflags2 &= ~0x20000000;
        }

        if (inst->characterProxy != nullptr) {
            inst->characterProxy->EnableCollision();
        }
        if ((INSTANCE_Query(inst, 1) & 0x200) != 0) {
            INSTANCE_Post(inst, 0x4004a, 0);
        }

        inst->iflags &= ~0x200000;
        inst->iflags2 |= static_cast<int>(0x80000000u);
        if (inst->body != nullptr) {
            inst->body->Enable();
            MULTIBODY_UpdateBodyFromInstance(inst->body, inst);
        }

        if (skel.destroyWhenDone) {
            inst->iflags |= 0x20;
        }

        if (inst == gameTrackerX.playerInstance) {
            auto* charState = static_cast<CharacterState*>(inst->extraData);
            PurgeMessageQueue(&charState->playerState.Event, 0);
            PurgeMessageQueue(&charState->playerState.Defer, 0);
        }
    }

    if (mIsPlayerHidden) {
        Instance* player = static_cast<Instance*>(gameTrackerX.playerInstance);
        if ((player->iflags2 & 0x2) == 0) {
            player->iflags &= ~0x800;
        }
        for (Instance* child = player->LinkChild; child != nullptr; child = child->LinkSibling) {
            SetNoDrawRecursive(child);
        }
        mIsPlayerHidden = false;
    }

    if (mCameraCount != 0) {
        theCamera.cutFlag = 1;
        theCamera.nextCam.crossfade = 0;
        if (m_cameraControl) {
            const int rotZ = static_cast<int>(theCamera.core.Rotation.z * 651.8986206054688f);
            CAMERA_RestoreMode(&theCamera);
            if (!m_restorePositions) {
                CAMERA_Adjust_rotation(&theCamera, rotZ);
            }
        }
    }

    SetSyncToCinematic(false);
    CDCCine_CallTrigger(mMainUnitID, m_endTriggerID);
}

// 0x00421d90 (PDB: 0x00420e00)
bool CinematicHandlerImpl::DirectInstance(Instance* inst)
{
    if (mFirstFrame || !mIsRunning || (inst->iflags & 0x200000) == 0) {
        return false;
    }

    Skeleton* skel = FindSkeleton(inst->introUniqueID);
    if (skel == nullptr) {
        return false;
    }

    bool cut = false;
    if (mCameraCount != 0) {
        cut = (static_cast<int>(mFloatChannelTable[mCurrentCameraChannel + 10].oldValue) & 1) != 0;
    }

    AnimProcessor* animProc = inst->animComponent->mAnimProcessor;
    const int boneCount = skel->boneCount;
    cdc::Matrix worldMats[256];

    if (boneCount > 0) {
        int chanOff = 0;
        for (int b = 0; b < boneCount; ++b) {
            cdc::Matrix localMat;
            if (cut) {
                BuildMatrixFromChannels(&localMat, static_cast<unsigned int>(skel->channel + chanOff + 2));
            } else {
                BuildWeightedMatrixFromChannels(&localMat, static_cast<unsigned int>(skel->channel + chanOff + 2));
            }

            const int parent = animProc->mModelData->segmentList[b].parent;
            const int boneFlags = static_cast<int>(mFloatChannelTable[skel->channel + chanOff + 11].oldValue);

            if (parent < 0) {
                cdc::Mul4x4(&worldMats[b], mCinematicToUnitTransform, localMat);
            } else if ((boneFlags & 2) != 0) {
                cdc::Mul4x4(&worldMats[b], worldMats[0], localMat);
            } else {
                if ((boneFlags & 1) != 0) {
                    const cdc::Vector3 savedTrans = ToVec3(localMat.col3);
                    const int parentBase = skel->channel + parent * 10 + 2;
                    cdc::Vector3 invParentScale;
                    if (cut) {
                        invParentScale = cdc::Vector3::Make(
                            1.0f / mFloatChannelTable[parentBase + 0].oldValue,
                            1.0f / mFloatChannelTable[parentBase + 1].oldValue,
                            1.0f / mFloatChannelTable[parentBase + 2].oldValue,
                            1.0f);
                    } else {
                        invParentScale = cdc::Vector3::Make(
                            1.0f / GetWeightedChannelValue(static_cast<unsigned int>(parentBase + 0)),
                            1.0f / GetWeightedChannelValue(static_cast<unsigned int>(parentBase + 1)),
                            1.0f / GetWeightedChannelValue(static_cast<unsigned int>(parentBase + 2)),
                            1.0f);
                    }
                    localMat.Scale(invParentScale);
                    localMat.col3 = savedTrans;
                }
                cdc::Mul4x4(&worldMats[b], worldMats[parent], localMat);
            }

            const cdc::Vector3 savedPos = ToVec3(worldMats[b].col3);
            cdc::Mul4x4(&inst->matrix[b], worldMats[b], skel->boneDefault[b]);
            inst->matrix[b].col3.x = savedPos.x;
            inst->matrix[b].col3.y = savedPos.y;
            inst->matrix[b].col3.z = savedPos.z;

            chanOff += 10;
        }
    }

    Model* instModel = inst->animComponent->mModel;
    for (int b = boneCount; b < instModel->numSegments; ++b) {
        const int parent = animProc->mModelData->segmentList[b].parent;
        const Segment& seg = instModel->segmentList[b];
        const cdc::Vector3 pivot = cdc::Vector3::Make(seg.pivot.x, seg.pivot.y, seg.pivot.z, 1.0f);
        const cdc::Vector3 worldPivot = cdc::Mul3x4(inst->matrix[parent], pivot);
        inst->matrix[b].col0 = inst->matrix[parent].col0;
        inst->matrix[b].col1 = inst->matrix[parent].col1;
        inst->matrix[b].col2 = inst->matrix[parent].col2;
        inst->matrix[b].col3.x = worldPivot.x;
        inst->matrix[b].col3.y = worldPivot.y;
        inst->matrix[b].col3.z = worldPivot.z;
    }

    int rootBone = static_cast<int>(mFloatChannelTable[skel->channel + 1].oldValue);
    if (rootBone < 0 || rootBone >= skel->boneCount) {
        rootBone = 0;
    }
    inst->rootMatrix = static_cast<signed char>(rootBone);

    if ((static_cast<int>(mFloatChannelTable[skel->channel + 11].oldValue) & 4) != 0 && mCameraUnitId != 0) {
        INSTANCE_SetCurrentStreamUnitID(inst, mCameraUnitId);
    }

    inst->position = ToVec3(inst->matrix[0].col3);
    auto* rootMatrixOrigin = reinterpret_cast<float*>(inst->matrix) - 4;
    rootMatrixOrigin[0] = inst->position.x;
    rootMatrixOrigin[1] = inst->position.y;
    rootMatrixOrigin[2] = inst->position.z;

    inst->reflectFlag = 0;
    if ((inst->object->oflags & 0x8000000) != 0) {
        const cdc::Vector3 pelvisPos = ToVec3(inst->matrix[1].col3);
        PCollideInfo info = {};
        info.startPoint = pelvisPos;
        info.endPoint = pelvisPos;
        info.endPoint.z -= 640.0f;
        info.collideType = 0x201;

        MULTIBODY_LegacyLineProbe(3, &info, nullptr);
        if (info.type == 3) {
            inst->iflags |= 0x8000000;
            inst->shadowPosition = info.endPoint;
            IndexedFace* hitFace = static_cast<IndexedFace*>(info.prim);
            inst->cachedFace = hitFace;
            inst->face = hitFace;
            inst->cachedFaceTerrainGroup = info.terrainGroup;
            if ((hitFace->clientFlags & 1) != 0) {
                inst->position = info.endPoint;
                inst->reflectFlag = 1;
                return true;
            }
        } else {
            inst->cachedFace = nullptr;
            inst->face = nullptr;
            inst->cachedFaceTerrainGroup = nullptr;
        }
    }

    return true;
}

// 0x00422420 (PDB: 0x00421490)
bool CinematicHandlerImpl::DirectCamera(Camera* camera)
{
    if (mCameraCount == 0) {
        return false;
    }

    int camIdx = 0;
    for (; camIdx < mCameraCount; ++camIdx) {
        if ((static_cast<int>(mFloatChannelTable[mCameraChannel[camIdx] + 10].oldValue) & 4) != 0) {
            break;
        }
    }
    if (camIdx >= mCameraCount) {
        camIdx = 0;
    }

    const int camChan = mCameraChannel[camIdx];
    mCurrentCameraChannel = camChan;

    const int camFlags = static_cast<int>(mFloatChannelTable[camChan + 10].oldValue);
    const bool cut = (camFlags & 1) != 0;
    const bool updateUnit = (camFlags & 8) != 0;

    cdc::Matrix camMat;
    if (cut) {
        BuildMatrixFromChannels(&camMat, static_cast<unsigned int>(camChan));
    } else {
        BuildWeightedMatrixFromChannels(&camMat, static_cast<unsigned int>(camChan));
    }

    cdc::Euler xRot;
    xRot.x = -kHalfPi;
    xRot.y = 0.0f;
    xRot.z = 0.0f;
    xRot.w = 1.0f;
    cdc::Matrix rotMat;
    rotMat.Identity();
    rotMat.Build_XYZOrder(xRot);

    cdc::Matrix rotatedCamMat;
    cdc::Mul4x4(&rotatedCamMat, camMat, rotMat);

    cdc::Matrix worldCamMat;
    cdc::Mul4x4(&worldCamMat, mCinematicToUnitTransform, rotatedCamMat);

    _G2EulerAngles_Type euler = {};
    G2EulerAngles_FromMatrixf(&euler, &worldCamMat, 0);

    camera->core.Rotation.x = euler.x;
    camera->core.Rotation.y = euler.y;
    camera->core.Rotation.z = euler.z;
    camera->core.Rotation.w = 1.0f;
    camera->lagZ = euler.z;

    camera->core.position = cdc::Vector3::Make(
        worldCamMat.col3.x,
        worldCamMat.col3.y,
        worldCamMat.col3.z,
        1.0f);

    const FloatChannel* ch = &mFloatChannelTable[camChan];
    bool hasNeg = false;
    if (cut) {
        if (!(ch[0].oldValue >= 0.0f) || !(ch[1].oldValue >= 0.0f) || !(ch[2].oldValue >= 0.0f)) {
            hasNeg = true;
        }
    } else {
        if (!(ch[0].oldValue >= 0.0f) || !(ch[1].oldValue >= 0.0f) || !(ch[2].oldValue >= 0.0f) ||
            !(ch[0].newValue >= 0.0f) || !(ch[1].newValue >= 0.0f) || !(ch[2].newValue >= 0.0f)) {
            hasNeg = true;
        }
    }

    if (mIsCinematicToUnitTransformIdentity && !hasNeg) {
        if (cut) {
            camera->core.Rotation.x = ch[3].oldValue - kHalfPi;
            camera->core.Rotation.y = ch[4].oldValue;
            camera->core.Rotation.z = ch[5].oldValue;
        } else {
            camera->core.Rotation.x = GetWeightedChannelAngle(static_cast<unsigned int>(camChan + 3)) - kHalfPi;
            camera->core.Rotation.y = GetWeightedChannelAngle(static_cast<unsigned int>(camChan + 4));
            camera->core.Rotation.z = GetWeightedChannelAngle(static_cast<unsigned int>(camChan + 5));
        }
    }

    if (cut) {
        mFov = mFloatChannelTable[camChan + 9].oldValue;
    } else {
        mFov = (1.0f - mInterFrameWeight) * mFloatChannelTable[camChan + 9].oldValue +
               mInterFrameWeight * mFloatChannelTable[camChan + 9].newValue;
    }

    const float t = mFov * 0.5f;
    const float t2 = t * t;
    const float t3 = t2 * t;
    const float t5 = t3 * t2;
    const float t7 = t5 * t2;
    const float t9 = t7 * t2;
    const float tanHalfFov =
        t + t3 * 0.3333333432674408f + t5 * 0.13333334028720856f +
        t7 * 0.05396825447678566f + t9 * 0.021869488060474396f;

    const float projDist = 256.0f / tanHalfFov;
    camera->core.projDistance = projDist;
    CAMERA_SetProjDistance(&camera->core, projDist);

    if (updateUnit) {
        const int unitID = GetStreamingUnitIDFromPoint(camera->core.position);
        if (unitID != 0) {
            mCameraUnitId = unitID;
        }
    }

    CAMERA_UpdateZoomGameValue(camera->core.projDistance, 150.0f);
    return true;
}

// 0x00423790 (PDB: 0x00422800)
void CinematicHandlerImpl::NextFrame()
{
    if (gameTrackerX.gameMode == 6 ||
        (gameTrackerX.gameMode == 10 && mMultiplexStream->HasCinematic())) {
        return;
    }

    if (CDCCinePaused()) {
        const int curMediaFrame = static_cast<int>(mMultiplexStream->GetMediaTime());
        if (curMediaFrame < mFrame - 1 && m_postHeaderOffset != 0) {
            mEERingBufferPlayOffset = m_postHeaderOffset;
            mFrame = 0;
            std::memset(mFloatChannelTable, 0, static_cast<size_t>(mFloatChannelCount) * sizeof(FloatChannel));
        }
    }

    if (!mHeaderValid) {
        if (mHeaderSize == 0) {
            if (m_pBufferPointer == nullptr && GetUsedSpaceLowerLimit() < 12) {
                return;
            }
            ReadPreamble();
        }

        if (m_pBufferPointer == nullptr) {
            int avail = mEERingBufferWriteOffsetLowerLimit - mEERingBufferPlayOffset;
            if (avail < 0) {
                avail += mEERingBufferSize;
            }
            if (avail < mHeaderSize) {
                return;
            }
        }

        ReadHeader();
        mHeaderValid = true;
        m_postHeaderOffset = mEERingBufferPlayOffset;
    }

    if (mFrame == -1 || !mIsRunning) {
        return;
    }

    const float mediaTime = mMultiplexStream->GetMediaTime();
    int targetFrame = static_cast<int>(mediaTime);
    mInterFrameWeight = mediaTime - static_cast<float>(targetFrame);

    if (s_noCinematicInterp != 0 || (gameTrackerX.debugFlags4 & 0x4) != 0) {
        targetFrame = mFrame;
        mInterFrameWeight = 0.0f;
    }

    while (mFrame <= targetFrame) {
        if (m_pBufferPointer == nullptr) {
            int avail = mEERingBufferWriteOffsetLowerLimit - mEERingBufferPlayOffset;
            if (avail < 0) {
                avail += mEERingBufferSize;
            }
            if (avail < 4) {
                mInterFrameWeight = 1.0f;
                break;
            }
            const int frameBytes = PeekInt32();
            if (avail < frameBytes + 4) {
                break;
            }
        }

        ReadInt32();
        mFrame = ReadInt32();
        if (mFrame == -1) {
            return;
        }

        for (int i = 0; i < mFloatChannelCount; ++i) {
            FloatChannel& ch = mFloatChannelTable[i];
            float nextVal = 0.0f;
            if (ch.runLength == 0) {
                const unsigned int hdr = ReadUInt32();
                ch.runType = hdr & 0xf0000000u;
                ch.runLength = hdr & 0x0fffffffu;
                nextVal = ReadFloat32();
            } else if (ch.runType == 0) {
                nextVal = ch.newValue;
            } else {
                nextVal = ReadFloat32();
            }
            --ch.runLength;
            ch.oldValue = ch.newValue;
            ch.newValue = nextVal;
        }

        const int subLen = ReadInt32();
        if (subLen != 0) {
            const int copyLen = (subLen > 1023) ? 1023 : subLen;
            ReadRawData(s_subtitleScratch, copyLen);
            if (copyLen == 1023) {
                mEERingBufferPlayOffset = (mEERingBufferPlayOffset + (subLen - 1023)) & mEERingBufferMask;
                Subtitle_Add("bad subtitle data", 90);
            } else {
                s_subtitleScratch[copyLen] = '\0';
                ProcessSubtitle(s_subtitleScratch);
            }
        }

        if (mFirstFrame) {
            if (mAnchorCount != 0) {
                if (!ReadyToPlay()) {
                    return;
                }
                TakeControl();
            }
            mFirstFrame = false;
        }

        for (int i = 0; i < mTriggerCount; ++i) {
            const FloatChannel& tc = mFloatChannelTable[mTriggerTable[i].channel];
            if (tc.newValue > 0.0f && (mFrame == 0 || tc.oldValue <= 0.0f)) {
                EVENT_CallTrigger(mTriggerUnitID, mTriggerTable[i].triggerID);
            }
        }

        bool cameraCut = false;
        if (mCameraCount != 0) {
            cameraCut = (static_cast<int>(mFloatChannelTable[mCurrentCameraChannel + 10].oldValue) & 1) != 0;
        }
        if (cameraCut) {
            for (int i = 0; i < mSkeletonCount; ++i) {
                mSkeletonTable[i].syncCloth = mFrame + 1;
            }
        }

        BufferAlign(16);
    }

    if (mFirstFrame) {
        return;
    }

    if (mAnchorCount > 0) {
        const Instance* playerInst = static_cast<const Instance*>(gameTrackerX.playerInstance);
        const unsigned int playerUnitID = static_cast<unsigned int>(playerInst->currentStreamUnitID);
        int anchorIdx = 0;
        for (; anchorIdx < mAnchorCount; ++anchorIdx) {
            if (mAnchorTable[anchorIdx].areaID == playerUnitID) {
                break;
            }
        }

        if (anchorIdx < mAnchorCount) {
            const Anchor& anc = mAnchorTable[anchorIdx];
            cdc::Matrix anchorMat;
            BuildWeightedMatrixFromChannels(&anchorMat, static_cast<unsigned int>(anc.channel));

            cdc::Matrix invAnchorMat;
            cdc::OrthonormalInverse3x4(&invAnchorMat, anchorMat);

            Intro* intro = INSTANCE_FindIntro(
                static_cast<int>(anc.areaID),
                static_cast<int>(anc.markerID));
            cdc::Matrix introMat;
            introMat.Build_XYZOrder(intro->rotation);
            introMat.SetTrans(intro->position);

            cdc::Mul4x4(&mCinematicToUnitTransform, introMat, invAnchorMat);

            if (GetWeightedChannelAngle(static_cast<unsigned int>(anc.channel + 3)) == 0.0f &&
                GetWeightedChannelAngle(static_cast<unsigned int>(anc.channel + 4)) == 0.0f &&
                GetWeightedChannelAngle(static_cast<unsigned int>(anc.channel + 5)) == 0.0f) {
                mIsCinematicToUnitTransformIdentity = true;
            } else {
                mIsCinematicToUnitTransformIdentity = false;
            }
        } else {
            mCinematicToUnitTransform.Identity();
        }
    }

    for (int i = 0; i < mSkeletonCount; ++i) {
        Skeleton& skel = mSkeletonTable[i];
        Instance* inst = skel.instance;
        if (inst == nullptr) {
            continue;
        }

        const int cineCloth = static_cast<int>(mFloatChannelTable[skel.channel].oldValue);
        if (skel.clothWaitingForAnimation && cineCloth != skel.currentCloth) {
            if (skel.currentCloth >= 0 && skel.currentCloth < inst->clothCount) {
                CLOTH_TurnOffCloth(&inst->clothList[skel.currentCloth], 0);
                inst->iflags3 &= ~1u;
            }
            if (cineCloth >= 0 && cineCloth < inst->clothCount) {
                CLOTH_TurnOnCloth(&inst->clothList[cineCloth]);
                inst->iflags3 |= 1u;
                skel.currentCloth = cineCloth;
            } else if (cineCloth == -1) {
                skel.clothWaitingForAnimation = true;
                skel.currentCloth = -1;
            }
        } else {
            skel.clothWaitingForAnimation = false;
        }

        if (skel.syncCloth > 0 && skel.syncCloth <= mFrame && skel.currentCloth >= 0) {
            CLOTH_TurnOffCloth(&inst->clothList[skel.currentCloth], 0);
            CLOTH_TurnOnCloth(&inst->clothList[skel.currentCloth]);
            inst->iflags3 |= 1u;
            CLOTH_RelaxAllCloth(inst, 30);
            skel.syncCloth = -1;
        }
    }

    if ((gameTrackerX.debugFlags4 & 0x10) != 0) {
        float savedOffX = 0.0f;
        float savedOffY = 0.0f;
        float savedScaleX = 0.0f;
        float savedScaleY = 0.0f;
        float savedCurX = 0.0f;
        float savedCurY = 0.0f;

        Font_GetCursorOffset(&savedOffX, &savedOffY);
        Font_SetCursorOffset(0.0f, 396.0f);
        Font_GetScale(&savedScaleX, &savedScaleY);
        Font_GetCursor(&savedCurX, &savedCurY);
        Font_SetCursor(0.0f, 0.0f);
        Font_SetScale(2.0f, 2.0f);

        char frameStr[64];
        std::sprintf(frameStr, "%5d", mFrame);
        FONT_PrintCentered(g_mainFont, frameStr, 0.0f, false);

        const int totalSecs = mFrame / 30;
        const int mins = totalSecs / 60;
        const int secs = totalSecs % 60;
        const int subFrames = mFrame % 30;

        Font_SetCursor(375.0f, 0.0f);
        FONT_Print("%02d:%02d.%02d", mins, secs, subFrames);

        Font_SetCursor(savedCurX, savedCurY);
        Font_SetCursorOffset(savedOffX, savedOffY);
        Font_SetScale(savedScaleX, savedScaleY);
    }
}
