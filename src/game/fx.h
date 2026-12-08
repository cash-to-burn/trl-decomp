#ifndef GAME_FX_H
#define GAME_FX_H

#include "cdc/runtime/cdcMath/Math.h"
#include "game/List.h"

#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct Instance;
struct Object;
struct Model;
struct AnimFxHeader;
struct IndexedFace;
struct Level;
struct Signal;
struct _FX_PRIM;
struct _FX_MATRIX;
struct _FXTracker;
struct _FXGeneralEffect;
struct _FXRibbon;
struct FXMiniParticle;
struct FXMiniParticleSystem;
struct FXMiniSystem;
struct _FXLightning;
struct FXParticleGen;
struct _FXBlastringEffect;
struct _FXCutplane;
struct _FXBurn;
struct _FXFlash;
struct _FXFlashLight;
struct FXGlowEffect;
struct _GenericFXObject;
struct _GenericFlashParams;
struct _GenericGlowParams;
struct _GenericLightningParams;
struct _GenericBlastringParams;
struct _GenericRibbonParams;
struct _GenericFadeParams;

struct FXVector3f {
    float x;
    float y;
    float z;
};

struct FXShortVec3 {
    int16_t x;
    int16_t y;
    int16_t z;
};
static_assert(sizeof(FXShortVec3) == 0x06, "FXShortVec3 size mismatch");

struct ObjectEffectData;

// PDB TI: 0x6f02 / size: 0x08 (8 bytes)
struct ObjectEffectData16 {
    uint16_t effectNumber;         // 0x00
    uint16_t modifierList[3];      // 0x02
};
static_assert(sizeof(ObjectEffectData16) == 0x08, "ObjectEffectData16 size mismatch");

// PDB TI: 0x6d7c / size: 0x20 (32 bytes)
struct FXStream {
    char name[32];                 // 0x00
};
static_assert(sizeof(FXStream) == 0x20, "FXStream size mismatch");

// PDB TI: 0x6d82 / size: 0x04 (4 bytes header + flexible array)
struct FXStreamList {
    int numStreams;                // 0x00
    FXStream streamNames[1];       // 0x04 (variable length in retail)
};

// PDB TI: 0x6efb / size: 0x34 (52 bytes)
struct _GenericFXObject {
    uint16_t ParticleFXCount;      // 0x00
    uint16_t ParticleFXOffset;     // 0x02
    uint16_t RibbonFXCount;        // 0x04
    uint16_t RibbonFXOffset;       // 0x06
    uint16_t GlowFXCount;          // 0x08
    uint16_t GlowFXOffset;         // 0x0a
    uint16_t LightningFXCount;     // 0x0c
    uint16_t LightningFXOffset;    // 0x0e
    uint16_t BlastFXCount;         // 0x10
    uint16_t BlastFXOffset;        // 0x12
    uint16_t FlashFXCount;         // 0x14
    uint16_t FlashFXOffset;        // 0x16
    uint16_t LightFXCount;         // 0x18
    uint16_t LightFXOffset;        // 0x1a
    uint16_t FadeFXCount;          // 0x1c
    uint16_t FadeFXOffset;         // 0x1e
    uint16_t CutplaneFXCount;      // 0x20
    uint16_t CutplaneFXOffset;     // 0x22
    uint16_t BurnFXCount;          // 0x24
    uint16_t BurnFXOffset;         // 0x26
    uint16_t TextureGroupFXCount;  // 0x28
    uint16_t TextureGroupFXOffset; // 0x2a
    FXStreamList* streamFXList;    // 0x2c
    int streamFXCount;             // 0x30
};
static_assert(sizeof(_GenericFXObject) == 0x34, "_GenericFXObject size mismatch");

// PDB TI: 0x9c6b / size: 0x18 (24 bytes)
struct _FX_PRIM_MIDVALUES {
    uint32_t colorList[2];         // 0x00
    float scaleSpeedList[2];       // 0x08
    int16_t colorFadeStepList[2];  // 0x10
    int8_t transparencyList[2];    // 0x14
    int8_t pad[2];                 // 0x16
};
static_assert(sizeof(_FX_PRIM_MIDVALUES) == 0x18, "_FX_PRIM_MIDVALUES size mismatch");

// PDB TI: 0xbe74 / size: 0x14 (20 bytes)
struct _WeatherPrim {
    int16_t x;                     // 0x00
    int16_t y;                     // 0x02
    int16_t z;                     // 0x04
    int16_t lifetime;              // 0x06
    int16_t xvel;                  // 0x08
    int16_t yvel;                  // 0x0a
    int16_t zvel;                  // 0x0c
    int16_t floorz;                // 0x0e
    uint8_t xscale;                // 0x10
    uint8_t yscale;                // 0x11
    uint8_t configuration;         // 0x12
    uint8_t pad;                   // 0x13
};
static_assert(sizeof(_WeatherPrim) == 0x14, "_WeatherPrim size mismatch");

// PDB TI: 0x9c6d / size: 0xc0 (192 bytes)
struct _FX_PRIM {
    NodeType node;                 // 0x00
    unsigned int flags;            // 0x08
    int16_t tpageid;               // 0x0c
    int16_t tpageid_next;          // 0x0e
    cdc::Vector3 position;         // 0x10
    FXVector3f v0;                 // 0x20
    int16_t timeToLive;            // 0x2c
    uint16_t flags2;               // 0x2e
    FXVector3f v1;                 // 0x30
    unsigned int color;            // 0x3c
    uint8_t subEmitterAnim;        // 0x40
    uint8_t subEmitterAnim2;       // 0x41
    uint16_t subEmitterBits;       // 0x42
    int8_t aniTextureTimerCurrent; // 0x44
    int8_t segment;                // 0x45
    uint8_t spatter_size;          // 0x46
    uint8_t spatter_lifetime;      // 0x47
    BaseInstance* attach_fxInstance; // 0x48
    unsigned int startColor;       // 0x4c
    FXVector3f v2;                 // 0x50
    unsigned int endColor;         // 0x5c
    FXVector3f Vel;                // 0x60
    float scale_speed;             // 0x6c
    FXVector3f Accl;               // 0x70
    int16_t colorFadeValue;        // 0x7c
    int16_t colorFadeStep;         // 0x7e
    FXVector3f v3;                 // 0x80
    union {
        _FX_MATRIX* matrix;
        void* raw;
        Model* model;
    } ptrs;                        // 0x8c
    int16_t fadeValue[2];          // 0x90
    int16_t secondColorFadeValue;  // 0x94
    int8_t primGroupID;            // 0x96
    int8_t drawgroup;              // 0x97
    int16_t fadeStep;              // 0x98
    int16_t bone_pos;              // 0x9a
    int16_t spatter_tpageid;       // 0x9c
    int16_t subEmitterStreamUnitID;// 0x9e
    Object* subEmitterObject;      // 0xa0
    union {
        void* spline;
        uint32_t raw[2];
    } splyn;                       // 0xa4
    BaseInstance* subEmitterLinkedInstance; // 0xac
    int* aniTpageid;               // 0xb0
    int8_t aniTextureCurrent;      // 0xb4
    int8_t aniTextureCount;        // 0xb5
    int8_t aniTextureRate;         // 0xb6
    int8_t predator_offset;        // 0xb7
    int16_t work0;                 // 0xb8
    int16_t slavePrimNumber;       // 0xba
    int16_t quad_sortpush;         // 0xbc
    int16_t primNumber;            // 0xbe
};
static_assert(sizeof(_FX_PRIM) == 0xc0, "_FX_PRIM size mismatch");
static_assert(offsetof(_FX_PRIM, attach_fxInstance) == 0x48, "_FX_PRIM::attach_fxInstance offset mismatch");
static_assert(offsetof(_FX_PRIM, ptrs) == 0x8c, "_FX_PRIM::ptrs offset mismatch");
static_assert(offsetof(_FX_PRIM, primNumber) == 0xbe, "_FX_PRIM::primNumber offset mismatch");

