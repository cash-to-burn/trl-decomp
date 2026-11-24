#include "game/Stream/AttackWave.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Save/SaveInfo.h"
#include "game/Stream/stream.h"
#include "game/camera/camera.h"
#include "game/collide.h"
#include "game/instance.h"
#include "game/math3d.h"
#include "game/obtable.h"
#include "game/state.h"

#include <cmath>
#include <cstdio>

extern Instance* s_playerInstance;      // 0x010e52bc (PDB: 0x010e646c)
extern float s_timeScale;               // 0x010e53d8
extern uint32_t g_uiDisplayFlags;       // 0x010e5370 (0x04000000 = freeze/disable attack waves)
extern uint32_t g_gameFlags2;           // 0x010e52c8 (0x8000 = disable attack waves)
extern uint8_t g_lineProbeUseSight;     // 0x010e539f
extern Camera theCamera;                // 0x010fc5a0

// External stream / sound / physics helpers
extern void SRMUSIC_SetMusicVariable(int var, int value);                                       // 0x005ca3c0 (PDB: 0x005ccc00)
extern int SRMUSIC_GetMusicVariable(int var);                                                   // 0x005ca3d0 (PDB: 0x005ccc10)
extern bool STREAM_GetPMarkerPos(cdc::Vector3* outPos, int markerID, int unitID);               // 0x005cf6a0 (PDB: 0x005d2160)
extern bool STREAM_GetPMarkerRot(cdc::Euler* outRot, int markerID, int unitID);                 // 0x005cf740 (PDB: 0x005d2200)
extern int STREAM_FindPMarkerIdxFromID(Level* level, unsigned int pmarkerID);                   // 0x005cf570 (PDB: 0x005d2030)
extern PMarkerData* STREAM_FindPMarkerID(Level* level, unsigned int pmarkerID, Level** outLvl); // 0x005cf5b0 (PDB: 0x005d2070)
extern bool STREAM_IsPositionOccupied(const cdc::Vector3* pos, float radius);                   // 0x005cf3c0 (PDB: 0x005d1e80)
extern void MULTIBODY_LegacyLineProbe(unsigned int flags, PCollideInfo* info, BaseInstance* p); // 0x00556060 (PDB: 0x00558150)

namespace {

// Retail global at 0x01158220 (round-robin start offset for STREAM_HandleAttackWaves)
int s_attackWaveFrameCounter = 0;

// Retail RNG seed at 0x010e591c
uint32_t s_attackWaveRandSeed = 1;

// 0x005cfaa0 (PDB: 0x005d2560 / LPROC STREAM_BlockAttackWaves)
void STREAM_BlockAttackWaves(AttackWaveList* list)
{
    const int count = list->numAttackWaves;
    AttackWaveRuntime** rts = list->Runtimes();
    AttackWave** waves = list->Waves();

    for (int i = 0; i < count; ++i) {
        AttackWaveRuntime* rt = rts[i];
        AttackWave* wave = waves[i];
        const int curVar = GlobalSave->attackWaveVar;

        if (wave->numAttackWaveVars != 0) {
            rt->rtFlags |= 0x40u;
            const int16_t* vars = wave->AttackWaveVars();
            for (int v = 0; v < wave->numAttackWaveVars; ++v) {
                if (curVar == vars[v]) {
                    rt->rtFlags &= static_cast<uint8_t>(~0x40u);
                    break;
                }
            }
        } else {
            rt->rtFlags &= static_cast<uint8_t>(~0x40u);
        }
    }
}

// 0x005d0fe0 (PDB: 0x005d3aa0 / LPROC STREAM_PointNotVisible)
bool STREAM_PointNotVisible(const cdc::Vector3* worldPos)
{
    // Transform worldPos into camera space using theCamera.core.vvNormalWorVecMatf[0] (0x010fc5c0)
    // and test against frustum bounds (-320.0f margin)
    const cdc::Vector3 camSpace = theCamera.core.vvNormalWorVecMatf[0] * (*worldPos);
    if (camSpace.x <= -320.0f) {
        return true;
    }
    if (theCamera.core.farPlane + 320.0f <= camSpace.x) {
        return true;
    }
    if (camSpace.y <= -320.0f) {
        return true;
    }
    if (camSpace.z <= -320.0f) {
        return true;
    }

    const cdc::Vector3 proj = theCamera.core.vvNormalWorVecMatf[1] * (*worldPos);
    if (proj.x <= -320.0f) {
        return true;
    }
    if (proj.y <= -320.0f) {
        return true;
    }
    return false;
}

// 0x005d10d0 (PDB: 0x005d3b90 / LPROC STREAM_PointNotLOS)
bool STREAM_PointNotLOS(const cdc::Vector3* worldPos)
{
    PCollideInfo info;
    info.inst = nullptr;
    info.collideType = 3;
    info.instance = nullptr;
    info.startPoint = theCamera.core.position;
    info.endPoint = *worldPos;
    info.endPoint.z += 160.0f;

    g_lineProbeUseSight = 1;
    MULTIBODY_LegacyLineProbe(0x052c18a3u, &info, nullptr);
    g_lineProbeUseSight = 0;

    return info.type == 3;
}

inline int FindAttackWaveIndex(AttackWaveList* list, unsigned int waveID)
{
    if (!list) {
        return -1;
    }
    const int count = list->numAttackWaves;
    const uint16_t* ids = list->IDs();
    for (int i = 0; i < count; ++i) {
        if (static_cast<unsigned int>(ids[i]) == waveID) {
            return i;
        }
    }
    return -1;
}

} // namespace

// 0x005cfb60 (PDB: 0x005d2620)
void STREAM_InitAttackWaves(StreamUnit* unit)
{
    AttackWaveList* list = unit->level->attackWaveList;
    if (!list) {
        return;
    }

    STREAM_BlockAttackWaves(list);

    const int count = list->numAttackWaves;
    AttackWaveRuntime** rts = list->Runtimes();
    AttackWave** waves = list->Waves();

    for (int i = 0; i < count; ++i) {
        AttackWave* wave = waves[i];
        AttackWaveRuntime* rt = rts[i];

        if (wave->enableSignal) {
            rt->nextEnableAttackWave = wave->enableSignal->enableAttackWaves;
            wave->enableSignal->enableAttackWaves = rt;
        }
        if (wave->disableSignal) {
            rt->nextDisableAttackWave = wave->disableSignal->disableAttackWaves;
            wave->disableSignal->disableAttackWaves = rt;
        }
        if (wave->killSignal) {
            rt->nextKillAttackWave = wave->killSignal->killAttackWaves;
            wave->killSignal->killAttackWaves = rt;
        }
    }
}

