#include "game/player/nativeplayer.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Physics/MultibodyClient.h"
#include "game/anim/anim.h"
#include "game/anim/animpatternvm.h"
#include "game/main.h"
#include "game/math3d.h"
#include "game/player/markup.h"
#include "game/player/player.h"
#include <cmath>

bool g_interpoBlendMirrorHack = false; // 0x011187c0 (PDB seg3:0x00209a20)

namespace {

constexpr float kInvTwoPi = 0.1591549367f; // 0x00efe4dc
constexpr float kDegToRad = 0.0174532924f; // 0x00f05f20

} // namespace

// 0x005b36e0 (PDB: 0x005b5fe0)
NativePlayer::NativePlayer()
    : mTarget(nullptr)
    , mInChooseBest(false)
    , mCurrentSequence(nullptr)
    , mAttachSeg(0)
{
}

// 0x005b36f0 (PDB: 0x005b5ff0)
NativePlayer::~NativePlayer()
{
    if (mTarget) {
        delete mTarget;
        mTarget = nullptr;
    }
}

// 0x005b3710 (PDB: 0x005b6010)
void NativePlayer::PlayAnim(VirtualMachine* vm)
{
    const float duration = vm->PopFloat();
    const float target = vm->PopFloat();
    const int flags = vm->PopInt();
    const int animId = vm->PopInt();

    AnimProcessor* processor = vm->GetAnimProcessor();
    NativePlayer* nativePlayer = vm->GetNativePlayer();

    Anim anim = {};
    anim.mSpeed = 1.0f;
    anim.mAnimId = static_cast<uint16_t>(animId);
    anim.mRepeatCount = 1;
    anim.mInterpFrames = static_cast<uint16_t>(static_cast<int>(duration));
    anim.mTargetFrame = static_cast<uint16_t>(static_cast<int>(target));

    uint16_t animFlags = static_cast<uint16_t>(flags & 0x03);
    if (flags & 0x04) {
        animFlags |= 0x10;
    }
    if (flags & 0x80) {
        animFlags |= 0x80;
    }

    const bool patternMirror = processor->GetPatternMirrorMode();
    const bool animMirror = ((flags >> 3) & 1) != 0;
    if (patternMirror != animMirror) {
        animFlags |= 0x20;
    }
    anim.mFlags = animFlags;

    if (nativePlayer->mInChooseBest) {
        *nativePlayer->mCurrentSequence << anim;
    } else {
        processor->PushBack(anim);
    }
}

// 0x005b3800 (PDB: 0x005b6100)
void NativePlayer::QueryAnim(VirtualMachine* vm)
{
    const int flags = vm->PopInt();
    const float stopFrame = vm->PopFloat();
    const float startFrame = vm->PopFloat();
    const int animId = vm->PopInt();

    AnimProcessor* processor = vm->GetAnimProcessor();
    AnimComponent* animComp = processor->mAnimComponent->mInstance->animComponent;

    bool result = false;
    if (animId == -1 || animComp->IsAnimationPlaying(animId, 0)) {
        const float curFrame = processor->GetElapsedTime() * 0.01f;
        if (startFrame == -1.0f || startFrame <= curFrame) {
            if (stopFrame == -1.0f || curFrame <= stopFrame) {
                result = true;
            }
        }
    }

    if (flags & 1) {
        const bool curAnimMirrored = ((processor->mFlags & 0x20) == 0x20);
        if (processor->GetPatternMirrorMode() == curAnimMirrored) {
            result = false;
        }
    }

    vm->PushBool(result);
}

// 0x005b3900 (PDB: 0x005b6200)
void NativePlayer::StartCritical(VirtualMachine* vm)
{
    (void)vm;
    gPlayer->CriticalSection = true;
}

// 0x005b3910 (PDB: 0x005b6210)
void NativePlayer::EndCritical(VirtualMachine* vm)
{
    (void)vm;
    gPlayer->CriticalSection = false;
}

