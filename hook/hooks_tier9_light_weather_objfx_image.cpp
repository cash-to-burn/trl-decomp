#include "hooks_tier9_light_weather_objfx_image.h"
#include "detour.h"
#include "log.h"

#include <cstdint>
#include <windows.h>

#include "game/Light3d.h"
#include "game/Objects/objectFx.h"
#include "game/pc/image.h"
#include "game/weather.h"

namespace {

// Verified retail prologues from trl.exe (all non-SecuROM, pure __cdecl, >= 5 bytes, no relative branch in stolen bytes):
const uint8_t kPrologue_FrameAlign16[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0
};
const uint8_t kPrologue_FrameAlign8[6] = {
    0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8
};
const uint8_t kPrologue_LightInitDyn[5] = {
    0x56, 0x33, 0xD2, 0x33, 0xC9
};
const uint8_t kPrologue_LightKillFadeGroup[5] = {
    0x8B, 0x54, 0x24, 0x08, 0x53
};
const uint8_t kPrologue_LightKillFade[8] = {
    0x8B, 0x44, 0x24, 0x08, 0x8B, 0x4C, 0x24, 0x04
};
const uint8_t kPrologue_Arg0TestEax[6] = {
    0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0
};
const uint8_t kPrologue_LightSetColorRadius[9] = {
    0x8B, 0x54, 0x24, 0x04, 0xB9, 0x96, 0x4C, 0x0E, 0x01
};
const uint8_t kPrologue_LightSetTable[8] = {
    0x83, 0xEC, 0x08, 0x57, 0x8B, 0x7C, 0x24, 0x14
};
const uint8_t kPrologue_LightSetTableInst[9] = {
    0x8B, 0x4C, 0x24, 0x08, 0xB8, 0x60, 0x4C, 0x0E, 0x01
};
const uint8_t kPrologue_LightRelocate[9] = {
    0x8B, 0x4C, 0x24, 0x04, 0xB8, 0x64, 0x4C, 0x0E, 0x01
};
const uint8_t kPrologue_LightFind[5] = {
    0x8B, 0x44, 0x24, 0x04, 0x57
};
const uint8_t kPrologue_LightKillID[5] = {
    0x8B, 0x44, 0x24, 0x04, 0x56
};
const uint8_t kPrologue_LightKillAllGroup[6] = {
    0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C
};
const uint8_t kPrologue_LightKillAll[6] = {
    0x8B, 0x44, 0x24, 0x04, 0x6A, 0xFF
};
const uint8_t kPrologue_WeatherGetHeight[5] = {
    0x8B, 0x44, 0x24, 0x04, 0x55
};
const uint8_t kPrologue_WeatherGetHeightDrawn[5] = {
    0x53, 0x8B, 0x5C, 0x24, 0x0C
};
const uint8_t kPrologue_ObjAddLatent[10] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x90, 0x3C, 0x02, 0x00, 0x00
};
const uint8_t kPrologue_ObjTriggerLatent[10] = {
    0x8B, 0x44, 0x24, 0x04, 0x8B, 0x88, 0xF4, 0x00, 0x00, 0x00
};
const uint8_t kPrologue_PushEbxArg0[5] = {
    0x53, 0x8B, 0x5C, 0x24, 0x08
};
const uint8_t kPrologue_ObjFadeOut[10] = {
    0x8B, 0x4C, 0x24, 0x04, 0x8B, 0x81, 0x3C, 0x02, 0x00, 0x00
};
const uint8_t kPrologue_ObjTriggerHitReact[7] = {
    0x8B, 0x44, 0x24, 0x08, 0x83, 0xEC, 0x10
};
const uint8_t kPrologue_ObjEndBurning[7] = {
    0x53, 0x55, 0x56, 0x8B, 0x74, 0x24, 0x10
};
const uint8_t kPrologue_ImageCreate[5] = {
    0xA0, 0xF4, 0x9C, 0x15, 0x01
};
const uint8_t kPrologue_ImageWrite[8] = {
    0x83, 0xEC, 0x18, 0x53, 0x8B, 0x5C, 0x24, 0x20
};
const uint8_t kPrologue_ImageLoad[6] = {
    0x81, 0xEC, 0x00, 0x01, 0x00, 0x00
};
const uint8_t kPrologue_ImageDrawAlpha[7] = {
    0x83, 0xEC, 0x20, 0xD9, 0x44, 0x24, 0x28
};
const uint8_t kPrologue_ImageGetSize[6] = {
    0x8B, 0x44, 0x24, 0x08, 0x85, 0xC0
};
const uint8_t kPrologue_ImageDraw[8] = {
    0x8B, 0x44, 0x24, 0x24, 0x8B, 0x4C, 0x24, 0x20
};