// 0x005cfbf0 (PDB: 0x005d26b0)
AttackWaveRuntime* STREAM_RemoveFromAttackWaveCommon(Instance* instance, unsigned int waveIdx)
{
    StreamUnit* unit = STREAM_GetStreamUnitWithID(instance->birthStreamUnitID);
    if (!unit || !unit->level || !unit->level->attackWaveList) {
        return nullptr;
    }

    AttackWaveList* list = unit->level->attackWaveList;
    if (waveIdx >= static_cast<unsigned int>(list->numAttackWaves)) {
        return nullptr;
    }

    AttackWaveRuntime* rt = list->Runtimes()[waveIdx];
    if (!rt) {
        return nullptr;
    }

    const int instID = instance->instanceID;
    AttackWaveAttackerSlot* slots = rt->Slots();
    for (int i = 0; i < rt->numAttackersPerWave; ++i) {
        const int id = slots[i].instanceID;
        if (id != -1 && id >= 0 && id == instID) {
            slots[i].instanceID = -1;
            return rt;
        }
    }
    return nullptr;
}

// 0x005cfc80 (PDB: 0x005d2740)
AttackWaveRuntime* STREAM_RemoveFromAttackWave(Instance* instance, unsigned int waveIdx)
{
    return STREAM_RemoveFromAttackWaveCommon(instance, waveIdx);
}

// 0x005cfc90 (PDB: 0x005d2750)
AttackWaveRuntime* STREAM_FindAttackWaveRuntime(Level* level, unsigned int waveID)
{
    AttackWaveList* list = level->attackWaveList;
    const int idx = FindAttackWaveIndex(list, waveID);
    if (idx == -1) {
        return nullptr;
    }
    return list->Runtimes()[idx];
}

// 0x005cfce0 (PDB: 0x005d27a0)
int STREAM_AttackWaveNumActiveAttackers(AttackWaveRuntime* rt)
{
    int active = 0;
    AttackWaveAttackerSlot* slots = rt->Slots();
    for (int i = 0; i < rt->numAttackersPerWave; ++i) {
        const int id = slots[i].instanceID;
        if (id != -1 && id >= 0) {
            ++active;
        }
    }
    return active;
}

// 0x005cfd20 (PDB: 0x005d27e0)
int STREAM_AttackWaveNumFilledSlots(AttackWaveRuntime* rt)
{
    int filled = 0;
    AttackWaveAttackerSlot* slots = rt->Slots();
    for (int i = 0; i < rt->numAttackersPerWave; ++i) {
        const int id = slots[i].instanceID;
        if (id != -1 && id < 0) {
            ++filled;
        }
    }
    return filled;
}

// 0x005cfd60 (PDB: 0x005d2820)
void STREAM_FinishAttackWave(AttackWaveRuntime* rt)
{
    rt->flags |= 0x80u;
    rt->numAttackerSpawns = 0;

    AttackWaveAttackerSlot* slots = rt->Slots();
    for (int i = 0; i < rt->numAttackersPerWave; ++i) {
        slots[i].instanceID = -1;
    }

    AttackWaveRuntime** finished = rt->FinishedWaves();
    for (int i = 0; i < rt->numFinishedAttackWaves; ++i) {
        AttackWaveRuntime* target = finished[i];
        if (!target) {
            continue;
        }
        if (target->numAttackerSpawns != 0 || STREAM_AttackWaveNumActiveAttackers(target) != 0) {
            STREAM_FinishAttackWave(target);
        }
    }

    AttackWaveRuntime** linked = rt->LinkedWaves();
    for (int i = 0; i < rt->numLinkedAttackWaves; ++i) {
        AttackWaveRuntime* target = linked[i];
        if (target && target->numAttackerSpawns != 0 && (target->flags & 0x80u)) {
            target->flags &= static_cast<uint8_t>(~0x80u);
        }
    }

    rt->rtFlags |= 0x08u;
}

// 0x005cfe60 (PDB: 0x005d2920)
void STREAM_ResetAttackWave(AttackWave* wave, AttackWaveRuntime* rt)
{
    rt->numAttackerSpawns = wave->numAttackerSpawns;
    rt->currentAttacker = 0;
    rt->numSpawnsThisLoad = 0;

    AttackWaveAttackerSlot* slots = rt->Slots();
    for (int i = 0; i < rt->numAttackersPerWave; ++i) {
        slots[i].instanceID = -1;
    }

    rt->flags = wave->flags;
}

// 0x005cfec0 (PDB: 0x005d2980)
void STREAM_ResetAttackWave(Level* level, unsigned int waveID)
{
    AttackWaveList* list = level->attackWaveList;
    const int idx = FindAttackWaveIndex(list, waveID);
    if (idx == -1) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return;
    }

    AttackWaveRuntime* rt = list->Runtimes()[idx];
    if (rt->rtFlags & 0xe0u) {
        return;
    }
    STREAM_ResetAttackWave(list->Waves()[idx], rt);
}

// 0x005cff40 (PDB: 0x005d2a00)
void STREAM_SetAttackWaveDone(Level* level, unsigned int waveID)
{
    AttackWaveList* list = level->attackWaveList;
    const int idx = FindAttackWaveIndex(list, waveID);
    if (idx == -1) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return;
    }

    AttackWaveRuntime* rt = list->Runtimes()[idx];
    if (rt->rtFlags & 0xe0u) {
        return;
    }
    STREAM_FinishAttackWave(rt);
}

// 0x005cffb0 (PDB: 0x005d2a70)
int STREAM_AttackWaveBornDone(Level* level, unsigned int waveID)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (!rt) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return 0;
    }
    if (rt->rtFlags & 0xe0u) {
        return 0;
    }
    return (rt->numAttackerSpawns == 0) ? 1 : 0;
}

// 0x005cfff0 (PDB: 0x005d2ab0)
int STREAM_AttackWaveDeadDone(Level* level, unsigned int waveID)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (!rt) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return 0;
    }
    if (rt->rtFlags & 0xe0u) {
        return 0;
    }
    if (rt->numAttackerSpawns == 0 && STREAM_AttackWaveNumActiveAttackers(rt) == 0) {
        return 1;
    }
    return 0;
}

// 0x005d0040 (PDB: 0x005d2b00)
void STREAM_TurnOnAttackWave(Level* level, unsigned int waveID)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (!rt) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return;
    }
    if (rt->rtFlags & 0xe0u) {
        return;
    }
    if ((rt->flags & 0x80u) && rt->numAttackerSpawns != 0) {
        rt->flags &= static_cast<uint8_t>(~0x80u);
    }
}

// 0x005d0090 (PDB: 0x005d2b50)
void STREAM_TurnOffAttackWave(Level* level, unsigned int waveID)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (!rt) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return;
    }
    if (rt->rtFlags & 0xe0u) {
        return;
    }
    rt->flags |= 0x80u;
}

// 0x005d00d0 (PDB: 0x005d2b90)
void STREAM_SignalTurnOnAttackWave(AttackWaveRuntime* rt)
{
    if (rt->rtFlags & 0xe0u) {
        return;
    }
    if ((rt->flags & 0x80u) && rt->numAttackerSpawns != 0) {
        rt->flags &= static_cast<uint8_t>(~0x80u);
    }
}

// 0x005d00f0 (PDB: 0x005d2bb0)
void STREAM_SignalTurnOffAttackWave(AttackWaveRuntime* rt)
{
    if (rt->rtFlags & 0xe0u) {
        return;
    }
    rt->flags |= 0x80u;
}