// 0x005b3920 (PDB: 0x005b6220)
void NativePlayer::DebugFlag(VirtualMachine* vm)
{
    bool retval = false;
    const unsigned int flagIndex = static_cast<unsigned int>(vm->PopInt());
    if (flagIndex <= 9u) {
        Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
        PlayerProp* prop = static_cast<PlayerProp*>(playerInst->data);
        retval = ((0x01000000u >> flagIndex) & prop->oldData.DebugData.debugMechanicFlags) != 0;
    }
    vm->PushBool(retval);
}

// 0x005b3970 (PDB: 0x005b6270)
void NativePlayer::GetUseFlairMove(VirtualMachine* vm)
{
    TopLevelPlayerState* top =
        static_cast<TopLevelPlayerState*>(gPlayerSM->stateMachine.activeState->state->m_topState);
    vm->PushBool(top->mUseFlairMove);
}

// 0x005b3990 (PDB: 0x005b6290)
void NativePlayer::GetJumpSuccess(VirtualMachine* vm)
{
    vm->PushInt(gPlayer->jumpSuccess);
}

// 0x005b39b0 (PDB: 0x005b62b0)
void NativePlayer::GetDetachOutcome(VirtualMachine* vm)
{
    vm->PushInt(static_cast<int>(gPlayer->detachOutcome));
}

// 0x005b39d0 (PDB: 0x005b62d0)
void NativePlayer::IsSurfaceBraced(VirtualMachine* vm)
{
    TopLevelPlayerState* top =
        static_cast<TopLevelPlayerState*>(gPlayerSM->stateMachine.activeState->state->m_topState);
    bool retval = (top->mHangType == HANG_BRACED);

    Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
    PlayerProp* prop = static_cast<PlayerProp*>(playerInst->data);
    if (prop->oldData.DebugData.debugMechanicFlags & 0x04000000u) {
        retval = false;
    }

    vm->PushBool(retval);
}

// 0x005b3a20 (PDB: 0x005b6320)
void NativePlayer::GetPullupSurface(VirtualMachine* vm)
{
    TopLevelPlayerState* top =
        static_cast<TopLevelPlayerState*>(gPlayerSM->stateMachine.activeState->state->m_topState);
    int surface = static_cast<int>(top->mPullupSurface);

    Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
    PlayerProp* prop = static_cast<PlayerProp*>(playerInst->data);
    const uint8_t dbgSurface = static_cast<uint8_t>(prop->oldData.DebugData.debugPullupSurfaceType);
    if (dbgSurface != PULLUP_NONE) {
        surface = static_cast<int>(dbgSurface);
    }

    vm->PushInt(surface);
}

// 0x005b3a60 (PDB: 0x005b6360)
void NativePlayer::IsFastTraversing(VirtualMachine* vm)
{
    const bool retval = gPlayerSM->fastTrav.IsDoingFastTraversal();
    vm->PushBool(retval);
}

// 0x005b3a90 (PDB: 0x005b6390)
void NativePlayer::IsStickLanding(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->Magnitude < gPlayer->movementMinAnalog);
}

// 0x005b3ac0 (PDB: 0x005b63c0)
void NativePlayer::GetFallDistance(VirtualMachine* vm)
{
    Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
    vm->PushFloat(gPlayer->fallZ - playerInst->position.z);
}

// 0x005b3af0 (PDB: 0x005b63f0)
void NativePlayer::GetFallForwardSpeed(VirtualMachine* vm)
{
    Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
    vm->PushFloat(playerInst->vel.y);
}

// 0x005b3b10 (PDB: 0x005b6410)
void NativePlayer::SetAttachmentSegment(VirtualMachine* vm)
{
    const unsigned int seg = static_cast<unsigned int>(vm->PopInt());
    vm->GetNativePlayer()->mAttachSeg = seg;
}

// 0x005b3b30 (PDB: 0x005b6430)
void NativePlayer::GetTarget(VirtualMachine* vm)
{
    vm->PushNative(vm->GetNativePlayer()->mTarget);
}