struct Tier9Entry {
    const char*    name;
    uintptr_t      retailAddr;
    void*          detourFn;
    const uint8_t* prologue;
    size_t         prologueLen;
    InlineDetour   hook;
    volatile LONG  hits;
};

static inline void LogMilestone(const char* name, LONG hit)
{
    if (hit == 1000 || hit == 100000 || hit == 1000000) {
        HookLog("MILESTONE [%s]: %ld hits", name, static_cast<long>(hit));
    }
}

enum Tier9Index {
    // game/Light3d.cpp (18)
    T9_LIGHT_INIT_DYN = 0,
    T9_LIGHT_KILL_FADE_GRP,
    T9_LIGHT_KILL_FADE,
    T9_LIGHT_SET_POS,
    T9_LIGHT_SET_COLOR_RAD,
    T9_LIGHT_SET_FADE_TIMES,
    T9_LIGHT_SET_TABLE,
    T9_LIGHT_SET_TABLE_INST,
    T9_LIGHT_RELOCATE,
    T9_LIGHT_FIND,
    T9_LIGHT_ADD_RESOURCE,
    T9_LIGHT_CALC_SHADOW_POS,
    T9_LIGHT_UPDATE_DYN_POS,
    T9_LIGHT_CREATE_DYN,
    T9_LIGHT_KILL_ID,
    T9_LIGHT_KILL_ALL_GRP,
    T9_LIGHT_KILL_ALL,
    T9_LIGHT_IRRADIANCE_SETUP,
    // game/weather.cpp (2)
    T9_WEATHER_GET_HEIGHT,
    T9_WEATHER_GET_HEIGHT_DRAWN,
    // game/Objects/objectFx.cpp (7)
    T9_OBJ_ADD_LATENT,
    T9_OBJ_TRIGGER_LATENT,
    T9_OBJ_CHECK_LATENT,
    T9_OBJ_FADE_OUT,
    T9_OBJ_TRIGGER_HIT_REACT,
    T9_OBJ_END_BURNING,
    T9_OBJ_BURNING_TRANS,
    // game/pc/image.cpp (8)
    T9_IMAGE_CREATE,
    T9_IMAGE_WRITE,
    T9_IMAGE_FREE,
    T9_IMAGE_LOAD,
    T9_IMAGE_GET_TPAGE,
    T9_IMAGE_DRAW_ALPHA,
    T9_IMAGE_GET_SIZE,
    T9_IMAGE_DRAW,
    T9_COUNT
};

extern Tier9Entry g_tier9Hooks[T9_COUNT];

// ---------------------------------------------------------------------------
// game/Light3d.cpp wrappers
// ---------------------------------------------------------------------------
static void __cdecl Detour_LIGHT_InitDynamicLights()
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_INIT_DYN].hits);
    LIGHT_InitDynamicLights();
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_InitDynamicLights]");
    } else {
        LogMilestone("LIGHT_InitDynamicLights", hit);
    }
}

static void __cdecl Detour_LIGHT_KillDynamicLightInstanceFadeoutWithGroup(
    BaseInstance* inst, int fadeout, int groupID)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_KILL_FADE_GRP].hits);
    LIGHT_KillDynamicLightInstanceFadeoutWithGroup(inst, fadeout, groupID);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_KillDynamicLightInstanceFadeoutWithGroup] inst=%p fade=%d grp=%d",
                inst, fadeout, groupID);
    } else {
        LogMilestone("LIGHT_KillDynamicLightInstanceFadeoutWithGroup", hit);
    }
}

static void __cdecl Detour_LIGHT_KillDynamicLightInstanceFadeout(BaseInstance* inst, int fadeout)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_KILL_FADE].hits);
    LIGHT_KillDynamicLightInstanceFadeout(inst, fadeout);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_KillDynamicLightInstanceFadeout] inst=%p fade=%d", inst, fadeout);
    } else {
        LogMilestone("LIGHT_KillDynamicLightInstanceFadeout", hit);
    }
}

