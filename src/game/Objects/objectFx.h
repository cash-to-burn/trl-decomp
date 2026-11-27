#ifndef GAME_OBJECTS_OBJECTFX_H
#define GAME_OBJECTS_OBJECTFX_H

#include <cstddef>
#include <cstdint>

struct Instance;

// Packed mode/type value passed to FX reaction callbacks
struct ModeAndType {
    uint32_t value;

    // Retail: 0x00531090 (SecuROM-wrapped) | PDB: 0x00532d70 (44 B)
    ModeAndType(const uint16_t* header, int flags, int unused);
};
static_assert(sizeof(ModeAndType) == 0x04, "ModeAndType size mismatch");

// Latent FX slot inside Instance extraData (+0x0c, 8 entries, stride 0x08)
struct ObjLatentEffect {
    int16_t index;  // +0x00 (-1 = empty)
    int8_t  param;  // +0x02
    uint8_t pad03;  // +0x03
    float   timer;  // +0x04
};
static_assert(sizeof(ObjLatentEffect) == 0x08, "ObjLatentEffect size mismatch");
static_assert(offsetof(ObjLatentEffect, index) == 0x00, "ObjLatentEffect::index offset mismatch");
static_assert(offsetof(ObjLatentEffect, param) == 0x02, "ObjLatentEffect::param offset mismatch");
static_assert(offsetof(ObjLatentEffect, timer) == 0x04, "ObjLatentEffect::timer offset mismatch");

// Retail: 0x005310c0 (SecuROM-wrapped) | PDB: 0x00532da0 (34 B)
void OBJ_LatentEffectsInit(Instance* instance);

// Retail: 0x005310f0 | PDB: 0x00532dd0 (62 B)
void OBJ_AddLatentEffect(Instance* instance, int16_t effectIndex, float delay, int8_t param);

// Retail: 0x00531130 | PDB: 0x00532e10 (132 B)
void OBJ_TriggerLatentEffect(Instance* instance, int effectIndex, int param);

// Retail: 0x005311c0 | PDB: 0x00532ea0 (97 B)
void OBJ_CheckLatentEffects(Instance* instance, float dt);

// Retail: 0x00531230 | PDB: 0x00532f10 (89 B)
void OBJ_FadeOut(Instance* instance);

// Retail: 0x005313b0 | PDB: 0x00533090 (455 B)
void OBJ_TriggerHitReactionEffects(
    Instance* instance, int reactionType, int flags, int mask, const float* hitPos);

// Retail: 0x00531580 (SecuROM-wrapped) | PDB: 0x00533260 (38 B)
void OBJ_StartBurning(Instance* instance, void* lightGroup);

// Retail: 0x005315b0 | PDB: 0x00533290 (84 B)
void OBJ_EndBurning(Instance* instance, void* lightGroup);

// Retail: 0x00531610 | PDB: 0x005332f0 (267 B)
void OBJ_BurningTrans(Instance* instance);

#endif // GAME_OBJECTS_OBJECTFX_H
