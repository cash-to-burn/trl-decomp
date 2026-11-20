#include "game/VehicleSection/TrackStream.h"

#include "game/Save/SaveDataWorkSpace.h"
#include "game/Stream/stream.h"
#include "game/instance.h"
#include "game/main.h"
#include "game/obtable.h"
#include "game/state.h"
#include <cctype>
#include <cstring>

struct StreamUnitPortal;

namespace cdc {
class Random {
public:
    // 0x005dbab0 (PDB: 0x005de5c0 / ?Next@Random@cdc@@AAEIXZ)
    unsigned int Next();
    static Random s_instance; // 0x00f18348
};
} // namespace cdc

namespace SceneLayer {
// 0x005c1c70 (PDB: 0x005c3f30 / ?SetStreamMode@SceneLayer@@SAX_N@Z)
extern void SetStreamMode(bool streamMode);
} // namespace SceneLayer

// External stream & instance helpers
using LoadAndInitFn = StreamUnit* (*)(char*, GameTracker*);
using LoadLevelFn = StreamUnit* (*)(char*, StreamUnitPortal*, bool);

extern LoadAndInitFn pfnLoadAndInit; // 0x00f17dc8
extern LoadLevelFn pfnLoadLevel;     // 0x00f17dcc
extern bool gSavedIntro;             // 0x010c5e44

// 0x005d2c40 (PDB: 0x005d5700 / ?STREAM_ComponentLoadAndInit@@YAPAUStreamUnit@@PADPAUGameTracker@@@Z)
extern StreamUnit* STREAM_ComponentLoadAndInit(char* name, GameTracker* tracker);
// 0x005d2bb0 (PDB: 0x005d5670 / ?STREAM_ConnectComponentLevel@@YAPAUStreamUnit@@PADPAUStreamUnitPortal@@_N@Z)
extern StreamUnit* STREAM_ConnectComponentLevel(char* name, StreamUnitPortal* portal, bool flag);
// 0x005d59c0 (PDB: 0x005d84e0 / ?STREAM_LevelLoadAndInit@@YAPAUStreamUnit@@PADPAUGameTracker@@@Z)
extern StreamUnit* STREAM_LevelLoadAndInit(char* name, GameTracker* tracker);
// 0x005d56f0 (PDB: 0x005d81e0 / ?STREAM_LoadLevel@@YAPAUStreamUnit@@PADPAUStreamUnitPortal@@_N@Z)
extern StreamUnit* STREAM_LoadLevelHook(char* name, StreamUnitPortal* portal, bool flag);
// 0x005d2e60 (PDB: 0x005d5920 / ?STREAM_LoadComponentLevel@@YAPAUStreamUnit@@PBDHPAFH1H_N@Z)
extern StreamUnit* STREAM_LoadComponentLevel(
    const char* name,
    int prevUnitId,
    int16_t* terrainGroups,
    int terrainCount,
    int16_t* intros,
    int introCount,
    bool isStart);
// 0x005d2a90 (PDB: 0x005d5550 / ?STREAM_LoadDisconnectedComponent@@YAPAUStreamUnit@@PBDHPAFH1H@Z)
extern StreamUnit* STREAM_LoadDisconnectedComponent(
    const char* name,
    int prevUnitId,
    int16_t* terrainGroups,
    int terrainCount,
    int16_t* intros,
    int introCount);
// 0x005d3d70 (PDB: 0x005d6830 / ?STREAM_FindUnitID@@YAHPBD@Z)
extern int STREAM_FindUnitID(const char* name);
// 0x005d3740 (PDB: 0x005d6200 / ?STREAM_SetInstancePosition@@YAXPAUInstance@@ABVVector3@cdc@@@Z)
extern void STREAM_SetInstancePosition(Instance* instance, const cdc::Vector3& pos);
// 0x00455f90 (PDB: 0x00457610 / ?INSTANCE_SetRotation@@YAXPAUInstance@@ABVEuler@cdc@@@Z)
extern void INSTANCE_SetRotation(Instance* instance, const cdc::Euler& rot);
// 0x00455180 (PDB: 0x004567c0 / ?INSTANCE_Post@@YAXPAUInstance@@HH@Z)
extern void INSTANCE_Post(Instance* instance, int message, int data);
// 0x00532ad0 (PDB: 0x00534780 / ?ObjectQuery@@YAIPAUInstance@@I@Z)
extern unsigned int ObjectQuery(Instance* instance, unsigned int query);

