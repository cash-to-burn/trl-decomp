#include "game/fx.h"

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/List.h"
#include "game/fxdraw.h"
#include "game/obtable.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

// ============================================================================
// Minimal external types & helpers (linked from other modules or retail stubs)
// ============================================================================

struct FXModelVert {
    int16_t x;       // 0x00
    int16_t y;       // 0x02
    int16_t z;       // 0x04
    int8_t nx;       // 0x06
    int8_t ny;       // 0x07
    int8_t nz;       // 0x08
    uint8_t pad09;   // 0x09
    int16_t boneIdx; // 0x0a
    uint32_t pad0c;  // 0x0c
};
static_assert(sizeof(FXModelVert) == 0x10, "FXModelVert size mismatch");

struct FXModelFace {
    uint16_t v0;     // 0x00
    uint16_t v1;     // 0x02
    uint16_t v2;     // 0x04
    uint16_t flags;  // 0x06
};
static_assert(sizeof(FXModelFace) == 0x08, "FXModelFace size mismatch");

struct FXTexGroup {
    int count;       // 0x00
    int maxTex;      // 0x04
    int tpageids[1]; // 0x08
};

struct FXModelView {
    uint8_t pad00[0x10];     // 0x00
    float scaleX;            // 0x10
    float scaleY;            // 0x14
    float scaleZ;            // 0x18
    uint8_t pad1c[0x04];     // 0x1c
    int numVerts;            // 0x20
    FXModelVert* verts;      // 0x24
    uint8_t pad28[0x08];     // 0x28
    int numFaces;            // 0x30
    FXModelFace* faces;      // 0x34
    uint8_t pad38[0x14];     // 0x38
    FXTexGroup* texGroup;    // 0x4c
};

struct FXObjectView {
    uint8_t pad00[0x18];     // 0x00
    int16_t numModels;       // 0x18
    int16_t numAnims;        // 0x1a
    uint8_t pad1c[0x04];     // 0x1c
    FXModelView** modelList; // 0x20
    uint8_t pad24[0x0c];     // 0x24
    _GenericFXObject* gfxo;  // 0x30
    uint8_t pad34[0x14];     // 0x34
    const char* name;        // 0x48
};

struct FXBaseInstanceView {
    uint8_t pad00[0x04];     // 0x00
    uint32_t flags;          // 0x04
    uint32_t flags2;         // 0x08
    uint8_t pad0c[0x04];     // 0x0c
    cdc::Vector3 position;   // 0x10
    uint8_t pad20[0x60];     // 0x20
    cdc::Matrix* matrix;     // 0x80
    uint8_t pad84[0x10];     // 0x84
    FXObjectView* object;    // 0x94
    uint8_t pad98[0x18];     // 0x98
    int8_t currentModel;     // 0xb0
    uint8_t padb1[0x03];     // 0xb1
    int16_t fadeValue;       // 0xb4
    int16_t fadeTarget;      // 0xb6
    uint8_t padb8[0x10];     // 0xb8
    uint8_t* burnVerts;      // 0xc8
    uint8_t padcc[0x10];     // 0xcc
    int16_t streamUnitID;    // 0xdc
};

// ============================================================================
// Globals (retail game/fx.obj)
// ============================================================================

int FX_Frames = 0;                                // Retail 0x01081e78
static float s_fxFrameDelta = 1.0f;               // Retail 0x01082080
int FX_GeneralEffectsToDelete = 0;                // Retail 0x01088cc8
int16_t FX_Sun_Angle = 0;
float FX_Sun_Angle_Movement = 0.0f;
float FX_Sun_Angle_Speed = 0.0f;
int16_t FX_Sun_Angle_Target = 0;
float FX_Sun_Offset_X = 0.0f;
float FX_Sun_Offset_Y = 0.0f;
float FX_Sun_Offset_Z = 0.0f;
int16_t FX_Sun_Rotation = 0;

static const int kFXPrimPoolSize = 1024;
static const int kFXMatrixPoolSize = 32;
static const int kFXWeatherPoolSize = 512;

static _FX_PRIM_MIDVALUES s_primPoolMidValues[kFXPrimPoolSize];              // Retail 0x01082c88
static _FX_PRIM s_primPool[kFXPrimPoolSize];                                 // Retail 0x010907b0
static void (*s_fxprimProcessFuncs[kFXPrimPoolSize])(_FX_PRIM*, _FXTracker*); // Retail 0x01088d30
static _FX_MATRIX s_matrixPool[kFXMatrixPoolSize];                           // Retail 0x01089db0
static _FXTracker s_defaultFXTracker;                                        // Retail 0x0107f5f8

_FXTracker* gFXT = &s_defaultFXTracker;
_FXGeneralEffect* FX_GeneralEffectTracker = nullptr; // Retail 0x01089d30

// Weather globals
static _WeatherPrim s_weatherPrims[kFXWeatherPoolSize]; // Retail 0x0107f678
static uint32_t s_weatherBitmask[16];                   // Retail 0x01088c88
static int s_numSnowPrims = 0;                          // Retail 0x01089d80
static int s_numRainPrims = 0;                          // Retail 0x01089d84
static int s_snowRate = 0;                              // Retail 0x01089d34
static int s_rainRate = 0;                              // Retail 0x01089d38
static int s_windRate = 0;                              // Retail 0x01089d3c
static int s_rainLightningTimer = 0;                    // Retail 0x01089d40
static Level* s_weatherLevel __attribute__((unused)) = nullptr;                 // Retail 0x01089d44
static float s_windSpeed = 0.0f;                        // Retail 0x00f145cc
static float s_windAngle = 0.0f;                        // Retail 0x00f145d0
static float s_windVelX = 0.0f;                         // Retail 0x01089d8c
static float s_windVelY = 0.0f;                         // Retail 0x01089d90

// Soundstream globals
static int s_soundStreamHandle = 0;                     // Retail 0x01089d48
static int s_soundTimer = 0;                            // Retail 0x01089d60
static int s_soundMin = 0;                              // Retail 0x01089d64
static int s_soundRand = 0;                             // Retail 0x01089d68
static FXStreamList* s_soundList = nullptr;             // Retail 0x01089d70

// Misc FX globals
static uint32_t s_fxRandSeed = 1;                       // Retail 0x010e591c
static int s_footprintCharge = 0;                       // Retail 0x01089d74
static int s_footprintCount = 0;                        // Retail 0x01089d78
static int s_footprintLastTime = 0;                     // Retail 0x00f145c8
static int s_motionBlurEnabled = 0;
static cdc::Vector3 s_camPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);         // Retail 0x010fc5a0
static cdc::Matrix s_camMatrix;                         // Retail 0x010fc780

// ============================================================================
// Internal helpers (Procs 1..4, 71)
// ============================================================================

// Proc 1: Retail 0x004357a0 / PDB 0x004072f0 [LOC] FX_LoadAverageColI
static unsigned int FX_LoadAverageColI_Local(unsigned int col0, unsigned int col1, int factor)
{
    if (factor <= 0) {
        return col0;
    }
    if (factor >= 4096) {
        return col1;
    }
    const int inv = 4096 - factor;
    const uint32_t r0 = (col0 >> 0) & 0xffu;
    const uint32_t g0 = (col0 >> 8) & 0xffu;
    const uint32_t b0 = (col0 >> 16) & 0xffu;
    const uint32_t a0 = (col0 >> 24) & 0xffu;

    const uint32_t r1 = (col1 >> 0) & 0xffu;
    const uint32_t g1 = (col1 >> 8) & 0xffu;
    const uint32_t b1 = (col1 >> 16) & 0xffu;
    const uint32_t a1 = (col1 >> 24) & 0xffu;

    const uint32_t r = static_cast<uint32_t>((static_cast<int>(r0) * inv + static_cast<int>(r1) * factor) >> 12) & 0xffu;
    const uint32_t g = static_cast<uint32_t>((static_cast<int>(g0) * inv + static_cast<int>(g1) * factor) >> 12) & 0xffu;
    const uint32_t b = static_cast<uint32_t>((static_cast<int>(b0) * inv + static_cast<int>(b1) * factor) >> 12) & 0xffu;
    const uint32_t a = static_cast<uint32_t>((static_cast<int>(a0) * inv + static_cast<int>(a1) * factor) >> 12) & 0xffu;
    return r | (g << 8) | (b << 16) | (a << 24);
}

// Proc 2: PDB 0x00436ac0 Spline::AtEnd (inline helper for spline primitives)
struct FXSplineState {
    uint8_t pad00[0x08];
    int16_t curKey;
    int16_t numKeys;
    bool AtEnd() const { return curKey >= numKeys; }
};

// Proc 3: PDB 0x00436ae0 [LOC] FX_FadeColor
static unsigned int FX_FadeColor(unsigned int color, int fadeValue)
{
    if (fadeValue <= 0) {
        return color;
    }
    if (fadeValue >= 4096) {
        return 0;
    }
    const int scale = 4096 - fadeValue;
    const uint32_t r = ((((color >> 0) & 0xffu) * static_cast<uint32_t>(scale)) >> 12) & 0xffu;
    const uint32_t g = ((((color >> 8) & 0xffu) * static_cast<uint32_t>(scale)) >> 12) & 0xffu;
    const uint32_t b = ((((color >> 16) & 0xffu) * static_cast<uint32_t>(scale)) >> 12) & 0xffu;
    const uint32_t a = ((((color >> 24) & 0xffu) * static_cast<uint32_t>(scale)) >> 12) & 0xffu;
    return r | (g << 8) | (b << 16) | (a << 24);
}

// Proc 4: PDB 0x00436b30 [LOC] MATH3D_rand
static int MATH3D_rand()
{
    s_fxRandSeed = s_fxRandSeed * 0x41c64e6du + 0x3039u;
    return static_cast<int>((s_fxRandSeed >> 16) & 0x7fffu);
}

// Proc 71: PDB 0x00439ee0 cdc::Abs<short>
static inline int16_t FX_AbsShort(int16_t v)
{
    return (v < 0) ? static_cast<int16_t>(-v) : v;
}

static inline void FX_FreeWeatherPrim(_WeatherPrim* prim)
{
    if (!prim) {
        return;
    }
    const ptrdiff_t idx = prim - s_weatherPrims;
    if (idx < 0 || idx >= kFXWeatherPoolSize) {
        return;
    }
    s_weatherBitmask[idx >> 5] &= ~(1u << (idx & 31));
    prim->lifetime = 0;
}

static inline cdc::Vector3 FX_TransformPoint(const cdc::Matrix& m, const cdc::Vector3& v)
{
    return cdc::Vector3::Make(
        m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z + m.col3.x,
        m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z + m.col3.y,
        m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z + m.col3.z);
}

static inline cdc::Vector3 FX_TransformNormal(const cdc::Matrix& m, const cdc::Vector3& v)
{
    return cdc::Vector3::Make(
        m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z,
        m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z,
        m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z);
}

// ============================================================================
// Pool & Tracker Core (Procs 5..27)
// ============================================================================

// Proc 5: Retail 0x00435890 / PDB 0x00436b50
void FX_ClearWeatherPrims()
{
    std::memset(s_weatherPrims, 0, sizeof(s_weatherPrims));
    std::memset(s_weatherBitmask, 0, sizeof(s_weatherBitmask));
    s_numSnowPrims = 0;
    s_numRainPrims = 0;
    s_snowRate = 0;
    s_rainRate = 0;
    s_windRate = 0;
    s_rainLightningTimer = 0;
    s_windSpeed = 0.0f;
    s_windAngle = 0.0f;
    s_windVelX = 0.0f;
    s_windVelY = 0.0f;
}

// Proc 6: Retail 0x00435910 / PDB 0x00436bd0
void FX_Init(_FXTracker* fxTracker)
{
    if (!fxTracker) {
        fxTracker = &s_defaultFXTracker;
    }
    std::memset(fxTracker, 0, sizeof(_FXTracker));
    gFXT = fxTracker;

    fxTracker->primPoolMidValues = s_primPoolMidValues;
    fxTracker->primPool = s_primPool;
    fxTracker->fxprim_process_funcs = s_fxprimProcessFuncs;
    fxTracker->matrixPool = s_matrixPool;

    for (int i = 0; i < 4; ++i) {
        fxTracker->MiniSystems[i] = nullptr;
    }

    fxTracker->usedPrimList.prev = nullptr;
    fxTracker->usedPrimList.next = nullptr;
    fxTracker->usedPrimListSprite.prev = nullptr;
    fxTracker->usedPrimListSprite.next = nullptr;
    fxTracker->usedPrimListModel.prev = nullptr;
    fxTracker->usedPrimListModel.next = nullptr;
    fxTracker->freePrimList.prev = nullptr;
    fxTracker->freePrimList.next = nullptr;
    fxTracker->FX_LastUsedPrim = nullptr;
    fxTracker->usedMatrixList.prev = nullptr;
    fxTracker->usedMatrixList.next = nullptr;
    fxTracker->freeMatrixList.prev = nullptr;
    fxTracker->freeMatrixList.next = nullptr;

    std::memset(s_primPool, 0, sizeof(s_primPool));
    std::memset(s_primPoolMidValues, 0, sizeof(s_primPoolMidValues));
    std::memset(s_fxprimProcessFuncs, 0, sizeof(s_fxprimProcessFuncs));
    std::memset(s_matrixPool, 0, sizeof(s_matrixPool));

    for (int i = 0; i < kFXPrimPoolSize; ++i) {
        s_primPool[i].primNumber = static_cast<int16_t>(i);
        s_primPool[i].slavePrimNumber = -1;
        LIST_InsertFunc(&fxTracker->freePrimList, &s_primPool[i].node);
    }

    for (int i = 0; i < kFXMatrixPoolSize; ++i) {
        s_matrixPool[i].lwTransform.Identity();
        LIST_InsertFunc(&fxTracker->freeMatrixList, &s_matrixPool[i].node);
    }

    FX_GeneralEffectTracker = nullptr;
    FX_GeneralEffectsToDelete = 0;
    FX_Frames = 0;
    s_fxFrameDelta = 1.0f;
    s_soundStreamHandle = 0;
    s_soundTimer = 0;
    s_soundList = nullptr;
    s_footprintCharge = 0;
    s_footprintCount = 0;
    s_footprintLastTime = 0;
    FX_ClearWeatherPrims();
}

// Proc 7: Retail 0x00435ae0 / PDB 0x00436da0
_WeatherPrim* FX_GetWeatherPrim()
{
    for (int word = 0; word < 16; ++word) {
        const uint32_t mask = s_weatherBitmask[word];
        if (mask != 0xffffffffu) {
            for (int bit = 0; bit < 32; ++bit) {
                if ((mask & (1u << bit)) == 0) {
                    s_weatherBitmask[word] |= (1u << bit);
                    _WeatherPrim* prim = &s_weatherPrims[(word << 5) | bit];
                    std::memset(prim, 0, sizeof(_WeatherPrim));
                    return prim;
                }
            }
        }
    }
    return nullptr;
}

// Proc 8: Retail 0x00435b80 / PDB 0x00436e40
void FX_ReleaseSlavePrims(_FX_PRIM* fxPrim, _FXTracker* fxTracker)
{
    if (!fxPrim || !fxTracker || !fxTracker->primPool) {
        return;
    }
    int16_t slaveIdx = fxPrim->slavePrimNumber;
    fxPrim->slavePrimNumber = -1;
    while (slaveIdx >= 0 && slaveIdx < kFXPrimPoolSize) {
        _FX_PRIM* slave = &fxTracker->primPool[slaveIdx];
        int16_t nextIdx = slave->slavePrimNumber;
        slave->slavePrimNumber = -1;
        slave->timeToLive = 0;
        FX_Die(slave, fxTracker);
        slaveIdx = nextIdx;
    }
}

// Proc 9: Retail 0x00435be0 / PDB 0x00436ea0
void FX_Launch_SubEmitter(_FX_PRIM* fxPrim, int subIndex)
{
    if (!fxPrim || !fxPrim->subEmitterObject) {
        return;
    }
    const uint16_t bits = fxPrim->subEmitterBits;
    const uint8_t animIdx = (subIndex == 0) ? fxPrim->subEmitterAnim : fxPrim->subEmitterAnim2;
    const uint8_t subType = (subIndex == 0)
        ? static_cast<uint8_t>((bits >> 3) & 0x7u)
        : static_cast<uint8_t>((bits >> 9) & 0x7u);

    if (subType == 0) {
        ObjectEffectData effectData;
        effectData.effectNumber = animIdx;
        effectData.modifierList[0] = 0;
        effectData.modifierList[1] = 0;
        effectData.modifierList[2] = 0;
        FX_StartFXInstanceEffect(
            fxPrim->subEmitterLinkedInstance ? fxPrim->subEmitterLinkedInstance : fxPrim->attach_fxInstance,
            fxPrim->subEmitterObject,
            &effectData,
            fxPrim->attach_fxInstance,
            0,
            fxPrim->segment);
    } else if (subType == 1) {
        FX_SpawnInstance(
            fxPrim->subEmitterLinkedInstance ? fxPrim->subEmitterLinkedInstance : fxPrim->attach_fxInstance,
            fxPrim->subEmitterObject,
            static_cast<int>(animIdx),
            static_cast<int>(fxPrim->segment));
    }
}

// Proc 10: Retail 0x00435d80 / PDB 0x00437040
void FX_Die(_FX_PRIM* fxPrim, _FXTracker* fxTracker)
{
    if (!fxPrim || !fxTracker) {
        return;
    }
    if (fxPrim->slavePrimNumber >= 0) {
        FX_ReleaseSlavePrims(fxPrim, fxTracker);
    }
    if ((fxPrim->flags & 0x00000400u) != 0 && fxPrim->ptrs.matrix) {
        FX_DeleteMatrix(fxPrim->ptrs.matrix, fxTracker);
        fxPrim->ptrs.matrix = nullptr;
    }
    if (fxTracker->FX_LastUsedPrim == fxPrim) {
        fxTracker->FX_LastUsedPrim = nullptr;
    }
    if (fxPrim->primNumber >= 0 && fxPrim->primNumber < kFXPrimPoolSize && fxTracker->fxprim_process_funcs) {
        fxTracker->fxprim_process_funcs[fxPrim->primNumber] = nullptr;
    }
    LIST_DeleteFunc(&fxPrim->node);
    LIST_InsertFunc(&fxTracker->freePrimList, &fxPrim->node);
}

// Proc 11: Retail 0x00435de0 / PDB 0x004370a0
void FX_DieProcessSubemitter(_FX_PRIM* fxPrim, _FXTracker* fxTracker)
{
    if (!fxPrim) {
        return;
    }
    if (fxPrim->subEmitterObject) {
        if ((fxPrim->flags2 & 0x0004u) != 0) {
            FX_Launch_SubEmitter(fxPrim, 0);
        }
        if ((fxPrim->flags2 & 0x0008u) != 0) {
            FX_Launch_SubEmitter(fxPrim, 1);
        }
    }
    FX_Die(fxPrim, fxTracker);
}

// Proc 12: Retail 0x00435e40 / PDB 0x00437100
_FX_PRIM* FX_GetPrim(_FXTracker* fxTracker)
{
    if (!fxTracker) {
        return nullptr;
    }
    NodeType* node = fxTracker->freePrimList.next;
    if (!node) {
        return nullptr;
    }
    LIST_DeleteFunc(node);
    LIST_InsertFunc(&fxTracker->usedPrimList, node);
    _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(node);
    const int16_t savedNum = prim->primNumber;
    std::memset(reinterpret_cast<uint8_t*>(prim) + sizeof(NodeType), 0, sizeof(_FX_PRIM) - sizeof(NodeType));
    prim->primNumber = savedNum;
    prim->slavePrimNumber = -1;
    if (savedNum >= 0 && savedNum < kFXPrimPoolSize && fxTracker->fxprim_process_funcs) {
        fxTracker->fxprim_process_funcs[savedNum] = nullptr;
    }
    fxTracker->FX_LastUsedPrim = prim;
    return prim;
}

_FX_MATRIX* FX_GetMatrix(_FXTracker* fxTracker)
{
    if (!fxTracker || !fxTracker->freeMatrixList.next) {
        return nullptr;
    }
    NodeType* node = fxTracker->freeMatrixList.next;
    LIST_DeleteFunc(node);
    LIST_InsertFunc(&fxTracker->usedMatrixList, node);
    _FX_MATRIX* mat = reinterpret_cast<_FX_MATRIX*>(node);
    mat->flags = 0;
    mat->lwTransform.Identity();
    return mat;
}

void FX_DeletePrim(_FX_PRIM* prim, _FXTracker* fxTracker)
{
    FX_Die(prim, fxTracker);
}

void FX_DeleteMatrix(_FX_MATRIX* mat, _FXTracker* fxTracker)
{
    if (!mat || !fxTracker) {
        return;
    }
    LIST_DeleteFunc(&mat->node);
    LIST_InsertFunc(&fxTracker->freeMatrixList, &mat->node);
}

// Proc 13: Retail 0x00435ed0 / PDB 0x00437190
void FX_CheckDumpedTexturePointers(int* texList)
{
    if (!texList || !gFXT) {
        return;
    }
    NodeType* lists[3] = {
        &gFXT->usedPrimList,
        &gFXT->usedPrimListSprite,
        &gFXT->usedPrimListModel
    };
    for (int l = 0; l < 3; ++l) {
        NodeType* cur = lists[l]->next;
        while (cur) {
            NodeType* next = cur->next;
            _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
            if (prim->aniTpageid == texList) {
                FX_Die(prim, gFXT);
            }
            cur = next;
        }
    }

    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->effectType == 0x80) {
            FXParticleGen* gen = reinterpret_cast<FXParticleGen*>(eff);
            if (gen->aniTpageid == texList || gen->spatterTpageid == texList) {
                FX_DeleteGeneralEffect(eff);
            }
        } else if (eff->effectType == 0x82) {
            FXGlowEffect* glow = reinterpret_cast<FXGlowEffect*>(eff);
            if (glow->aniTpageid == texList) {
                FX_DeleteGeneralEffect(eff);
            }
        } else if (eff->effectType == 0x83) {
            _FXLightning* lgt = reinterpret_cast<_FXLightning*>(eff);
            if (lgt->begin_core_texturelist == texList ||
                lgt->end_core_texturelist == texList ||
                lgt->main_core_texturelist == texList ||
                lgt->begin_glow_texturelist == texList ||
                lgt->end_glow_texturelist == texList ||
                lgt->main_glow_texturelist == texList) {
                FX_DeleteGeneralEffect(eff);
            }
        }
        eff = eff->next;
    }
}

// Proc 14: Retail 0x00435fc0 / PDB 0x00437280
void FX_CheckDumpedModels(Model* model)
{
    if (!model || !gFXT) {
        return;
    }
    NodeType* cur = gFXT->usedPrimListModel.next;
    while (cur) {
        NodeType* next = cur->next;
        _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
        if (prim->ptrs.model == model) {
            FX_Die(prim, gFXT);
        }
        cur = next;
    }

    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->effectType == 0x80) {
            FXParticleGen* gen = reinterpret_cast<FXParticleGen*>(eff);
            if (gen->particleModel == model) {
                FX_DeleteGeneralEffect(eff);
            }
        }
        eff = eff->next;
    }
}

// Proc 15: Retail 0x00436070 / PDB 0x00437330
void FX_DumpedTpageid(int tpageid)
{
    if (!gFXT) {
        return;
    }
    NodeType* lists[3] = {
        &gFXT->usedPrimList,
        &gFXT->usedPrimListSprite,
        &gFXT->usedPrimListModel
    };
    for (int l = 0; l < 3; ++l) {
        NodeType* cur = lists[l]->next;
        while (cur) {
            NodeType* next = cur->next;
            _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
            if (prim->tpageid == tpageid || prim->tpageid_next == tpageid || prim->spatter_tpageid == tpageid) {
                FX_Die(prim, gFXT);
            }
            cur = next;
        }
    }

    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->effectType == 0x80) {
            FXParticleGen* gen = reinterpret_cast<FXParticleGen*>(eff);
            if (gen->tpageid == tpageid) {
                FX_DeleteGeneralEffect(eff);
            }
        } else if (eff->effectType == 0x81) {
            _FXRibbon* rib = reinterpret_cast<_FXRibbon*>(eff);
            if (static_cast<int>(rib->tpageid) == tpageid) {
                FX_DeleteGeneralEffect(eff);
            }
        } else if (eff->effectType == 0x82) {
            FXGlowEffect* glow = reinterpret_cast<FXGlowEffect*>(eff);
            if (glow->tpageid == tpageid) {
                FX_DeleteGeneralEffect(eff);
            }
        } else if (eff->effectType == 0x83) {
            _FXLightning* lgt = reinterpret_cast<_FXLightning*>(eff);
            if (lgt->tpageid == tpageid || lgt->glow_tpageid == tpageid) {
                FX_DeleteGeneralEffect(eff);
            }
        } else if (eff->effectType == 0x84) {
            _FXBlastringEffect* br = reinterpret_cast<_FXBlastringEffect*>(eff);
            if (br->tpageid == tpageid) {
                FX_DeleteGeneralEffect(eff);
            }
        }
        eff = eff->next;
    }
}