// PDB TI: 0x9c71 / size: 0x50 (80 bytes)
struct _FX_MATRIX {
    NodeType node;                 // 0x00
    int flags;                     // 0x08
    int pad;                       // 0x0c
    cdc::Matrix lwTransform;       // 0x10
};
static_assert(sizeof(_FX_MATRIX) == 0x50, "_FX_MATRIX size mismatch");

// PDB TI: 0x9c3c / size: 0x54 (84 bytes)
struct _FXTracker {
    _FX_PRIM_MIDVALUES* primPoolMidValues; // 0x00
    _FX_PRIM* primPool;                    // 0x04
    void (**fxprim_process_funcs)(_FX_PRIM*, _FXTracker*); // 0x08
    _FX_MATRIX* matrixPool;                // 0x0c
    FXMiniSystem* MiniSystems[4];          // 0x10 (16 bytes)
    NodeType usedPrimList;                 // 0x20
    NodeType usedPrimListSprite;           // 0x28
    NodeType usedPrimListModel;            // 0x30
    NodeType freePrimList;                 // 0x38
    _FX_PRIM* FX_LastUsedPrim;             // 0x40
    NodeType usedMatrixList;               // 0x44
    NodeType freeMatrixList;               // 0x4c
};
static_assert(sizeof(_FXTracker) == 0x54, "_FXTracker size mismatch");

// PDB TI: 0xbe48 / size: 0x14 (20 bytes)
struct _FXGeneralEffect {
    _FXGeneralEffect* next;        // 0x00
    void (*continue_process)(_FXGeneralEffect*, _FXTracker*); // 0x04
    BaseInstance* fxInstance;      // 0x08
    uint8_t effectType;            // 0x0c
    uint8_t type;                  // 0x0d
    int16_t lifeTime;              // 0x0e
    uint16_t group_id;             // 0x10
    uint16_t diffTime;             // 0x12 (pad_gen / diffTime)
};
static_assert(sizeof(_FXGeneralEffect) == 0x14, "_FXGeneralEffect size mismatch");

// PDB TI: 0xbed6 / size: 0x44 (68 bytes)
struct _FXRibbon {
    _FXGeneralEffect header;       // 0x00
    int16_t numberVerts;           // 0x14
    int16_t endIndex;              // 0x16
    cdc::Vector3* vertexPool;      // 0x18
    int8_t startSegment;           // 0x1c
    int8_t endSegment;             // 0x1d
    int8_t pad;                    // 0x1e
    int8_t transparencyType;       // 0x1f
    unsigned int startColor;       // 0x20
    unsigned int endColor;         // 0x24
    int16_t colorStepValue;        // 0x28
    int16_t faceLifeTime;          // 0x2a
    int16_t startFadeValue;        // 0x2c
    int16_t fadeStep;              // 0x2e
    unsigned int tpageid;          // 0x30
    _FX_PRIM* last_prim;           // 0x34
    int16_t maxSteps;              // 0x38
    int16_t count;                 // 0x3a
    int16_t predator_offset;       // 0x3c
    uint8_t fadein_time;           // 0x3e
    uint8_t fadeout_time;          // 0x3f
    int16_t lastStartFadeValue;    // 0x40
    int16_t pad2;                  // 0x42
};
static_assert(sizeof(_FXRibbon) == 0x44, "_FXRibbon size mismatch");
static_assert(offsetof(_FXRibbon, tpageid) == 0x30, "_FXRibbon::tpageid offset mismatch");
static_assert(offsetof(_FXRibbon, lastStartFadeValue) == 0x40, "_FXRibbon::lastStartFadeValue offset mismatch");

// PDB TI: 0x9c3e / size: 0x08 (8 bytes)
struct FXMiniParticle {
    int16_t x;                     // 0x00
    int16_t y;                     // 0x02
    int16_t z;                     // 0x04
    uint8_t size;                  // 0x06
    uint8_t lifetime;              // 0x07
};
static_assert(sizeof(FXMiniParticle) == 0x08, "FXMiniParticle size mismatch");

// PDB TI: 0x9c50 / size: 0x30 (48 bytes)
struct FXMiniParticleSystem {
    cdc::Vector3 offset;           // 0x00
    int16_t numParticles;          // 0x10
    int16_t currentFree;           // 0x12
    int16_t movementX;             // 0x14
    int16_t movementY;             // 0x16
    int16_t movementZ;             // 0x18
    int16_t lifeSubtract;          // 0x1a
    int16_t activePrims;           // 0x1c
    int8_t transparencyType;       // 0x1e
    int8_t pad;                    // 0x1f
    int tpageid;                   // 0x20
    unsigned int color;            // 0x24
    FXMiniParticle particles[1];   // 0x28
};
static_assert(sizeof(FXMiniParticleSystem) == 0x30, "FXMiniParticleSystem size mismatch");
static_assert(offsetof(FXMiniParticleSystem, particles) == 0x28, "FXMiniParticleSystem::particles offset mismatch");

// PDB TI: 0x9c74 / size: 0x24 (36 bytes)
struct FXMiniSystem {
    _FXGeneralEffect header;       // 0x00
    FXMiniParticleSystem* particleSystem1; // 0x14
    int16_t unitID;                // 0x18
    int16_t numEmitters;           // 0x1a
    int16_t particle_limit;        // 0x1c
    int16_t pad;                   // 0x1e
    FXShortVec3* emitterList;      // 0x20
};
static_assert(sizeof(FXMiniSystem) == 0x24, "FXMiniSystem size mismatch");
static_assert(offsetof(FXMiniSystem, emitterList) == 0x20, "FXMiniSystem::emitterList offset mismatch");

// PDB TI: 0xbedb / size: 0x80 (128 bytes)
struct FXGlowEffect {
    _FXGeneralEffect header;       // 0x00
    int diffTime;                  // 0x14
    int current_angle;             // 0x18
    int angle_inc;                 // 0x1c
    cdc::Vector3 stay_in_place_position; // 0x20
    cdc::Vector3 offset;           // 0x30
    int current_width_scale;       // 0x40
    int width_scale_inc;           // 0x44
    int current_height_scale;      // 0x48
    int height_scale_inc;          // 0x4c
    unsigned int* colorArray;      // 0x50
    unsigned int currentColor;     // 0x54
    int16_t numColors;             // 0x58
    int16_t colorBlendCycle;       // 0x5a
    int16_t width;                 // 0x5c
    int16_t height;                // 0x5e
    int8_t numSegments;            // 0x60
    int8_t SegmentInc;             // 0x61
    int16_t segment;               // 0x62
    int16_t fadein_time;           // 0x64
    int16_t fadeout_time;          // 0x66
    int tpageid;                   // 0x68
    int16_t sortpush;              // 0x6c
    uint8_t bright_water_bits;     // 0x6e (bit0: bright_when_facing, bits1..2: water_drawtype)
    uint8_t flags;                 // 0x6f
    float brightWhenFacingAngle;   // 0x70
    int8_t facing_seg0;            // 0x74
    int8_t facing_seg1;            // 0x75
    int16_t startAngle;            // 0x76
    int* aniTpageid;               // 0x78
    int8_t aniTextureCurrent;      // 0x7c
    int8_t aniTextureCount;        // 0x7d
    uint8_t aniTextureRate;        // 0x7e
    int8_t aniTextureTimerCurrent; // 0x7f
};
static_assert(sizeof(FXGlowEffect) == 0x80, "FXGlowEffect size mismatch");
static_assert(offsetof(FXGlowEffect, colorArray) == 0x50, "FXGlowEffect::colorArray offset mismatch");
static_assert(offsetof(FXGlowEffect, aniTpageid) == 0x78, "FXGlowEffect::aniTpageid offset mismatch");