namespace {

// 0x01159280..0x0115931b
TrackStreamGlobalData s_trackData;

int StrCaseCmp(const char* a, const char* b)
{
    while (*a && *b) {
        const int ca = std::tolower(static_cast<unsigned char>(*a));
        const int cb = std::tolower(static_cast<unsigned char>(*b));
        if (ca != cb) {
            return ca - cb;
        }
        ++a;
        ++b;
    }
    return std::tolower(static_cast<unsigned char>(*a)) - std::tolower(static_cast<unsigned char>(*b));
}

void StrToLower(char* s)
{
    while (*s) {
        *s = static_cast<char>(std::tolower(static_cast<unsigned char>(*s)));
        ++s;
    }
}

} // namespace

// 0x005d5ba0 (PDB: 0x005d86c0 / ?GetBaseUnitName@TrackStream@@SAPBDXZ)
const char* TrackStream::GetBaseUnitName()
{
    return s_trackData.m_hubName;
}

// 0x005d5bb0 (PDB: 0x005d86d0 / ?IsCurrSequence@TrackStream@@SA_NPBD@Z)
bool TrackStream::IsCurrSequence(const char* name)
{
    if (!s_trackData.m_pTrackDefinition || s_trackData.m_pActiveSequence == kInvalidIndex || !name) {
        return false;
    }
    const char* seqName = s_trackData.m_pTrackDefinition->pSequences[s_trackData.m_pActiveSequence].name;
    return StrCaseCmp(seqName, name) == 0;
}

// 0x005d5bf0 (PDB: 0x005d8710 / ?IsNextComponent@TrackStream@@SA_NPBD@Z)
bool TrackStream::IsNextComponent(const char* name)
{
    if (s_trackData.m_pNextComponent == 0) {
        return false;
    }
    const char* compUnitName = *s_trackData.m_pTrackDefinition->pComponents[s_trackData.m_pNextComponent].unitName;
    return StrCaseCmp(name, compUnitName) == 0;
}

// 0x005d5c30 (PDB: 0x005d8750 / ?GetNextComponentIndex@TrackStream@@CAHXZ)
int TrackStream::GetNextComponentIndex()
{
    int seqIdx = s_trackData.m_pCurrSequence;
    TrackDefinition* def = s_trackData.m_pTrackDefinition;
    const int origSeq = seqIdx;
    int unitIdx = s_trackData.m_iCurrSequenceUnitIndex;

    if (unitIdx >= def->pSequences[seqIdx].iNumComponents) {
        const int prevSeq = s_trackData.m_pPrevSequence;
        s_trackData.m_pPrevSequence = seqIdx;
        def->pSequences[seqIdx].pPrev = prevSeq;

        seqIdx = def->pSequences[seqIdx].pNext;
        unitIdx = 0;
        s_trackData.m_pCurrSequence = seqIdx;
        s_trackData.m_iCurrSequenceUnitIndex = 0;
    }

    if (seqIdx == kInvalidIndex) {
        if (origSeq == def->iSequenceCount - 1) {
            seqIdx = 0;
        } else {
            seqIdx = origSeq + 1;
        }
        s_trackData.m_pCurrSequence = seqIdx;
    }

    const int compIdx = def->pSequences[seqIdx].pComponents[unitIdx];
    def->pComponents[compIdx].pParentSequence = seqIdx;
    return def->pSequences[s_trackData.m_pCurrSequence].pComponents[s_trackData.m_iCurrSequenceUnitIndex];
}

