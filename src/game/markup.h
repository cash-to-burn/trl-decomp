#ifndef GAME_MARKUP_H
#define GAME_MARKUP_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/List.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct Level;
struct SAPBox;
struct SweepAndPrune;

// PDB: MUD_FLAGS (TI: 0x62fd)
enum MUD_FLAGS : int32_t {
    MUD_FLAG_NONE            = 0,
    MUD_FLAG_POLYLINE        = 1 << 0,
    MUD_FLAG_INSTANCE        = 1 << 1,
    MUD_FLAG_WRAPS           = 1 << 2,
    MUD_FLAG_ROPE            = 1 << 19, // 0x00080000
    MUD_FLAG_WATER           = 1 << 20, // 0x00100000
    MUD_FLAG_CLOSEJUMPTARGET = 1 << 21, // 0x00200000
    MUD_FLAG_LADDER          = 1 << 22, // 0x00400000
    MUD_FLAG_RAILSLIDE       = 1 << 23, // 0x00800000
    MUD_FLAG_ZIPLINE         = 1 << 24, // 0x01000000
    MUD_FLAG_HORIZPOLE       = 1 << 25, // 0x02000000
    MUD_FLAG_VERTPOLE        = 1 << 26, // 0x04000000
    MUD_FLAG_WALLVERTPOLE    = 1 << 27, // 0x08000000
    MUD_FLAG_ENEMYDROPDOWN   = 1 << 28, // 0x10000000
    MUD_FLAG_JUMPLANDING     = 1 << 29, // 0x20000000
    MUD_FLAG_LEDGEGRAB       = 1 << 30, // 0x40000000
    MUD_FLAG_DISABLED        = static_cast<int32_t>(0x80000000u),
    MUD_FLAG_ALL_TYPES       = static_cast<int32_t>(0xfff80000u),
    MUD_FLAG_ALL             = -1,
};

// Size: 0x10 bytes (TI: 0x59ca)
// Followed inline at +0x10 by cdc::Vector3 point[numPoints].
struct alignas(16) PolyLine {
    /* 0x00 */ int numPoints;
    /* 0x04 */ uint32_t pad04[3];

    cdc::Vector3* Points()
    {
        return reinterpret_cast<cdc::Vector3*>(this + 1);
    }

    const cdc::Vector3* Points() const
    {
        return reinterpret_cast<const cdc::Vector3*>(this + 1);
    }
};
static_assert(sizeof(PolyLine) == 0x10, "PolyLine size mismatch");

// Size: 0x30 bytes (TI: 0x5a9d)
struct MarkUp {
    /* 0x000 */ int32_t OverrideMovementCamera;
    /* 0x004 */ int32_t DTPCameraDataID;
    /* 0x008 */ int32_t DTPMarkupDataID;
    /* 0x00c */ uint32_t flags;
    /* 0x010 */ int16_t introID;
    /* 0x012 */ int16_t markupID;
    /* 0x014 */ float pos[3];
    /* 0x020 */ int16_t bbox[6];
    /* 0x02c */ PolyLine* polyLine;
};
static_assert(sizeof(MarkUp) == 0x30, "MarkUp size mismatch");
static_assert(offsetof(MarkUp, bbox) == 0x20, "MarkUp::bbox offset mismatch");
static_assert(offsetof(MarkUp, polyLine) == 0x2c, "MarkUp::polyLine offset mismatch");

// Size: 0x40 bytes (TI: 0x6880)
// Note: PDB lists `uint32_t debugColor` at +0x30 before `nSegments` (+0x34) and `associateRef` (+0x38).
// In retail trl.exe `debugColor` is compiled out, placing `nSegments` at +0x30 and `associateRef` at +0x34
// while keeping total size 0x40 due to 16-byte alignment from `velocity`.
struct alignas(16) MarkUpBox : public NodeType {
    /* 0x008 */ SAPBox* sapbox;
    /* 0x00c */ BaseInstance* instance;
    /* 0x010 */ cdc::Vector3 velocity;
    /* 0x020 */ MarkUp* markup;
    /* 0x024 */ uint32_t flags;
    /* 0x028 */ float attach_delay;
    /* 0x02c */ float attach_frames;
    /* 0x030 */ int nSegments;
    /* 0x034 */ void** associateRef;
    /* 0x038 */ uint32_t pad038[2];

