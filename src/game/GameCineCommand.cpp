#include "game/GameCineCommand.h"
#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcCine/CineCommandFactory.h"
#include "cdc/runtime/cdcCine/CineController.h"
#include "cdc/runtime/cdcCine/CineLoader.h"
#include "cdc/runtime/cdcCine/CineSplineInstance.h"
#include "game/CDCCine.h"
#include "game/GameCineEntity.h"
#include "game/ResidentCinematic.h"
#include "game/Stream/stream.h"
#include "game/event.h"
#include "game/gameloop.h"
#include "game/instance.h"
#include "game/main.h"
#include <cstdlib>
#include <cstring>

extern GameTracker gameTrackerX; // 0x010e52b0 (PDB: 0x010e7ff0)

extern void TERRAIN_FSFXStack_Set_Primary(uint32_t dtpid, int streamUnitID, float dist); // 0x0046b900
extern void TERRAIN_FSFXStack_Remove(uint32_t dtpid, int streamUnitID);                // 0x0046bb10
extern void TERRAIN_FSFXStack_Adjust(uint32_t dtpid, int streamUnitID, float alpha);   // 0x0046bb60
extern void FX_EndFXInstanceEffects(BaseInstance* instance, int mask);                 // 0x004382e0
extern void FX_KillCinematicParticles();                                               // 0x00436580
extern void* FX_StartFXInstanceEffect(
    BaseInstance* instance,
    Object* object,
    ObjectEffectData* effectData,
    BaseInstance* host,
    int startFrame,
    short segment); // 0x004455e0