// 0x005d0100 (PDB: 0x005d2bc0)
int STREAM_IsAttackWaveOn(Level* level, unsigned int waveID)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (!rt) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return 0;
    }
    if (rt->rtFlags & 0xe0u) {
        return 0;
    }
    if (!(rt->flags & 0x80u) && !(rt->rtFlags & 0xe0u)) {
        return 1;
    }
    return 0;
}

// 0x005d0150 (PDB: 0x005d2c10)
int STREAM_AttackWaveNumBorn(Level* level, unsigned int waveID)
{
    AttackWaveList* list = level->attackWaveList;
    const int idx = FindAttackWaveIndex(list, waveID);
    if (idx == -1) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return 0;
    }

    AttackWaveRuntime* rt = list->Runtimes()[idx];
    if (rt->rtFlags & 0xe0u) {
        return 0;
    }
    if (rt->numAttackerSpawns == 0xffu) {
        return 0;
    }

    const AttackWave* wave = list->Waves()[idx];
    return static_cast<int>(wave->numAttackerSpawns) - static_cast<int>(rt->numAttackerSpawns);
}

// 0x005d01d0 (PDB: 0x005d2c90)
int STREAM_AttackWaveNumDead(Level* level, unsigned int waveID)
{
    AttackWaveList* list = level->attackWaveList;
    const int idx = FindAttackWaveIndex(list, waveID);
    if (idx == -1) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return 0;
    }

    AttackWaveRuntime* rt = list->Runtimes()[idx];
    if (rt->rtFlags & 0xe0u) {
        return 0;
    }
    if (rt->numAttackerSpawns == 0xffu) {
        return 0;
    }

    const int active = STREAM_AttackWaveNumActiveAttackers(rt);
    const AttackWave* wave = list->Waves()[idx];
    return static_cast<int>(wave->numAttackerSpawns) - static_cast<int>(rt->numAttackerSpawns) - active;
}

// 0x005d0270 (PDB: 0x005d2d30)
void STREAM_SendMessageToAttackWaveInstances(AttackWaveRuntime* rt, int message, int data, int persist)
{
    AttackWaveAttackerSlot* slots = rt->Slots();
    for (int i = 0; i < rt->numAttackersPerWave; ++i) {
        const int id = slots[i].instanceID;
        if (id != -1 && id >= 0) {
            Instance* inst = INSTANCE_Find(id);
            if (inst) {
                INSTANCE_Post(inst, message, data);
            }
        }
    }

    if (persist == 1) {
        for (int i = 0; i < rt->messages.numMessages; ++i) {
            if (rt->messages.message[i].message == message) {
                rt->messages.message[i].data = data;
                return;
            }
        }
        if (rt->messages.numMessages < 6) {
            const int idx = rt->messages.numMessages;
            rt->messages.message[idx].message = message;
            rt->messages.message[idx].data = data;
            ++rt->messages.numMessages;
        }
    }
}

// 0x005d0330 (PDB: 0x005d2df0)
void STREAM_SendMessageToAttackWaveInstances(Level* level, unsigned int waveID, int message, int data, int persist)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (rt) {
        STREAM_SendMessageToAttackWaveInstances(rt, message, data, persist);
    }
}

// 0x005d0360 (PDB: 0x005d2e20)
void STREAM_ClearMessagesToAttackWaveInstances(Level* level, unsigned int waveID)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (rt) {
        rt->messages.numMessages = 0;
    }
}

// 0x005d0390 (PDB: 0x005d2e50)
int STREAM_DoesAnyAttackWaveAttackerQueryReturnNonZero(AttackWaveRuntime* rt, unsigned int query)
{
    AttackWaveAttackerSlot* slots = rt->Slots();
    for (int i = 0; i < rt->numAttackersPerWave; ++i) {
        const int id = slots[i].instanceID;
        if (id != -1 && id >= 0) {
            Instance* inst = INSTANCE_Find(id);
            if (inst && INSTANCE_Query(inst, query) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x005d0400 (PDB: 0x005d2ec0)
int STREAM_DoesAnyAttackWaveAttackerQueryReturnNonZero(Level* level, unsigned int waveID, unsigned int query)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (!rt) {
        return 0;
    }
    return STREAM_DoesAnyAttackWaveAttackerQueryReturnNonZero(rt, query);
}

// 0x005d0430 (PDB: 0x005d2ef0)
void STREAM_ApplyMessagesToAttackWaveInstance(AttackWaveRuntime* rt, Instance* instance)
{
    for (int i = 0; i < rt->messages.numMessages; ++i) {
        INSTANCE_Post(instance, rt->messages.message[i].message, rt->messages.message[i].data);
    }
}

// 0x005d0480 (PDB: 0x005d2f40)
void STREAM_SetAttackWaveVar(int val)
{
    GlobalSave->attackWaveVar = val;
    for (int i = 0; i < MAX_STREAM_UNITS; ++i) {
        if (StreamUnitList[i].used == 2 && StreamUnitList[i].level && StreamUnitList[i].level->attackWaveList) {
            STREAM_BlockAttackWaves(StreamUnitList[i].level->attackWaveList);
        }
    }
}

// 0x005d04c0 (PDB: 0x005d2f80)
int STREAM_GetAttackWaveVar()
{
    return GlobalSave->attackWaveVar;
}

// 0x005d04d0 (PDB: 0x005d2f90)
int STREAM_AttackWaveDeadDoneLastFrame(Level* level, unsigned int waveID)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (!rt) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return 0;
    }
    if (rt->rtFlags & 0xe0u) {
        return 0;
    }
    return (rt->rtFlags >> 3) & 1;
}

// 0x005d0510 (PDB: 0x005d2fd0)
void STREAM_SetAttackWaveMusicVars()
{
    if (!s_playerInstance) {
        return;
    }
    StreamUnit* unit = STREAM_GetStreamUnitWithID(s_playerInstance->currentStreamUnitID);
    if (!unit) {
        return;
    }

    int numOn = 0;
    int numOffNotDone = 0;
    int numDone = 0;

    AttackWaveList* list = unit->level->attackWaveList;
    if (list) {
        const int maxRank = SRMUSIC_GetMusicVariable(0x36);
        AttackWaveRuntime** rts = list->Runtimes();
        for (int i = 0; i < list->numAttackWaves; ++i) {
            AttackWaveRuntime* rt = rts[i];
            if (rt->rtFlags & 0xe0u) {
                continue;
            }
            if (static_cast<int>(rt->musicRank) > maxRank) {
                continue;
            }

            int state = 0;
            if (!(rt->flags & 0x80u) && !(rt->rtFlags & 0xe0u)) {
                state = 1;
            } else if (rt->numAttackerSpawns == 0 && STREAM_AttackWaveNumActiveAttackers(rt) == 0) {
                state = 2;
            }

            if (state == 1) {
                ++numOn;
            } else if (state == 2) {
                ++numDone;
            } else {
                ++numOffNotDone;
            }
        }

        if (numOn != 0) {
            SRMUSIC_SetMusicVariable(0x35, 1);
            return;
        }
    }

    const int total = numOffNotDone + numDone;
    if (total != 0 && numDone != total) {
        SRMUSIC_SetMusicVariable(0x35, 0);
    } else {
        SRMUSIC_SetMusicVariable(0x35, 2);
    }
}

// 0x005d0630 (PDB: 0x005d30f0)
bool STREAM_InCover(const cdc::Vector3* dir, SpecialMarkerList* /*list*/, VMarkerData* vmarker)
{
    const float angle = MATH3D_AngleFromVector(dir) - 1.5707963705062866f;
    const float turns = angle * 0.15915493667125702f;
    const float frac = turns - std::floor(turns);
    const int sector = static_cast<int>(frac * 6.2831854820251465f * 0.15915493667125702f * 32.0f) & 0x1f;
    const uint32_t bit = 1u << sector;
    if (vmarker->coverflags & bit) {
        return true;
    }
    return (vmarker->introcoverflags & bit) != 0;
}

// 0x005d06a0 (PDB: 0x005d3160)
bool STREAM_InCover(const cdc::Vector3* dir, int vmarkerIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || !level->vmarkerList) {
        return false;
    }
    SpecialMarkerList* list = level->vmarkerList;
    VMarkerData* vmarker = nullptr;
    if (vmarkerIdx >= 0 && vmarkerIdx < list->numMarkers) {
        vmarker = &list->VMarkers()[vmarkerIdx];
    }
    return STREAM_InCover(dir, list, vmarker);
}

