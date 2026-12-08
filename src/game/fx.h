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
struct ObjectEffectData;
struct AnimFxHeader;
struct IndexedFace;
struct _FX_PRIM_MIDVALUES;
struct FXMiniSystem;

struct FXVector3f {
    float x;
    float y;
    float z;
};

// PDB TI: 0x9c6d / size: 0xc0 (192 bytes)
struct _FX_PRIM {
    NodeType node;                 // 0x00
    unsigned int flags;            // 0x08
    uint16_t tpageid;              // 0x0c
    uint16_t tpageid_next;         // 0x0e
    cdc::Vector3 position;         // 0x10
    FXVector3f v0;                 // 0x20
    uint16_t timeToLive;           // 0x2c
    unsigned short flags2;         // 0x2e
    FXVector3f v1;                 // 0x30
    unsigned int color;            // 0x3c
    uint8_t subEmitterAnim;        // 0x40
    uint8_t subEmitterAnim2;       // 0x41
    uint16_t subEmitterBits;       // 0x42
    signed char aniTextureTimerCurrent; // 0x44
    uint8_t rest[0x7b];            // 0x45..0xbf
};
static_assert(sizeof(_FX_PRIM) == 0xc0, "_FX_PRIM size mismatch");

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
    uint16_t lifeTime;             // 0x0e
    unsigned short group_id;       // 0x10
    unsigned short pad_gen;        // 0x12
};
static_assert(sizeof(_FXGeneralEffect) == 0x14, "_FXGeneralEffect size mismatch");

// PDB TI: 0xbed6 / size: 0x44 (68 bytes)
struct _FXRibbon {
    _FXGeneralEffect header;       // 0x00 (note: pad_gen reused as diffTime)
    uint16_t numberVerts;          // 0x14
    uint16_t endIndex;             // 0x16
    cdc::Vector3* vertexPool;      // 0x18
    signed char startSegment;      // 0x1c
    signed char endSegment;        // 0x1d
    signed char pad;               // 0x1e
    signed char transparencyType;  // 0x1f
    unsigned int startColor;       // 0x20
    unsigned int endColor;         // 0x24
    uint16_t colorStepValue;       // 0x28
    uint16_t faceLifeTime;         // 0x2a
    uint16_t startFadeValue;       // 0x2c
    uint16_t fadeStep;             // 0x2e
    uint8_t rest[0x14];            // 0x30..0x43
};
static_assert(sizeof(_FXRibbon) == 0x44, "_FXRibbon size mismatch");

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

// PDB TI: 0xbe65 / size: 0xc0 (192 bytes)
struct _FXLightning {
    _FXGeneralEffect header;       // 0x00
    int diffTime;                  // 0x14
    uint16_t deg;                  // 0x18
    uint16_t deg_inc;              // 0x1a
    signed char has_start_offset;  // 0x1c
    signed char startSeg;          // 0x1d
    signed char has_end_offset;    // 0x1e
    signed char endSeg;            // 0x1f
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
    _FXGeneralEffect header;       // 0x00 (note: pad_gen is diffTime)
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
    uint8_t rotationData[8];       // 0xf0 (spriteRotation / threeDRotation)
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
    signed char pos_segment;       // 0xc4
    signed char matrix_segment;    // 0xc5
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

void FX_Init(_FXTracker* fxTracker);
void FX_Process(_FXTracker* fxTracker);
void FX_Relocate(const cdc::Vector3& offset);
_FX_PRIM* FX_GetPrim(_FXTracker* fxTracker);
_FX_MATRIX* FX_GetMatrix(_FXTracker* fxTracker);
void FX_DeletePrim(_FX_PRIM* prim, _FXTracker* fxTracker);
void FX_DeleteMatrix(_FX_MATRIX* mat, _FXTracker* fxTracker);

void FX_EndFXInstanceEffects(BaseInstance* instance, int waitFrames);
void FX_EndFXInstanceEffectsInstanceCleanup();
void FX_KillAttachedParticles(BaseInstance* instance);
void FX_KillAttachedParticlesInstanceCleanup();
void FX_KillCinematicParticles();
void FX_StartMonsterFlame(Instance* instance, int startSeg, int endSeg, int lifeTime);
void FX_EndMonsterFlame(Instance* instance);
void FX_StartWaterCurrent(Instance* instance, const cdc::Vector3& pos, const cdc::Vector3& dir, float strength);
void FX_EndWaterCurrent(Instance* instance);
void* FX_StartFXInstanceEffect(BaseInstance* instance, Object* object, ObjectEffectData* effectData, BaseInstance* host, int startFrame, short segment);
void FX_StartFXInstanceEffect(Instance* instance, AnimFxHeader* header, Model* host, int a, int b, uint8_t c);
void FX_StartInstanceEffect(Instance* instance, ObjectEffectData* effectData, void* unused, int one);
void FX_StopAllGlowEffects(BaseInstance* instance, int a, int b);
void FX_LeaveFootprint(cdc::Vector3* pos, cdc::Vector3* normal, float speedZ, IndexedFace* face, int bone);
void FX_ProcessMessage(Instance* inst, uint32_t data);
void FX_Increase_Dirty(int a, int b, int c);

void FX_ClearWeatherPrims();                         // PDB: 0x00436b50
_FX_PRIM* FX_GetWeatherPrim();                       // PDB: 0x00436da0
void FX_ContinueWeatherLightning(_FXGeneralEffect* fx, _FXTracker* fxTracker); // PDB: 0x00438450
void FX_ProcessWeather();                            // PDB: 0x00444b70
void FX_SetPrimSpatter(_FX_PRIM* prim, int flags);   // PDB: 0x00438940
void FX_PlaySoundStream(int soundID);                // PDB: 0x00438720

#endif // GAME_FX_H
