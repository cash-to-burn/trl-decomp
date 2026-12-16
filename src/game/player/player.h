#ifndef GAME_PLAYER_PLAYER_H
#define GAME_PLAYER_PLAYER_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/instance.h"
#include "game/gameloop.h"
#include "game/Objects/vehicleobj.h"
#include "game/state.h"
#include "game/player/markup.h"
#include "game/player/playerforcemanager.h"
#include <cstddef>
#include <cstdint>

// Forward declarations
struct AnimBlend;
struct TuneData;
struct Idle;
struct __AttackItem;
struct FatalityInterface;
struct InterpoBlend;
struct InterpoBlendAnim;
struct NoHitBoneFXSegments;
struct TargetingInfo;
struct LayeredSound;
struct ProxyShape;
struct AnimFragmentTable;
struct TargetingSearch;
struct ControlMode;
struct GeneralAlphaTable;
struct Body;
struct Geometry;
struct SAnim;
struct MarkUpBox;
struct SMeleeMove;
struct CCombatReticle;
struct SenseTarget;
class RNodeController;
class FootLockController;
class HandLockController;
struct PlayerData;
struct EdgeDeflectionRule;

// Size: 0x06 bytes (TI: 0x75dd)
struct AnimFrameRange {
    /* 0x00 */ uint16_t animBlendID;
    /* 0x02 */ uint16_t startFrame;
    /* 0x04 */ uint16_t endFrame;
};
static_assert(sizeof(AnimFrameRange) == 0x06, "AnimFrameRange size mismatch");

// PDB: DPadZone (TI: 0x66e2)
enum DPadZone {
    DPZ_UNKNOWN_DPAD_ZONE = 0,
    DPZ_U                 = 1,
    DPZ_D                 = 2,
    DPZ_L                 = 3,
    DPZ_R                 = 4,
    DPZ_NUM_DPAD_ZONES    = 5,
};

// Size: 0x50 bytes (TI: 0x6653)
struct alignas(16) ControlMode {
    /* 0x00 */ cdc::Vector3 up;
    /* 0x10 */ cdc::Vector3 right;
    /* 0x20 */ cdc::Vector3 upWorldOffset;
    /* 0x30 */ cdc::Vector3 rightWorldOffset;
    /* 0x40 */ char modeType;
    /* 0x41 */ char isUpCharacterBased;
    /* 0x42 */ char isRightCharacterBased;
    /* 0x43 */ uint8_t pad43[0x0d];
};
static_assert(sizeof(ControlMode) == 0x50, "ControlMode size mismatch");

// Size: 0x120 bytes (TI: 0x6701)
class alignas(16) FilteredInput {
public:
    // Size: 0x28 bytes (TI: 0x6704)
    struct Stick {
        /* 0x00 */ float x;
        /* 0x04 */ float y;
        /* 0x08 */ float zDir;
        /* 0x0c */ float stickZDir;
        /* 0x10 */ float zDelta;
        /* 0x14 */ float mag;
        /* 0x18 */ float vel;
        /* 0x1c */ float camLockZ;
        /* 0x20 */ GeneralAlphaTable* pAxisFilter[2];
    };

    /* 0x000 */ Stick m_stick;
    /* 0x028 */ uint8_t pad028[0x08];
    /* 0x030 */ ControlMode m_currentMode;
    /* 0x080 */ FilteredInput* m_prev;
    /* 0x084 */ FilteredInput* m_next;
    /* 0x088 */ unsigned int m_stickID;
    /* 0x08c */ unsigned int m_flags;
    /* 0x090 */ DPadZone m_zone;
    /* 0x094 */ float m_dir;
    /* 0x098 */ uint8_t pad098[0x08];
    /* 0x0a0 */ cdc::Vector3 m_screenUp;
    /* 0x0b0 */ cdc::Vector3 m_screenRight;
    /* 0x0c0 */ cdc::Vector3 m_worldRight;
    /* 0x0d0 */ cdc::Vector3 m_worldForward;
    /* 0x0e0 */ cdc::Vector3 m_worldUp;
    /* 0x0f0 */ cdc::Vector3 m_worldPos;
    /* 0x100 */ float m_unlockAngle[6];
    /* 0x118 */ int m_unlockAngleIdx;
    /* 0x11c */ float m_upAngle;

    bool IsStandardGround() const;             // 0x00564940 (PDB: 0x00566c10)
    float GetZDir();                           // 0x00564950 (PDB: 0x00566c20)
    void SetFacing(float angle, bool force);   // 0x005796b0 (PDB: 0x0057bbe0)
    void Update(float x, float y);             // 0x0058a120 (PDB: 0x0058c7b0)
};
static_assert(sizeof(FilteredInput::Stick) == 0x28, "FilteredInput::Stick size mismatch");
static_assert(sizeof(FilteredInput) == 0x120, "FilteredInput size mismatch");
static_assert(offsetof(FilteredInput, m_currentMode) == 0x30, "FilteredInput::m_currentMode offset mismatch");
static_assert(offsetof(FilteredInput, m_screenUp) == 0xa0, "FilteredInput::m_screenUp offset mismatch");
static_assert(offsetof(FilteredInput, m_screenRight) == 0xb0, "FilteredInput::m_screenRight offset mismatch");

// PDB: FootSupportEnum (TI: 0x66d3)
enum FootSupportEnum {
    kFootSupportNone  = 0,
    kFootSupportLeft  = 1,
    kFootSupportRight = 2,
    kFootSupportCount = 3,
};

// PDB: GroundDetachMode (TI: 0x66c6)
enum GroundDetachMode {
    GDM_NONE  = 0,
    GDM_ABOVE = 1,
    GDM_BELOW = 2,
};

// PDB: DetachOutcome (TI: 0x66c8)
enum DetachOutcome {
    DetachOutcomeGood   = 0,
    DetachOutcomeBad    = 1,
    NUM_DETACH_OUTCOMES = 2,
};

// PDB: HangType (TI: 0x650f)
enum HangType {
    HANG_BRACED = 0,
    HANG_DANGLE = 1,
    HANG_NONE   = 2,
};

// PDB: PullupSurface (TI: 0x6512)
enum PullupSurface {
    PULLUP_EDGE   = 0,
    PULLUP_STAND  = 1,
    PULLUP_NARROW = 2,
    PULLUP_BEAM   = 3,
    PULLUP_CROUCH = 4,
    PULLUP_NONE   = 5,
};

// PDB: ANIM_DIR (TI: 0x62ee)
enum ANIM_DIR {
    DIR_NONE  = 0,
    DIR_FORW  = 1,
    DIR_BACK  = 2,
    DIR_LEFT  = 2,
    DIR_RIGHT = 1,
    DIR_UP    = 2,
    DIR_DOWN  = 1,
};