// 0x005d0700 (PDB: 0x005d31c0)
void STREAM_AddAttackWavePlaneMovePosLimit(int waveID, int unitID, int paramPtr)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level) {
        return;
    }
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, static_cast<unsigned int>(waveID));
    if (!rt || rt->movePosLimits.numPlaneLimits >= 1) {
        return;
    }

    const auto* param = reinterpret_cast<const AttackWavePlaneMovePosLimitParam*>(paramPtr);
    cdc::Vector3 pos;
    if (!STREAM_GetPMarkerPos(&pos, param->markerID, param->unitID)) {
        return;
    }
    cdc::Euler rot;
    if (!STREAM_GetPMarkerRot(&rot, param->markerID, param->unitID)) {
        return;
    }

    cdc::Matrix rotMat;
    rotMat.Build_XYZOrder(rot);
    cdc::Vector3 negY = cdc::Vector3::Make(0.0f, -1.0f, 0.0f);
    cdc::Vector3 normal = rotMat * negY;

    const int idx = rt->movePosLimits.numPlaneLimits;
    rt->movePosLimits.planeLimit[idx].px = pos.x;
    rt->movePosLimits.planeLimit[idx].py = pos.y;
    rt->movePosLimits.planeLimit[idx].pz = pos.z;
    rt->movePosLimits.planeLimit[idx].nx = normal.x;
    rt->movePosLimits.planeLimit[idx].ny = normal.y;
    rt->movePosLimits.planeLimit[idx].nz = normal.z;
    rt->movePosLimits.numPlaneLimits = idx + 1;
}

// 0x005d0840 (PDB: 0x005d3300)
void STREAM_ClearAttackWaveMovePosLimits(int waveID, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level) {
        return;
    }
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, static_cast<unsigned int>(waveID));
    if (rt) {
        rt->movePosLimits.numLimits = 0;
        rt->movePosLimits.numPlaneLimits = 0;
    }
}

// 0x005d0880 (PDB: 0x005d3340)
void STREAM_AddAttackWaveRunAndGunPos(int waveID, int unitID, int paramPtr)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level) {
        return;
    }
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, static_cast<unsigned int>(waveID));
    if (!rt || rt->movePosLimits.numRunAndGunPos >= 6) {
        return;
    }

    const auto* param = reinterpret_cast<const AttackWaveRunAndGunPosParam*>(paramPtr);
    cdc::Vector3 pos;
    if (!STREAM_GetPMarkerPos(&pos, param->markerID, param->unitID)) {
        return;
    }

    const int idx = rt->movePosLimits.numRunAndGunPos;
    AttackWaveRuntimeRunAndGunPos& dst = rt->movePosLimits.runAndGunPos[idx];
    dst.x = pos.x;
    dst.y = pos.y;
    dst.z = pos.z;
    dst.failAction = param->failAction;
    dst.priority = param->priority;
    dst.waittime = param->waittime;
    rt->movePosLimits.numRunAndGunPos = idx + 1;
}

// 0x005d0970 (PDB: 0x005d3430)
void STREAM_ClearAttackWaveRunAndGunPos(int waveID, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level) {
        return;
    }
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, static_cast<unsigned int>(waveID));
    if (rt) {
        rt->movePosLimits.numRunAndGunPos = 0;
        STREAM_SendMessageToAttackWaveInstances(rt, 0x200000d, 0, 0);
    }
}

// 0x005d09b0 (PDB: 0x005d3470)
int STREAM_NumRunAndGunPos(int waveIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return 0;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    return rt ? rt->movePosLimits.numRunAndGunPos : 0;
}

// 0x005d09f0 (PDB: 0x005d34b0)
bool STREAM_GetRunAndGunPriorityIdx(int* outVal, int idx, int waveIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return false;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    if (!rt || rt->movePosLimits.numRunAndGunPos <= 0 || idx < 0 || idx >= rt->movePosLimits.numRunAndGunPos) {
        return false;
    }
    if (outVal) {
        *outVal = rt->movePosLimits.runAndGunPos[idx].priority;
    }
    return true;
}

// 0x005d0a50 (PDB: 0x005d3510)
bool STREAM_GetRunAndGunWaitTimeIdx(int* outVal, int idx, int waveIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return false;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    if (!rt || rt->movePosLimits.numRunAndGunPos <= 0 || idx < 0 || idx >= rt->movePosLimits.numRunAndGunPos) {
        return false;
    }
    if (outVal) {
        *outVal = rt->movePosLimits.runAndGunPos[idx].waittime;
    }
    return true;
}

// 0x005d0ac0 (PDB: 0x005d3580)
bool STREAM_GetRunAndGunFailActionIdx(int* outVal, int idx, int waveIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return false;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    if (!rt || rt->movePosLimits.numRunAndGunPos <= 0 || idx < 0 || idx >= rt->movePosLimits.numRunAndGunPos) {
        return false;
    }
    if (outVal) {
        *outVal = rt->movePosLimits.runAndGunPos[idx].failAction;
    }
    return true;
}

// 0x005d0b30 (PDB: 0x005d35f0)
bool STREAM_GetRunAndGunPosIdx(cdc::Vector3* outPos, int idx, int waveIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return false;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    if (!rt || rt->movePosLimits.numRunAndGunPos <= 0 || idx < 0 || idx >= rt->movePosLimits.numRunAndGunPos) {
        return false;
    }
    if (outPos) {
        const AttackWaveRuntimeRunAndGunPos& src = rt->movePosLimits.runAndGunPos[idx];
        *outPos = cdc::Vector3::Make(src.x, src.y, src.z);
    }
    return true;
}

