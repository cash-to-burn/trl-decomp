#include "game/Stream/componentstream.h"

#include "cdc/cdcSys/Allocator.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/Stream/relocateworld.h"
#include "game/Stream/stream.h"
#include "game/VehicleSection/TrackStream.h"
#include "game/collide.h"
#include "game/instance.h"
#include "game/markup.h"
#include "game/player/player.h"
#include "game/resolve/resolve.h"
#include "game/signal.h"
#include <cstring>

// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);
// 0x00455db0 (PDB: 0x00457430 / ?INSTANCE_SetCurrentStreamUnitID@@YAXPAUInstance@@H@Z)
extern void INSTANCE_SetCurrentStreamUnitID(Instance* instance, int streamUnitID);
// 0x0045c3c0 (PDB: 0x0045daf0 / ?LOAD_UnitFileName@@YAXPAD00@Z)
extern void LOAD_UnitFileName(char* outPath, const char* levelName, const char* extension);
// 0x0045dbe0 (PDB: 0x0045f370)
extern MarkupManager* g_markupManager; // 0x01117484
// 0x01116f50
extern MultibodySystem* g_multibodySystem;
// 0x010e574c
extern bool g_disableWaitForUnit;
// 0x010e5364
extern int g_componentLoadCounter;
// 0x010e537c
extern char g_baseAreaName[64];
// 0x010e5398
extern int g_currentStreamUnitID;
// 0x010e52b8
extern Level* g_currentLevel;
// 0x010e56e0: intro ID of player start
extern int g_playerIntroID;

// Stream unit internal helpers (Original: game/Stream/stream.cpp)
// 0x005d3bc0 (PDB: 0x005d6680)
extern void STREAM_AbortAreaLoadName(const char* areaName);
// 0x005d3db0 (PDB: 0x005d6870)
extern void* STREAM_FindUnitInfo(const char* areaName);
// 0x005d4750 (PDB: 0x005d7210)
extern void STREAM_DoObjectLoadAndDump(StreamUnit* unit);
// 0x005d4ba0 (PDB: 0x005d7660)
extern void* STREAM_GetTerrainGroupWithUniqueId(StreamUnit* unit, int uniqueId);
// 0x005d4bf0 (PDB: 0x005d76b0)
extern Intro* STREAM_GetIntroWithUniqueId(StreamUnit* unit, int uniqueId);
// 0x005d5090 (PDB: 0x005d7b80)
extern void STREAM_LoadLevelObjects(StreamUnit* unit);
// 0x005d51a0 (PDB: 0x005d7c60)
extern void STREAM_DumpLoadingObjects();
// 0x005d5670 (PDB: 0x005d8160)
extern void STREAM_StreamLoadLevelReturn(void* loadedData, void* data1, void* data2, ResolveObject* resolveObj);
// 0x005d56f0 (PDB: 0x005d81e0)
extern StreamUnit* STREAM_LoadLevelInternal(const char* baseAreaName, StreamUnitPortal* portal, bool flag);
// 0x005d5910 (PDB: 0x005d8400)
extern void STREAM_WaitForUnitFlag(StreamUnit* unit, bool flag);

// 0x005c2090 (PDB: 0x005c4380 / ?RelocateWorld@SceneLayer@@SAXABVVector3@cdc@@@Z)
namespace SceneLayer {
extern void RelocateWorld(const cdc::Vector3& offset);
} // namespace SceneLayer