// PDB TI: 0xbed0 / size: 0x34 (52 bytes)
struct _FXBurn {
    _FXGeneralEffect header;       // 0x00
    FXMiniParticleSystem* particleSystem1; // 0x14
    FXMiniParticleSystem* particleSystem2; // 0x18
    int16_t burn_speed;            // 0x1c
    int16_t burn_threshold;        // 0x1e
    int16_t particle_limit;        // 0x20
    int8_t slowParticleGenFlag;    // 0x22
    uint8_t toggle;                // 0x23
    int16_t size1;                 // 0x24
    int16_t size2;                 // 0x26
    int16_t currentFace;           // 0x28
    int16_t facesPerFrame;         // 0x2a
    int16_t particleEmitPoint;     // 0x2c
    int16_t updated;               // 0x2e
    uint8_t drawgroup1;            // 0x30
    uint8_t drawgroup2;            // 0x31
    uint8_t drawgroup3;            // 0x32
    uint8_t drawgroup4;            // 0x33
};
static_assert(sizeof(_FXBurn) == 0x34, "_FXBurn size mismatch");
static_assert(offsetof(_FXBurn, currentFace) == 0x28, "_FXBurn::currentFace offset mismatch");

// PDB TI: 0xbeca / size: 0x38 (56 bytes)
struct _FXFlash {
    _FXGeneralEffect header;       // 0x00
    int timeToColor;               // 0x14
    int timeAtColor;               // 0x18
    int timeFromColor;             // 0x1c
    int currentTime;               // 0x20
    unsigned int color;            // 0x24
    int fullscreenFXID;            // 0x28
    int maxFullscreenAlpha;        // 0x2c
    float falloffRadius;           // 0x30
    float falloffT;                // 0x34
};
static_assert(sizeof(_FXFlash) == 0x38, "_FXFlash size mismatch");
static_assert(offsetof(_FXFlash, fullscreenFXID) == 0x28, "_FXFlash::fullscreenFXID offset mismatch");

// PDB TI: 0xbee4 / size: 0xb0 (176 bytes)
struct _FXFlashLight {
    _FXGeneralEffect header;       // 0x00
    float length;                  // 0x14
    int16_t startSegment;          // 0x18
    int16_t endSegment;            // 0x1a
    uint8_t rMin;                  // 0x1c
    uint8_t gMin;                  // 0x1d
    uint8_t bMin;                  // 0x1e
    uint8_t pad1;                  // 0x1f
    uint8_t rMax;                  // 0x20
    uint8_t gMax;                  // 0x21
    uint8_t bMax;                  // 0x22
    uint8_t pad2;                  // 0x23
    float minRadius;               // 0x24
    float maxRadius;               // 0x28
    int16_t terrainOnlyFlag;       // 0x2c
    int16_t Priority;              // 0x2e
    cdc::Vector3 v1;               // 0x30
    uint8_t CInfo[0x60];           // 0x40
    int lightID;                   // 0xa0
    uint32_t padA4[3];             // 0xa4..0xaf
};
static_assert(sizeof(_FXFlashLight) == 0xb0, "_FXFlashLight size mismatch");

// PDB TI: 0xbe65 / size: 0xc0 (192 bytes)
struct _FXLightning {
    _FXGeneralEffect header;       // 0x00
    int diffTime;                  // 0x14
    uint16_t deg;                  // 0x18
    uint16_t deg_inc;              // 0x1a
    int8_t has_start_offset;       // 0x1c
    int8_t startSeg;               // 0x1d
    int8_t has_end_offset;         // 0x1e
    int8_t endSeg;                 // 0x1f
    cdc::Vector3 start_offset;     // 0x20
    cdc::Vector3 end_offset;       // 0x30
    cdc::Vector3 start_save;       // 0x40
    cdc::Vector3 end_save;         // 0x50
    uint16_t tracer_length;        // 0x60
    uint16_t tracer_speed;         // 0x62
    float tracerTime;              // 0x64
    BaseInstance* end_fxInstance;  // 0x68
    int16_t width;                 // 0x6c
    int16_t endwidth;              // 0x6e
    int16_t small_width;           // 0x70
    int16_t small_endwidth;        // 0x72
    int8_t matrixSeg;              // 0x74
    int8_t matrixEndSeg;           // 0x75
    int16_t segs;                  // 0x76
    int16_t sine_size;             // 0x78
    int16_t variation;             // 0x7a
    unsigned int color;            // 0x7c
    unsigned int endcolor;         // 0x80
    unsigned int glow_color;       // 0x84
    unsigned int glow_endcolor;    // 0x88
    int8_t predator_offset;        // 0x8c
    int8_t beamflag;               // 0x8d
    int8_t fade_edges;             // 0x8e
    int8_t textureTile;            // 0x8f
    int tpageid;                   // 0x90
    int glow_tpageid;              // 0x94
    int16_t fadein_time;           // 0x98
    int16_t fadeout_time;          // 0x9a
    int16_t sortpush;              // 0x9c
    int16_t no_move;               // 0x9e
    int16_t flags;                 // 0xa0
    uint8_t water_drawtype;        // 0xa2
    uint8_t pad2;                  // 0xa3
    int* begin_core_texturelist;   // 0xa4
    int* end_core_texturelist;     // 0xa8
    int* main_core_texturelist;    // 0xac
    int* begin_glow_texturelist;   // 0xb0
    int* end_glow_texturelist;     // 0xb4
    int* main_glow_texturelist;    // 0xb8
    uint32_t padbc;                // 0xbc
};
static_assert(sizeof(_FXLightning) == 0xc0, "_FXLightning size mismatch");
static_assert(offsetof(_FXLightning, width) == 0x6c, "_FXLightning::width offset mismatch");
static_assert(offsetof(_FXLightning, tpageid) == 0x90, "_FXLightning::tpageid offset mismatch");
static_assert(offsetof(_FXLightning, main_glow_texturelist) == 0xb8, "_FXLightning::main_glow_texturelist offset mismatch");

// PDB TI: 0xbe72 / size: 0x130 (304 bytes)
struct FXParticleGen {
    _FXGeneralEffect header;       // 0x00
    FXParticleGen* slave;          // 0x14
    BaseInstance* generate_fxInstance; // 0x18
    int tpageid;                   // 0x1c
    cdc::Vector3 stay_in_place_position; // 0x20
    unsigned int flag_bits2;       // 0x30
    unsigned int flag_bits;        // 0x34
    FXVector3f lastMovement;       // 0x38
    float maxCumulativeSpeed;      // 0x44
    float numBirthParticles;       // 0x48
    float birthTimeCounter;        // 0x4c
    void (*fxprim_process)(_FX_PRIM*, _FXTracker*); // 0x50
    int16_t primLifeTime;          // 0x54
    uint8_t primLifeTimeRand;      // 0x56
    uint8_t primGroupID;           // 0x57
    int16_t birthRadius;           // 0x58
    int16_t minbirthRadius;        // 0x5a
    Object* shapeObject;           // 0x5c
    int8_t shape;                  // 0x60
    int8_t shape_model;            // 0x61 (bitfield: shape_model / water_drawtype)
    int16_t scaleSpeed;            // 0x62
    Model* particleModel;          // 0x64
    FXVector3f direction;          // 0x68
    FXVector3f acceleration;       // 0x74
    FXVector3f movementRand;       // 0x80
    float startScale;              // 0x8c
    FXVector3f offset;             // 0x90
    int8_t startSegment;           // 0x9c
    int8_t z_undulate;             // 0x9d
    int8_t rotation_seg;           // 0x9e
    int8_t textureRand;            // 0x9f
    float speedKill;               // 0xa0
    FXVector3f lastStartingOffset; // 0xa4
    float acceleration_scale;      // 0xb0
    unsigned int currentStartColor;// 0xb4
    int8_t trailCount;             // 0xb8
    int8_t drawgroup;              // 0xb9
    int8_t local_seg;              // 0xba
    int8_t endSegment;             // 0xbb
    float velocity_scale;          // 0xbc
    float gravity_distance;        // 0xc0
    float elasticity;              // 0xc4
    int16_t sortpush;              // 0xc8
    int8_t aniTextureCount;        // 0xca
    uint8_t aniTextureRate;        // 0xcb
    unsigned int deactivate_range_sq; // 0xcc
    _FX_PRIM* prim_ptr;            // 0xd0
    int* aniTpageid;               // 0xd4
    int* spatterTpageid;           // 0xd8
    uint8_t spatter_size;          // 0xdc
    uint8_t spatter_lifetime;      // 0xdd
    uint8_t spatter_number;        // 0xde
    uint8_t spatter_count;         // 0xdf
    uint8_t spatter_sizeRand;      // 0xe0
    uint8_t spatter_textureRand;   // 0xe1
    uint8_t predator_offset;       // 0xe2
    int8_t attractor_seg;          // 0xe3
    int8_t absolute_seg;           // 0xe4
    uint8_t fadein_time;           // 0xe5
    uint8_t fadeout_time;          // 0xe6
    uint8_t numColors;             // 0xe7
    BaseInstance* suck_fxInstance; // 0xe8
    void* subEmitData;             // 0xec
    uint8_t rotationData[8];       // 0xf0
    float rotationAcc;             // 0xf8
    float rotationOffset;          // 0xfc
    uint8_t colorSizeList[0x30];   // 0x100..0x12f
};
static_assert(sizeof(FXParticleGen) == 0x130, "FXParticleGen size mismatch");
static_assert(offsetof(FXParticleGen, prim_ptr) == 0xd0, "FXParticleGen::prim_ptr offset mismatch");
static_assert(offsetof(FXParticleGen, flag_bits) == 0x34, "FXParticleGen::flag_bits offset mismatch");