// 0x005d0bb0 (PDB: 0x005d3670)
void STREAM_ResetPMarkerFlags()
{
    for (int i = 0; i < MAX_STREAM_UNITS; ++i) {
        if (StreamUnitList[i].used != 2 || !StreamUnitList[i].level || !StreamUnitList[i].level->pmarkerList) {
            continue;
        }
        SpecialMarkerList* list = StreamUnitList[i].level->pmarkerList;
        PMarkerData* pmarkers = list->PMarkers();
        for (int j = 0; j < list->numMarkers; ++j) {
            pmarkers[j].flags &= static_cast<uint16_t>(~0x2000u);
        }
    }
}

// 0x005d0c00 (PDB: 0x005d36c0)
int STREAM_EnemyDiedInPMarker(Level* level, unsigned int pmarkerID)
{
    const int idx = STREAM_FindPMarkerIdxFromID(level, pmarkerID);
    if (idx == -1 || !level->pmarkerList) {
        return 0;
    }
    SpecialMarkerList* list = level->pmarkerList;
    if (idx < 0 || idx >= list->numMarkers) {
        return 0;
    }
    PMarkerData* pm = &list->PMarkers()[idx];
    return (pm->flags & 0x2000u) ? 1 : 0;
}

// 0x005d0c50 (PDB: 0x005d3710)
void STREAM_AddAttackWavePatrolPos(int waveID, int unitID, int paramPtr)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level) {
        return;
    }
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, static_cast<unsigned int>(waveID));
    if (!rt || rt->movePosLimits.numPatrolPos >= 8) {
        return;
    }

    const auto* param = reinterpret_cast<const AttackWavePatrolPosParam*>(paramPtr);
    cdc::Vector3 pos;
    if (!STREAM_GetPMarkerPos(&pos, param->markerID, param->unitID)) {
        return;
    }

    const int idx = rt->movePosLimits.numPatrolPos;
    AttackWaveRuntimePatrolPos& dst = rt->movePosLimits.patrolPos[idx];
    dst.x = pos.x;
    dst.y = pos.y;
    dst.z = pos.z;

    cdc::Vector3 lookPos;
    if (param->lookMarkerID != -1 && param->lookUnitID != 0 &&
        STREAM_GetPMarkerPos(&lookPos, param->lookMarkerID, param->lookUnitID)) {
        dst.lookx = lookPos.x;
        dst.looky = lookPos.y;
        dst.lookz = lookPos.z;
        dst.look = 1;
    } else {
        dst.lookx = 0.0f;
        dst.looky = 0.0f;
        dst.lookz = 0.0f;
        dst.look = 0;
    }

    dst.waittime = param->waittime;
    dst.anim = param->anim;
    dst.mode = param->mode;
    ++rt->movePosLimits.numPatrolPos;
}

// 0x005d0e10 (PDB: 0x005d38d0)
void STREAM_ClearAttackWavePatrolPos(int waveID, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level) {
        return;
    }
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, static_cast<unsigned int>(waveID));
    if (rt) {
        rt->movePosLimits.numPatrolPos = 0;
    }
}

// 0x005d0e40 (PDB: 0x005d3900)
void STREAM_SetAttackWavePatrolType(int waveID, int unitID, int patrolType)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level) {
        return;
    }
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, static_cast<unsigned int>(waveID));
    if (rt) {
        rt->movePosLimits.patrolType = static_cast<int16_t>(patrolType);
    }
}

// 0x005d0e70 (PDB: 0x005d3930)
int STREAM_NumPatrolPos(int waveIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return 0;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    return rt ? static_cast<int>(rt->movePosLimits.numPatrolPos) : 0;
}

// 0x005d0eb0 (PDB: 0x005d3970)
int STREAM_GetPatrolType(int waveIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return 0;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    return rt ? static_cast<int>(rt->movePosLimits.patrolType) : 0;
}

// 0x005d0ef0 (PDB: 0x005d39b0)
bool STREAM_GetPatrolPosIdx(AttackWavePatrolPosData* outData, int idx, int waveIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return false;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    if (!rt || rt->movePosLimits.numPatrolPos <= 0 || idx < 0 || idx >= rt->movePosLimits.numPatrolPos) {
        return false;
    }
    if (outData) {
        const AttackWaveRuntimePatrolPos& src = rt->movePosLimits.patrolPos[idx];
        outData->pos = cdc::Vector3::Make(src.x, src.y, src.z);
        outData->lookPos = cdc::Vector3::Make(src.lookx, src.looky, src.lookz);
        outData->shouldLook = (src.look == 1);
        outData->waittime = src.waittime;
        outData->anim = src.anim;
        outData->mode = src.mode;
    }
    return true;
}

// 0x005d1180 (PDB: 0x005d3c40)
void STREAM_GetPMarkerBounds(
    cdc::Vector3* outMin,
    cdc::Vector3* outMax,
    cdc::Vector3* outPos,
    cdc::Euler* outRot,
    Level* level,
    PMarkerData* pmarker)
{
    cdc::Vector3 offset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    if (level && level->terrain) {
        const cdc::Vector3* terrainOffset = *reinterpret_cast<const cdc::Vector3* const*>(
            reinterpret_cast<const uint8_t*>(level->terrain) + 0x1c);
        if (terrainOffset) {
            offset = *terrainOffset;
        }
    }

    if (outPos) {
        *outPos = cdc::Vector3::Make(pmarker->lx + offset.x, pmarker->ly + offset.y, pmarker->lz + offset.z);
    }
    if (outMin) {
        *outMin = cdc::Vector3::Make(
            static_cast<float>(pmarker->mx),
            static_cast<float>(pmarker->my),
            static_cast<float>(pmarker->mz));
    }
    if (outMax) {
        *outMax = cdc::Vector3::Make(
            static_cast<float>(pmarker->px),
            static_cast<float>(pmarker->py),
            static_cast<float>(pmarker->pz));
    }
    if (outRot) {
        if (pmarker->lrotx == 0.0f && pmarker->lroty == 0.0f) {
            outRot->x = pmarker->lrotx;
            outRot->y = pmarker->lroty;
            outRot->z = pmarker->lrotz;
            outRot->w = 0.0f;
        } else {
            cdc::Euler srcRot;
            srcRot.x = pmarker->lrotx;
            srcRot.y = pmarker->lroty;
            srcRot.z = pmarker->lrotz;
            srcRot.w = 0.0f;
            cdc::Matrix m;
            m.Build_XYZOrder(srcRot);
            *outRot = cdc::Euler(m);
        }
    }
}

// 0x005d13a0 (PDB: 0x005d3e60)
bool STREAM_GetPMarkerBounds(
    cdc::Vector3* outMin,
    cdc::Vector3* outMax,
    cdc::Vector3* outPos,
    cdc::Euler* outRot,
    int pmarkerID,
    int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    Level* foundLevel = nullptr;
    PMarkerData* pm = STREAM_FindPMarkerID(level, static_cast<unsigned int>(pmarkerID), &foundLevel);
    if (!pm) {
        return false;
    }
    STREAM_GetPMarkerBounds(outMin, outMax, outPos, outRot, foundLevel, pm);
    return true;
}