namespace {

// 0x01159258
char s_lastComponentAreaName[256] = {};

ComponentLoadData* AllocComponentLoadData()
{
    return static_cast<ComponentLoadData*>(
        cdc::Alloc::Default()->Alloc(sizeof(ComponentLoadData), cdc::kMemTagDefault));
}

void FreeComponentLoadData(ComponentLoadData* data)
{
    cdc::Alloc::Default()->Free(data);
}

StreamUnit* QueueComponentStreamLoad(const char* name, ComponentLoadData* loadData)
{
    StreamUnit* slot = nullptr;
    for (int i = 0; i < MAX_STREAM_UNITS; ++i) {
        if (StreamUnitList[i].used == 0) {
            slot = &StreamUnitList[i];
            break;
        }
    }
    if (slot == nullptr) {
        return &StreamUnitList[MAX_STREAM_UNITS];
    }

    char path[256];
    LOAD_UnitFileName(path, name, "drm");
    slot->used = 1;
    std::strcpy(slot->baseAreaName, name);
    slot->StreamUnitID = -1;
    slot->FrameCount = 0;
    slot->unitFlags = 0;
    slot->unitHidden = 0;
    slot->loadData = loadData;
    slot->resolveObj = Resolve::Load(
        path,
        &STREAM_LoadComponentLevelReturn,
        nullptr,
        slot,
        reinterpret_cast<void**>(&slot->level));
    return slot;
}

StreamUnitPortal* FindParentExitPortal(StreamUnit* parentUnit)
{
    Level* parentLevel = parentUnit->level;
    Terrain* parentTerrain = parentLevel->terrain;
    for (int j = 0; j < parentTerrain->numStreamUnitPortals; ++j) {
        StreamUnitPortal& pPortal = parentTerrain->streamUnitPortals[j];
        Signal* pSig = SIGNAL_FindSignalStream(parentLevel, pPortal.MSignalID);
        if ((*reinterpret_cast<const uint8_t*>(pSig) & 0x40u) != 0 ||
            std::strcmp(pPortal.tolevelname, "comp_exit1") == 0) {
            reinterpret_cast<uint8_t*>(pSig)[1] |= 0x01u;
            return &pPortal;
        }
    }
    return nullptr;
}

bool ConnectComponentAndParentPortals(
    StreamUnitPortal& compPortal,
    int parentUnitId,
    const char* compAreaName,
    int compStreamId)
{
    StreamUnit* parentUnit = STREAM_GetStreamUnitWithID(parentUnitId);
    StreamUnitPortal* matchedExit = FindParentExitPortal(parentUnit);
    if (matchedExit == nullptr) {
        return false;
    }
    std::strcpy(compPortal.tolevelname, parentUnit->baseAreaName);
    compPortal.toSignalID = matchedExit->MSignalID;
    compPortal.streamID = static_cast<int16_t>(parentUnitId);
    std::strcpy(matchedExit->tolevelname, compAreaName);
    matchedExit->toSignalID = compPortal.MSignalID;
    matchedExit->streamID = static_cast<int16_t>(compStreamId);
    return true;
}

void UnhideLoadedIntros(StreamUnit* unit, const ComponentLoadData* loadData)
{
    for (int i = 0; i < loadData->introCount; ++i) {
        Intro* intro = STREAM_GetIntroWithUniqueId(unit, loadData->intros[i]);
        if (intro != nullptr) {
            intro->introFlags &= 0x7fffffffu;
        }
    }
}

} // namespace

