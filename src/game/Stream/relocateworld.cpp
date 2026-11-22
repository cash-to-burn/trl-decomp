#include "game/Stream/relocateworld.h"

#include "game/Physics/CharacterProxy.h"
#include "game/Stream/stream.h"
#include "game/camera/camera.h"
#include "game/camera/cameracollide.h"
#include "game/collide.h"
#include "game/forwarddynamics.h"
#include "game/instance.h"
#include "game/markup.h"
#include "game/player/player.h"
#include "game/signal.h"
#include "game/spline.h"
#include <cstdint>

namespace SceneLayer {
// 0x005c20d0 (PDB: 0x005c43c0 / ?RelocateUnit@SceneLayer@@SAXPAUStreamUnit@@ABVVector3@cdc@@@Z)
extern void RelocateUnit(StreamUnit* unit, const cdc::Vector3& offset);
} // namespace SceneLayer

// External subsystem world-relocation helpers
// 0x0041e820 (PDB: 0x0041d7f0 / ?CDCCine_Relocate@@YAXPAULevel@@ABVVector3@cdc@@@Z)
extern void CDCCine_Relocate(Level* level, const cdc::Vector3& offset);
// 0x0041f560 (PDB: 0x0041e530 / ?CdcPlannerRelocateLevel@@YAXPAULevel@@ABVVector3@cdc@@@Z)
extern void CdcPlannerRelocateLevel(Level* level, const cdc::Vector3& offset);
// 0x0042dbc0 (PDB: 0x0042eb00 / ?EVENT_RelocateMovingWater@@YAXPAUStreamUnit@@ABVVector3@cdc@@@Z)
extern void EVENT_RelocateMovingWater(StreamUnit* unit, const cdc::Vector3& offset);
// 0x00446070 (PDB: 0x00447390 / ?FX_Relocate@@YAXABVVector3@cdc@@@Z)
extern void FX_Relocate(const cdc::Vector3& offset);
// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_Post(Instance* instance, int message, int data);
// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);
// 0x00459c90 (PDB: 0x0045b310 / ?LIGHT_RelocateDynamicLights@@YAXABVVector3@cdc@@@Z)
extern void LIGHT_RelocateDynamicLights(const cdc::Vector3& offset);
// 0x00460ca0 (PDB: 0x00462660 / ?MINIINSTANCE_RelocateInstances@@YAXABVVector3@cdc@@H@Z)
extern void MINIINSTANCE_RelocateInstances(const cdc::Vector3& offset, int streamUnitID);
// 0x0046c180 (PDB: 0x0046dae0 / ?TERRAIN_FSFXStack_Relocate@@YAXABVVector3@cdc@@@Z)
extern void TERRAIN_FSFXStack_Relocate(const cdc::Vector3& offset);
// 0x00492c50 (PDB: 0x00494760 / ?ENEMY_RelocateCoordsForSystem@@YAXPAUStreamUnit@@ABVVector3@cdc@@@Z)
extern void ENEMY_RelocateCoordsForSystem(StreamUnit* unit, const cdc::Vector3& offset);
// 0x005751c0 (PDB: 0x00577690 / ?Relocate@InterpoBlend@@QAEXABVVector3@cdc@@@Z)
static void InterpoBlend_Relocate(InterpoBlend* blend, const cdc::Vector3& offset)
{
    using Fn = void(__thiscall*)(InterpoBlend*, const cdc::Vector3&);
    reinterpret_cast<Fn>(0x005751c0)(blend, offset);
}

// 0x010c59e4: head of active instance linked list
extern Instance* g_instanceListHead;