// Size: 0x18 bytes (TI: 0x64d6)
struct BasePlayerState : public StateObj {
    /* 0x14 */ PlayerData* mPlayer;
};

// Size: 0x38 bytes (TI: 0x6516)
struct TopLevelPlayerState : public BasePlayerState {
    /* 0x18 */ float mDropButtonCacheTime;
    /* 0x1c */ float mJumpButtonCacheTime;
    /* 0x20 */ float mMomentumButtonCacheTime;
    /* 0x24 */ float mTurnButtonCacheTime;
    /* 0x28 */ ANIM_DIR mAnimDir;
    /* 0x2c */ HangType mHangType;
    /* 0x30 */ PullupSurface mPullupSurface;
    /* 0x34 */ bool mUseFlairMove;
    /* 0x35 */ bool mPullingUp;
    /* 0x36 */ uint8_t pad36[2];
};

// Size: 0x38 bytes (TI: 0x8839)
struct HorizPoleState : public TopLevelPlayerState {
    // 0x0056b550 (PDB: 0x0056d890 / ?IsParallel@HorizPoleState@@SA_NXZ)
    static bool IsParallel();
};

// Size: 0x08 bytes (TI: 0x6b45)
struct FastTraversal {
    /* 0x00 */ int mChannel;
    /* 0x04 */ unsigned int mFlags;

    // 0x00563fa0 (PDB: 0x00566270 / ?IsDoingFastTraversal@FastTraversal@@QAE_NXZ)
    bool IsDoingFastTraversal();
};

// Size: 0x38 bytes (56 bytes, TI: 0x6521)
struct CharacterState {
    /* 0x000 */ Instance* instance;
    /* 0x004 */ State playerState;
};

// Size: 0x0c bytes (12 bytes, TI: 0x657d)
struct HealthSystem {
    /* 0x000 */ float hitPoints;
    /* 0x004 */ float maxHitPoints;
    /* 0x008 */ float damageFrequency;
};

// Size: 0x14 bytes (20 bytes, TI: 0x6322)
struct SplashSystem {
    /* 0x000 */ void* splashHandler;
    /* 0x004 */ void* invSplashHandler;
    /* 0x008 */ unsigned char MaxXYDist;
    /* 0x009 */ unsigned char pad09;
    /* 0x00a */ unsigned char MaxZDist;
    /* 0x00b */ unsigned char pad0b;
    /* 0x00c */ unsigned char yCone;
    /* 0x00d */ unsigned char pad0d;
    /* 0x00e */ unsigned char zCone;
    /* 0x00f */ unsigned char pad0f;
    /* 0x010 */ int numSplash;
};

// Size: 0x10 bytes (16 bytes, TI: 0x631a)
struct AlgoSystem {
    /* 0x000 */ float horizoffset;
    /* 0x004 */ float vertoffset;
    /* 0x008 */ float maxuprot;
    /* 0x00c */ float maxdownrot;
};

// Size: 0x30 bytes (48 bytes, TI: 0x63d6)
struct PlayerHoldInfo {
    /* 0x000 */ Instance* mainInstance;
    /* 0x004 */ BaseInstance* bodyInstance;
    /* 0x008 */ Body* body;
    /* 0x00c */ Geometry* geom;
    /* 0x010 */ cdc::Vector3 bodyGrabPoint;
    /* 0x020 */ cdc::Vector3 bodyGrabNormal;
};

// Size: 0x28 bytes (40 bytes, TI: 0x7785)
struct GeneralAttributes {
    /* 0x000 */ float height;
    /* 0x004 */ float crouchHeight;
    /* 0x008 */ float ankleUpperOffset;
    /* 0x00c */ float ankleLowerOffset;
    /* 0x010 */ float ankleLength;
    /* 0x014 */ float mass;
    /* 0x018 */ float leftFootLockHipLimitMin;
    /* 0x01c */ float leftFootLockHipLimitMax;
    /* 0x020 */ float rightFootLockHipLimitMin;
    /* 0x024 */ float rightFootLockHipLimitMax;
};

// Size: 0x24 bytes (36 bytes, TI: 0x75f5)
struct AnimFragmentTable {
    /* 0x00 */ float junk2;
    /* 0x04 */ int16_t shortCompress;
    /* 0x06 */ int16_t compress;
    /* 0x08 */ int16_t longCompress;
    /* 0x0a */ int16_t extend;
    /* 0x0c */ int16_t flail;
    /* 0x0e */ int16_t absorb;
    /* 0x10 */ int16_t absorbAndTrip;
    /* 0x12 */ int16_t step;
    /* 0x14 */ int16_t longLeftStep;
    /* 0x16 */ int16_t longRightStep;
    /* 0x18 */ int16_t shortLeftStep;
    /* 0x1a */ int16_t shortRightStep;
    /* 0x1c */ int16_t slide;
    /* 0x1e */ int16_t slopeJump2;
    /* 0x20 */ int16_t slopeBackJump2;
    /* 0x22 */ uint16_t pad22;
};
static_assert(sizeof(AnimFragmentTable) == 0x24, "AnimFragmentTable size mismatch");

