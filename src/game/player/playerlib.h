#pragma once

#ifndef GAME_PLAYER_PLAYERLIB_H
#define GAME_PLAYER_PLAYERLIB_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/player/player.h"

#include <cstddef>
#include <cstdint>

struct AnimBlend;
struct AnimProcessor;
struct BaseInstance;
struct MarkUpInfo;
struct Model;
struct Object;
struct SSenseUnitDataBlock;

// PDB TI: 0x6b69
enum EHeavyWeap : int32_t {
    EHeavyWeap_None = -1,
    EHeavyWeap_Shotgun = 0,
    EHeavyWeap_Rifle = 1,
    EHeavyWeap_RocketLauncher = 2,
    EHeavyWeap_GrenadeLauncher = 3,
    EHeavyWeap_Machinegun = 4,
    EHeavyWeap_Excalibur = 5,
    EHeavyWeap_SoulReaver = 6,
    EHeavyWeaps = 7,
};

// PDB TI: 0x8874
enum StickQuadrant : int32_t {
    ForwardQuadrant = 0,
    BackwardQuadrant = 1,
    LeftQuadrant = 2,
    RightQuadrant = 3,
};

// PDB TI: 0x65aa / size: 0x08 (8 bytes)
struct SInvItem {
    Instance* pInst;    // 0x00
    Instance* pInstLH;  // 0x04
};
static_assert(sizeof(SInvItem) == 0x08, "SInvItem size mismatch");

// PDB TI: 0x679b / size: 0x0c (12 bytes)
struct SInvList {
    signed char iItemList[8];  // 0x00
    uint32_t uCurrentIdx;      // 0x08
};
static_assert(sizeof(SInvList) == 0x0c, "SInvList size mismatch");

// PDB TI: 0x6875 / size: 0x14 (20 bytes)
struct SenseTarget {
    uint32_t m_handleOwner;  // 0x00 (cdc::HandleOwner)
    Instance* pTarget;       // 0x04 (InstanceHandle low)
    uint32_t targetId;       // 0x08 (InstanceHandle high)
    int32_t iSubIndex;       // 0x0c
    bool bTargetActive;      // 0x10
    uint8_t pad11[3];        // 0x11
};
static_assert(sizeof(SenseTarget) == 0x14, "SenseTarget size mismatch");

// PDB TI: 0x65a8 / size: 0x20 (32 bytes)
struct alignas(16) SMeleeData {
    SenseTarget* pMeleeTarget;  // 0x00 (cdc::Handle<SenseTarget>)
    int32_t EnemyResponse;      // 0x04 (EnemyMeleeResponse)
    bool bConnected;            // 0x08
    uint8_t pad09[7];           // 0x09..0x0f
    cdc::Vector3 vTargetPos;    // 0x10
};
static_assert(sizeof(SMeleeData) == 0x20, "SMeleeData size mismatch");

// PDB TI: 0x894e / size: 0x18 (24 bytes)
struct evActionLookAroundData {
    float* rotx;  // 0x00
    float* rotz;  // 0x04
    float minx;   // 0x08
    float maxx;   // 0x0c
    float minz;   // 0x10
    float maxz;   // 0x14
};
static_assert(sizeof(evActionLookAroundData) == 0x18, "evActionLookAroundData size mismatch");

// PDB TI: 0x890f / size: 0x1c (28 bytes)
struct HitFlashInfo {
    float time;  // 0x00
    float x0;    // 0x04
    float y0;    // 0x08
    float x1;    // 0x0c
    float y1;    // 0x10
    float x2;    // 0x14
    float y2;    // 0x18
};
static_assert(sizeof(HitFlashInfo) == 0x1c, "HitFlashInfo size mismatch");

// PDB TI: 0x8930 / size: 0x18 (24 bytes)
struct ReticleData {
    int32_t texslot;     // 0x00
    float x;             // 0x04
    float y;             // 0x08
    float w;             // 0x0c
    float h;             // 0x10
    uint32_t color;      // 0x14
};
static_assert(sizeof(ReticleData) == 0x18, "ReticleData size mismatch");

// PDB TI: 0x885a / size: 0x348 (840 bytes)
struct ReticleDrawData {
    uint32_t uNumRet;          // 0x000
    ReticleData ReticleList[24]; // 0x004 (576 bytes = 0x240)
    uint32_t uImgList[36];     // 0x244 (144 bytes = 0x90)
    HitFlashInfo hitList[4];   // 0x2d4 (112 bytes = 0x70)
    float fGrappleFadeTimer;   // 0x344

