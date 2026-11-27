// Retail trl.exe range: 0x00531090..0x0053171a (13 functions, 1,566 B)
// PDB module: output\win32_final\game\Objects\objectFx.obj

#include "game/Objects/objectFx.h"

#include <cmath>

namespace {

constexpr uintptr_t kGtTimeMult   = 0x010e53d8; // gameTrackerX.timeMult
constexpr uintptr_t kHitPosGlobal = 0x01089da0; // float[4] hit position/normal cache

static inline float& GlobalF32(uintptr_t addr) { return *reinterpret_cast<float*>(addr); }

static inline uintptr_t INSTANCE_Query_Retail(Instance* inst, uint32_t query)
{
    return reinterpret_cast<uintptr_t (*)(Instance*, uint32_t)>(0x00455130)(inst, query);
}

static inline void INSTANCE_Post_Retail(Instance* inst, int msg, int data)
{
    reinterpret_cast<void (*)(Instance*, int, int)>(0x00455180)(inst, msg, data);
}

static inline void FX_EndFXInstanceEffects_Retail(Instance* inst, int mask)
{
    reinterpret_cast<void (*)(Instance*, int)>(0x004382e0)(inst, mask);
}

// Retail: 0x00531290 | PDB: 0x00532f70 (132 B)
static void OBJ_StartLighting(Instance* instance, void* lightGroup)
{
    uint8_t*  instBytes    = reinterpret_cast<uint8_t*>(instance);
    uint32_t* extraFlags   = *reinterpret_cast<uint32_t**>(instBytes + 0x23c);
    float*    burnProgress = reinterpret_cast<float*>(INSTANCE_Query_Retail(instance, 0x3e));

    if (*burnProgress < 0.0f) {
        *burnProgress = -(*burnProgress);
    }

    *extraFlags |= 0x00018000u;

    if (lightGroup != nullptr) {
        void* light = reinterpret_cast<void* (*)(
            Instance*, int, int, int, int, int, int, int, int, int, int)>(0x0045a820)(
            instance, 0, 0x4e, 0x44, 10, 1200, 15, -1, 1, 0, 0);
        reinterpret_cast<void (*)(void*, void*, int, int)>(0x00459b10)(
            lightGroup, light, static_cast<int>(*burnProgress), 0x1000);
        *extraFlags |= 0x01000000u;
    }
}

// Retail: 0x00531320 | PDB: 0x00533000 (102 B)
static void OBJ_StartBurnFX(Instance* instance)
{
    float*   burnProgress = reinterpret_cast<float*>(INSTANCE_Query_Retail(instance, 0x3e));
    uint8_t* instBytes    = reinterpret_cast<uint8_t*>(instance);
    uint8_t* obj          = *reinterpret_cast<uint8_t**>(instBytes + 0x94);

    if (*burnProgress == 0.0f) {
        int16_t count = *reinterpret_cast<int16_t*>(obj + 0x56);
        for (int i = 0; i < count; ++i) {
            uint8_t* fxList = *reinterpret_cast<uint8_t**>(obj + 0x58);
            reinterpret_cast<void (*)(Instance*, void*, int, int)>(0x00445ef0)(
                instance, fxList + i * 0x0c + 8, 0, 1);
        }
    }
}

// Retail: 0x00531390 (SecuROM-wrapped) | PDB: 0x00533070 (30 B)
static void OBJ_EndLighting(Instance* instance)
{
    uint8_t*  instBytes  = reinterpret_cast<uint8_t*>(instance);
    uint32_t* extraFlags = *reinterpret_cast<uint32_t**>(instBytes + 0x23c);
    if (extraFlags != nullptr && (*extraFlags & 0x01000000u) != 0) {
        reinterpret_cast<void (*)(Instance*, int)>(0x00459a50)(instance, 0x14);
        *extraFlags &= ~0x01000000u;
    }
}

} // namespace