// Size: 0xc68 bytes (3176 bytes, TI: 0x774e)
struct OldRazielData {
    /* 0x000 */ ControlMode* controlModeList;
    /* 0x004 */ float CntrlZoneHist;
    /* 0x008 */ float analogWalkSpeed;
    /* 0x00c */ float runSpeed;
    /* 0x010 */ float UpSlopeSpeed;
    /* 0x014 */ float DownSlopeSpeed;
    /* 0x018 */ float runAccel;
    /* 0x01c */ float runToWalkSpeed;
    /* 0x020 */ float walkToRunSpeed;
    /* 0x024 */ float startRunSpeed;
    /* 0x028 */ float walkRunTransFrames;
    /* 0x02c */ float autofaceSpeed;
    /* 0x030 */ float slideLandDecel;
    /* 0x034 */ Idle* idleList;
    /* 0x038 */ unsigned int idleListCount;
    /* 0x03c */ __AttackItem*** attackList;
    /* 0x040 */ void* animPatternList;
    /* 0x044 */ FatalityInterface*** grabList;
    /* 0x048 */ void* animList;
    /* 0x04c */ InterpoBlendAnim*** interpoBlendList;
    /* 0x050 */ unsigned int interpoBlendListCount;
    /* 0x054 */ int EarnedAbilities;
    /* 0x058 */ NoHitBoneFXSegments* noHitBoneFXSegmentsList;
    /* 0x05c */ short numNoHitBoneFXSegments;
    /* 0x05e */ short pad5e;
    /* 0x060 */ void* hudQuads;
    /* 0x064 */ short numHudQuads;
    /* 0x066 */ short pad66;
    /* 0x068 */ TargetingInfo* targetinginfo;
    /* 0x06c */ void* hudHealth;
    /* 0x070 */ void* hudWeapon;
    /* 0x074 */ float HealthInitial;
    /* 0x078 */ float LowHealth;
    /* 0x07c */ unsigned char HealthChunkRegenTime;
    /* 0x07d */ unsigned char pad7d;
    /* 0x07e */ signed char NumHealthChunks;
    /* 0x07f */ signed char bDebugDontDie;
    /* 0x080 */ float fDamageFallDist;
    /* 0x084 */ float fHalfHealthFallDist;
    /* 0x088 */ float fDeathFallDist;
    /* 0x08c */ float fSaveFallDamageMult;
    /* 0x090 */ int iSaveFallButtonWindow;
    /* 0x094 */ int dInvincibilityGracePeriod;
    /* 0x098 */ unsigned char dDamageHeavyThreshold;
    /* 0x099 */ unsigned char pad99;
    /* 0x09a */ unsigned char dDamageMediumThreshold;
    /* 0x09b */ unsigned char pad9b;
    /* 0x09c */ unsigned short uMinRespawnHealthpackCount;
    /* 0x09e */ unsigned short uPad16;
    /* 0x0a0 */ unsigned short uHideGear;
    /* 0x0a2 */ unsigned short uPad16b;
    /* 0x0a4 */ LayeredSound* soundRagdoll;
    /* 0x0a8 */ unsigned int uWaterSurfacingGaspSound;
    /* 0x0ac */ unsigned int uWaterSurfacingOkSound;
    /* 0x0b0 */ ProxyShape* SwimProxyParams;
    /* 0x0b4 */ ProxyShape* TreadProxyParams;
    /* 0x0b8 */ ProxyShape* ClimbOutProxyParams;
    /* 0x0bc */ float SwimPhysicsFallDamping;
    /* 0x0c0 */ float SwimPhysicsWaterFrequency;
    /* 0x0c4 */ float SwimPhysicsWaterAmplitude;
    /* 0x0c8 */ float SwimPhysicsUnderAcceleration;
    /* 0x0cc */ float SwimPhysicsUnderDeceleration;
    /* 0x0d0 */ float SwimPhysicsUnderKickVelocity;
    /* 0x0d4 */ float SwimPhysicsUnderKickAccel;
    /* 0x0d8 */ float SwimPhysicsUnderVelocity;
    /* 0x0dc */ float SwimPhysicsUnderKickDecel;
    /* 0x0e0 */ float SwimPhysicsBobUpVelocity;
    /* 0x0e4 */ float SwimPhysicsBobUpAcceleration;
    /* 0x0e8 */ float SwimPhysicsSurfVelocity;
    /* 0x0ec */ float SwimPhysicsSurfAccelerationIn;
    /* 0x0f0 */ float SwimPhysicsSurfAccelerationOut;
    /* 0x0f4 */ float SwimPhysicsSurfKickVelocity;
    /* 0x0f8 */ float SwimPhysicsSurfKickAccel;
    /* 0x0fc */ float SwimPhysicsSurfMinRotation;
    /* 0x100 */ float SwimPhysicsSurfMaxRotation;
    /* 0x104 */ float SwimPhysicsSurfKickDecel;
    /* 0x108 */ int16_t SwimTreadLevel;
    /* 0x10a */ int16_t SwimTreadThreshold;
    /* 0x10c */ int16_t WadeDepth;
    /* 0x10e */ int16_t SwimDepth;
    /* 0x110 */ int16_t TreadDepth;
    /* 0x112 */ int16_t DiveDepth;
    /* 0x114 */ int16_t ReturnToSurfaceDepth;
    /* 0x116 */ int16_t SwimTreadIdlePitch;
    /* 0x118 */ int16_t SwimStopFriction;
    /* 0x11a */ int16_t SwimPitchAccel;
    /* 0x11c */ int16_t SwimPitchRate;
    /* 0x11e */ int16_t SwimTurnRate;
    /* 0x120 */ int16_t SwimPitchAccelIdle;
    /* 0x122 */ int16_t SwimPitchRateIdle;
    /* 0x124 */ int16_t SwimTurnRateIdle;
    /* 0x126 */ int16_t SwimPitchAccelBoost;
    /* 0x128 */ int16_t SwimPitchRateBoost;
    /* 0x12a */ int16_t SwimTurnRateBoost;
    /* 0x12c */ int16_t SwimKickFrame;
    /* 0x12e */ int16_t SwimDivePitchRate;
    /* 0x130 */ int16_t SwimDiveDescentRate;
    /* 0x132 */ int16_t SwimSurfTurnRate;
    /* 0x134 */ int16_t SwimSurfTurnRateIdle;
    /* 0x136 */ int16_t SwimSurfTurnRateBoost;
    /* 0x138 */ int16_t SwimTurnBlendRate;
    /* 0x13a */ int16_t SwimPitchBlendRate;
    /* 0x13c */ int16_t BreathDuration;
    /* 0x13e */ int16_t BreathRefillTime;
    /* 0x140 */ int16_t DrowningDamage;
    /* 0x142 */ int16_t DrowningInterval;
    /* 0x144 */ float SurfaceSwimCurrentMult;
    /* 0x148 */ float SubmergedCurrentMult;
    /* 0x14c */ int16_t SwimMinimumPitchAngle;
    /* 0x14e */ int16_t SwimMaximumPitchAngle;
    /* 0x150 */ int16_t SwimNoStickPitchDownAngle;
    /* 0x152 */ int16_t SwimFullStickPitchDownAngle;
    /* 0x154 */ int16_t SwimNoStickPitchUpAngle;
    /* 0x156 */ int16_t SwimFullStickPitchUpAngle;
    /* 0x158 */ uint8_t pad_data158[0x1c4 - 0x158];
    /* 0x1c4 */ int RootSegment;
    /* 0x1c8 */ uint8_t pad_data1c8[0x25c - 0x1c8];
    /* 0x25c */ int16_t MovingTurnRate;
    /* 0x25e */ int16_t StandingTurnRate;
    /* 0x260 */ float PhysicsDropZAcceleration;
    /* 0x264 */ float PhysicsDropYAcceleration;
    /* 0x268 */ uint8_t pad_data268[0x4b0 - 0x268];
    /* 0x4b0 */ float InterpoBlendSlewAdjustRate;
    /* 0x4b4 */ float InterpoBlendSlewRadius;
    /* 0x4b8 */ float InterpoBlendSlewExaggeration;
    /* 0x4bc */ float SmoothRideDampingRatio;
    /* 0x4c0 */ float SmoothRideHertz;
    /* 0x4c4 */ int CostumeType;
    /* 0x4c8 */ struct {
        /* 0x00 */ float GroundAttachmentProbeAngle;
        /* 0x04 */ PlayerMarkupTuneData* Ledge;
        /* 0x08 */ PlayerMarkupTuneData* WallVPole;
        /* 0x0c */ PlayerMarkupTuneData* VPole;
        /* 0x10 */ PlayerMarkupTuneData* HPole;
        /* 0x14 */ PlayerMarkupTuneData* Ladder;
        /* 0x18 */ PlayerMarkupTuneData* Water;
        /* 0x1c */ PlayerMarkupTuneData* Rope;
        /* 0x20 */ PlayerMarkupTuneData* JumpLanding;
        /* 0x24 */ PlayerMarkupTuneData* Zipline;
    } PlayerMarkupTuneDataTable;
    /* 0x4f0 */ struct {
        /* 0x00 */ float ShallowEdgingAngle;
        /* 0x04 */ float SteepEdgingAngle;
        /* 0x08 */ float MaxPushDistPerFrame;
        /* 0x0c */ float EdgeBalanceTime;
        /* 0x10 */ float EdgeDropDownDistance;
        /* 0x14 */ float EdgeDropDownAngle;
        /* 0x18 */ float EdgeCheckDistance;
        /* 0x1c */ float EdgeMarginDistance;
        /* 0x20 */ float EdgeCheckBelowFloor;
        /* 0x24 */ int16_t EdgeRayCasts;
        /* 0x26 */ int16_t WallRayCasts;
        /* 0x28 */ float WallCheckDistance;
        /* 0x2c */ float WallMarginDistance;
        /* 0x30 */ float WallCheckHeightFromRNode;
        /* 0x34 */ float WallCheckHeightFromTNode;
        /* 0x38 */ int16_t WallHeightChecks;
        /* 0x3a */ uint16_t flags;
        /* 0x3c */ int NumRules;
        /* 0x40 */ EdgeDeflectionRule*** EDRuleList;
    } EdgeDeflection;
    /* 0x534 */ uint8_t pad_data534[0x554 - 0x534];
    /* 0x554 */ struct {
        /* 0x00 */ uint8_t pad00[0x5c];
        /* 0x5c */ float minLength; // PlayerProp + 0x5e0 (OldRazielData + 0x5b0)
        /* 0x60 */ uint8_t pad60[0x98 - 0x60];
    } Rope;
    /* 0x5ec */ uint8_t pad_data5ec[0x630 - 0x5ec];
    /* 0x630 */ struct {
        /* 0x00 */ uint8_t pad00[0x18];
        /* 0x18 */ float HPoleZDistance;
        /* 0x1c */ float HPoleMaxSwingingAttachAngle;
        /* 0x20 */ uint8_t pad20[0xa8 - 0x20];
    } HPole;
    /* 0x6d8 */ uint8_t pad_data6d8[0x724 - 0x6d8];
    /* 0x724 */ struct {
        /* 0x00 */ ProxyShape* ProxyParams;
        /* 0x04 */ float FastTraversalDistance;
        /* 0x08 */ int16_t JumpingAttachPattern;
        /* 0x0a */ int16_t AttachedPattern;
        /* 0x0c */ int16_t DropPattern;
        /* 0x0e */ int16_t TNodeToMarkupY;
        /* 0x10 */ int16_t TNodeToMarkupZ;
        /* 0x12 */ int16_t TNodeToHandY;
        /* 0x14 */ int16_t TNodeToHandZ;
        /* 0x16 */ int16_t OffTopProbeLength;
        /* 0x18 */ int16_t OffBottomProbeLength;
        /* 0x1a */ int16_t OffBottomProbeOffset;
        /* 0x1c */ int16_t ClimbTurnRate;
        /* 0x1e */ uint8_t pad1e[2];
    } VertPole;
    /* 0x744 */ uint8_t pad_data744[0x7b0 - 0x744];
    /* 0x7b0 */ float fAimAnchorOffset;
    /* 0x7b4 */ float vAimBoom[3];
    /* 0x7c0 */ float fAimPanHRate;
    /* 0x7c4 */ float fAimPanVRate;
    /* 0x7c8 */ float fAimMinPitch;
    /* 0x7cc */ float fAimMaxPitch;
    /* 0x7d0 */ float fAimInterpIn;
    /* 0x7d4 */ float fAimInterpCtrl1;
    /* 0x7d8 */ float fAimInterpCtrl2;
    /* 0x7dc */ float fAimProjDistFactor;
    /* 0x7e0 */ float fAimMinRange;
    /* 0x7e4 */ float fAimMaxRange;
    /* 0x7e8 */ float fAimSwingDelay;
    /* 0x7ec */ uint8_t uAimStick;
    /* 0x7ed */ uint8_t uAimProjInterpIn;
    /* 0x7ee */ uint8_t uAimPad[2];
    /* 0x7f0 */ float fAimAssistInnerRadius;
    /* 0x7f4 */ float fAimAssistOuterWidth;
    /* 0x7f8 */ float fAimAssistOuterHeight;
    /* 0x7fc */ float fAimAssistTimeSlowH;
    /* 0x800 */ float fAimAssistTimeSlowV;
    /* 0x804 */ uint8_t pad_data804[0x850 - 0x804];
    /* 0x850 */ struct {
        /* 0x00 */ unsigned int debugMechanicFlags;
        /* 0x04 */ short debugPullupSurfaceType;
        /* 0x06 */ unsigned char debugTestGunsPattern;
        /* 0x07 */ uint8_t pad07;
    } DebugData;
    /* 0x858 */ uint8_t pad_data858[0xbac - 0x858];
    /* 0xbac */ AnimFragmentTable animFragmentTable;
    /* 0xbd0 */ uint8_t pad_databd0[0xc68 - 0xbd0];
};