// 0x005d1400 (PDB: 0x005d3ec0)
bool AttackWaveAndLinkedAttackWavesFinished(AttackWaveRuntime* rt, int depth)
{
    if (rt->numAttackerSpawns != 0) {
        return false;
    }
    if (STREAM_AttackWaveNumFilledSlots(rt) != 0) {
        return false;
    }
    if (STREAM_AttackWaveNumActiveAttackers(rt) > 0) {
        return false;
    }

    AttackWaveRuntime** linked = rt->LinkedWaves();
    for (int i = 0; i < rt->numLinkedAttackWaves; ++i) {
        if (linked[i] && !AttackWaveAndLinkedAttackWavesFinished(linked[i], depth + 1)) {
            return false;
        }
    }
    return true;
}

// 0x005d1470 (PDB: 0x005d3f30)
void STREAM_HandleAttackWaves(StreamUnit* unit)
{
    if ((g_uiDisplayFlags & 0x04000000u) || (g_gameFlags2 & 0x8000u)) {
        return;
    }

    Level* level = unit->level;
    AttackWaveList* list = level->attackWaveList;
    cdc::Vector3 levelOffset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    if (level->terrain) {
        const cdc::Vector3* terrainOffset = *reinterpret_cast<const cdc::Vector3* const*>(
            reinterpret_cast<const uint8_t*>(level->terrain) + 0x1c);
        if (terrainOffset) {
            levelOffset = *terrainOffset;
        }
    }

    if (!list) {
        return;
    }

    bool canSpawnThisFrame = true;
    const int count = list->numAttackWaves;
    AttackWaveRuntime** rts = list->Runtimes();
    AttackWave** waves = list->Waves();

    // Pass 1: clear deadDoneLastFrame (bit 0x08)
    for (int i = 0; i < count; ++i) {
        rts[i]->rtFlags &= static_cast<uint8_t>(~0x08u);
    }

    // Pass 2: mark pending block (bit 0x10) on waves blocked by currently active waves
    for (int i = 0; i < count; ++i) {
        AttackWaveRuntime* rt = rts[i];
        if ((rt->flags & 0x80u) || (rt->rtFlags & 0xe0u)) {
            continue;
        }
        AttackWaveRuntime** blocked = rt->BlockedWaves();
        for (int j = 0; j < rt->numBlockedAttackWaves; ++j) {
            if (blocked[j]) {
                blocked[j]->rtFlags |= 0x10u;
            }
        }
    }

    // Pass 3: transfer bit 0x10 -> bit 0x20 (blockedByWave) and clear bit 0x10
    for (int i = 0; i < count; ++i) {
        uint8_t f = rts[i]->rtFlags;
        if (f & 0x10u) {
            f |= 0x20u;
        } else {
            f &= static_cast<uint8_t>(~0x20u);
        }
        f &= static_cast<uint8_t>(~0x10u);
        rts[i]->rtFlags = f;
    }

    // Pass 4: clear flag 0x40 when flag 0x20 is set and wave + linked waves are finished
    for (int i = 0; i < count; ++i) {
        AttackWaveRuntime* rt = rts[i];
        if ((rt->flags & 0x20u) && (rt->flags & 0x40u)) {
            if (AttackWaveAndLinkedAttackWavesFinished(rt, 0)) {
                rt->flags &= static_cast<uint8_t>(~0x40u);
            }
        }
    }

    ++s_attackWaveFrameCounter;

    // Pass 5: process each attack wave in round-robin order
    for (int i = 0; i < count; ++i) {
        const int waveIdx = (s_attackWaveFrameCounter + i) % count;
        AttackWave* wave = waves[waveIdx];
        AttackWaveRuntime* rt = rts[waveIdx];

        if ((rt->flags & 0x80u) || (rt->rtFlags & 0xe0u)) {
            continue;
        }

        // Check triggerRemaining to wake linked waves
        if (rt->numAttackerSpawns != 0xffu) {
            const int active = STREAM_AttackWaveNumActiveAttackers(rt);
            const int dead = static_cast<int>(wave->numAttackerSpawns) - static_cast<int>(rt->numAttackerSpawns) - active;
            if (dead >= static_cast<int>(rt->triggerRemaining)) {
                AttackWaveRuntime** linked = rt->LinkedWaves();
                for (int j = 0; j < rt->numLinkedAttackWaves; ++j) {
                    if (linked[j] && (linked[j]->flags & 0x80u) && linked[j]->numAttackerSpawns != 0) {
                        linked[j]->flags &= static_cast<uint8_t>(~0x80u);
                    }
                }
            }
        }

        // Check radiusCheckTimer expiry
        if (rt->radiusCheckMarker != 0) {
            rt->radiusCheckTimer -= s_timeScale;
            if (rt->radiusCheckTimer <= 0.0f) {
                AttackWaveAttackerSlot* slots = rt->Slots();
                bool anyOutOfRadius = false;
                for (int j = 0; j < rt->numAttackersPerWave; ++j) {
                    const int id = slots[j].instanceID;
                    if (id != -1 && id >= 0 && slots[j].inRadius == 0) {
                        anyOutOfRadius = true;
                        break;
                    }
                }
                if (anyOutOfRadius) {
                    STREAM_FinishAttackWave(rt);
                    continue;
                }
            }
        }

        int filledSlots = STREAM_AttackWaveNumFilledSlots(rt);
        const int activeAttackers = STREAM_AttackWaveNumActiveAttackers(rt);

        if (rt->numAttackerSpawns == 0 && filledSlots == 0) {
            if (activeAttackers <= 0) {
                STREAM_FinishAttackWave(rt);
            }
            continue;
        }

        if (activeAttackers == rt->numAttackersPerWave) {
            rt->messages.numMessages = 0;
        }

        if (rt->numAttackerSpawns == 0) {
            continue;
        }

        // Fill empty slots with pending attackers
        if (filledSlots < static_cast<int>(rt->numAttackerSpawns)) {
            AttackWaveAttackerSlot* slots = rt->Slots();
            for (int j = 0; j < rt->numAttackersPerWave; ++j) {
                if (slots[j].instanceID != -1) {
                    continue;
                }
                const int curAtt = static_cast<int>(rt->currentAttacker);
                if (curAtt < static_cast<int>(wave->numAttackers)) {
                    ++rt->currentAttacker;
                } else {
                    rt->currentAttacker = 0;
                }
                if (curAtt >= static_cast<int>(wave->numAttackers)) {
                    continue;
                }
                AttackWaveAttacker* attacker = wave->Attackers()[curAtt];
                if (!attacker || !OBTABLE_FindObject(attacker->objectID)) {
                    continue;
                }

                slots[j].instanceID = static_cast<int>(static_cast<uint32_t>(curAtt) | 0x80000000u);
                if (rt->numSpawnsThisLoad < wave->ignoreTimeForFirst) {
                    slots[j].spawnTimer = static_cast<float>(attacker->firstPauseTime);
                } else {
                    slots[j].spawnTimer = static_cast<float>(attacker->pauseTime);
                }
                if (rt->numSpawnsThisLoad < 0xffu) {
                    ++rt->numSpawnsThisLoad;
                }
                ++filledSlots;
                if (filledSlots >= static_cast<int>(rt->numAttackerSpawns)) {
                    break;
                }
            }
        }

        if (!canSpawnThisFrame) {
            continue;
        }

        // Tick pending slot timers and find the one with smallest timer
        AttackWaveAttackerSlot* bestSlot = nullptr;
        float bestTimer = 1.0e9f;
        AttackWaveAttackerSlot* slots = rt->Slots();
        for (int j = 0; j < rt->numAttackersPerWave; ++j) {
            const int id = slots[j].instanceID;
            if (id != -1 && id < 0) {
                slots[j].spawnTimer -= s_timeScale;
                if (slots[j].spawnTimer < bestTimer) {
                    bestTimer = slots[j].spawnTimer;
                    bestSlot = &slots[j];
                }
            }
        }

        if (!bestSlot || bestTimer > 0.0f) {
            continue;
        }

        const int attackerIdx = bestSlot->instanceID & 0x7fffffff;
        if (attackerIdx < 0 || attackerIdx >= static_cast<int>(wave->numAttackers)) {
            bestSlot->instanceID = -1;
            continue;
        }

        AttackWaveAttacker* attacker = wave->Attackers()[attackerIdx];
        Object* obj = OBTABLE_FindObject(attacker->objectID);
        if (!obj) {
            continue;
        }

        // Pick a random marker from attacker->markers
        s_attackWaveRandSeed = s_attackWaveRandSeed * 0x41c64e6du + 0x3039u;
        const int randVal = static_cast<int>((s_attackWaveRandSeed >> 16) & 0x7fffu);
        const int markerSlot = randVal % static_cast<int>(attacker->numMarkers);
        const unsigned int pmarkerID = attacker->markers[markerSlot];
        if (pmarkerID == 0 || !level->pmarkerList) {
            continue;
        }

        SpecialMarkerList* pmList = level->pmarkerList;
        int pmIdx = -1;
        const uint16_t* pmIDs = pmList->IDs();
        for (int m = 0; m < pmList->numMarkers; ++m) {
            if (pmIDs[m] == pmarkerID) {
                pmIdx = m;
                break;
            }
        }
        if (pmIdx < 0 || pmIdx >= pmList->numMarkers) {
            continue;
        }

        PMarkerData* pm = &pmList->PMarkers()[pmIdx];
        cdc::Vector3 spawnPos = cdc::Vector3::Make(
            pm->lx + levelOffset.x,
            pm->ly + levelOffset.y,
            pm->lz + levelOffset.z);

        float distSq = 0.0f;
        if (s_playerInstance) {
            const float dx = spawnPos.x - s_playerInstance->position.x;
            const float dy = spawnPos.y - s_playerInstance->position.y;
            const float dz = spawnPos.z - s_playerInstance->position.z;
            distSq = dx * dx + dy * dy + dz * dz;
        }

        const float minDist = static_cast<float>(pm->minDist);
        if (distSq < minDist * minDist) {
            continue;
        }
        const float maxDist = static_cast<float>(pm->maxDist);
        if (distSq > maxDist * maxDist) {
            continue;
        }

        if (pm->flags & 0x8000u) {
            if (!STREAM_PointNotVisible(&spawnPos)) {
                if (pm->flags & 0x4000u) {
                    if (!STREAM_PointNotLOS(&spawnPos)) {
                        continue;
                    }
                }
            }
        }

        if (STREAM_IsPositionOccupied(&spawnPos, 160.0f)) {
            canSpawnThisFrame = false;
            continue;
        }

        cdc::Euler spawnRot;
        spawnRot.x = 0.0f;
        spawnRot.y = 0.0f;
        spawnRot.z = pm->lrotz;
        spawnRot.w = 0.0f;

        Instance* spawned = INSTANCE_BirthObjectNoParent(
            static_cast<unsigned int>(level->streamUnitID),
            &spawnPos,
            &spawnRot,
            attacker->intro,
            obj,
            0,
            1);

        if (spawned) {
            spawned->iflags2 |= 0x20000;
            bestSlot->instanceID = spawned->instanceID;
            bestSlot->inRadius = 1;

            const int awData = SetMonsterAttackWaveData(
                static_cast<unsigned int>(waveIdx),
                0,
                static_cast<int>(attacker->spawnType),
                static_cast<int>(pmarkerID));
            INSTANCE_Post(spawned, 0x100003d, awData);

            if (rt->flags & 0x10u) {
                INSTANCE_Post(spawned, 0x1000050, reinterpret_cast<int>(s_playerInstance));
            }

            if (rt->numAttackerSpawns != 0xffu) {
                --rt->numAttackerSpawns;
            }

            STREAM_ApplyMessagesToAttackWaveInstance(rt, spawned);
        }

        canSpawnThisFrame = false;
    }
}

