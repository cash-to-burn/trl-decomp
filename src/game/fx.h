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
    uint8_t rest[0x5c];            // 0x64..0xbf
};
static_assert(sizeof(_FXLightning) == 0xc0, "_FXLightning size mismatch");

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
    uint8_t rest[0x5a];            // 0xc6..0x11f
};
static_assert(sizeof(_FXBlastringEffect) == 0x120, "_FXBlastringEffect size mismatch");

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