// Size: 0xc98 bytes (3224 bytes, TI: 0x7eab)
struct PlayerProp {
    /* 0x000 */ unsigned int playerVersion;
    /* 0x004 */ TuneData* tuneData;
    /* 0x008 */ GeneralAttributes general;
    /* 0x030 */ OldRazielData oldData;
};

// Size: 0x60 bytes (TI: 0x67a0)
struct EngagedInstance {
    /* 0x00 */ cdc::Vector3 relativePosition;
    /* 0x10 */ cdc::Vector3 engagementPoint;
    /* 0x20 */ cdc::Vector3 engagementNormal;
    /* 0x30 */ Instance* instance;
    /* 0x34 */ void* body;
    /* 0x38 */ void* geom;
    /* 0x3c */ int atom;
    /* 0x40 */ float distance;
    /* 0x44 */ float zdirection;
    /* 0x48 */ float xyDistance;
    /* 0x4c */ float zDelta;
    /* 0x50 */ float screenDistSq;
    /* 0x54 */ uint8_t pad54[0x0c];
};

// Size: 0x1000 bytes (4096 bytes, TI: 0x66db)
struct Player {
    /* 0x000 */ uint8_t smoothRideState[0x14]; // SmoothRideState (20 bytes)
    /* 0x014 */ int footPrint;
    /* 0x018 */ int frame;
    /* 0x01c */ int anim;
    /* 0x020 */ int vanim;
    /* 0x024 */ int Mode;
    /* 0x028 */ int jumpMode;
    /* 0x02c */ int jumpSuccess;
    /* 0x030 */ int jumpCombos;
    /* 0x034 */ bool mirrorMode;
    /* 0x035 */ bool CriticalSection;
    /* 0x036 */ uint8_t pad36[2];
    /* 0x038 */ unsigned int uInvState;
    /* 0x03c */ int RotationSegment;
    /* 0x040 */ cdc::Vector3 iVelocity;
    /* 0x050 */ cdc::Vector3 worldMomentum;
    /* 0x060 */ float worldMomentumFriction;
    /* 0x064 */ float Magnitude;
    /* 0x068 */ float ZDirection;
    /* 0x06c */ float Bearing;
    /* 0x070 */ float LastBearing;
    /* 0x074 */ int steeringMode;
    /* 0x078 */ float steeringVelocity;
    /* 0x07c */ float steeringAcceleration;
    /* 0x080 */ float steeringLockRotation;
    /* 0x084 */ float steeringDestRotation;
    /* 0x088 */ float movementMinRate;
    /* 0x08c */ float movementMaxRate;
    /* 0x090 */ float movementMinAnalog;
    /* 0x094 */ float movementMaxAnalog;
    /* 0x098 */ float movementMaxSpeed;
    /* 0x09c */ float gotHitTimer;
    /* 0x0a0 */ float fWeaponSwitchTimer;
    /* 0x0a4 */ float timeMultMultiplier;
    /* 0x0a8 */ uint8_t padA8[8];
    /* 0x0b0 */ cdc::Matrix spatialMatrix;
    /* 0x0f0 */ uint8_t sensoryDataPad0[0x10c]; // SensoryData (0x190 bytes total)
    /* 0x1fc */ EngagedInstance* engagedList;   // SensoryData::EngagedList
    /* 0x200 */ uint8_t sensoryDataPad200[0x80];
    /* 0x280 */ BaseInstance* attachedPlatform;
    /* 0x284 */ unsigned char dropOffHeight;
    /* 0x285 */ uint8_t pad285[3];
    /* 0x288 */ float fallZVelocity;
    /* 0x28c */ uint8_t leftLeg[0x68];          // LegIK (0x68 bytes)
    /* 0x2f4 */ uint8_t rightLeg[0x68];         // LegIK (0x68 bytes)
    /* 0x35c */ int smoothMode;
    /* 0x360 */ int lockSegment;
    /* 0x364 */ int collideRadius;
    /* 0x368 */ uint8_t pad368[8];
    /* 0x370 */ cdc::Vector3 rNodeTranslation;
    /* 0x380 */ cdc::Vector3 rNodeTransSlewing;
    /* 0x390 */ cdc::Vector3 rNodeTransLeaning;
    /* 0x3a0 */ float rNodeLeanAmount;
    /* 0x3a4 */ uint8_t invLists[60];           // SInvList[60]
    /* 0x3e0 */ signed char iCurItem;
    /* 0x3e1 */ signed char iCurWeapon;
    /* 0x3e2 */ signed char iCurGear;
    /* 0x3e3 */ signed char iLastGearSubType;
    /* 0x3e4 */ signed char iCurWeaponSubType;
    /* 0x3e5 */ signed char iNextWeapon;
    /* 0x3e6 */ signed char iCombatLockMode;
    /* 0x3e7 */ uint8_t pad3e7;
    /* 0x3e8 */ uint8_t invItems[88];           // SInvItem[88]
    /* 0x440 */ unsigned int uCombatFlags;
    /* 0x444 */ unsigned short uAmmoBank[9];
    /* 0x456 */ uint8_t pad456[10];
    /* 0x460 */ cdc::Vector3 alignOffset;
    /* 0x470 */ cdc::Vector3 alignStartPoint;
    /* 0x480 */ uint8_t forcedTarget[0x14];     // SenseTarget (0x14 bytes)
    /* 0x494 */ SenseTarget* pAimAssistTarget;
    /* 0x498 */ uint8_t pad498[8];
    /* 0x4a0 */ cdc::Euler vAimAssistOldRot;
    /* 0x4b0 */ cdc::Euler vAimAssistOldForce;
    /* 0x4c0 */ void* lockCameraTarget;
    /* 0x4c4 */ BaseInstance* pAccAimVictim;
    /* 0x4c8 */ float fAccAimDist;
    /* 0x4cc */ float fHolsterTimer;
    /* 0x4d0 */ float fAccAimSwingTimer;
    /* 0x4d4 */ float fLoseLockTimer;
    /* 0x4d8 */ uint8_t pad4d8[8];
    /* 0x4e0 */ float vCombatFlick[2];
    /* 0x4e8 */ uint8_t pad4e8[8];
    /* 0x4f0 */ cdc::Vector3 lastBulletHitPos;
    /* 0x500 */ SenseTarget* pPrevGrappleTarget;
    /* 0x504 */ float fGrappleBlingTimer;
    /* 0x508 */ Instance* pLastAttackingWeapon;
    /* 0x50c */ int eLastZoomMode;
    /* 0x510 */ uint8_t meleeData[0x20];        // SMeleeData (0x20 bytes)
    /* 0x530 */ SMeleeMove* pMeleeMove;
    /* 0x534 */ bool bTargetedCombatJump;
    /* 0x535 */ bool bMeleeOK;
    /* 0x536 */ uint8_t pad536[2];
    /* 0x538 */ CCombatReticle* pCombatReticle;
    /* 0x53c */ float fAATransitionTimer;
    /* 0x540 */ unsigned int uAATimeTracker;
    /* 0x544 */ uint8_t pad544[4];
    /* 0x548 */ unsigned int uHealEffect;
    /* 0x54c */ float fHealTimer;
    /* 0x550 */ cdc::Vector3 wallJumpNormal;
    /* 0x560 */ cdc::Vector3 slopeNormal;
    /* 0x570 */ cdc::Vector3 floorNormal;
    /* 0x580 */ float speed;
    /* 0x584 */ float speedscale;
    /* 0x588 */ float flatspeed;
    /* 0x58c */ float speedBlend;
    /* 0x590 */ float speedBlendInc;
    /* 0x594 */ float runTime;
    /* 0x598 */ BaseInstance* standingUpon;
    /* 0x59c */ BaseInstance* lastStandingUpon;
    /* 0x5a0 */ float HitPoints;
    /* 0x5a4 */ float DamageFrequency;
    /* 0x5a8 */ float invincibleTimer;
    /* 0x5ac */ int invincibleAttackType;
    /* 0x5b0 */ int Abilities;
    /* 0x5b4 */ float slipSlope;
    /* 0x5b8 */ uint8_t checkPoint[0x18];       // CheckPoint
    /* 0x5d0 */ float idleTime;
    /* 0x5d4 */ Idle* currentIdle;
    /* 0x5d8 */ Idle* lastIdle;
    /* 0x5dc */ float lastIdleTime;
    /* 0x5e0 */ float fallZ;
    /* 0x5e4 */ uint8_t pad5e4[12];
    /* 0x5f0 */ cdc::Vector3 attachedMovement;
    /* 0x600 */ int puzzleAnim;
    /* 0x604 */ int puzzleMode;
    /* 0x608 */ __AttackItem* attack;
    /* 0x60c */ __AttackItem** attackSequence;
    /* 0x610 */ int currentAttack;
    /* 0x614 */ Instance* attackedBy;
    /* 0x618 */ FatalityInterface** fatalitySequence;
    /* 0x61c */ FatalityInterface* fatalityInterface;
    /* 0x620 */ short fatalityIndex;
    /* 0x622 */ short fatalityHost;
    /* 0x624 */ int fatality;
    /* 0x628 */ int blockDirection;
    /* 0x62c */ Instance* blockInstance;
    /* 0x630 */ Instance* hitSender;
    /* 0x634 */ int ignoreHit;
    /* 0x638 */ MessageQueue padCommands;
    /* 0x640 */ unsigned int passedMask;
    /* 0x644 */ uint8_t pad644[12];
    /* 0x650 */ cdc::Vector3 extraRot;
    /* 0x660 */ int blankPad;
    /* 0x664 */ int effectsFlags;
    /* 0x668 */ float effectsFadeSource;
    /* 0x66c */ float effectsFadeDest;
    /* 0x670 */ float effectsFadeStep;
    /* 0x674 */ float effectsFade;
    /* 0x678 */ uint8_t pad678[0x760 - 0x678];
    /* 0x760 */ cdc::Vector3 LastTargetPos;
    /* 0x770 */ uint8_t pad770[0x7e0 - 0x770];
    /* 0x7e0 */ cdc::Vector3 puppetRotToPoint;
    /* 0x7f0 */ int puppetHint;
    /* 0x7f4 */ int soundModifier;
    /* 0x7f8 */ float alarmTable;
    /* 0x7fc */ float terminator;
    /* 0x800 */ MarkUpBox* currentWaterMarkup;
    /* 0x804 */ Instance* currentWaterVolume;
    /* 0x808 */ float currentWaterZ;
    /* 0x80c */ float swimSpeedAdjustment;
    /* 0x810 */ float swimTargetSpeed;
    /* 0x814 */ float swimActualSpeed;
    /* 0x818 */ float swimBobZOffset;
    /* 0x81c */ unsigned int swimStatus;
    /* 0x820 */ float breath;
    /* 0x824 */ float swimPitchRate;
    /* 0x828 */ uint8_t pad828[0xb2c - 0x828];
    /* 0xb2c */ unsigned int playerEvent;
    /* 0xb30 */ unsigned int playerEventHistory;
    /* 0xb34 */ uint8_t padB34[0xb60 - 0xb34];
    /* 0xb60 */ cdc::Vector3 jumpTarget;
    /* 0xb70 */ cdc::Vector3 jumpTargetVel;
    /* 0xb80 */ cdc::Vector3 jumpTakeOffTarget;
    /* 0xb90 */ MarkUpBox* jumpTargetMarkup;
    /* 0xb94 */ float jumpSplineT;
    /* 0xb98 */ float jumpTakeOffLedgeDir;
    /* 0xb9c */ MUD_FLAGS jumpTargetType;
    /* 0xba0 */ Instance* jumpTargetInst;
    /* 0xba4 */ uint8_t padBA4[0xc00 - 0xba4];
    /* 0xc00 */ MarkUpBox* attachedMarkup;
    /* 0xc04 */ uint8_t padC04[0xc30 - 0xc04];
    /* 0xc30 */ cdc::Vector3 attachedMarkupNormal;
    /* 0xc40 */ uint8_t padC40[0xc74 - 0xc40];
    /* 0xc74 */ MarkUpBox* lastAttachedMarkup;
    /* 0xc78 */ float lastAttachedMarkupT;
    /* 0xc7c */ int lastAttachedMarkupPState;
    /* 0xc80 */ GroundDetachMode groundDetachMode;
    /* 0xc84 */ DetachOutcome detachOutcome;
    /* 0xc88 */ float tTimeToTarget;
    /* 0xc8c */ uint8_t padC8C[0xd04 - 0xc8c];
    /* 0xd04 */ Instance* vehicle;
    /* 0xd08 */ InterpoBlend* interpoBlend;
    /* 0xd0c */ RNodeController* rNodeController;
    /* 0xd10 */ FootLockController* footLockControllerLeft;
    /* 0xd14 */ FootLockController* footLockControllerRight;
    /* 0xd18 */ HandLockController* handLockControllerLeft;
    /* 0xd1c */ HandLockController* handLockControllerRight;
    /* 0xd20 */ FootSupportEnum currentSupportFoot;
    /* 0xd24 */ uint8_t padD24[0xf5c - 0xd24];
    /* 0xf5c */ Instance* currentRope;
    /* 0xf60 */ uint8_t padF60[0xfa0 - 0xf60];
    /* 0xfa0 */ bool isStuckToGround;
    /* 0xfa1 */ bool isAirBraking;
    /* 0xfa2 */ bool isSlopeSliding;
    /* 0xfa3 */ uint8_t padFA3;
    /* 0xfa4 */ float physicsKickTimer;
    /* 0xfa8 */ uint8_t restOfPlayer[0xff4 - 0xfa8];
    /* 0xff4 */ bool enableDeathScream;
    /* 0xff5 */ bool isInDeathScream;
    /* 0xff6 */ uint8_t padFF6[0x1000 - 0xff6];
};