static void __cdecl Detour_LIGHT_SetDynamicLightPosition(LightInstance* light, const float* pos)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_SET_POS].hits);
    LIGHT_SetDynamicLightPosition(light, pos);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_SetDynamicLightPosition] light=%p", light);
    } else {
        LogMilestone("LIGHT_SetDynamicLightPosition", hit);
    }
}

static LightInstance* __cdecl Detour_LIGHT_SetDynamicLightColorAndRadius(
    uint32_t lightID, int r, int g, int b, int radius)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_SET_COLOR_RAD].hits);
    LightInstance* res = LIGHT_SetDynamicLightColorAndRadius(lightID, r, g, b, radius);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_SetDynamicLightColorAndRadius] id=%u rgb=(%d,%d,%d) rad=%d -> %p",
                lightID, r, g, b, radius, res);
    } else {
        LogMilestone("LIGHT_SetDynamicLightColorAndRadius", hit);
    }
    return res;
}

static void __cdecl Detour_LIGHT_SetDynamicLightFadeTimes(
    LightInstance* light, uint16_t fadein, uint16_t fadeout)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_SET_FADE_TIMES].hits);
    LIGHT_SetDynamicLightFadeTimes(light, fadein, fadeout);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_SetDynamicLightFadeTimes] light=%p in=%u out=%u",
                light, static_cast<unsigned>(fadein), static_cast<unsigned>(fadeout));
    } else {
        LogMilestone("LIGHT_SetDynamicLightFadeTimes", hit);
    }
}

static int __cdecl Detour_LIGHT_SetLightTable(
    const LightTable* table, LightInstance* light, int radiusScale, int colorScale)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_SET_TABLE].hits);
    int res = LIGHT_SetLightTable(table, light, radiusScale, colorScale);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_SetLightTable] table=%p light=%p -> %d", table, light, res);
    } else {
        LogMilestone("LIGHT_SetLightTable", hit);
    }
    return res;
}

static int __cdecl Detour_LIGHT_SetLightTableInstance(
    const LightTable* table, BaseInstance* inst, int radiusScale, int colorScale)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_SET_TABLE_INST].hits);
    int res = LIGHT_SetLightTableInstance(table, inst, radiusScale, colorScale);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_SetLightTableInstance] table=%p inst=%p -> %d", table, inst, res);
    } else {
        LogMilestone("LIGHT_SetLightTableInstance", hit);
    }
    return res;
}

static void __cdecl Detour_LIGHT_RelocateDynamicLights(const cdc::Vector3& offset)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_RELOCATE].hits);
    LIGHT_RelocateDynamicLights(offset);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_RelocateDynamicLights] (%.1f,%.1f,%.1f)",
                static_cast<double>(offset.x),
                static_cast<double>(offset.y),
                static_cast<double>(offset.z));
    } else {
        LogMilestone("LIGHT_RelocateDynamicLights", hit);
    }
}

static LevelLight* __cdecl Detour_LIGHT_Find(int streamUnitID, int lightId)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_FIND].hits);
    LevelLight* res = LIGHT_Find(streamUnitID, lightId);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_Find] unit=%d id=%d -> %p", streamUnitID, lightId, res);
    } else {
        LogMilestone("LIGHT_Find", hit);
    }
    return res;
}

static void __cdecl Detour_LIGHT_AddLightResource(LightInstance* light, const void* resourceDesc)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_ADD_RESOURCE].hits);
    LIGHT_AddLightResource(light, resourceDesc);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_AddLightResource] light=%p desc=%p", light, resourceDesc);
    } else {
        LogMilestone("LIGHT_AddLightResource", hit);
    }
}

static void __cdecl Detour_LIGHT_CalcShadowPositions()
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_CALC_SHADOW_POS].hits);
    LIGHT_CalcShadowPositions();
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_CalcShadowPositions]");
    } else {
        LogMilestone("LIGHT_CalcShadowPositions", hit);
    }
}

static void __cdecl Detour_LIGHT_UpdateDynamicLightPositions()
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_UPDATE_DYN_POS].hits);
    LIGHT_UpdateDynamicLightPositions();
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_UpdateDynamicLightPositions]");
    } else {
        LogMilestone("LIGHT_UpdateDynamicLightPositions", hit);
    }
}