namespace {

int ClampInt(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

} // namespace

namespace cdc {

template <> const char* CineCommandCreator<HideCineCommand>::s_name = "Hide";                   // 0x00f14690
template <> const char* CineCommandCreator<HideActorCineCommand>::s_name = "HideActor";         // 0x00f1468c
template <> const char* CineCommandCreator<DebugTextCineCommand>::s_name = "DebugText";         // 0x00f14688
template <> const char* CineCommandCreator<AnimateCineCommand>::s_name = "Animate";             // 0x00f14684
template <> const char* CineCommandCreator<CinematicCineCommand>::s_name = "Cinematic";         // 0x00f14680
template <> const char* CineCommandCreator<ScreenWipeCineCommand>::s_name = "ScreenWipe";       // 0x00f1467c
template <> const char* CineCommandCreator<SoundCineCommand>::s_name = "Sound";                 // 0x00f14678
template <> const char* CineCommandCreator<Sound2DCineCommand>::s_name = "Sound2D";             // 0x00f14674
template <> const char* CineCommandCreator<ScriptMessageCineCommand>::s_name = "ScriptMessage"; // 0x00f14670
template <> const char* CineCommandCreator<FloorCineCommand>::s_name = "Floor";                 // 0x00f1466c
template <> const char* CineCommandCreator<CameraShakeCineCommand>::s_name = "CameraShake";     // 0x00f14668
template <> const char* CineCommandCreator<FSFXCineCommand>::s_name = "FSFX";                   // 0x00f14664
template <> const char* CineCommandCreator<EffectOnceCineCommand>::s_name = "EffectOnce";       // 0x00f14660
template <> const char* CineCommandCreator<CineractiveCineCommand>::s_name = "Cineractive";     // 0x00f1465c
template <> const char* CineCommandCreator<TimescaleCineCommand>::s_name = "Timescale";         // 0x00f14658

// 0x0044d080 (PDB: 0x0044e3a0)
template <>
RuntimeCineCommand* CineCommandCreator<HideCineCommand>::Load(DataLoader& loader)
{
    HideCineCommand* cmd = new HideCineCommand();
    if (cmd != nullptr) {
        cmd->m_hidden = (loader.LoadByte() != 0);
    }
    return cmd;
}

// 0x0044d110 (PDB: 0x0044e430)
template <>
RuntimeCineCommand* CineCommandCreator<HideActorCineCommand>::Load(DataLoader& loader)
{
    HideActorCineCommand* cmd = new HideActorCineCommand();
    if (cmd != nullptr) {
        cmd->m_id = loader.LoadLong();
        cmd->m_hidden = (loader.LoadByte() != 0);
    }
    return cmd;
}

// 0x0044ebf0 (PDB: 0x0044ff10)
template <>
RuntimeCineCommand* CineCommandCreator<DebugTextCineCommand>::Load(DataLoader& loader)
{
    DebugTextCineCommand* cmd = new DebugTextCineCommand();
    if (cmd != nullptr) {
        cmd->m_pText = loader.LoadIdentifier();
        loader.m_stringPointers.push_back(&cmd->m_pText);
        cmd->m_duration = loader.LoadLong();
    }
    return cmd;
}

// 0x0044d1c0 (PDB: 0x0044e4e0)
template <>
RuntimeCineCommand* CineCommandCreator<AnimateCineCommand>::Load(DataLoader& loader)
{
    AnimateCineCommand* cmd = new AnimateCineCommand();
    if (cmd != nullptr) {
        cmd->m_mode = loader.LoadLong();
        cmd->m_animID = loader.LoadLong();
        cmd->m_section = loader.LoadLong();
        cmd->m_fadeFrames = loader.LoadLong();
        cmd->m_startFrame = loader.LoadLong();
        cmd->m_force = (loader.LoadByte() != 0);
    }
    return cmd;
}

// 0x0044ecb0 (PDB: 0x0044ffd0)
template <>
RuntimeCineCommand* CineCommandCreator<CinematicCineCommand>::Load(DataLoader& loader)
{
    CinematicCineCommand* cmd = new CinematicCineCommand();
    if (cmd != nullptr) {
        cmd->m_unitID = loader.LoadLong();
        cmd->m_load = loader.LoadShort();
        cmd->m_cameraControl = loader.LoadShort();
        cmd->m_channels = loader.LoadShort();
        cmd->m_positionsAfterPlayback = loader.LoadShort();
        cmd->m_endTriggerID = loader.LoadLong();
        cmd->m_pDataPointer = reinterpret_cast<const char*>(static_cast<uintptr_t>(static_cast<uint32_t>(loader.LoadLong())));
        cmd->m_dataSize = loader.LoadLong();
        cmd->m_pCinematic = loader.LoadIdentifier();
        loader.m_stringPointers.push_back(&cmd->m_pCinematic);
    }
    return cmd;
}

// 0x0044d370 (PDB: 0x0044e690)
template <>
RuntimeCineCommand* CineCommandCreator<ScreenWipeCineCommand>::Load(DataLoader& loader)
{
    ScreenWipeCineCommand* cmd = new ScreenWipeCineCommand();
    if (cmd != nullptr) {
        cmd->m_mode = loader.LoadShort();
        cmd->m_action = loader.LoadShort();
        cmd->m_duration = loader.LoadShort();
    }
    return cmd;
}

// 0x0044d480 (PDB: 0x0044e7a0)
template <>
RuntimeCineCommand* CineCommandCreator<SoundCineCommand>::Load(DataLoader& loader)
{
    SoundCineCommand* cmd = new SoundCineCommand();
    if (cmd != nullptr) {
        cmd->m_mode = loader.LoadShort();
        cmd->m_id = loader.LoadShort();
    }
    return cmd;
}

// 0x0044d510 (PDB: 0x0044e830)
template <>
RuntimeCineCommand* CineCommandCreator<Sound2DCineCommand>::Load(DataLoader& loader)
{
    Sound2DCineCommand* cmd = new Sound2DCineCommand();
    if (cmd != nullptr) {
        cmd->m_mode = loader.LoadShort();
        cmd->m_id = loader.LoadLong();
    }
    return cmd;
}

// 0x0044d5b0 (PDB: 0x0044e8d0)
template <>
RuntimeCineCommand* CineCommandCreator<ScriptMessageCineCommand>::Load(DataLoader& loader)
{
    ScriptMessageCineCommand* cmd = new ScriptMessageCineCommand();
    if (cmd != nullptr) {
        cmd->m_unitID = loader.LoadLong();
        cmd->m_triggerID = loader.LoadLong();
    }
    return cmd;
}

// 0x0044d660 (PDB: 0x0044e980)
template <>
RuntimeCineCommand* CineCommandCreator<FloorCineCommand>::Load(DataLoader& loader)
{
    FloorCineCommand* cmd = new FloorCineCommand();
    if (cmd != nullptr) {
        cmd->m_active = (loader.LoadByte() != 0);
    }
    return cmd;
}

// 0x0044d6b0 (PDB: 0x0044e9d0)
template <>
RuntimeCineCommand* CineCommandCreator<CameraShakeCineCommand>::Load(DataLoader& loader)
{
    CameraShakeCineCommand* cmd = new CameraShakeCineCommand();
    if (cmd != nullptr) {
        cmd->m_durationInSeconds = loader.LoadFloat();
        cmd->m_amplitude = loader.LoadFloat();
        cmd->m_bDoPadShock = (loader.LoadByte() != 0);
        cmd->m_bEnableRamp = (loader.LoadByte() != 0);
        if (cmd->m_bEnableRamp) {
            cmd->m_rampUpTime = loader.LoadFloat();
            cmd->m_rampDownTime = loader.LoadFloat();
        }
    }
    return cmd;
}

// 0x0044d8a0 (PDB: 0x0044ebc0)
template <>
RuntimeCineCommand* CineCommandCreator<FSFXCineCommand>::Load(DataLoader& loader)
{
    FSFXCineCommand* cmd = new FSFXCineCommand();
    if (cmd != nullptr) {
        cmd->m_activationType = loader.LoadShort();
        cmd->m_fsfxID = static_cast<unsigned int>(loader.LoadLong());
        cmd->m_finalAlpha = loader.LoadFloat();
        cmd->m_unitID = loader.LoadLong();
        cmd->m_bEnableFade = (loader.LoadByte() != 0);
        if (cmd->m_bEnableFade) {
            cmd->m_fadeTime = loader.LoadFloat();
            for (int i = 0; i < 64; ++i) {
                cmd->m_curveShape[i] = loader.LoadFloat();
            }
        }
    }
    return cmd;
}

// 0x0044dcd0 (PDB: 0x0044eff0)
template <>
RuntimeCineCommand* CineCommandCreator<EffectOnceCineCommand>::Load(DataLoader& loader)
{
    EffectOnceCineCommand* cmd = new EffectOnceCineCommand();
    if (cmd != nullptr) {
        const int count = loader.LoadLong();
        ObjectEffectData buf[64] = {};
        for (int i = 0; i < count; ++i) {
            buf[i].effectNumber = loader.LoadByte();
            buf[i].modifierList[0] = static_cast<int8_t>(loader.LoadByte());
            buf[i].modifierList[1] = static_cast<int8_t>(loader.LoadByte());
            buf[i].modifierList[2] = static_cast<int8_t>(loader.LoadByte());
        }
        cmd->SetEffectDatas(count, buf);
    }
    return cmd;
}

// 0x0044de20 (PDB: 0x0044f140)
template <>
RuntimeCineCommand* CineCommandCreator<CineractiveCineCommand>::Load(DataLoader& loader)
{
    CineractiveCineCommand* cmd = new CineractiveCineCommand();
    if (cmd != nullptr) {
        cmd->m_bStartCineractive = (loader.LoadByte() != 0);
        cmd->m_yawRange = loader.LoadFloat();
        cmd->m_pitchRange = loader.LoadFloat();
    }
    return cmd;
}

// 0x0044dfa0 (PDB: 0x0044f2c0)
template <>
RuntimeCineCommand* CineCommandCreator<TimescaleCineCommand>::Load(DataLoader& loader)
{
    TimescaleCineCommand* cmd = new TimescaleCineCommand();
    if (cmd != nullptr) {
        cmd->m_targetPct = loader.LoadLong();
        cmd->m_bUseRamp = (loader.LoadByte() != 0);
        if (cmd->m_bUseRamp) {
            cmd->m_rampTime = loader.LoadFloat();
            for (int i = 0; i < 64; ++i) {
                cmd->m_curveShape[i] = loader.LoadFloat();
            }
        }
        cmd->m_bRampActive = false;
    }
    return cmd;
}

} // namespace cdc

// GetName overrides
const char* HideCineCommand::GetName() const { return cdc::CineCommandCreator<HideCineCommand>::s_name; }
const char* HideActorCineCommand::GetName() const { return cdc::CineCommandCreator<HideActorCineCommand>::s_name; }
const char* DebugTextCineCommand::GetName() const { return cdc::CineCommandCreator<DebugTextCineCommand>::s_name; }
const char* AnimateCineCommand::GetName() const { return cdc::CineCommandCreator<AnimateCineCommand>::s_name; }
const char* CinematicCineCommand::GetName() const { return cdc::CineCommandCreator<CinematicCineCommand>::s_name; }
const char* ScreenWipeCineCommand::GetName() const { return cdc::CineCommandCreator<ScreenWipeCineCommand>::s_name; }
const char* SoundCineCommand::GetName() const { return cdc::CineCommandCreator<SoundCineCommand>::s_name; }
const char* Sound2DCineCommand::GetName() const { return cdc::CineCommandCreator<Sound2DCineCommand>::s_name; }
const char* ScriptMessageCineCommand::GetName() const { return cdc::CineCommandCreator<ScriptMessageCineCommand>::s_name; }
const char* FloorCineCommand::GetName() const { return cdc::CineCommandCreator<FloorCineCommand>::s_name; }
const char* CameraShakeCineCommand::GetName() const { return cdc::CineCommandCreator<CameraShakeCineCommand>::s_name; }
const char* FSFXCineCommand::GetName() const { return cdc::CineCommandCreator<FSFXCineCommand>::s_name; }
const char* EffectOnceCineCommand::GetName() const { return cdc::CineCommandCreator<EffectOnceCineCommand>::s_name; }
const char* CineractiveCineCommand::GetName() const { return cdc::CineCommandCreator<CineractiveCineCommand>::s_name; }
const char* TimescaleCineCommand::GetName() const { return cdc::CineCommandCreator<TimescaleCineCommand>::s_name; }

// 0x0044d0d0 (PDB: 0x0044e3f0 / ?Activate@HideCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void HideCineCommand::Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& /*data*/) const
{
    if (cdc::CineEntity* pEntity = splineInst.AsCineThreeDSplineInstance() ? splineInst.AsCineThreeDSplineInstance()->GetEntity() : nullptr) {
        pEntity->Hide(m_hidden);
    }
}

// 0x0044d180 (PDB: 0x0044e4a0 / ?Activate@HideActorCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void HideActorCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& /*data*/) const
{
    HideActor(m_id, m_hidden);
}

// 0x0044d1a0 (PDB: 0x0044e4c0 / ?Activate@DebugTextCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void DebugTextCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec == cdc::FULL_UPDATE) {
        DisplayString(m_pText, m_duration);
    }
}