// Proc 16: Retail 0x00436110 / PDB 0x004373d0
void FX_CheckDumpedTpageids(Object* object)
{
    if (!object) {
        return;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->modelList) {
        return;
    }
    for (int m = 0; m < obj->numModels; ++m) {
        FXModelView* mdl = obj->modelList[m];
        if (!mdl) {
            continue;
        }
        FX_CheckDumpedModels(reinterpret_cast<Model*>(mdl));
        if (mdl->texGroup && mdl->texGroup->count > 0) {
            FX_CheckDumpedTexturePointers(mdl->texGroup->tpageids);
            for (int t = 0; t < mdl->texGroup->maxTex; ++t) {
                FX_DumpedTpageid(mdl->texGroup->tpageids[t]);
            }
        }
    }
}

// Proc 17: Retail 0x00436210 / PDB 0x004374e0
void FX_KillAttachedThreeDParticles(BaseInstance* instance)
{
    if (!instance || !gFXT) {
        return;
    }
    NodeType* cur = gFXT->usedPrimListModel.next;
    while (cur) {
        NodeType* next = cur->next;
        _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
        if (prim->attach_fxInstance == instance || prim->subEmitterLinkedInstance == instance) {
            FX_Die(prim, gFXT);
        }
        cur = next;
    }
}

// Proc 18: Retail 0x00436290 / PDB 0x00437560
void FX_KillAttachedParticles(BaseInstance* instance)
{
    if (!instance || !gFXT) {
        return;
    }
    NodeType* lists[3] = {
        &gFXT->usedPrimList,
        &gFXT->usedPrimListSprite,
        &gFXT->usedPrimListModel
    };
    for (int l = 0; l < 3; ++l) {
        NodeType* cur = lists[l]->next;
        while (cur) {
            NodeType* next = cur->next;
            _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
            if (prim->attach_fxInstance == instance) {
                prim->attach_fxInstance = nullptr;
                if ((prim->flags & 0x00001000u) != 0) {
                    FX_Die(prim, gFXT);
                }
            } else if (prim->subEmitterLinkedInstance == instance) {
                prim->subEmitterLinkedInstance = nullptr;
            }
            cur = next;
        }
    }
}

// Proc 19: Retail 0x004363b0 / PDB 0x00437680
void FX_KillAttachedParticlesInstanceCleanup()
{
    if (!gFXT) {
        return;
    }
    NodeType* lists[3] = {
        &gFXT->usedPrimList,
        &gFXT->usedPrimListSprite,
        &gFXT->usedPrimListModel
    };
    for (int l = 0; l < 3; ++l) {
        NodeType* cur = lists[l]->next;
        while (cur) {
            NodeType* next = cur->next;
            _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
            if (prim->attach_fxInstance) {
                const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(prim->attach_fxInstance);
                if ((inst->flags & 0x00000020u) != 0) {
                    prim->attach_fxInstance = nullptr;
                    if ((prim->flags & 0x00001000u) != 0) {
                        FX_Die(prim, gFXT);
                    }
                }
            }
            if (prim->subEmitterLinkedInstance) {
                const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(prim->subEmitterLinkedInstance);
                if ((inst->flags & 0x00000020u) != 0) {
                    prim->subEmitterLinkedInstance = nullptr;
                }
            }
            cur = next;
        }
    }
}

// Proc 20: Retail 0x00436580 / PDB 0x00437850
void FX_KillCinematicParticles()
{
    if (!gFXT) {
        return;
    }
    NodeType* lists[3] = {
        &gFXT->usedPrimList,
        &gFXT->usedPrimListSprite,
        &gFXT->usedPrimListModel
    };
    for (int l = 0; l < 3; ++l) {
        NodeType* cur = lists[l]->next;
        while (cur) {
            NodeType* next = cur->next;
            _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
            if ((prim->flags2 & 0x0080u) != 0) {
                FX_Die(prim, gFXT);
            }
            cur = next;
        }
    }

    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if ((eff->group_id & 0x8000u) != 0) {
            FX_DeleteGeneralEffect(eff);
        }
        eff = eff->next;
    }
}

// Proc 21: Retail 0x00436670 / PDB 0x00437940
void FX_KillParticlesByPrimGroupID(int primGroupID)
{
    if (!gFXT) {
        return;
    }
    NodeType* lists[3] = {
        &gFXT->usedPrimList,
        &gFXT->usedPrimListSprite,
        &gFXT->usedPrimListModel
    };
    for (int l = 0; l < 3; ++l) {
        NodeType* cur = lists[l]->next;
        while (cur) {
            NodeType* next = cur->next;
            _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
            if (static_cast<int>(prim->primGroupID) == primGroupID) {
                FX_Die(prim, gFXT);
            }
            cur = next;
        }
    }
}

// Proc 22: Retail 0x00436700 / PDB 0x004379d0
void FX_KillAllParticles()
{
    if (!gFXT) {
        return;
    }
    NodeType* lists[3] = {
        &gFXT->usedPrimList,
        &gFXT->usedPrimListSprite,
        &gFXT->usedPrimListModel
    };
    for (int l = 0; l < 3; ++l) {
        NodeType* cur = lists[l]->next;
        while (cur) {
            NodeType* next = cur->next;
            FX_Die(reinterpret_cast<_FX_PRIM*>(cur), gFXT);
            cur = next;
        }
    }
}

// Proc 23: Retail 0x004367f0 / PDB 0x00437ac0
void FX_DrawWeather()
{
    if (s_numSnowPrims > 0) {
        FXDRAW_DrawSnow();
    }
    if (s_numRainPrims > 0) {
        FXDRAW_DrawRain();
    }
}

// Proc 24: Retail 0x00436820 / PDB 0x00437af0
void FX_DrawModelParticleList()
{
    if (!gFXT || !gFXT->usedPrimListModel.next) {
        return;
    }
    NodeType* cur = gFXT->usedPrimListModel.next;
    while (cur) {
        _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
        (void)prim;
        cur = cur->next;
    }
}

// Proc 25: Retail 0x00436840 / PDB 0x00437b10
void FX_Sprite_Insert(NodeType* list, _FX_PRIM* fxPrim)
{
    if (!list || !fxPrim) {
        return;
    }
    LIST_DeleteFunc(&fxPrim->node);
    LIST_InsertFunc(list, &fxPrim->node);
}

// Proc 26: Retail 0x00436870 / PDB 0x00437b40
int* FX_GetAnimatedTexturePtr(Object* object, int model, int texture)
{
    if (!object) {
        return nullptr;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (model < 0 || model >= obj->numModels || !obj->modelList) {
        return nullptr;
    }
    FXModelView* mdl = obj->modelList[model];
    if (!mdl || !mdl->texGroup || mdl->texGroup->count == 0) {
        return nullptr;
    }
    if (texture < 0 || texture >= mdl->texGroup->maxTex) {
        return nullptr;
    }
    return &mdl->texGroup->tpageids[texture];
}

// Proc 27: Retail 0x004368f0 / PDB 0x00437bc0
int FX_GetAnimatedTextureID(Object* object, int model, int texture)
{
    if (!object) {
        return 0;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (model < 0 || model >= obj->numModels || !obj->modelList) {
        return 0;
    }
    FXModelView* mdl = obj->modelList[model];
    if (!mdl || !mdl->texGroup || mdl->texGroup->count == 0) {
        return 0;
    }
    if (texture < 0 || texture >= mdl->texGroup->maxTex) {
        return 0;
    }
    return mdl->texGroup->tpageids[texture];
}

// Link-compatibility wrapper for fxdraw.cpp (which references 0x004368f0 as FX_GetTexture)
int FX_GetTexture(Object* obj, int modelIdx, int texIdx)
{
    return FX_GetAnimatedTextureID(obj, modelIdx, texIdx);
}

// ============================================================================
// Ribbon & Mid-Value Primitives (Procs 28..31)
// ============================================================================

// Proc 28: Retail 0x00436970 / PDB 0x00437c40 [LOC] FX_RibbonPrimProcess
static void FX_RibbonPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker)
{
    if (!fxPrim) {
        return;
    }
    const int frames = FX_Frames;
    fxPrim->timeToLive = static_cast<int16_t>(fxPrim->timeToLive - frames);
    if (fxPrim->timeToLive <= 0) {
        FX_Die(fxPrim, fxTracker);
        return;
    }

    int fadeLoops = frames;
    if (fadeLoops > 0) {
        for (int f = 0; f < fadeLoops; ++f) {
            for (int i = 0; i < 2; ++i) {
                fxPrim->fadeValue[i] = static_cast<int16_t>(fxPrim->fadeValue[i] + fxPrim->fadeStep);
                if (fxPrim->fadeValue[i] > 0x2000) {
                    fxPrim->fadeValue[i] = 0x2000;
                }
            }
        }
    }

    int colorFade = fxPrim->colorFadeValue;
    int secondFade = fxPrim->secondColorFadeValue;
    if (frames != 0) {
        const int delta = static_cast<int>(fxPrim->colorFadeStep) * frames;
        colorFade += delta;
        secondFade += delta;
    }
    if (colorFade > 0x2000) {
        colorFade = 0x2000;
    }
    if (secondFade > 0x2000) {
        secondFade = 0x2000;
    }
    fxPrim->colorFadeValue = static_cast<int16_t>(colorFade);
    fxPrim->secondColorFadeValue = static_cast<int16_t>(secondFade);

    if ((fxPrim->flags & 0x00000800u) != 0) {
        const int factor = 0x1000 - (colorFade / 2);
        fxPrim->color = FX_LoadAverageColI_Local(fxPrim->startColor, fxPrim->endColor, factor);
    }
}

// Proc 29: Retail 0x00436a50 / PDB 0x00437d20
void FX_SLERP2(cdc::Vector3* v0, cdc::Vector3* v1, cdc::Vector3* out, float t)
{
    if (!v0 || !v1 || !out) {
        return;
    }
    const float inv = 1.0f - t;
    out->x = v0->x * inv + v1->x * t;
    out->y = v0->y * inv + v1->y * t;
    out->z = v0->z * inv + v1->z * t;
}

// Proc 30: Retail 0x00436bc0 / PDB 0x00437e90
_FX_PRIM* FX_MakeRibbonPrim(_FXRibbon* ribbon, _FXTracker* fxTracker,
                            cdc::Vector3* p0, cdc::Vector3* p1,
                            cdc::Vector3* p2, cdc::Vector3* p3)
{
    if (!ribbon || !fxTracker) {
        return nullptr;
    }
    _FX_PRIM* prim = FX_GetPrim(fxTracker);
    if (!prim) {
        return nullptr;
    }

    prim->v0.x = p0->x;
    prim->v0.y = p0->y;
    prim->v0.z = p0->z;

    prim->v1.x = p1->x;
    prim->v1.y = p1->y;
    prim->v1.z = p1->z;

    prim->v2.x = p2->x;
    prim->v2.y = p2->y;
    prim->v2.z = p2->z;

    prim->v3.x = p3->x;
    prim->v3.y = p3->y;
    prim->v3.z = p3->z;

    prim->position.x = (p0->x + p1->x + p2->x + p3->x) * 0.25f;
    prim->position.y = (p0->y + p1->y + p2->y + p3->y) * 0.25f;
    prim->position.z = (p0->z + p1->z + p2->z + p3->z) * 0.25f;

    prim->timeToLive = ribbon->faceLifeTime;
    prim->startColor = ribbon->startColor;
    prim->endColor = ribbon->endColor;
    prim->color = ribbon->startColor;
    prim->colorFadeValue = 0;
    prim->secondColorFadeValue = 0;
    prim->colorFadeStep = ribbon->colorStepValue;
    prim->fadeValue[0] = ribbon->lastStartFadeValue;
    prim->fadeValue[1] = ribbon->startFadeValue;
    prim->fadeStep = ribbon->fadeStep;
    prim->tpageid = static_cast<int16_t>(ribbon->tpageid);
    prim->predator_offset = static_cast<int8_t>(ribbon->predator_offset);
    prim->flags = 0x00000802u;
    if (ribbon->transparencyType == 1) {
        prim->flags |= 0x00000020u;
    } else if (ribbon->transparencyType == 2) {
        prim->flags |= 0x00000040u;
    }

    if (prim->primNumber >= 0 && prim->primNumber < kFXPrimPoolSize && fxTracker->fxprim_process_funcs) {
        fxTracker->fxprim_process_funcs[prim->primNumber] = FX_RibbonPrimProcess;
    }
    ribbon->last_prim = prim;
    return prim;
}

// Proc 31: Retail 0x00436dd0 / PDB 0x004380a0
void FX_SwitchToNextMidValue(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int nextIdx)
{
    if (!fxPrim || !fxTracker || !fxTracker->primPoolMidValues) {
        return;
    }
    if (fxPrim->primNumber < 0 || fxPrim->primNumber >= kFXPrimPoolSize) {
        return;
    }
    if (nextIdx < 0 || nextIdx >= 2) {
        return;
    }
    const _FX_PRIM_MIDVALUES& mv = fxTracker->primPoolMidValues[fxPrim->primNumber];
    fxPrim->startColor = fxPrim->endColor;
    fxPrim->endColor = mv.colorList[nextIdx];
    fxPrim->colorFadeValue = 0;
    fxPrim->colorFadeStep = mv.colorFadeStepList[nextIdx];
    fxPrim->scale_speed = mv.scaleSpeedList[nextIdx];

    fxPrim->flags &= ~0x00000060u;
    if (mv.transparencyList[nextIdx] == 1) {
        fxPrim->flags |= 0x00000020u;
    } else if (mv.transparencyList[nextIdx] == 2) {
        fxPrim->flags |= 0x00000040u;
    }
}

// ============================================================================
// Weather, Wind & Soundstreams (Procs 32..40)
// ============================================================================

// Proc 32: Retail 0x00436f00 / PDB 0x004381d0 [LOC] FX_GetRandomScreenPtSnowf
static void FX_GetRandomScreenPtSnowf(cdc::Vector3* outPt, float zDist)
{
    if (!outPt) {
        return;
    }
    const float rx = static_cast<float>((MATH3D_rand() & 0x3ff) - 512);
    const float ry = static_cast<float>((MATH3D_rand() & 0x1ff) - 256);
    outPt->x = rx;
    outPt->y = ry;
    outPt->z = zDist;
}

// Proc 33: Retail 0x00436fa0 / PDB 0x00438270 [LOC] FX_SnowFXScale
static void FX_SnowFXScale(_WeatherPrim* prim)
{
    if (!prim) {
        return;
    }
    const uint8_t cfg = static_cast<uint8_t>(prim->configuration & 0x7u);
    const uint8_t scale = static_cast<uint8_t>(4u + cfg * 2u);
    prim->xscale = scale;
    prim->yscale = scale;
}

// Proc 34: Retail 0x00437020 / PDB 0x004382f0
void FX_UpdateWind()
{
    if (s_windRate <= 0) {
        s_windSpeed = 0.0f;
        s_windVelX = 0.0f;
        s_windVelY = 0.0f;
        return;
    }
    const float targetSpeed = static_cast<float>(s_windRate) * 0.25f;
    s_windSpeed += (targetSpeed - s_windSpeed) * 0.05f;
    s_windAngle += 0.005f * s_fxFrameDelta;
    s_windVelX = std::cos(s_windAngle) * s_windSpeed;
    s_windVelY = std::sin(s_windAngle) * s_windSpeed;
}

// Proc 35: Retail 0x00437180 / PDB 0x00438450
void FX_ContinueWeatherLightning(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    fx->lifeTime = static_cast<int16_t>(fx->lifeTime - FX_Frames);
    if (fx->lifeTime <= 0) {
        fx->lifeTime = 0;
        FX_DeleteGeneralEffect(fx);
    }
}

// Proc 36: Retail 0x004372b0 / PDB 0x00438580
void FX_RainPrimProcess(_WeatherPrim* prim)
{
    if (!prim) {
        return;
    }
    const int frames = FX_Frames;
    prim->x = static_cast<int16_t>(prim->x + prim->xvel * frames + static_cast<int>(s_windVelX));
    prim->y = static_cast<int16_t>(prim->y + prim->yvel * frames + static_cast<int>(s_windVelY));
    prim->z = static_cast<int16_t>(prim->z + prim->zvel * frames);
    prim->lifetime = static_cast<int16_t>(prim->lifetime - frames);

    if (prim->lifetime <= 0 || prim->z <= prim->floorz) {
        FX_FreeWeatherPrim(prim);
        if (s_numRainPrims > 0) {
            --s_numRainPrims;
        }
    }
}

// Proc 37: Retail 0x004373c0 / PDB 0x00438690
void FX_CreateSoundStream(FXStreamList* list, int minTime, int randTime)
{
    s_soundList = list;
    s_soundMin = minTime;
    s_soundRand = randTime;
    if (randTime > 0) {
        s_soundTimer = minTime + (MATH3D_rand() % randTime);
    } else {
        s_soundTimer = minTime;
    }
}

// Proc 38: Retail 0x00437450 / PDB 0x00438720
void FX_PlaySoundStream(int soundID)
{
    s_soundStreamHandle = soundID;
}

// Proc 39: Retail 0x00437460 / PDB 0x00438730
void FX_ContinueRandomSoundstreams()
{
    if (!s_soundList || s_soundList->numStreams <= 0) {
        return;
    }
    s_soundTimer -= FX_Frames;
    if (s_soundTimer <= 0) {
        const int idx = MATH3D_rand() % s_soundList->numStreams;
        FX_PlaySoundStream(idx);
        if (s_soundRand > 0) {
            s_soundTimer = s_soundMin + (MATH3D_rand() % s_soundRand);
        } else {
            s_soundTimer = s_soundMin;
        }
    }
}

// Proc 40: Retail 0x004375c0 / PDB 0x00438890
void FX_StartRandomSoundstreams(FXStreamList* list, int minTime, int randTime)
{
    FX_CreateSoundStream(list, minTime, randTime);
}

// ============================================================================
// Spatter, Camera Matrix & General Effect Lifecycle (Procs 41..55)
// ============================================================================

// Proc 41: Retail 0x00437670 / PDB 0x00438940
void FX_SetPrimSpatter(_FX_PRIM* prim, int flags)
{
    if (!prim) {
        return;
    }
    prim->flags |= static_cast<unsigned int>(flags);
    if (prim->spatter_tpageid != 0) {
        prim->tpageid = prim->spatter_tpageid;
    }
    if (prim->spatter_lifetime != 0) {
        prim->timeToLive = static_cast<int16_t>(prim->spatter_lifetime);
    }
    prim->Vel.x = 0.0f;
    prim->Vel.y = 0.0f;
    prim->Vel.z = 0.0f;
    prim->Accl.x = 0.0f;
    prim->Accl.y = 0.0f;
    prim->Accl.z = 0.0f;
}

// Proc 42: Retail 0x004377f0 / PDB 0x00438ac0
void FX_GetCameraPointingMatrix(cdc::Matrix* outMat, const cdc::Vector3* pos)
{
    if (!outMat || !pos) {
        return;
    }
    cdc::Vector3 fwd = cdc::Vector3::Make(s_camPos.x - pos->x, s_camPos.y - pos->y, s_camPos.z - pos->z);
    const float lenSq = fwd.x * fwd.x + fwd.y * fwd.y + fwd.z * fwd.z;
    if (lenSq > 1e-6f) {
        const float invLen = 1.0f / std::sqrt(lenSq);
        fwd.x *= invLen;
        fwd.y *= invLen;
        fwd.z *= invLen;
    } else {
        fwd = cdc::Vector3::Make(0.0f, 1.0f, 0.0f);
    }

    cdc::Vector3 up = cdc::Vector3::Make(0.0f, 0.0f, 1.0f);
    cdc::Vector3 right = cdc::Vector3::Make(
        up.y * fwd.z - up.z * fwd.y,
        up.z * fwd.x - up.x * fwd.z,
        up.x * fwd.y - up.y * fwd.x);
    const float rLenSq = right.x * right.x + right.y * right.y + right.z * right.z;
    if (rLenSq > 1e-6f) {
        const float invR = 1.0f / std::sqrt(rLenSq);
        right.x *= invR;
        right.y *= invR;
        right.z *= invR;
    } else {
        right = cdc::Vector3::Make(1.0f, 0.0f, 0.0f);
    }

    up.x = fwd.y * right.z - fwd.z * right.y;
    up.y = fwd.z * right.x - fwd.x * right.z;
    up.z = fwd.x * right.y - fwd.y * right.x;

    outMat->Identity();
    outMat->col0.x = right.x; outMat->col0.y = right.y; outMat->col0.z = right.z;
    outMat->col1.x = fwd.x;   outMat->col1.y = fwd.y;   outMat->col1.z = fwd.z;
    outMat->col2.x = up.x;    outMat->col2.y = up.y;    outMat->col2.z = up.z;
    outMat->col3.x = pos->x;  outMat->col3.y = pos->y;  outMat->col3.z = pos->z;
}

// Proc 43: Retail 0x004378b0 / PDB 0x00438b80
void FX_InsertGeneralEffect(_FXGeneralEffect* effect)
{
    if (!effect) {
        return;
    }
    effect->next = FX_GeneralEffectTracker;
    FX_GeneralEffectTracker = effect;
}

// Proc 44: Retail 0x00437900 / PDB 0x00438bd0
void FX_ReleaseParticleRibbonPrims(FXParticleGen* gen)
{
    if (!gen || !gFXT) {
        return;
    }
    _FX_PRIM* prim = gen->prim_ptr;
    gen->prim_ptr = nullptr;
    while (prim) {
        _FX_PRIM* next = reinterpret_cast<_FX_PRIM*>(prim->node.next);
        prim->flags &= ~0x00002000u;
        if (prim->timeToLive <= 0) {
            FX_Die(prim, gFXT);
        }
        prim = next;
    }
}

// Proc 45: Retail 0x00437990 / PDB 0x00438c60
void FX_DeleteGeneralEffect(_FXGeneralEffect* effect)
{
    if (!effect) {
        return;
    }
    if (effect->continue_process != nullptr) {
        effect->continue_process = nullptr;
        ++FX_GeneralEffectsToDelete;
    }
}

// Proc 46: Retail 0x004379f0 / PDB 0x00438cc0
void FX_ReallyDeleteGeneralEffect(_FXGeneralEffect* effect)
{
    if (!effect) {
        return;
    }

    if (effect->effectType == 0x80) {
        FXParticleGen* gen = reinterpret_cast<FXParticleGen*>(effect);
        if (gen->prim_ptr) {
            FX_ReleaseParticleRibbonPrims(gen);
        }
    } else if (effect->effectType == 0x81) {
        _FXRibbon* rib = reinterpret_cast<_FXRibbon*>(effect);
        if (rib->vertexPool) {
            cdc::Alloc::Default()->Free(rib->vertexPool);
            rib->vertexPool = nullptr;
        }
    } else if (effect->effectType == 0x86) {
        _FXBurn* burn = reinterpret_cast<_FXBurn*>(effect);
        if (burn->particleSystem1) {
            cdc::Alloc::Default()->Free(burn->particleSystem1);
            burn->particleSystem1 = nullptr;
        }
        if (burn->particleSystem2) {
            cdc::Alloc::Default()->Free(burn->particleSystem2);
            burn->particleSystem2 = nullptr;
        }
    } else if (effect->effectType == 0x89) {
        FXMiniSystem* mini = reinterpret_cast<FXMiniSystem*>(effect);
        if (mini->particleSystem1) {
            cdc::Alloc::Default()->Free(mini->particleSystem1);
            mini->particleSystem1 = nullptr;
        }
        if (mini->emitterList) {
            cdc::Alloc::Default()->Free(mini->emitterList);
            mini->emitterList = nullptr;
        }
    }

    _FXGeneralEffect* prev = nullptr;
    _FXGeneralEffect* cur = FX_GeneralEffectTracker;
    while (cur) {
        if (cur == effect) {
            if (prev) {
                prev->next = cur->next;
            } else {
                FX_GeneralEffectTracker = cur->next;
            }
            break;
        }
        prev = cur;
        cur = cur->next;
    }

    cdc::Alloc::Default()->Free(effect);
}

// Proc 47: Retail 0x00437b70 / PDB 0x00438e40
void FX_GarbageCollect()
{
    if (FX_GeneralEffectsToDelete <= 0) {
        return;
    }
    _FXGeneralEffect* cur = FX_GeneralEffectTracker;
    while (cur) {
        _FXGeneralEffect* next = cur->next;
        if (cur->continue_process == nullptr) {
            FX_ReallyDeleteGeneralEffect(cur);
        }
        cur = next;
    }
    FX_GeneralEffectsToDelete = 0;
}

// Proc 49: Retail 0x00437bf0 / PDB 0x00438ec0 [LOC] FX_DrawFlash
static void FX_DrawFlash(_FXFlash* flash)
{
    if (!flash) {
        return;
    }
    int alpha = 0;
    const int cur = flash->currentTime;
    if (cur < flash->timeToColor) {
        if (flash->timeToColor > 0) {
            alpha = (cur * flash->maxFullscreenAlpha) / flash->timeToColor;
        } else {
            alpha = flash->maxFullscreenAlpha;
        }
    } else if (cur < flash->timeToColor + flash->timeAtColor) {
        alpha = flash->maxFullscreenAlpha;
    } else {
        const int fadeElapsed = cur - (flash->timeToColor + flash->timeAtColor);
        if (flash->timeFromColor > 0 && fadeElapsed < flash->timeFromColor) {
            alpha = ((flash->timeFromColor - fadeElapsed) * flash->maxFullscreenAlpha) / flash->timeFromColor;
        } else {
            alpha = 0;
        }
    }

    if (flash->falloffRadius > 0.0f && flash->header.fxInstance) {
        const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(flash->header.fxInstance);
        const float dx = inst->position.x - s_camPos.x;
        const float dy = inst->position.y - s_camPos.y;
        const float dz = inst->position.z - s_camPos.z;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist >= flash->falloffRadius) {
            alpha = 0;
        } else {
            const float atten = 1.0f - (dist / flash->falloffRadius);
            alpha = static_cast<int>(static_cast<float>(alpha) * atten);
        }
    }

    if (alpha < 0) {
        alpha = 0;
    }
    if (alpha > 255) {
        alpha = 255;
    }
    (void)alpha;
}