static LightInstance* __cdecl Detour_LIGHT_CreateDynamicLight(
    BaseInstance* inst, int segment, int r, int g, int b,
    int radius, int priority, int lifeTime,
    uint8_t activeFlag, uint8_t castShadow, int checkPlayerDist)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_CREATE_DYN].hits);
    LightInstance* res = LIGHT_CreateDynamicLight(
        inst, segment, r, g, b, radius, priority, lifeTime, activeFlag, castShadow, checkPlayerDist);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_CreateDynamicLight] inst=%p rgb=(%d,%d,%d) rad=%d -> %p",
                inst, r, g, b, radius, res);
    } else {
        LogMilestone("LIGHT_CreateDynamicLight", hit);
    }
    return res;
}

static void __cdecl Detour_LIGHT_KillDynamicLightWithID(uint32_t lightID)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_KILL_ID].hits);
    LIGHT_KillDynamicLightWithID(lightID);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_KillDynamicLightWithID] id=%u", lightID);
    } else {
        LogMilestone("LIGHT_KillDynamicLightWithID", hit);
    }
}

static void __cdecl Detour_LIGHT_KillAllDynamicLightsWithGroup(BaseInstance* inst, int groupID)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_KILL_ALL_GRP].hits);
    LIGHT_KillAllDynamicLightsWithGroup(inst, groupID);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_KillAllDynamicLightsWithGroup] inst=%p grp=%d", inst, groupID);
    } else {
        LogMilestone("LIGHT_KillAllDynamicLightsWithGroup", hit);
    }
}

static void __cdecl Detour_LIGHT_KillAllDynamicLights(BaseInstance* inst)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_KILL_ALL].hits);
    LIGHT_KillAllDynamicLights(inst);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_KillAllDynamicLights] inst=%p", inst);
    } else {
        LogMilestone("LIGHT_KillAllDynamicLights", hit);
    }
}

static void __cdecl Detour_LIGHT_IrradianceLightSetup(
    const float* pos, float* outMatrices, float* outAmbient,
    int isPlayer, int mode, int streamUnitID)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_LIGHT_IRRADIANCE_SETUP].hits);
    LIGHT_IrradianceLightSetup(pos, outMatrices, outAmbient, isPlayer, mode, streamUnitID);
    if (hit == 1) {
        HookLog("FIRST HIT [LIGHT_IrradianceLightSetup] player=%d mode=%d unit=%d",
                isPlayer, mode, streamUnitID);
    } else {
        LogMilestone("LIGHT_IrradianceLightSetup", hit);
    }
}

// ---------------------------------------------------------------------------
// game/weather.cpp wrappers
// ---------------------------------------------------------------------------
static int __cdecl Detour_Weather_GetHeight(Level* level, const cdc::Vector3* pos)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_WEATHER_GET_HEIGHT].hits);
    int res = Weather_GetHeight(level, pos);
    if (hit == 1) {
        HookLog("FIRST HIT [Weather_GetHeight] level=%p -> %d", level, res);
    } else {
        LogMilestone("Weather_GetHeight", hit);
    }
    return res;
}

static int __cdecl Detour_Weather_GetHeight_Drawn(Level* level, const cdc::Vector3* pos)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_WEATHER_GET_HEIGHT_DRAWN].hits);
    int res = Weather_GetHeight_Drawn(level, pos);
    if (hit == 1) {
        HookLog("FIRST HIT [Weather_GetHeight_Drawn] level=%p -> %d", level, res);
    } else {
        LogMilestone("Weather_GetHeight_Drawn", hit);
    }
    return res;
}

// ---------------------------------------------------------------------------
// game/Objects/objectFx.cpp wrappers
// ---------------------------------------------------------------------------
static void __cdecl Detour_OBJ_AddLatentEffect(
    Instance* instance, int16_t effectIndex, float delay, int8_t param)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_OBJ_ADD_LATENT].hits);
    OBJ_AddLatentEffect(instance, effectIndex, delay, param);
    if (hit == 1) {
        HookLog("FIRST HIT [OBJ_AddLatentEffect] inst=%p idx=%d delay=%.2f",
                instance, static_cast<int>(effectIndex), static_cast<double>(delay));
    } else {
        LogMilestone("OBJ_AddLatentEffect", hit);
    }
}

static void __cdecl Detour_OBJ_TriggerLatentEffect(Instance* instance, int effectIndex, int param)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_OBJ_TRIGGER_LATENT].hits);
    OBJ_TriggerLatentEffect(instance, effectIndex, param);
    if (hit == 1) {
        HookLog("FIRST HIT [OBJ_TriggerLatentEffect] inst=%p idx=%d param=%d",
                instance, effectIndex, param);
    } else {
        LogMilestone("OBJ_TriggerLatentEffect", hit);
    }
}

