#pragma once

#ifndef GAME_PLAYER_NATIVEPLAYER_H
#define GAME_PLAYER_NATIVEPLAYER_H

#include <cstddef>
#include <cstdint>

class AnimTarget;
class AnimSequence;
class VirtualMachine;

// 0x011187c0 (PDB seg3:0x00209a20 / ?g_interpoBlendMirrorHack@@3_NA)
extern bool g_interpoBlendMirrorHack;

// PDB: NativePlayer (size: 0x1c bytes, TI: 0x882c)
class NativePlayer {
public:
    // 0x005b36e0 (PDB: 0x005b5fe0)
    NativePlayer();

    // 0x005b36f0 (PDB: 0x005b5ff0)
    ~NativePlayer();

    // 0x005b3f80 (PDB: 0x005b6880)
    void SetTarget(AnimTarget* targetIn);

    // PDB: 0x005b68b0 (ICF-merged in retail)
    void SetLastHitAngle(float lastHitAngle);

    // 0x005b3fb0 (PDB: 0x005b68c0)
    void SetHPoleSwingPhase(int swingPhase);

    // 0x005b3fc0 (PDB: 0x005b68d0)
    void SetHPoleAttachIntoSwing(bool attachIntoSwing);

    unsigned int AttachmentSegment() const { return mAttachSeg; }