// Proc 48: Retail 0x00437ba0 / PDB 0x00438e70
void FX_ContinueFlash(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    _FXFlash* flash = reinterpret_cast<_FXFlash*>(fx);
    flash->currentTime += FX_Frames;
    const int totalTime = flash->timeToColor + flash->timeAtColor + flash->timeFromColor;
    if (flash->currentTime >= totalTime) {
        FX_DeleteGeneralEffect(fx);
        return;
    }
    FX_DrawFlash(flash);
}

// Proc 50: Retail 0x00437e20 / PDB 0x004390f0
void FX_InitGFXO(_GenericFXObject* gfxo, Object* object)
{
    if (!gfxo || !object) {
        return;
    }
    FX_TranslateObjectTPageIDs(object);
}

// Proc 51: Retail 0x00437ee0 / PDB 0x004391b0
_FXFlash* FX_StartGenericFlash(BaseInstance* instance, Object* object, int effectIndex, int groupOverride)
{
    if (!object) {
        return nullptr;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->gfxo || effectIndex < 0 || effectIndex >= obj->gfxo->FlashFXCount) {
        return nullptr;
    }
    const uint8_t* base = reinterpret_cast<const uint8_t*>(obj->gfxo);
    const _GenericFlashParams* params = reinterpret_cast<const _GenericFlashParams*>(
        base + obj->gfxo->FlashFXOffset) + effectIndex;

    _FXFlash* flash = static_cast<_FXFlash*>(cdc::Alloc::Default()->Alloc(sizeof(_FXFlash), cdc::kMemTagDefault));
    if (!flash) {
        return nullptr;
    }
    std::memset(flash, 0, sizeof(_FXFlash));
    flash->header.continue_process = FX_ContinueFlash;
    flash->header.fxInstance = instance;
    flash->header.effectType = 0x85;
    flash->header.type = static_cast<uint8_t>(params->type);
    flash->header.lifeTime = static_cast<int16_t>(params->timeToColor + params->timeAtColor + params->timeFromColor);
    flash->header.group_id = static_cast<uint16_t>((groupOverride >= 0) ? groupOverride : params->group_id);
    flash->timeToColor = params->timeToColor;
    flash->timeAtColor = params->timeAtColor;
    flash->timeFromColor = params->timeFromColor;
    flash->currentTime = 0;
    flash->color = params->color;
    flash->fullscreenFXID = params->fullscreenFXID;
    flash->maxFullscreenAlpha = params->maxFullscreenAlpha;
    flash->falloffRadius = static_cast<float>(params->falloffRadius);
    flash->falloffT = static_cast<float>(params->falloffT);

    FX_InsertGeneralEffect(&flash->header);
    return flash;
}

// Proc 52: Retail 0x00438000 / PDB 0x004392d0
void FX_Start_Snow(int rate)
{
    s_snowRate = rate;
}

// Proc 53: Retail 0x00438090 / PDB 0x00439360
void FX_Start_Rain(int rate)
{
    s_rainRate = rate;
}

// Proc 54: Retail 0x00438120 / PDB 0x004393f0
void FX_Start_Wind(int rate)
{
    s_windRate = rate;
}

// Proc 55: Retail 0x004381b0 / PDB 0x00439480
void FX_ConvertObjectEffectData16ToObjectEffectData(const ObjectEffectData16* src, ObjectEffectData* dst)
{
    if (!src || !dst) {
        return;
    }
    dst->effectNumber = static_cast<uint8_t>(src->effectNumber);
    dst->modifierList[0] = static_cast<int8_t>(src->modifierList[0]);
    dst->modifierList[1] = static_cast<int8_t>(src->modifierList[1]);
    dst->modifierList[2] = static_cast<int8_t>(src->modifierList[2]);
}

// ============================================================================
// Instance Effects, Mini Systems, Fade & DeInit (Procs 56..73)
// ============================================================================

// Proc 56: Retail 0x00438230 / PDB 0x00439500
void FX_EndFXInstanceEffectsInstanceCleanup()
{
    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->fxInstance) {
            const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(eff->fxInstance);
            if ((inst->flags & 0x00000020u) != 0) {
                FX_DeleteGeneralEffect(eff);
            }
        }
        eff = eff->next;
    }
}

// Proc 57: Retail 0x004382e0 / PDB 0x00439570
void FX_EndFXInstanceEffects(BaseInstance* instance, int waitFrames)
{
    if (!instance) {
        return;
    }
    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->fxInstance == instance) {
            if (waitFrames == 0 || static_cast<int>(eff->group_id) == waitFrames) {
                FX_DeleteGeneralEffect(eff);
            }
        }
        eff = eff->next;
    }
}

// Proc 58: Retail 0x004383a0 / PDB 0x00439630
void FX_EndFXInstanceEffectsGracefully(BaseInstance* instance, int groupId)
{
    if (!instance) {
        return;
    }
    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->fxInstance == instance && (groupId == 0 || static_cast<int>(eff->group_id) == groupId)) {
            if (eff->effectType == 0x80) {
                FXParticleGen* gen = reinterpret_cast<FXParticleGen*>(eff);
                gen->numBirthParticles = 0.0f;
                if (gen->header.lifeTime > 1) {
                    gen->header.lifeTime = 1;
                }
            } else if (eff->effectType == 0x82) {
                FXGlowEffect* glow = reinterpret_cast<FXGlowEffect*>(eff);
                if (glow->fadeout_time > 0) {
                    glow->header.lifeTime = glow->fadeout_time;
                } else {
                    FX_DeleteGeneralEffect(eff);
                }
            } else if (eff->effectType == 0x83) {
                _FXLightning* lgt = reinterpret_cast<_FXLightning*>(eff);
                if (lgt->fadeout_time > 0) {
                    lgt->header.lifeTime = lgt->fadeout_time;
                } else {
                    FX_DeleteGeneralEffect(eff);
                }
            } else {
                FX_DeleteGeneralEffect(eff);
            }
        }
        eff = eff->next;
    }
}

// Proc 59: Retail 0x00438500 / PDB 0x00439790
void FX_StopAllGlowEffects(BaseInstance* instance, int fadeOutTime, int groupId)
{
    if (!instance) {
        return;
    }
    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->fxInstance == instance && eff->effectType == 0x82) {
            if (groupId == 0 || static_cast<int>(eff->group_id) == groupId) {
                FXGlowEffect* glow = reinterpret_cast<FXGlowEffect*>(eff);
                if (fadeOutTime > 0) {
                    glow->fadeout_time = static_cast<int16_t>(fadeOutTime);
                    glow->header.lifeTime = static_cast<int16_t>(fadeOutTime);
                } else {
                    FX_DeleteGeneralEffect(eff);
                }
            }
        }
        eff = eff->next;
    }
}

// Proc 60: Retail 0x00438580 / PDB 0x00439810
void FX_MotionBlur(int enable)
{
    s_motionBlurEnabled = enable;
}

// Proc 61: Retail 0x004385a0 / PDB 0x00439830
void FX_FootprintRecharge()
{
    const int delta = FX_Frames - s_footprintLastTime;
    if (delta > 0) {
        s_footprintCharge += delta;
        if (s_footprintCharge > 100) {
            s_footprintCharge = 100;
        }
        s_footprintLastTime = FX_Frames;
    }
}

// Proc 62: Retail 0x00438600 / PDB 0x00439890
void FX_InstanceFade(BaseInstance* instance, int startFade, int endFade, int time)
{
    if (!instance) {
        return;
    }
    FXBaseInstanceView* inst = reinterpret_cast<FXBaseInstanceView*>(instance);
    if (startFade >= 0) {
        inst->fadeValue = static_cast<int16_t>(startFade);
    }
    inst->fadeTarget = static_cast<int16_t>(endFade);
    (void)time;
}

// Proc 63: Retail 0x004386c0 / PDB 0x00439950
void FX_AdvancedInstanceFade(BaseInstance* instance, _GenericFadeParams* params)
{
    if (!instance || !params) {
        return;
    }
    FX_InstanceFade(instance, params->startFade, params->endFade, params->time);
}

// Proc 64: Retail 0x00438810 / PDB 0x00439aa0 [LOC] FX_SpawnAnimCallback
static int FX_SpawnAnimCallback(BaseInstance* instance, int msg, int data)
{
    (void)msg;
    (void)data;
    if (instance) {
        FX_EndFXInstanceEffects(instance, 0);
    }
    return 0;
}

// Proc 65: Retail 0x00438850 / PDB 0x00439ae0
BaseInstance* FX_SpawnInstance(BaseInstance* parent, Object* object, int animIdx, int segment)
{
    (void)parent;
    (void)object;
    (void)animIdx;
    (void)segment;
    (void)FX_SpawnAnimCallback;
    return nullptr;
}

// Proc 66: Retail 0x004388f0 / PDB 0x00439b80
FXMiniParticleSystem* FX_AllocateMiniParticleSystem(int numParticles, int tpageid,
                                                    int8_t transType, unsigned int color)
{
    if (numParticles <= 0) {
        return nullptr;
    }
    const size_t allocSize = sizeof(FXMiniParticleSystem) +
        static_cast<size_t>(numParticles - 1) * sizeof(FXMiniParticle);
    FXMiniParticleSystem* sys = static_cast<FXMiniParticleSystem*>(
        cdc::Alloc::Default()->Alloc(allocSize, cdc::kMemTagDefault));
    if (!sys) {
        return nullptr;
    }
    std::memset(sys, 0, allocSize);
    sys->numParticles = static_cast<int16_t>(numParticles);
    sys->currentFree = 0;
    sys->tpageid = tpageid;
    sys->transparencyType = transType;
    sys->color = color;
    sys->lifeSubtract = 8;
    return sys;
}

// Proc 67: Retail 0x004389a0 / PDB 0x00439c30
void FX_InsertMiniParticle(FXMiniParticleSystem* sys, FXShortVec3* pos, int size)
{
    if (!sys || !pos || sys->numParticles <= 0) {
        return;
    }
    int idx = sys->currentFree;
    if (idx < 0 || idx >= sys->numParticles) {
        idx = 0;
    }
    FXMiniParticle& p = sys->particles[idx];
    if (p.lifetime == 0) {
        ++sys->activePrims;
    }
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    p.size = static_cast<uint8_t>(size >> 1);
    p.lifetime = 0xff;

    ++idx;
    if (idx >= sys->numParticles) {
        idx = 0;
    }
    sys->currentFree = static_cast<int16_t>(idx);
}

// Proc 68: Retail 0x00438a00 / PDB 0x00439c90
void FX_UnBurn(BaseInstance* instance)
{
    if (!instance) {
        return;
    }
    FXBaseInstanceView* inst = reinterpret_cast<FXBaseInstanceView*>(instance);
    if (inst->burnVerts) {
        cdc::Alloc::Default()->Free(inst->burnVerts);
        inst->burnVerts = nullptr;
    }
    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->fxInstance == instance && eff->effectType == 0x86) {
            FX_DeleteGeneralEffect(eff);
        }
        eff = eff->next;
    }
}

// Proc 69: Retail 0x00438a60 / PDB 0x00439cf0 [LOC] FX_ContinueMiniSystemCandle
static void FX_ContinueMiniSystemCandle(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    FXMiniSystem* mini = reinterpret_cast<FXMiniSystem*>(fx);
    if (!mini->particleSystem1 || !mini->emitterList) {
        return;
    }
    for (int i = 0; i < mini->numEmitters; ++i) {
        FXShortVec3 pos = mini->emitterList[i];
        pos.x = static_cast<int16_t>(pos.x + ((MATH3D_rand() & 7) - 3));
        pos.y = static_cast<int16_t>(pos.y + ((MATH3D_rand() & 7) - 3));
        FX_InsertMiniParticle(mini->particleSystem1, &pos, 24);
    }
}

