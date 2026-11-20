#ifndef GAME_OBJECTS_ZIPLINE_H
#define GAME_OBJECTS_ZIPLINE_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Physics/Rope.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct GameTracker;
struct Message;

using ObjStateHandler = Message* (*)(Instance*, Message*);

// Size: 0x08 bytes (TI: 0x653c)
struct ObjProp {
    /* 0x000 */ uint16_t version;
    /* 0x002 */ uint16_t family;
    /* 0x004 */ uint16_t id;
    /* 0x006 */ uint16_t type;
};
static_assert(sizeof(ObjProp) == 0x08, "ObjProp size mismatch");

// Size: 0x54 bytes (TI: 0x69a8)
struct ObjState {
    /* 0x000 */ uint32_t mode;
    /* 0x004 */ ObjStateHandler handler;
    /* 0x008 */ float fadeTimer;
    /* 0x00c */ uint8_t latentFXList[0x40];
    /* 0x04c */ float fRADAnalyzeTimer;
    /* 0x050 */ int eRADDisplayMode;
};
static_assert(sizeof(ObjState) == 0x54, "ObjState size mismatch");

// Size: 0x0c bytes (TI: 0x697b)
// Retail ZIPLINE_Init writes 16-bit -1 at +0x08 and +0x0a; QueryLastHitAtom/HPrim return short.
struct _WasHitData {
    /* 0x000 */ uint32_t lastHitTime;
    /* 0x004 */ int lastHitType;
    /* 0x008 */ int16_t iLastHitAtom;
    /* 0x00a */ int16_t iLastHitHPrim;
};
static_assert(sizeof(_WasHitData) == 0x0c, "_WasHitData size mismatch");

// Size: 0x1c bytes (TI: 0x9175)
struct ZipLineProp {
    /* 0x000 */ ObjProp prop;
    /* 0x008 */ RopeRenderParameters renderParams;
};
static_assert(sizeof(ZipLineProp) == 0x1c, "ZipLineProp size mismatch");

// Size: 0x2c bytes (TI: 0x94b9)
struct ZipLineIntroData : public GenericIntroData {
    /* 0x018 */ RopeRenderParameters renderParams;
};
static_assert(sizeof(ZipLineIntroData) == 0x2c, "ZipLineIntroData size mismatch");

// Size: 0x80 bytes (TI: 0x8fd8)
struct alignas(16) ZipLineData {
    /* 0x000 */ ObjState state;
    /* 0x054 */ int flags;
    /* 0x058 */ _WasHitData wasHitData;
    /* 0x064 */ void* markup;
    /* 0x068 */ bool deflected;
    /* 0x069 */ uint8_t pad069[7];
    /* 0x070 */ cdc::Vector3 deflection;
};
static_assert(sizeof(ZipLineData) == 0x80, "ZipLineData size mismatch");
static_assert(offsetof(ZipLineData, wasHitData) == 0x58, "ZipLineData::wasHitData offset mismatch");
static_assert(offsetof(ZipLineData, markup) == 0x64, "ZipLineData::markup offset mismatch");
static_assert(offsetof(ZipLineData, deflection) == 0x70, "ZipLineData::deflection offset mismatch");

// 0x0054ea70 (PDB: 0x00550a70 / ?ZIPLINE_Init@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ZIPLINE_Init(Instance* instance, GameTracker* gameTracker);

// 0x0054eb10 (PDB: 0x00550b10 / ?ZIPLINE_Process@@YAXPAUInstance@@PAUGameTracker@@@Z)
void ZIPLINE_Process(Instance* instance, GameTracker* gameTracker);

// 0x0054eb30 (PDB: 0x00550b30 / ?ZIPLINE_Draw@@YAXPAUInstance@@@Z)
void ZIPLINE_Draw(Instance* instance);

// 0x0054ebb0 (PDB: 0x00550bb0 / ?ZIPLINE_Query@@YAIPAUInstance@@I@Z)
unsigned int ZIPLINE_Query(Instance* instance, unsigned int query);

// PDB: 0x0053f500 / ?ZIPLINE_ProcessIntroData@@YAXPAUInstance@@PAX@Z
void ZIPLINE_ProcessIntroData(Instance* instance, void* introData);

// PDB: 0x0055b5c0 / ?ZIPLINE_SetDeflection@@YAXPBUInstance@@ABVVector3@cdc@@@Z
void ZIPLINE_SetDeflection(const Instance* instance, const cdc::Vector3& deflection);

#endif // GAME_OBJECTS_ZIPLINE_H