static void __cdecl Detour_OBJ_CheckLatentEffects(Instance* instance, float dt)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_OBJ_CHECK_LATENT].hits);
    OBJ_CheckLatentEffects(instance, dt);
    if (hit == 1) {
        HookLog("FIRST HIT [OBJ_CheckLatentEffects] inst=%p dt=%.4f",
                instance, static_cast<double>(dt));
    } else {
        LogMilestone("OBJ_CheckLatentEffects", hit);
    }
}

static void __cdecl Detour_OBJ_FadeOut(Instance* instance)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_OBJ_FADE_OUT].hits);
    OBJ_FadeOut(instance);
    if (hit == 1) {
        HookLog("FIRST HIT [OBJ_FadeOut] inst=%p", instance);
    } else {
        LogMilestone("OBJ_FadeOut", hit);
    }
}

static void __cdecl Detour_OBJ_TriggerHitReactionEffects(
    Instance* instance, int reactionType, int flags, int mask, const float* hitPos)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_OBJ_TRIGGER_HIT_REACT].hits);
    OBJ_TriggerHitReactionEffects(instance, reactionType, flags, mask, hitPos);
    if (hit == 1) {
        HookLog("FIRST HIT [OBJ_TriggerHitReactionEffects] inst=%p type=%d flags=0x%X",
                instance, reactionType, static_cast<unsigned>(flags));
    } else {
        LogMilestone("OBJ_TriggerHitReactionEffects", hit);
    }
}

static void __cdecl Detour_OBJ_EndBurning(Instance* instance, void* lightGroup)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_OBJ_END_BURNING].hits);
    OBJ_EndBurning(instance, lightGroup);
    if (hit == 1) {
        HookLog("FIRST HIT [OBJ_EndBurning] inst=%p", instance);
    } else {
        LogMilestone("OBJ_EndBurning", hit);
    }
}

static void __cdecl Detour_OBJ_BurningTrans(Instance* instance)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_OBJ_BURNING_TRANS].hits);
    OBJ_BurningTrans(instance);
    if (hit == 1) {
        HookLog("FIRST HIT [OBJ_BurningTrans] inst=%p", instance);
    } else {
        LogMilestone("OBJ_BurningTrans", hit);
    }
}

// ---------------------------------------------------------------------------
// game/pc/image.cpp wrappers
// ---------------------------------------------------------------------------
static PCImageHandle* __cdecl Detour_IMAGE_CreateImage(int width, int height, int bppShift, int format)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_IMAGE_CREATE].hits);
    PCImageHandle* res = IMAGE_CreateImage(width, height, bppShift, format);
    if (hit == 1) {
        HookLog("FIRST HIT [IMAGE_CreateImage] %dx%d bppShift=%d fmt=%d -> %p",
                width, height, bppShift, format, res);
    } else {
        LogMilestone("IMAGE_CreateImage", hit);
    }
    return res;
}

static void __cdecl Detour_IMAGE_WriteImage(PCImageHandle* image, const void* srcPixels)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_IMAGE_WRITE].hits);
    IMAGE_WriteImage(image, srcPixels);
    if (hit == 1) {
        HookLog("FIRST HIT [IMAGE_WriteImage] img=%p", image);
    } else {
        LogMilestone("IMAGE_WriteImage", hit);
    }
}

static void __cdecl Detour_IMAGE_FreeImage(PCImageHandle* image)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_IMAGE_FREE].hits);
    IMAGE_FreeImage(image);
    if (hit == 1) {
        HookLog("FIRST HIT [IMAGE_FreeImage] img=%p", image);
    } else {
        LogMilestone("IMAGE_FreeImage", hit);
    }
}

static PCImageHandle* __cdecl Detour_IMAGE_LoadImage(const char* filename)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_IMAGE_LOAD].hits);
    PCImageHandle* res = IMAGE_LoadImage(filename);
    if (hit == 1) {
        HookLog("FIRST HIT [IMAGE_LoadImage] file=%s -> %p",
                filename ? filename : "(null)", res);
    } else {
        LogMilestone("IMAGE_LoadImage", hit);
    }
    return res;
}

static uint32_t __cdecl Detour_IMAGE_GetTPageID(const PCImageHandle* image, int index)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_IMAGE_GET_TPAGE].hits);
    uint32_t res = IMAGE_GetTPageID(image, index);
    if (hit == 1) {
        HookLog("FIRST HIT [IMAGE_GetTPageID] img=%p idx=%d -> 0x%X", image, index, res);
    } else {
        LogMilestone("IMAGE_GetTPageID", hit);
    }
    return res;
}

