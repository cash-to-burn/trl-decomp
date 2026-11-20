#ifndef GAME_OBJECTS_WATERVOLUME_H
#define GAME_OBJECTS_WATERVOLUME_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Objects/ropeobj.h"
#include "game/Objects/zipline.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
class Geometry;
struct LayeredSound;

// Size: 0x1c bytes (TI: 0x784e)
struct WaterVolumeProp {
    /* 0x000 */ ObjProp prop;
    /* 0x008 */ float waterDepth;
    /* 0x00c */ int16_t waterInflow;
    /* 0x00e */ int16_t waterOutflow;
    /* 0x010 */ float waterSpeed;
    /* 0x014 */ LayeredSound* sound;
    /* 0x018 */ float flowRadius;
};
static_assert(sizeof(WaterVolumeProp) == 0x1c, "WaterVolumeProp size mismatch");

// Size: 0x34 bytes (TI: 0x94f1)
struct WaterVolumeIntroData : public GenericIntroData {
    /* 0x018 */ float waterDepth;
    /* 0x01c */ int16_t waterInflow;
    /* 0x01e */ int16_t waterOutflow;
    /* 0x020 */ float waterSpeed;
    /* 0x024 */ float flowRadius;
    /* 0x028 */ int16_t bobHeight;
    /* 0x02a */ int16_t bobFrequency;
    /* 0x02c */ float bobGridSize;
    /* 0x030 */ int16_t priority;
    /* 0x032 */ uint16_t waterFlags;
};
static_assert(sizeof(WaterVolumeIntroData) == 0x34, "WaterVolumeIntroData size mismatch");

// Size: 0x1c bytes (TI: 0x94ef)
struct _WaterVolumeSaveData {
    /* 0x000 */ _ObjSaveData state;
    /* 0x004 */ float depth;
    /* 0x008 */ float depthGoal;
    /* 0x00c */ float fillRate;
    /* 0x010 */ int16_t inflow;
    /* 0x012 */ int16_t outflow;
    /* 0x014 */ float speed;
    /* 0x018 */ float radius;
};
static_assert(sizeof(_WaterVolumeSaveData) == 0x1c, "_WaterVolumeSaveData size mismatch");

// Size: 0xd0 bytes (TI: 0x7b50)
struct alignas(16) WaterVolumeData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ float bottom;
    /* 0x058 */ float top;
    /* 0x05c */ float depth;
    /* 0x060 */ float depthGoal;
    /* 0x064 */ float fillRate;
    /* 0x068 */ int16_t inflow;
    /* 0x06a */ int16_t outflow;
    /* 0x06c */ float speed;
    /* 0x070 */ float radius;
    /* 0x074 */ float bobHeight;
    /* 0x078 */ float bobFrequency;
    /* 0x07c */ float bobGridSize;
    /* 0x080 */ unsigned int flags;
    /* 0x084 */ float density;
    /* 0x088 */ float linearViscosity;
    /* 0x08c */ float angularViscosity;
    /* 0x090 */ cdc::Vector3 inflowPos;
    /* 0x0a0 */ cdc::Vector3 outflowPos;
    /* 0x0b0 */ Geometry* geometry;
    /* 0x0b4 */ Instance* waterGraphic;
    /* 0x0b8 */ int16_t waterGraphicID;
    /* 0x0ba */ int16_t electrification;
    /* 0x0bc */ float electricDuration;
    /* 0x0c0 */ int16_t priority;
    /* 0x0c2 */ int16_t changed;
    /* 0x0c4 */ bool waterfall;
    /* 0x0c5 */ uint8_t pad0c5[3];
    /* 0x0c8 */ void* markupIndex;
    /* 0x0cc */ uint32_t pad0cc;
};
static_assert(sizeof(WaterVolumeData) == 0xd0, "WaterVolumeData size mismatch");
static_assert(offsetof(WaterVolumeData, bottom) == 0x54, "WaterVolumeData::bottom offset mismatch");
static_assert(offsetof(WaterVolumeData, inflowPos) == 0x90, "WaterVolumeData::inflowPos offset mismatch");
static_assert(offsetof(WaterVolumeData, outflowPos) == 0xa0, "WaterVolumeData::outflowPos offset mismatch");
static_assert(offsetof(WaterVolumeData, geometry) == 0xb0, "WaterVolumeData::geometry offset mismatch");
static_assert(offsetof(WaterVolumeData, markupIndex) == 0xc8, "WaterVolumeData::markupIndex offset mismatch");

// Size: 0x20 bytes (TI: 0x73f8)
struct alignas(16) WaterReport {
    /* 0x000 */ cdc::Vector position;
    /* 0x010 */ float speed;
    /* 0x014 */ BaseInstance* instance;
    /* 0x018 */ uint32_t pad018[2];
};
static_assert(sizeof(WaterReport) == 0x20, "WaterReport size mismatch");

// 0x0054a530 (PDB: 0x0054c530 / ?WATERVOLUME_Query@@YAIPAUInstance@@I@Z)
unsigned int WATERVOLUME_Query(Instance* instance, unsigned int query);

// 0x0054a6f0 (PDB: 0x0054c6f0 / ?WATERVOLUME_ProcessIntroData@@YAXPAUInstance@@PAX@Z)
void WATERVOLUME_ProcessIntroData(Instance* instance, void* data);

// 0x0054a810 (PDB: 0x0054c810 / ?WATERVOLUME_GetCurrentAtPosition@@YA?AVVector3@cdc@@PAUInstance@@ABV12@@Z)
cdc::Vector3 WATERVOLUME_GetCurrentAtPosition(Instance* instance, const cdc::Vector3& pos);

// 0x0054ad20 (PDB: 0x0054cd20 / ?WATERVOLUME_GetBobAtPosition@@YAMPAUInstance@@ABVVector3@cdc@@@Z)
float WATERVOLUME_GetBobAtPosition(Instance* instance, const cdc::Vector3& pos);

// 0x0054b9d0 (PDB: 0x0054d9d0 / ?WATERVOLUME_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WATERVOLUME_Init(Instance* instance, GameTracker* gameTracker);

// 0x0054bb10 (PDB: 0x0054db10 / ?WATERVOLUME_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void WATERVOLUME_Process(Instance* instance, GameTracker* gameTracker);

#endif // GAME_OBJECTS_WATERVOLUME_H