// Retail: 0x00531090 (SecuROM-wrapped) | PDB: 0x00532d70 (44 B)
ModeAndType::ModeAndType(const uint16_t* header, int flags, int unused)
{
    (void)flags;
    (void)unused;
    const uint32_t h = static_cast<uint32_t>(*header);
    value            = (((h >> 4) & 0x1fu) << 8) | (h & 0x3u);
}

// Retail: 0x005310c0 (SecuROM-wrapped) | PDB: 0x00532da0 (34 B)
void OBJ_LatentEffectsInit(Instance* instance)
{
    uint8_t* instBytes = reinterpret_cast<uint8_t*>(instance);
    uint8_t* extra     = *reinterpret_cast<uint8_t**>(instBytes + 0x23c);
    if (extra == nullptr) {
        return;
    }
    ObjLatentEffect* slots = reinterpret_cast<ObjLatentEffect*>(extra + 0x0c);
    for (int i = 0; i < 8; ++i) {
        slots[i].index = -1;
    }
}

// Retail: 0x005310f0 | PDB: 0x00532dd0 (62 B)
void OBJ_AddLatentEffect(Instance* instance, int16_t effectIndex, float delay, int8_t param)
{
    uint8_t* instBytes = reinterpret_cast<uint8_t*>(instance);
    uint8_t* extra     = *reinterpret_cast<uint8_t**>(instBytes + 0x23c);
    if (extra == nullptr) {
        return;
    }
    ObjLatentEffect* slots = reinterpret_cast<ObjLatentEffect*>(extra + 0x0c);
    for (int i = 0; i < 8; ++i) {
        if (slots[i].index == -1) {
            slots[i].index = effectIndex;
            slots[i].timer = delay;
            slots[i].param = param;
            return;
        }
    }
}

// Retail: 0x00531130 | PDB: 0x00532e10 (132 B)
void OBJ_TriggerLatentEffect(Instance* instance, int effectIndex, int param)
{
    (void)param;
    uint8_t* instBytes = reinterpret_cast<uint8_t*>(instance);
    uint8_t* animObj   = *reinterpret_cast<uint8_t**>(instBytes + 0xf4);
    uint8_t* animData  = *reinterpret_cast<uint8_t**>(animObj + 0x04);
    uint8_t* fxMgr     = *reinterpret_cast<uint8_t**>(animData + 0x120);
    if (fxMgr == nullptr) {
        return;
    }

    uint8_t* obj    = *reinterpret_cast<uint8_t**>(instBytes + 0x94);
    uint8_t* record = *reinterpret_cast<uint8_t**>(obj + 0x58);
    if (record == nullptr) {
        return;
    }

    int      idx    = 0;
    uint16_t header = *reinterpret_cast<uint16_t*>(record);
    while (header != 0xffffu) {
        if (idx == effectIndex) {
            uint32_t packed = (((header >> 4) & 0x1fu) << 8) | (header & 0x3u);
            uint32_t bit11  = (header >> 11) & 1u;
            void*    ud     = *reinterpret_cast<void**>(fxMgr + 0x48);
            typedef void (*FxCallback)(void*, uint32_t, int, uint32_t, void*, void*);
            FxCallback cb = *reinterpret_cast<FxCallback*>(fxMgr + 0x44);
            cb(animData, bit11, 6, packed, record + 8, ud);
            return;
        }
        record += static_cast<size_t>(header >> 12) * 4;
        header = *reinterpret_cast<uint16_t*>(record);
        ++idx;
    }
}

// Retail: 0x005311c0 | PDB: 0x00532ea0 (97 B)
void OBJ_CheckLatentEffects(Instance* instance, float dt)
{
    uint8_t* instBytes = reinterpret_cast<uint8_t*>(instance);
    uint8_t* extra     = *reinterpret_cast<uint8_t**>(instBytes + 0x23c);
    if (extra == nullptr) {
        return;
    }
    ObjLatentEffect* slots = reinterpret_cast<ObjLatentEffect*>(extra + 0x0c);
    for (int i = 0; i < 8; ++i) {
        if (slots[i].index != -1) {
            slots[i].timer -= dt;
            if (slots[i].timer <= 0.0f) {
                OBJ_TriggerLatentEffect(instance, slots[i].index, slots[i].param);
                slots[i].index = -1;
            }
        }
    }
}