    // 0x005a4a70 (PDB: 0x005a7340 / ?Init@ReticleDrawData@@QAEXXZ)
    void Init();
};
static_assert(sizeof(ReticleDrawData) == 0x348, "ReticleDrawData size mismatch");
static_assert(offsetof(ReticleDrawData, uImgList) == 0x244, "ReticleDrawData::uImgList offset mismatch");
static_assert(offsetof(ReticleDrawData, hitList) == 0x2d4, "ReticleDrawData::hitList offset mismatch");
static_assert(offsetof(ReticleDrawData, fGrappleFadeTimer) == 0x344, "ReticleDrawData::fGrappleFadeTimer offset mismatch");

// PDB TI: 0x893b / size: 0x30 (48 bytes)
struct alignas(16) TranslateAdjustor {
    float mTimer;            // 0x00
    float mDuration;         // 0x04
    uint32_t pad08[2];       // 0x08
    cdc::Vector3 mOffset;    // 0x10
    cdc::Vector3 mApplied;   // 0x20

    // 0x005a5200 (PDB: 0x005a7ad0 / ?Reset@TranslateAdjustor@@QAEXXZ)
    void Reset();

    // 0x005a5210 (PDB: 0x005a7ae0 / ?Set@TranslateAdjustor@@QAEXABVVector3@cdc@@M@Z)
    void Set(const cdc::Vector3& offset, float duration);

    // 0x005a9e80 (PDB: 0x005ac780 / ?Update@TranslateAdjustor@@QAEXPAUPlayerData@@PAVVector3@cdc@@@Z)
    void Update(PlayerData* pd, cdc::Vector3* targetPos);
};
static_assert(sizeof(TranslateAdjustor) == 0x30, "TranslateAdjustor size mismatch");
static_assert(offsetof(TranslateAdjustor, mOffset) == 0x10, "TranslateAdjustor::mOffset offset mismatch");
static_assert(offsetof(TranslateAdjustor, mApplied) == 0x20, "TranslateAdjustor::mApplied offset mismatch");

// PDB TI: 0x6410 / size: 0x1c (28 bytes)
struct GeneralAlphaTable {
    int32_t size;     // 0x00
    float data[6];    // 0x04

    // 0x005a9f20 (PDB: 0x005ac820 / ?GetValue@GeneralAlphaTable@@QAEMM@Z)
    float GetValue(float alpha);
};
static_assert(sizeof(GeneralAlphaTable) == 0x1c, "GeneralAlphaTable size mismatch");

// PDB TI: 0x65d3 / size: 0x20 (32 bytes)
struct ProxyShape {
    float orientation[3];  // 0x00 (Vector3f)
    float offset[3];       // 0x0c (Vector3f)
    float length;          // 0x18
    float radius;          // 0x1c
};
static_assert(sizeof(ProxyShape) == 0x20, "ProxyShape size mismatch");

// EngagementProp is defined in game/Objects/vehicleobj.h (included via player.h)
static_assert(sizeof(EngagementProp) == 0x1c, "EngagementProp size mismatch");

// PDB TI: 0x8906 / size: 0x30 (48 bytes)
struct alignas(16) MantleData {
    cdc::Vector3 interpPos;  // 0x00
    cdc::Vector3 groundPos;  // 0x10
    int16_t attachPattern;   // 0x20
    uint8_t pad22[0x0e];     // 0x22..0x2f
};
static_assert(sizeof(MantleData) == 0x30, "MantleData size mismatch");

// PDB TI: 0x8948 / size: 0x10 (16 bytes)
struct QuadrantAngles {
    float neAngle;  // 0x00
    float nwAngle;  // 0x04
    float seAngle;  // 0x08
    float swAngle;  // 0x0c
};
static_assert(sizeof(QuadrantAngles) == 0x10, "QuadrantAngles size mismatch");

// PDB TI: 0x6926 / size: 0x24 (36 bytes)
struct Idle {
    uint32_t animId;          // 0x00
    uint32_t pad04;           // 0x04
    float minIdleTime;        // 0x08
    float maxIdleTime;        // 0x0c
    float repeatDelay;        // 0x10
    int32_t probability;      // 0x14
    uint32_t pad18;           // 0x18
    int16_t requiredMode;     // 0x1c
    int16_t conditionType;    // 0x1e
    int16_t pad20;            // 0x20
    int16_t outfitMask;       // 0x22
};
static_assert(sizeof(Idle) == 0x24, "Idle size mismatch");