// 0x005d1c80 (PDB: 0x005d4740)
void STREAM_KillAttackWaveMonsters(AttackWaveRuntime* rt)
{
    const int active = STREAM_AttackWaveNumActiveAttackers(rt);
    if (rt->numAttackerSpawns != 0xffu) {
        rt->numAttackerSpawns = static_cast<uint8_t>(rt->numAttackerSpawns + active);
    }

    rt->currentAttacker = static_cast<uint8_t>(
        (static_cast<int>(rt->currentAttacker) - active + static_cast<int>(rt->numAttackersPerWave)) %
        static_cast<int>(rt->numAttackers));
    rt->numSpawnsThisLoad = 0;

    AttackWaveAttackerSlot* slots = rt->Slots();
    for (int i = 0; i < rt->numAttackersPerWave; ++i) {
        const int id = slots[i].instanceID;
        if (id != -1) {
            if (id >= 0) {
                Instance* inst = INSTANCE_Find(id);
                if (inst) {
                    INSTANCE_KillInstance(inst);
                }
            }
            slots[i].instanceID = -1;
        }
    }
}

// 0x005d1d10 (PDB: 0x005d47d0)
void STREAM_KillAttackWaveMonsters(Level* level, unsigned int waveID)
{
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, waveID);
    if (!rt) {
        std::printf("Attack wave %d does not exist!\n", waveID);
        return;
    }
    if (rt->rtFlags & 0xe0u) {
        return;
    }
    STREAM_KillAttackWaveMonsters(rt);
}

// 0x005d1d50 (PDB: 0x005d4810)
void STREAM_SignalKillAttackWaveMonsters(AttackWaveRuntime* rt)
{
    if (rt->rtFlags & 0xe0u) {
        return;
    }
    STREAM_KillAttackWaveMonsters(rt);
}