    // AnimPatternVM native callbacks
    static void PlayAnim(VirtualMachine* vm);                               // 0x005b3710 (PDB: 0x005b6010)
    static void QueryAnim(VirtualMachine* vm);                              // 0x005b3800 (PDB: 0x005b6100)
    static void StartCritical(VirtualMachine* vm);                          // 0x005b3900 (PDB: 0x005b6200)
    static void EndCritical(VirtualMachine* vm);                            // 0x005b3910 (PDB: 0x005b6210)
    static void DebugFlag(VirtualMachine* vm);                              // 0x005b3920 (PDB: 0x005b6220)
    static void GetUseFlairMove(VirtualMachine* vm);                        // 0x005b3970 (PDB: 0x005b6270)
    static void GetJumpSuccess(VirtualMachine* vm);                         // 0x005b3990 (PDB: 0x005b6290)
    static void GetDetachOutcome(VirtualMachine* vm);                       // 0x005b39b0 (PDB: 0x005b62b0)
    static void IsSurfaceBraced(VirtualMachine* vm);                        // 0x005b39d0 (PDB: 0x005b62d0)
    static void GetPullupSurface(VirtualMachine* vm);                       // 0x005b3a20 (PDB: 0x005b6320)
    static void IsFastTraversing(VirtualMachine* vm);                       // 0x005b3a60 (PDB: 0x005b6360)
    static void IsStickLanding(VirtualMachine* vm);                         // 0x005b3a90 (PDB: 0x005b6390)
    static void GetFallDistance(VirtualMachine* vm);                        // 0x005b3ac0 (PDB: 0x005b63c0)
    static void GetFallForwardSpeed(VirtualMachine* vm);                    // 0x005b3af0 (PDB: 0x005b63f0)
    static void SetAttachmentSegment(VirtualMachine* vm);                   // 0x005b3b10 (PDB: 0x005b6410)
    static void GetTarget(VirtualMachine* vm);                              // 0x005b3b30 (PDB: 0x005b6430)
    static void ChooseBestBegin(VirtualMachine* vm);                        // 0x005b3b50 (PDB: 0x005b6450)
    static void ChooseBestEnd(VirtualMachine* vm);                          // 0x005b3b60 (PDB: 0x005b6460)
    static void AnimSequenceBegin(VirtualMachine* vm);                      // 0x005b3b90 (PDB: 0x005b6490)
    static void AnimSequenceEnd(VirtualMachine* vm);                        // 0x005b3be0 (PDB: 0x005b64e0)
    static void JumpingFromGroundRunningJump(VirtualMachine* vm);           // 0x005b3c10 (PDB: 0x005b6510)
    static void JumpingFromGroundStandingJump(VirtualMachine* vm);          // 0x005b3c30 (PDB: 0x005b6530)
    static void JumpingFromGroundSlope(VirtualMachine* vm);                 // 0x005b3c50 (PDB: 0x005b6550)
    static void JumpingFromGroundSwanDive(VirtualMachine* vm);              // 0x005b3c70 (PDB: 0x005b6570)
    static void JumpingFromGroundRoll(VirtualMachine* vm);                  // 0x005b3c90 (PDB: 0x005b6590)
    static void JumpingFromGroundSlopeBackward(VirtualMachine* vm);         // 0x005b3cb0 (PDB: 0x005b65b0)
    static void JumpingStage2ChangeToCannonBall(VirtualMachine* vm);        // 0x005b3cd0 (PDB: 0x005b65d0)
    static void JumpingFromHPole(VirtualMachine* vm);                       // 0x005b3cf0 (PDB: 0x005b65f0)
    static void JumpingFromLadder(VirtualMachine* vm);                      // 0x005b3d10 (PDB: 0x005b6610)
    static void JumpingFromLedgeAway(VirtualMachine* vm);                   // 0x005b3d30 (PDB: 0x005b6630)
    static void JumpingFromLedgeVertical(VirtualMachine* vm);               // 0x005b3d50 (PDB: 0x005b6650)
    static void JumpingFromLedgeLateralRight(VirtualMachine* vm);           // 0x005b3d70 (PDB: 0x005b6670)
    static void JumpingFromLedgeLateralLeft(VirtualMachine* vm);            // 0x005b3d90 (PDB: 0x005b6690)
    static void JumpingFromRopeTaut(VirtualMachine* vm);                    // 0x005b3db0 (PDB: 0x005b66b0)
    static void JumpingFromRopeSwinging(VirtualMachine* vm);                // 0x005b3df0 (PDB: 0x005b66f0)
    static void JumpingFromVPole(VirtualMachine* vm);                       // 0x005b3e10 (PDB: 0x005b6710)
    static void JumpingFromWallVPole(VirtualMachine* vm);                   // 0x005b3e30 (PDB: 0x005b6730)
    static void JumpingFromZipline(VirtualMachine* vm);                     // 0x005b3e50 (PDB: 0x005b6750)
    static void JumpingFromWallVertical(VirtualMachine* vm);                // 0x005b3e60 (PDB: 0x005b6760)
    static void JumpingFromWallLeft(VirtualMachine* vm);                    // 0x005b3e80 (PDB: 0x005b6780)
    static void JumpingFromWallRight(VirtualMachine* vm);                   // 0x005b3ea0 (PDB: 0x005b67a0)
    static void JumpingFromWallHeadOn(VirtualMachine* vm);                  // 0x005b3ec0 (PDB: 0x005b67c0)
    static void JumpingFromWallHeadOnBack(VirtualMachine* vm);              // 0x005b3ee0 (PDB: 0x005b67e0)
    static void JumpingFromGroundJackieChanStyle(VirtualMachine* vm);       // 0x005b3f00 (PDB: 0x005b6800)
    static void JumpingFromEnemyJackieChanStyle(VirtualMachine* vm);        // 0x005b3f20 (PDB: 0x005b6820)
    static void JumpingFromEnemyMarioStyle(VirtualMachine* vm);             // 0x005b3f40 (PDB: 0x005b6840)
    static void JumpingFromEnemyMarioFStyle(VirtualMachine* vm);            // 0x005b3f60 (PDB: 0x005b6860)
    static void MirrorHack(VirtualMachine* vm);                             // 0x005b3fd0 (PDB: 0x005b68e0)
    static void LastHitAngle(VirtualMachine* vm);                           // 0x005b3fe0 (PDB: 0x005b68f0)
    static void HPoleSwingPhase(VirtualMachine* vm);                        // 0x005b4010 (PDB: 0x005b6920)
    static void HPoleAttachIntoSwing(VirtualMachine* vm);                   // 0x005b4030 (PDB: 0x005b6940)
    static void IsInWater(VirtualMachine* vm);                              // 0x005b4050 (PDB: 0x005b6960)
    static void IsPatternMirrored(VirtualMachine* vm);                      // 0x005b4070 (PDB: 0x005b6980)
    static void IsOnMotorcycle(VirtualMachine* vm);                         // 0x005b4090 (PDB: 0x005b69a0)
    static void IsOnForklift(VirtualMachine* vm);                           // 0x005b40d0 (PDB: 0x005b69e0)
    static void Random(VirtualMachine* vm);                                 // 0x005b4110 (PDB: 0x005b6a20)
    static void IsParallelToPrimitive(VirtualMachine* vm);                  // 0x005b4170 (PDB: 0x005b6a80)
    static void JumpingTowardBracedLedge(VirtualMachine* vm);               // 0x005b42b0 (PDB: 0x005b6bc0)

public:
    /* 0x00 */ AnimTarget* mTarget;
    /* 0x04 */ bool mInChooseBest;
    /* 0x05 */ uint8_t pad05[3];
    /* 0x08 */ AnimSequence* mCurrentSequence;
    /* 0x0c */ float mLastHitAngle;
    /* 0x10 */ unsigned int mAttachSeg;
    /* 0x14 */ int mHPoleSwingPhase;
    /* 0x18 */ bool mHPoleAttachIntoSwing;
    /* 0x19 */ uint8_t pad19[3];
};

static_assert(sizeof(NativePlayer) == 0x1c, "NativePlayer size mismatch");
static_assert(offsetof(NativePlayer, mTarget) == 0x00, "NativePlayer::mTarget offset mismatch");
static_assert(offsetof(NativePlayer, mInChooseBest) == 0x04, "NativePlayer::mInChooseBest offset mismatch");
static_assert(offsetof(NativePlayer, mCurrentSequence) == 0x08, "NativePlayer::mCurrentSequence offset mismatch");
static_assert(offsetof(NativePlayer, mLastHitAngle) == 0x0c, "NativePlayer::mLastHitAngle offset mismatch");
static_assert(offsetof(NativePlayer, mAttachSeg) == 0x10, "NativePlayer::mAttachSeg offset mismatch");
static_assert(offsetof(NativePlayer, mHPoleSwingPhase) == 0x14, "NativePlayer::mHPoleSwingPhase offset mismatch");
static_assert(offsetof(NativePlayer, mHPoleAttachIntoSwing) == 0x18, "NativePlayer::mHPoleAttachIntoSwing offset mismatch");

#endif // GAME_PLAYER_NATIVEPLAYER_H