// 0x0044e5d0 (PDB: 0x0044f8f0 / ?Activate@AnimateCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void AnimateCineCommand::Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    cdc::CineThreeDSplineInstance* p3d = splineInst.AsCineThreeDSplineInstance();
    if (p3d == nullptr) {
        return;
    }
    cdc::CineEntity* pEntity = p3d->GetEntity();
    if (pEntity == nullptr || std::strcmp(pEntity->GetName(), cdc::CineEntityCreator<GameCineEntity>::s_name) != 0) {
        return;
    }
    GameCineEntity* pGameEntity = static_cast<GameCineEntity*>(pEntity);
    if (pGameEntity->m_pInstance == nullptr) {
        return;
    }
    CDCCine_Animate(pGameEntity->m_pInstance, m_mode, m_animID, m_section, m_fadeFrames, m_startFrame);
    if (m_force) {
        pGameEntity->m_animationControlled = true;
    }
}

// 0x0044d2c0 (PDB: 0x0044e5e0 / ?Activate@CinematicCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void CinematicCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    const bool restorePos = (m_positionsAfterPlayback == 0);
    if (m_load == 0) {
        if (!CDCCine_CinematicLoaded(m_pCinematic)) {
            CDCCine_CreateCinematic(m_pCinematic, m_unitID, m_cameraControl != 0, restorePos, m_endTriggerID);
        }
        if (CDCCine_CinematicLoaded(m_pCinematic)) {
            CDCCine_PlayCinematic();
        }
        SetSyncToCinematic(true);
    } else if (m_load == 1) {
        PlayResidentCinematic(
            m_pCinematic,
            m_unitID,
            m_cameraControl != 0,
            restorePos,
            m_endTriggerID,
            m_pDataPointer,
            m_dataSize);
    }
}