// Size: 0x1070 bytes (4208 bytes, TI: 0x65bb)
struct alignas(16) PlayerData {
    /* 0x000 */ CharacterState state;           // 56 bytes (0x000 - 0x038)
    /* 0x038 */ HealthSystem health;            // 12 bytes (0x038 - 0x044)
    /* 0x044 */ SplashSystem splash;            // 20 bytes (0x044 - 0x058)
    /* 0x058 */ AlgoSystem algo;                // 16 bytes (0x058 - 0x068)
    /* 0x068 */ uint8_t pad068[8];              // alignment padding
    /* 0x070 */ Player work;                    // 4096 bytes (0x070 - 0x1070)
};

// Size: 0x510 bytes (1296 bytes, TI: 0x6b3b)
struct alignas(16) PlayerSM : public StateMachine {
    /* 0x04c */ FastTraversal fastTrav;         // 0x08 bytes
    /* 0x054 */ uint8_t pad054[0x0c];
    /* 0x060 */ FilteredInput fInp;             // FilteredInput (0x120 bytes)
    /* 0x180 */ ForceManager forceManager;      // 0x280 bytes
    /* 0x400 */ int mMaxSize;
    /* 0x404 */ PlayerData* mPlayer;
    /* 0x408 */ StateCreateFunc aStateCreateFunc[64]; // 0x100 bytes
    /* 0x508 */ uint8_t pad508[0x08];
};