// PDB TI: 0xbe79 / size: 0x120 (288 bytes)
struct _FXBlastringEffect {
    _FXGeneralEffect header;       // 0x00
    uint8_t pad14[0x0c];           // 0x14
    cdc::Vector3 position;         // 0x20
    cdc::Vector3 rotation;         // 0x30
    cdc::Vector3 offset;           // 0x40
    cdc::Vector3 offset_speed;     // 0x50
    cdc::Vector3 rotation_speed;   // 0x60
    cdc::Matrix matrix;            // 0x70
    int tpageid;                   // 0xb0
    int radius;                    // 0xb4
    int size1;                     // 0xb8
    int size2;                     // 0xbc
    uint16_t size1_speed;          // 0xc0
    uint16_t size2_speed;          // 0xc2
    int8_t pos_segment;            // 0xc4
    int8_t matrix_segment;         // 0xc5
    int8_t flags;                  // 0xc6
    int8_t transparencyType;       // 0xc7
    int8_t predator_direction;     // 0xc8
    uint8_t padc9[3];              // 0xc9..0xcb
    int startRadius;               // 0xcc
    int endRadius;                 // 0xd0
    int colorchange_radius;        // 0xd4
    int midcolorchange_radius;     // 0xd8
    int vel;                       // 0xdc
    int accl;                      // 0xe0
    int height1;                   // 0xe4
    int height2;                   // 0xe8
    int height3;                   // 0xec
    int8_t predator_offset;        // 0xf0
    uint8_t water_drawtype;        // 0xf1
    uint8_t pad2;                  // 0xf2
    int8_t predator_offset_orig;   // 0xf3
    unsigned int color;            // 0xf4
    unsigned int startColor;       // 0xf8
    unsigned int midColor;         // 0xfc
    unsigned int endColor;         // 0x100
    float uvScale;                 // 0x104
    float xScale;                  // 0x108
    float yScale;                  // 0x10c
    unsigned int deactivate_range_sq; // 0x110
    uint32_t pad114[3];            // 0x114..0x11f
};
static_assert(sizeof(_FXBlastringEffect) == 0x120, "_FXBlastringEffect size mismatch");
static_assert(offsetof(_FXBlastringEffect, transparencyType) == 0xc7, "_FXBlastringEffect::transparencyType offset mismatch");
static_assert(offsetof(_FXBlastringEffect, uvScale) == 0x104, "_FXBlastringEffect::uvScale offset mismatch");
static_assert(offsetof(_FXBlastringEffect, yScale) == 0x10c, "_FXBlastringEffect::yScale offset mismatch");

// PDB TI: 0xbe7b / size: 0x48 (72 bytes)
struct _FXCutplane {
    _FXGeneralEffect header;       // 0x00
    int diffTime;                  // 0x14
    struct {
        int16_t a;                 // 0x18
        int16_t b;                 // 0x1a
        int16_t c;                 // 0x1c
        int16_t flags;             // 0x1e
        int d;                     // 0x20
    } ringPlane;                   // 0x18..0x23
    unsigned int currentColor;     // 0x24
    unsigned int* colorArray;      // 0x28
    int16_t numColors;             // 0x2c
    int16_t colorBlendLife;        // 0x2e
    unsigned int particleColor;    // 0x30
    int16_t startoffset[3];        // 0x34
    int8_t startseg;               // 0x3a
    int8_t endseg;                 // 0x3b
    int16_t endoffset[3];          // 0x3c
    int8_t directionseg;           // 0x42
    int8_t has_particles;          // 0x43
    unsigned int color;            // 0x44
};
static_assert(sizeof(_FXCutplane) == 0x48, "_FXCutplane size mismatch");
static_assert(offsetof(_FXCutplane, ringPlane) == 0x18, "_FXCutplane::ringPlane offset mismatch");
static_assert(offsetof(_FXCutplane, currentColor) == 0x24, "_FXCutplane::currentColor offset mismatch");

// PDB TI: 0xbece / size: 0x18 (24 bytes)
struct _GenericFlashParams {
    int8_t type;                   // 0x00
    int8_t StartOnInit;            // 0x01
    int16_t timeToColor;           // 0x02
    unsigned int color;            // 0x04
    uint8_t pad;                   // 0x08
    uint8_t group_id;              // 0x09
    int16_t timeFromColor;         // 0x0a
    int16_t timeAtColor;           // 0x0c
    int16_t maxFullscreenAlpha;    // 0x0e
    int16_t falloffRadius;         // 0x10
    int16_t falloffT;              // 0x12
    int fullscreenFXID;            // 0x14
};
static_assert(sizeof(_GenericFlashParams) == 0x18, "_GenericFlashParams size mismatch");

// PDB TI: 0xbedd / size: 0x0c (12 bytes)
struct _GenericFadeParams {
    int16_t startFade;             // 0x00
    int16_t endFade;               // 0x02
    int16_t time;                  // 0x04
    int16_t drawgroup;             // 0x06
    int8_t r;                      // 0x08
    int8_t g;                      // 0x09
    int8_t b;                      // 0x0a
    uint8_t type;                  // 0x0b
};
static_assert(sizeof(_GenericFadeParams) == 0x0c, "_GenericFadeParams size mismatch");

// PDB TI: 0xbecc / size: 0x20 (32 bytes)
struct _GenericRibbonParams {
    uint8_t group_id;              // 0x00
    uint8_t OTPFlags;              // 0x01
    int8_t startSegment;           // 0x02
    int8_t endSegment;             // 0x03
    int8_t type;                   // 0x04
    int8_t use_child;              // 0x05
    int16_t ribbonLifeTime;        // 0x06
    int16_t faceLifeTime;          // 0x08
    int16_t startFadeValue;        // 0x0a
    unsigned int startColor;       // 0x0c
    unsigned int endColor;         // 0x10
    int8_t texture;                // 0x14
    int8_t model;                  // 0x15
    int8_t useInstanceModel;       // 0x16
    int8_t maxSteps;               // 0x17
    int tpageid;                   // 0x18
    int8_t predator_offset;        // 0x1c
    uint8_t fadein_time;           // 0x1d
    uint8_t fadeout_time;          // 0x1e
    int8_t pad;                    // 0x1f
};
static_assert(sizeof(_GenericRibbonParams) == 0x20, "_GenericRibbonParams size mismatch");

