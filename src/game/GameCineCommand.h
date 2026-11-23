#pragma once

#ifndef GAME_GAMECINECOMMAND_H
#define GAME_GAMECINECOMMAND_H

#include "cdc/runtime/cdcCine/CineCommand.h"
#include "game/obtable.h"
#include "game/signal.h"
#include <cstddef>
#include <cstdint>

// Size: 0x08 bytes (TI: 0x5e46)
class HideCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<HideCineCommand> {
public:
    HideCineCommand() : m_hidden(false) {}
    ~HideCineCommand() override = default;

    // 0x0044e4c0 (PDB: 0x0044f7e0)
    const char* GetName() const override;
    // 0x0044d0d0 (PDB: 0x0044e3f0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    bool GetHidden() const { return m_hidden; }
    bool& GetHiddenRef() { return m_hidden; }

    /* 0x04 */ bool m_hidden;
};
static_assert(sizeof(HideCineCommand) == 0x08, "HideCineCommand size mismatch");

// Size: 0x0c bytes (TI: 0x5e24)
class HideActorCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<HideActorCineCommand> {
public:
    HideActorCineCommand() : m_id(0), m_hidden(false) {}
    ~HideActorCineCommand() override = default;

    // 0x0044e500 (PDB: 0x0044f7f0)
    const char* GetName() const override;
    // 0x0044d180 (PDB: 0x0044e4a0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    int GetID() const { return m_id; }
    int& GetIDRef() { return m_id; }
    bool GetHidden() const { return m_hidden; }
    bool& GetHiddenRef() { return m_hidden; }

    /* 0x04 */ int m_id;
    /* 0x08 */ bool m_hidden;
};
static_assert(sizeof(HideActorCineCommand) == 0x0c, "HideActorCineCommand size mismatch");

// Size: 0x0c bytes (TI: 0x5fbe)
class DebugTextCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<DebugTextCineCommand> {
public:
    DebugTextCineCommand() : m_pText(nullptr), m_duration(60) {}
    ~DebugTextCineCommand() override = default;

    // 0x0044e510 (PDB: 0x0044f800)
    const char* GetName() const override;
    // 0x0044d1a0 (PDB: 0x0044e4c0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    const char* GetText() const { return m_pText; }
    const char*& GetTextRef() { return m_pText; }
    int GetDuration() const { return m_duration; }
    int& GetDurationRef() { return m_duration; }

    /* 0x04 */ const char* m_pText;
    /* 0x08 */ int m_duration;
};
static_assert(sizeof(DebugTextCineCommand) == 0x0c, "DebugTextCineCommand size mismatch");

// Size: 0x1c bytes
class AnimateCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<AnimateCineCommand> {
public:
    AnimateCineCommand()
        : m_mode(1)
        , m_animID(0)
        , m_section(0)
        , m_fadeFrames(0)
        , m_startFrame(0x1000)
        , m_force(false)
    {
    }
    ~AnimateCineCommand() override = default;

    // 0x0044e520 (PDB: 0x0044f810)
    const char* GetName() const override;
    // 0x0044e5d0 (PDB: 0x0044f8f0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    /* 0x04 */ int m_mode;
    /* 0x08 */ int m_animID;
    /* 0x0c */ int m_section;
    /* 0x10 */ int m_fadeFrames;
    /* 0x14 */ int m_startFrame;
    /* 0x18 */ bool m_force;
};
static_assert(sizeof(AnimateCineCommand) == 0x1c, "AnimateCineCommand size mismatch");

// Size: 0x20 bytes (TI: 0x5e75)
class CinematicCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<CinematicCineCommand> {
public:
    CinematicCineCommand()
        : m_unitID(0)
        , m_load(0)
        , m_cameraControl(0)
        , m_channels(0)
        , m_positionsAfterPlayback(0)
        , m_endTriggerID(0)
        , m_pDataPointer(nullptr)
        , m_dataSize(0)
        , m_pCinematic(nullptr)
    {
    }
    ~CinematicCineCommand() override = default;