// Exact memory layout static assertions against PDB
static_assert(sizeof(BasePlayerState) == 0x18, "BasePlayerState size mismatch");
static_assert(sizeof(TopLevelPlayerState) == 0x38, "TopLevelPlayerState size mismatch");
static_assert(sizeof(FastTraversal) == 0x08, "FastTraversal size mismatch");
static_assert(sizeof(VehicleObjProp) == 0x8c, "VehicleObjProp size mismatch");
static_assert(offsetof(VehicleObjProp, vehicleType) == 0x08, "VehicleObjProp::vehicleType offset mismatch");
static_assert(sizeof(CharacterState) == 0x38, "CharacterState size mismatch");
static_assert(sizeof(HealthSystem) == 0x0c, "HealthSystem size mismatch");
static_assert(sizeof(SplashSystem) == 0x14, "SplashSystem size mismatch");
static_assert(sizeof(AlgoSystem) == 0x10, "AlgoSystem size mismatch");
static_assert(sizeof(PlayerHoldInfo) == 0x30, "PlayerHoldInfo size mismatch");
static_assert(sizeof(GeneralAttributes) == 0x28, "GeneralAttributes size mismatch");
static_assert(sizeof(OldRazielData) == 0xc68, "OldRazielData size mismatch");
static_assert(offsetof(OldRazielData, SwimPitchAccel) == 0x11a, "OldRazielData::SwimPitchAccel offset mismatch");
static_assert(offsetof(OldRazielData, SwimSurfTurnRate) == 0x132, "OldRazielData::SwimSurfTurnRate offset mismatch");
static_assert(offsetof(OldRazielData, SwimMinimumPitchAngle) == 0x14c, "OldRazielData::SwimMinimumPitchAngle offset mismatch");
static_assert(offsetof(OldRazielData, RootSegment) == 0x1c4, "OldRazielData::RootSegment offset mismatch");
static_assert(offsetof(OldRazielData, MovingTurnRate) == 0x25c, "OldRazielData::MovingTurnRate offset mismatch");
static_assert(offsetof(OldRazielData, PhysicsDropZAcceleration) == 0x260, "OldRazielData::PhysicsDropZAcceleration offset mismatch");
static_assert(offsetof(OldRazielData, PlayerMarkupTuneDataTable) == 0x4c8, "OldRazielData::PlayerMarkupTuneDataTable offset mismatch");
static_assert(offsetof(OldRazielData, HPole) == 0x630, "OldRazielData::HPole offset mismatch");
static_assert(offsetof(OldRazielData, VertPole) == 0x724, "OldRazielData::VertPole offset mismatch");
static_assert(offsetof(OldRazielData, DebugData) == 0x850, "OldRazielData::DebugData offset mismatch");
static_assert(sizeof(PlayerProp) == 0xc98, "PlayerProp size mismatch");
static_assert(offsetof(PlayerProp, oldData) == 0x30, "PlayerProp::oldData offset mismatch");
static_assert(sizeof(EngagedInstance) == 0x60, "EngagedInstance size mismatch");
static_assert(sizeof(Player) == 0x1000, "Player size mismatch");
static_assert(offsetof(Player, puppetRotToPoint) == 0x7e0, "Player::puppetRotToPoint offset mismatch");
static_assert(offsetof(Player, playerEvent) == 0xb2c, "Player::playerEvent offset mismatch");
static_assert(offsetof(Player, swimStatus) == 0x81c, "Player::swimStatus offset mismatch");
static_assert(offsetof(Player, enableDeathScream) == 0xff4, "Player::enableDeathScream offset mismatch");
static_assert(offsetof(Player, swimPitchRate) == 0x824, "Player::swimPitchRate offset mismatch");
static_assert(offsetof(Player, jumpTarget) == 0xb60, "Player::jumpTarget offset mismatch");
static_assert(offsetof(Player, jumpTargetMarkup) == 0xb90, "Player::jumpTargetMarkup offset mismatch");
static_assert(offsetof(Player, jumpTargetType) == 0xb9c, "Player::jumpTargetType offset mismatch");
static_assert(offsetof(Player, detachOutcome) == 0xc84, "Player::detachOutcome offset mismatch");
static_assert(offsetof(Player, vehicle) == 0xd04, "Player::vehicle offset mismatch");
static_assert(offsetof(Player, currentSupportFoot) == 0xd20, "Player::currentSupportFoot offset mismatch");
static_assert(sizeof(PlayerData) == 0x1070, "PlayerData size mismatch");
static_assert(sizeof(PlayerSM) == 0x510, "PlayerSM size mismatch");