// PDB TI: 0xbee6 / size: 0x3c (60 bytes)
struct _GenericGlowParams {
    uint8_t OTPFlags;              // 0x00
    int8_t segment;                // 0x01
    int8_t segmentEnd;             // 0x02
    int8_t numSegments;            // 0x03
    unsigned int* color_ptr;       // 0x04
    uint8_t group_id;              // 0x08
    int8_t use_child;              // 0x09
    int8_t textureRand;            // 0x0a
    uint8_t ColorCycleRateRand;    // 0x0b
    int16_t ColorCycleRate;        // 0x0c
    int16_t BrightWhenFacingMaxAngle; // 0x0e
    int16_t width;                 // 0x10
    int16_t height;                // 0x12
    int16_t endwidth;              // 0x14
    int16_t endheight;             // 0x16
    int lifetime;                  // 0x18
    int16_t fadein_time;           // 0x1c
    int16_t fadeout_time;          // 0x1e
    int16_t sortpush;              // 0x20
    int8_t bright_when_facing;     // 0x22
    int8_t facing_seg0;            // 0x23
    int8_t facing_seg1;            // 0x24
    int8_t texture;                // 0x25
    int8_t model;                  // 0x26
    int8_t useInstanceModel;       // 0x27
    int16_t rotation_speed;        // 0x28
    int8_t aniTextureRate;         // 0x2a
    uint8_t water_drawtype_bits;   // 0x2b
    int tpageid;                   // 0x2c
    int* tpageid_list;             // 0x30
    FXShortVec3 offset;            // 0x34
    uint16_t pad3;                 // 0x3a
};
static_assert(sizeof(_GenericGlowParams) == 0x3c, "_GenericGlowParams size mismatch");

// PDB TI: 0xbec8 / size: 0x70 (112 bytes)
struct _GenericLightningParams {
    int8_t type;                   // 0x00
    int8_t use_child;              // 0x01
    int16_t lifeTime;              // 0x02
    int16_t deg;                   // 0x04
    int16_t deg_inc;               // 0x06
    FXShortVec3 start_offset;      // 0x08
    int8_t startSeg;               // 0x0e
    int8_t endSeg;                 // 0x0f
    FXShortVec3 end_offset;        // 0x10
    int8_t matrixSeg;              // 0x16
    uint8_t segs;                  // 0x17
    int16_t width;                 // 0x18
    int16_t small_width;           // 0x1a
    int16_t sine_size;             // 0x1c
    int16_t variation;             // 0x1e
    unsigned int color;            // 0x20
    unsigned int endcolor;         // 0x24
    unsigned int glow_color;       // 0x28
    unsigned int glow_endcolor;    // 0x2c
    uint8_t OTPFlags;              // 0x30
    int8_t model;                  // 0x31
    int8_t texture;                // 0x32
    int8_t glow_texture;           // 0x33
    int8_t useInstanceModel;       // 0x34
    uint8_t group_id;              // 0x35
    int8_t matrixEndSeg;           // 0x36
    int8_t textureTile;            // 0x37
    int16_t end_width;             // 0x38
    int16_t end_small_width;       // 0x3a
    int16_t fadein_time;           // 0x3c
    int16_t fadeout_time;          // 0x3e
    int16_t end_InstanceID;        // 0x40
    int8_t end_inst_override;      // 0x42
    int8_t predator_offset;        // 0x43
    int16_t sortpush;              // 0x44
    int8_t fade_edges;             // 0x46
    uint8_t water_drawtype_bits;   // 0x47
    int tpageid;                   // 0x48
    int glow_tpageid;              // 0x4c
    int16_t start_radius;          // 0x50
    int16_t end_radius;            // 0x52
    int* begin_core_texturelist;   // 0x54
    int* end_core_texturelist;     // 0x58
    int* main_core_texturelist;    // 0x5c
    int* begin_glow_texturelist;   // 0x60
    int* end_glow_texturelist;     // 0x64
    int* main_glow_texturelist;    // 0x68
    int16_t tracer_length;         // 0x6c
    int16_t tracer_speed;          // 0x6e
};
static_assert(sizeof(_GenericLightningParams) == 0x70, "_GenericLightningParams size mismatch");

// PDB TI: 0xbeec / size: 0x60 (96 bytes)
struct _GenericBlastringParams {
    int8_t type;                   // 0x00
    int8_t use_child;              // 0x01
    int16_t lifeTime;              // 0x02
    FXShortVec3 offset;            // 0x04
    int8_t matrixSeg;              // 0x0a
    int8_t useInstanceModel;       // 0x0b
    int8_t segment;                // 0x0c
    int8_t sortInWorld;            // 0x0d
    int16_t radius;                // 0x0e
    int16_t size1;                 // 0x10
    int16_t size2;                 // 0x12
    int16_t endRadius;             // 0x14
    int16_t colorchange_radius;    // 0x16
    int16_t midcolorchange_radius; // 0x18
    int8_t transparencyType;       // 0x1a
    uint8_t water_drawtype_bits;   // 0x1b
    int16_t vel;                   // 0x1c
    int8_t model;                  // 0x1e
    int8_t texture;                // 0x1f
    int accl;                      // 0x20
    int16_t height1;               // 0x24
    int16_t height2;               // 0x26
    int16_t height3;               // 0x28
    int8_t predator_offset;        // 0x2a
    int8_t stay_in_place;          // 0x2b
    unsigned int startColor;       // 0x2c
    unsigned int midColor;         // 0x30
    unsigned int endColor;         // 0x34
    int8_t StartOnInit;            // 0x38
    int8_t dfacade_flag;           // 0x39
    uint8_t group_id;              // 0x3a
    int8_t predator_direction;     // 0x3b
    float uvScale;                 // 0x3c
    float xScale;                  // 0x40
    float yScale;                  // 0x44
    int tpageid;                   // 0x48
    FXShortVec3 offset_speed;      // 0x4c
    int16_t size1_speed;           // 0x52
    FXShortVec3 rotation_speed;    // 0x54
    int16_t size2_speed;           // 0x5a
    uint16_t deactivate_range;     // 0x5c
    uint16_t pad2;                 // 0x5e
};
static_assert(sizeof(_GenericBlastringParams) == 0x60, "_GenericBlastringParams size mismatch");

// PDB TI: 0xbe60 / size: 0x0c (12 bytes)
struct FXParticleGenColorSize {
    unsigned int color;            // 0x00
    int16_t size;                  // 0x04
    int16_t sizeRand;              // 0x06
    int16_t time;                  // 0x08
    int8_t transparency;           // 0x0a
    int8_t pad;                    // 0x0b
};
static_assert(sizeof(FXParticleGenColorSize) == 0x0c, "FXParticleGenColorSize size mismatch");

// PDB TI: 0xbed2 / size: 0x20 (32 bytes)
struct _GenericDynamicLightParams {
    int8_t type;                   // 0x00
    int8_t onlyAffectTerrainWhenNearPlayer; // 0x01
    int16_t length;                // 0x02
    int8_t startSegment;           // 0x04
    int8_t endSegment;             // 0x05
    int8_t Priority;               // 0x06
    int8_t effectTerrainFlag;      // 0x07
    uint8_t rMin;                  // 0x08
    uint8_t gMin;                  // 0x09
    uint8_t bMin;                  // 0x0a
    int8_t terrainOnly;            // 0x0b
    uint8_t rMax;                  // 0x0c
    uint8_t gMax;                  // 0x0d
    uint8_t bMax;                  // 0x0e
    int8_t StartOnInit;            // 0x0f
    int16_t minRadius;             // 0x10
    int16_t maxRadius;             // 0x12
    int16_t lifeTime;              // 0x14
    int16_t fadein_time;           // 0x16
    int16_t fadeout_time;          // 0x18
    uint8_t group_id;              // 0x1a
    int8_t castShadow;             // 0x1b
    unsigned int lightResourceID;  // 0x1c
};
static_assert(sizeof(_GenericDynamicLightParams) == 0x20, "_GenericDynamicLightParams size mismatch");