// 0x005d5ce0 (PDB: 0x005d8800 / ?GetActiveUnitId@TrackStream@@SAFXZ)
short TrackStream::GetActiveUnitId()
{
    return s_trackData.m_iCurrUnitId;
}

// 0x005d5cf0 (PDB: 0x005d8810 / ?GetPreviousUnitId@TrackStream@@SAFXZ)
short TrackStream::GetPreviousUnitId()
{
    return s_trackData.m_iPrevUnitId;
}

// 0x005d5d00 (PDB: 0x005d8820 / ?IsPreviousUnit@TrackStream@@SA_NF@Z)
bool TrackStream::IsPreviousUnit(short unitId)
{
    return s_trackData.m_iPrevUnitId == unitId;
}

// 0x005d5d20 (PDB: 0x005d8840 / ?Query@TrackStream@@SAIPAUInstance@@I@Z)
unsigned int TrackStream::Query(Instance* instance, unsigned int query)
{
    switch (query) {
    case 0x01:
        return 0x80000000u;
    case 0x17: {
        evControlSaveDataData* storage = gSaveDataWorkSpace.GetStorage(sizeof(TrackStreamSaveData));
        TrackStreamSaveData* saveData = static_cast<TrackStreamSaveData*>(storage->data);

        saveData->m_pCurrSequence = static_cast<int16_t>(s_trackData.m_pCurrSequence);
        saveData->m_iCurrSequenceUnitIndex = static_cast<int16_t>(s_trackData.m_iCurrSequenceUnitIndex);
        saveData->m_pActiveSequence = static_cast<int16_t>(s_trackData.m_pActiveSequence);
        saveData->m_pPrevSequence = static_cast<int16_t>(s_trackData.m_pPrevSequence);
        saveData->m_pOveriddenSequence = static_cast<int16_t>(s_trackData.m_pOveriddenSequence);
        saveData->m_pReloadSequence = static_cast<int16_t>(s_trackData.m_pReloadSequence);
        saveData->m_iPrevUnitId = s_trackData.m_iPrevUnitId;
        saveData->m_iCurrUnitId = s_trackData.m_iCurrUnitId;
        saveData->m_bSequenceOveridden = s_trackData.m_bSequenceOveridden;
        saveData->m_bReload = s_trackData.m_bReload;
        saveData->m_pPrevComponent = static_cast<int16_t>(s_trackData.m_pPrevComponent);
        saveData->m_pCurrComponent = static_cast<int16_t>(s_trackData.m_pCurrComponent);
        saveData->m_pNextComponent = static_cast<int16_t>(s_trackData.m_pNextComponent);
        saveData->m_pLoadComponent = static_cast<int16_t>(s_trackData.m_pLoadComponent);

        for (uint32_t i = 0; i < s_trackData.m_componentQueue.size(); ++i) {
            saveData->componentQueue[i] = s_trackData.m_componentQueue[i];
        }
        saveData->componentQueueSize = static_cast<int16_t>(s_trackData.m_componentQueue.size());
        saveData->iComponentQueueIndex = static_cast<int16_t>(s_trackData.m_iComponentQueueIndex);

        return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(storage));
    }
    case 0x52:
        return 1u;
    default:
        return ObjectQuery(instance, query);
    }
}

// 0x005d5e40 (PDB: 0x005d8960 / ?GetTerrainGroups@TrackStream@@SAXHAAV?$FixedArray@F$0EA@@cdc@@@Z)
void TrackStream::GetTerrainGroups(int compIndex, cdc::FixedArray<int16_t, 64>& outGroups)
{
    if (compIndex == kInvalidIndex) {
        return;
    }

    const TerrainGroupDefinition& tdef = s_trackData.m_pTrackDefinition->pComponents[compIndex].terrainDefinitions;
    if (tdef.pFixedTerrainGroup) {
        for (uint32_t i = 0; i < tdef.pFixedTerrainGroup->iCount; ++i) {
            outGroups.push_back(static_cast<int16_t>(tdef.pFixedTerrainGroup->pTerrainGroups[i]));
        }
    }

    if (tdef.iRandomTerrainGroupCount != 0) {
        const uint32_t pick = cdc::Random::s_instance.Next() % tdef.iRandomTerrainGroupCount;
        TerrainGroupGroup* randGroup = tdef.pRandomTerrainGroups[pick];
        if (randGroup) {
            for (uint32_t i = 0; i < randGroup->iCount; ++i) {
                outGroups.push_back(static_cast<int16_t>(randGroup->pTerrainGroups[i]));
            }
        }
    }
}