// Retail: 0x00531230 | PDB: 0x00532f10 (89 B)
void OBJ_FadeOut(Instance* instance)
{
    uint8_t* instBytes = reinterpret_cast<uint8_t*>(instance);
    uint8_t* extra     = *reinterpret_cast<uint8_t**>(instBytes + 0x23c);
    float&   fadeTimer = *reinterpret_cast<float*>(extra + 0x08);
    fadeTimer -= GlobalF32(kGtTimeMult);
    if (fadeTimer <= 0.0f) {
        float& fadeVal = *reinterpret_cast<float*>(instBytes + 0xcc);
        fadeVal += GlobalF32(kGtTimeMult) * 128.0f;
        if (fadeVal >= 1.0f) {
            INSTANCE_Post_Retail(instance, 0x00800041, 0);
        }
    }
}

// Retail: 0x005313b0 | PDB: 0x00533090 (455 B)
void OBJ_TriggerHitReactionEffects(
    Instance* instance, int reactionType, int flags, int mask, const float* hitPos)
{
    if (reactionType == 0xff) {
        return;
    }

    uint8_t* instBytes = reinterpret_cast<uint8_t*>(instance);
    uint8_t* obj       = *reinterpret_cast<uint8_t**>(instBytes + 0x94);

    if (hitPos != nullptr) {
        float* dst = reinterpret_cast<float*>(kHitPosGlobal);
        dst[0]     = hitPos[0];
        dst[1]     = hitPos[1];
        dst[2]     = hitPos[2];
        dst[3]     = hitPos[3];
    }

    uint8_t* animObj = *reinterpret_cast<uint8_t**>(instBytes + 0xf4);
    if (animObj == nullptr) {
        if ((*reinterpret_cast<uint32_t*>(instBytes + 0xa4) & 0x00400000u) != 0) {
            int modelIdx = *reinterpret_cast<int8_t*>(instBytes + 0xb1);
            reinterpret_cast<void (*)(Instance*, int)>(0x00460df0)(instance, modelIdx);
            animObj = *reinterpret_cast<uint8_t**>(instBytes + 0xf4);
            if (animObj == nullptr) {
                return;
            }
        } else {
            return;
        }
    }

    uint8_t* animData = *reinterpret_cast<uint8_t**>(animObj + 0x04);
    uint8_t* fxMgr    = *reinterpret_cast<uint8_t**>(animData + 0x120);
    if (fxMgr == nullptr) {
        return;
    }

    uint8_t* record = *reinterpret_cast<uint8_t**>(obj + 0x58);
    if (record == nullptr) {
        return;
    }

    int      idx    = 0;
    uint16_t header = *reinterpret_cast<uint16_t*>(record);
    while (header != 0xffffu) {
        const uint32_t recType = record[4];
        const uint32_t bit11   = (header >> 11) & 1u;

        if (static_cast<int>(recType) == reactionType &&
            bit11 == static_cast<uint32_t>(fxMgr[0x5c]) &&
            ((static_cast<uint32_t>(mask) ^ header) & 0x0600u) == 0) {
            const int16_t  delay = *reinterpret_cast<int16_t*>(record + 2);
            const uint32_t mode  = header & 3u;
            const bool     skip  = (header & 4u) != 0;

            bool blocked = false;
            if (mode == 0 || mode == 3) {
                blocked = (fxMgr[0x4c] & 0x40u) != 0;
            } else if (mode == 1) {
                blocked = static_cast<int8_t>(fxMgr[0x4c]) < 0;
            }

            if (!blocked && !skip) {
                if (delay == 0) {
                    uint16_t    hdrCopy = header;
                    ModeAndType mat(&hdrCopy, flags, 0);
                    void*       ud       = *reinterpret_cast<void**>(fxMgr + 0x48);
                    uint8_t*    curAnim  = *reinterpret_cast<uint8_t**>(instBytes + 0xf4);
                    void*       curData  = *reinterpret_cast<void**>(curAnim + 0x04);
                    typedef void (*FxCallback)(void*, uint32_t, int, uint32_t, void*, void*);
                    FxCallback cb = *reinterpret_cast<FxCallback*>(fxMgr + 0x44);
                    cb(curData, bit11, 6, mat.value, record + 8, ud);
                } else if ((*reinterpret_cast<uint32_t*>(instBytes + 0xa4) & 0x00400000u) == 0) {
                    OBJ_AddLatentEffect(
                        instance, static_cast<int16_t>(idx),
                        static_cast<float>(delay), static_cast<int8_t>(flags));
                }
            }
        }

        record += static_cast<size_t>(header >> 12) * 4;
        header = *reinterpret_cast<uint16_t*>(record);
        ++idx;
    }
}