// VMObject (game/Stream/RelocateWorld.cpp, PDB size: 0x70)
struct VMObject {
    /* 0x00 */ float table[16];
    /* 0x40 */ float posX;
    /* 0x44 */ float posY;
    /* 0x48 */ float posZ;
    /* 0x4c */ float radius;
    /* 0x50 */ uint8_t flags;
    /* 0x51 */ uint8_t pad51;
    /* 0x52 */ uint8_t uniqueID;
    /* 0x53 */ uint8_t pad53;
    /* 0x54 */ int16_t currentDestTable;
    /* 0x56 */ int16_t currentIdx;
    /* 0x58 */ float timer;
    /* 0x5c */ char* name;
    /* 0x60 */ float currentVMOScale;
    /* 0x64 */ float targetVMOScale;
    /* 0x68 */ float VMOScaleSpeed;
    /* 0x6c */ uint32_t pad6c;
};
static_assert(sizeof(VMObject) == 0x70, "VMObject size mismatch");

// SFXMkr (game/Sound, PDB size: 0x104)
struct SFXMkr {
    /* 0x00 */ float posX;
    /* 0x04 */ float posY;
    /* 0x08 */ float posZ;
    /* 0x0c */ uint8_t pad0c[0xf8];
};
static_assert(sizeof(SFXMkr) == 0x104, "SFXMkr size mismatch");

namespace {

// BGInstance (game/Terrain, PDB size: 0xf0)
struct RelocBGInstance {
    /* 0x00 */ cdc::Matrix introMatrix;
    /* 0x40 */ cdc::Matrix matrix;
    /* 0x80 */ cdc::Matrix invMatrix;
    /* 0xc0 */ void* bgObject;
    /* 0xc4 */ uint32_t flags;
    /* 0xc8 */ MultiSpline* multiSpline;
    /* 0xcc */ uint8_t padcc[0x24];
};
static_assert(sizeof(RelocBGInstance) == 0xf0, "RelocBGInstance size mismatch");

inline void AddVec3(float& x, float& y, float& z, const cdc::Vector3& offset)
{
    x += offset.x;
    y += offset.y;
    z += offset.z;
}

void RelocateTerrainGroup(TerrainGroup* group, const cdc::Vector3& offset)
{
    if (group == nullptr) {
        return;
    }
    group->globalOffset = group->globalOffset + offset;
    if (group->mesh != nullptr) {
        auto* meshOrigin = reinterpret_cast<cdc::Vector3*>(
            reinterpret_cast<uint8_t*>(group->mesh) + 0x20);
        *meshOrigin = *meshOrigin + offset;
    }
}

} // namespace

// 0x005d31c0 (PDB: 0x005d5c80 / ?STREAM_RelocateAttackWaveMovePosLimits@@YAXPAUStreamUnit@@ABVVector3@cdc@@@Z)
void STREAM_RelocateAttackWaveMovePosLimits(StreamUnit* unit, const cdc::Vector3& offset)
{
    uint32_t* waveList = reinterpret_cast<uint32_t*>(unit->level->attackWaveList);
    if (waveList == nullptr) {
        return;
    }

    const int numWaves = static_cast<int>(waveList[0]);
    if (numWaves == 0) {
        return;
    }

    const int alignedIds = (numWaves + 1) & ~1;
    auto** waves = reinterpret_cast<AttackWaveRuntime**>(
        reinterpret_cast<uint16_t*>(waveList) + alignedIds + 2);
    if (waves == nullptr) {
        return;
    }

    for (int i = 0; i < numWaves; ++i) {
        auto* limits = reinterpret_cast<uint8_t*>(waves[i]) + 0x24; // movePosLimits

        const int numLimits = *reinterpret_cast<int*>(limits + 0x00);
        auto* limitArr = limits + 0x04;
        for (int j = 0; j < numLimits; ++j) {
            float* p = reinterpret_cast<float*>(limitArr + j * 0x14);
            AddVec3(p[0], p[1], p[2], offset);
        }

        const int numPlaneLimits = *reinterpret_cast<int*>(limits + 0x7c);
        auto* planeArr = limits + 0x80;
        for (int j = 0; j < numPlaneLimits; ++j) {
            float* p = reinterpret_cast<float*>(planeArr + j * 0x18);
            AddVec3(p[0], p[1], p[2], offset);
        }

        const int numRunAndGun = *reinterpret_cast<int*>(limits + 0x98);
        auto* rngArr = limits + 0x9c;
        for (int j = 0; j < numRunAndGun; ++j) {
            float* p = reinterpret_cast<float*>(rngArr + j * 0x18);
            AddVec3(p[0], p[1], p[2], offset);
        }

        const int numPatrol = *reinterpret_cast<int16_t*>(limits + 0x12c);
        auto* patrolArr = limits + 0x130;
        for (int j = 0; j < numPatrol; ++j) {
            float* p = reinterpret_cast<float*>(patrolArr + j * 0x20);
            AddVec3(p[0], p[1], p[2], offset);
            AddVec3(p[3], p[4], p[5], offset);
        }
    }
}