// Proc 70: Retail 0x00438ae0 / PDB 0x00439d70
void FX_TranslateObjectTPageIDs(Object* object)
{
    if (!object) {
        return;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    _GenericFXObject* gfxo = obj->gfxo;
    if (!gfxo) {
        return;
    }
    uint8_t* base = reinterpret_cast<uint8_t*>(gfxo);

    _GenericRibbonParams* ribbons = reinterpret_cast<_GenericRibbonParams*>(base + gfxo->RibbonFXOffset);
    for (int i = 0; i < gfxo->RibbonFXCount; ++i) {
        ribbons[i].tpageid = FX_GetAnimatedTextureID(object, ribbons[i].model, ribbons[i].texture);
    }

    _GenericGlowParams* glows = reinterpret_cast<_GenericGlowParams*>(base + gfxo->GlowFXOffset);
    for (int i = 0; i < gfxo->GlowFXCount; ++i) {
        glows[i].tpageid = FX_GetAnimatedTextureID(object, glows[i].model, glows[i].texture);
        glows[i].tpageid_list = FX_GetAnimatedTexturePtr(object, glows[i].model, glows[i].texture);
    }

    _GenericLightningParams* lights = reinterpret_cast<_GenericLightningParams*>(base + gfxo->LightningFXOffset);
    for (int i = 0; i < gfxo->LightningFXCount; ++i) {
        lights[i].tpageid = FX_GetAnimatedTextureID(object, lights[i].model, lights[i].texture);
        lights[i].glow_tpageid = FX_GetAnimatedTextureID(object, lights[i].model, lights[i].glow_texture);
    }

    _GenericBlastringParams* blasts = reinterpret_cast<_GenericBlastringParams*>(base + gfxo->BlastFXOffset);
    for (int i = 0; i < gfxo->BlastFXCount; ++i) {
        blasts[i].tpageid = FX_GetAnimatedTextureID(object, blasts[i].model, blasts[i].texture);
    }
}

// Proc 72: Retail 0x00438c70 / PDB 0x00439f00
void FX_DeInit(_FXTracker* fxTracker)
{
    FX_KillAllParticles();
    _FXGeneralEffect* cur = FX_GeneralEffectTracker;
    while (cur) {
        _FXGeneralEffect* next = cur->next;
        FX_ReallyDeleteGeneralEffect(cur);
        cur = next;
    }
    FX_GeneralEffectTracker = nullptr;
    FX_GeneralEffectsToDelete = 0;
    FX_ClearWeatherPrims();
    if (fxTracker) {
        for (int i = 0; i < 4; ++i) {
            fxTracker->MiniSystems[i] = nullptr;
        }
    }
}

// Proc 73: Retail 0x00438ce0 / PDB 0x00439f70
void FX_UpdatePos(BaseInstance* instance, int segment, const cdc::Vector3* offset, cdc::Vector3* outPos)
{
    if (!outPos) {
        return;
    }
    if (!instance) {
        if (offset) {
            *outPos = *offset;
        }
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (inst->matrix && segment >= 0) {
        const cdc::Matrix& segMat = inst->matrix[segment];
        if (offset) {
            *outPos = FX_TransformPoint(segMat, *offset);
        } else {
            outPos->x = segMat.col3.x;
            outPos->y = segMat.col3.y;
            outPos->z = segMat.col3.z;
        }
    } else {
        outPos->x = inst->position.x + (offset ? offset->x : 0.0f);
        outPos->y = inst->position.y + (offset ? offset->y : 0.0f);
        outPos->z = inst->position.z + (offset ? offset->z : 0.0f);
    }
}

// ============================================================================
// Ribbon, Snow, Rain & Polypoint (Procs 74..81)
// ============================================================================

// Proc 74: Retail 0x00438da0 / PDB 0x0043a030 [LOC] FX_ContinueRibbon
static void FX_ContinueRibbon(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    if (!fx) {
        return;
    }
    _FXRibbon* ribbon = reinterpret_cast<_FXRibbon*>(fx);
    if (!ribbon->header.fxInstance || !ribbon->vertexPool) {
        FX_DeleteGeneralEffect(fx);
        return;
    }

    if (ribbon->header.lifeTime > 0) {
        ribbon->header.lifeTime = static_cast<int16_t>(ribbon->header.lifeTime - FX_Frames);
        if (ribbon->header.lifeTime <= 0) {
            ribbon->header.lifeTime = 0;
            FX_DeleteGeneralEffect(fx);
            return;
        }
    }

    cdc::Vector3 p0 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    cdc::Vector3 p1 = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    FX_UpdatePos(ribbon->header.fxInstance, ribbon->startSegment, nullptr, &p0);
    FX_UpdatePos(ribbon->header.fxInstance, ribbon->endSegment, nullptr, &p1);

    if (ribbon->endIndex < 2) {
        ribbon->vertexPool[0] = p0;
        ribbon->vertexPool[1] = p1;
        ribbon->endIndex = 2;
        return;
    }

    cdc::Vector3 prev0 = ribbon->vertexPool[0];
    cdc::Vector3 prev1 = ribbon->vertexPool[1];

    const int steps = (ribbon->maxSteps > 1) ? ribbon->maxSteps : 1;
    cdc::Vector3 curA = prev0;
    cdc::Vector3 curB = prev1;
    for (int s = 1; s <= steps; ++s) {
        const float t = static_cast<float>(s) / static_cast<float>(steps);
        cdc::Vector3 nextA = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        cdc::Vector3 nextB = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        FX_SLERP2(&prev0, &p0, &nextA, t);
        FX_SLERP2(&prev1, &p1, &nextB, t);
        FX_MakeRibbonPrim(ribbon, fxTracker, &curA, &curB, &nextA, &nextB);
        curA = nextA;
        curB = nextB;
    }

    ribbon->vertexPool[0] = p0;
    ribbon->vertexPool[1] = p1;
    ribbon->lastStartFadeValue = ribbon->startFadeValue;
}

// Proc 75: Retail 0x004392f0 / PDB 0x0043a580 [LOC] FX_ConvertCamPersToWorldf
static void FX_ConvertCamPersToWorldf(const cdc::Vector3* camPt, cdc::Vector3* outWorld)
{
    if (!camPt || !outWorld) {
        return;
    }
    *outWorld = FX_TransformPoint(s_camMatrix, *camPt);
}

// Proc 76: Retail 0x00439380 / PDB 0x0043a610
void FX_SnowPrimProcess(_WeatherPrim* prim)
{
    if (!prim) {
        return;
    }
    const int frames = FX_Frames;
    prim->x = static_cast<int16_t>(prim->x + prim->xvel * frames + static_cast<int>(s_windVelX));
    prim->y = static_cast<int16_t>(prim->y + prim->yvel * frames + static_cast<int>(s_windVelY));
    prim->z = static_cast<int16_t>(prim->z + prim->zvel * frames);
    prim->lifetime = static_cast<int16_t>(prim->lifetime - frames);

    if (prim->lifetime <= 0 || prim->z <= prim->floorz) {
        FX_FreeWeatherPrim(prim);
        if (s_numSnowPrims > 0) {
            --s_numSnowPrims;
        }
    }
}

// Proc 77: Retail 0x004396b0 / PDB 0x0043a940
void FX_ContinueSnow(int rate)
{
    if (rate <= 0) {
        return;
    }
    for (int i = 0; i < rate; ++i) {
        const int16_t zvel = static_cast<int16_t>(-14 - (MATH3D_rand() & 3));
        const int16_t xvel = static_cast<int16_t>((MATH3D_rand() & 0xfff) - 2048);
        const int16_t yvel = 0;

        cdc::Vector3 screenPt = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        FX_GetRandomScreenPtSnowf(&screenPt, static_cast<float>((MATH3D_rand() % 0x3000) + 0x400));

        cdc::Vector3 worldPt = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        FX_ConvertCamPersToWorldf(&screenPt, &worldPt);

        _WeatherPrim* prim = FX_GetWeatherPrim();
        if (!prim) {
            break;
        }
        prim->x = static_cast<int16_t>(worldPt.x);
        prim->y = static_cast<int16_t>(worldPt.y);
        prim->z = static_cast<int16_t>(worldPt.z);
        prim->xvel = static_cast<int16_t>(xvel >> 8);
        prim->yvel = yvel;
        prim->zvel = zvel;
        prim->lifetime = 300;
        prim->floorz = static_cast<int16_t>(worldPt.z - 1024.0f);
        prim->configuration = static_cast<uint8_t>(MATH3D_rand() & 7);
        FX_SnowFXScale(prim);
        ++s_numSnowPrims;
    }
}

// Proc 78: Retail 0x00439be0 / PDB 0x0043ae70 [LOC] FX_RainRaz
static int FX_RainRaz(FXModelView* model, BaseInstance* instance, cdc::Vector3* outPos)
{
    if (!model || !instance || !outPos || !model->verts || !model->faces || model->numFaces <= 0) {
        return 0;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->matrix) {
        return 0;
    }

    const int faceIdx = MATH3D_rand() % model->numFaces;
    const FXModelFace& face = model->faces[faceIdx];
    const FXModelVert& v1 = model->verts[face.v1];

    const cdc::Vector3 localNorm = cdc::Vector3::Make(
        static_cast<float>(v1.nx) * (1.0f / 127.0f),
        static_cast<float>(v1.ny) * (1.0f / 127.0f),
        static_cast<float>(v1.nz) * (1.0f / 127.0f));
    const cdc::Vector3 worldNorm = FX_TransformNormal(inst->matrix[v1.boneIdx], localNorm);
    if (worldNorm.z <= 0.5f) {
        return 0;
    }

    const FXModelVert& v0 = model->verts[face.v0];
    const FXModelVert& v2 = model->verts[face.v2];

    const cdc::Vector3 p0 = FX_TransformPoint(
        inst->matrix[v0.boneIdx],
        cdc::Vector3::Make(v0.x * model->scaleX, v0.y * model->scaleY, v0.z * model->scaleZ));
    const cdc::Vector3 p1 = FX_TransformPoint(
        inst->matrix[v1.boneIdx],
        cdc::Vector3::Make(v1.x * model->scaleX, v1.y * model->scaleY, v1.z * model->scaleZ));
    const cdc::Vector3 p2 = FX_TransformPoint(
        inst->matrix[v2.boneIdx],
        cdc::Vector3::Make(v2.x * model->scaleX, v2.y * model->scaleY, v2.z * model->scaleZ));

    const float u = 1.0f - static_cast<float>(MATH3D_rand() & 0xfff) * (1.0f / 4096.0f);
    const float v = static_cast<float>(MATH3D_rand() & 0xfff) * (1.0f / 4096.0f);
    const float invU = 1.0f - u;
    const float invV = 1.0f - v;

    const cdc::Vector3 e01 = cdc::Vector3::Make(p0.x * u + p1.x * invU, p0.y * u + p1.y * invU, p0.z * u + p1.z * invU);
    const cdc::Vector3 e02 = cdc::Vector3::Make(p0.x * u + p2.x * invU, p0.y * u + p2.y * invU, p0.z * u + p2.z * invU);
    outPos->x = e01.x * invV + e02.x * v;
    outPos->y = e01.y * invV + e02.y * v;
    outPos->z = e01.z * invV + e02.z * v;
    return 1;
}

// Proc 79: Retail 0x00439fb0 / PDB 0x0043b240
void FX_EndMonsterFlame(Instance* instance)
{
    FX_EndFXInstanceEffects(reinterpret_cast<BaseInstance*>(instance), 0x401);
}

// Proc 80: Retail 0x00439fd0 / PDB 0x0043b260
void FX_EndWaterCurrent(Instance* instance)
{
    FX_EndFXInstanceEffects(reinterpret_cast<BaseInstance*>(instance), 0x402);
}

// Proc 81: Retail 0x00439ff0 / PDB 0x0043b280
void FX_Pick_Polypoint(BaseInstance* instance, Object* object, cdc::Vector3* outPos,
                       cdc::Vector3* outNorm, float minScale, float maxScale,
                       int flags, int modelIdx)
{
    (void)flags;
    if (!instance || !object || !outPos || modelIdx == -1) {
        return;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->modelList || modelIdx < 0 || modelIdx >= obj->numModels) {
        return;
    }
    FXModelView* mdl = obj->modelList[modelIdx];
    if (!mdl || !mdl->verts || !mdl->faces || mdl->numFaces <= 0) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->matrix) {
        return;
    }

    const int faceIdx = (MATH3D_rand() >> 4) % mdl->numFaces;
    const FXModelFace& face = mdl->faces[faceIdx];
    const FXModelVert& v0 = mdl->verts[face.v0];
    const FXModelVert& v1 = mdl->verts[face.v1];
    const FXModelVert& v2 = mdl->verts[face.v2];

    const cdc::Vector3 p0 = FX_TransformPoint(
        inst->matrix[v0.boneIdx],
        cdc::Vector3::Make(v0.x * mdl->scaleX, v0.y * mdl->scaleY, v0.z * mdl->scaleZ));
    const cdc::Vector3 p1 = FX_TransformPoint(
        inst->matrix[v1.boneIdx],
        cdc::Vector3::Make(v1.x * mdl->scaleX, v1.y * mdl->scaleY, v1.z * mdl->scaleZ));
    const cdc::Vector3 p2 = FX_TransformPoint(
        inst->matrix[v2.boneIdx],
        cdc::Vector3::Make(v2.x * mdl->scaleX, v2.y * mdl->scaleY, v2.z * mdl->scaleZ));

    const float scaleT = static_cast<float>(MATH3D_rand() & 0xfff) * (1.0f / 4096.0f);
    const float u = 1.0f - static_cast<float>(MATH3D_rand() & 0xfff) * (1.0f / 4096.0f);
    const float v = static_cast<float>(MATH3D_rand() & 0xfff) * (1.0f / 4096.0f);
    const float invU = 1.0f - u;
    const float invV = 1.0f - v;

    const cdc::Vector3 e01 = cdc::Vector3::Make(p0.x * u + p1.x * invU, p0.y * u + p1.y * invU, p0.z * u + p1.z * invU);
    const cdc::Vector3 e02 = cdc::Vector3::Make(p0.x * u + p2.x * invU, p0.y * u + p2.y * invU, p0.z * u + p2.z * invU);
    outPos->x = e01.x * invV + e02.x * v;
    outPos->y = e01.y * invV + e02.y * v;
    outPos->z = e01.z * invV + e02.z * v;

    if (outNorm) {
        const cdc::Vector3 n0 = FX_TransformNormal(
            inst->matrix[v0.boneIdx],
            cdc::Vector3::Make(v0.nx * (1.0f / 127.0f), v0.ny * (1.0f / 127.0f), v0.nz * (1.0f / 127.0f)));
        const float scale = minScale + (maxScale - minScale) * scaleT;
        outNorm->x = n0.x * scale;
        outNorm->y = n0.y * scale;
        outNorm->z = n0.z * scale;
    }
}

// ============================================================================
// Glow, Lightning, BlastRing & Facing (Procs 82..95)
// ============================================================================

// Proc 82: Retail 0x0043a570 / PDB 0x0043b800
void FX_DecrementParticleGen(FXParticleGen* gen)
{
    if (!gen) {
        return;
    }
    if (gen->header.lifeTime > 0) {
        gen->header.lifeTime = static_cast<int16_t>(gen->header.lifeTime - FX_Frames);
        if (gen->header.lifeTime <= 0) {
            gen->header.lifeTime = 0;
            FX_DeleteGeneralEffect(&gen->header);
        }
    }
}

// Proc 83: Retail 0x0043a5d0 / PDB 0x0043b860
void FX_ContinueLightning(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    _FXLightning* lgt = reinterpret_cast<_FXLightning*>(fx);
    lgt->deg = static_cast<uint16_t>(lgt->deg + lgt->deg_inc * FX_Frames);
    lgt->diffTime += FX_Frames;
    if (lgt->header.lifeTime > 0) {
        lgt->header.lifeTime = static_cast<int16_t>(lgt->header.lifeTime - FX_Frames);
        if (lgt->header.lifeTime <= 0) {
            lgt->header.lifeTime = 0;
            FX_DeleteGeneralEffect(fx);
        }
    }
}

// Proc 84: Retail 0x0043a640 / PDB 0x0043b8d0 [LOC] FX_UpdateGlowEffect
static void FX_UpdateGlowEffect(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    FXGlowEffect* glow = reinterpret_cast<FXGlowEffect*>(fx);
    glow->diffTime += FX_Frames;
    glow->current_angle += glow->angle_inc * FX_Frames;
    glow->current_width_scale += glow->width_scale_inc * FX_Frames;
    glow->current_height_scale += glow->height_scale_inc * FX_Frames;

    if (glow->colorArray && glow->numColors > 1 && glow->colorBlendCycle > 0) {
        const int cycle = glow->colorBlendCycle;
        const int idx0 = (glow->diffTime / cycle) % glow->numColors;
        const int idx1 = (idx0 + 1) % glow->numColors;
        const int rem = glow->diffTime % cycle;
        const int factor = (rem * 4096) / cycle;
        glow->currentColor = FX_LoadAverageColI_Local(glow->colorArray[idx0], glow->colorArray[idx1], factor);
    } else if (glow->colorArray && glow->numColors > 0) {
        glow->currentColor = glow->colorArray[0];
    }

    if (glow->header.lifeTime > 0) {
        glow->header.lifeTime = static_cast<int16_t>(glow->header.lifeTime - FX_Frames);
        if (glow->header.lifeTime <= 0) {
            glow->header.lifeTime = 0;
            FX_DeleteGeneralEffect(fx);
        }
    }
}

// Proc 85: Retail 0x0043a700 / PDB 0x0043b990
FXGlowEffect* FX_DoFXInstanceOneSegmentGlow(BaseInstance* instance, int segment,
                                            int width, int height,
                                            unsigned int* colorArray, int numColors,
                                            int colorBlendCycle, int tpageid,
                                            int lifetime, int sortpush)
{
    FXGlowEffect* glow = static_cast<FXGlowEffect*>(
        cdc::Alloc::Default()->Alloc(sizeof(FXGlowEffect), cdc::kMemTagDefault));
    if (!glow) {
        return nullptr;
    }
    std::memset(glow, 0, sizeof(FXGlowEffect));
    glow->header.continue_process = FX_UpdateGlowEffect;
    glow->header.fxInstance = instance;
    glow->header.effectType = 0x82;
    glow->header.lifeTime = static_cast<int16_t>(lifetime);
    glow->segment = static_cast<int16_t>(segment);
    glow->numSegments = 1;
    glow->SegmentInc = 1;
    glow->width = static_cast<int16_t>(width);
    glow->height = static_cast<int16_t>(height);
    glow->current_width_scale = 0x1000;
    glow->current_height_scale = 0x1000;
    glow->colorArray = colorArray;
    glow->numColors = static_cast<int16_t>(numColors);
    glow->colorBlendCycle = static_cast<int16_t>(colorBlendCycle);
    glow->currentColor = (colorArray && numColors > 0) ? colorArray[0] : 0xffffffffu;
    glow->tpageid = tpageid;
    glow->sortpush = static_cast<int16_t>(sortpush);

    FX_InsertGeneralEffect(&glow->header);
    return glow;
}

// Proc 86: Retail 0x0043a850 / PDB 0x0043bae0
FXGlowEffect* FX_DoFXInstanceTwoSegmentGlow(BaseInstance* instance, int seg0, int seg1,
                                            int width, int height,
                                            unsigned int* colorArray, int numColors,
                                            int colorBlendCycle, int tpageid,
                                            int lifetime, int sortpush)
{
    FXGlowEffect* glow = FX_DoFXInstanceOneSegmentGlow(
        instance, seg0, width, height, colorArray, numColors, colorBlendCycle, tpageid, lifetime, sortpush);
    if (glow) {
        glow->numSegments = 2;
        glow->SegmentInc = static_cast<int8_t>(seg1 - seg0);
    }
    return glow;
}

// Proc 87: Retail 0x0043a8b0 / PDB 0x0043bb40
FXGlowEffect* FX_DoFXInstanceManySegmentGlow(BaseInstance* instance, int seg0, int seg1,
                                             int numSegs, int width, int height,
                                             unsigned int* colorArray, int numColors,
                                             int colorBlendCycle, int tpageid,
                                             int lifetime, int sortpush)
{
    FXGlowEffect* glow = FX_DoFXInstanceTwoSegmentGlow(
        instance, seg0, seg1, width, height, colorArray, numColors, colorBlendCycle, tpageid, lifetime, sortpush);
    if (glow) {
        glow->numSegments = static_cast<int8_t>(numSegs);
    }
    return glow;
}

// Proc 90: Retail 0x0043ade0 / PDB 0x0043c070 [LOC] FX_DrawBlastring
static void FX_DrawBlastring(_FXBlastringEffect* blast)
{
    if (!blast) {
        return;
    }
    const int r1 = blast->radius;
    const int r2 = blast->radius + blast->size1;
    const int r3 = blast->radius + blast->size2;
    const int zCheck = (blast->flags & 2) ? 1 : 0;
    if (blast->tpageid != 0) {
        FXDRAW_DrawRing2(
            &s_camMatrix,
            blast->position,
            &blast->matrix,
            r1, r2, r3,
            blast->height1, blast->height2, blast->height3,
            blast->predator_offset, blast->predator_offset,
            zCheck,
            static_cast<int>(blast->color),
            blast->tpageid,
            blast);
    } else {
        FXDRAW_DrawRing(
            &s_camMatrix,
            blast->position,
            &blast->matrix,
            r1, r2, r3,
            blast->height1, blast->height2, blast->height3,
            zCheck,
            static_cast<int>(blast->color),
            blast);
    }
}

// Proc 88: Retail 0x0043a8e0 / PDB 0x0043bb70
void FX_ContinueBlastRing(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    _FXBlastringEffect* blast = reinterpret_cast<_FXBlastringEffect*>(fx);
    const int frames = FX_Frames;

    blast->vel += blast->accl * frames;
    blast->radius += blast->vel * frames;
    blast->size1 += static_cast<int>(static_cast<int16_t>(blast->size1_speed)) * frames;
    blast->size2 += static_cast<int>(static_cast<int16_t>(blast->size2_speed)) * frames;

    blast->offset.x += blast->offset_speed.x * static_cast<float>(frames);
    blast->offset.y += blast->offset_speed.y * static_cast<float>(frames);
    blast->offset.z += blast->offset_speed.z * static_cast<float>(frames);

    blast->rotation.x += blast->rotation_speed.x * static_cast<float>(frames);
    blast->rotation.y += blast->rotation_speed.y * static_cast<float>(frames);
    blast->rotation.z += blast->rotation_speed.z * static_cast<float>(frames);

    if (blast->header.fxInstance && (blast->flags & 1) == 0) {
        FX_UpdatePos(blast->header.fxInstance, blast->pos_segment, &blast->offset, &blast->position);
    }

    if (blast->radius < blast->colorchange_radius) {
        blast->color = blast->startColor;
    } else if (blast->midcolorchange_radius > blast->colorchange_radius &&
               blast->radius < blast->midcolorchange_radius) {
        const int denom = blast->midcolorchange_radius - blast->colorchange_radius;
        const int factor = ((blast->radius - blast->colorchange_radius) * 4096) / denom;
        blast->color = FX_LoadAverageColI_Local(blast->startColor, blast->midColor, factor);
    } else if (blast->endRadius > blast->midcolorchange_radius) {
        const int denom = blast->endRadius - blast->midcolorchange_radius;
        const int factor = ((blast->radius - blast->midcolorchange_radius) * 4096) / denom;
        blast->color = FX_LoadAverageColI_Local(blast->midColor, blast->endColor, factor);
    } else {
        blast->color = blast->endColor;
    }

    if (blast->header.lifeTime > 0) {
        blast->header.lifeTime = static_cast<int16_t>(blast->header.lifeTime - frames);
    }
    if (blast->header.lifeTime <= 0 || (blast->endRadius > 0 && blast->radius >= blast->endRadius)) {
        FX_DeleteGeneralEffect(fx);
        return;
    }

    FX_DrawBlastring(blast);
}

// Proc 89: Retail 0x0043abd0 / PDB 0x0043be60
_FXBlastringEffect* FX_DoBlastRing(BaseInstance* instance, cdc::Vector3* pos,
                                   cdc::Matrix* mat, int segment, int radius,
                                   int endRadius, int colorChangeRadius,
                                   int size1, int size2, int vel, int accl,
                                   int height1, int height2, int height3,
                                   unsigned int startColor, unsigned int endColor,
                                   int predatorOffset, int lifeTime, int sortInWorld)
{
    _FXBlastringEffect* blast = static_cast<_FXBlastringEffect*>(
        cdc::Alloc::Default()->Alloc(sizeof(_FXBlastringEffect), cdc::kMemTagDefault));
    if (!blast) {
        return nullptr;
    }
    std::memset(blast, 0, sizeof(_FXBlastringEffect));
    blast->header.continue_process = FX_ContinueBlastRing;
    blast->header.fxInstance = instance;
    blast->header.effectType = 0x84;
    blast->header.lifeTime = static_cast<int16_t>(lifeTime);

    if (pos) {
        blast->position = *pos;
    }
    if (mat) {
        blast->matrix = *mat;
    } else {
        blast->matrix.Identity();
    }

    blast->pos_segment = static_cast<int8_t>(segment);
    blast->matrix_segment = static_cast<int8_t>(segment);
    blast->radius = radius;
    blast->startRadius = radius;
    blast->endRadius = endRadius;
    blast->colorchange_radius = colorChangeRadius;
    blast->midcolorchange_radius = colorChangeRadius;
    blast->size1 = size1;
    blast->size2 = size2;
    blast->vel = vel;
    blast->accl = accl;
    blast->height1 = height1;
    blast->height2 = height2;
    blast->height3 = height3;
    blast->startColor = startColor;
    blast->midColor = startColor;
    blast->endColor = endColor;
    blast->color = startColor;
    blast->predator_offset = static_cast<int8_t>(predatorOffset);
    blast->predator_offset_orig = static_cast<int8_t>(predatorOffset);
    blast->uvScale = 1.0f;
    blast->xScale = 1.0f;
    blast->yScale = 1.0f;
    if (sortInWorld) {
        blast->flags |= 2;
    }

    FX_InsertGeneralEffect(&blast->header);
    return blast;
}

// Proc 91: Retail 0x0043b0d0 / PDB 0x0043c360
FXGlowEffect* FX_StartGenericGlow(BaseInstance* instance, Object* object,
                                  int effectIndex, int groupOverride)
{
    if (!object) {
        return nullptr;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->gfxo || effectIndex < 0 || effectIndex >= obj->gfxo->GlowFXCount) {
        return nullptr;
    }
    const uint8_t* base = reinterpret_cast<const uint8_t*>(obj->gfxo);
    const _GenericGlowParams* params = reinterpret_cast<const _GenericGlowParams*>(
        base + obj->gfxo->GlowFXOffset) + effectIndex;

    FXGlowEffect* glow = FX_DoFXInstanceOneSegmentGlow(
        instance,
        params->segment,
        params->width,
        params->height,
        params->color_ptr,
        1,
        params->ColorCycleRate,
        params->tpageid,
        params->lifetime,
        params->sortpush);
    if (!glow) {
        return nullptr;
    }

    glow->header.group_id = static_cast<uint16_t>((groupOverride >= 0) ? groupOverride : params->group_id);
    glow->numSegments = params->numSegments;
    glow->SegmentInc = static_cast<int8_t>(params->segmentEnd - params->segment);
    glow->fadein_time = params->fadein_time;
    glow->fadeout_time = params->fadeout_time;
    glow->angle_inc = params->rotation_speed;
    glow->bright_water_bits = static_cast<uint8_t>((params->bright_when_facing & 1) | ((params->water_drawtype_bits & 3) << 1));
    glow->facing_seg0 = params->facing_seg0;
    glow->facing_seg1 = params->facing_seg1;
    glow->brightWhenFacingAngle = static_cast<float>(params->BrightWhenFacingMaxAngle);
    glow->offset = cdc::Vector3::Make(
        static_cast<float>(params->offset.x),
        static_cast<float>(params->offset.y),
        static_cast<float>(params->offset.z));
    glow->aniTpageid = params->tpageid_list;
    glow->aniTextureRate = static_cast<uint8_t>(params->aniTextureRate);
    return glow;
}

// Proc 92: Retail 0x0043b590 / PDB 0x0043c820
_FXLightning* FX_StartGenericLightning(BaseInstance* instance, Object* object,
                                       int effectIndex, int groupOverride,
                                       BaseInstance* endInstanceOverride)
{
    if (!object) {
        return nullptr;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->gfxo || effectIndex < 0 || effectIndex >= obj->gfxo->LightningFXCount) {
        return nullptr;
    }
    const uint8_t* base = reinterpret_cast<const uint8_t*>(obj->gfxo);
    const _GenericLightningParams* params = reinterpret_cast<const _GenericLightningParams*>(
        base + obj->gfxo->LightningFXOffset) + effectIndex;

    _FXLightning* lgt = static_cast<_FXLightning*>(
        cdc::Alloc::Default()->Alloc(sizeof(_FXLightning), cdc::kMemTagDefault));
    if (!lgt) {
        return nullptr;
    }
    std::memset(lgt, 0, sizeof(_FXLightning));
    lgt->header.continue_process = FX_ContinueLightning;
    lgt->header.fxInstance = instance;
    lgt->header.effectType = 0x83;
    lgt->header.type = static_cast<uint8_t>(params->type);
    lgt->header.lifeTime = params->lifeTime;
    lgt->header.group_id = static_cast<uint16_t>((groupOverride >= 0) ? groupOverride : params->group_id);

    lgt->deg = static_cast<uint16_t>(params->deg);
    lgt->deg_inc = static_cast<uint16_t>(params->deg_inc);
    lgt->startSeg = params->startSeg;
    lgt->endSeg = params->endSeg;
    lgt->start_offset = cdc::Vector3::Make(
        static_cast<float>(params->start_offset.x),
        static_cast<float>(params->start_offset.y),
        static_cast<float>(params->start_offset.z));
    lgt->end_offset = cdc::Vector3::Make(
        static_cast<float>(params->end_offset.x),
        static_cast<float>(params->end_offset.y),
        static_cast<float>(params->end_offset.z));
    lgt->has_start_offset = (params->start_offset.x != 0 || params->start_offset.y != 0 || params->start_offset.z != 0) ? 1 : 0;
    lgt->has_end_offset = (params->end_offset.x != 0 || params->end_offset.y != 0 || params->end_offset.z != 0) ? 1 : 0;
    lgt->end_fxInstance = endInstanceOverride ? endInstanceOverride : instance;
    lgt->width = params->width;
    lgt->endwidth = params->end_width;
    lgt->small_width = params->small_width;
    lgt->small_endwidth = params->end_small_width;
    lgt->matrixSeg = params->matrixSeg;
    lgt->matrixEndSeg = params->matrixEndSeg;
    lgt->segs = static_cast<int16_t>(params->segs);
    lgt->sine_size = params->sine_size;
    lgt->variation = params->variation;
    lgt->color = params->color;
    lgt->endcolor = params->endcolor;
    lgt->glow_color = params->glow_color;
    lgt->glow_endcolor = params->glow_endcolor;
    lgt->predator_offset = params->predator_offset;
    lgt->fade_edges = params->fade_edges;
    lgt->textureTile = params->textureTile;
    lgt->tpageid = params->tpageid;
    lgt->glow_tpageid = params->glow_tpageid;
    lgt->fadein_time = params->fadein_time;
    lgt->fadeout_time = params->fadeout_time;
    lgt->sortpush = params->sortpush;
    lgt->water_drawtype = params->water_drawtype_bits & 3u;
    lgt->begin_core_texturelist = params->begin_core_texturelist;
    lgt->end_core_texturelist = params->end_core_texturelist;
    lgt->main_core_texturelist = params->main_core_texturelist;
    lgt->begin_glow_texturelist = params->begin_glow_texturelist;
    lgt->end_glow_texturelist = params->end_glow_texturelist;
    lgt->main_glow_texturelist = params->main_glow_texturelist;
    lgt->tracer_length = static_cast<uint16_t>(params->tracer_length);
    lgt->tracer_speed = static_cast<uint16_t>(params->tracer_speed);

    FX_InsertGeneralEffect(&lgt->header);
    return lgt;
}

// Proc 93: Retail 0x0043bcb0 / PDB 0x0043cf40
float FX_Facing(const cdc::Vector3* pos, const cdc::Vector3* dir)
{
    if (!pos || !dir) {
        return 0.0f;
    }
    cdc::Vector3 toCam = cdc::Vector3::Make(s_camPos.x - pos->x, s_camPos.y - pos->y, s_camPos.z - pos->z);
    const float lenA = std::sqrt(toCam.x * toCam.x + toCam.y * toCam.y + toCam.z * toCam.z);
    const float lenB = std::sqrt(dir->x * dir->x + dir->y * dir->y + dir->z * dir->z);
    if (lenA <= 1e-6f || lenB <= 1e-6f) {
        return 0.0f;
    }
    return (toCam.x * dir->x + toCam.y * dir->y + toCam.z * dir->z) / (lenA * lenB);
}

// Proc 94: Retail 0x0043beb0 / PDB 0x0043d140
float FX_FacingCam(const cdc::Vector3* pos)
{
    if (!pos) {
        return 0.0f;
    }
    cdc::Vector3 camFwd = cdc::Vector3::Make(s_camMatrix.col1.x, s_camMatrix.col1.y, s_camMatrix.col1.z);
    return FX_Facing(pos, &camFwd);
}

// Proc 95: Retail 0x0043bfa0 / PDB 0x0043d230
float FX_Facing2(const cdc::Vector3* p0, const cdc::Vector3* p1)
{
    if (!p0 || !p1) {
        return 0.0f;
    }
    cdc::Vector3 dir = cdc::Vector3::Make(p1->x - p0->x, p1->y - p0->y, p1->z - p0->z);
    return FX_Facing(p0, &dir);
}

// ============================================================================
// Burn System, MiniSystem & Ribbon Start (Procs 96..103)
// ============================================================================

// Proc 96: Retail 0x0043c090 / PDB 0x0043d2f0 [LOC] FX_StartBurnDotSlow
static void FX_StartBurnDotSlow(FXModelFace* face, FXModelView* model, int count,
                                BaseInstance* instance, float b0, float b1, float b2,
                                int emitPoint, _FXBurn* burn)
{
    if (!face || !model || !instance || !burn || !model->verts) {
        return;
    }
    if (count < 0) {
        if ((MATH3D_rand() & 0xfff) > -count) {
            return;
        }
        count = 1;
    }
    const float thresh = static_cast<float>(emitPoint);
    if (b0 <= thresh && b1 <= thresh && b2 <= thresh) {
        return;
    }
    if (b0 >= thresh && b1 >= thresh && b2 >= thresh) {
        return;
    }
    if (b0 == b1 && b0 == b2) {
        return;
    }

    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->matrix) {
        return;
    }
    const FXModelVert& v0 = model->verts[face->v0];
    const FXModelVert& v1 = model->verts[face->v1];
    const FXModelVert& v2 = model->verts[face->v2];

    const cdc::Vector3 p0 = FX_TransformPoint(
        inst->matrix[v0.boneIdx],
        cdc::Vector3::Make(v0.x * model->scaleX, v0.y * model->scaleY, v0.z * model->scaleZ));
    const cdc::Vector3 p1 = FX_TransformPoint(
        inst->matrix[v1.boneIdx],
        cdc::Vector3::Make(v1.x * model->scaleX, v1.y * model->scaleY, v1.z * model->scaleZ));
    const cdc::Vector3 p2 = FX_TransformPoint(
        inst->matrix[v2.boneIdx],
        cdc::Vector3::Make(v2.x * model->scaleX, v2.y * model->scaleY, v2.z * model->scaleZ));

    cdc::Vector3 edgePts[2];
    int numPts = 0;

    if (b0 != b1) {
        if (b0 == thresh) {
            edgePts[numPts++] = p0;
        } else if (b1 == thresh) {
            edgePts[numPts++] = p1;
        } else {
            const float t = (thresh - b1) / (b0 - b1);
            if (t >= 0.0f && t <= 1.0f && numPts < 2) {
                FX_SLERP2(const_cast<cdc::Vector3*>(&p1), const_cast<cdc::Vector3*>(&p0), &edgePts[numPts++], t);
            }
        }
    }
    if (b0 != b2 && numPts < 2) {
        if (b0 == thresh) {
            edgePts[numPts++] = p0;
        } else if (b2 == thresh) {
            edgePts[numPts++] = p2;
        } else {
            const float t = (thresh - b2) / (b0 - b2);
            if (t >= 0.0f && t <= 1.0f) {
                FX_SLERP2(const_cast<cdc::Vector3*>(&p2), const_cast<cdc::Vector3*>(&p0), &edgePts[numPts++], t);
            }
        }
    }
    if (b1 != b2 && numPts < 2) {
        if (b1 == thresh) {
            edgePts[numPts++] = p1;
        } else if (b2 == thresh) {
            edgePts[numPts++] = p2;
        } else {
            const float t = (thresh - b2) / (b1 - b2);
            if (t >= 0.0f && t <= 1.0f) {
                FX_SLERP2(const_cast<cdc::Vector3*>(&p2), const_cast<cdc::Vector3*>(&p1), &edgePts[numPts++], t);
            }
        }
    }
    if (numPts < 2) {
        return;
    }

    const cdc::Vector3 camBias = FX_TransformNormal(s_camMatrix, cdc::Vector3::Make(0.0f, 0.0f, -64.0f));
    for (int i = 0; i < count; ++i) {
        const float t = static_cast<float>(MATH3D_rand() & 0xfff) * (1.0f / 4096.0f);
        cdc::Vector3 pt = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        FX_SLERP2(&edgePts[0], &edgePts[1], &pt, t);
        FXShortVec3 rel;
        rel.x = static_cast<int16_t>(pt.x + camBias.x - inst->position.x);
        rel.y = static_cast<int16_t>(pt.y + camBias.y - inst->position.y);
        rel.z = static_cast<int16_t>(pt.z + camBias.z - inst->position.z);

        if ((MATH3D_rand() & 1) != 0) {
            FX_InsertMiniParticle(burn->particleSystem1, &rel, burn->size1);
        } else {
            FX_InsertMiniParticle(burn->particleSystem2, &rel, burn->size2);
        }
    }
}