// 0x005d5ef0 (PDB: 0x005d8a10 / ?GetIntros@TrackStream@@SAXHAAV?$FixedArray@F$0EA@@cdc@@@Z)
void TrackStream::GetIntros(int compIndex, cdc::FixedArray<int16_t, 64>& outIntros)
{
    if (compIndex == kInvalidIndex) {
        return;
    }

    const IntroGroupDefinition& idef = s_trackData.m_pTrackDefinition->pComponents[compIndex].objectDefinitions;
    if (idef.pFixedIntroGroup) {
        for (uint32_t i = 0; i < idef.pFixedIntroGroup->iCount; ++i) {
            outIntros.push_back(static_cast<int16_t>(idef.pFixedIntroGroup->pIntroGroups[i]));
        }
    }

    if (idef.iRandomIntroGroupCount != 0) {
        const uint32_t pick = cdc::Random::s_instance.Next() % idef.iRandomIntroGroupCount;
        if (idef.iRandomIntroGroupCount != 0) {
            IntroGroup* randGroup = idef.pRandomIntroGroup[pick];
            if (randGroup) {
                for (uint32_t i = 0; i < randGroup->iCount; ++i) {
                    outIntros.push_back(static_cast<int16_t>(randGroup->pIntroGroups[i]));
                }
            }
        }
    }
}

// 0x005d5fa0 (PDB: 0x005d8ac0 / ?SetNextSequence@TrackStream@@SAXPBD@Z)
void TrackStream::SetNextSequence(const char* name)
{
    if (!s_trackData.m_pTrackDefinition || !name) {
        return;
    }

    // Cancel any currently loading units flagged persistent (bit 0)
    for (int i = 0; i < MAX_STREAM_UNITS; ++i) {
        if (StreamUnitList[i].used == 1 && (StreamUnitList[i].unitFlags & 1) != 0) {
            StreamUnitList[i].unitFlags &= ~1;
            STREAM_DumpUnit(&StreamUnitList[i], 0);
            --s_trackData.m_iComponentQueueLoadIndex;
            s_trackData.m_componentQueue.pop_back();
            s_trackData.m_iLastRequestedComponent = s_trackData.m_componentQueue[s_trackData.m_iComponentQueueLoadIndex - 1];
        }
    }

    // Clear persistent flag on loaded non-hub units
    for (int i = 0; i < MAX_STREAM_UNITS; ++i) {
        if (StreamUnitList[i].used == 2 &&
            StrCaseCmp(StreamUnitList[i].baseAreaName, s_trackData.m_hubName) != 0 &&
            (StreamUnitList[i].unitFlags & 1) != 0) {
            StreamUnitList[i].unitFlags &= ~1;
            --s_trackData.m_iComponentQueueLoadIndex;
            s_trackData.m_componentQueue.pop_back();
            s_trackData.m_iLastRequestedComponent = s_trackData.m_componentQueue[s_trackData.m_iComponentQueueLoadIndex - 1];
        }
    }

    TrackDefinition* def = s_trackData.m_pTrackDefinition;
    for (int i = 0; i < def->iSequenceCount; ++i) {
        if (StrCaseCmp(name, def->pSequences[i].name) == 0) {
            def->pSequences[s_trackData.m_pCurrSequence].pPrev = s_trackData.m_pPrevSequence;
            s_trackData.m_pPrevSequence = s_trackData.m_pCurrSequence;
            s_trackData.m_pCurrSequence = i;
            s_trackData.m_iCurrSequenceUnitIndex = 0;
            s_trackData.m_pOveriddenSequence = i;
            s_trackData.m_bSequenceOveridden = true;

            const int16_t firstComp = static_cast<int16_t>(def->pSequences[i].pComponents[0]);
            s_trackData.m_componentQueue.push_back(firstComp);
            return;
        }
    }
}