    // 0x0044e530 (PDB: 0x0044f820)
    const char* GetName() const override;
    // 0x0044d2c0 (PDB: 0x0044e5e0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    int GetUnitID() const { return m_unitID; }
    int& GetUnitIDRef() { return m_unitID; }
    int16_t GetLoad() const { return m_load; }
    int16_t& GetLoadRef() { return m_load; }
    int16_t GetCameraControl() const { return m_cameraControl; }
    int16_t& GetCameraControlRef() { return m_cameraControl; }
    int16_t GetChannels() const { return m_channels; }
    int16_t& GetChannelsRef() { return m_channels; }
    int16_t GetPositionsAfterPlayback() const { return m_positionsAfterPlayback; }
    int16_t& GetPositionsAfterPlaybackRef() { return m_positionsAfterPlayback; }
    int GetEndTriggerID() const { return m_endTriggerID; }
    int& GetEndTriggerIDRef() { return m_endTriggerID; }
    const char* GetDataPointer() const { return m_pDataPointer; }
    const char*& GetDataPointerRef() { return m_pDataPointer; }
    int GetDataSize() const { return m_dataSize; }
    int& GetDataSizeRef() { return m_dataSize; }
    const char* GetCinematic() const { return m_pCinematic; }
    const char*& GetCinematicRef() { return m_pCinematic; }

    /* 0x04 */ int m_unitID;
    /* 0x08 */ int16_t m_load;
    /* 0x0a */ int16_t m_cameraControl;
    /* 0x0c */ int16_t m_channels;
    /* 0x0e */ int16_t m_positionsAfterPlayback;
    /* 0x10 */ int m_endTriggerID;
    /* 0x14 */ const char* m_pDataPointer;
    /* 0x18 */ int m_dataSize;
    /* 0x1c */ const char* m_pCinematic;
};
static_assert(sizeof(CinematicCineCommand) == 0x20, "CinematicCineCommand size mismatch");

// Size: 0x0c bytes (TI: 0x5e86)
class ScreenWipeCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<ScreenWipeCineCommand> {
public:
    ScreenWipeCineCommand() : m_mode(0), m_action(0), m_duration(0) {}
    ~ScreenWipeCineCommand() override = default;

    // 0x0044e540 (PDB: 0x0044f830)
    const char* GetName() const override;
    // 0x0044d420 (PDB: 0x0044e740)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    int16_t GetMode() const { return m_mode; }
    int16_t& GetModeRef() { return m_mode; }
    int16_t GetAction() const { return m_action; }
    int16_t& GetActionRef() { return m_action; }
    int16_t GetDuration() const { return m_duration; }
    int16_t& GetDurationRef() { return m_duration; }

    /* 0x04 */ int16_t m_mode;
    /* 0x06 */ int16_t m_action;
    /* 0x08 */ int16_t m_duration;
};
static_assert(sizeof(ScreenWipeCineCommand) == 0x0c, "ScreenWipeCineCommand size mismatch");

// Size: 0x08 bytes
class SoundCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<SoundCineCommand> {
public:
    SoundCineCommand() : m_mode(1), m_id(0) {}
    ~SoundCineCommand() override = default;

    // 0x0044e550 (PDB: 0x0044f840)
    const char* GetName() const override;
    // 0x0044e650 (PDB: 0x0044f970)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    /* 0x04 */ int16_t m_mode;
    /* 0x06 */ int16_t m_id;
};
static_assert(sizeof(SoundCineCommand) == 0x08, "SoundCineCommand size mismatch");

// Size: 0x0c bytes (TI: 0x5ddb)
class Sound2DCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<Sound2DCineCommand> {
public:
    Sound2DCineCommand() : m_mode(1), m_id(0) {}
    ~Sound2DCineCommand() override = default;

    // 0x0044e550 / 0x0044f840
    const char* GetName() const override;
    // 0x0044d590 (PDB: 0x0044e8b0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    int16_t GetMode() const { return m_mode; }
    int16_t& GetModeRef() { return m_mode; }
    int GetID() const { return m_id; }
    int& GetIDRef() { return m_id; }

    /* 0x04 */ int16_t m_mode;
    /* 0x08 */ int m_id;
};
static_assert(sizeof(Sound2DCineCommand) == 0x0c, "Sound2DCineCommand size mismatch");