// Proc 97: Retail 0x0043c6e0 / PDB 0x0043d940 [LOC] FX_StartBurnDot
static void FX_StartBurnDot(int boneIdx, const cdc::Vector3* localPos, int count,
                            BaseInstance* instance, _FXBurn* burn)
{
    if (!localPos || !instance || !burn) {
        return;
    }
    if (count < 0) {
        if ((MATH3D_rand() & 0xfff) > -count) {
            return;
        }
        count = 1;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->matrix || count <= 0) {
        return;
    }

    const cdc::Vector3 worldPt = FX_TransformPoint(inst->matrix[boneIdx], *localPos);
    const int16_t baseX = static_cast<int16_t>(worldPt.x - inst->position.x);
    const int16_t baseY = static_cast<int16_t>(worldPt.y - inst->position.y);
    const int16_t baseZ = static_cast<int16_t>(worldPt.z - inst->position.z);

    for (int i = 0; i < count; ++i) {
        FXShortVec3 pos;
        pos.x = static_cast<int16_t>(baseX + (MATH3D_rand() & 7));
        pos.y = static_cast<int16_t>(baseY + (MATH3D_rand() & 7));
        pos.z = static_cast<int16_t>(baseZ + (MATH3D_rand() & 7));

        if ((MATH3D_rand() & 1) != 0) {
            FX_InsertMiniParticle(burn->particleSystem1, &pos, burn->size1);
        } else {
            pos.z = static_cast<int16_t>(pos.z + 8);
            FX_InsertMiniParticle(burn->particleSystem2, &pos, burn->size2);
        }
    }
}

// Proc 98: Retail 0x0043c8c0 / PDB 0x0043db20 [LOC] FX_Update_Burn
static void FX_Update_Burn(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    _FXBurn* burn = reinterpret_cast<_FXBurn*>(fx);
    FXBaseInstanceView* inst = reinterpret_cast<FXBaseInstanceView*>(burn->header.fxInstance);
    if (!inst || !inst->burnVerts || !inst->object || !inst->object->modelList) {
        FX_DeleteGeneralEffect(fx);
        return;
    }

    FXModelView* mdl = inst->object->modelList[inst->currentModel];
    if (!mdl || !mdl->faces || mdl->numVerts <= 0) {
        FX_DeleteGeneralEffect(fx);
        return;
    }

    uint8_t* burnCopy = static_cast<uint8_t*>(
        cdc::Alloc::Default()->Alloc(static_cast<size_t>(mdl->numVerts), cdc::kMemTagDefault));
    if (!burnCopy) {
        return;
    }
    std::memcpy(burnCopy, inst->burnVerts, static_cast<size_t>(mdl->numVerts));

    const int speedStep = static_cast<int>(burn->burn_speed) * FX_Frames;
    const int startFace = burn->currentFace;
    int facesToProcess = burn->facesPerFrame;
    if (startFace + facesToProcess > mdl->numFaces) {
        facesToProcess = mdl->numFaces - startFace;
    }
    burn->currentFace = static_cast<int16_t>(startFace + facesToProcess);
    if (burn->currentFace >= mdl->numFaces) {
        burn->currentFace = 0;
    }

    if (burn->particle_limit != 0 && facesToProcess > 0) {
        for (int i = 0; i < facesToProcess; ++i) {
            FXModelFace& face = mdl->faces[startFace + i];
            const uint8_t b0 = burnCopy[face.v0];
            const uint8_t b1 = burnCopy[face.v1];
            const uint8_t b2 = burnCopy[face.v2];
            if (((b0 | b1 | b2) & 0x7fu) == 0) {
                continue;
            }

            if (burn->slowParticleGenFlag) {
                FX_StartBurnDotSlow(
                    &face, mdl, burn->particle_limit, burn->header.fxInstance,
                    static_cast<float>(b0 & 0x7fu),
                    static_cast<float>(b1 & 0x7fu),
                    static_cast<float>(b2 & 0x7fu),
                    burn->particleEmitPoint, burn);
            } else {
                const FXModelVert& v0 = mdl->verts[face.v0];
                const cdc::Vector3 localPos = cdc::Vector3::Make(v0.x * mdl->scaleX, v0.y * mdl->scaleY, v0.z * mdl->scaleZ);
                FX_StartBurnDot(v0.boneIdx, &localPos, burn->particle_limit, burn->header.fxInstance, burn);
            }

            uint8_t maxVal = b0 & 0x7fu;
            if ((b1 & 0x7fu) > maxVal) maxVal = b1 & 0x7fu;
            if ((b2 & 0x7fu) > maxVal) maxVal = b2 & 0x7fu;
            if (maxVal >= static_cast<uint8_t>(burn->burn_threshold)) {
                int nextVal = static_cast<int>(maxVal) + speedStep;
                if (nextVal > 127) nextVal = 127;
                if ((inst->burnVerts[face.v0] & 0x7fu) < static_cast<uint8_t>(nextVal)) {
                    inst->burnVerts[face.v0] = static_cast<uint8_t>(nextVal);
                }
                if ((inst->burnVerts[face.v1] & 0x7fu) < static_cast<uint8_t>(nextVal)) {
                    inst->burnVerts[face.v1] = static_cast<uint8_t>(nextVal);
                }
                if ((inst->burnVerts[face.v2] & 0x7fu) < static_cast<uint8_t>(nextVal)) {
                    inst->burnVerts[face.v2] = static_cast<uint8_t>(nextVal);
                }
            }
        }
    }

    cdc::Alloc::Default()->Free(burnCopy);
}

// Proc 99: Retail 0x0043d070 / PDB 0x0043e2d0
int FX_PickBurnStartFromMarker(BaseInstance* instance, const cdc::Vector3* markerPos)
{
    if (!instance || !markerPos) {
        return 0;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->object || !inst->object->modelList || !inst->matrix) {
        return 0;
    }
    const FXModelView* mdl = inst->object->modelList[inst->currentModel];
    if (!mdl || !mdl->verts || mdl->numVerts <= 0) {
        return 0;
    }

    int bestIdx = 0;
    float bestDistSq = 1e30f;
    for (int i = 0; i < mdl->numVerts; ++i) {
        const FXModelVert& v = mdl->verts[i];
        const cdc::Vector3 wp = FX_TransformPoint(
            inst->matrix[v.boneIdx],
            cdc::Vector3::Make(v.x * mdl->scaleX, v.y * mdl->scaleY, v.z * mdl->scaleZ));
        const float dx = wp.x - markerPos->x;
        const float dy = wp.y - markerPos->y;
        const float dz = wp.z - markerPos->z;
        const float dSq = dx * dx + dy * dy + dz * dz;
        if (dSq < bestDistSq) {
            bestDistSq = dSq;
            bestIdx = i;
        }
    }
    return bestIdx;
}

// Proc 100: Retail 0x0043d230 / PDB 0x0043e490
_FXBurn* FX_StartInstanceBurn(BaseInstance* instance, int startVert, int burnSpeed,
                              int particleLimit, int size1, int size2)
{
    if (!instance) {
        return nullptr;
    }
    FXBaseInstanceView* inst = reinterpret_cast<FXBaseInstanceView*>(instance);
    if (!inst->object || !inst->object->modelList) {
        return nullptr;
    }
    const FXModelView* mdl = inst->object->modelList[inst->currentModel];
    if (!mdl || mdl->numVerts <= 0) {
        return nullptr;
    }

    if (!inst->burnVerts) {
        inst->burnVerts = static_cast<uint8_t*>(
            cdc::Alloc::Default()->Alloc(static_cast<size_t>(mdl->numVerts), cdc::kMemTagDefault));
        if (!inst->burnVerts) {
            return nullptr;
        }
        std::memset(inst->burnVerts, 0, static_cast<size_t>(mdl->numVerts));
    }
    if (startVert >= 0 && startVert < mdl->numVerts) {
        inst->burnVerts[startVert] = 1;
    }

    _FXBurn* burn = static_cast<_FXBurn*>(
        cdc::Alloc::Default()->Alloc(sizeof(_FXBurn), cdc::kMemTagDefault));
    if (!burn) {
        return nullptr;
    }
    std::memset(burn, 0, sizeof(_FXBurn));
    burn->header.continue_process = FX_Update_Burn;
    burn->header.fxInstance = instance;
    burn->header.effectType = 0x86;
    burn->header.lifeTime = -1;
    burn->burn_speed = static_cast<int16_t>(burnSpeed);
    burn->burn_threshold = 1;
    burn->particle_limit = static_cast<int16_t>(particleLimit);
    burn->size1 = static_cast<int16_t>(size1);
    burn->size2 = static_cast<int16_t>(size2);
    burn->facesPerFrame = static_cast<int16_t>((mdl->numFaces > 0) ? mdl->numFaces : 1);
    burn->particleEmitPoint = 64;
    burn->particleSystem1 = FX_AllocateMiniParticleSystem(64, 0, 1, 0xffff8020u);
    burn->particleSystem2 = FX_AllocateMiniParticleSystem(64, 0, 1, 0xffffc040u);

    FX_InsertGeneralEffect(&burn->header);
    return burn;
}

// Proc 101: Retail 0x0043d5f0 / PDB 0x0043e850
void FX_AdditionalBurnStart(BaseInstance* instance, const cdc::Vector3* markerPos)
{
    if (!instance || !markerPos) {
        return;
    }
    FXBaseInstanceView* inst = reinterpret_cast<FXBaseInstanceView*>(instance);
    if (!inst->burnVerts) {
        return;
    }
    const int vertIdx = FX_PickBurnStartFromMarker(instance, markerPos);
    if (inst->burnVerts[vertIdx] == 0) {
        inst->burnVerts[vertIdx] = 1;
    }
}

// Proc 102: Retail 0x0043d6f0 / PDB 0x0043e950
void FX_AddToMiniSystem(int sysIndex, int unitID, const cdc::Vector3* pos,
                        int tpageid, unsigned int color)
{
    if (!gFXT || !pos || sysIndex < 0 || sysIndex >= 4) {
        return;
    }
    FXMiniSystem* mini = gFXT->MiniSystems[sysIndex];
    if (!mini) {
        mini = static_cast<FXMiniSystem*>(
            cdc::Alloc::Default()->Alloc(sizeof(FXMiniSystem), cdc::kMemTagDefault));
        if (!mini) {
            return;
        }
        std::memset(mini, 0, sizeof(FXMiniSystem));
        mini->header.continue_process = FX_ContinueMiniSystemCandle;
        mini->header.effectType = 0x89;
        mini->header.lifeTime = -1;
        mini->unitID = static_cast<int16_t>(unitID);
        mini->particle_limit = 64;
        mini->particleSystem1 = FX_AllocateMiniParticleSystem(64, tpageid, 1, color);
        mini->emitterList = static_cast<FXShortVec3*>(
            cdc::Alloc::Default()->Alloc(sizeof(FXShortVec3) * 32, cdc::kMemTagDefault));
        gFXT->MiniSystems[sysIndex] = mini;
        FX_InsertGeneralEffect(&mini->header);
    }

    if (mini->emitterList && mini->numEmitters < 32) {
        FXShortVec3& slot = mini->emitterList[mini->numEmitters++];
        slot.x = static_cast<int16_t>(pos->x);
        slot.y = static_cast<int16_t>(pos->y);
        slot.z = static_cast<int16_t>(pos->z);
    }
}

// Proc 103: Retail 0x0043d960 / PDB 0x0043ebc0
_FXRibbon* FX_StartRibbon(BaseInstance* instance, int16_t startSegment, int16_t endSegment,
                          int16_t numberVerts, int16_t ribbonLifeTime, int16_t faceLifeTime,
                          int16_t startFadeValue, unsigned int startColor, unsigned int endColor,
                          int8_t transType, int tpageid, int16_t maxSteps, int16_t predatorOffset,
                          uint8_t fadeinTime, uint8_t fadeoutTime)
{
    if (!instance || numberVerts <= 0) {
        return nullptr;
    }
    _FXRibbon* ribbon = static_cast<_FXRibbon*>(
        cdc::Alloc::Default()->Alloc(sizeof(_FXRibbon), cdc::kMemTagDefault));
    if (!ribbon) {
        return nullptr;
    }
    std::memset(ribbon, 0, sizeof(_FXRibbon));

    ribbon->vertexPool = static_cast<cdc::Vector3*>(
        cdc::Alloc::Default()->Alloc(sizeof(cdc::Vector3) * static_cast<size_t>(numberVerts), cdc::kMemTagDefault));
    if (!ribbon->vertexPool) {
        cdc::Alloc::Default()->Free(ribbon);
        return nullptr;
    }
    std::memset(ribbon->vertexPool, 0, sizeof(cdc::Vector3) * static_cast<size_t>(numberVerts));

    ribbon->header.continue_process = FX_ContinueRibbon;
    ribbon->header.fxInstance = instance;
    ribbon->header.effectType = 0x81;
    ribbon->header.lifeTime = ribbonLifeTime;
    ribbon->numberVerts = numberVerts;
    ribbon->startSegment = static_cast<int8_t>(startSegment);
    ribbon->endSegment = static_cast<int8_t>(endSegment);
    ribbon->transparencyType = transType;
    ribbon->startColor = startColor;
    ribbon->endColor = endColor;
    ribbon->faceLifeTime = faceLifeTime;
    ribbon->startFadeValue = startFadeValue;
    ribbon->lastStartFadeValue = startFadeValue;
    ribbon->colorStepValue = (faceLifeTime > 0) ? static_cast<int16_t>(0x2000 / faceLifeTime) : 0x2000;
    ribbon->fadeStep = (faceLifeTime > 0) ? static_cast<int16_t>((0x2000 - startFadeValue) / faceLifeTime) : 0x2000;
    ribbon->tpageid = static_cast<unsigned int>(tpageid);
    ribbon->maxSteps = maxSteps;
    ribbon->predator_offset = predatorOffset;
    ribbon->fadein_time = fadeinTime;
    ribbon->fadeout_time = fadeoutTime;

    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (inst->matrix) {
        FX_UpdatePos(instance, startSegment, nullptr, &ribbon->vertexPool[0]);
        FX_UpdatePos(instance, endSegment, nullptr, &ribbon->vertexPool[1]);
        ribbon->endIndex = 2;
    } else {
        ribbon->endIndex = -1;
    }

    FX_InsertGeneralEffect(&ribbon->header);
    return ribbon;
}

// ============================================================================
// Part 2: Procs 104..147 (Retail 0x0043dbe0..0x004462b0 / PDB 0x0043ee50..0x004475cf)
// ============================================================================

static Object* s_fxObject = nullptr;                    // Retail 0x00f15464
static Object* s_waterFxObject = nullptr;               // Retail 0x00f1545c
static BaseInstance* s_playerInstance = nullptr;        // Retail 0x010e52bc
static int s_cinematicActive = 0;                       // Retail 0x010e56dc
static int s_weatherLightningActive = 0;                // Retail 0x01089d54
static int s_weatherRainResetTimer = 0;                 // Retail 0x01089d88
static int s_fxTimeAccum0 = 0;                          // Retail 0x0107f5f0
static int s_fxTimeAccum1 = 0;                          // Retail 0x0107f64c
static int s_fxTimeAccum2 = 0;                          // Retail 0x01088cd0
static int s_fxFrameDeltaInt = 1;                       // Retail 0x01082080
static int s_fxFrameDeltaAlt = 1;                       // Retail 0x01088ccc

static inline cdc::Matrix FX_BuildRotX(float angle)
{
    cdc::Matrix m;
    m.Identity();
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    m.col1.y = c;  m.col1.z = s;
    m.col2.y = -s; m.col2.z = c;
    return m;
}

static inline cdc::Matrix FX_BuildRotZ(float angle)
{
    cdc::Matrix m;
    m.Identity();
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    m.col0.x = c;  m.col0.y = s;
    m.col1.x = -s; m.col1.y = c;
    return m;
}

static inline cdc::Matrix FX_MulMatrix(const cdc::Matrix& a, const cdc::Matrix& b)
{
    cdc::Matrix r;
    r.Identity();
    const cdc::Vector* bc[4] = { &b.col0, &b.col1, &b.col2, &b.col3 };
    cdc::Vector* rc[4] = { &r.col0, &r.col1, &r.col2, &r.col3 };
    for (int i = 0; i < 4; ++i) {
        rc[i]->x = a.col0.x * bc[i]->x + a.col1.x * bc[i]->y + a.col2.x * bc[i]->z + a.col3.x * bc[i]->w;
        rc[i]->y = a.col0.y * bc[i]->x + a.col1.y * bc[i]->y + a.col2.y * bc[i]->z + a.col3.y * bc[i]->w;
        rc[i]->z = a.col0.z * bc[i]->x + a.col1.z * bc[i]->y + a.col2.z * bc[i]->z + a.col3.z * bc[i]->w;
        rc[i]->w = a.col0.w * bc[i]->x + a.col1.w * bc[i]->y + a.col2.w * bc[i]->z + a.col3.w * bc[i]->w;
    }
    return r;
}

// Proc 104: Retail 0x0043dbe0 / PDB 0x0043ee50 [LOC] FX_LightningCalcRotation
static void FX_LightningCalcRotation(BaseInstance* instance, int startSeg, int endSeg, cdc::Matrix* outMat)
{
    if (!outMat) {
        return;
    }
    outMat->Identity();
    if (!instance) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->matrix || startSeg < 0 || endSeg < 0) {
        return;
    }
    const cdc::Vector3 pStart = cdc::Vector3::Make(
        inst->matrix[startSeg].col3.x,
        inst->matrix[startSeg].col3.y,
        inst->matrix[startSeg].col3.z);
    const cdc::Vector3 pEnd = cdc::Vector3::Make(
        inst->matrix[endSeg].col3.x,
        inst->matrix[endSeg].col3.y,
        inst->matrix[endSeg].col3.z);

    cdc::Vector3 diff = cdc::Vector3::Make(pStart.x - pEnd.x, pStart.y - pEnd.y, pStart.z - pEnd.z);
    const float lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    if (lenSq <= 0.0001f) {
        return;
    }
    const float invLen = 1.0f / std::sqrt(lenSq);
    diff.x *= invLen;
    diff.y *= invLen;
    diff.z *= invLen;

    const float halfPi = 1.5707963f;
    const float pitch = halfPi - std::atan2(diff.z, std::sqrt(std::max(0.0f, 1.0f - diff.z * diff.z)));
    const float yaw = std::atan2(diff.y, diff.x) + halfPi;

    *outMat = FX_MulMatrix(FX_BuildRotZ(yaw), FX_BuildRotX(pitch));
    outMat->SetTrans(pEnd);
}

// Proc 105: Retail 0x0043dd50 / PDB 0x0043efc0
void FX_DrawLightning(_FXLightning* lightning, cdc::Matrix* wcTransform)
{
    if (!lightning || !wcTransform) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(lightning->header.fxInstance);
    cdc::Vector3 startPos = lightning->start_offset;
    cdc::Vector3 endPos = lightning->end_offset;

    if (lightning->header.type != 2 && lightning->matrixSeg == static_cast<int8_t>(0x81) && inst) {
        if (inst->matrix) {
            if (lightning->has_start_offset) {
                startPos = FX_TransformPoint(inst->matrix[lightning->startSeg], lightning->start_offset);
            } else {
                const cdc::Matrix& m = inst->matrix[lightning->startSeg];
                startPos = cdc::Vector3::Make(m.col3.x, m.col3.y, m.col3.z);
            }
        } else {
            startPos = inst->position;
        }
    }

    if (lightning->header.type == 0 && lightning->matrixSeg == static_cast<int8_t>(0x81)) {
        const FXBaseInstanceView* endInst = reinterpret_cast<const FXBaseInstanceView*>(
            lightning->end_fxInstance ? lightning->end_fxInstance : lightning->header.fxInstance);
        if (endInst) {
            if (endInst->matrix) {
                if (lightning->has_end_offset) {
                    endPos = FX_TransformPoint(endInst->matrix[lightning->endSeg], lightning->end_offset);
                } else {
                    const cdc::Matrix& m = endInst->matrix[lightning->endSeg];
                    endPos = cdc::Vector3::Make(m.col3.x, m.col3.y, m.col3.z);
                }
            } else {
                endPos = endInst->position;
            }
        }
    }

    if ((lightning->flags & 0x01) != 0) {
        if ((lightning->flags & 0x40) != 0) {
            startPos = lightning->start_save;
            endPos = lightning->end_save;
        } else {
            lightning->flags |= 0x40;
            lightning->start_save = startPos;
            lightning->end_save = endPos;
        }
    }

    if ((lightning->flags & 0x30) != 0 && inst && inst->matrix) {
        cdc::Matrix localMat;
        if ((lightning->flags & 0x10) != 0 && lightning->matrixSeg >= 0) {
            localMat = inst->matrix[lightning->matrixSeg];
        } else {
            FX_LightningCalcRotation(lightning->header.fxInstance, lightning->endSeg, lightning->startSeg, &localMat);
        }
        cdc::Matrix combined = FX_MulMatrix(*wcTransform, localMat);
        FXDRAW_Lightning(lightning, wcTransform, &combined, &startPos, &endPos);
    } else {
        FXDRAW_Lightning(lightning, wcTransform, nullptr, &startPos, &endPos);
    }
}

// Proc 106: Retail 0x0043e110 / PDB 0x0043f380
void FX_DoGlow(BaseInstance* instance, cdc::Matrix* wcTransform, FXGlowEffect* glow)
{
    (void)wcTransform;
    if (!instance || !glow) {
        return;
    }
    if (glow->aniTpageid) {
        int timer = static_cast<int>(glow->aniTextureRate) - FX_Frames;
        if (timer <= 0) {
            timer += static_cast<int>(glow->aniTextureTimerCurrent);
            int cur = static_cast<int>(glow->aniTextureCurrent) + 1;
            if (cur >= static_cast<int>(glow->aniTextureCount)) {
                cur = 0;
            }
            glow->aniTextureCurrent = static_cast<int8_t>(cur);
            glow->tpageid = glow->aniTpageid[cur];
        }
        glow->aniTextureRate = static_cast<uint8_t>(timer);
    }

    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->matrix) {
        return;
    }

    int blendMode = 1;
    const uint8_t blendBits = glow->flags & 0x18u;
    if (blendBits == 0x08u) blendMode = 2;
    else if (blendBits == 0x10u) blendMode = 3;
    else if (blendBits == 0x18u) blendMode = 4;

    unsigned int color = glow->currentColor;
    if (glow->numColors > 1 && glow->colorArray && glow->colorBlendCycle > 0) {
        const int cycle = glow->colorBlendCycle;
        const int total = static_cast<int>(glow->numColors) * cycle;
        const int t = (glow->diffTime + static_cast<int>(glow->startAngle) + cycle) % total;
        const int idx1 = (t / cycle) % glow->numColors;
        const int idx0 = (idx1 == 0) ? (glow->numColors - 1) : (idx1 - 1);
        int factor = ((t % cycle) << 12) / cycle;
        if (factor > 0x1000) factor = 0x1000;
        color = FX_LoadAverageColI_Local(glow->colorArray[idx0], glow->colorArray[idx1], 0x1000 - factor);
    }

    int fadeFactor = 0x1000;
    if (glow->fadein_time > 0 && glow->diffTime < glow->fadein_time) {
        fadeFactor = (glow->diffTime << 12) / glow->fadein_time;
    } else if (glow->header.lifeTime >= 0 && glow->fadeout_time > 0 && glow->header.lifeTime < glow->fadeout_time) {
        fadeFactor = (static_cast<int>(glow->header.lifeTime) << 12) / glow->fadeout_time;
    }
    if (fadeFactor < 4) {
        return;
    }
    if (fadeFactor < 0x1000) {
        if (blendBits != 0) {
            const uint32_t a = (((color >> 24) & 0xffu) * static_cast<uint32_t>(fadeFactor)) >> 12;
            color = (color & 0x00ffffffu) | ((a & 0xffu) << 24);
        } else {
            color = FX_FadeColor(color, 0x1000 - fadeFactor);
        }
    }

    if ((color & 0xff000000u) == 0 || (blendBits == 0 && (color & 0x00ffffffu) == 0)) {
        return;
    }

    cdc::Vector3 pos = glow->stay_in_place_position;
    if ((glow->flags & 0x20u) == 0) {
        const int seg = (glow->segment >= 0) ? glow->segment : 0;
        if ((glow->flags & 0x01u) != 0) {
            pos = FX_TransformPoint(inst->matrix[seg], glow->offset);
        } else {
            pos = cdc::Vector3::Make(inst->matrix[seg].col3.x, inst->matrix[seg].col3.y, inst->matrix[seg].col3.z);
        }
    }

    DRAWVERTEX verts[4];
    std::memset(verts, 0, sizeof(verts));
    const float size = static_cast<float>(glow->width) * (static_cast<float>(glow->current_width_scale) / 4096.0f);
    FXDRAW_DrawGlowQuad(
        verts, pos.x, pos.y, pos.z, size, color,
        glow->sortpush, blendMode, static_cast<unsigned int>(glow->tpageid),
        (glow->flags & 0x40u) ? 1 : 0);
}