// 0x005d3310 (PDB: 0x005d5dd0 / ?RelocateCameras@@YAXPAUCameraKey@@HABVVector3@cdc@@@Z)
void RelocateCameras(CameraKey* cameras, int numCameras, const cdc::Vector3& offset)
{
    const int16_t dx = static_cast<int16_t>(static_cast<int>(offset.x));
    const int16_t dy = static_cast<int16_t>(static_cast<int>(offset.y));
    const int16_t dz = static_cast<int16_t>(static_cast<int>(offset.z));

    for (int i = 0; i < numCameras; ++i) {
        auto* words = reinterpret_cast<int16_t*>(&cameras[i]);
        words[0] += dx; // x
        words[1] += dy; // y
        words[2] += dz; // z
        words[8] += dx; // tx
        words[9] += dy; // ty
        words[10] += dz; // tz
    }
}

// 0x005d3370 (PDB: 0x005d5e30 / ?RelocateVMObjects@@YAXPAUVMObject@@HABVVector3@cdc@@@Z)
void RelocateVMObjects(VMObject* vmObjects, int numVMObjects, const cdc::Vector3& offset)
{
    for (int i = 0; i < numVMObjects; ++i) {
        AddVec3(vmObjects[i].posX, vmObjects[i].posY, vmObjects[i].posZ, offset);
    }
}

// 0x005d34a0 (PDB: 0x005d5f60 / ?RelocateSFXMarkers@@YAXPAUSFXMkr@@HABVVector3@cdc@@@Z)
void RelocateSFXMarkers(SFXMkr* markers, int numMarkers, const cdc::Vector3& offset)
{
    for (int i = 0; i < numMarkers; ++i) {
        AddVec3(markers[i].posX, markers[i].posY, markers[i].posZ, offset);
    }
}

// 0x005d3500 (PDB: 0x005d5fc0 / ?STREAM_RelocateMisc@@YAXABVVector3@cdc@@@Z)
void STREAM_RelocateMisc(const cdc::Vector3& offset)
{
    FX_Relocate(offset);
    LIGHT_RelocateDynamicLights(offset);
    TERRAIN_FSFXStack_Relocate(offset);
}

// 0x005d3520 (PDB: 0x005d5fe0 / ?RelocateSavedCameras@@YAXPAUCamera@@PAULevel@@ABVVector3@cdc@@@Z)
void RelocateSavedCameras(Camera* camera, Level* level, const cdc::Vector3& offset)
{
    const int16_t stackCount = *reinterpret_cast<const int16_t*>(&camera->stack);
    for (int i = 0; i <= stackCount; ++i) {
        const int mode = camera->savedMode[i];
        if ((mode == 4 || mode == 3) && camera->savedCinematic[i].level == level) {
            SavedCinematic& sc = camera->savedCinematic[i];
            sc.position = sc.position + offset;
            sc.focusPoint = sc.focusPoint + offset;
            sc.targetPos = sc.targetPos + offset;
            sc.targetFocusPoint = sc.targetFocusPoint + offset;
            sc.materialSplinecamData.sourceStartPoint = sc.materialSplinecamData.sourceStartPoint + offset;
            sc.materialSplinecamData.targetStartPoint = sc.materialSplinecamData.targetStartPoint + offset;
            sc.materialSplinecamData.thirdStartPoint = sc.materialSplinecamData.thirdStartPoint + offset;
            sc.alternateSplinecamData.sourceStartPoint = sc.alternateSplinecamData.sourceStartPoint + offset;
            sc.alternateSplinecamData.targetStartPoint = sc.alternateSplinecamData.targetStartPoint + offset;
            sc.alternateSplinecamData.thirdStartPoint = sc.alternateSplinecamData.thirdStartPoint + offset;
        }
    }
}

