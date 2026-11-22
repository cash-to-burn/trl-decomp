#ifndef GAME_STREAM_COMPONENTSTREAM_H
#define GAME_STREAM_COMPONENTSTREAM_H

#include <cstdint>

struct GameTracker;
struct ResolveObject;
struct StreamUnit;
struct StreamUnitPortal;

// Payload passed through Resolve::Load for component level streaming.
// Original: game/Stream/ComponentStream.cpp (inferred size: 0x114)
struct ComponentLoadData {
    /* 0x000 */ int parentUnitID;
    /* 0x004 */ int targetUnitID;
    /* 0x008 */ uint8_t isDisconnected;
    /* 0x009 */ uint8_t isStart;
    /* 0x00a */ int16_t terrainGroups[64];
    /* 0x08a */ uint8_t pad08a[2];
    /* 0x08c */ int terrainCount;
    /* 0x090 */ int16_t intros[64];
    /* 0x110 */ int introCount;
};
static_assert(sizeof(ComponentLoadData) == 0x114, "ComponentLoadData size mismatch");

// 0x005d2610 (PDB: 0x005d50d0 / ?STREAM_LoadComponentLevelReturn@@YAXPAX00PAVResolveObject@@@Z)
void STREAM_LoadComponentLevelReturn(void* loadedData, void* data1, void* data2, ResolveObject* resolveObj);

// 0x005d2a90 (PDB: 0x005d5550 / ?STREAM_LoadDisconnectedComponent@@YAPAUStreamUnit@@PBDHPAFH1H@Z)
StreamUnit* STREAM_LoadDisconnectedComponent(
    const char* name,
    int prevUnitId,
    int16_t* terrainGroups,
    int terrainCount,
    int16_t* intros,
    int introCount);

// 0x005d2bb0 (PDB: 0x005d5670 / ?STREAM_ConnectComponentLevel@@YAPAUStreamUnit@@PADPAUStreamUnitPortal@@_N@Z)
StreamUnit* STREAM_ConnectComponentLevel(char* name, StreamUnitPortal* portal, bool flag);

// 0x005d2c40 (PDB: 0x005d5700 / ?STREAM_ComponentLoadAndInit@@YAPAUStreamUnit@@PADPAUGameTracker@@@Z)
StreamUnit* STREAM_ComponentLoadAndInit(char* name, GameTracker* tracker);

// 0x005d2e60 (PDB: 0x005d5920 / ?STREAM_LoadComponentLevel@@YAPAUStreamUnit@@PBDHPAFH1H_N@Z)
StreamUnit* STREAM_LoadComponentLevel(
    const char* name,
    int prevUnitId,
    int16_t* terrainGroups,
    int terrainCount,
    int16_t* intros,
    int introCount,
    bool isStart);

#endif // GAME_STREAM_COMPONENTSTREAM_H