// Proc 107: Retail 0x0043e890 / PDB 0x0043fb00
_FXRibbon* FX_StartGenericRibbon(BaseInstance* instance, Object* object, int effectIndex,
                                 int startSegOverride, int endSegOverride, int lifeOverride,
                                 int faceLifeOverride, int fromInit)
{
    if (!object) {
        return nullptr;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->gfxo || effectIndex < 0 || effectIndex >= obj->gfxo->RibbonFXCount) {
        return nullptr;
    }
    const uint8_t* base = reinterpret_cast<const uint8_t*>(obj->gfxo);
    const _GenericRibbonParams* params = reinterpret_cast<const _GenericRibbonParams*>(
        base + obj->gfxo->RibbonFXOffset) + effectIndex;

    if (fromInit != 0 && (params->OTPFlags & 1u) == 0) {
        return nullptr;
    }

    const int16_t startSeg = (startSegOverride != 0 || endSegOverride != 0)
        ? static_cast<int16_t>(startSegOverride) : static_cast<int16_t>(params->startSegment);
    const int16_t endSeg = (startSegOverride != 0 || endSegOverride != 0)
        ? static_cast<int16_t>(endSegOverride) : static_cast<int16_t>(params->endSegment);
    const int16_t life = (lifeOverride != 0) ? static_cast<int16_t>(lifeOverride) : params->ribbonLifeTime;
    const int16_t faceLife = (faceLifeOverride != 0) ? static_cast<int16_t>(faceLifeOverride) : params->faceLifeTime;

    int tpageid = params->tpageid;
    if (tpageid == 0) {
        Object* texObj = params->useInstanceModel ? object : s_fxObject;
        if (texObj) {
            tpageid = FX_GetAnimatedTextureID(texObj, params->model, params->texture);
        }
    }

    _FXRibbon* rib = FX_StartRibbon(
        instance, startSeg, endSeg, 2, life, faceLife,
        params->startFadeValue, params->startColor, params->endColor,
        static_cast<int8_t>((params->OTPFlags & 0xc0u) >> 6),
        tpageid, params->maxSteps, params->predator_offset,
        params->fadein_time, params->fadeout_time);
    if (rib) {
        rib->header.group_id = params->group_id;
        if (params->fadein_time != 0) {
            rib->lastStartFadeValue = 0x2000;
        }
    }
    return rib;
}

// Proc 108: Retail 0x0043e9f0 / PDB 0x0043fc60
_FXBlastringEffect* FX_StartGenericBlastring(BaseInstance* instance, Object* object,
                                             int effectIndex, int segOverride,
                                             int matSegOverride, int fromInit)
{
    if (!object) {
        return nullptr;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->gfxo || effectIndex < 0 || effectIndex >= obj->gfxo->BlastFXCount) {
        return nullptr;
    }
    const uint8_t* base = reinterpret_cast<const uint8_t*>(obj->gfxo);
    const _GenericBlastringParams* params = reinterpret_cast<const _GenericBlastringParams*>(
        base + obj->gfxo->BlastFXOffset) + effectIndex;

    if (fromInit != 0 && params->StartOnInit == 0) {
        return nullptr;
    }

    const int seg = (segOverride != 0) ? segOverride : params->segment;
    int matSeg = (matSegOverride != 0) ? matSegOverride : params->matrixSeg;
    if (matSeg == -126) {
        matSeg = 0;
    }

    cdc::Vector3 pos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    FX_UpdatePos(instance, seg, nullptr, &pos);

    int tpageid = params->tpageid;
    if (tpageid == 0 && params->texture != -1) {
        Object* texObj = params->useInstanceModel ? object : s_fxObject;
        if (!texObj) {
            return nullptr;
        }
        tpageid = FX_GetAnimatedTextureID(texObj, params->model, params->texture);
    }

    cdc::Matrix mat;
    mat.Identity();
    _FXBlastringEffect* blast = FX_DoBlastRing(
        instance, &pos, &mat, seg, params->radius, params->endRadius,
        params->colorchange_radius, params->size1, params->size2,
        static_cast<int>(params->vel) << 12, params->accl,
        params->height1, params->height2, params->height3,
        params->startColor, params->endColor,
        params->predator_offset, params->lifeTime, params->sortInWorld);
    if (blast) {
        blast->header.group_id = params->group_id;
        blast->matrix_segment = static_cast<int8_t>(matSeg);
        blast->tpageid = tpageid;
        blast->midcolorchange_radius = params->midcolorchange_radius;
        blast->midColor = params->midColor;
        if (params->stay_in_place) {
            blast->flags |= 2;
        }
        if (params->dfacade_flag) {
            blast->flags |= 1;
        }
        blast->offset = cdc::Vector3::Make(
            static_cast<float>(params->offset.x),
            static_cast<float>(params->offset.y),
            static_cast<float>(params->offset.z));
        blast->predator_direction = params->predator_direction;
        blast->uvScale = params->uvScale;
        blast->xScale = params->xScale;
        blast->yScale = params->yScale;
        blast->transparencyType = params->transparencyType;
        blast->size1_speed = static_cast<uint16_t>(params->size1_speed);
        blast->size2_speed = static_cast<uint16_t>(params->size2_speed);
        blast->offset_speed = cdc::Vector3::Make(
            static_cast<float>(params->offset_speed.x),
            static_cast<float>(params->offset_speed.y),
            static_cast<float>(params->offset_speed.z));
        blast->rotation_speed = cdc::Vector3::Make(
            static_cast<float>(params->rotation_speed.x) * (1.0f / 4096.0f),
            static_cast<float>(params->rotation_speed.y) * (1.0f / 4096.0f),
            static_cast<float>(params->rotation_speed.z) * (1.0f / 4096.0f));
        blast->deactivate_range_sq = static_cast<unsigned int>(params->deactivate_range) *
            static_cast<unsigned int>(params->deactivate_range);
        blast->water_drawtype = (blast->water_drawtype & 0xf0u) | (params->water_drawtype_bits & 0x0fu);
    }
    return blast;
}

// Proc 109: Retail 0x0043ed40 / PDB 0x0043ffc0
void FX_CastLight(BaseInstance* instance, int seg, int length, void* cinfo,
                  const cdc::Vector3* dir, int terrainOnly)
{
    if (!instance || !cinfo || !dir) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->matrix || seg < 0) {
        return;
    }
    uint8_t* ci = static_cast<uint8_t*>(cinfo);
    cdc::Vector3* pStart = reinterpret_cast<cdc::Vector3*>(ci + 0x30);
    cdc::Vector3* pEnd = reinterpret_cast<cdc::Vector3*>(ci + 0x40);
    uint32_t* pFlags = reinterpret_cast<uint32_t*>(ci + 0x50);

    const cdc::Vector3 zero = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    const cdc::Vector3 scaled = cdc::Vector3::Make(
        dir->x * static_cast<float>(length),
        dir->y * static_cast<float>(length),
        dir->z * static_cast<float>(length));

    *pStart = FX_TransformPoint(inst->matrix[seg], zero);
    *pEnd = FX_TransformPoint(inst->matrix[seg], scaled);
    *pFlags = terrainOnly ? 1u : 0x1fu;
}

// Proc 110: Retail 0x0043ee60 / PDB 0x004400e0
void FX_MarkTerrain(const cdc::Vector3* pos, const cdc::Vector3* normal, float angle,
                    int16_t tpageid, int size, int lifeTime, unsigned int startColor,
                    unsigned int endColor, _FX_PRIM* srcPrim)
{
    if (!pos || !normal || !gFXT) {
        return;
    }
    _FX_PRIM* prim = FX_GetPrim(gFXT);
    if (!prim) {
        return;
    }

    const float halfPi = 1.5707963f;
    const float pitch = halfPi - std::atan2(normal->z, std::sqrt(std::max(0.0f, 1.0f - normal->z * normal->z)));
    const float yaw = std::atan2(normal->y, normal->x) + halfPi;
    cdc::Matrix mat = FX_MulMatrix(FX_BuildRotZ(yaw), FX_BuildRotX(pitch));
    if (angle != 0.0f) {
        mat = FX_MulMatrix(mat, FX_BuildRotZ(angle));
    }
    mat.SetTrans(*pos);

    const float hs = static_cast<float>(size);
    const cdc::Vector3 c0 = FX_TransformPoint(mat, cdc::Vector3::Make(hs, -hs, 8.0f));
    const cdc::Vector3 c1 = FX_TransformPoint(mat, cdc::Vector3::Make(-hs, -hs, 8.0f));
    const cdc::Vector3 c2 = FX_TransformPoint(mat, cdc::Vector3::Make(hs, hs, 8.0f));
    const cdc::Vector3 c3 = FX_TransformPoint(mat, cdc::Vector3::Make(-hs, hs, 8.0f));

    prim->position = *pos;
    prim->position.w = 1.0f;
    prim->v0 = { c0.x, c0.y, c0.z };
    prim->v1 = { c1.x, c1.y, c1.z };
    prim->v2 = { c2.x, c2.y, c2.z };
    prim->v3 = { c3.x, c3.y, c3.z };
    prim->flags = 0x00000c08u;
    if (srcPrim) {
        prim->flags2 |= (srcPrim->flags2 & 0x7u);
    }
    prim->tpageid = tpageid;
    prim->startColor = startColor;
    prim->color = startColor;
    prim->endColor = endColor;
    prim->colorFadeValue = 0;
    prim->colorFadeStep = (lifeTime > 0) ? static_cast<int16_t>(0x2000 / lifeTime) : 0x2000;
    prim->timeToLive = (lifeTime >= 1) ? static_cast<int16_t>(lifeTime * 2 - 1) : 1;

    if (prim->primNumber >= 0 && prim->primNumber < kFXPrimPoolSize && gFXT->fxprim_process_funcs) {
        gFXT->fxprim_process_funcs[prim->primNumber] = [](_FX_PRIM* p, _FXTracker* t) {
            FX_StandardFXPrimProcess(p, t, FX_Frames);
        };
    }
}

// Proc 111: Retail 0x0043f1a0 / PDB 0x00440420
int FX_CollideAndSpatter(_FX_PRIM* fxPrim, const cdc::Vector3* oldPos)
{
    if (!fxPrim || !oldPos) {
        return 0;
    }
    const uint32_t flags = fxPrim->flags;
    if ((flags & 0x02000000u) != 0) {
        const int zCheck = static_cast<int>(fxPrim->position.z) + static_cast<int>(fxPrim->spatter_lifetime);
        if (zCheck < static_cast<int>(fxPrim->v2.z)) {
            fxPrim->flags &= ~0x00004000u;
        }
    }
    return 1;
}

// Proc 112: Retail 0x0043f6e0 / PDB 0x00440960
void FX_StandardFXPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim) {
        return;
    }
    int ttl = fxPrim->timeToLive;
    if (ttl >= 0) {
        ttl -= frames;
        if (ttl < 0) {
            ttl = 0;
        }
        fxPrim->timeToLive = static_cast<int16_t>(ttl);
    }

    uint32_t flags = fxPrim->flags;
    if (ttl == 0 && (flags & 0x00400000u) == 0) {
        if (fxPrim->colorFadeValue == 0 && (flags & 0x00000800u) != 0) {
            fxPrim->colorFadeValue = 1;
            frames = 2;
        } else {
            FX_DieProcessSubemitter(fxPrim, fxTracker);
            return;
        }
    }

    if ((flags & 0x00000880u) != 0 && frames > 0) {
        float scale = fxPrim->v0.y;
        int colorFade = fxPrim->colorFadeValue;
        const bool doScale = (flags & 0x00000080u) != 0;
        const bool hasMid = (flags & 0x10000000u) != 0;
        for (int f = 0; f < frames; ++f) {
            if (doScale) {
                scale -= fxPrim->scale_speed;
            }
            colorFade += fxPrim->colorFadeStep;
            if (hasMid && colorFade > 0x1fff) {
                FX_SwitchToNextMidValue(fxPrim, fxTracker, 0);
                colorFade -= 0x2000;
            }
        }
        if (colorFade > 0x2000) {
            colorFade = 0x2000;
        }
        fxPrim->colorFadeValue = static_cast<int16_t>(colorFade);
        if ((flags & 0x00000800u) != 0) {
            const int factor = 0x1000 - (colorFade / 2);
            fxPrim->color = FX_LoadAverageColI_Local(fxPrim->startColor, fxPrim->endColor, factor);
        }
        if (doScale) {
            if (scale <= 0.0f) {
                if ((flags & 0x00400000u) == 0) {
                    FX_DieProcessSubemitter(fxPrim, fxTracker);
                    return;
                }
                scale = 0.0f;
            }
            fxPrim->v0.y = scale;
        }
    }

    if ((flags & 0x00000008u) == 0) {
        const cdc::Vector3 oldPos = fxPrim->position;
        for (int f = 0; f < frames; ++f) {
            fxPrim->Vel.x += fxPrim->Accl.x;
            fxPrim->Vel.y += fxPrim->Accl.y;
            fxPrim->Vel.z += fxPrim->Accl.z;

            if ((flags & 0x01000000u) != 0) {
                fxPrim->v2.x += fxPrim->Vel.x;
                fxPrim->v2.y += fxPrim->Vel.y;
                fxPrim->v2.z += fxPrim->Vel.z;
            } else {
                fxPrim->position.x += fxPrim->Vel.x;
                fxPrim->position.y += fxPrim->Vel.y;
                fxPrim->position.z += fxPrim->Vel.z;
            }
        }

        if ((flags & 0x01000000u) != 0 && fxPrim->attach_fxInstance) {
            const cdc::Vector3 localOff = cdc::Vector3::Make(fxPrim->v2.x, fxPrim->v2.y, fxPrim->v2.z);
            FX_UpdatePos(fxPrim->attach_fxInstance, fxPrim->segment, &localOff, &fxPrim->position);
        }

        if ((flags & 0x00010000u) != 0) {
            fxPrim->v1.z += fxPrim->v3.z * s_fxFrameDelta;
            if (fxPrim->v1.z > 1.0f) fxPrim->v1.z -= 1.0f;
            else if (fxPrim->v1.z < 0.0f) fxPrim->v1.z += 1.0f;
            for (int f = 0; f < frames; ++f) {
                fxPrim->v3.z += fxPrim->v3.x;
            }
        } else if ((flags & 0x20000000u) != 0) {
            fxPrim->v1.x += fxPrim->v3.x * s_fxFrameDelta;
            fxPrim->v1.y += fxPrim->v3.y * s_fxFrameDelta;
            fxPrim->v1.z += fxPrim->v3.z * s_fxFrameDelta;
        }

        if ((flags & 0x00004020u) != 0) {
            if (!FX_CollideAndSpatter(fxPrim, &oldPos)) {
                return;
            }
        }
    }

    if ((flags & 0x00800000u) != 0 && fxPrim->aniTpageid) {
        int timer = static_cast<int>(fxPrim->aniTextureTimerCurrent) - frames;
        if (timer <= 0) {
            timer += static_cast<int>(fxPrim->aniTextureRate);
            int cur = static_cast<int>(fxPrim->aniTextureCurrent) + 1;
            if (cur >= static_cast<int>(fxPrim->aniTextureCount)) {
                if ((flags & 0x00020000u) != 0) {
                    fxPrim->flags &= ~0x00800100u;
                    cur = static_cast<int>(fxPrim->aniTextureCount) - 1;
                } else {
                    cur = 0;
                }
            }
            fxPrim->aniTextureCurrent = static_cast<int8_t>(cur);
            fxPrim->tpageid = static_cast<int16_t>(fxPrim->aniTpageid[cur]);
            if ((fxPrim->flags & 0x00000100u) != 0) {
                int nextIdx = cur + 1;
                if (nextIdx >= static_cast<int>(fxPrim->aniTextureCount)) {
                    nextIdx = ((fxPrim->flags & 0x00020000u) != 0) ? (static_cast<int>(fxPrim->aniTextureCount) - 1) : 0;
                }
                fxPrim->tpageid_next = static_cast<int16_t>(fxPrim->aniTpageid[nextIdx]);
            }
        }
        fxPrim->aniTextureTimerCurrent = static_cast<int8_t>(timer);
    }
}

// Proc 113: Retail 0x0043fce0 / PDB 0x00440f60
void FX_AttachedParticlePrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim) {
        return;
    }
    if (fxPrim->attach_fxInstance) {
        const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(fxPrim->attach_fxInstance);
        if (inst->matrix && fxPrim->segment >= 0) {
            const float follow = fxPrim->v2.y;
            const cdc::Matrix& curM = inst->matrix[fxPrim->segment];
            fxPrim->position.x += (curM.col3.x - fxPrim->position.x) * follow * 0.0f;
        }
    }
    FX_StandardFXPrimProcess(fxPrim, fxTracker, frames);
}

// Proc 114: Retail 0x0043fd90 / PDB 0x00441010
void FX_FlamePrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim || !fxPrim->attach_fxInstance) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(fxPrim->attach_fxInstance);
    if (!inst->matrix) {
        return;
    }
    FX_StandardFXPrimProcess(fxPrim, fxTracker, frames);
}

// Proc 115: Retail 0x0043feb0 / PDB 0x00441130
void FX_MonsterFlamePrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim || !fxPrim->attach_fxInstance) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(fxPrim->attach_fxInstance);
    if (!inst->matrix) {
        return;
    }
    FX_StandardFXPrimProcess(fxPrim, fxTracker, frames);
}

// Proc 116: Retail 0x0043ffd0 / PDB 0x00441250
void FX_DFacadeParticleSetup(_FX_PRIM* fxPrim, const cdc::Vector3* pos, int16_t size,
                             int16_t sortPush, unsigned int color, const cdc::Vector3* vel,
                             const cdc::Vector3* accl, _FXTracker* fxTracker, int16_t lifeTime)
{
    if (!fxPrim || !pos) {
        return;
    }
    fxPrim->position = *pos;
    fxPrim->v0.x = static_cast<float>(size);
    fxPrim->v0.y = 1.0f;
    fxPrim->v0.z = static_cast<float>(sortPush);
    if (sortPush != 0) {
        fxPrim->flags |= 0x00000200u;
    }
    fxPrim->color = color;
    fxPrim->endColor = 0x80000000u;
    if (fxTracker && fxTracker->fxprim_process_funcs && fxPrim->primNumber >= 0 && fxPrim->primNumber < kFXPrimPoolSize) {
        fxTracker->fxprim_process_funcs[fxPrim->primNumber] = [](_FX_PRIM* p, _FXTracker* t) {
            FX_StandardFXPrimProcess(p, t, FX_Frames);
        };
    }
    if (vel) {
        fxPrim->Vel.x = vel->x * 0.5f;
        fxPrim->Vel.y = vel->y * 0.5f;
        fxPrim->Vel.z = vel->z * 0.5f;
    } else {
        fxPrim->Vel = { 0.0f, 0.0f, 0.0f };
    }
    if (accl) {
        fxPrim->Accl.x = accl->x * 0.25f;
        fxPrim->Accl.y = accl->y * 0.25f;
        fxPrim->Accl.z = accl->z * 0.25f;
    } else {
        fxPrim->Accl = { 0.0f, 0.0f, 0.0f };
    }
    fxPrim->timeToLive = (lifeTime == -1) ? -1 : static_cast<int16_t>(lifeTime * 2 - 1);
}

// Proc 117: Retail 0x004400e0 / PDB 0x00441360
void FX_ContinueRain(_FXTracker* fxTracker)
{
    (void)fxTracker;
    if (s_rainLightningTimer < 0x1000) {
        s_rainLightningTimer += FX_Frames * 4;
        if (s_rainLightningTimer > 0x1000) {
            s_rainLightningTimer = 0x1000;
        }
    }
    const int effectiveRate = (s_rainRate * s_rainLightningTimer) >> 12;
    if (s_playerInstance && effectiveRate > 0) {
        const FXBaseInstanceView* pInst = reinterpret_cast<const FXBaseInstanceView*>(s_playerInstance);
        if (pInst->object && pInst->object->modelList && pInst->currentModel >= 0) {
            FXModelView* mdl = pInst->object->modelList[pInst->currentModel];
            const int drops = effectiveRate >> 6;
            for (int i = 0; i < drops; ++i) {
                cdc::Vector3 hitPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
                if (FX_RainRaz(mdl, s_playerInstance, &hitPos)) {
                    _FX_PRIM* prim = FX_GetPrim(gFXT);
                    if (prim) {
                        prim->position = hitPos;
                        prim->timeToLive = 8;
                        prim->color = 0x80101010u;
                    }
                }
            }
        }
    }

    const int spawnCount = (effectiveRate > 0) ? (effectiveRate >> 5) : 0;
    for (int i = 0; i < spawnCount; ++i) {
        _WeatherPrim* prim = FX_GetWeatherPrim();
        if (!prim) {
            break;
        }
        cdc::Vector3 screenPt = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        FX_GetRandomScreenPtSnowf(&screenPt, static_cast<float>((MATH3D_rand() % 0x2000) + 0x200));
        cdc::Vector3 worldPt = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
        FX_ConvertCamPersToWorldf(&screenPt, &worldPt);

        prim->x = static_cast<int16_t>(worldPt.x);
        prim->y = static_cast<int16_t>(worldPt.y);
        prim->z = static_cast<int16_t>(worldPt.z);
        prim->xvel = static_cast<int16_t>(s_windVelX);
        prim->yvel = static_cast<int16_t>(s_windVelY);
        prim->zvel = -48;
        prim->lifetime = 60;
        prim->floorz = static_cast<int16_t>(worldPt.z - 2048.0f);
        prim->xscale = 2;
        prim->yscale = 16;
        ++s_numRainPrims;
    }
}