// 0x005d6150 (PDB: 0x005d8c70 / ?LoadComponentLevel@TrackStream@@SAPAUComponent@@PAUInstance@@@Z)
Component* TrackStream::LoadComponentLevel(Instance* instance)
{
    (void)instance;
    s_trackData.m_pCurrComponent = s_trackData.m_pNextComponent;
    const int nextComp = GetNextComponentIndex();
    s_trackData.m_componentQueue.push_back(static_cast<int16_t>(nextComp));
    s_trackData.m_pNextComponent = nextComp;
    ++s_trackData.m_iCurrSequenceUnitIndex;
    return &s_trackData.m_pTrackDefinition->pComponents[nextComp];
}

// 0x005d61a0 (PDB: 0x005d8cc0 / ?LoadDisconnectedComponent@TrackStream@@SAPAUComponent@@PAUInstance@@@Z)
Component* TrackStream::LoadDisconnectedComponent(Instance* instance)
{
    (void)instance;
    int seqIdx = s_trackData.m_pCurrSequence;
    int unitIdx = s_trackData.m_iCurrSequenceUnitIndex;
    TrackDefinition* def = s_trackData.m_pTrackDefinition;

    if (unitIdx >= def->pSequences[seqIdx].iNumComponents) {
        seqIdx = def->pSequences[seqIdx].pNext;
        unitIdx = 0;
    }

    const int compIdx = def->pSequences[seqIdx].pComponents[unitIdx];
    const char* unitName = *def->pComponents[compIdx].unitName;
    StreamUnit* existing = STREAM_GetStreamUnitWithName(unitName);
    if (!existing || (existing->used != 1 && existing->used != 2)) {
        s_trackData.m_componentQueue.push_back(static_cast<int16_t>(compIdx));
    }

    return &s_trackData.m_pTrackDefinition->pComponents[compIdx];
}

// 0x005d6280 (PDB: 0x005d8da0 / ?LoadQueue@TrackStream@@SAXXZ)
void TrackStream::LoadQueue()
{
    if (s_trackData.m_componentQueue.size() > 12) {
        s_trackData.m_componentQueue.erase(
            s_trackData.m_componentQueue.begin(),
            s_trackData.m_componentQueue.begin() + 8);
        s_trackData.m_iComponentQueueIndex -= 8;
        s_trackData.m_iComponentQueueLoadIndex -= 8;
    }

    int loadIdx = s_trackData.m_iComponentQueueLoadIndex;
    const int queueSize = static_cast<int>(s_trackData.m_componentQueue.size());
    while (loadIdx < queueSize) {
        const int compIdx = s_trackData.m_componentQueue[loadIdx];

        cdc::FixedArray<int16_t, 64> intros;
        cdc::FixedArray<int16_t, 64> terrainGroups;
        GetIntros(compIdx, intros);
        GetTerrainGroups(compIdx, terrainGroups);

        const char* unitName = *s_trackData.m_pTrackDefinition->pComponents[compIdx].unitName;
        int prevUnitId = 0;
        if (s_trackData.m_iLastRequestedComponent != kInvalidIndex) {
            const char* prevName = *s_trackData.m_pTrackDefinition->pComponents[s_trackData.m_iLastRequestedComponent].unitName;
            prevUnitId = STREAM_FindUnitID(prevName);
        }

        if (loadIdx < s_trackData.m_iComponentQueueIndex + 2) {
            const bool isStart = (StrCaseCmp(unitName, s_trackData.m_startUnitName) == 0);
            STREAM_LoadComponentLevel(
                unitName,
                prevUnitId,
                terrainGroups.begin(),
                static_cast<int>(terrainGroups.size()),
                intros.begin(),
                static_cast<int>(intros.size()),
                isStart);
        } else {
            StreamUnit* unit = STREAM_LoadDisconnectedComponent(
                unitName,
                prevUnitId,
                terrainGroups.begin(),
                static_cast<int>(terrainGroups.size()),
                intros.begin(),
                static_cast<int>(intros.size()));
            unit->unitFlags |= 1;
        }

        s_trackData.m_iLastRequestedComponent = static_cast<int16_t>(compIdx);
        intros.clear();
        terrainGroups.clear();
        ++loadIdx;
    }

    s_trackData.m_iComponentQueueLoadIndex = loadIdx;
}