// 0x005d3640 (PDB: 0x005d6100 / ?STREAM_AdjustSpline@@YAXPAUSpline@@ABVVector3@cdc@@@Z)
void STREAM_AdjustSpline(Spline* spline, const cdc::Vector3& offset)
{
    for (uint16_t i = 0; i < spline->numKeys; ++i) {
        SplineKey& k = spline->keys[i];
        k.point = k.point + offset;
        if ((spline->flags & 0x08) != 0) {
            k.d1 = k.d1 + offset;
            k.d2 = k.d2 + offset;
        }
    }
}

// 0x005d3690 (PDB: 0x005d6150 / ?STREAM_OffsetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@_N@Z)
void STREAM_OffsetInstancePosition(Instance* instance, const cdc::Vector3& offset, bool isPortalOffset)
{
    instance->position = instance->position + offset;
    instance->centerOfMass = instance->centerOfMass + offset;
    instance->oldPos = instance->oldPos + offset;
    instance->shadowPosition = instance->shadowPosition + offset;

    COLLIDE_UpdateAllTransformsf(instance, offset);
    COLLIDE_MoveAllTransformsf(instance, offset);
    CLOTH_RelocateAllCloth(instance, offset);

    if (instance == theCamera.focusInstance) {
        CAMERA_Relocate(&theCamera, const_cast<cdc::Vector3*>(&offset), isPortalOffset ? 1 : 0);
    }

    if (instance == s_playerInstance && gPlayer != nullptr && gPlayer->interpoBlend != nullptr) {
        InterpoBlend_Relocate(gPlayer->interpoBlend, offset);
    }

    COLLIDE_RelocateDynamicWorldPosMarkers(instance, offset);
}

// 0x005d3740 (PDB: 0x005d6200 / ?STREAM_SetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos)
{
    const cdc::Vector3 offset = pos - instance->position;
    STREAM_OffsetInstancePosition(instance, offset, false);

    if (instance->characterProxy != nullptr) {
        if ((instance->object->oflags2 & 0x100000u) != 0u) {
            instance->characterProxy->SetPosition(instance->position);
        } else if (instance->matrix != nullptr) {
            const cdc::Vector& src = instance->matrix[1].col3;
            const cdc::Vector3 matPos = cdc::Vector3::Make(src.x, src.y, src.z, src.w);
            instance->characterProxy->SetPosition(matPos);
        }
        instance->characterProxy->TeleportToNewSettings();
    }
}

// 0x005d37c0 (PDB: 0x005d6280 / ?RelocateStreamPortals@@YAXPAUStreamUnitPortal@@HABVVector3@cdc@@@Z)
void RelocateStreamPortals(StreamUnitPortal* portals, int numPortals, const cdc::Vector3& offset)
{
    for (int i = 0; i < numPortals; ++i) {
        StreamUnitPortal& p = portals[i];
        p.min = p.min + offset;
        p.max = p.max + offset;
        for (int j = 0; j < 4; ++j) {
            p.quad[j] = p.quad[j] + offset;
        }
    }
}

// 0x005d3830 (PDB: 0x005d62f0 / ?RelocateMarkUps@@YAXPAUMarkUp@@HABVVector3@cdc@@@Z)
void RelocateMarkUps(MarkUp* markups, int numMarkups, const cdc::Vector3& offset)
{
    for (int i = 0; i < numMarkups; ++i) {
        MarkUp& m = markups[i];
        AddVec3(m.pos[0], m.pos[1], m.pos[2], offset);
        if (m.polyLine != nullptr) {
            PolyLine* pl = m.polyLine;
            cdc::Vector3* pts = pl->Points();
            for (int j = pl->numPoints; j > 0; --j) {
                pts[j - 1] = pts[j - 1] + offset;
            }
        }
    }
}