// Proc 118: Retail 0x00440830 / PDB 0x00441ab0 [LOC] FX_ContinueParticleGen
static void FX_ContinueParticleGen(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    if (!fx || !fxTracker) {
        return;
    }
    FXParticleGen* gen = reinterpret_cast<FXParticleGen*>(fx);
    if (gen->deactivate_range_sq != 0 && gen->header.fxInstance) {
        const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(gen->header.fxInstance);
        const float dx = inst->position.x - s_camPos.x;
        const float dy = inst->position.y - s_camPos.y;
        const float dz = inst->position.z - s_camPos.z;
        const float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq > static_cast<float>(gen->deactivate_range_sq)) {
            FX_DecrementParticleGen(gen);
            return;
        }
    }

    gen->birthTimeCounter += gen->numBirthParticles * s_fxFrameDelta;
    int toBirth = static_cast<int>(gen->birthTimeCounter);
    if (toBirth > 0) {
        gen->birthTimeCounter -= static_cast<float>(toBirth);
    }

    const FXParticleGenColorSize* colorList = reinterpret_cast<const FXParticleGenColorSize*>(gen->colorSizeList);

    for (int i = 0; i < toBirth; ++i) {
        _FX_PRIM* prim = FX_GetPrim(fxTracker);
        if (!prim) {
            break;
        }

        cdc::Vector3 spawnPos = gen->stay_in_place_position;
        if (gen->header.fxInstance && (gen->flag_bits2 & 0x04u) == 0) {
            const cdc::Vector3 off = cdc::Vector3::Make(gen->offset.x, gen->offset.y, gen->offset.z);
            FX_UpdatePos(gen->header.fxInstance, gen->startSegment, &off, &spawnPos);
        }

        if (gen->birthRadius > 0) {
            const int r = gen->birthRadius;
            spawnPos.x += static_cast<float>((MATH3D_rand() % (r * 2 + 1)) - r);
            spawnPos.y += static_cast<float>((MATH3D_rand() % (r * 2 + 1)) - r);
            spawnPos.z += static_cast<float>((MATH3D_rand() % (r * 2 + 1)) - r);
        }

        prim->position = spawnPos;
        prim->attach_fxInstance = gen->header.fxInstance;
        prim->segment = gen->startSegment;
        prim->primGroupID = static_cast<int8_t>(gen->primGroupID);
        prim->drawgroup = gen->drawgroup;
        prim->tpageid = static_cast<int16_t>(gen->tpageid);
        prim->predator_offset = static_cast<int8_t>(gen->predator_offset);
        prim->v0.x = static_cast<float>(colorList[0].size);
        prim->v0.y = gen->startScale;
        prim->v0.z = static_cast<float>(gen->sortpush * 4);
        if (gen->sortpush != 0) {
            prim->flags |= 0x00000200u;
        }

        prim->Vel.x = gen->direction.x;
        prim->Vel.y = gen->direction.y;
        prim->Vel.z = gen->direction.z;
        if (gen->movementRand.x != 0.0f) {
            prim->Vel.x += ((static_cast<float>(MATH3D_rand() & 0xfff) / 2048.0f) - 1.0f) * gen->movementRand.x;
        }
        if (gen->movementRand.y != 0.0f) {
            prim->Vel.y += ((static_cast<float>(MATH3D_rand() & 0xfff) / 2048.0f) - 1.0f) * gen->movementRand.y;
        }
        if (gen->movementRand.z != 0.0f) {
            prim->Vel.z += ((static_cast<float>(MATH3D_rand() & 0xfff) / 2048.0f) - 1.0f) * gen->movementRand.z;
        }

        prim->Accl = gen->acceleration;

        int life = gen->primLifeTime;
        if (gen->primLifeTimeRand > 0) {
            life += (MATH3D_rand() % (static_cast<int>(gen->primLifeTimeRand) + 1));
        }
        if (life < 1) {
            life = 1;
        }
        prim->timeToLive = static_cast<int16_t>(life * 2 - 1);
        prim->startColor = colorList[0].color;
        prim->color = colorList[0].color;
        prim->endColor = (gen->numColors > 1) ? colorList[1].color : colorList[0].color;
        prim->colorFadeValue = 0;
        prim->colorFadeStep = static_cast<int16_t>(0x2000 / life);
        prim->flags |= 0x00000800u;

        if (gen->aniTpageid && gen->aniTextureCount > 0) {
            prim->aniTpageid = gen->aniTpageid;
            prim->aniTextureCurrent = 0;
            prim->aniTextureCount = gen->aniTextureCount;
            prim->aniTextureRate = static_cast<int8_t>(gen->aniTextureRate ? gen->aniTextureRate : 1);
            prim->aniTextureTimerCurrent = prim->aniTextureRate;
            prim->tpageid = static_cast<int16_t>(gen->aniTpageid[0]);
            prim->flags |= 0x00800000u;
        }

        if (prim->primNumber >= 0 && prim->primNumber < kFXPrimPoolSize && fxTracker->fxprim_process_funcs) {
            fxTracker->fxprim_process_funcs[prim->primNumber] = gen->fxprim_process
                ? gen->fxprim_process
                : [](_FX_PRIM* p, _FXTracker* t) { FX_StandardFXPrimProcess(p, t, FX_Frames); };
        }

        FX_Sprite_Insert(&fxTracker->usedPrimListSprite, prim);
    }

    FX_DecrementParticleGen(gen);
}

// Proc 119: Retail 0x004429c0 / PDB 0x00443c40
void FX_MakeParticleTexFX(_FX_PRIM* fxPrim, const cdc::Vector3* pos, Object* object,
                          int model, int texture, const cdc::Vector3* vel,
                          const cdc::Vector3* accl, unsigned int color, int size, int lifeTime)
{
    if (!object) {
        object = s_fxObject;
    }
    if (!object || !fxPrim || !pos) {
        return;
    }
    FX_DFacadeParticleSetup(
        fxPrim, pos, static_cast<int16_t>(size), 0, color, vel, accl, gFXT, static_cast<int16_t>(lifeTime));
    fxPrim->tpageid = static_cast<int16_t>(FX_GetAnimatedTextureID(object, model, texture));
    fxPrim->flags |= 0x00000800u;
    fxPrim->colorFadeValue = 0;
    fxPrim->startColor = color;
    fxPrim->color = color;
    fxPrim->colorFadeStep = (lifeTime > 0) ? static_cast<int16_t>(0x2000 / lifeTime) : 0x2000;
    if ((color & 0xff000000u) != 0x80000000u) {
        fxPrim->flags2 |= 1u;
        fxPrim->endColor = color & 0x00ffffffu;
    }
}

// Proc 120: Retail 0x00442a70 / PDB 0x00443cf0 [LOC] FX_DrawAllGeneralEffects
static void FX_DrawAllGeneralEffects(VertexPool* vpool)
{
    _FXGeneralEffect* cur = FX_GeneralEffectTracker;
    while (cur) {
        _FXGeneralEffect* next = cur->next;
        const uint8_t effType = cur->effectType;
        if ((effType & 0x40u) == 0 && (effType & 0x80u) != 0) {
            if (effType == 0x8a) {
                FXDRAW_Draw_Particle_Ribbon(&s_camMatrix, reinterpret_cast<FXParticleGen*>(cur), gFXT);
            } else if (effType == 0x83) {
                FX_DoGlow(cur->fxInstance, &s_camMatrix, reinterpret_cast<FXGlowEffect*>(cur));
            } else if (effType == 0x82) {
                if ((cur->type & 7u) != 0) {
                    FXDRAW_HalvePlaneGetRingPoints(
                        reinterpret_cast<Instance*>(cur->fxInstance),
                        &s_camMatrix, vpool, reinterpret_cast<_FXCutplane*>(cur));
                }
            } else if (effType == 0x84) {
                FX_DrawBlastring(reinterpret_cast<_FXBlastringEffect*>(cur));
            } else if (effType == 0x87) {
                FX_DrawLightning(reinterpret_cast<_FXLightning*>(cur), &s_camMatrix);
            } else if (effType == 0x88) {
                FX_DrawFlash(reinterpret_cast<_FXFlash*>(cur));
            } else if (effType == 0x8c) {
                _FXBurn* burn = reinterpret_cast<_FXBurn*>(cur);
                if (burn->particleSystem1) {
                    FXDRAW_DrawMiniParticles(burn->particleSystem1);
                }
                if (burn->particleSystem2) {
                    FXDRAW_DrawMiniParticles(burn->particleSystem2);
                }
            } else if (effType == 0x8d) {
                FXMiniSystem* mini = reinterpret_cast<FXMiniSystem*>(cur);
                if (mini->particleSystem1) {
                    FXDRAW_DrawMiniParticles(mini->particleSystem1);
                }
            }
        }
        cur = next;
    }
}

// Proc 121: Retail 0x00442ba0 / PDB 0x00443e20 [LOC] FX_ContinueDynamicLight
static void FX_ContinueDynamicLight(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    _FXFlashLight* fl = reinterpret_cast<_FXFlashLight*>(fx);
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(fl->header.fxInstance);
    if (!inst || !inst->matrix) {
        return;
    }

    if (fl->header.type == 0) {
        const cdc::Vector3 zAxis = cdc::Vector3::Make(0.0f, 0.0f, 1.0f);
        const cdc::Vector3 worldDir = FX_TransformNormal(inst->matrix[fl->startSegment], zAxis);
        FX_CastLight(
            fl->header.fxInstance, fl->startSegment,
            -static_cast<int>(fl->length), fl->CInfo, &worldDir, fl->terrainOnlyFlag);
    } else if (fl->header.type == 1) {
        const cdc::Matrix& m0 = inst->matrix[fl->startSegment];
        const cdc::Matrix& m1 = inst->matrix[fl->endSegment];
        const cdc::Vector3 p0 = cdc::Vector3::Make(m0.col3.x, m0.col3.y, m0.col3.z);
        const cdc::Vector3 p1 = cdc::Vector3::Make(m1.col3.x, m1.col3.y, m1.col3.z);
        cdc::Vector3 diff = cdc::Vector3::Make(p1.x - p0.x, p1.y - p0.y, p1.z - p0.z);
        const float len = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
        if (len <= 0.0f) {
            return;
        }
        fl->v1 = p1;
    }
}

// Proc 122: Retail 0x00442f10 / PDB 0x00444190
_FXFlashLight* FX_StartDynamicLight(BaseInstance* instance, Object* object,
                                    int effectIndex, int segOverride, int fromInit)
{
    (void)segOverride;
    if (!object) {
        return nullptr;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->gfxo || effectIndex < 0 || effectIndex >= obj->gfxo->LightFXCount) {
        return nullptr;
    }
    const uint8_t* base = reinterpret_cast<const uint8_t*>(obj->gfxo);
    const _GenericDynamicLightParams* params = reinterpret_cast<const _GenericDynamicLightParams*>(
        base + obj->gfxo->LightFXOffset) + effectIndex;

    if (fromInit != 0 && params->StartOnInit == 0) {
        return nullptr;
    }
    if (params->length == 0 && params->type != 1) {
        return nullptr;
    }

    _FXFlashLight* fl = static_cast<_FXFlashLight*>(
        cdc::Alloc::Default()->Alloc(sizeof(_FXFlashLight), cdc::kMemTagDefault));
    if (!fl) {
        return nullptr;
    }
    std::memset(fl, 0, sizeof(_FXFlashLight));
    fl->header.continue_process = FX_ContinueDynamicLight;
    fl->header.fxInstance = instance;
    fl->header.effectType = 0x09;
    fl->header.type = static_cast<uint8_t>(params->type);
    fl->header.lifeTime = -1;
    fl->header.group_id = params->group_id;
    fl->length = static_cast<float>(params->length);
    fl->startSegment = params->startSegment;
    fl->endSegment = params->endSegment;
    fl->rMin = params->rMin;
    fl->gMin = params->gMin;
    fl->bMin = params->bMin;
    fl->rMax = params->rMax;
    fl->gMax = params->gMax;
    fl->bMax = params->bMax;
    fl->minRadius = static_cast<float>(params->minRadius);
    fl->maxRadius = static_cast<float>(params->maxRadius);
    fl->terrainOnlyFlag = params->terrainOnly;
    fl->Priority = params->Priority;

    FX_InsertGeneralEffect(&fl->header);
    return fl;
}

// Proc 123: Retail 0x00443100 / PDB 0x00444390
void FX_LeaveFootprint(cdc::Vector3* pos, cdc::Vector3* normal, float speedZ, IndexedFace* face, int bone)
{
    if (!pos || !normal || normal->z <= 0.5f || !gFXT) {
        return;
    }
    int texIdx = 0;
    unsigned int startCol = 0x40808080u;
    if (face) {
        const uint8_t matId = *(reinterpret_cast<const uint8_t*>(face) + 9);
        if (matId == 2 || matId == 3) {
            s_footprintCount = 32;
            s_footprintLastTime = FX_Frames;
            return;
        } else if (matId == 7 || matId == 14) {
            s_footprintCount = 32;
            s_footprintLastTime = FX_Frames;
            texIdx = 2;
        } else if (matId == 5 || matId == 8) {
            s_footprintCount = 16;
            s_footprintLastTime = FX_Frames;
            texIdx = 1;
        } else {
            if (s_footprintCount <= 0) {
                return;
            }
            int alpha = ((s_footprintCount << 12) / 32);
            if (alpha > 0x400) alpha = 0x800;
            else alpha *= 2;
            alpha = (alpha / 32) - 1;
            if (alpha < 0) alpha = 0;
            --s_footprintCount;
            startCol = (static_cast<unsigned int>(alpha & 0xff) << 24) | 0x00808080u;
        }
    }

    _FX_PRIM* prim = FX_GetPrim(gFXT);
    if (!prim) {
        return;
    }
    const float pitch = -std::atan2(normal->y, normal->z);
    const float roll = std::atan2(normal->x, std::sqrt(std::max(0.0f, 1.0f - normal->x * normal->x)));
    cdc::Matrix mat = FX_MulMatrix(FX_BuildRotZ(speedZ), FX_BuildRotX(pitch));
    (void)roll;
    cdc::Vector3 raised = *pos;
    raised.z += 2.0f;
    mat.SetTrans(raised);

    const cdc::Vector3 c0 = FX_TransformPoint(mat, cdc::Vector3::Make(22.0f, -30.0f, 0.0f));
    const cdc::Vector3 c1 = FX_TransformPoint(mat, cdc::Vector3::Make(-22.0f, -30.0f, 0.0f));
    const cdc::Vector3 c2 = FX_TransformPoint(mat, cdc::Vector3::Make(22.0f, 60.0f, 0.0f));
    const cdc::Vector3 c3 = FX_TransformPoint(mat, cdc::Vector3::Make(-22.0f, 60.0f, 0.0f));

    prim->position = *pos;
    prim->position.w = 1.0f;
    prim->v0 = { c0.x, c0.y, c0.z };
    prim->v1 = { c1.x, c1.y, c1.z };
    prim->v2 = { c2.x, c2.y, c2.z };
    prim->v3 = { c3.x, c3.y, c3.z };
    prim->flags = 0x00000e08u;
    if (bone == 0x6b) {
        prim->flags |= 0x00000040u;
    }
    prim->flags2 = 1;
    prim->tpageid = s_fxObject ? static_cast<int16_t>(FX_GetAnimatedTextureID(s_fxObject, 2, texIdx)) : 0;
    prim->startColor = startCol;
    prim->color = startCol;
    prim->endColor = 0x00808080u;
    prim->quad_sortpush = static_cast<int16_t>(0x8001);
    prim->colorFadeValue = 0;
    prim->colorFadeStep = 0x36;
    prim->timeToLive = 0x12b;
    if (prim->primNumber >= 0 && prim->primNumber < kFXPrimPoolSize && gFXT->fxprim_process_funcs) {
        gFXT->fxprim_process_funcs[prim->primNumber] = [](_FX_PRIM* p, _FXTracker* t) {
            FX_StandardFXPrimProcess(p, t, FX_Frames);
        };
    }
}

// Proc 124: Retail 0x004434e0 / PDB 0x00444780
FXParticleGen* FX_GetParticleGen(BaseInstance* instance, int8_t startSeg)
{
    FXParticleGen* gen = static_cast<FXParticleGen*>(
        cdc::Alloc::Default()->Alloc(sizeof(FXParticleGen), cdc::kMemTagDefault));
    if (!gen) {
        return nullptr;
    }
    std::memset(gen, 0, sizeof(FXParticleGen));
    gen->header.continue_process = FX_ContinueParticleGen;
    gen->header.fxInstance = instance;
    gen->header.effectType = 0x01;
    gen->header.type = 0;
    gen->tpageid = -1;
    gen->startSegment = startSeg;
    gen->startScale = 1.0f;
    gen->rotation_seg = static_cast<int8_t>(0x81);
    gen->attractor_seg = static_cast<int8_t>(0x81);
    gen->absolute_seg = static_cast<int8_t>(0x81);
    gen->local_seg = static_cast<int8_t>(0x81);
    gen->velocity_scale = 1.0f;
    gen->elasticity = 1.0f;

    FXParticleGenColorSize* cs = reinterpret_cast<FXParticleGenColorSize*>(gen->colorSizeList);
    cs[0].transparency = 2;
    cs[1].size = -1;
    cs[1].time = 0x1000;
    return gen;
}

// Proc 125: Retail 0x00443610 / PDB 0x004448c0
void FX_ProcessList(_FXTracker* fxTracker)
{
    if (!fxTracker) {
        fxTracker = gFXT;
    }
    const int delta = static_cast<int>(s_fxFrameDelta * 4096.0f);
    s_fxTimeAccum0 += delta;
    const int step0 = s_fxTimeAccum0 >> 12;
    s_fxTimeAccum0 -= (step0 << 12);
    s_fxFrameDeltaInt = step0;

    s_fxTimeAccum1 += delta;
    const int step1 = s_fxTimeAccum1 >> 12;
    s_fxTimeAccum1 -= (step1 << 12);
    s_fxFrameDeltaAlt = step1;

    s_fxTimeAccum2 += delta;
    const int step2 = s_fxTimeAccum2 >> 11;
    s_fxTimeAccum2 -= (step2 << 11);
    FX_Frames = step2;

    _FXGeneralEffect* cur = FX_GeneralEffectTracker;
    while (cur) {
        _FXGeneralEffect* next = cur->next;
        if ((cur->effectType & 0x40u) != 0) {
            FX_ReallyDeleteGeneralEffect(cur);
        } else if (cur->continue_process) {
            cur->continue_process(cur, fxTracker);
        }
        cur = next;
    }

    if (fxTracker->primPool && fxTracker->fxprim_process_funcs) {
        for (int i = 0; i < kFXPrimPoolSize; ++i) {
            if (fxTracker->fxprim_process_funcs[i]) {
                fxTracker->fxprim_process_funcs[i](&fxTracker->primPool[i], fxTracker);
            }
        }
    }

    NodeType* mNode = fxTracker->usedMatrixList.next;
    while (mNode) {
        NodeType* next = mNode->next;
        _FX_MATRIX* mat = reinterpret_cast<_FX_MATRIX*>(mNode);
        if ((mat->flags & 1) == 0) {
            FX_DeleteMatrix(mat, fxTracker);
        }
        mNode = next;
    }

    if (s_weatherRainResetTimer == 1 && s_rainRate != 0) {
        FX_ClearWeatherPrims();
    }
    FX_ProcessWeather();
    FX_ContinueRandomSoundstreams();
    if (s_weatherRainResetTimer > 0) {
        --s_weatherRainResetTimer;
    }
    FX_UpdateWind();
}

void FX_Process(_FXTracker* fxTracker)
{
    FX_ProcessList(fxTracker);
}

// Proc 126: Retail 0x004438c0 / PDB 0x00444b70
void FX_ProcessWeather()
{
    if (s_numSnowPrims > 0) {
        for (int i = 0; i < kFXWeatherPoolSize; ++i) {
            if ((s_weatherBitmask[i >> 5] & (1u << (i & 31))) != 0) {
                FX_SnowPrimProcess(&s_weatherPrims[i]);
            }
        }
    }
    if (s_snowRate > 0) {
        FX_ContinueSnow(s_snowRate);
    }
    if (s_numRainPrims > 0) {
        for (int i = 0; i < kFXWeatherPoolSize; ++i) {
            if ((s_weatherBitmask[i >> 5] & (1u << (i & 31))) != 0) {
                FX_RainPrimProcess(&s_weatherPrims[i]);
            }
        }
    }
    if (s_rainRate > 0) {
        FX_ContinueRain(gFXT);
    }
    if (s_weatherLightningActive != 0) {
        FX_ContinueWeatherLightning(nullptr, gFXT);
    }
    s_weatherRainResetTimer = 0;
}

// Proc 127: Retail 0x00443950 / PDB 0x00444c00
void FX_DrawList(_FXTracker* fxTracker, cdc::Matrix* wcTransform)
{
    (void)fxTracker;
    if (wcTransform) {
        s_camMatrix = *wcTransform;
    }
    FX_DrawAllGeneralEffects(nullptr);
    if (s_numSnowPrims > 0) {
        FXDRAW_DrawSnow();
    } else if (s_numRainPrims > 0) {
        FXDRAW_DrawRain();
    }
    FXDRAW_WaterFX(false);
    FXDRAW_WaterFX(true);
}

// Proc 128: Retail 0x004439b0 / PDB 0x00444c70
void FX_WaterRingPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim) {
        return;
    }
    const float grow = 2.0f * static_cast<float>(frames);
    fxPrim->v0.x -= grow; fxPrim->v0.y -= grow;
    fxPrim->v1.x += grow; fxPrim->v1.y -= grow;
    fxPrim->v2.x -= grow; fxPrim->v2.y += grow;
    fxPrim->v3.x += grow; fxPrim->v3.y += grow;
    FX_StandardFXPrimProcess(fxPrim, fxTracker, frames);
}

// Proc 129: Retail 0x00443aa0 / PDB 0x00444d60
void FX_WaterBubblePrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim) {
        return;
    }
    for (int f = 0; f < frames; ++f) {
        if (fxPrim->Vel.z < fxPrim->v1.x) {
            fxPrim->Vel.z += fxPrim->Accl.z;
        }
        if (static_cast<float>(fxPrim->work0) < fxPrim->Accl.x) {
            fxPrim->position.x += fxPrim->Vel.x;
            fxPrim->position.y += fxPrim->Vel.y;
        }
        fxPrim->position.z += fxPrim->Vel.z;
        fxPrim->v0.y -= fxPrim->scale_speed;
    }

    if (fxPrim->v0.y <= fxPrim->Accl.y) {
        FX_Die(fxPrim, fxTracker);
        return;
    }

    if (fxPrim->position.z >= fxPrim->v3.z) {
        if (s_waterFxObject && fxPrim->v0.y >= fxPrim->v1.y) {
            _FX_PRIM* ring = FX_GetPrim(gFXT);
            if (ring) {
                ring->position = fxPrim->position;
                ring->position.z = fxPrim->v3.z;
                const float r = 16.0f;
                ring->v0 = { ring->position.x - r, ring->position.y - r, ring->position.z };
                ring->v1 = { ring->position.x + r, ring->position.y - r, ring->position.z };
                ring->v2 = { ring->position.x - r, ring->position.y + r, ring->position.z };
                ring->v3 = { ring->position.x + r, ring->position.y + r, ring->position.z };
                ring->tpageid = static_cast<int16_t>(FX_GetAnimatedTextureID(s_waterFxObject, 0, 0));
                ring->flags |= 0x00000c08u;
                ring->timeToLive = 0x20;
                ring->color = 0x80404040u;
                ring->startColor = 0x80404040u;
                ring->endColor = 0x80000000u;
                ring->colorFadeValue = 0;
                ring->colorFadeStep = 0x100;
                if (ring->primNumber >= 0 && ring->primNumber < kFXPrimPoolSize && gFXT->fxprim_process_funcs) {
                    gFXT->fxprim_process_funcs[ring->primNumber] = [](_FX_PRIM* p, _FXTracker* t) {
                        FX_WaterRingPrimProcess(p, t, FX_Frames);
                    };
                }
            }
        }
        FX_Die(fxPrim, fxTracker);
    }
}

// Proc 130: Retail 0x00443c60 / PDB 0x00444f20
void FX_MakeWaterBubble(const cdc::Vector3* pos, const cdc::Vector3* vel,
                        const cdc::Vector3* accl, int waterZ, const int16_t* params)
{
    if (FX_Frames < 1 || !s_waterFxObject || !pos || !params || !gFXT) {
        return;
    }
    _FX_PRIM* prim = FX_GetPrim(gFXT);
    if (!prim) {
        return;
    }
    FX_DFacadeParticleSetup(prim, pos, 12, 12, 0x80303030u, vel, accl, gFXT, -1);
    prim->v3.z = static_cast<float>(waterZ);
    prim->timeToLive = 1;
    const int texCount = (params[9] > 1) ? (params[9] - 1) : 1;
    prim->tpageid = static_cast<int16_t>(FX_GetAnimatedTextureID(s_waterFxObject, 2, MATH3D_rand() % texCount));
    prim->flags |= 0x00000080u;
    if (prim->primNumber >= 0 && prim->primNumber < kFXPrimPoolSize && gFXT->fxprim_process_funcs) {
        gFXT->fxprim_process_funcs[prim->primNumber] = [](_FX_PRIM* p, _FXTracker* t) {
            FX_WaterBubblePrimProcess(p, t, FX_Frames);
        };
    }

    const int scaleRange = (params[8] > 0) ? params[8] : 1;
    prim->v0.y = static_cast<float>((MATH3D_rand() % scaleRange) + params[7]) * (1.0f / 4096.0f);
    const int speedRange = (params[6] > 0) ? params[6] : 1;
    prim->scale_speed = static_cast<float>((MATH3D_rand() % speedRange) + params[5]) * (1.0f / 65536.0f);
    prim->Accl.x = static_cast<float>(params[0]);
    prim->Accl.y = static_cast<float>(params[1]) * (1.0f / 4096.0f);
    prim->v1.y = static_cast<float>(params[2]) * (1.0f / 4096.0f);
    const int vzRange = (params[4] > 0) ? params[4] : 1;
    prim->v1.x = static_cast<float>((MATH3D_rand() % vzRange) + params[3]);

    FX_Sprite_Insert(&gFXT->usedPrimListSprite, prim);
}

// Proc 131: Retail 0x00443e20 / PDB 0x004450e0
void FX_WaterTrailPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim) {
        return;
    }
    const float cx = fxPrim->position.x;
    const float cy = fxPrim->position.y;
    const float kGrow = 1.05f;
    for (int f = 0; f < frames; ++f) {
        fxPrim->v0.x = (fxPrim->v0.x - cx) * kGrow + cx;
        fxPrim->v0.y = (fxPrim->v0.y - cy) * kGrow + cy;
        fxPrim->v1.x = (fxPrim->v1.x - cx) * kGrow + cx;
        fxPrim->v1.y = (fxPrim->v1.y - cy) * kGrow + cy;
        fxPrim->v2.x = (fxPrim->v2.x - cx) * kGrow + cx;
        fxPrim->v2.y = (fxPrim->v2.y - cy) * kGrow + cy;
        fxPrim->v3.x = (fxPrim->v3.x - cx) * kGrow + cx;
        fxPrim->v3.y = (fxPrim->v3.y - cy) * kGrow + cy;
    }
    FX_StandardFXPrimProcess(fxPrim, fxTracker, frames);
}