static void __cdecl Detour_IMAGE_DrawImageAlpha(
    PCImageHandle* image, float x, float y, float w, float h,
    float z, float r, float g, float b, float alpha, bool forceSort)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_IMAGE_DRAW_ALPHA].hits);
    IMAGE_DrawImageAlpha(image, x, y, w, h, z, r, g, b, alpha, forceSort);
    if (hit == 1) {
        HookLog("FIRST HIT [IMAGE_DrawImageAlpha] img=%p (%.1f,%.1f,%.1f,%.1f) a=%.2f",
                image,
                static_cast<double>(x), static_cast<double>(y),
                static_cast<double>(w), static_cast<double>(h),
                static_cast<double>(alpha));
    } else {
        LogMilestone("IMAGE_DrawImageAlpha", hit);
    }
}

static void __cdecl Detour_IMAGE_GetSize(const PCImageHandle* image, int* outWidth, int* outHeight)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_IMAGE_GET_SIZE].hits);
    IMAGE_GetSize(image, outWidth, outHeight);
    if (hit == 1) {
        HookLog("FIRST HIT [IMAGE_GetSize] img=%p -> %dx%d",
                image, outWidth ? *outWidth : -1, outHeight ? *outHeight : -1);
    } else {
        LogMilestone("IMAGE_GetSize", hit);
    }
}

static void __cdecl Detour_IMAGE_DrawImage(
    PCImageHandle* image, float x, float y, float w, float h,
    float z, float r, float g, float b)
{
    LONG hit = InterlockedIncrement(&g_tier9Hooks[T9_IMAGE_DRAW].hits);
    IMAGE_DrawImage(image, x, y, w, h, z, r, g, b);
    if (hit == 1) {
        HookLog("FIRST HIT [IMAGE_DrawImage] img=%p (%.1f,%.1f,%.1f,%.1f)",
                image,
                static_cast<double>(x), static_cast<double>(y),
                static_cast<double>(w), static_cast<double>(h));
    } else {
        LogMilestone("IMAGE_DrawImage", hit);
    }
}