struct InterpoBlend {
    void Deactivate(bool reset);                                       // 0x005619b0 (PDB: 0x00563ad0)
    int16_t GetDesiredAnimation(int16_t animId);                       // 0x00562480 (PDB: 0x005645a0)
    bool ChangePlayerState(int stateID, int animIdx, bool force);      // 0x00585fb0 (PDB: 0x00588640)
    int16_t BeginAnimationWithoutAnimBlend(int16_t animId, bool mirror); // 0x00587730 (PDB: 0x00589dc0)
};

// Subsystem globals
extern int ControlFlag;                         // 0x01117078 (PDB: ?ControlFlag@@3HA)
extern Player* gPlayer;                         // 0x0111707c (PDB: 0x0111822c)
extern PlayerSM* gPlayerSM;                     // 0x01117494 (PDB: 0x01118644)
extern PlayerProp* playerData;                  // 0x01116f90 (PDB: 0x01118140)
extern Instance* s_playerInstance;              // 0x010e52bc (PDB: 0x010e646c)
extern float s_timeScale;                       // 0x010e53d8

// Core object callback functions for "lara", "lara_winter", "amanda_player", etc.
void RazielInit(Instance* instance, GameTracker* gameTracker);             // 0x0059d5b0 (PDB: 0x0059fe40)
void RazielProcess(Instance* instance, GameTracker* gameTracker);          // 0x0059aa90 (PDB: 0x0059d310)
void RazielCollide(Instance* instance, GameTracker* gameTracker);          // 0x00565ce0 (PDB: 0x00567fc0)
unsigned int RazielQuery(Instance* instance, unsigned int query);         // 0x0058a3e0 (PDB: 0x0058ca40)
void RazielPost(Instance* instance, unsigned int message, unsigned int data); // 0x00595060 (PDB: 0x005978e0)
void RazielAdditionalCollide(Instance* instance, GameTracker* gameTracker);// 0x0058b060 (PDB: 0x0058d6c0)