// Proc 132: Retail 0x00443f50 / PDB 0x00445210
void FX_MakeWaterTrail(BaseInstance* instance, int waterZ)
{
    if (!instance || !s_waterFxObject || !gFXT || s_fxFrameDeltaInt == 0) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (!inst->matrix) {
        return;
    }
    if ((MATH3D_rand() & 0xfff) < 0x5dc) {
        _FX_PRIM* prim = FX_GetPrim(gFXT);
        if (prim) {
            prim->position = inst->position;
            prim->position.z = static_cast<float>(waterZ) + 4.0f;
            prim->position.w = 1.0f;
            const float r = 32.0f;
            prim->v0 = { prim->position.x - r, prim->position.y - r, prim->position.z };
            prim->v1 = { prim->position.x + r, prim->position.y - r, prim->position.z };
            prim->v2 = { prim->position.x - r, prim->position.y + r, prim->position.z };
            prim->v3 = { prim->position.x + r, prim->position.y + r, prim->position.z };
            prim->tpageid = static_cast<int16_t>(FX_GetAnimatedTextureID(s_waterFxObject, 0, 1));
            prim->flags |= 0x00000e08u;
            prim->flags2 = 0x81;
            prim->predator_offset = static_cast<int8_t>(((MATH3D_rand() >> 5) - 6) & 0xf);
            prim->quad_sortpush = static_cast<int16_t>(0x8300);
            prim->color = 0x5cc0c0c0u;
            prim->startColor = 0x5cc0c0c0u;
            prim->endColor = 0x00c0c0c0u;
            prim->colorFadeValue = 0;
            prim->colorFadeStep = 0xcc;
            prim->timeToLive = 0x28;
            if (prim->primNumber >= 0 && prim->primNumber < kFXPrimPoolSize && gFXT->fxprim_process_funcs) {
                gFXT->fxprim_process_funcs[prim->primNumber] = [](_FX_PRIM* p, _FXTracker* t) {
                    FX_WaterTrailPrimProcess(p, t, FX_Frames);
                };
            }
        }
    }
    if (instance == s_playerInstance) {
        s_footprintCount = 32;
        s_footprintLastTime = FX_Frames;
    }
}

// Proc 133: Retail 0x00444130 / PDB 0x00445400
void FX_FogPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim) {
        return;
    }
    FX_StandardFXPrimProcess(fxPrim, fxTracker, frames);
    if (!s_playerInstance) {
        return;
    }
    const FXBaseInstanceView* player = reinterpret_cast<const FXBaseInstanceView*>(s_playerInstance);
    const float dx = fxPrim->position.x - player->position.x;
    const float dy = fxPrim->position.y - player->position.y;
    const float distSq = dx * dx + dy * dy;
    if (distSq < 16384.0f) {
        const float dist = std::max(1.0f, std::sqrt(distSq));
        const float push = (128.0f - dist) * 0.02f;
        fxPrim->v2.x += (dx / dist) * push;
        fxPrim->v2.y += (dy / dist) * push;
        fxPrim->position.x += fxPrim->v2.x;
        fxPrim->position.y += fxPrim->v2.y;
    } else if (fxPrim->v2.x != 0.0f || fxPrim->v2.y != 0.0f) {
        const float vSq = fxPrim->v2.x * fxPrim->v2.x + fxPrim->v2.y * fxPrim->v2.y;
        if (vSq > 0.01f) {
            const float inv = 1.0f / std::sqrt(vSq);
            fxPrim->v2.x -= fxPrim->v2.x * inv * 0.05f;
            fxPrim->v2.y -= fxPrim->v2.y * inv * 0.05f;
            fxPrim->position.x += fxPrim->v2.x;
            fxPrim->position.y += fxPrim->v2.y;
        } else {
            fxPrim->v2.x = 0.0f;
            fxPrim->v2.y = 0.0f;
        }
    }
}

// Proc 134: Retail 0x004442b0 / PDB 0x00445580
void FX_SuckPrimProcess(_FX_PRIM* fxPrim, _FXTracker* fxTracker, int frames)
{
    if (!fxPrim) {
        return;
    }
    FX_StandardFXPrimProcess(fxPrim, fxTracker, frames);
    if (fxPrim->attach_fxInstance && fxPrim->timeToLive > 0) {
        const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(fxPrim->attach_fxInstance);
        if (inst->matrix) {
            cdc::Vector3 target = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
            FX_UpdatePos(fxPrim->attach_fxInstance, fxPrim->segment, nullptr, &target);
            const float invTTL = 1.0f / static_cast<float>(fxPrim->timeToLive);
            fxPrim->position.x += (target.x - fxPrim->position.x) * invTTL;
            fxPrim->position.y += (target.y - fxPrim->position.y) * invTTL;
            fxPrim->position.z += (target.z - fxPrim->position.z) * invTTL;
        }
    }
    if (fxPrim->timeToLive < 3) {
        fxPrim->flags |= 0x00000008u;
    }
}

// Proc 135: Retail 0x00444390 / PDB 0x00445660
_FX_PRIM* FX_Dot(const cdc::Vector3* pos, const cdc::Vector3* vel, const cdc::Vector3* accl,
                 int size, int lifeTime, unsigned int color, int scaleSpeed)
{
    if (!gFXT || !pos) {
        return nullptr;
    }
    _FX_PRIM* prim = FX_GetPrim(gFXT);
    if (!prim) {
        return nullptr;
    }
    FX_DFacadeParticleSetup(
        prim, pos, static_cast<int16_t>(size), 0, color, vel, accl, gFXT, static_cast<int16_t>(lifeTime));
    if (color != 0) {
        prim->flags |= 0x00000800u;
    }
    prim->startColor = color;
    if ((color & 0xff000000u) != 0x80000000u) {
        prim->flags2 |= 1u;
        prim->endColor = color & 0x00ffffffu;
    }
    prim->colorFadeValue = 0;
    prim->colorFadeStep = (lifeTime > 0) ? static_cast<int16_t>(0x2000 / lifeTime) : 0x2000;
    if (scaleSpeed != 0) {
        prim->flags |= 0x00000080u;
        prim->v0.y = 1.0f;
        prim->scale_speed = static_cast<float>(scaleSpeed) * (1.0f / 65536.0f);
    }
    FX_Sprite_Insert(&gFXT->usedPrimListSprite, prim);
    return prim;
}

// Proc 136: Retail 0x004444a0 / PDB 0x00445770
void FX_StartMonsterFlame(Instance* instance, int startSeg, int endSeg, int lifeTime)
{
    if (lifeTime == 0 || !s_fxObject) {
        return;
    }
    for (int pass = 0; pass < 2; ++pass) {
        FXParticleGen* gen = FX_GetParticleGen(
            reinterpret_cast<BaseInstance*>(instance), static_cast<int8_t>(startSeg));
        if (!gen) {
            continue;
        }
        gen->header.type = 1;
        gen->shape = 7;
        gen->startSegment = static_cast<int8_t>(startSeg);
        gen->endSegment = static_cast<int8_t>(endSeg);
        gen->header.group_id = 0x401;
        gen->acceleration = { 0.0f, 0.0f, 1.0f };

        FXParticleGenColorSize* cs = reinterpret_cast<FXParticleGenColorSize*>(gen->colorSizeList);
        if (pass == 0) {
            gen->tpageid = FX_GetAnimatedTextureID(s_fxObject, 0, 0);
            cs[0].color = 0x80002080u;
            gen->direction = { 48.0f, 32.0f, 56.0f };
            cs[0].size = 0x6e;
        } else {
            gen->tpageid = FX_GetAnimatedTextureID(s_fxObject, 0, 5);
            cs[0].color = 0x80004972u;
            gen->direction = { 24.0f, 16.0f, 16.0f };
            cs[0].size = 0x58;
        }
        gen->birthRadius = 0x30;
        cs[1].size = 0x20;
        cs[1].color = 0x80000000u;
        gen->numColors = 2;
        gen->numBirthParticles = 0.25f;
        gen->birthTimeCounter = 0.0f;
        gen->header.lifeTime = static_cast<int16_t>(lifeTime);
        gen->primLifeTime = 11;
        gen->elasticity = 1.0f;
        gen->fxprim_process = [](_FX_PRIM* p, _FXTracker* t) {
            FX_MonsterFlamePrimProcess(p, t, FX_Frames);
        };
        FX_InsertGeneralEffect(&gen->header);
    }
}

// Proc 137: Retail 0x00444600 / PDB 0x004458d0
void FX_UpdateInstanceWaterSplit(BaseInstance* instance)
{
    if (!instance) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    if (inst->matrix) {
        FX_MakeWaterTrail(instance, static_cast<int>(inst->position.z));
    }
}

// Proc 138: Retail 0x00444770 / PDB 0x00445a40
FXParticleGen* FX_StartGenericParticleGen(BaseInstance* instance, Object* object,
                                          int effectIndex, int startSeg, int endSeg,
                                          int lifeOverride, BaseInstance* host, int fromInit)
{
    if (!object) {
        return nullptr;
    }
    const FXObjectView* obj = reinterpret_cast<const FXObjectView*>(object);
    if (!obj->gfxo || effectIndex < 0 || effectIndex >= obj->gfxo->ParticleFXCount) {
        return nullptr;
    }
    const uint8_t* base = reinterpret_cast<const uint8_t*>(obj->gfxo);
    const _GenericParticleParams* params = reinterpret_cast<const _GenericParticleParams*>(
        base + obj->gfxo->ParticleFXOffset) + effectIndex;

    if (fromInit > 0 && (params->OTPFlags & 1u) == 0) {
        return nullptr;
    }

    BaseInstance* targetInst = host ? host : instance;
    FXParticleGen* gen = FX_GetParticleGen(targetInst, params->startSegment);
    if (!gen) {
        return nullptr;
    }

    gen->header.type = params->type;
    gen->header.group_id = params->group_id;
    gen->header.lifeTime = (lifeOverride != 0) ? static_cast<int16_t>(lifeOverride) : params->lifeTime;
    gen->startSegment = (startSeg != 0) ? static_cast<int8_t>(startSeg) : params->startSegment;
    gen->endSegment = (endSeg != 0) ? static_cast<int8_t>(endSeg) : params->endSegment;
    gen->primLifeTime = params->primLifeTime;
    gen->primLifeTimeRand = params->primLifeTimeRand;
    gen->primGroupID = static_cast<uint8_t>(params->primGroupID);
    gen->birthRadius = params->birthRadius;
    gen->minbirthRadius = params->birthradiusmin;
    gen->shape = params->shape;
    gen->shape_model = params->shape_model;
    gen->scaleSpeed = params->scaleSpeed;
    gen->startScale = static_cast<float>(params->startScale) * (1.0f / 4096.0f);
    gen->direction = params->direction;
    gen->movementRand = params->movementRand;
    gen->acceleration = { params->accx, params->accy, params->accz };
    gen->offset = {
        static_cast<float>(params->offset.x),
        static_cast<float>(params->offset.y),
        static_cast<float>(params->offset.z)
    };
    gen->numBirthParticles = static_cast<float>(params->numberBirthParticles);
    gen->velocity_scale = params->velocity_scale;
    gen->acceleration_scale = params->acceleration_scale;
    gen->gravity_distance = params->gravity_distance;
    gen->elasticity = params->elasticity;
    gen->sortpush = params->sortpush;
    gen->drawgroup = params->drawgroup;
    gen->trailCount = params->trailCount;
    gen->aniTextureCount = params->aniTextureCount;
    gen->aniTextureRate = static_cast<uint8_t>(params->aniTextureRate);
    gen->aniTpageid = params->tpageid_list;
    gen->spatterTpageid = params->spatter_tpageid_list;
    gen->spatter_size = params->spatter_size;
    gen->spatter_lifetime = params->spatter_lifetime;
    gen->spatter_number = params->spatter_number;
    gen->spatter_sizeRand = params->spatter_sizeRand;
    gen->spatter_textureRand = params->spatter_textureRand;
    gen->predator_offset = static_cast<uint8_t>(params->predator_offset);
    gen->attractor_seg = params->attractor_seg;
    gen->absolute_seg = params->absolute_seg;
    gen->local_seg = params->local_seg;
    gen->rotation_seg = params->rotation_seg;
    gen->fadein_time = params->fadein_time;
    gen->fadeout_time = params->fadeout_time;
    gen->speedKill = params->speedKill;
    gen->maxCumulativeSpeed = params->maxCumulativeSpeed;
    gen->subEmitData = params->subEmitData;
    gen->rotationAcc = params->rotationAcc;
    gen->rotationOffset = params->rotationOffset;
    gen->deactivate_range_sq = static_cast<unsigned int>(params->deactivate_range) *
        static_cast<unsigned int>(params->deactivate_range);

    int tpageid = params->tpageid;
    if (tpageid == 0 && params->texture != -1) {
        Object* texObj = params->useInstanceModel ? object : s_fxObject;
        if (texObj) {
            tpageid = FX_GetAnimatedTextureID(texObj, params->model, params->texture);
        }
    }
    gen->tpageid = tpageid;

    FXParticleGenColorSize* cs = reinterpret_cast<FXParticleGenColorSize*>(gen->colorSizeList);
    cs[0].color = static_cast<unsigned int>(params->startColor_red) |
        (static_cast<unsigned int>(params->startColor_green) << 8) |
        (static_cast<unsigned int>(params->startColor_blue) << 16) |
        (static_cast<unsigned int>(params->startColor_alpha) << 24);
    cs[0].size = params->size;
    cs[0].sizeRand = params->sizerand;
    cs[0].transparency = static_cast<int8_t>(params->start_transparency_values);

    cs[1].color = static_cast<unsigned int>(params->endColor_red) |
        (static_cast<unsigned int>(params->endColor_green) << 8) |
        (static_cast<unsigned int>(params->endColor_blue) << 16) |
        (static_cast<unsigned int>(params->endColor_alpha) << 24);
    cs[1].size = params->endsize;
    cs[1].sizeRand = params->endsizeRand;
    cs[1].transparency = static_cast<int8_t>(params->end_transparency_values);
    gen->numColors = 2;

    gen->fxprim_process = [](_FX_PRIM* p, _FXTracker* t) {
        FX_StandardFXPrimProcess(p, t, FX_Frames);
    };

    FX_InsertGeneralEffect(&gen->header);
    return gen;
}

// Proc 139: Retail 0x004455e0 / PDB 0x004468c0
void* FX_StartFXInstanceEffect(
    BaseInstance* instance, Object* object, ObjectEffectData* effectData,
    BaseInstance* host, int startFrame, short segment)
{
    if (!effectData) {
        return nullptr;
    }
    const int effNum = static_cast<int>(effectData->effectNumber);
    const int m0 = static_cast<uint8_t>(effectData->modifierList[0]);
    const int m1 = static_cast<uint8_t>(effectData->modifierList[1]);
    const int m2 = static_cast<uint8_t>(effectData->modifierList[2]);

    switch (effNum) {
    case 2: // One-segment glow
        return FX_DoFXInstanceOneSegmentGlow(
            instance, (segment == 0xff) ? m0 : segment, 50, 100, nullptr, 1, 0x400, 0, -1, 0);
    case 3: // Many-segment glow
        return FX_DoFXInstanceManySegmentGlow(
            instance, (segment == 0xff) ? m0 : segment, 0, (m1 < 1) ? 1 : m1, 65, 65, nullptr, 1, 0x400, 0, -1, 0);
    case 5: // Generic particle generator
        return FX_StartGenericParticleGen(
            instance, object, m1 | (m2 << 8), (segment == 0xff) ? m0 : segment, 0, 0, host, startFrame);
    case 6: // Generic ribbon
        return FX_StartGenericRibbon(
            instance, object, m0, (segment == 0xff) ? m1 : segment, m2, 0, 0, startFrame);
    case 7: // Generic glow
        return FX_StartGenericGlow(instance, object, m0, m2);
    case 10: // Start snow
        FX_Start_Snow(m0);
        return nullptr;
    case 11: // Start rain
        FX_Start_Rain(m0);
        return nullptr;
    case 14: // Generic lightning
        return FX_StartGenericLightning(instance, object, m0, m2, nullptr);
    case 15: // Generic blastring
    case 18:
        return FX_StartGenericBlastring(instance, object, m0, (segment == 0xff) ? m1 : segment, m2, startFrame);
    case 16: // Generic flash
        return FX_StartGenericFlash(instance, object, m0, -1);
    case 22: // Dynamic light
        return FX_StartDynamicLight(instance, object, m0, (segment == 0xff) ? m1 : segment, startFrame);
    case 26: // End instance effects gracefully
        FX_EndFXInstanceEffectsGracefully(instance, static_cast<int8_t>(effectData->modifierList[0]));
        return nullptr;
    case 29: // End instance effects
        FX_EndFXInstanceEffects(instance, static_cast<int8_t>(effectData->modifierList[0]));
        return nullptr;
    case 30: // Generic lightning with group
        return FX_StartGenericLightning(instance, object, m0, m1, nullptr);
    case 34: // Footprint recharge
        FX_FootprintRecharge();
        return nullptr;
    case 39: // Instance fade
        FX_InstanceFade(instance, 0, m1, m2);
        return nullptr;
    case 41: // Spawn instance
        return FX_SpawnInstance(instance, object, m0, m1);
    case 43: // Start instance burn
        return FX_StartInstanceBurn(instance, m0, 1, 1, 16, 16);
    case 46: // UnBurn
        FX_UnBurn(instance);
        return nullptr;
    case 48: // Kill attached 3D particles
        FX_KillAttachedThreeDParticles(instance);
        return nullptr;
    case 49: // Kill particles by primGroupID
        FX_KillParticlesByPrimGroupID(m0);
        return nullptr;
    default:
        return nullptr;
    }
}

void FX_StartFXInstanceEffect(
    Instance* instance, AnimFxHeader* header, Model* host,
    int a, int b, uint8_t c)
{
    (void)instance;
    (void)header;
    (void)host;
    (void)a;
    (void)b;
    (void)c;
}

// Proc 140: Retail 0x00445ef0 / PDB 0x00447210
void FX_StartInstanceEffect(Instance* instance, ObjectEffectData* effectData, void* unused, int one)
{
    if (!instance) {
        return;
    }
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    FX_StartFXInstanceEffect(
        reinterpret_cast<BaseInstance*>(instance),
        reinterpret_cast<Object*>(inst->object),
        effectData,
        static_cast<BaseInstance*>(unused),
        one,
        0xff);
}

// Proc 141: Retail 0x00445f20 / PDB 0x00447240
void FX_StartInstanceEffectEvent(BaseInstance* instance, const ObjectEffectData16* effectData16,
                                 BaseInstance* host, int fromInit)
{
    if (!instance || !effectData16) {
        return;
    }
    ObjectEffectData data;
    FX_ConvertObjectEffectData16ToObjectEffectData(effectData16, &data);
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    FX_StartFXInstanceEffect(
        instance, reinterpret_cast<Object*>(inst->object), &data, host, fromInit, 0xff);
}

// Proc 142: Retail 0x00445f60 / PDB 0x00447280
void FX_StartUnitEffectEvent(Object* object, const ObjectEffectData16* effectData16)
{
    if (!effectData16) {
        return;
    }
    ObjectEffectData data;
    FX_ConvertObjectEffectData16ToObjectEffectData(effectData16, &data);
    FX_StartFXInstanceEffect(s_playerInstance, object, &data, nullptr, 0, 0xff);
}

// Proc 143: Retail 0x00445fa0 / PDB 0x004472c0
void FX_StartCinematicInstanceEffectEvent(BaseInstance* instance, const ObjectEffectData16* effectData16,
                                          BaseInstance* host, int fromInit)
{
    if (!s_cinematicActive || !instance || !effectData16) {
        return;
    }
    ObjectEffectData data;
    FX_ConvertObjectEffectData16ToObjectEffectData(effectData16, &data);
    const FXBaseInstanceView* inst = reinterpret_cast<const FXBaseInstanceView*>(instance);
    void* res = FX_StartFXInstanceEffect(
        instance, reinterpret_cast<Object*>(inst->object), &data, host, fromInit, 0xff);
    if (res) {
        reinterpret_cast<_FXGeneralEffect*>(res)->group_id |= 0x8000u;
    }
}

// Proc 144: Retail 0x00445ff0 / PDB 0x00447310
void FX_StartInstanceEffectHostedEvent(BaseInstance* instance, Object* object,
                                       const ObjectEffectData16* effectData16)
{
    if (!effectData16) {
        return;
    }
    ObjectEffectData data;
    FX_ConvertObjectEffectData16ToObjectEffectData(effectData16, &data);
    FX_StartFXInstanceEffect(instance, object, &data, nullptr, 0, 0xff);
}

// Proc 145: Retail 0x00446020 / PDB 0x00447340
void FX_StartCinematicInstanceEffectHostedEvent(BaseInstance* instance, Object* object,
                                                const ObjectEffectData16* effectData16)
{
    if (!s_cinematicActive || !effectData16) {
        return;
    }
    ObjectEffectData data;
    FX_ConvertObjectEffectData16ToObjectEffectData(effectData16, &data);
    void* res = FX_StartFXInstanceEffect(instance, object, &data, nullptr, 0, 0xff);
    if (res) {
        reinterpret_cast<_FXGeneralEffect*>(res)->group_id |= 0x8000u;
    }
}

// Proc 146: Retail 0x00446070 / PDB 0x00447390
void FX_Relocate(const cdc::Vector3& offset)
{
    if (!gFXT) {
        return;
    }
    const int16_t dx = static_cast<int16_t>(offset.x);
    const int16_t dy = static_cast<int16_t>(offset.y);
    const int16_t dz = static_cast<int16_t>(offset.z);

    NodeType* lists[3] = {
        &gFXT->usedPrimList,
        &gFXT->usedPrimListSprite,
        &gFXT->usedPrimListModel
    };
    for (int l = 0; l < 3; ++l) {
        NodeType* cur = lists[l]->next;
        while (cur) {
            _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(cur);
            prim->position.x += offset.x;
            prim->position.y += offset.y;
            prim->position.z += offset.z;
            cur = cur->next;
        }
    }

    _FXGeneralEffect* eff = FX_GeneralEffectTracker;
    while (eff) {
        if (eff->effectType == 0x00) {
            _FXRibbon* rib = reinterpret_cast<_FXRibbon*>(eff);
            if (rib->vertexPool) {
                for (int i = 0; i < rib->numberVerts; ++i) {
                    rib->vertexPool[i].x += offset.x;
                    rib->vertexPool[i].y += offset.y;
                    rib->vertexPool[i].z += offset.z;
                }
            }
        } else if (eff->effectType == 0x01) {
            FXParticleGen* gen = reinterpret_cast<FXParticleGen*>(eff);
            if ((gen->flag_bits2 & 0x04u) != 0) {
                gen->stay_in_place_position.x += offset.x;
                gen->stay_in_place_position.y += offset.y;
                gen->stay_in_place_position.z += offset.z;
            }
        } else if (eff->effectType == 0x84) {
            _FXBlastringEffect* br = reinterpret_cast<_FXBlastringEffect*>(eff);
            br->position.x += offset.x;
            br->position.y += offset.y;
            br->position.z += offset.z;
        } else if (eff->effectType == 0x83) {
            FXGlowEffect* glow = reinterpret_cast<FXGlowEffect*>(eff);
            if ((glow->flags & 0x20u) != 0) {
                glow->stay_in_place_position.x += offset.x;
                glow->stay_in_place_position.y += offset.y;
                glow->stay_in_place_position.z += offset.z;
            }
        }
        eff = eff->next;
    }

    if (s_numSnowPrims > 0 || s_numRainPrims > 0) {
        for (int i = 0; i < kFXWeatherPoolSize; ++i) {
            if ((s_weatherBitmask[i >> 5] & (1u << (i & 31))) != 0) {
                s_weatherPrims[i].x = static_cast<int16_t>(s_weatherPrims[i].x + dx);
                s_weatherPrims[i].y = static_cast<int16_t>(s_weatherPrims[i].y + dy);
                s_weatherPrims[i].z = static_cast<int16_t>(s_weatherPrims[i].z + dz);
                s_weatherPrims[i].floorz = static_cast<int16_t>(s_weatherPrims[i].floorz + dz);
            }
        }
    }
}

// Proc 147: Retail 0x004702f0 / PDB 0x004702f0 (1-byte ret in retail)
void FX_StartWaterCurrent(Instance* instance, const cdc::Vector3& pos, const cdc::Vector3& dir, float strength)
{
    (void)instance;
    (void)pos;
    (void)dir;
    (void)strength;
}

void FX_ProcessMessage(Instance* inst, uint32_t data)
{
    (void)inst;
    (void)data;
}

void FX_Increase_Dirty(int a, int b, int c)
{
    (void)a;
    (void)b;
    (void)c;
}
