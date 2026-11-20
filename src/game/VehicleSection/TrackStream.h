#ifndef GAME_VEHICLESECTION_TRACKSTREAM_H
#define GAME_VEHICLESECTION_TRACKSTREAM_H

#include "cdc/cdcSys/Array.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Instance;

// Size: 0x08 bytes (TI: 0x6ca5)
struct TerrainGroupGroup {
    /* 0x00 */ uint32_t iCount;
    /* 0x04 */ int* pTerrainGroups;
};
static_assert(sizeof(TerrainGroupGroup) == 0x08, "TerrainGroupGroup size mismatch");

// Size: 0x10 bytes (TI: 0x6ca0)
struct TerrainGroupDefinition {
    /* 0x00 */ TerrainGroupGroup* pFixedTerrainGroup;
    /* 0x04 */ TerrainGroupGroup** pRandomTerrainGroups;
    /* 0x08 */ uint32_t iRandomTerrainGroupCount;
    /* 0x0c */ TerrainGroupGroup** pTerrainGroupList;
};
static_assert(sizeof(TerrainGroupDefinition) == 0x10, "TerrainGroupDefinition size mismatch");

// Size: 0x08 bytes (TI: 0x6d16)
struct IntroGroup {
    /* 0x00 */ uint32_t iCount;
    /* 0x04 */ int* pIntroGroups;
};
static_assert(sizeof(IntroGroup) == 0x08, "IntroGroup size mismatch");

// Size: 0x10 bytes (TI: 0x6c74)
struct IntroGroupDefinition {
    /* 0x00 */ IntroGroup* pFixedIntroGroup;
    /* 0x04 */ IntroGroup** pRandomIntroGroup;
    /* 0x08 */ uint32_t iRandomIntroGroupCount;
    /* 0x0c */ IntroGroup** pIntroGroupList;
};
static_assert(sizeof(IntroGroupDefinition) == 0x10, "IntroGroupDefinition size mismatch");

// Size: 0x28 bytes (TI: 0x6c95)
struct Component {
    /* 0x00 */ const char** unitName;
    /* 0x04 */ TerrainGroupDefinition terrainDefinitions;
    /* 0x14 */ IntroGroupDefinition objectDefinitions;
    /* 0x24 */ int pParentSequence;
};
static_assert(sizeof(Component) == 0x28, "Component size mismatch");

// Size: 0x14 bytes (TI: 0x6c76)
struct Sequence {
    /* 0x00 */ const char* name;
    /* 0x04 */ int pNext;
    /* 0x08 */ int pPrev;
    /* 0x0c */ int iNumComponents;
    /* 0x10 */ int* pComponents;
};
static_assert(sizeof(Sequence) == 0x14, "Sequence size mismatch");

// Size: 0x1c bytes (TI: 0x6ca3)
struct TrackDefinition {
    /* 0x00 */ const char* hubname;
    /* 0x04 */ uint16_t mVehicleObject;
    /* 0x06 */ uint16_t pad06;
    /* 0x08 */ int pStartSequence;
    /* 0x0c */ Sequence* pSequences;
    /* 0x10 */ int iSequenceCount;
    /* 0x14 */ Component* pComponents;
    /* 0x18 */ int iComponentCount;
};
static_assert(sizeof(TrackDefinition) == 0x1c, "TrackDefinition size mismatch");

// Size: 0x9c bytes (TI: 0x6c64)
struct TrackStreamGlobalData {
    /* 0x00 */ TrackDefinition* m_pTrackDefinition;
    /* 0x04 */ char m_hubName[20];
    /* 0x18 */ int m_pCurrSequence;
    /* 0x1c */ int m_iCurrSequenceUnitIndex;
    /* 0x20 */ int m_pActiveSequence;
    /* 0x24 */ int m_pPrevSequence;
    /* 0x28 */ int m_pOveriddenSequence;
    /* 0x2c */ int m_pReloadSequence;
    /* 0x30 */ int16_t m_iPrevUnitId;
    /* 0x32 */ int16_t m_iCurrUnitId;
    /* 0x34 */ bool m_bSequenceOveridden;
    /* 0x35 */ bool m_bInitialised;
    /* 0x36 */ bool m_bStart;
    /* 0x37 */ bool m_bReload;
    /* 0x38 */ bool m_bBackwards;
    /* 0x39 */ uint8_t pad39[3];
    /* 0x3c */ int m_pPrevComponent;
    /* 0x40 */ int m_pCurrComponent;
    /* 0x44 */ int m_pNextComponent;
    /* 0x48 */ int m_pLoadComponent;
    /* 0x4c */ int16_t m_iCurrentStreamUnitId;
    /* 0x4e */ int16_t m_iLastRequestedComponent;
    /* 0x50 */ char m_startUnitName[32];
    /* 0x70 */ cdc::FixedArray<int16_t, 16> m_componentQueue;
    /* 0x94 */ int m_iComponentQueueIndex;
    /* 0x98 */ int m_iComponentQueueLoadIndex;
};
static_assert(sizeof(TrackStreamGlobalData) == 0x9c, "TrackStreamGlobalData size mismatch");