// 0x005d6450 (PDB: 0x005d8f70 / ?Init@TrackStream@@SAXPAUInstance@@PAUGameTracker@@@Z)
void TrackStream::Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;

    if (instance->iflags & 0x20000) {
        pfnLoadAndInit = &STREAM_LevelLoadAndInit;
        pfnLoadLevel = &STREAM_LoadLevelHook;
        s_trackData.m_bInitialised = false;
        SceneLayer::SetStreamMode(false);
        return;
    }

    instance->intro = nullptr;
    instance->offset = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    OBTABLE_GetInstanceProcessFunc(instance);

    TrackDefinition* def = static_cast<TrackDefinition*>(instance->object->data);
    s_trackData.m_pTrackDefinition = def;
    s_trackData.m_pCurrSequence = def->pStartSequence;
    s_trackData.m_pActiveSequence = def->pStartSequence;
    s_trackData.m_pOveriddenSequence = kInvalidIndex;
    s_trackData.m_pReloadSequence = kInvalidIndex;
    s_trackData.m_pPrevSequence = kInvalidIndex;
    s_trackData.m_pPrevComponent = kInvalidIndex;
    s_trackData.m_pCurrComponent = kInvalidIndex;
    s_trackData.m_pNextComponent = kInvalidIndex;
    s_trackData.m_pLoadComponent = kInvalidIndex;
    s_trackData.m_iLastRequestedComponent = kInvalidIndex;

    s_trackData.m_iCurrSequenceUnitIndex = 0;
    s_trackData.m_bSequenceOveridden = false;
    s_trackData.m_bInitialised = false;
    s_trackData.m_bReload = false;
    s_trackData.m_bStart = true;

    s_trackData.m_componentQueue.clear();
    s_trackData.m_iComponentQueueIndex = 0;
    s_trackData.m_iComponentQueueLoadIndex = 0;

    const int firstComp = def->pSequences[s_trackData.m_pCurrSequence].pComponents[0];
    s_trackData.m_pCurrComponent = firstComp;
    def->pComponents[firstComp].pParentSequence = s_trackData.m_pCurrSequence;

    s_trackData.m_iCurrentStreamUnitId = instance->currentStreamUnitID;
    StreamUnit* hubUnit = STREAM_GetStreamUnitWithID(instance->currentStreamUnitID);
    hubUnit->unitFlags |= 1;

    pfnLoadAndInit = &STREAM_ComponentLoadAndInit;
    pfnLoadLevel = &STREAM_ConnectComponentLevel;
    SceneLayer::SetStreamMode(true);

    s_trackData.m_pActiveSequence = def->pComponents[s_trackData.m_pCurrComponent].pParentSequence;

    if (!gSavedIntro) {
        Component* startComp = LoadComponentLevel(instance);
        std::strcpy(s_trackData.m_startUnitName, *startComp->unitName);
        StrToLower(s_trackData.m_startUnitName);

        LoadComponentLevel(instance);
        LoadDisconnectedComponent(instance);
        LoadQueue();
    }

    s_trackData.m_iCurrentStreamUnitId = 0;
    std::strcpy(s_trackData.m_hubName, s_trackData.m_pTrackDefinition->hubname);
    StrToLower(s_trackData.m_hubName);

    instance->iflags |= 0x10000;
}