// PDB TI: 0x87d6 / size: 0x10 (16 bytes)
struct AnimTarget {
    virtual ~AnimTarget() = default;
    virtual void PickSequence(AnimProcessor* proc) = 0;

    uint32_t mSeqPad04;       // 0x04 (vector/list allocator/sentinel)
    uint32_t mSeqPad08;       // 0x08
    void** mSequences;        // 0x0c (mSequences.begin() -> AnimSequence*)
};
static_assert(sizeof(AnimTarget) == 0x10, "AnimTarget size mismatch");

// PDB TI: 0x897d / size: 0x60 (96 bytes)
struct alignas(16) PrimAirAttachAnimTarget : public AnimTarget {
    cdc::Vector3 primNormal;       // 0x10
    cdc::Vector3 destTNodePos;     // 0x20
    cdc::Vector3 destTNodeFacing;  // 0x30
    cdc::Vector3 playerVel;        // 0x40
    float maxUpwardVel;            // 0x50
    float maxDownwardVel;          // 0x54
    float maxSideVel;              // 0x58
    float zeroVelBlend;            // 0x5c

    // 0x005aca30 (PDB: 0x005af330 / ?PickSequence@PrimAirAttachAnimTarget@@UAEXPAVAnimProcessor@@@Z)
    void PickSequence(AnimProcessor* proc) override;

    // 0x005aa150 (PDB: 0x005aca50 / ?UpdateUserTransform@PrimAirAttachAnimTarget@@QAEXPAVAnimProcessor@@ABVVector3@cdc@@1@Z)
    void UpdateUserTransform(AnimProcessor* proc, const cdc::Vector3& targetPos, const cdc::Vector3& targetFacing);
};
static_assert(sizeof(PrimAirAttachAnimTarget) == 0x60, "PrimAirAttachAnimTarget size mismatch");

// PDB TI: 0x88ed / size: 0xa0 (160 bytes)
struct alignas(16) HPoleAirAttachAnimTarget : public AnimTarget {
    cdc::Vector3 primNormal;       // 0x10
    cdc::Vector3 destTNodePos;     // 0x20
    cdc::Vector3 destTNodeFacing;  // 0x30
    cdc::Vector3 playerVel;        // 0x40
    float maxUpwardVel;            // 0x50
    float maxDownwardVel;          // 0x54
    float maxSideVel;              // 0x58
    float zeroVelBlend;            // 0x5c
    cdc::Matrix hPoleMat;          // 0x60

    // 0x005acbd0 (PDB: 0x005af4d0 / ?PickSequence@HPoleAirAttachAnimTarget@@UAEXPAVAnimProcessor@@@Z)
    void PickSequence(AnimProcessor* proc) override;

    // 0x005aa150 (PDB: 0x005aca50 / ?UpdateUserTransform@HPoleAirAttachAnimTarget@@QAEXPAVAnimProcessor@@ABVVector3@cdc@@1@Z)
    void UpdateUserTransform(AnimProcessor* proc, const cdc::Vector3& targetPos, const cdc::Vector3& targetFacing);
};
static_assert(sizeof(HPoleAirAttachAnimTarget) == 0xa0, "HPoleAirAttachAnimTarget size mismatch");

// PDB TI: 0x88f1 / size: 0x14 (20 bytes)
struct LowerBodyTuneData {
    float PushSpeed;               // 0x00
    float MaxLowerBodyBlendSpeed;  // 0x04
    int16_t IdleAnimBlend;         // 0x08
    int16_t LowerBodyAnimBlend;    // 0x0a
    float LowerBodyAnimScale;      // 0x0c
    float LowerBodySideAnimScale;  // 0x10
};
static_assert(sizeof(LowerBodyTuneData) == 0x14, "LowerBodyTuneData size mismatch");
static_assert(offsetof(LowerBodyTuneData, IdleAnimBlend) == 0x08, "LowerBodyTuneData::IdleAnimBlend offset mismatch");
static_assert(offsetof(LowerBodyTuneData, LowerBodyAnimScale) == 0x0c, "LowerBodyTuneData::LowerBodyAnimScale offset mismatch");