// PDB TI: 0xbee9 / size: 0xc8 (200 bytes)
struct _GenericParticleParams {
    int16_t size;                  // 0x00
    uint8_t OTPFlags;              // 0x02
    uint8_t type;                  // 0x03
    int16_t birthRadius;           // 0x04
    int8_t startSegment;           // 0x06
    int8_t endSegment;             // 0x07
    FXVector3f direction;          // 0x08
    FXVector3f movementRand;       // 0x14
    float accx;                    // 0x20
    float accy;                    // 0x24
    float accz;                    // 0x28
    uint8_t startColor_red;        // 0x2c
    uint8_t startColor_green;      // 0x2d
    uint8_t startColor_blue;       // 0x2e
    uint8_t startColor_alpha;      // 0x2f
    uint8_t endColor_red;          // 0x30
    uint8_t endColor_green;        // 0x31
    uint8_t endColor_blue;         // 0x32
    uint8_t endColor_alpha;        // 0x33
    int8_t texture;                // 0x34
    int8_t model;                  // 0x35
    int8_t useInstanceModel;       // 0x36
    int8_t use_child;              // 0x37
    int16_t lifeTime;              // 0x38
    int16_t primLifeTime;          // 0x3a
    int8_t numberBirthParticles;   // 0x3c
    int8_t z_undulation_mode;      // 0x3d
    int16_t scaleSpeed;            // 0x3e
    FXShortVec3 offset;            // 0x40
    int16_t startScale;            // 0x46
    int8_t subtype;                // 0x48
    int8_t stay_linked_to_startinstance; // 0x49
    int16_t absolute_direction;    // 0x4a
    int8_t shape;                  // 0x4c
    int8_t shape_model;            // 0x4d
    int16_t birthradiusmin;        // 0x4e
    uint8_t spatter_number;        // 0x50
    uint8_t spatter_sizeRand;      // 0x51
    uint8_t spatter_textureRand;   // 0x52
    uint8_t group_id;              // 0x53
    uint16_t deactivate_range;     // 0x54
    uint8_t primLifeTimeRand;      // 0x56
    int8_t sucked;                 // 0x57
    int16_t endsize;               // 0x58
    int16_t endsizeRand;           // 0x5a
    int16_t sizerand;              // 0x5c
    uint8_t bitfield5e;            // 0x5e (aniLoopType/cumulativeMovement/cumulativeSize/realSortpush/water_drawtype)
    int8_t textureRand;            // 0x5f
    int8_t attractor_seg;          // 0x60
    int8_t absolute_seg;           // 0x61
    uint8_t spatter_size;          // 0x62
    uint8_t fadein_time;           // 0x63
    float velocity_scale;          // 0x64
    float acceleration_scale;      // 0x68
    float gravity_distance;        // 0x6c
    float elasticity;              // 0x70
    int8_t local_seg;              // 0x74
    uint8_t fadeout_time;          // 0x75
    int8_t rotation_seg;           // 0x76
    int8_t sortpush;               // 0x77
    int8_t aniTextureCount;        // 0x78
    int8_t aniTextureRate;         // 0x79
    int8_t spatter_texture;        // 0x7a
    uint8_t spatter_lifetime;      // 0x7b
    int16_t suck_instanceID;       // 0x7c
    int8_t predator_offset;        // 0x7e
    uint8_t OTPFlags2;             // 0x7f
    uint8_t midAColor_red;         // 0x80
    uint8_t midAColor_green;       // 0x81
    uint8_t midAColor_blue;        // 0x82
    uint8_t midAColor_alpha;       // 0x83
    int16_t midASize;              // 0x84
    int16_t midASizeRand;          // 0x86
    uint8_t midBColor_red;         // 0x88
    uint8_t midBColor_green;       // 0x89
    uint8_t midBColor_blue;        // 0x8a
    uint8_t midBColor_alpha;       // 0x8b
    int16_t midBSize;              // 0x8c
    int16_t midBSizeRand;          // 0x8e
    int16_t midAPercentage;        // 0x90
    int16_t midBPercentage;        // 0x92
    int16_t rotSpeedX;             // 0x94
    int16_t rotSpeedY;             // 0x96
    int16_t rotSpeedZ;             // 0x98
    int8_t drawgroup;              // 0x9a
    int8_t trailCount;             // 0x9b
    int8_t primGroupID;            // 0x9c
    int8_t slaveGenerator;         // 0x9d
    int16_t startRotation;         // 0x9e
    int16_t startRotationRand;     // 0xa0
    int16_t rotationSpeedRand;     // 0xa2
    float rotationAcc;             // 0xa4
    float rotationOffset;          // 0xa8
    int tpageid;                   // 0xac
    int* tpageid_list;             // 0xb0
    int* spatter_tpageid_list;     // 0xb4
    uint8_t start_transparency_values; // 0xb8
    uint8_t mida_transparency_values;  // 0xb9
    uint8_t midb_transparency_values;  // 0xba
    uint8_t end_transparency_values;   // 0xbb
    float speedKill;               // 0xbc
    float maxCumulativeSpeed;      // 0xc0
    void* subEmitData;             // 0xc4
};
static_assert(sizeof(_GenericParticleParams) == 0xc8, "_GenericParticleParams size mismatch");
static_assert(offsetof(_GenericParticleParams, velocity_scale) == 0x64, "_GenericParticleParams::velocity_scale offset mismatch");
static_assert(offsetof(_GenericParticleParams, subEmitData) == 0xc4, "_GenericParticleParams::subEmitData offset mismatch");

// Globals
extern int FX_Frames;
extern int FX_GeneralEffectsToDelete;
extern int16_t FX_Sun_Angle;
extern float FX_Sun_Angle_Movement;
extern float FX_Sun_Angle_Speed;
extern int16_t FX_Sun_Angle_Target;
extern float FX_Sun_Offset_X;
extern float FX_Sun_Offset_Y;
extern float FX_Sun_Offset_Z;
extern int16_t FX_Sun_Rotation;
extern _FXTracker* gFXT;
extern _FXGeneralEffect* FX_GeneralEffectTracker;

// Core FX Tracker & Pool Management (Part 1)
void FX_ClearWeatherPrims();                                              // PDB: 0x00436b50
void FX_Init(_FXTracker* fxTracker);                                      // PDB: 0x00436bd0
void FX_DeInit(_FXTracker* fxTracker);                                    // PDB: 0x00439f00
_WeatherPrim* FX_GetWeatherPrim();                                        // PDB: 0x00436da0
void FX_ReleaseSlavePrims(_FX_PRIM* fxPrim, _FXTracker* fxTracker);       // PDB: 0x00436e40
void FX_Launch_SubEmitter(_FX_PRIM* fxPrim, int subIndex);                // PDB: 0x00436ea0
void FX_Die(_FX_PRIM* fxPrim, _FXTracker* fxTracker);                     // PDB: 0x00437040
void FX_DieProcessSubemitter(_FX_PRIM* fxPrim, _FXTracker* fxTracker);    // PDB: 0x004370a0
_FX_PRIM* FX_GetPrim(_FXTracker* fxTracker);                              // PDB: 0x00437100
_FX_MATRIX* FX_GetMatrix(_FXTracker* fxTracker);
void FX_DeletePrim(_FX_PRIM* prim, _FXTracker* fxTracker);
void FX_DeleteMatrix(_FX_MATRIX* mat, _FXTracker* fxTracker);
void FX_CheckDumpedTexturePointers(int* texList);                         // PDB: 0x00437190
void FX_CheckDumpedModels(Model* model);                                  // PDB: 0x00437280
void FX_DumpedTpageid(int tpageid);                                       // PDB: 0x00437330
void FX_CheckDumpedTpageids(Object* object);                              // PDB: 0x004373d0
void FX_KillAttachedThreeDParticles(BaseInstance* instance);              // PDB: 0x004374e0
void FX_KillAttachedParticles(BaseInstance* instance);                    // PDB: 0x00437560
void FX_KillAttachedParticlesInstanceCleanup();                           // PDB: 0x00437680
void FX_KillCinematicParticles();                                         // PDB: 0x00437850
void FX_KillParticlesByPrimGroupID(int primGroupID);                      // PDB: 0x00437940
void FX_KillAllParticles();                                               // PDB: 0x004379d0
void FX_DrawWeather();                                                    // PDB: 0x00437ac0
void FX_DrawModelParticleList();                                          // PDB: 0x00437af0
void FX_Sprite_Insert(NodeType* list, _FX_PRIM* fxPrim);                  // PDB: 0x00437b10
int* FX_GetAnimatedTexturePtr(Object* object, int model, int texture);    // PDB: 0x00437b40
int FX_GetAnimatedTextureID(Object* object, int model, int texture);      // PDB: 0x00437bc0
void FX_SLERP2(cdc::Vector3* v0, cdc::Vector3* v1, cdc::Vector3* out, float t); // PDB: 0x00437d20
_FX_PRIM* FX_MakeRibbonPrim(_FXRibbon* ribbon, _FXTracker* fxTracker,
                            cdc::Vector3* p0, cdc::Vector3* p1,
                            cdc::Vector3* p2, cdc::Vector3* p3);          // PDB: 0x00437e90