// Size: 0x0c bytes (TI: 0x5dc8)
class ScriptMessageCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<ScriptMessageCineCommand> {
public:
    ScriptMessageCineCommand() : m_unitID(0), m_triggerID(0) {}
    ~ScriptMessageCineCommand() override = default;

    // 0x0044e560 (PDB: 0x0044f880)
    const char* GetName() const override;
    // 0x0044d640 (PDB: 0x0044e960)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    int GetUnitID() const { return m_unitID; }
    int& GetUnitIDRef() { return m_unitID; }
    int GetTriggerID() const { return m_triggerID; }
    int& GetTriggerIDRef() { return m_triggerID; }

    /* 0x04 */ int m_unitID;
    /* 0x08 */ int m_triggerID;
};
static_assert(sizeof(ScriptMessageCineCommand) == 0x0c, "ScriptMessageCineCommand size mismatch");

// Size: 0x08 bytes (TI: 0x5fa9)
class FloorCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<FloorCineCommand> {
public:
    FloorCineCommand() : m_active(false) {}
    ~FloorCineCommand() override = default;

    // 0x0044e570 (PDB: 0x0044f890)
    const char* GetName() const override;
    // 0x0044e6c0 (PDB: 0x0044f9e0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    bool GetActive() const { return m_active; }
    bool& GetActiveRef() { return m_active; }

    /* 0x04 */ bool m_active;
};
static_assert(sizeof(FloorCineCommand) == 0x08, "FloorCineCommand size mismatch");

// Size: 0x18 bytes (TI: 0x5fd0)
class CameraShakeCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<CameraShakeCineCommand> {
public:
    CameraShakeCineCommand()
        : m_durationInSeconds(0.0f)
        , m_amplitude(0.0f)
        , m_bDoPadShock(true)
        , m_bEnableRamp(false)
        , m_rampUpTime(0.0f)
        , m_rampDownTime(0.0f)
    {
    }
    ~CameraShakeCineCommand() override = default;

    // 0x0044e580 (PDB: 0x0044f8a0)
    const char* GetName() const override;
    // 0x0044d7d0 (PDB: 0x0044eaf0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    // 0x0044d890 (PDB: 0x0044ebb0)
    void NotifyCineDataInstanceDestroyed();

    void SetDuration(float duration) { m_durationInSeconds = duration; }
    float GetDuration() const { return m_durationInSeconds; }
    void SetAmplitude(float amplitude) { m_amplitude = amplitude; }
    float GetAmplitude() const { return m_amplitude; }
    void SetPadShock(bool shock) { m_bDoPadShock = shock; }
    bool GetPadShock() const { return m_bDoPadShock; }
    void SetEnableRamp(bool enable) { m_bEnableRamp = enable; }
    void SetRampUpTime(float t) { m_rampUpTime = t; }
    void SetRampDownTime(float t) { m_rampDownTime = t; }

    /* 0x04 */ float m_durationInSeconds;
    /* 0x08 */ float m_amplitude;
    /* 0x0c */ bool m_bDoPadShock;
    /* 0x0d */ bool m_bEnableRamp;
    /* 0x10 */ float m_rampUpTime;
    /* 0x14 */ float m_rampDownTime;
};
static_assert(sizeof(CameraShakeCineCommand) == 0x18, "CameraShakeCineCommand size mismatch");

// Size: 0x120 bytes (TI: 0x5d97)
class FSFXCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<FSFXCineCommand> {
public:
    FSFXCineCommand()
        : m_activationType(1)
        , m_fsfxID(0xffffffffu)
        , m_finalAlpha(1.0f)
        , m_unitID(0)
        , m_fadeTime(0.0f)
        , m_bEnableFade(false)
        , m_bActivated(false)
        , m_timeSinceActivation(0.0f)
    {
        for (int i = 0; i < 64; ++i) {
            m_curveShape[i] = 0.0f;
        }
    }
    ~FSFXCineCommand() override = default;

    // 0x0044e590 (PDB: 0x0044f8b0)
    const char* GetName() const override;
    // 0x0044db10 (PDB: 0x0044ee30)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    // 0x0044da20 (PDB: 0x0044ed40)
    void UpdateFSFXFromCineCommand(dtp::UnitData::FSFXLink* link, float dt);
    // 0x0044dc40 (PDB: 0x0044ef60)
    void NotifyCineDataInstanceDestroyed();