    // 0x0045daf0 (PDB: 0x0045f280 / ?IsDynamic@MarkUpBox@@QBE_NXZ)
    bool IsDynamic() const;

    // 0x0045e110 (PDB: 0x0045f8b0 / ?IsEnabled@MarkUpBox@@QBE_NXZ)
    bool IsEnabled() const;

    // 0x0045f030 (PDB: 0x004607e0 / ?GetSegmentPos@MarkUpBox@@QBE?AVVector3@cdc@@H@Z)
    cdc::Vector3 GetSegmentPos(int pointIdx) const;

    // 0x0045f0c0 (PDB: 0x00460870 / ?GetSegmentExtents@MarkUpBox@@QBE_NHAAVVector3@cdc@@0@Z)
    bool GetSegmentExtents(int segIdx, cdc::Vector3& outStart, cdc::Vector3& outEnd) const;

    // 0x0045f240 (PDB: 0x004609f0 / ?GetFacingNormal@MarkUpBox@@QBE?AVVector3@cdc@@XZ)
    cdc::Vector3 GetFacingNormal() const;
};
static_assert(sizeof(MarkUpBox) == 0x40, "MarkUpBox size mismatch");

// Size: 0x0c bytes (TI: 0x8e40)
struct MarkupDTPCam {
    enum PrimaryTriggerType {
        Never                       = 0,
        OnAttached                  = 1,
        OnAnyAirTargeted            = 2,
        OnJumpTargeted              = 3,
        OnFallTargeted              = 4,
        OnUnTargetedAirDetach       = 5,
        OnUnTargetedJumpDetach      = 6,
        OnUnTargetedFallDetach      = 7,
        OnDisabled                  = 8,
        OnGroundDetachAbove         = 9,
        OnGroundDetachBelow         = 10,
        OnAttachedOrAnyAirTargeted  = 11,
    };

    enum SecondaryTriggerType {
        Always        = 0,
        OnLedgeCCTurn = 1,
        OnLedgeCVTurn = 2,
        OnTopEnd      = 1,
        OnBottomEnd   = 2,
        OnSwing       = 3,
        OnFastTrav    = 4,
        OnIdle        = 5,
    };

    /* 0x000 */ int32_t DTPCameraDataID;
    /* 0x004 */ int16_t startSegIdx;
    /* 0x006 */ int16_t endSegIdx;
    /* 0x008 */ int8_t startSegOffset;
    /* 0x009 */ int8_t endSegOffset;
    /* 0x00a */ uint16_t flags;
};
static_assert(sizeof(MarkupDTPCam) == 0x0c, "MarkupDTPCam size mismatch");

// Size: 0x08 bytes (TI: 0x8cc9)
// Followed inline at +0x08 by MarkupDTPCam aCamera[nCameras].
struct MarkupDTPData {
    /* 0x000 */ float aimLag;
    /* 0x004 */ uint32_t nCameras;

    MarkupDTPCam* Cameras()
    {
        return reinterpret_cast<MarkupDTPCam*>(this + 1);
    }

    const MarkupDTPCam* Cameras() const
    {
        return reinterpret_cast<const MarkupDTPCam*>(this + 1);
    }
};
static_assert(sizeof(MarkupDTPData) == 0x08, "MarkupDTPData size mismatch");

// Size: 0x10 bytes (TI: 0x8c76)
struct PlayerMarkupCamInfo {
    /* 0x000 */ MarkUpBox* mub;
    /* 0x004 */ MarkupDTPCam* mkpCam;
    /* 0x008 */ int DTPCameraDataID;
    /* 0x00c */ int OverrideMovementCamera;
};
static_assert(sizeof(PlayerMarkupCamInfo) == 0x10, "PlayerMarkupCamInfo size mismatch");