// Retail: 0x00531580 (SecuROM-wrapped) | PDB: 0x00533260 (38 B)
void OBJ_StartBurning(Instance* instance, void* lightGroup)
{
    OBJ_StartLighting(instance, lightGroup);
    OBJ_StartBurnFX(instance);
}

// Retail: 0x005315b0 | PDB: 0x00533290 (84 B)
void OBJ_EndBurning(Instance* instance, void* lightGroup)
{
    uint8_t*  instBytes    = reinterpret_cast<uint8_t*>(instance);
    uint32_t* extraFlags   = *reinterpret_cast<uint32_t**>(instBytes + 0x23c);
    float*    burnProgress = reinterpret_cast<float*>(INSTANCE_Query_Retail(instance, 0x3e));

    FX_EndFXInstanceEffects_Retail(instance, -1);

    uint32_t* curExtra = *reinterpret_cast<uint32_t**>(instBytes + 0x23c);
    if (lightGroup != nullptr) {
        reinterpret_cast<void (*)(Instance*, int)>(0x00459a50)(instance, 0x14);
    }
    *curExtra   &= ~0x01000000u;
    *extraFlags &= ~0x00010000u;
    *burnProgress = 0.0f;
}

// Retail: 0x00531610 | PDB: 0x005332f0 (267 B)
void OBJ_BurningTrans(Instance* instance)
{
    uint8_t*  instBytes  = reinterpret_cast<uint8_t*>(instance);
    uint8_t*  data       = *reinterpret_cast<uint8_t**>(instBytes + 0x1c0);
    uint32_t* extraFlags = *reinterpret_cast<uint32_t**>(instBytes + 0x23c);

    float* burnData   = reinterpret_cast<float*>(INSTANCE_Query_Retail(instance, 0x3e));
    void*  lightGroup = reinterpret_cast<void*>(INSTANCE_Query_Retail(instance, 0x33));
    if (burnData == nullptr) {
        return;
    }

    const bool wasPositive = (burnData[0] > 0.0f);
    burnData[0] += GlobalF32(kGtTimeMult) * burnData[1];

    if (!wasPositive) {
        if (burnData[0] >= 0.0f) {
            burnData[0] = 0.0f;
            *extraFlags &= ~0x00008000u;
            if ((data[6] & 0x20u) != 0) {
                if ((*extraFlags & 0x00040000u) != 0) {
                    OBJ_EndBurning(instance, lightGroup);
                } else {
                    OBJ_EndLighting(instance);
                }
                *extraFlags &= ~0x00040000u;
            }
        }
    } else {
        if (burnData[0] >= 1.0f) {
            burnData[0] = 1.0f;
            *extraFlags &= ~0x00008000u;
        }
    }

    if (lightGroup != nullptr) {
        int intensity = 0x1000;
        if ((*extraFlags & 0x00008000u) != 0) {
            intensity = static_cast<int>(std::fabs(burnData[0]) * 4096.0f);
        }
        reinterpret_cast<void (*)(void*, Instance*, int, int)>(0x00459c60)(
            lightGroup, instance, intensity, 0x1000);
    }
}
