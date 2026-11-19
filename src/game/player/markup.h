#ifndef GAME_PLAYER_MARKUP_H
#define GAME_PLAYER_MARKUP_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/instance.h"
#include <cstdint>

struct PolyLine;
struct SAPBox;

// Size: 0x30 bytes (TI: 0x5a9d)
struct MarkUp {
    /* 0x000 */ int32_t OverrideMovementCamera;
    /* 0x004 */ int32_t DTPCameraDataID;
    /* 0x008 */ int32_t DTPMarkupDataID;
    /* 0x00c */ uint32_t flags;
    /* 0x010 */ int16_t introID;
    /* 0x012 */ int16_t markupID;
    /* 0x014 */ float pos[3];
    /* 0x020 */ uint8_t bbox[12];
    /* 0x02c */ PolyLine* polyLine;
};

// Size: 0x40 bytes (TI: 0x6880)
struct alignas(16) MarkUpBox {
    /* 0x000 */ NodeType node;
    /* 0x008 */ SAPBox* sapbox;
    /* 0x00c */ BaseInstance* instance;
    /* 0x010 */ cdc::Vector3 velocity;
    /* 0x020 */ MarkUp* markup;
    /* 0x024 */ uint32_t flags;
    /* 0x028 */ float attach_delay;
    /* 0x02c */ float attach_frames;
    /* 0x030 */ uint32_t debugColor;
    /* 0x034 */ int nSegments;
    /* 0x038 */ void* associateRef;
    /* 0x03c */ uint32_t pad03c;
};

// Size: 0x0c bytes (TI: 0x8e40)
struct MarkupDTPCam {
    /* 0x000 */ int32_t DTPCameraDataID;
    /* 0x004 */ uint16_t startSegIdx;
    /* 0x006 */ uint16_t endSegIdx;
    /* 0x008 */ int8_t startSegOffset;
    /* 0x009 */ int8_t endSegOffset;
    /* 0x00a */ uint16_t flags;
};

// Size: 0x10 bytes (TI: 0x8c76)
struct PlayerMarkupCamInfo {
    /* 0x000 */ MarkUpBox* mub;
    /* 0x004 */ MarkupDTPCam* mkpCam;
    /* 0x008 */ int DTPCameraDataID;
    /* 0x00c */ int OverrideMovementCamera;
};

static_assert(sizeof(MarkUp) == 0x30, "MarkUp size mismatch");
static_assert(sizeof(MarkUpBox) == 0x40, "MarkUpBox size mismatch");
static_assert(sizeof(MarkupDTPCam) == 0x0c, "MarkupDTPCam size mismatch");
static_assert(sizeof(PlayerMarkupCamInfo) == 0x10, "PlayerMarkupCamInfo size mismatch");

// PDB: MUD_FLAGS (TI: 0x62fd)
enum MUD_FLAGS : int32_t {
    MUD_FLAG_NONE            = 0,
    MUD_FLAG_POLYLINE        = 1 << 0,
    MUD_FLAG_INSTANCE        = 1 << 1,
    MUD_FLAG_WRAPS           = 1 << 2,
    MUD_FLAG_ROPE            = 1 << 19, // 0x00080000
    MUD_FLAG_WATER           = 1 << 20, // 0x00100000
    MUD_FLAG_CLOSEJUMPTARGET = 1 << 21, // 0x00200000
    MUD_FLAG_LADDER          = 1 << 22, // 0x00400000
    MUD_FLAG_RAILSLIDE       = 1 << 23, // 0x00800000
    MUD_FLAG_ZIPLINE         = 1 << 24, // 0x01000000
    MUD_FLAG_HORIZPOLE       = 1 << 25, // 0x02000000
    MUD_FLAG_VERTPOLE        = 1 << 26, // 0x04000000
    MUD_FLAG_WALLVERTPOLE    = 1 << 27, // 0x08000000
    MUD_FLAG_ENEMYDROPDOWN   = 1 << 28, // 0x10000000
    MUD_FLAG_JUMPLANDING     = 1 << 29, // 0x20000000
    MUD_FLAG_LEDGEGRAB       = 1 << 30, // 0x40000000
    MUD_FLAG_DISABLED        = static_cast<int32_t>(0x80000000u),
    MUD_FLAG_ALL_TYPES       = static_cast<int32_t>(0xfff80000u),
    MUD_FLAG_ALL             = -1,
};

// 0x005d7e70 (PDB: 0x005da9c0 / ?PLAYER_PolyLineGetSegmentDirection@@YA?AVVector3@cdc@@PAVMarkUpBox@@HM@Z)
cdc::Vector3 PLAYER_PolyLineGetSegmentDirection(MarkUpBox* markup, int seg, float zRot);

#endif // GAME_PLAYER_MARKUP_H