// Size: 0x18 bytes (TI: 0x75df)
struct GroundAttachTuneData {
    /* 0x00 */ float approachAngle;
    /* 0x04 */ float attachRadius;
    /* 0x08 */ float attachZLimit;
    /* 0x0c */ float influenceRadius;
    /* 0x10 */ int16_t attachDelayMaximum;
    /* 0x12 */ int16_t attachDelayMinimum;
    /* 0x14 */ int16_t attachDelayRampTime;
    /* 0x16 */ uint16_t flags;
};
static_assert(sizeof(GroundAttachTuneData) == 0x18, "GroundAttachTuneData size mismatch");

// Size: 0x10 bytes (TI: 0x75e6)
struct AirAttachTuneData {
    /* 0x00 */ float blendMaxUpwardVel;
    /* 0x04 */ float blendMaxDownwardVel;
    /* 0x08 */ float blendMaxSideVel;
    /* 0x0c */ float zeroVelBlend;
};
static_assert(sizeof(AirAttachTuneData) == 0x10, "AirAttachTuneData size mismatch");

// Size: 0x10 bytes (TI: 0x7619)
struct JumpTargetingTuneData {
    /* 0x00 */ float minTargetXYRadius;
    /* 0x04 */ float maxTargetDist;
    /* 0x08 */ float maxTargetHeightOffset;
    /* 0x0c */ uint16_t flags;
    /* 0x0e */ uint16_t pad0e;
};
static_assert(sizeof(JumpTargetingTuneData) == 0x10, "JumpTargetingTuneData size mismatch");

// Size: 0x08 bytes (TI: 0x75db)
struct MultipleOutcomeTuneData {
    /* 0x00 */ int16_t minLowOutcome;
    /* 0x02 */ int16_t minMedOutcome;
    /* 0x04 */ int16_t minHighOutcome;
    /* 0x06 */ int16_t maxOutcome;
};
static_assert(sizeof(MultipleOutcomeTuneData) == 0x08, "MultipleOutcomeTuneData size mismatch");

// Size: 0x08 bytes (TI: 0x76a9)
struct ExtentsTuneData {
    /* 0x00 */ uint16_t distFromStart;
    /* 0x02 */ uint16_t distFromEnd;
    /* 0x04 */ uint16_t distFromConcaveTurn;
    /* 0x06 */ uint16_t distFromConvexTurn;
};
static_assert(sizeof(ExtentsTuneData) == 0x08, "ExtentsTuneData size mismatch");

// Size: 0x48 bytes (TI: 0x76fb)
struct PlayerMarkupTuneData {
    /* 0x00 */ GroundAttachTuneData groundAttach;
    /* 0x18 */ AirAttachTuneData airAttach;
    /* 0x28 */ JumpTargetingTuneData jumpTargeting;
    /* 0x38 */ MultipleOutcomeTuneData multipleOutcomes;
    /* 0x40 */ ExtentsTuneData extents;
};
static_assert(sizeof(PlayerMarkupTuneData) == 0x48, "PlayerMarkupTuneData size mismatch");

// Size: 0x0c bytes (TI: 0x6d50)
struct GlobalMarkupTuneData {
    /* 0x00 */ float targetLoZRadius;
    /* 0x04 */ float targetHiZRadius;
    /* 0x08 */ float maxTargetXYRadius;
};
static_assert(sizeof(GlobalMarkupTuneData) == 0x0c, "GlobalMarkupTuneData size mismatch");

// Size: 0x6c bytes (TI: 0x6d73)
struct GlobalMarkupTuneDataTable {
    /* 0x00 */ GlobalMarkupTuneData WallVPole;
    /* 0x0c */ GlobalMarkupTuneData VPole;
    /* 0x18 */ GlobalMarkupTuneData Rope;
    /* 0x24 */ GlobalMarkupTuneData Ladder;
    /* 0x30 */ GlobalMarkupTuneData HPole;
    /* 0x3c */ GlobalMarkupTuneData Zipline;
    /* 0x48 */ GlobalMarkupTuneData Ledge;
    /* 0x54 */ GlobalMarkupTuneData Water;
    /* 0x60 */ GlobalMarkupTuneData JumpLanding;
};
static_assert(sizeof(GlobalMarkupTuneDataTable) == 0x6c, "GlobalMarkupTuneDataTable size mismatch");