Tier9Entry g_tier9Hooks[T9_COUNT] = {
    // game/Light3d.cpp (18)
    { "LIGHT_InitDynamicLights",                        0x004598E0, reinterpret_cast<void*>(&Detour_LIGHT_InitDynamicLights),                        kPrologue_LightInitDyn,        sizeof(kPrologue_LightInitDyn),        {}, 0 },
    { "LIGHT_KillDynamicLightInstanceFadeoutWithGroup", 0x00459920, reinterpret_cast<void*>(&Detour_LIGHT_KillDynamicLightInstanceFadeoutWithGroup), kPrologue_LightKillFadeGroup,  sizeof(kPrologue_LightKillFadeGroup),  {}, 0 },
    { "LIGHT_KillDynamicLightInstanceFadeout",          0x00459A50, reinterpret_cast<void*>(&Detour_LIGHT_KillDynamicLightInstanceFadeout),          kPrologue_LightKillFade,       sizeof(kPrologue_LightKillFade),       {}, 0 },
    { "LIGHT_SetDynamicLightPosition",                  0x00459A70, reinterpret_cast<void*>(&Detour_LIGHT_SetDynamicLightPosition),                  kPrologue_Arg0TestEax,         sizeof(kPrologue_Arg0TestEax),         {}, 0 },
    { "LIGHT_SetDynamicLightColorAndRadius",            0x00459A90, reinterpret_cast<void*>(&Detour_LIGHT_SetDynamicLightColorAndRadius),            kPrologue_LightSetColorRadius, sizeof(kPrologue_LightSetColorRadius), {}, 0 },
    { "LIGHT_SetDynamicLightFadeTimes",                 0x00459AF0, reinterpret_cast<void*>(&Detour_LIGHT_SetDynamicLightFadeTimes),                 kPrologue_Arg0TestEax,         sizeof(kPrologue_Arg0TestEax),         {}, 0 },
    { "LIGHT_SetLightTable",                            0x00459B10, reinterpret_cast<void*>(&Detour_LIGHT_SetLightTable),                            kPrologue_LightSetTable,       sizeof(kPrologue_LightSetTable),       {}, 0 },
    { "LIGHT_SetLightTableInstance",                    0x00459C60, reinterpret_cast<void*>(&Detour_LIGHT_SetLightTableInstance),                    kPrologue_LightSetTableInst,   sizeof(kPrologue_LightSetTableInst),   {}, 0 },
    { "LIGHT_RelocateDynamicLights",                    0x00459C90, reinterpret_cast<void*>(&Detour_LIGHT_RelocateDynamicLights),                    kPrologue_LightRelocate,       sizeof(kPrologue_LightRelocate),       {}, 0 },
    { "LIGHT_Find",                                     0x0045A2E0, reinterpret_cast<void*>(&Detour_LIGHT_Find),                                     kPrologue_LightFind,           sizeof(kPrologue_LightFind),           {}, 0 },
    { "LIGHT_AddLightResource",                         0x0045A320, reinterpret_cast<void*>(&Detour_LIGHT_AddLightResource),                         kPrologue_FrameAlign8,         sizeof(kPrologue_FrameAlign8),         {}, 0 },
    { "LIGHT_CalcShadowPositions",                      0x0045A390, reinterpret_cast<void*>(&Detour_LIGHT_CalcShadowPositions),                      kPrologue_FrameAlign16,        sizeof(kPrologue_FrameAlign16),        {}, 0 },
    { "LIGHT_UpdateDynamicLightPositions",              0x0045A650, reinterpret_cast<void*>(&Detour_LIGHT_UpdateDynamicLightPositions),              kPrologue_FrameAlign16,        sizeof(kPrologue_FrameAlign16),        {}, 0 },
    { "LIGHT_CreateDynamicLight",                       0x0045A820, reinterpret_cast<void*>(&Detour_LIGHT_CreateDynamicLight),                       kPrologue_FrameAlign16,        sizeof(kPrologue_FrameAlign16),        {}, 0 },
    { "LIGHT_KillDynamicLightWithID",                   0x0045AA00, reinterpret_cast<void*>(&Detour_LIGHT_KillDynamicLightWithID),                   kPrologue_LightKillID,         sizeof(kPrologue_LightKillID),         {}, 0 },
    { "LIGHT_KillAllDynamicLightsWithGroup",            0x0045AA50, reinterpret_cast<void*>(&Detour_LIGHT_KillAllDynamicLightsWithGroup),            kPrologue_LightKillAllGroup,   sizeof(kPrologue_LightKillAllGroup),   {}, 0 },
    { "LIGHT_KillAllDynamicLights",                     0x0045AAA0, reinterpret_cast<void*>(&Detour_LIGHT_KillAllDynamicLights),                     kPrologue_LightKillAll,        sizeof(kPrologue_LightKillAll),        {}, 0 },
    { "LIGHT_IrradianceLightSetup",                     0x0045AAB0, reinterpret_cast<void*>(&Detour_LIGHT_IrradianceLightSetup),                     kPrologue_FrameAlign16,        sizeof(kPrologue_FrameAlign16),        {}, 0 },
    // game/weather.cpp (2)
    { "Weather_GetHeight",                              0x0046F3D0, reinterpret_cast<void*>(&Detour_Weather_GetHeight),                              kPrologue_WeatherGetHeight,    sizeof(kPrologue_WeatherGetHeight),    {}, 0 },
    { "Weather_GetHeight_Drawn",                        0x0046F500, reinterpret_cast<void*>(&Detour_Weather_GetHeight_Drawn),                        kPrologue_WeatherGetHeightDrawn, sizeof(kPrologue_WeatherGetHeightDrawn), {}, 0 },
    // game/Objects/objectFx.cpp (7)
    { "OBJ_AddLatentEffect",                            0x005310F0, reinterpret_cast<void*>(&Detour_OBJ_AddLatentEffect),                            kPrologue_ObjAddLatent,        sizeof(kPrologue_ObjAddLatent),        {}, 0 },
    { "OBJ_TriggerLatentEffect",                        0x00531130, reinterpret_cast<void*>(&Detour_OBJ_TriggerLatentEffect),                        kPrologue_ObjTriggerLatent,    sizeof(kPrologue_ObjTriggerLatent),    {}, 0 },
    { "OBJ_CheckLatentEffects",                         0x005311C0, reinterpret_cast<void*>(&Detour_OBJ_CheckLatentEffects),                         kPrologue_PushEbxArg0,         sizeof(kPrologue_PushEbxArg0),         {}, 0 },
    { "OBJ_FadeOut",                                    0x00531230, reinterpret_cast<void*>(&Detour_OBJ_FadeOut),                                    kPrologue_ObjFadeOut,          sizeof(kPrologue_ObjFadeOut),          {}, 0 },
    { "OBJ_TriggerHitReactionEffects",                  0x005313B0, reinterpret_cast<void*>(&Detour_OBJ_TriggerHitReactionEffects),                  kPrologue_ObjTriggerHitReact,  sizeof(kPrologue_ObjTriggerHitReact),  {}, 0 },
    { "OBJ_EndBurning",                                 0x005315B0, reinterpret_cast<void*>(&Detour_OBJ_EndBurning),                                 kPrologue_ObjEndBurning,       sizeof(kPrologue_ObjEndBurning),       {}, 0 },
    { "OBJ_BurningTrans",                               0x00531610, reinterpret_cast<void*>(&Detour_OBJ_BurningTrans),                               kPrologue_PushEbxArg0,         sizeof(kPrologue_PushEbxArg0),         {}, 0 },
    // game/pc/image.cpp (8)
    { "IMAGE_CreateImage",                              0x00401020, reinterpret_cast<void*>(&Detour_IMAGE_CreateImage),                              kPrologue_ImageCreate,         sizeof(kPrologue_ImageCreate),         {}, 0 },
    { "IMAGE_WriteImage",                               0x004011E0, reinterpret_cast<void*>(&Detour_IMAGE_WriteImage),                               kPrologue_ImageWrite,          sizeof(kPrologue_ImageWrite),          {}, 0 },
    { "IMAGE_FreeImage",                                0x00401410, reinterpret_cast<void*>(&Detour_IMAGE_FreeImage),                                kPrologue_PushEbxArg0,         sizeof(kPrologue_PushEbxArg0),         {}, 0 },
    { "IMAGE_LoadImage",                                0x00401480, reinterpret_cast<void*>(&Detour_IMAGE_LoadImage),                                kPrologue_ImageLoad,           sizeof(kPrologue_ImageLoad),           {}, 0 },
    { "IMAGE_GetTPageID",                               0x00401520, reinterpret_cast<void*>(&Detour_IMAGE_GetTPageID),                               kPrologue_LightKillFade,       sizeof(kPrologue_LightKillFade),       {}, 0 },
    { "IMAGE_DrawImageAlpha",                           0x00401530, reinterpret_cast<void*>(&Detour_IMAGE_DrawImageAlpha),                           kPrologue_ImageDrawAlpha,      sizeof(kPrologue_ImageDrawAlpha),      {}, 0 },
    { "IMAGE_GetSize",                                  0x004018F0, reinterpret_cast<void*>(&Detour_IMAGE_GetSize),                                  kPrologue_ImageGetSize,        sizeof(kPrologue_ImageGetSize),        {}, 0 },
    { "IMAGE_DrawImage",                                0x00401910, reinterpret_cast<void*>(&Detour_IMAGE_DrawImage),                                kPrologue_ImageDraw,           sizeof(kPrologue_ImageDraw),           {}, 0 },
};

} // namespace