// 0x0044d420 (PDB: 0x0044e740 / ?Activate@ScreenWipeCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void ScreenWipeCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    int frames = m_duration;
    if (m_action == 1) {
        frames = -30;
    } else if (m_action == 2) {
        frames = 30;
    }
    if (m_action != 0) {
        const int target = (frames > 0) ? 0 : 100;
        GAMELOOP_SetScreenWipe(m_mode, target, std::abs(frames));
    }
}

// 0x0044e650 (PDB: 0x0044f970 / ?Activate@SoundCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void SoundCineCommand::Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    cdc::CineThreeDSplineInstance* p3d = splineInst.AsCineThreeDSplineInstance();
    if (p3d == nullptr) {
        return;
    }
    cdc::CineEntity* pEntity = p3d->GetEntity();
    if (pEntity == nullptr || std::strcmp(pEntity->GetName(), cdc::CineEntityCreator<GameCineEntity>::s_name) != 0) {
        return;
    }
    GameCineEntity* pGameEntity = static_cast<GameCineEntity*>(pEntity);
    CDCCine_Sound(pGameEntity->m_pInstance, m_mode, m_id);
}

// 0x0044d590 (PDB: 0x0044e8b0 / ?Activate@Sound2DCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void Sound2DCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec == cdc::FULL_UPDATE) {
        CDCCine_Sound2D(m_mode, m_id);
    }
}