// Size: 0x2c bytes (TI: 0x6392)
class MarkupManager {
protected:
    /* 0x00 */ SweepAndPrune* m_sap;
    /* 0x04 */ NodeType m_freeBoxList;
    /* 0x0c */ NodeType m_dynamicBoxList;
    /* 0x14 */ NodeType m_staticBoxList;
    /* 0x1c */ int m_maxBoxes;
    /* 0x20 */ MarkUpBox* m_boxPool;
    /* 0x24 */ int m_maxPairs;
    /* 0x28 */ MarkUpBox** m_mudd;

    // 0x0045db10 (PDB: 0x0045f2a0 / ??0MarkupManager@@IAE@II@Z)
    MarkupManager(unsigned int maxBoxes, unsigned int maxPairs);

    // 0x0045dc10 (PDB: 0x0045f3a0 / ?FreeMarkUpBox@MarkupManager@@IAEXPAVMarkUpBox@@@Z)
    void FreeMarkUpBox(MarkUpBox* box);

    // 0x0045de40 (PDB: 0x0045f5e0 / ?RemoveMarkup@MarkupManager@@IAEXPAUMarkUp@@HPAUBaseInstance@@@Z)
    void RemoveMarkup(MarkUp* markupList, int count, BaseInstance* instance);

    // 0x0045e1c0 (PDB: 0x0045f960 / ?CreateSAPBox@MarkupManager@@IAEXPAVMarkUpBox@@@Z)
    void CreateSAPBox(MarkUpBox* box);

    // 0x0045e7b0 (PDB: 0x0045ff50 / ?MoveSAPBox@MarkupManager@@IAEXPAVMarkUpBox@@@Z)
    void MoveSAPBox(MarkUpBox* box);

    // 0x0045ed80 (PDB: 0x00460520 / ?AddMarkup@MarkupManager@@IAEXPAUMarkUp@@HIPAUBaseInstance@@@Z)
    void AddMarkup(MarkUp* markupList, int count, unsigned int mask, BaseInstance* instance);

public:
    // 0x0045e180 (PDB: 0x0045f920 / ?Create@MarkupManager@@SAPAV1@II@Z)
    static MarkupManager* Create(unsigned int maxBoxes, unsigned int maxPairs);

    SweepAndPrune* GetSAP() const { return m_sap; }

    // 0x0045dbe0 (PDB: 0x0045f370 / ?Relocate@MarkupManager@@QAEXABVVector3@cdc@@@Z)
    void Relocate(const cdc::Vector3& offset);

    // 0x0045dbf0 (PDB: 0x0045f380 / ?GetMarkUpBoxById@MarkupManager@@QAEPAVMarkUpBox@@H@Z)
    MarkUpBox* GetMarkUpBoxById(int id);

    // 0x0045dc60 (PDB: 0x0045f400 / ?CreateBox@MarkupManager@@QAEPAXABVVector3@cdc@@0@Z)
    void* CreateBox(const cdc::Vector3& pos, const cdc::Vector3& halfExtents);

    // 0x0045dd00 (PDB: 0x0045f4a0 / ?MoveBox@MarkupManager@@QAE_NPAXABVVector3@cdc@@1@Z)
    bool MoveBox(void* handle, const cdc::Vector3& pos, const cdc::Vector3& halfExtents);

    // 0x0045dd70 (PDB: 0x0045f510 / ?AssociateInstance@MarkupManager@@QAEXPAUInstance@@PAPAX@Z)
    void AssociateInstance(Instance* instance, void** ref);

    // 0x0045de10 (PDB: 0x0045f5b0 / ?DisAssociateInstance@MarkupManager@@QAEXPAUInstance@@PAX@Z)
    void DisAssociateInstance(Instance* instance, void* handle);

    // 0x0045deb0 (PDB: 0x0045f650 / ?RemoveLevelMarkup@MarkupManager@@QAEXPBULevel@@@Z)
    void RemoveLevelMarkup(const Level* level);