// 0x005d1d70 (PDB: 0x005d4830)
void STREAM_AddAttackWaveMovePosLimit(int waveID, int unitID, int paramPtr)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level) {
        return;
    }
    AttackWaveRuntime* rt = STREAM_FindAttackWaveRuntime(level, static_cast<unsigned int>(waveID));
    if (!rt || rt->movePosLimits.numLimits >= 6) {
        return;
    }

    const auto* param = reinterpret_cast<const AttackWaveMovePosLimitParam*>(paramPtr);
    cdc::Vector3 pos;
    if (!STREAM_GetPMarkerPos(&pos, param->markerID, param->unitID)) {
        return;
    }

    const int idx = rt->movePosLimits.numLimits;
    AttackWaveRuntimeMovePosLimit& dst = rt->movePosLimits.limit[idx];
    dst.x = pos.x;
    dst.y = pos.y;
    dst.z = pos.z;
    dst.rad = static_cast<float>(param->rad);
    dst.pursueRad = static_cast<float>(param->pursueRad < param->rad ? param->rad : param->pursueRad);
    rt->movePosLimits.numLimits = idx + 1;
}

// 0x005d1e30 (PDB: 0x005d48f0)
bool STREAM_InMovePosLimitsIdx(
    int waveIdx,
    int unitID,
    const cdc::Vector3* testPos,
    const cdc::Vector3* enemyPos,
    const cdc::Vector3* targetPos)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || waveIdx == -1) {
        return true;
    }
    AttackWaveRuntime* rt = level->attackWaveList->Runtimes()[waveIdx];
    if (!rt) {
        return true;
    }

    const int numLimits = rt->movePosLimits.numLimits;
    if (numLimits > 0) {
        bool inPursueRange = false;
        for (int i = 0; i < numLimits && !inPursueRange; ++i) {
            const AttackWaveRuntimeMovePosLimit& lim = rt->movePosLimits.limit[i];
            const float dz = std::fabs(enemyPos->z - lim.z);
            if (dz < 320.0f) {
                const float dx = enemyPos->x - lim.x;
                const float dy = enemyPos->y - lim.y;
                if (std::sqrt(dx * dx + dy * dy) < lim.pursueRad) {
                    inPursueRange = true;
                }
            }
        }

        for (int i = 0; i < numLimits; ++i) {
            const AttackWaveRuntimeMovePosLimit& lim = rt->movePosLimits.limit[i];
            const float dx = lim.x - testPos->x;
            const float dy = lim.y - testPos->y;
            const float dist2D = std::sqrt(dx * dx + dy * dy);
            const float maxRad = inPursueRange ? lim.pursueRad : lim.rad;
            if (dist2D <= maxRad) {
                return true;
            }
        }
        return false;
    }

    const int numPlanes = rt->movePosLimits.numPlaneLimits;
    if (numPlanes > 0) {
        for (int i = 0; i < numPlanes; ++i) {
            const AttackWaveRuntimePlaneMovePosLimit& pl = rt->movePosLimits.planeLimit[i];
            const float dTest = (testPos->x - pl.px) * pl.nx + (testPos->y - pl.py) * pl.ny;
            const float dTarget = (targetPos->x - pl.px) * pl.nx + (targetPos->y - pl.py) * pl.ny;
            if (dTest * dTarget > 0.0f) {
                return true;
            }
        }
        return false;
    }

    return true;
}

// 0x005d2100 (PDB: 0x005d4bc0)
void STREAM_GetPMarkerAABB(
    cdc::Vector3* outMin,
    cdc::Vector3* outMax,
    PMarkerData* pmarker,
    const cdc::Vector3* levelOffset)
{
    if (!outMin || !outMax || !pmarker) {
        return;
    }

    cdc::Euler rot;
    rot.x = pmarker->lrotx;
    rot.y = pmarker->lroty;
    rot.z = pmarker->lrotz;
    rot.w = 0.0f;

    cdc::Matrix rotMat;
    rotMat.Build_XYZOrder(rot);

    const cdc::Vector3 localCenter = cdc::Vector3::Make(
        static_cast<float>(pmarker->px + pmarker->mx) * 0.5f,
        static_cast<float>(pmarker->py + pmarker->my) * 0.5f,
        static_cast<float>(pmarker->pz + pmarker->mz) * 0.5f);

    const cdc::Vector3 worldCenter =
        cdc::Vector3::Make(pmarker->lx, pmarker->ly, pmarker->lz) + (*levelOffset) + (rotMat * localCenter);

    const cdc::Vector3 axX = rotMat * cdc::Vector3::Make(static_cast<float>(pmarker->px - pmarker->mx), 0.0f, 0.0f);
    const cdc::Vector3 axY = rotMat * cdc::Vector3::Make(0.0f, static_cast<float>(pmarker->py - pmarker->my), 0.0f);
    const cdc::Vector3 axZ = rotMat * cdc::Vector3::Make(0.0f, 0.0f, static_cast<float>(pmarker->pz - pmarker->mz));

    const cdc::Vector3 halfExtents = cdc::Vector3::Make(
        (std::fabs(axX.x) + std::fabs(axY.x) + std::fabs(axZ.x)) * 0.5f,
        (std::fabs(axX.y) + std::fabs(axY.y) + std::fabs(axZ.y)) * 0.5f,
        (std::fabs(axX.z) + std::fabs(axY.z) + std::fabs(axZ.z)) * 0.5f);

    *outMin = cdc::Vector3::Make(
        worldCenter.x - halfExtents.x,
        worldCenter.y - halfExtents.y,
        worldCenter.z - halfExtents.z);
    *outMax = cdc::Vector3::Make(
        worldCenter.x + halfExtents.x,
        worldCenter.y + halfExtents.y,
        worldCenter.z + halfExtents.z);
}

// 0x005d2470 (PDB: 0x005d4f30)
bool STREAM_IsInsidePMarker(const cdc::Vector3* pos, Level* level, PMarkerData* pmarker)
{
    cdc::Vector3 boxMin;
    cdc::Vector3 boxMax;
    cdc::Vector3 boxPos;
    cdc::Euler boxRot;
    STREAM_GetPMarkerBounds(&boxMin, &boxMax, &boxPos, &boxRot, level, pmarker);

    cdc::Matrix rotMat;
    rotMat.Build_XYZOrder(boxRot);
    cdc::Matrix invMat;
    cdc::OrthonormalInverse3x3(&invMat, rotMat);
    invMat.col3 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);

    const cdc::Vector3 rel = cdc::Vector3::Make(
        pos->x - boxPos.x,
        pos->y - boxPos.y,
        pos->z - boxPos.z);
    const cdc::Vector3 local = invMat * rel;

    if (local.x < boxMin.x || local.y < boxMin.y || local.z < boxMin.z) {
        return false;
    }
    if (local.x > boxMax.x || local.y > boxMax.y || local.z > boxMax.z) {
        return false;
    }
    return true;
}

// 0x005d25b0 (PDB: 0x005d5070)
void STREAM_SetPMarkerEnemyDiedFlag(const cdc::Vector3* pos, int pmarkerIdx, int unitID)
{
    Level* level = STREAM_GetLevelWithID(unitID);
    if (!level || !level->pmarkerList || pmarkerIdx < 0) {
        return;
    }
    SpecialMarkerList* list = level->pmarkerList;
    if (pmarkerIdx >= list->numMarkers) {
        return;
    }
    PMarkerData* pm = &list->PMarkers()[pmarkerIdx];
    if (STREAM_IsInsidePMarker(pos, level, pm)) {
        pm->flags |= 0x2000u;
    }
}