// 0x005d6660 (PDB: 0x005d9180 / ?Process@TrackStream@@SAXPAUInstance@@PAUGameTracker@@@Z)
void TrackStream::Process(Instance* instance, GameTracker* gameTracker)
{
    if (!instance) {
        return;
    }

    if (!s_trackData.m_bInitialised) {
        StreamUnit* startUnit = STREAM_GetStreamUnitWithName(s_trackData.m_startUnitName);
        const int startUnitId = startUnit->StreamUnitID;
        Instance* playerInst = static_cast<Instance*>(g_gameTracker.playerInstance);
        INSTANCE_SetCurrentStreamUnitID(playerInst, startUnitId);

        const int checkpointObjId = OBTABLE_GetObjectID(const_cast<char*>("checkpoint"));
        Level* level = startUnit->level;
        for (int i = 0; i < level->numIntros; ++i) {
            Intro& intro = level->introList[i];
            if (static_cast<int>(static_cast<int16_t>(intro.objectID)) == checkpointObjId) {
                STREAM_SetInstancePosition(playerInst, intro.position);
                INSTANCE_SetRotation(playerInst, intro.rotation);
                break;
            }
        }

        const int vehicleObjId = s_trackData.m_pTrackDefinition->mVehicleObject;
        Instance* vehicleInst = nullptr;
        for (Instance* cur = gInstanceList.first; cur != nullptr; cur = cur->next) {
            if (cur->object->uniqueID == vehicleObjId) {
                vehicleInst = cur;
            }
        }

        if (!vehicleInst) {
            if (std::strncmp(s_trackData.m_startUnitName, "vehone", 6) == 0) {
                playerInst->rotation.z += 3.1415927410125732f;
            }
            Object* vehObj = OBTABLE_FindObject(vehicleObjId);
            vehicleInst = INSTANCE_BirthObjectNoParent(
                static_cast<unsigned int>(startUnitId),
                &playerInst->position,
                &playerInst->rotation,
                nullptr,
                vehObj,
                0,
                1);
        }

        INSTANCE_Post(vehicleInst, 0x4004b, 0);

        int initSpeed = 40;
        if (std::strcmp(s_trackData.m_startUnitName, "vehone17") == 0 ||
            std::strcmp(s_trackData.m_startUnitName, "vtrainstart1") == 0) {
            initSpeed = 75;
        }
        INSTANCE_Post(vehicleInst, 0x4004d, initSpeed);

        s_trackData.m_bInitialised = true;
    }

    Instance* playerInst = static_cast<Instance*>(gameTracker->playerInstance);
    const int16_t playerUnitId = playerInst->currentStreamUnitID;
    if (s_trackData.m_iCurrentStreamUnitId != playerUnitId) {
        int qIdx = s_trackData.m_iComponentQueueIndex;
        s_trackData.m_iCurrentStreamUnitId = playerUnitId;

        const int nextQueueComp = s_trackData.m_componentQueue[qIdx + 1];
        const char* nextUnitName = *s_trackData.m_pTrackDefinition->pComponents[nextQueueComp].unitName;
        const int nextUnitId = STREAM_FindUnitID(nextUnitName);

        if (nextUnitId == playerUnitId) {
            ++qIdx;
            if (!s_trackData.m_bBackwards) {
                s_trackData.m_pCurrComponent = s_trackData.m_pNextComponent;
                s_trackData.m_pNextComponent = GetNextComponentIndex();
                ++s_trackData.m_iCurrSequenceUnitIndex;
                s_trackData.m_pActiveSequence =
                    s_trackData.m_pTrackDefinition->pComponents[s_trackData.m_pCurrComponent].pParentSequence;
            }

            if (static_cast<int>(s_trackData.m_componentQueue.size()) > qIdx + 1) {
                const int lookaheadComp = s_trackData.m_componentQueue[qIdx + 1];
                cdc::FixedArray<int16_t, 64> intros;
                cdc::FixedArray<int16_t, 64> terrainGroups;
                GetIntros(lookaheadComp, intros);
                GetTerrainGroups(lookaheadComp, terrainGroups);

                const char* lookaheadName = *s_trackData.m_pTrackDefinition->pComponents[lookaheadComp].unitName;
                STREAM_LoadComponentLevel(
                    lookaheadName,
                    nextUnitId,
                    terrainGroups.begin(),
                    static_cast<int>(terrainGroups.size()),
                    intros.begin(),
                    static_cast<int>(intros.size()),
                    false);

                intros.clear();
                terrainGroups.clear();
            }

            if (!s_trackData.m_bBackwards) {
                LoadDisconnectedComponent(instance);
            }
            s_trackData.m_bBackwards = false;
        } else {
            s_trackData.m_bBackwards = false;
            if (qIdx > 0) {
                const int prevQueueComp = s_trackData.m_componentQueue[qIdx - 1];
                const char* prevUnitName = *s_trackData.m_pTrackDefinition->pComponents[prevQueueComp].unitName;
                if (STREAM_FindUnitID(prevUnitName) == playerUnitId) {
                    --qIdx;
                    s_trackData.m_bBackwards = true;
                }
            }
        }

        s_trackData.m_iComponentQueueIndex = qIdx;
    }

    instance->position = playerInst->position;
    s_trackData.m_iCurrUnitId = playerInst->currentStreamUnitID;
    LoadQueue();
}