    // 0x0045df10 (PDB: 0x0045f6b0 / ?RemoveInstanceMarkup@MarkupManager@@QAEXPAUBaseInstance@@@Z)
    void RemoveInstanceMarkup(BaseInstance* instance);

    // 0x0045df40 (PDB: 0x0045f6e0 / ?GetMarkUp@MarkupManager@@QBEPBUMarkUp@@PAX@Z)
    const MarkUp* GetMarkUp(void* handle) const;

    // 0x0045df50 (PDB: 0x0045f6f0 / ?FindMarkUp@MarkupManager@@QBEPAVMarkUpBox@@HH@Z)
    MarkUpBox* FindMarkUp(int markupID, int introUniqueID) const;

    // 0x0045f4d0 (PDB: 0x00460c80 / ?FindMarkUp@MarkupManager@@QBEPAVMarkUpBox@@IHABVVector3@cdc@@M@Z)
    MarkUpBox* FindMarkUp(unsigned int flags, int introUniqueID, const cdc::Vector3& pos, float maxDist) const;

    // 0x0045eed0 (PDB: 0x00460670 / ?AddLevelMarkup@MarkupManager@@QAEXPBULevel@@I@Z)
    void AddLevelMarkup(const Level* level, unsigned int mask);

    // 0x0045eef0 (PDB: 0x00460690 / ?AddInstanceMarkup@MarkupManager@@QAEXPAUBaseInstance@@I@Z)
    void AddInstanceMarkup(BaseInstance* instance, unsigned int mask);

    // 0x0045ef30 (PDB: 0x004606d0 / ?UpdateInstanceMarkup@MarkupManager@@QAEXPAUBaseInstance@@@Z)
    void UpdateInstanceMarkup(BaseInstance* instance);

    // 0x0045ef60 (PDB: 0x00460700 / ?GetMarkUpDetected@MarkupManager@@QAEPAPAVMarkUpBox@@PAXAAHII@Z)
    MarkUpBox** GetMarkUpDetected(void* boxHandle, int& outCount, unsigned int excludeMask, unsigned int includeMask);
};
static_assert(sizeof(MarkupManager) == 0x2c, "MarkupManager size mismatch");

// Globals
extern MarkupManager* gMarkUpDetector;    // 0x01117484 (PDB: 0x0111a634)
extern void* gPlayerMovementMarkUpID;     // 0x01117488 (PDB: 0x0111a638)
extern void* gPlayerWaterMarkUpID;        // 0x0111748c (PDB: 0x0111a63c)

// 0x0045dfa0 (PDB: 0x0045f740 / ?GetPlayerMarkupTuneData@@YAPBUPlayerMarkupTuneData@@I@Z)
const PlayerMarkupTuneData* GetPlayerMarkupTuneData(unsigned int flags);

// 0x0045e040 (PDB: 0x0045f7e0 / ?GetGlobalMarkupTuneData@@YAPBUGlobalMarkupTuneData@@I@Z)
const GlobalMarkupTuneData* GetGlobalMarkupTuneData(unsigned int flags);

// 0x0045e0f0 (PDB: 0x0045f890 / ?MARKUP_Find@@YAPAVMarkUpBox@@HH@Z)
MarkUpBox* MARKUP_Find(int markupID, int introUniqueID);

// PDB: 0x004702f0 / ?MARKUP_FindDebug@@YAXHH@Z (no-op in release)
void MARKUP_FindDebug(int markupID, int introUniqueID);

// 0x0045e160 (PDB: 0x0045f900 / ?MARKUP_GetDTPData@@YAPAUMarkupDTPData@@PAUMarkUp@@@Z)
MarkupDTPData* MARKUP_GetDTPData(MarkUp* markup);

// 0x0045f320 (PDB: 0x00460ad0 / ?MARKUP_IsOrientationValid@@YA_NPBVMarkUpBox@@H@Z)
bool MARKUP_IsOrientationValid(const MarkUpBox* box, int segIdx);

#endif // GAME_MARKUP_H