// 0x005d2610 (PDB: 0x005d50d0 / ?STREAM_LoadComponentLevelReturn@@YAXPAX00PAVResolveObject@@@Z)
void STREAM_LoadComponentLevelReturn(void* loadedData, void* data1, void* data2, ResolveObject* resolveObj)
{
    Level* level = static_cast<Level*>(loadedData);
    StreamUnit* unit = static_cast<StreamUnit*>(data2);
    auto* loadData = static_cast<ComponentLoadData*>(unit->loadData);

    Terrain* terrain = level->terrain;
    for (int i = 0; i < terrain->numIntros; ++i) {
        Intro& intro = terrain->introList[i];
        intro.introFlags |= 0x80000000u;
    }

    if (loadData != nullptr) {
        if (loadData->isDisconnected == 0) {
            const int playerUnitId = static_cast<int>(
                *reinterpret_cast<int16_t*>(&s_playerInstance->currentStreamUnitID));
            if (loadData->targetUnitID == playerUnitId) {
                StreamUnit* targetUnit = STREAM_GetStreamUnitWithID(loadData->targetUnitID);
                Level* targetLevel = targetUnit->level;
                Terrain* targetTerrain = targetLevel->terrain;
                for (int i = 0; i < targetTerrain->numStreamUnitPortals; ++i) {
                    StreamUnitPortal& targetPortal = targetTerrain->streamUnitPortals[i];
                    Signal* sig = SIGNAL_FindSignalStream(targetLevel, targetPortal.MSignalID);
                    const uint16_t sigFlags = *reinterpret_cast<const uint16_t*>(sig);
                    if ((sigFlags & 0x0100u) == 0 &&
                        ((sigFlags & 0x0040u) != 0 || std::strcmp(targetPortal.tolevelname, "comp_exit1") == 0)) {
                        loadData->parentUnitID = targetPortal.toStreamUnit
                            ? static_cast<int>(reinterpret_cast<intptr_t>(targetPortal.toStreamUnit))
                            : 0;
                        // targetPortal->toStreamUnit may hold ID directly here
                        loadData->parentUnitID = *reinterpret_cast<int*>(&targetPortal.toStreamUnit);
                        if ((unit->unitFlags & 1) != 0) {
                            unit->unitFlags &= ~1;
                        }
                        break;
                    }
                }
            }
        }

        if (loadData->parentUnitID != 0) {
            Terrain* compTerrain = level->terrain;
            for (int i = 0; i < compTerrain->numStreamUnitPortals; ++i) {
                StreamUnitPortal& compPortal = compTerrain->streamUnitPortals[i];
                Signal* compSig = SIGNAL_FindSignalStream(level, compPortal.MSignalID);
                const uint8_t sigByte = *reinterpret_cast<const uint8_t*>(compSig);
                if (static_cast<int8_t>(sigByte) < 0 ||
                    std::strcmp(compPortal.tolevelname, "comp_entry1") != 0) {
                    continue;
                }
                if ((sigByte & 0x40u) == 0) {
                    (void)std::strcmp(compPortal.tolevelname, "comp_exit1");
                }

                ConnectComponentAndParentPortals(
                    compPortal,
                    loadData->parentUnitID,
                    unit->baseAreaName,
                    level->streamUnitID);
                reinterpret_cast<uint8_t*>(compSig)[1] |= 0x01u;
                break;
            }
        }

        UnhideLoadedIntros(unit, loadData);
    }

    STREAM_StreamLoadLevelReturn(loadedData, data1, data2, resolveObj);

    const char* worldName = level->worldName;
    const bool isVehicleTrack =
        std::strcmp(worldName, "vehone17") == 0 ||
        std::strcmp(worldName, "vehoneend1") == 0 ||
        std::strcmp(worldName, "vtrainstart1") == 0 ||
        std::strcmp(worldName, "vtrainend1") == 0;

    auto* groups = reinterpret_cast<uint32_t*>(terrain->terrainGroups);
    for (int i = 0; i < terrain->numTerrainGroups; ++i) {
        auto* grp = reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(groups) + i * 0xb0);
        if (grp != nullptr) {
            const int id = static_cast<int>(grp[0x24 / 4]);
            if (!isVehicleTrack || id < 34 || id > 36) {
                grp[0x20 / 4] |= 0x03u;
            }
        }
    }

    if (loadData != nullptr) {
        for (int i = 0; i < loadData->terrainCount; ++i) {
            auto* tg = static_cast<uint32_t*>(
                STREAM_GetTerrainGroupWithUniqueId(unit, loadData->terrainGroups[i]));
            if (tg != nullptr) {
                tg[0x20 / 4] &= ~0x03u;
            }
        }

        if (loadData->isStart != 0) {
            Intro* startIntros = unit->level->introList;
            const int numIntros = unit->level->numIntros;
            for (int i = 0; i < numIntros; ++i) {
                if (startIntros[i].UniqueID == g_playerIntroID) {
                    STREAM_SetInstancePosition(s_playerInstance, startIntros[i].position);
                    INSTANCE_SetRotation(s_playerInstance, startIntros[i].rotation);
                    INSTANCE_SetCurrentStreamUnitID(s_playerInstance, unit->StreamUnitID);
                    break;
                }
            }
        }

        FreeComponentLoadData(loadData);
    }
}