// 0x0044d640 (PDB: 0x0044e960 / ?Activate@ScriptMessageCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void ScriptMessageCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec == cdc::FULL_UPDATE) {
        CDCCine_CallTrigger(m_unitID, m_triggerID);
    }
}

// 0x0044e6c0 (PDB: 0x0044f9e0 / ?Activate@FloorCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void FloorCineCommand::Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& /*data*/) const
{
    cdc::CineThreeDSplineInstance* p3d = splineInst.AsCineThreeDSplineInstance();
    if (p3d == nullptr) {
        return;
    }
    cdc::CineEntity* pEntity = p3d->GetEntity();
    if (pEntity == nullptr || std::strcmp(pEntity->GetName(), cdc::CineEntityCreator<GameCineEntity>::s_name) != 0) {
        return;
    }
    static_cast<GameCineEntity*>(pEntity)->SetFloor(m_active);
}

// 0x0044d7d0 (PDB: 0x0044eaf0 / ?Activate@CameraShakeCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void CameraShakeCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    const int scale = ClampInt(static_cast<int>(m_amplitude * 4096.0f), 0, 0x1000);
    const int durationFrames = ClampInt(static_cast<int>(m_durationInSeconds * 30.0f), 0, 0x7fff);
    if (m_bEnableRamp) {
        const int fadeIn = static_cast<int>(m_rampUpTime * 30.0f);
        const int fadeOut = static_cast<int>(m_rampDownTime * 30.0f);
        const int sustain = durationFrames - fadeIn - fadeOut;
        CDCCine_CameraShakeRamp(fadeIn, sustain, fadeOut, scale, m_bDoPadShock);
    } else {
        CDCCine_CameraShake(durationFrames, scale, m_bDoPadShock);
    }
}

// 0x0044d890 (PDB: 0x0044ebb0 / ?NotifyCineDataInstanceDestroyed@CameraShakeCineCommand@@QAEXXZ)
void CameraShakeCineCommand::NotifyCineDataInstanceDestroyed()
{
    CDCCine_CameraShakeStop();
}

// 0x0044da20 (PDB: 0x0044ed40 / ?UpdateFSFXFromCineCommand@FSFXCineCommand@@QAEXPAUFSFXLink@UnitData@dtp@@M@Z)
void FSFXCineCommand::UpdateFSFXFromCineCommand(dtp::UnitData::FSFXLink* link, float dt)
{
    if (!m_bActivated) {
        return;
    }
    m_timeSinceActivation += dt;
    if (m_timeSinceActivation <= m_fadeTime) {
        const int idx = static_cast<int>((m_timeSinceActivation / m_fadeTime) * 63.0f + 0.5f);
        const float factor = (m_activationType == 0) ? (1.0f - m_curveShape[idx]) : m_curveShape[idx];
        const float alpha = factor * m_finalAlpha;
        link->alpha = alpha;
        TERRAIN_FSFXStack_Adjust(link->ID, -1, alpha);
    } else {
        m_bActivated = false;
        if (m_activationType == 0) {
            link->bEnabled = false;
            TERRAIN_FSFXStack_Remove(link->ID, -1);
        } else {
            link->alpha = m_finalAlpha;
            TERRAIN_FSFXStack_Adjust(link->ID, -1, m_finalAlpha);
        }
    }
}

