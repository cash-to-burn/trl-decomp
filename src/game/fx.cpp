#include "game/fx.h"

#include <cstring>

int FX_Frames = 0;
int FX_GeneralEffectsToDelete = 0;
int16_t FX_Sun_Angle = 0;
float FX_Sun_Angle_Movement = 0.0f;
float FX_Sun_Angle_Speed = 0.0f;
int16_t FX_Sun_Angle_Target = 0;
float FX_Sun_Offset_X = 0.0f;
float FX_Sun_Offset_Y = 0.0f;
float FX_Sun_Offset_Z = 0.0f;
int16_t FX_Sun_Rotation = 0;

static _FXTracker s_defaultFXTracker;
_FXTracker* gFXT = &s_defaultFXTracker;
_FXGeneralEffect* FX_GeneralEffectTracker = nullptr;

static const int MAX_WEATHER_PRIMS = 64;
static _FX_PRIM s_weatherPrims[MAX_WEATHER_PRIMS];
static int s_weatherPrimCount = 0;

void FX_Init(_FXTracker* fxTracker)
{
    if (!fxTracker) {
        fxTracker = &s_defaultFXTracker;
    }
    std::memset(fxTracker, 0, sizeof(_FXTracker));
    gFXT = fxTracker;
    FX_GeneralEffectTracker = nullptr;
    FX_GeneralEffectsToDelete = 0;
    FX_Frames = 0;
    FX_ClearWeatherPrims();
}

void FX_Process(_FXTracker* fxTracker)
{
    if (!fxTracker) {
        fxTracker = gFXT;
    }
    ++FX_Frames;

    _FXGeneralEffect* prev = nullptr;
    _FXGeneralEffect* curr = FX_GeneralEffectTracker;
    while (curr) {
        _FXGeneralEffect* next = curr->next;
        if (curr->continue_process) {
            curr->continue_process(curr, fxTracker);
        }
        if (curr->lifeTime == 0) {
            if (prev) {
                prev->next = next;
            } else {
                FX_GeneralEffectTracker = next;
            }
        } else {
            prev = curr;
        }
        curr = next;
    }

    FX_ProcessWeather();
}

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

_FX_PRIM* FX_GetPrim(_FXTracker* fxTracker)
{
    if (!fxTracker || !fxTracker->freePrimList.next) {
        return nullptr;
    }
    NodeType* node = fxTracker->freePrimList.next;
    LIST_DeleteFunc(node);
    LIST_InsertFunc(&fxTracker->usedPrimList, node);
    _FX_PRIM* prim = reinterpret_cast<_FX_PRIM*>(node);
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
    return reinterpret_cast<_FX_MATRIX*>(node);
}

void FX_DeletePrim(_FX_PRIM* prim, _FXTracker* fxTracker)
{
    if (!prim || !fxTracker) {
        return;
    }
    LIST_DeleteFunc(&prim->node);
    LIST_InsertFunc(&fxTracker->freePrimList, &prim->node);
}

void FX_DeleteMatrix(_FX_MATRIX* mat, _FXTracker* fxTracker)
{
    if (!mat || !fxTracker) {
        return;
    }
    LIST_DeleteFunc(&mat->node);
    LIST_InsertFunc(&fxTracker->freeMatrixList, &mat->node);
}

void FX_EndFXInstanceEffects(BaseInstance* instance, int waitFrames)
{
    (void)waitFrames;
    if (!instance) {
        return;
    }
    _FXGeneralEffect* curr = FX_GeneralEffectTracker;
    while (curr) {
        if (curr->fxInstance == instance) {
            curr->lifeTime = 0;
            ++FX_GeneralEffectsToDelete;
        }
        curr = curr->next;
    }
}

void FX_EndFXInstanceEffectsInstanceCleanup()
{
    FX_GeneralEffectsToDelete = 0;
}

void FX_KillAttachedParticles(BaseInstance* instance)
{
    FX_EndFXInstanceEffects(instance, 0);
}

void FX_KillAttachedParticlesInstanceCleanup()
{
}

void FX_KillCinematicParticles()
{
    _FXGeneralEffect* curr = FX_GeneralEffectTracker;
    while (curr) {
        curr->lifeTime = 0;
        curr = curr->next;
    }
}

void FX_StartMonsterFlame(Instance* instance, int startSeg, int endSeg, int lifeTime)
{
    (void)instance;
    (void)startSeg;
    (void)endSeg;
    (void)lifeTime;
}

void FX_EndMonsterFlame(Instance* instance)
{
    FX_EndFXInstanceEffects(reinterpret_cast<BaseInstance*>(instance), 0);
}

void FX_StartWaterCurrent(Instance* instance, const cdc::Vector3& pos, const cdc::Vector3& dir, float strength)
{
    (void)instance;
    (void)pos;
    (void)dir;
    (void)strength;
}

void FX_EndWaterCurrent(Instance* instance)
{
    FX_EndFXInstanceEffects(reinterpret_cast<BaseInstance*>(instance), 0);
}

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

void FX_StartInstanceEffect(Instance* instance, ObjectEffectData* effectData, void* unused, int one)
{
    (void)instance;
    (void)effectData;
    (void)unused;
    (void)one;
}

void FX_StopAllGlowEffects(BaseInstance* instance, int a, int b)
{
    (void)a;
    (void)b;
    FX_EndFXInstanceEffects(instance, 0);
}

void FX_LeaveFootprint(cdc::Vector3* pos, cdc::Vector3* normal, float speedZ, IndexedFace* face, int bone)
{
    (void)pos;
    (void)normal;
    (void)speedZ;
    (void)face;
    (void)bone;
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

// PDB: 0x00436b50
void FX_ClearWeatherPrims()
{
    std::memset(s_weatherPrims, 0, sizeof(s_weatherPrims));
    s_weatherPrimCount = 0;
}

// PDB: 0x00436da0
_FX_PRIM* FX_GetWeatherPrim()
{
    if (s_weatherPrimCount >= MAX_WEATHER_PRIMS) {
        return nullptr;
    }
    _FX_PRIM* p = &s_weatherPrims[s_weatherPrimCount++];
    std::memset(p, 0, sizeof(_FX_PRIM));
    return p;
}

// PDB: 0x00438450
void FX_ContinueWeatherLightning(_FXGeneralEffect* fx, _FXTracker* fxTracker)
{
    (void)fxTracker;
    if (!fx) {
        return;
    }
    if (fx->lifeTime > 0) {
        --fx->lifeTime;
    }
}

// PDB: 0x00444b70
void FX_ProcessWeather()
{
    for (int i = 0; i < s_weatherPrimCount; ++i) {
        if (s_weatherPrims[i].timeToLive > 0) {
            --s_weatherPrims[i].timeToLive;
        }
    }
}

// PDB: 0x00438940
void FX_SetPrimSpatter(_FX_PRIM* prim, int flags)
{
    if (!prim) {
        return;
    }
    prim->flags |= static_cast<unsigned int>(flags);
}

// PDB: 0x00438720
void FX_PlaySoundStream(int soundID)
{
    (void)soundID;
}
