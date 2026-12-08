#include "game/fx.h"

#include "cdc/cdcSys/Allocator.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/List.h"
#include "game/fxdraw.h"
#include "game/obtable.h"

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
static unsigned int __attribute__((unused)) FX_FadeColor(unsigned int color, int fadeValue)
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
static int __attribute__((unused)) FX_RainRaz(FXModelView* model, BaseInstance* instance, cdc::Vector3* outPos)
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
// TODO(fx Part 2): Procs 104..147 (PDB 0x0043ee50..0x004475cf)
// Kept as placeholders until Part 2 so all existing callers link cleanly.
// ============================================================================

// TODO(fx Part 2)
void FX_Process(_FXTracker* fxTracker)
{
    if (!fxTracker) {
        fxTracker = gFXT;
    }
    ++FX_Frames;

    _FXGeneralEffect* curr = FX_GeneralEffectTracker;
    while (curr) {
        _FXGeneralEffect* next = curr->next;
        if (curr->continue_process) {
            curr->continue_process(curr, fxTracker);
        }
        curr = next;
    }
    FX_GarbageCollect();
    FX_ProcessWeather();
}

// TODO(fx Part 2)
void FX_Relocate(const cdc::Vector3& offset)
{
    if (!gFXT) {
        return;
    }
    NodeType* node = gFXT->usedPrimList.next;
    while (node) {
        _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(node);
        prim->position.x += offset.x;
        prim->position.y += offset.y;
        prim->position.z += offset.z;
        node = node->next;
    }
}

// TODO(fx Part 2)
void FX_StartMonsterFlame(Instance* instance, int startSeg, int endSeg, int lifeTime)
{
    (void)instance;
    (void)startSeg;
    (void)endSeg;
    (void)lifeTime;
}

// TODO(fx Part 2)
void FX_StartWaterCurrent(Instance* instance, const cdc::Vector3& pos, const cdc::Vector3& dir, float strength)
{
    (void)instance;
    (void)pos;
    (void)dir;
    (void)strength;
}

// TODO(fx Part 2)
void* FX_StartFXInstanceEffect(
    BaseInstance* instance, Object* object, ObjectEffectData* effectData,
    BaseInstance* host, int startFrame, short segment)
{
    (void)instance;
    (void)object;
    (void)effectData;
    (void)host;
    (void)startFrame;
    (void)segment;
    return nullptr;
}

// TODO(fx Part 2)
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

// TODO(fx Part 2)
void FX_StartInstanceEffect(Instance* instance, ObjectEffectData* effectData, void* unused, int one)
{
    (void)instance;
    (void)effectData;
    (void)unused;
    (void)one;
}

// TODO(fx Part 2)
void FX_LeaveFootprint(cdc::Vector3* pos, cdc::Vector3* normal, float speedZ, IndexedFace* face, int bone)
{
    (void)pos;
    (void)normal;
    (void)speedZ;
    (void)face;
    (void)bone;
}

// TODO(fx Part 2)
void FX_ProcessMessage(Instance* inst, uint32_t data)
{
    (void)inst;
    (void)data;
}

// TODO(fx Part 2)
void FX_Increase_Dirty(int a, int b, int c)
{
    (void)a;
    (void)b;
    (void)c;
}

// TODO(fx Part 2)
void FX_ProcessWeather()
{
    FX_UpdateWind();
    if (s_snowRate > 0) {
        FX_ContinueSnow(s_snowRate);
    }
    for (int i = 0; i < kFXWeatherPoolSize; ++i) {
        if ((s_weatherBitmask[i >> 5] & (1u << (i & 31))) != 0) {
            if (s_weatherPrims[i].lifetime > 0) {
                FX_SnowPrimProcess(&s_weatherPrims[i]);
            }
        }
    }
}