void HooksTier9_Install()
{
    HookLog("--- Installing Tier 9 Light3d, Weather, ObjectFX & PC Image Hooks ---");
    int installed = 0;
    for (int i = 0; i < T9_COUNT; ++i) {
        Tier9Entry& e = g_tier9Hooks[i];
        if (Detour_Install(&e.hook, e.name, e.retailAddr, e.detourFn, e.prologue, e.prologueLen)) {
            ++installed;
        }
    }
    HookLog("--- Tier 9 Hook Install Complete: %d / %d active ---", installed, T9_COUNT);
}

void HooksTier9_Remove()
{
    for (int i = T9_COUNT - 1; i >= 0; --i) {
        Detour_Remove(&g_tier9Hooks[i].hook);
    }
}

void HooksTier9_LogSummary()
{
    HookLog("=== Tier 9 Light3d, Weather, ObjectFX & PC Image Summary ===");
    for (int i = 0; i < T9_COUNT; ++i) {
        const Tier9Entry& e = g_tier9Hooks[i];
        HookLog("  %-48s @ 0x%08lX [%s]: %8ld hits",
                e.name,
                static_cast<unsigned long>(e.retailAddr),
                e.hook.installed ? "ACTIVE" : "INACTIVE",
                static_cast<long>(e.hits));
    }
}