// 0x005b3b50 (PDB: 0x005b6450)
void NativePlayer::ChooseBestBegin(VirtualMachine* vm)
{
    vm->GetNativePlayer()->mInChooseBest = true;
}

// 0x005b3b60 (PDB: 0x005b6460)
void NativePlayer::ChooseBestEnd(VirtualMachine* vm)
{
    NativePlayer* nativePlayer = vm->GetNativePlayer();
    nativePlayer->mTarget->PickSequence(vm->GetAnimProcessor());
    nativePlayer->mInChooseBest = false;
}

// 0x005b3b90 (PDB: 0x005b6490)
void NativePlayer::AnimSequenceBegin(VirtualMachine* vm)
{
    NativePlayer* nativePlayer = vm->GetNativePlayer();
    if (nativePlayer->mInChooseBest) {
        nativePlayer->mCurrentSequence = new AnimSequence();
    }
}

// 0x005b3be0 (PDB: 0x005b64e0)
void NativePlayer::AnimSequenceEnd(VirtualMachine* vm)
{
    NativePlayer* nativePlayer = vm->GetNativePlayer();
    if (nativePlayer->mInChooseBest) {
        nativePlayer->mTarget->AddSequence(nativePlayer->mCurrentSequence);
        nativePlayer->mCurrentSequence = nullptr;
    }
}

// 0x005b3c10 (PDB: 0x005b6510)
void NativePlayer::JumpingFromGroundRunningJump(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x01);
}

// 0x005b3c30 (PDB: 0x005b6530)
void NativePlayer::JumpingFromGroundStandingJump(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x02);
}

// 0x005b3c50 (PDB: 0x005b6550)
void NativePlayer::JumpingFromGroundSlope(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x03);
}

// 0x005b3c70 (PDB: 0x005b6570)
void NativePlayer::JumpingFromGroundSwanDive(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x13);
}

// 0x005b3c90 (PDB: 0x005b6590)
void NativePlayer::JumpingFromGroundRoll(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x14);
}

// 0x005b3cb0 (PDB: 0x005b65b0)
void NativePlayer::JumpingFromGroundSlopeBackward(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x04);
}

// 0x005b3cd0 (PDB: 0x005b65d0)
void NativePlayer::JumpingStage2ChangeToCannonBall(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x1a);
}

// 0x005b3cf0 (PDB: 0x005b65f0)
void NativePlayer::JumpingFromHPole(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x11);
}

// 0x005b3d10 (PDB: 0x005b6610)
void NativePlayer::JumpingFromLadder(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x19);
}

// 0x005b3d30 (PDB: 0x005b6630)
void NativePlayer::JumpingFromLedgeAway(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x09);
}

// 0x005b3d50 (PDB: 0x005b6650)
void NativePlayer::JumpingFromLedgeVertical(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x0a);
}

// 0x005b3d70 (PDB: 0x005b6670)
void NativePlayer::JumpingFromLedgeLateralRight(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x08);
}

// 0x005b3d90 (PDB: 0x005b6690)
void NativePlayer::JumpingFromLedgeLateralLeft(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x07);
}

// 0x005b3db0 (PDB: 0x005b66b0)
void NativePlayer::JumpingFromRopeTaut(VirtualMachine* vm)
{
    const bool res =
        (gPlayer->lastAttachedMarkup != nullptr) &&
        ((gPlayer->lastAttachedMarkup->flags & MUD_FLAG_ROPE) != 0) &&
        (gPlayer->jumpMode == 0x10);
    vm->PushBool(res);
}

// 0x005b3df0 (PDB: 0x005b66f0)
void NativePlayer::JumpingFromRopeSwinging(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x12);
}

// 0x005b3e10 (PDB: 0x005b6710)
void NativePlayer::JumpingFromVPole(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x10);
}

// 0x005b3e30 (PDB: 0x005b6730)
void NativePlayer::JumpingFromWallVPole(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x18);
}