// 0x005d69f0 (PDB: 0x005d9510 / ?Post@TrackStream@@SAXPAUInstance@@II@Z)
void TrackStream::Post(Instance* instance, unsigned int message, unsigned int data)
{
    (void)instance;
    if (message != 0x100007) {
        return;
    }

    const evControlSaveDataData* saveWrap = reinterpret_cast<const evControlSaveDataData*>(static_cast<uintptr_t>(data));
    const TrackStreamSaveData* saveData = static_cast<const TrackStreamSaveData*>(saveWrap->data);

    s_trackData.m_pCurrSequence = saveData->m_pCurrSequence;
    s_trackData.m_iCurrSequenceUnitIndex = saveData->m_iCurrSequenceUnitIndex;
    s_trackData.m_pActiveSequence = saveData->m_pActiveSequence;
    s_trackData.m_pPrevSequence = saveData->m_pPrevSequence;
    s_trackData.m_pOveriddenSequence = saveData->m_pOveriddenSequence;
    s_trackData.m_pReloadSequence = saveData->m_pReloadSequence;
    s_trackData.m_iPrevUnitId = saveData->m_iPrevUnitId;
    s_trackData.m_iCurrUnitId = saveData->m_iCurrUnitId;
    s_trackData.m_bSequenceOveridden = saveData->m_bSequenceOveridden;
    s_trackData.m_bReload = saveData->m_bReload;
    s_trackData.m_pPrevComponent = saveData->m_pPrevComponent;
    s_trackData.m_pCurrComponent = saveData->m_pCurrComponent;
    s_trackData.m_pNextComponent = saveData->m_pNextComponent;
    s_trackData.m_pLoadComponent = saveData->m_pLoadComponent;

    s_trackData.m_componentQueue.clear();
    for (int i = 0; i < saveData->componentQueueSize; ++i) {
        s_trackData.m_componentQueue.push_back(saveData->componentQueue[i]);
    }

    s_trackData.m_iLastRequestedComponent = kInvalidIndex;
    s_trackData.m_iComponentQueueIndex = saveData->iComponentQueueIndex;
    if (saveData->iComponentQueueIndex > 0) {
        s_trackData.m_iComponentQueueLoadIndex = saveData->iComponentQueueIndex - 1;
    } else {
        s_trackData.m_iComponentQueueLoadIndex = saveData->iComponentQueueIndex;
    }

    const int startComp = s_trackData.m_componentQueue[s_trackData.m_iComponentQueueIndex];
    std::strcpy(s_trackData.m_startUnitName, *s_trackData.m_pTrackDefinition->pComponents[startComp].unitName);
    StrToLower(s_trackData.m_startUnitName);

    LoadQueue();
}