// 0x0044db10 (PDB: 0x0044ee30 / ?Activate@FSFXCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void FSFXCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    StreamUnit* unit = STREAM_GetStreamUnitWithID(m_unitID);
    if (unit == nullptr || unit->level == nullptr || unit->level->pUnitData == nullptr) {
        return;
    }
    dtp::UnitData* unitData = unit->level->pUnitData;
    FSFXCineCommand* mutableThis = const_cast<FSFXCineCommand*>(this);
    for (uint32_t i = 0; i < unitData->m_numFSFX; ++i) {
        dtp::UnitData::FSFXLink& link = unitData->m_pFSFX[i];
        if (link.ID != m_fsfxID) {
            continue;
        }
        if (m_bEnableFade) {
            mutableThis->m_bActivated = true;
            mutableThis->m_timeSinceActivation = 0.0f;
            link.bEnabled = true;
            TERRAIN_FSFXStack_Set_Primary(link.ID, unit->level->streamUnitID, -1.0f);
            mutableThis->UpdateFSFXFromCineCommand(&link, 0.0f);
        } else if (m_activationType == 0) {
            link.bEnabled = false;
            TERRAIN_FSFXStack_Remove(link.ID, unit->level->streamUnitID);
        } else {
            link.bEnabled = true;
            link.alpha = m_finalAlpha;
            TERRAIN_FSFXStack_Set_Primary(link.ID, unit->level->streamUnitID, -1.0f);
            TERRAIN_FSFXStack_Adjust(link.ID, unit->level->streamUnitID, m_finalAlpha);
        }
    }
}

// 0x0044dc40 (PDB: 0x0044ef60 / ?NotifyCineDataInstanceDestroyed@FSFXCineCommand@@QAEXXZ)
void FSFXCineCommand::NotifyCineDataInstanceDestroyed()
{
    if (!m_bActivated) {
        return;
    }
    StreamUnit* unit = STREAM_GetStreamUnitWithID(m_unitID);
    if (unit != nullptr && unit->level != nullptr && unit->level->pUnitData != nullptr) {
        dtp::UnitData* unitData = unit->level->pUnitData;
        for (uint32_t i = 0; i < unitData->m_numFSFX; ++i) {
            dtp::UnitData::FSFXLink& link = unitData->m_pFSFX[i];
            if (link.ID == m_fsfxID) {
                link.bEnabled = false;
                TERRAIN_FSFXStack_Remove(link.ID, unit->level->streamUnitID);
                break;
            }
        }
    }
    m_bActivated = false;
}

// 0x0044cf90 (PDB: 0x0044e2b0 / ?SetEffectDatas@EffectOnceCineCommand@@QAEXHPAUObjectEffectData@@@Z)
void EffectOnceCineCommand::SetEffectDatas(int count, ObjectEffectData* pEffects)
{
    m_numEffects = count;
    if (m_pEffects != nullptr) {
        cdc::Alloc::Default()->Free(m_pEffects);
        m_pEffects = nullptr;
    }
    m_pEffects = static_cast<ObjectEffectData*>(
        cdc::Alloc::Default()->Alloc(static_cast<unsigned int>(count) * sizeof(ObjectEffectData), cdc::kMemTagDefault));
    if (m_pEffects != nullptr && pEffects != nullptr) {
        std::memcpy(m_pEffects, pEffects, static_cast<size_t>(count) * sizeof(ObjectEffectData));
    }
}

// 0x0044d010 / 0x0044d040 (PDB: 0x0044e330 / 0x0044e360)
EffectOnceCineCommand::~EffectOnceCineCommand()
{
    if (m_pEffects != nullptr) {
        cdc::Alloc::Default()->Free(m_pEffects);
        m_pEffects = nullptr;
    }
}

// 0x0044dd90 (PDB: 0x0044f0b0 / ?Activate@EffectOnceCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void EffectOnceCineCommand::Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    cdc::CineThreeDSplineInstance* p3d = splineInst.AsCineThreeDSplineInstance();
    if (p3d == nullptr) {
        return;
    }
    cdc::CineEntity* pEntity = p3d->GetEntity();
    if (pEntity == nullptr) {
        return;
    }
    GameCineEntity* pGameEntity = static_cast<GameCineEntity*>(pEntity);
    for (int i = 0; i < m_numEffects; ++i) {
        Instance* inst = pGameEntity->m_pInstance;
        if (inst != nullptr) {
            void* fx = FX_StartFXInstanceEffect(inst, inst->object, &m_pEffects[i], nullptr, 0, 0xff);
            if (fx != nullptr) {
                *(reinterpret_cast<uint8_t*>(fx) + 0x11) |= 0x80;
            }
        }
    }
}