void FX_SwitchToNextMidValue(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int nextIdx); // PDB: 0x004380a0
void FX_UpdateWind();                                                     // PDB: 0x004382f0
void FX_ContinueWeatherLightning(_FXGeneralEffect* fx, _FXTracker* fxTracker); // PDB: 0x00438450
void FX_RainPrimProcess(_WeatherPrim* prim);                              // PDB: 0x00438580
void FX_CreateSoundStream(FXStreamList* list, int minTime, int randTime); // PDB: 0x00438690
void FX_PlaySoundStream(int soundID);                                     // PDB: 0x00438720
void FX_ContinueRandomSoundstreams();                                     // PDB: 0x00438730
void FX_StartRandomSoundstreams(FXStreamList* list, int minTime, int randTime); // PDB: 0x00438890
void FX_SetPrimSpatter(_FX_PRIM* prim, int flags);                        // PDB: 0x00438940
void FX_GetCameraPointingMatrix(cdc::Matrix* outMat, const cdc::Vector3* pos); // PDB: 0x00438ac0
void FX_InsertGeneralEffect(_FXGeneralEffect* effect);                    // PDB: 0x00438b80
void FX_ReleaseParticleRibbonPrims(FXParticleGen* gen);                   // PDB: 0x00438bd0
void FX_DeleteGeneralEffect(_FXGeneralEffect* effect);                    // PDB: 0x00438c60
void FX_ReallyDeleteGeneralEffect(_FXGeneralEffect* effect);              // PDB: 0x00438cc0
void FX_GarbageCollect();                                                 // PDB: 0x00438e40
void FX_ContinueFlash(_FXGeneralEffect* fx, _FXTracker* fxTracker);       // PDB: 0x00438e70
void FX_InitGFXO(_GenericFXObject* gfxo, Object* object);                 // PDB: 0x004390f0
_FXFlash* FX_StartGenericFlash(BaseInstance* instance, Object* object,
                               int effectIndex, int groupOverride);       // PDB: 0x004391b0
void FX_Start_Snow(int rate);                                             // PDB: 0x004392d0
void FX_Start_Rain(int rate);                                             // PDB: 0x00439360
void FX_Start_Wind(int rate);                                             // PDB: 0x004393f0
void FX_ConvertObjectEffectData16ToObjectEffectData(const ObjectEffectData16* src,
                                                    ObjectEffectData* dst);// PDB: 0x00439480
void FX_EndFXInstanceEffectsInstanceCleanup();                            // PDB: 0x00439500
void FX_EndFXInstanceEffects(BaseInstance* instance, int waitFrames);     // PDB: 0x00439570
void FX_EndFXInstanceEffectsGracefully(BaseInstance* instance, int groupId); // PDB: 0x00439630
void FX_StopAllGlowEffects(BaseInstance* instance, int fadeOutTime, int groupId); // PDB: 0x00439790
void FX_MotionBlur(int enable);                                           // PDB: 0x00439810
void FX_FootprintRecharge();                                              // PDB: 0x00439830
void FX_InstanceFade(BaseInstance* instance, int startFade, int endFade, int time); // PDB: 0x00439890
void FX_AdvancedInstanceFade(BaseInstance* instance, _GenericFadeParams* params);   // PDB: 0x00439950
BaseInstance* FX_SpawnInstance(BaseInstance* parent, Object* object, int animIdx, int segment); // PDB: 0x00439ae0
FXMiniParticleSystem* FX_AllocateMiniParticleSystem(int numParticles, int tpageid,
                                                    int8_t transType, unsigned int color); // PDB: 0x00439b80
void FX_InsertMiniParticle(FXMiniParticleSystem* sys, FXShortVec3* pos, int size); // PDB: 0x00439c30
void FX_UnBurn(BaseInstance* instance);                                   // PDB: 0x00439c90
void FX_TranslateObjectTPageIDs(Object* object);                          // PDB: 0x00439d70
void FX_UpdatePos(BaseInstance* instance, int segment, const cdc::Vector3* offset, cdc::Vector3* outPos); // PDB: 0x00439f70
void FX_SnowPrimProcess(_WeatherPrim* prim);                              // PDB: 0x0043a610
void FX_ContinueSnow(int rate);                                           // PDB: 0x0043a940
void FX_EndMonsterFlame(Instance* instance);                              // PDB: 0x0043b240
void FX_EndWaterCurrent(Instance* instance);                              // PDB: 0x0043b260
void FX_Pick_Polypoint(BaseInstance* instance, Object* object, cdc::Vector3* outPos,
                       cdc::Vector3* outNorm, float minScale, float maxScale,
                       int flags, int modelIdx);                          // PDB: 0x0043b280
void FX_DecrementParticleGen(FXParticleGen* gen);                         // PDB: 0x0043b800
void FX_ContinueLightning(_FXGeneralEffect* fx, _FXTracker* fxTracker);   // PDB: 0x0043b860
FXGlowEffect* FX_DoFXInstanceOneSegmentGlow(BaseInstance* instance, int segment,
                                            int width, int height,
                                            unsigned int* colorArray, int numColors,
                                            int colorBlendCycle, int tpageid,
                                            int lifetime, int sortpush);  // PDB: 0x0043b990
FXGlowEffect* FX_DoFXInstanceTwoSegmentGlow(BaseInstance* instance, int seg0, int seg1,
                                            int width, int height,
                                            unsigned int* colorArray, int numColors,
                                            int colorBlendCycle, int tpageid,
                                            int lifetime, int sortpush);  // PDB: 0x0043bae0
FXGlowEffect* FX_DoFXInstanceManySegmentGlow(BaseInstance* instance, int seg0, int seg1,
                                             int numSegs, int width, int height,
                                             unsigned int* colorArray, int numColors,
                                             int colorBlendCycle, int tpageid,
                                             int lifetime, int sortpush); // PDB: 0x0043bb40
void FX_ContinueBlastRing(_FXGeneralEffect* fx, _FXTracker* fxTracker);   // PDB: 0x0043bb70
_FXBlastringEffect* FX_DoBlastRing(BaseInstance* instance, cdc::Vector3* pos,
                                   cdc::Matrix* mat, int segment, int radius,
                                   int endRadius, int colorChangeRadius,
                                   int size1, int size2, int vel, int accl,
                                   int height1, int height2, int height3,
                                   unsigned int startColor, unsigned int endColor,
                                   int predatorOffset, int lifeTime, int sortInWorld); // PDB: 0x0043be60