// ---------------------------------------------------------------------------
// playerlib.obj — Part 1 (Procs 1..114, retail 0x005a1470..0x005a6b4b)
// ---------------------------------------------------------------------------

int razSetCollisionRadius(Instance* instance, int a2, int a3, int a4, int a5);
bool PLAYER_LStickCameraSteer();
bool playerIsSniping();
void razAlignYRotInterp(Instance* instance, cdc::Vector3* targetPos, int a3, int a4);
void razKnockBack(Instance* instance, float dist, int frames);
void razRotateUpperBody(Instance* instance, evActionLookAroundData* data);
int razIsGrabbable(PlayerData* playerData);

EHeavyWeap PLAYER_GetNextHeavyWeapon();
uint16_t PLAYER_GetInvHeavyWeaponClipAmmo();
void PLAYER_SetInvHeavyWeaponClipAmmo(uint16_t ammo);
uint16_t PLAYER_GetInvHeavyWeaponBankAmmo();
void PLAYER_SetInvHeavyWeaponBankAmmo(uint16_t ammo);
void playerInvUpdateUIWeaponAmmo();
void playerDoWeaponReload();
void playerFinishWeaponReload();
void playerInvUpdateUIGearAmmo();
void playerInvSelectGear(char item);
Object* playerInvGetObj(char itemType, char subType);
bool playerInvInUse();
void playerInvDeleteItem(int slot);
bool playerInvGiveAmmo(PlayerData* pd, Instance* pickup);
bool playerCanHaveItem(Instance* pickup, bool showFullHint);
Instance* razGetHeldItem(bool leftHand);
Instance* razGetCurrentItem(bool leftHand);
float GetWeaponLongRangeDist();

float razApplyMotion(CharacterState* cs);
void razResetMotion(Instance* instance);
void razEnterWater(PlayerData* pd, evPhysicsSwimData* swimData, int mode);
void razSetSwimVelocity(Instance* instance, float targetSpeed, float speedAdjust);
int GetAnimBlendIndex(Instance* instance, int animIdx);
void PLAYER_PlayHostedAnimWithUserTransformSafely(Instance* host, unsigned int animId, int flags);
int razQueryVAnim(CharacterState* cs, char section);
int playerQueryCombatBlendIndex(Instance* instance);
void razLaunchBubbles(int seg, int count, int type);
void razDetachWingControllers();
float GetHeightBias();
void razDetachControllers();
void razAttachWingControllers(int startIdx, int count);
void razAttachControllers();

void razSetPlayerEvent();
void razClearPlayerEvent();
void razSetPlayerEventHistory(unsigned int eventBits);
void razSetPlayerEventHistory2(unsigned int eventBits);
void RAZIEL_StartNewGame();
int razGetContextualMode(int mode, int seg);
void razAdjustRoot(Instance* instance);
bool razIsIdleValid(const Idle* idle);
void razValidateInstances();
unsigned int razGetEngagementMask(Instance* instance);
int RAZIEL_QueryHandler();
void PLAYER_DebugSwitchPlayerCharacter();
void razTriggerHitReactionEffects(Instance* instance, int effectId, uint8_t flags, int param);
int razFindClosestSegmentToPoint(Instance* instance, cdc::Vector3* point);
void razSegmentCollisionOn(Instance* instance);
void razSegmentCollisionOff(Instance* instance);

bool playerWeaponSniper();
bool playerWeaponAuto();
bool playerInvItemThrown(char item);
bool playerInvIsWeapon(char item);
bool playerInvIsGear(char item);
void playerInvUpdateBoneset(Instance* instance);
void playerInvSetBoneset(Instance* instance, bool enable);
void playerInvBoneSetAnimChange(Instance* instance);
SenseTarget* playerFindIncidentalTarget(bool checkActive);
bool playerCombatMovement();
bool playerCombatFreeFireMode();
void PLAYER_MoveItemToReady(char item);
void PLAYER_MoveItemToAway();
bool PLAYER_IsInWeaponCombatMode();