// 0x005b3e50 (PDB: 0x005b6750)
void NativePlayer::JumpingFromZipline(VirtualMachine* vm)
{
    vm->PushBool(false);
}

// 0x005b3e60 (PDB: 0x005b6760)
void NativePlayer::JumpingFromWallVertical(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x0d);
}

// 0x005b3e80 (PDB: 0x005b6780)
void NativePlayer::JumpingFromWallLeft(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x0e);
}

// 0x005b3ea0 (PDB: 0x005b67a0)
void NativePlayer::JumpingFromWallRight(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x0f);
}

// 0x005b3ec0 (PDB: 0x005b67c0)
void NativePlayer::JumpingFromWallHeadOn(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x0b);
}

// 0x005b3ee0 (PDB: 0x005b67e0)
void NativePlayer::JumpingFromWallHeadOnBack(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x0c);
}

// 0x005b3f00 (PDB: 0x005b6800)
void NativePlayer::JumpingFromGroundJackieChanStyle(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x15);
}

// 0x005b3f20 (PDB: 0x005b6820)
void NativePlayer::JumpingFromEnemyJackieChanStyle(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x16);
}

// 0x005b3f40 (PDB: 0x005b6840)
void NativePlayer::JumpingFromEnemyMarioStyle(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x17);
}

// 0x005b3f60 (PDB: 0x005b6860)
void NativePlayer::JumpingFromEnemyMarioFStyle(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->jumpMode == 0x1b);
}

// 0x005b3f80 (PDB: 0x005b6880)
void NativePlayer::SetTarget(AnimTarget* targetIn)
{
    if (mTarget) {
        delete mTarget;
    }
    mTarget = targetIn;
}

// PDB: 0x005b68b0 (ICF-merged in retail)
void NativePlayer::SetLastHitAngle(float lastHitAngle)
{
    mLastHitAngle = lastHitAngle;
}

// 0x005b3fb0 (PDB: 0x005b68c0)
void NativePlayer::SetHPoleSwingPhase(int swingPhase)
{
    mHPoleSwingPhase = swingPhase;
}

// 0x005b3fc0 (PDB: 0x005b68d0)
void NativePlayer::SetHPoleAttachIntoSwing(bool attachIntoSwing)
{
    mHPoleAttachIntoSwing = attachIntoSwing;
}

// 0x005b3fd0 (PDB: 0x005b68e0)
void NativePlayer::MirrorHack(VirtualMachine* vm)
{
    (void)vm;
    g_interpoBlendMirrorHack = true;
}

// 0x005b3fe0 (PDB: 0x005b68f0)
void NativePlayer::LastHitAngle(VirtualMachine* vm)
{
    vm->PushFloat(vm->GetNativePlayer()->mLastHitAngle * kInvTwoPi);
}

// 0x005b4010 (PDB: 0x005b6920)
void NativePlayer::HPoleSwingPhase(VirtualMachine* vm)
{
    vm->PushInt(vm->GetNativePlayer()->mHPoleSwingPhase);
}

// 0x005b4030 (PDB: 0x005b6940)
void NativePlayer::HPoleAttachIntoSwing(VirtualMachine* vm)
{
    vm->PushBool(vm->GetNativePlayer()->mHPoleAttachIntoSwing);
}

// 0x005b4050 (PDB: 0x005b6960)
void NativePlayer::IsInWater(VirtualMachine* vm)
{
    vm->PushBool(gPlayer->swimStatus > 0u);
}

// 0x005b4070 (PDB: 0x005b6980)
void NativePlayer::IsPatternMirrored(VirtualMachine* vm)
{
    vm->PushBool(vm->GetAnimProcessor()->GetPatternMirrorMode());
}

// 0x005b4090 (PDB: 0x005b69a0)
void NativePlayer::IsOnMotorcycle(VirtualMachine* vm)
{
    bool result = false;
    if (gPlayer->vehicle) {
        VehicleObjProp* prop = static_cast<VehicleObjProp*>(gPlayer->vehicle->data);
        if (prop->vehicleType == BikeVehicleType) {
            result = true;
        }
    }
    vm->PushBool(result);
}