// 0x005d2a90 (PDB: 0x005d5550 / ?STREAM_LoadDisconnectedComponent@@YAPAUStreamUnit@@PBDHPAFH1H@Z)
StreamUnit* STREAM_LoadDisconnectedComponent(
    const char* name,
    int prevUnitId,
    int16_t* terrainGroups,
    int terrainCount,
    int16_t* intros,
    int introCount)
{
    ComponentLoadData* loadData = AllocComponentLoadData();
    loadData->parentUnitID = 0;
    std::memcpy(loadData->terrainGroups, terrainGroups, 0x80);
    loadData->terrainCount = terrainCount;
    std::memcpy(loadData->intros, intros, 0x80);
    loadData->introCount = introCount;
    loadData->isDisconnected = 0;
    loadData->isStart = 0;
    loadData->targetUnitID = prevUnitId;

    return QueueComponentStreamLoad(name, loadData);
}

// 0x005d2bb0 (PDB: 0x005d5670 / ?STREAM_ConnectComponentLevel@@YAPAUStreamUnit@@PADPAUStreamUnitPortal@@_N@Z)
StreamUnit* STREAM_ConnectComponentLevel(char* name, StreamUnitPortal* portal, bool flag)
{
    int i = 0;
    for (; i < MAX_STREAM_UNITS; ++i) {
        StreamUnit* unit = &StreamUnitList[i];
        if (unit->used != 0 && unit->used != 4 && std::strcmp(unit->baseAreaName, name) == 0) {
            if (unit->used != 1) {
                unit->FrameCount = 0;
                if (!flag) {
                    std::strcpy(g_baseAreaName, name);
                    g_currentStreamUnitID = unit->StreamUnitID;
                    g_currentLevel = unit->level;
                    return unit;
                }
                STREAM_DumpLoadingObjects();
            }
            return unit;
        }
    }
    (void)portal;
    return &StreamUnitList[i];
}

// 0x005d2c40 (PDB: 0x005d5700 / ?STREAM_ComponentLoadAndInit@@YAPAUStreamUnit@@PADPAUGameTracker@@@Z)
StreamUnit* STREAM_ComponentLoadAndInit(char* name, GameTracker* /*tracker*/)
{
    bool startedLoad = false;
    if (s_lastComponentAreaName[0] != '\0') {
        STREAM_AbortAreaLoadName(s_lastComponentAreaName);
    }

    std::strcpy(s_lastComponentAreaName, name);
    StreamUnit* unit = STREAM_GetStreamUnitWithName(name);
    if (unit == nullptr) {
        unit = STREAM_LoadLevelInternal(name, nullptr, true);
        startedLoad = true;
    }

    STREAM_WaitForUnitFlag(unit, startedLoad);
    if (!g_disableWaitForUnit) {
        unit->unitFlags = static_cast<int16_t>(unit->unitFlags | static_cast<int16_t>(0x8000));
    }

    cdc::Vector3 offset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    if (unit->level->objectNameList != nullptr) {
        // Relocate world negatively by unit's first anchor vector if present
        auto* origin = reinterpret_cast<const float*>(unit->level->objectNameList);
        offset.x = -origin[0];
        offset.y = -origin[1];
        offset.z = -origin[2];
        offset.w = 0.0f;
    }

    ++g_componentLoadCounter;

    Terrain* terrain = unit->level->terrain;
    for (int i = 0; i < terrain->numStreamUnitPortals; ++i) {
        STREAM_MarkUnitNeeded(terrain->streamUnitPortals[i].streamID);
    }
    STREAM_MarkUnitNeeded(unit->StreamUnitID);
    STREAM_DumpAllUnitsNotNeeded();
    STREAM_DoObjectLoadAndDump(unit);

    SceneLayer::RelocateWorld(offset);
    STREAM_RelocateUnit(unit, offset);
    STREAM_RelocateMisc(offset);

    StreamUnitPortal* portal = terrain->streamUnitPortals;
    for (int i = 0; i < terrain->numStreamUnitPortals; ++i, ++portal) {
        Signal* sig = SIGNAL_FindSignalStream(unit->level, portal->MSignalID);
        if ((*reinterpret_cast<const uint8_t*>(sig) & 0x40u) == 0 &&
            std::strcmp(portal->tolevelname, "comp_exit1") == 0 &&
            std::strcmp(portal->tolevelname, "comp_entry1") == 0) {
            STREAM_ConnectComponentLevel(portal->tolevelname, portal, false);
        } else {
            const int activeUnit = static_cast<int>(TrackStream::GetActiveUnitId());
            const int playerUnit = static_cast<int>(
                *reinterpret_cast<const int16_t*>(&s_playerInstance->currentStreamUnitID));
            (void)activeUnit;
            if (TrackStream::IsPreviousUnit(static_cast<int16_t>(playerUnit))) {
                StreamUnit* active = STREAM_GetStreamUnitWithID(TrackStream::GetActiveUnitId());
                STREAM_ConnectComponentLevel(active->baseAreaName, portal, false);
            }
        }
    }

    if (g_multibodySystem != nullptr) {
        g_multibodySystem->Relocate(offset);
    }
    if (g_markupManager != nullptr) {
        g_markupManager->Relocate(offset);
    }
    return unit;
}