void playerInitDrawIndicator();
void playerPrepDrawIndicator();
void playerDrawSpriteScreen(const cdc::Vector3& pos, unsigned int iconIdx, float scaleX, float scaleY, float offX, float offY, float alpha);
void playerDrawHitFlashWedge(unsigned int wedgeIdx);
bool playerCombatAllowed();
bool playerCanAttackNow();
void playerSetWeaponIKFlags();
void playerSetForcedTarget(Instance* target, int subIndex, bool lock);
void playerClearForcedTarget();
SenseTarget* playerGetCombatTarget();
void playerSetCombatRuleset(SSenseUnitDataBlock* ruleset);
void playerClearCombatRuleset(SSenseUnitDataBlock* ruleset);
bool PLAYER_SlomoOn();
void ProcessTapJump(PlayerData* pd, int param);
bool PLAYER_AnimFrameInRange(AnimFrameRange** table, unsigned int animBlendID, unsigned int frame);
AnimFrameRange* PLAYER_AnimFrameRangeFind(AnimFrameRange** table, unsigned int animBlendID, unsigned int frame);
bool IsRunMag(int zone);
bool IsWalkMag(int zone);
bool IsTrotMag(int zone);
void UpdateGroundControlZone(int& zone, float& timer, float delay);
bool IsTurnValid(float angle, float minAngle, float maxAngle);
void PLAYER_SetAnimTarget(AnimTarget* target);
void PLAYER_PlayHitReaction(Instance* instance, const cdc::Vector3& hitPos, short animId);
void PLAYER_PlaySwimChokeReaction(Instance* instance, short animId);
void PLAYER_SetProxyShape(ProxyShape* shape);

void playerBeginAerialAssault();
void playerEndAerialAssault();
bool playerInAerialAssault();
void playerProcessAerialAssault();
void playerHandleSlideTackleMessage(Message* msg);
bool playerGetAttachUp(int attachType, const cdc::Vector3& delta);
StickQuadrant PLAYER_CalcStickQuadrant(float angle, const QuadrantAngles& angles);
cdc::Vector3 PLAYER_CalcDesiredVel(cdc::Vector3* outVel, float stickAngle, float speed, StickQuadrant quad, const cdc::Vector3& forward, const QuadrantAngles& angles);
bool PLAYER_DetectMantle(MantleData& outMantle);
float PLAYER_CalculateFallingDamage(float fallHeight, float multiplier);
bool PLAYER_ApplyFallingDamage(float fallHeight, float multiplier);
void PLAYER_ResetDeathScream();
void PLAYER_StartDeathScreamIfNeeded();
void PLAYER_ResetSmoothRide();
void razAlignToAxis(cdc::Matrix* mat, cdc::Vector3* axis, Instance* instA, Instance* instB, float dist);
void SetUserTransformFromEngagementProp(const EngagementProp& prop, Instance* instA, Instance* instB, float extraAngle);

// ---------------------------------------------------------------------------
// playerlib.obj — Part 2 (Procs 115..176, retail 0x005a6b60..0x005ad047)
// ---------------------------------------------------------------------------