// 0x005b40d0 (PDB: 0x005b69e0)
void NativePlayer::IsOnForklift(VirtualMachine* vm)
{
    bool result = false;
    if (gPlayer->vehicle) {
        VehicleObjProp* prop = static_cast<VehicleObjProp*>(gPlayer->vehicle->data);
        if (prop->vehicleType == ForkliftVehicleType) {
            result = true;
        }
    }
    vm->PushBool(result);
}

// 0x005b4110 (PDB: 0x005b6a20)
void NativePlayer::Random(VirtualMachine* vm)
{
    int threshold = vm->PopInt();
    int range = vm->PopInt();
    if (range < 0) {
        range = 1;
    }
    if (threshold > range) {
        threshold = range;
    }

    const int roll = MATH3D_rand() % range;
    vm->PushBool(roll < threshold);
}

// 0x005b4170 (PDB: 0x005b6a80)
void NativePlayer::IsParallelToPrimitive(VirtualMachine* vm)
{
    const int stateID = gPlayerSM->stateMachine.activeState->state->m_topState->m_stateID;
    if (stateID == ID_HorizPoleState) {
        const bool retval = HorizPoleState::IsParallel();
        vm->PushBool(retval);
        return;
    }

    if (stateID != ID_JumpState) {
        return;
    }

    if (!gPlayer->jumpTargetMarkup) {
        vm->PushBool(false);
        return;
    }

    if ((gPlayer->jumpTargetType & MUD_FLAG_HORIZPOLE) == 0) {
        return;
    }

    Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
    cdc::Vector3 facing = MATH3D_ConvertAngleToVector(playerInst->rotation.z);
    facing.Normalize3();

    const cdc::Vector3 markupPara =
        PLAYER_PolyLineGetSegmentDirection(gPlayer->jumpTargetMarkup, 0, 0.0f);
    cdc::Vector3 markupPerp = cdc::Vector3::Make(-markupPara.y, markupPara.x, markupPara.z, 0.0f);
    markupPerp.Normalize3();

    const float absDot = std::fabs(cdc::Dot3(facing, markupPerp));
    PlayerProp* prop = static_cast<PlayerProp*>(playerInst->data);
    const float cosMaxAngle = std::cos(prop->oldData.HPole.HPoleMaxSwingingAttachAngle * kDegToRad);
    vm->PushBool(absDot <= cosMaxAngle);
}

// 0x005b42b0 (PDB: 0x005b6bc0)
void NativePlayer::JumpingTowardBracedLedge(VirtualMachine* vm)
{
    if (!gPlayer->jumpTargetMarkup || (gPlayer->jumpTargetType & MUD_FLAG_LEDGEGRAB) == 0) {
        vm->PushBool(false);
        return;
    }

    const cdc::Vector3 up = cdc::Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f);
    const cdc::Vector3 dir = PLAYER_PolyLineGetSegmentDirection(
        gPlayer->jumpTargetMarkup,
        static_cast<int>(gPlayer->jumpSplineT),
        0.0f);

    cdc::Vector3 normal;
    cdc::Cross3(&normal, dir, up);

    cdc::Vector3 col0;
    cdc::Cross3(&col0, normal, up);

    cdc::Matrix ledgeMat;
    ledgeMat.Identity();
    ledgeMat.SetCol0(col0);
    ledgeMat.SetCol1(normal);
    ledgeMat.SetCol2(up);
    ledgeMat.SetTrans(gPlayer->jumpTarget);

    const cdc::Vector3 debugColor = cdc::Vector3::Make(1.0f, 1.0f, 1.0f, 0.0f);
    gMultibodySystem->SetDrawLineProbes(true, debugColor);
    const bool retVal = PLAYER_IsLedgeBraced(ledgeMat);
    gMultibodySystem->SetDrawLineProbes(false, debugColor);

    vm->PushBool(retVal);
}