FXGlowEffect* FX_StartGenericGlow(BaseInstance* instance, Object* object,
                                  int effectIndex, int groupOverride);    // PDB: 0x0043c360
_FXLightning* FX_StartGenericLightning(BaseInstance* instance, Object* object,
                                       int effectIndex, int groupOverride,
                                       BaseInstance* endInstanceOverride);// PDB: 0x0043c820
float FX_Facing(const cdc::Vector3* pos, const cdc::Vector3* dir);        // PDB: 0x0043cf40
float FX_FacingCam(const cdc::Vector3* pos);                              // PDB: 0x0043d140
float FX_Facing2(const cdc::Vector3* p0, const cdc::Vector3* p1);         // PDB: 0x0043d230
int FX_PickBurnStartFromMarker(BaseInstance* instance, const cdc::Vector3* markerPos); // PDB: 0x0043e2d0
_FXBurn* FX_StartInstanceBurn(BaseInstance* instance, int startVert, int burnSpeed,
                              int particleLimit, int size1, int size2);   // PDB: 0x0043e490
void FX_AdditionalBurnStart(BaseInstance* instance, const cdc::Vector3* markerPos); // PDB: 0x0043e850
void FX_AddToMiniSystem(int sysIndex, int unitID, const cdc::Vector3* pos,
                        int tpageid, unsigned int color);                 // PDB: 0x0043e950
_FXRibbon* FX_StartRibbon(BaseInstance* instance, int16_t startSegment, int16_t endSegment,
                          int16_t numberVerts, int16_t ribbonLifeTime, int16_t faceLifeTime,
                          int16_t startFadeValue, unsigned int startColor, unsigned int endColor,
                          int8_t transType, int tpageid, int16_t maxSteps, int16_t predatorOffset,
                          uint8_t fadeinTime, uint8_t fadeoutTime);       // PDB: 0x0043ebc0

// Part 2 functions (Procs 104..147)
void FX_DrawLightning(_FXLightning* lightning, cdc::Matrix* wcTransform); // PDB: 0x0043efc0
void FX_DoGlow(BaseInstance* instance, cdc::Matrix* wcTransform, FXGlowEffect* glow); // PDB: 0x0043f380
_FXRibbon* FX_StartGenericRibbon(BaseInstance* instance, Object* object, int effectIndex,
                                 int startSegOverride, int endSegOverride, int lifeOverride,
                                 int faceLifeOverride, int fromInit);      // PDB: 0x0043fb00
_FXBlastringEffect* FX_StartGenericBlastring(BaseInstance* instance, Object* object,
                                             int effectIndex, int segOverride,
                                             int matSegOverride, int fromInit); // PDB: 0x0043fc60
void FX_CastLight(BaseInstance* instance, int seg, int length, void* cinfo,
                  const cdc::Vector3* dir, int terrainOnly);               // PDB: 0x0043ffc0
void FX_MarkTerrain(const cdc::Vector3* pos, const cdc::Vector3* normal, float angle,
                    int16_t tpageid, int size, int lifeTime, unsigned int startColor,
                    unsigned int endColor, _FX_PRIM* srcPrim);             // PDB: 0x004400e0
int FX_CollideAndSpatter(_FX_PRIM* fxPrim, const cdc::Vector3* oldPos);    // PDB: 0x00440420
void FX_StandardFXPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x00440960
void FX_AttachedParticlePrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x00440f60
void FX_FlamePrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x00441010
void FX_MonsterFlamePrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x00441130
void FX_DFacadeParticleSetup(_FX_PRIM* fxPrim, const cdc::Vector3* pos, int16_t size,
                             int16_t sortPush, unsigned int color, const cdc::Vector3* vel,
                             const cdc::Vector3* accl, _FXTracker* fxTracker, int16_t lifeTime); // PDB: 0x00441250
void FX_ContinueRain(_FXTracker* fxTracker);                               // PDB: 0x00441360
void FX_MakeParticleTexFX(_FX_PRIM* fxPrim, const cdc::Vector3* pos, Object* object,
                          int model, int texture, const cdc::Vector3* vel,
                          const cdc::Vector3* accl, unsigned int color, int size, int lifeTime); // PDB: 0x00443c40
_FXFlashLight* FX_StartDynamicLight(BaseInstance* instance, Object* object,
                                    int effectIndex, int segOverride, int fromInit); // PDB: 0x00444190
void FX_LeaveFootprint(cdc::Vector3* pos, cdc::Vector3* normal, float speedZ,
                       IndexedFace* face, int bone);                       // PDB: 0x00444390
FXParticleGen* FX_GetParticleGen(BaseInstance* instance, int8_t startSeg); // PDB: 0x00444780
void FX_ProcessList(_FXTracker* fxTracker);                                // PDB: 0x004448c0
void FX_Process(_FXTracker* fxTracker);
void FX_ProcessWeather();                                                  // PDB: 0x00444b70
void FX_DrawList(_FXTracker* fxTracker, cdc::Matrix* wcTransform);         // PDB: 0x00444c00
void FX_WaterRingPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x00444c70
void FX_WaterBubblePrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x00444d60
void FX_MakeWaterBubble(const cdc::Vector3* pos, const cdc::Vector3* vel,
                        const cdc::Vector3* accl, int waterZ, const int16_t* params); // PDB: 0x00444f20
void FX_WaterTrailPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x004450e0
void FX_MakeWaterTrail(BaseInstance* instance, int waterZ);                // PDB: 0x00445210
void FX_FogPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x00445400
void FX_SuckPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames); // PDB: 0x00445580
_FX_PRIM* FX_Dot(const cdc::Vector3* pos, const cdc::Vector3* vel, const cdc::Vector3* accl,
                 int size, int lifeTime, unsigned int color, int scaleSpeed); // PDB: 0x00445660
void FX_StartMonsterFlame(Instance* instance, int startSeg, int endSeg, int lifeTime); // PDB: 0x00445770
void FX_UpdateInstanceWaterSplit(BaseInstance* instance);                  // PDB: 0x004458d0
FXParticleGen* FX_StartGenericParticleGen(BaseInstance* instance, Object* object,
                                          int effectIndex, int startSeg, int endSeg,
                                          int lifeOverride, BaseInstance* host, int fromInit); // PDB: 0x00445a40
void* FX_StartFXInstanceEffect(BaseInstance* instance, Object* object, ObjectEffectData* effectData,
                               BaseInstance* host, int startFrame, short segment); // PDB: 0x004468c0
void FX_StartFXInstanceEffect(Instance* instance, AnimFxHeader* header, Model* host,
                              int a, int b, uint8_t c);
void FX_StartInstanceEffect(Instance* instance, ObjectEffectData* effectData, void* unused, int one); // PDB: 0x00447210
void FX_StartInstanceEffectEvent(BaseInstance* instance, const ObjectEffectData16* effectData16,
                                 BaseInstance* host, int fromInit);        // PDB: 0x00447240
void FX_StartUnitEffectEvent(Object* object, const ObjectEffectData16* effectData16); // PDB: 0x00447280
void FX_StartCinematicInstanceEffectEvent(BaseInstance* instance, const ObjectEffectData16* effectData16,
                                          BaseInstance* host, int fromInit); // PDB: 0x004472c0
void FX_StartInstanceEffectHostedEvent(BaseInstance* instance, Object* object,
                                       const ObjectEffectData16* effectData16); // PDB: 0x00447310
void FX_StartCinematicInstanceEffectHostedEvent(BaseInstance* instance, Object* object,
                                                const ObjectEffectData16* effectData16); // PDB: 0x00447340
void FX_Relocate(const cdc::Vector3& offset);                              // PDB: 0x00447390
void FX_StartWaterCurrent(Instance* instance, const cdc::Vector3& pos,
                          const cdc::Vector3& dir, float strength);        // PDB: 0x004702f0
void FX_ProcessMessage(Instance* inst, uint32_t data);
void FX_Increase_Dirty(int a, int b, int c);

#endif // GAME_FX_H