// 0x0044de00 (PDB: 0x0044f120 / ?NotifyCineDataInstanceDestroyed@EffectOnceCineCommand@@QAEXXZ)
void EffectOnceCineCommand::NotifyCineDataInstanceDestroyed()
{
    FX_EndFXInstanceEffects(nullptr, 0x8000);
    FX_KillCinematicParticles();
}

// 0x0044dec0 (PDB: 0x0044f1e0 / ?Activate@CineractiveCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void CineractiveCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    cdc::CineDataInstance* pInst = cdc::CineController::s_pInstance->m_pBlockingCineDataInstance;
    if (pInst != nullptr) {
        pInst->m_blCineractive = m_bStartCineractive;
        pInst->m_eulCineractiveRotation.x = m_pitchRange;
        pInst->m_eulCineractiveRotation.y = 0.0f;
        pInst->m_eulCineractiveRotation.z = m_yawRange;
        pInst->m_eulCineractiveRotation.w = 0.0f;
    }
}

// 0x0044df30 (PDB: 0x0044f250 / ?UpdateTimescale@TimescaleCineCommand@@QAEXM@Z)
void TimescaleCineCommand::UpdateTimescale(float dt)
{
    m_timeSinceActivation += dt;
    if (m_timeSinceActivation >= m_rampTime) {
        m_bRampActive = false;
        EVENT_SetTimeAdjustment(m_targetPct, 0);
    } else {
        const int idx = static_cast<int>((m_timeSinceActivation / m_rampTime) * 64.0f);
        const int pct = static_cast<int>((m_curveShape[idx] * m_deltaPct + m_startingPct) * 100.0f);
        EVENT_SetTimeAdjustment(pct, 0);
    }
}

// 0x0044e0a0 (PDB: 0x0044f3c0 / ?Activate@TimescaleCineCommand@@UBEXAAVCineSplineInstance@cdc@@AAVNodeActivateData@3@@Z)
void TimescaleCineCommand::Activate(cdc::CineSplineInstance& /*splineInst*/, cdc::NodeActivateData& data) const
{
    if (data.m_updateSpec != cdc::FULL_UPDATE) {
        return;
    }
    if (!m_bUseRamp) {
        EVENT_SetTimeAdjustment(m_targetPct, 0);
    } else {
        TimescaleCineCommand* mutableThis = const_cast<TimescaleCineCommand*>(this);
        mutableThis->m_startingPct = gameTrackerX.speedMultiplier;
        mutableThis->m_timeSinceActivation = 0.0f;
        mutableThis->m_bRampActive = true;
        mutableThis->m_deltaPct = static_cast<float>(m_targetPct) * 0.01f - mutableThis->m_startingPct;
    }
}

// 0x0044e0f0 (PDB: 0x0044f410 / ?NotifyCineDataInstanceDestroyed@TimescaleCineCommand@@QAEXXZ)
void TimescaleCineCommand::NotifyCineDataInstanceDestroyed()
{
    EVENT_SetTimeAdjustment(100, 0);
}

// 0x0044ef30 (PDB: 0x00450250 / ?RegisterGameCineCommands@@YAXXZ)
void RegisterGameCineCommands()
{
    cdc::RegisterCineCommand<HideCineCommand>();
    cdc::RegisterCineCommand<HideActorCineCommand>();
    cdc::RegisterCineCommand<DebugTextCineCommand>();
    cdc::RegisterCineCommand<AnimateCineCommand>();
    cdc::RegisterCineCommand<CinematicCineCommand>();
    cdc::RegisterCineCommand<ScreenWipeCineCommand>();
    cdc::RegisterCineCommand<SoundCineCommand>();
    cdc::RegisterCineCommand<Sound2DCineCommand>();
    cdc::RegisterCineCommand<ScriptMessageCineCommand>();
    cdc::RegisterCineCommand<FloorCineCommand>();
    cdc::RegisterCineCommand<CameraShakeCineCommand>();
    cdc::RegisterCineCommand<FSFXCineCommand>();
    cdc::RegisterCineCommand<EffectOnceCineCommand>();
    cdc::RegisterCineCommand<CineractiveCineCommand>();
    cdc::RegisterCineCommand<TimescaleCineCommand>();
}