// 0x005d38b0 (PDB: 0x005d6370 / ?RelocateTerrain@@YAXPAUTerrain@@ABVVector3@cdc@@@Z)
void RelocateTerrain(Terrain* terrain, const cdc::Vector3& offset)
{
    Intro* intros = terrain->introList;
    for (int i = 0; i < terrain->numIntros; ++i) {
        Intro& intro = intros[i];
        intro.position = intro.position + offset;
        if (intro.multiSpline != nullptr && intro.multiSpline->positional != nullptr) {
            STREAM_AdjustSpline(intro.multiSpline->positional, offset);
        }
    }

    auto* bgList = reinterpret_cast<RelocBGInstance*>(terrain->BGInstanceList);
    for (int i = 0; i < terrain->numBGInstances; ++i) {
        RelocBGInstance& bg = bgList[i];
        AddVec3(bg.matrix.col3.x, bg.matrix.col3.y, bg.matrix.col3.z, offset);
        AddVec3(bg.introMatrix.col3.x, bg.introMatrix.col3.y, bg.introMatrix.col3.z, offset);

        if (bg.multiSpline != nullptr && bg.multiSpline->positional != nullptr) {
            STREAM_AdjustSpline(bg.multiSpline->positional, offset);
        }
    }

    RelocateStreamPortals(terrain->streamUnitPortals, terrain->numStreamUnitPortals, offset);
}

// 0x005d39e0 (PDB: 0x005d64a0 / ?STREAM_RelocateUnit@@YAXPAUStreamUnit@@ABVVector3@cdc@@@Z)
void STREAM_RelocateUnit(StreamUnit* unit, const cdc::Vector3& offset)
{
    Level* level = unit->level;

    SceneLayer::RelocateUnit(unit, offset);
    RelocateTerrain(level->terrain, offset);
    RelocateVMObjects(reinterpret_cast<VMObject*>(level->terrain->vmobjectList),
                      level->terrain->numVMObjects, offset);
    RelocateMarkUps(level->markupList, level->numMarkUps, offset);
    RelocateCameras(level->cameraList, level->numCameras, offset);
    RelocateSavedCameras(&theCamera, level, offset);
    CDCCine_Relocate(level, offset);
    EVENT_RelocateMovingWater(unit, offset);
    CdcPlannerRelocateLevel(level, offset);
    RelocateSFXMarkers(reinterpret_cast<SFXMkr*>(level->SFXMarkerList),
                       level->NumberOfSFXMarkers, offset);

    if (level->waterZLevel != -1.0e7f && level->waterZLevel != 1.0e7f) {
        level->waterZLevel += offset.z;
    }

    auto* groups = reinterpret_cast<TerrainGroup*>(level->terrain->terrainGroups);
    for (int i = 0; i < level->terrain->numTerrainGroups; ++i) {
        RelocateTerrainGroup(&groups[i], offset);
    }

    RelocateTerrainGroup(
        reinterpret_cast<TerrainGroup*>(level->terrain->signalTerrainGroup),
        offset);

    const int unitID = unit->StreamUnitID;
    for (Instance* inst = g_instanceListHead; inst != nullptr; inst = inst->next) {
        if (inst->introUniqueID != 0 || inst->currentStreamUnitID == unitID) {
            // Retail compares inst->currentStreamUnitID (int16 at +0xb2) against unit->StreamUnitID.
        }
        if (static_cast<int>(*reinterpret_cast<int16_t*>(&inst->currentStreamUnitID)) == unitID) {
            STREAM_OffsetInstancePosition(inst, offset, true);
            INSTANCE_Post(inst, 0x100008, static_cast<int>(reinterpret_cast<uintptr_t>(&offset)));
        }
    }

    MINIINSTANCE_RelocateInstances(offset, unitID);
    ENEMY_RelocateCoordsForSystem(unit, offset);
    STREAM_RelocateAttackWaveMovePosLimits(unit, offset);
}