// Player control helper routines
void RazielClearData(Instance* instance);                                  // 0x00565cd0 (PDB: 0x00567fb0)
void RAZIEL_SetLookAround(Instance* instance);                             // 0x00565ed0 (PDB: 0x005681b0)
void RAZIEL_ResetLookAround(Instance* instance);                           // 0x00565f40 (PDB: 0x00568220)
bool RAZIEL_OkToLookAround(Instance* instance);                            // 0x00565fba (PDB: 0x005682a0)
void RAZIEL_DebugHealthFillUp(void);                                       // 0x00579140 (PDB: 0x00579140)
void RAZIEL_DebugHurtRaziel(void);                                         // 0x005aa7b0 (PDB: 0x005aa7b0)
void RAZIEL_TurnHead(Instance* instance);                                  // 0x0057d930 (PDB: 0x0057d930)
Instance* playerGetVictim(void);                                           // 0x005a8990 (PDB: 0x005ab290)
bool IsPlayerPerformingUnsafeLedgeHang(void);                              // 0x0055b2d0 (PDB: 0x0055d360)
bool IsPlayerDoingSafeGrabAttach(void);                                    // 0x0055b300 (PDB: 0x0055d390)
PlayerMarkupCamInfo PLAYER_GetBestMarkupCam(void);                         // 0x00589720 (PDB: 0x0058bdb0)
bool PLAYER_IsLedgeBraced(const cdc::Matrix& ledgeMat);                    // 0x0058b360 (PDB: 0x0058d9c0)
AnimFrameRange* PLAYER_AnimFrameRangeFind(AnimFrameRange** table, unsigned int animBlendID, unsigned int frame); // 0x005a52a0 (PDB: 0x005a7b70)
void PLAYER_ForgetLastMarkup(void);                                        // 0x005d7d70 (PDB: 0x005da8c0)
bool PLAYER_CheckMarkupGroundAttachment(MarkUpBox* box);                   // 0x005776e0 (PDB: 0x00579be0)
cdc::Vector3 PLAYER_PolyLineGetNearestPointTarget(const PolyLine* polyLine, const cdc::Vector3& pos, float* outT, float* outSeg, const cdc::Matrix* mat); // 0x005d8230 (PDB: 0x005dad80)

// Player state IDs (TI: 0x6b04)
enum PlayerStateID {
    ID_LookAroundState      = 0x00,
    ID_JumpState            = 0x01,
    ID_FallState            = 0x02,
    ID_SlopeSlideState      = 0x03,
    ID_WallSlideState       = 0x04,
    ID_DeCompressionState   = 0x05,
    ID_UseGearState         = 0x06,
    ID_PullSwitchState      = 0x07,
    ID_RotateSwitchState    = 0x08,
    ID_PickupObjectState    = 0x09,
    ID_PuppetShowState      = 0x0a,
    ID_MoveToPositionState  = 0x0b,
    ID_HitReactionState     = 0x0c,
    ID_GetupState           = 0x0d,
    ID_SplatState           = 0x0e,
    ID_GrabbedState         = 0x0f,
    ID_DeathState           = 0x10,
    ID_SwimTreadState       = 0x11,
    ID_SwimDiveInState      = 0x12,
    ID_SwimClimbOutState    = 0x13,
    ID_SwimSplashDownState  = 0x14,
    ID_SwimState            = 0x15,
    ID_MantleState          = 0x16,
    ID_CrouchState          = 0x17,
    ID_DodgeJumpState       = 0x18,
    ID_DodgeRollState       = 0x19,
    ID_RollState            = 0x1a,
    ID_SlideState           = 0x1b,
    ID_WallHangState        = 0x1c,
    ID_CombatMoveState      = 0x1d,
    ID_VehicleMountState    = 0x1e,
    ID_VehicleDismountState = 0x1f,
    ID_AccurateAimState     = 0x20,
    ID_MeleeState           = 0x21,
    ID_CombatImmobileState  = 0x22,
    ID_IdleState            = 0x23,
    ID_IdleTurnState        = 0x24,
    ID_MoveState            = 0x25,
    ID_MoveTurnState        = 0x26,
    ID_CompressionState     = 0x27,
    ID_SkiSlopeSlideState   = 0x28,
    ID_DoorPlayerState      = 0x29,
    ID_GrappleIdleState     = 0x2a,
    ID_GrappleYankState     = 0x2b,
    ID_GrapplePullState     = 0x2c,
    ID_CombatIdleState      = 0x2d,
    ID_CrawlState           = 0x2e,
    ID_VehicleState         = 0x2f,
    ID_TurretState          = 0x30,
    ID_InteractState        = 0x31,
    ID_SwimInteractState    = 0x32,
    ID_ThrownState          = 0x33,
    ID_SlideLandState       = 0x34,
    ID_HangState            = 0x35,
    ID_HorizPoleState       = 0x36,
    ID_LadderState          = 0x37,
    ID_WallVertPoleState    = 0x38,
    ID_VertPoleState        = 0x39,
    ID_RopeState            = 0x3a,
    ID_PushPullState        = 0x3b,
    ID_PhysicsRollState     = 0x3c,
    ID_PhysicsKickState     = 0x3d,
    ID_ZipLineState         = 0x3e,
    ID_SkyDiveState         = 0x3f,
    NUM_PLAYER_STATES       = 0x40,
};

#endif // GAME_PLAYER_PLAYER_H