// 0x005d2e60 (PDB: 0x005d5920 / ?STREAM_LoadComponentLevel@@YAPAUStreamUnit@@PBDHPAFH1H_N@Z)
StreamUnit* STREAM_LoadComponentLevel(
    const char* name,
    int prevUnitId,
    int16_t* terrainGroups,
    int terrainCount,
    int16_t* intros,
    int introCount,
    bool isStart)
{
    STREAM_FindUnitInfo(name);

    ComponentLoadData* loadData = AllocComponentLoadData();
    loadData->parentUnitID = prevUnitId;
    std::memcpy(loadData->terrainGroups, terrainGroups, 0x80);
    loadData->terrainCount = terrainCount;
    std::memcpy(loadData->intros, intros, 0x80);
    loadData->introCount = introCount;
    loadData->isDisconnected = 1;
    loadData->isStart = isStart ? 1 : 0;

    StreamUnit* unit = STREAM_GetStreamUnitWithName(name);
    if (unit != nullptr) {
        if (unit->used == 2 && (unit->unitFlags & 1) != 0) {
            unit->unitFlags &= ~1;
            if (loadData->parentUnitID != 0) {
                Terrain* terrain = unit->level->terrain;
                for (int i = 0; i < terrain->numStreamUnitPortals; ++i) {
                    StreamUnitPortal& portal = terrain->streamUnitPortals[i];
                    Signal* sig = SIGNAL_FindSignalStream(unit->level, portal.MSignalID);
                    const int8_t sflags = static_cast<int8_t>(*reinterpret_cast<const uint8_t*>(sig));
                    if (sflags < 0 || std::strcmp(portal.tolevelname, "comp_entry1") != 0) {
                        continue;
                    }
                    if ((sflags & 0x40) != 0 ||
                        std::strcmp(portal.tolevelname, "comp_exit1") != 0) {
                        continue;
                    }

                    if (ConnectComponentAndParentPortals(
                            portal,
                            loadData->parentUnitID,
                            name,
                            unit->level->streamUnitID)) {
                        reinterpret_cast<uint8_t*>(sig)[1] |= 0x01u;
                        STREAM_ConnectComponentLevel(const_cast<char*>(name), &portal, false);
                    }

                    UnhideLoadedIntros(unit, loadData);

                    STREAM_LoadLevelObjects(unit);
                    FreeComponentLoadData(loadData);
                    return nullptr;
                }
            }
            FreeComponentLoadData(loadData);
        }
        return nullptr;
    }

    return QueueComponentStreamLoad(name, loadData);
}