// Size: 0x3e bytes (TI: 0x6c9b)
struct TrackStreamSaveData {
    /* 0x00 */ int16_t m_pCurrSequence;
    /* 0x02 */ int16_t m_iCurrSequenceUnitIndex;
    /* 0x04 */ int16_t m_pActiveSequence;
    /* 0x06 */ int16_t m_pPrevSequence;
    /* 0x08 */ int16_t m_pOveriddenSequence;
    /* 0x0a */ int16_t m_pReloadSequence;
    /* 0x0c */ int16_t m_iPrevUnitId;
    /* 0x0e */ int16_t m_iCurrUnitId;
    /* 0x10 */ bool m_bSequenceOveridden;
    /* 0x11 */ bool m_bReload;
    /* 0x12 */ int16_t m_pPrevComponent;
    /* 0x14 */ int16_t m_pCurrComponent;
    /* 0x16 */ int16_t m_pNextComponent;
    /* 0x18 */ int16_t m_pLoadComponent;
    /* 0x1a */ int16_t iComponentQueueIndex;
    /* 0x1c */ int16_t componentQueue[16];
    /* 0x3c */ int16_t componentQueueSize;
};
static_assert(sizeof(TrackStreamSaveData) == 0x3e, "TrackStreamSaveData size mismatch");

// Size: 0x01 bytes (TI: 0x6c38)
class TrackStream {
public:
    enum {
        kInvalidIndex       = -1,
        kComponentFlushSize = 1,
        kUnitNameLength     = 20,
        kIDListSize         = 64,
    };

    // 0x005d5ba0 (PDB: 0x005d86c0 / ?GetBaseUnitName@TrackStream@@SAPBDXZ)
    static const char* GetBaseUnitName();

    // 0x005d5bb0 (PDB: 0x005d86d0 / ?IsCurrSequence@TrackStream@@SA_NPBD@Z)
    static bool IsCurrSequence(const char* name);

    // 0x005d5bf0 (PDB: 0x005d8710 / ?IsNextComponent@TrackStream@@SA_NPBD@Z)
    static bool IsNextComponent(const char* name);

    // 0x005d5ce0 (PDB: 0x005d8800 / ?GetActiveUnitId@TrackStream@@SAFXZ)
    static short GetActiveUnitId();

    // 0x005d5cf0 (PDB: 0x005d8810 / ?GetPreviousUnitId@TrackStream@@SAFXZ)
    static short GetPreviousUnitId();

    // 0x005d5d00 (PDB: 0x005d8820 / ?IsPreviousUnit@TrackStream@@SA_NF@Z)
    static bool IsPreviousUnit(short unitId);

    // 0x005d5d20 (PDB: 0x005d8840 / ?Query@TrackStream@@SAIPAUInstance@@I@Z)
    static unsigned int Query(Instance* instance, unsigned int query);

    // 0x005d5e40 (PDB: 0x005d8960 / ?GetTerrainGroups@TrackStream@@SAXHAAV?$FixedArray@F$0EA@@cdc@@@Z)
    static void GetTerrainGroups(int compIndex, cdc::FixedArray<int16_t, 64>& outGroups);

    // 0x005d5ef0 (PDB: 0x005d8a10 / ?GetIntros@TrackStream@@SAXHAAV?$FixedArray@F$0EA@@cdc@@@Z)
    static void GetIntros(int compIndex, cdc::FixedArray<int16_t, 64>& outIntros);

    // 0x005d5fa0 (PDB: 0x005d8ac0 / ?SetNextSequence@TrackStream@@SAXPBD@Z)
    static void SetNextSequence(const char* name);

    // 0x005d6150 (PDB: 0x005d8c70 / ?LoadComponentLevel@TrackStream@@SAPAUComponent@@PAUInstance@@@Z)
    static Component* LoadComponentLevel(Instance* instance);

    // 0x005d61a0 (PDB: 0x005d8cc0 / ?LoadDisconnectedComponent@TrackStream@@SAPAUComponent@@PAUInstance@@@Z)
    static Component* LoadDisconnectedComponent(Instance* instance);

    // 0x005d6280 (PDB: 0x005d8da0 / ?LoadQueue@TrackStream@@SAXXZ)
    static void LoadQueue();

    // 0x005d6450 (PDB: 0x005d8f70 / ?Init@TrackStream@@SAXPAUInstance@@PAUGameTracker@@@Z)
    static void Init(Instance* instance, GameTracker* gameTracker);

    // 0x005d6660 (PDB: 0x005d9180 / ?Process@TrackStream@@SAXPAUInstance@@PAUGameTracker@@@Z)
    static void Process(Instance* instance, GameTracker* gameTracker);

    // 0x005d69f0 (PDB: 0x005d9510 / ?Post@TrackStream@@SAXPAUInstance@@II@Z)
    static void Post(Instance* instance, unsigned int message, unsigned int data);

private:
    // 0x005d5c30 (PDB: 0x005d8750 / ?GetNextComponentIndex@TrackStream@@CAHXZ)
    static int GetNextComponentIndex();
};

#endif // GAME_VEHICLESECTION_TRACKSTREAM_H