    /* 0x004 */ int m_activationType;
    /* 0x008 */ unsigned int m_fsfxID;
    /* 0x00c */ float m_finalAlpha;
    /* 0x010 */ int m_unitID;
    /* 0x014 */ float m_fadeTime;
    /* 0x018 */ float m_curveShape[64];
    /* 0x118 */ bool m_bEnableFade;
    /* 0x119 */ bool m_bActivated;
    /* 0x11c */ float m_timeSinceActivation;
};
static_assert(sizeof(FSFXCineCommand) == 0x120, "FSFXCineCommand size mismatch");

// Size: 0x0c bytes
class EffectOnceCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<EffectOnceCineCommand> {
public:
    EffectOnceCineCommand() : m_numEffects(0), m_pEffects(nullptr) {}
    // 0x0044d010 / 0x0044d040 (PDB: 0x0044e330 / 0x0044e360)
    ~EffectOnceCineCommand() override;

    // 0x0044e5a0 (PDB: 0x0044f8c0)
    const char* GetName() const override;
    // 0x0044dd90 (PDB: 0x0044f0b0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    // 0x0044cf90 (PDB: 0x0044e2b0)
    void SetEffectDatas(int count, ObjectEffectData* pEffects);
    // 0x0044de00 (PDB: 0x0044f120)
    void NotifyCineDataInstanceDestroyed();

    /* 0x04 */ int m_numEffects;
    /* 0x08 */ ObjectEffectData* m_pEffects;
};
static_assert(sizeof(EffectOnceCineCommand) == 0x0c, "EffectOnceCineCommand size mismatch");

// Size: 0x10 bytes (TI: 0x5e55)
class CineractiveCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<CineractiveCineCommand> {
public:
    CineractiveCineCommand() : m_bStartCineractive(false), m_yawRange(0.0f), m_pitchRange(0.0f) {}
    ~CineractiveCineCommand() override = default;

    // 0x0044e5b0 (PDB: 0x0044f8d0)
    const char* GetName() const override;
    // 0x0044dec0 (PDB: 0x0044f1e0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    /* 0x04 */ bool m_bStartCineractive;
    /* 0x08 */ float m_yawRange;
    /* 0x0c */ float m_pitchRange;
};
static_assert(sizeof(CineractiveCineCommand) == 0x10, "CineractiveCineCommand size mismatch");

// Size: 0x11c bytes (TI: 0x5ded)
class TimescaleCineCommand : public cdc::RuntimeCineCommand, public cdc::CineCommandCreator<TimescaleCineCommand> {
public:
    TimescaleCineCommand()
        : m_targetPct(100)
        , m_startingPct(1.0f)
        , m_deltaPct(0.0f)
        , m_bUseRamp(false)
        , m_bRampActive(false)
        , m_rampTime(0.0f)
        , m_timeSinceActivation(0.0f)
    {
        for (int i = 0; i < 64; ++i) {
            m_curveShape[i] = 0.0f;
        }
    }
    ~TimescaleCineCommand() override = default;

    // 0x0044e5c0 (PDB: 0x0044f8e0)
    const char* GetName() const override;
    // 0x0044e0a0 (PDB: 0x0044f3c0)
    void Activate(cdc::CineSplineInstance& splineInst, cdc::NodeActivateData& data) const override;

    // 0x0044df30 (PDB: 0x0044f250)
    void UpdateTimescale(float dt);
    // 0x0044e0f0 (PDB: 0x0044f410)
    void NotifyCineDataInstanceDestroyed();

    /* 0x004 */ int m_targetPct;
    /* 0x008 */ float m_startingPct;
    /* 0x00c */ float m_deltaPct;
    /* 0x010 */ bool m_bUseRamp;
    /* 0x011 */ bool m_bRampActive;
    /* 0x014 */ float m_rampTime;
    /* 0x018 */ float m_timeSinceActivation;
    /* 0x01c */ float m_curveShape[64];
};
static_assert(sizeof(TimescaleCineCommand) == 0x11c, "TimescaleCineCommand size mismatch");

// 0x0044ef30 (PDB: 0x00450250)
void RegisterGameCineCommands();

#endif // GAME_GAMECINECOMMAND_H