void playerInvSelectWeapon(signed char slot);
void playerInvReset();
void playerInvGiveItem(PlayerData* pd, Instance* item);
bool playerInvTestAutopickup(Instance* item);
Instance* razGetHeldWeapon(bool leftHand);
void playerUpdateAnimProcInterp();
void playerSetCombatProcStatus(bool enable);
void razSwitchVAnim(Instance* instance, AnimBlend* animBlend, int startFrame, int interpFrames, int sectionMode, int loopMode, signed char section, bool mirror);
void razSwitchVAnim(Instance* instance, AnimBlend* animBlend, Instance* hostInstance, signed char section, bool mirror);
void razInitCollision(Instance* instance);
void playerUpdateTargetPos(bool resetYaw);
void RAZIEL_DebugHurtRaziel();
void razInitIdle(Idle* idle);
void razDefaultIdle();
void razProcessIdle();
float PLAYER_TestVerticalSpace(const cdc::Vector3& pos, float testDist, float zOffset);
bool playerOkToStand(Instance* instance);
void playerInvProcessAimBlend(Instance* instance, bool ignoreCamera);
void playerInvGetThrowData(Instance* instance, cdc::Vector3& outTargetPos, float& outThrowSpeed, SenseTarget* target);
SenseTarget* playerGetTarget();
Instance* playerGetVictim();
bool playerInvUseItem();
void turnTowards(Instance* instance, float targetYaw, float maxDelta);
void playerFindTargetPosition(cdc::Vector3* outScreenPos, bool* outInFront, bool* outOnScreen, const cdc::Vector3& worldPos);
void playerDrawSpriteWorld(unsigned int spriteType, SenseTarget* target);
void playerDrawCombatReticle(const cdc::Vector3& worldPos, bool locked, bool inRange, float lockAlpha, float reticleScale);
void playerInvEnterLockMode();
void playerInvStartLockCameraControl();
void playerInvEndLockCameraControl();
void playerTurnToSlideTackle();
void playerLookAtProcess(Instance* instance);
void PLAYER_GetAttachedToVelocity(cdc::Vector3* outVel, const BaseInstance* inst);
void playerInitiateAerialAssault(unsigned short frames);
void playerKillAerialAssault();
void PLAYER_ProcessRunLag(PlayerData* pd, const float delaySec, const float lagAdd);
cdc::Vector3 GetBindPosePos(Model* model, int segIdx);
cdc::Vector3 ComputeLinearVelocity(int segA, int segB);
cdc::Vector3 ComputeAngularVelocity(int segA, int segB);
void PLAYER_SetWorldUserTransform(const cdc::Quat& worldRot, const cdc::Vector3& worldPos);
void PLAYER_SetWorldUserTransformAfterAnimTransform(const cdc::Quat& animRot, const cdc::Vector3& animPos, const cdc::Quat& userRot, const cdc::Vector3& userPos);
void PLAYER_CalcPushPullAttachment(cdc::Vector3* outPos, cdc::Quat* outRot);
void PLAYER_CalcPhysicsRollAttachment(cdc::Vector3* outPos, cdc::Quat* outRot);
float PLAYER_CalcJoyAngle(const cdc::Vector3& forward, const cdc::Vector3& right, const cdc::Vector3& joyDir);
float razAlignYMoveRot(Instance* instance, float dist, cdc::Vector3* outPos, cdc::Euler* outRot, float extraYaw);
void razRequestVAnimCharacterSwitch(Instance* instance, int animIndex, int startFrame, int interpFrames, int loopMode, signed char section, bool mirror);
void razRequestVAnimCharacterSwitch(Instance* instance, int animIndex, Instance* hostInstance, signed char section, int overrideInterp, bool mirror);
bool PLAYER_ShouldTrySafeGrab(Instance* instance);
bool PLAYER_FindSafeGrabLedge(Instance* instance, MarkUpInfo& outLedge);
void playerInvSetState(unsigned int newState);
void playerDrawCombatLock();
void playerInvEnterIndicatorMode();
void playerInvEndCombatMode();
void playerProcessCombatLock();
cdc::Vector3 PLAYER_WorldToLocal(const cdc::Vector3& worldVec);
cdc::Vector3 PLAYER_LocalToWorld(const cdc::Vector3& localVec);
void playerInvGrappleBlingProcess();

// ---------------------------------------------------------------------------
// playerlib.obj — Part 3 (Procs 177..198, retail 0x005ad050..0x005b2da8)
// ---------------------------------------------------------------------------

void playerDeactivateRagdoll(bool keepProxyDisabled);
void playerActivateRagdoll();
cdc::Vector3 PLAYER_VectorToLinearFourBlend(const cdc::Vector3& vec, float maxSpeed, const cdc::Vector3& forward, const cdc::Vector3& right, const cdc::Vector3& up);
void PLAYER_UpdateLowerBodyAnimation(const cdc::Vector3& desiredVel, cdc::Vector3& currentVel, const LowerBodyTuneData& tuneData);
void PLAYER_SetStandingUpon(Instance* instance, BaseInstance* standingUpon);
bool playerCheckWeaponReload();
void playerEndGearUse(signed char item);
void playerInvPutItemAway();
void playerInvCreateItem(signed char itemType, signed char subType, unsigned char count);
void playerInvScriptGiveItem(Instance* instance, signed char itemType, signed char subType);
void PLAYER_DrawIndicators();
bool playerStartAttack(bool freeFire);
bool playerInvHandleAnimDone(Instance* instance);
void PLAYER_GetVelocity(cdc::Vector3* outVel);
void PLAYER_WeaponCheat(signed char weaponSubType);
bool razEngageObject(PlayerData* pd);
void playerStartGearUse(signed char item);
void playerInvInit();
void playerInvSelectFromList(signed char listIdx, signed char delta);
void playerHandleWeaponsFire();
void playerInvProcess(Instance* instance);
Message* playerHandleCombatMessages(PlayerData* pd, Message* msg);

#endif // GAME_PLAYER_PLAYERLIB_H
