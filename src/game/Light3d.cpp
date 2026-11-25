#include "game/Light3d.h"

#include <cstring>

static const int MAX_DYNAMIC_LIGHTS = 64;
static LightInstance s_dynamicLights[MAX_DYNAMIC_LIGHTS];
static unsigned int s_nextLightID = 1;
static void* s_activeLightTable = nullptr;

// PDB: 0x0045af60
void LIGHT_InitDynamicLights()
{
    std::memset(s_dynamicLights, 0, sizeof(s_dynamicLights));
    s_nextLightID = 1;
}

// PDB: 0x0045afa0
void LIGHT_KillDynamicLightInstanceFadeoutWithGroup(BaseInstance* inst, int groupID, int fadeout)
{
    for (int i = 0; i < MAX_DYNAMIC_LIGHTS; ++i) {
        LightInstance& l = s_dynamicLights[i];
        if (l.lightID == 0) {
            continue;
        }
        if (l.lightInstance == inst && (groupID < 0 || l.group_id == static_cast<uint16_t>(groupID))) {
            if (fadeout <= 0) {
                std::memset(&l, 0, sizeof(l));
            } else {
                l.fadeout = static_cast<uint16_t>(fadeout);
                l.lifeTime = l.diffTime + fadeout;
            }
        }
    }
}

// PDB: 0x0045b0d0
void LIGHT_KillDynamicLightInstanceFadeout(BaseInstance* inst, int fadeout)
{
    LIGHT_KillDynamicLightInstanceFadeoutWithGroup(inst, -1, fadeout);
}

// PDB: 0x0045b0f0
void LIGHT_SetDynamicLightPosition(unsigned int lightID, float x, float y, float z)
{
    LightInstance* l = LIGHT_Find(lightID);
    if (!l) {
        return;
    }
    l->x = x;
    l->y = y;
    l->z = z;
}

// PDB: 0x0045b110
void LIGHT_SetDynamicLightColorAndRadius(unsigned int lightID, float r, float g, float b, float radius)
{
    LightInstance* l = LIGHT_Find(lightID);
    if (!l) {
        return;
    }
    l->r = r;
    l->g = g;
    l->b = b;
    l->radius = radius;
    l->cRadius = radius;
}

// PDB: 0x0045b170
void LIGHT_SetDynamicLightFadeTimes(unsigned int lightID, uint16_t fadein, uint16_t fadeout)
{
    LightInstance* l = LIGHT_Find(lightID);
    if (!l) {
        return;
    }
    l->fadein = fadein;
    l->fadeout = fadeout;
}

// PDB: 0x0045b190
void LIGHT_SetLightTable(void* table)
{
    s_activeLightTable = table;
}

// PDB: 0x0045b2e0
void LIGHT_SetLightTableInstance(Instance* inst)
{
    (void)inst;
    (void)s_activeLightTable;
}

// PDB: 0x0045b310
void LIGHT_RelocateDynamicLights(intptr_t offset)
{
    if (offset == 0) {
        return;
    }
    for (int i = 0; i < MAX_DYNAMIC_LIGHTS; ++i) {
        if (s_dynamicLights[i].lightID != 0 && s_dynamicLights[i].pLightResource != nullptr) {
            s_dynamicLights[i].pLightResource = reinterpret_cast<void*>(
                reinterpret_cast<intptr_t>(s_dynamicLights[i].pLightResource) + offset);
        }
    }
}

// PDB: 0x0045b960
LightInstance* LIGHT_Find(unsigned int lightID)
{
    if (lightID == 0) {
        return nullptr;
    }
    for (int i = 0; i < MAX_DYNAMIC_LIGHTS; ++i) {
        if (s_dynamicLights[i].lightID == lightID) {
            return &s_dynamicLights[i];
        }
    }
    return nullptr;
}

// PDB: 0x0045b9a0
void LIGHT_AddLightResource(LightInstance* light, void* resource)
{
    if (light) {
        light->pLightResource = resource;
    }
}

// PDB: 0x0045b9b0
void LIGHT_CalcShadowPositions(Instance* inst)
{
    (void)inst;
}

// PDB: 0x0045bc70
void LIGHT_UpdateDynamicLightPositions(int deltaTime)
{
    for (int i = 0; i < MAX_DYNAMIC_LIGHTS; ++i) {
        LightInstance& l = s_dynamicLights[i];
        if (l.lightID == 0) {
            continue;
        }
        l.diffTime += deltaTime;
        if (l.lifeTime > 0 && l.diffTime >= l.lifeTime) {
            std::memset(&l, 0, sizeof(l));
            continue;
        }
        l.px = l.x;
        l.py = l.y;
        l.pz = l.z;
    }
}

// PDB: 0x0045be40
unsigned int LIGHT_CreateDynamicLight(
    float x, float y, float z, float radius,
    float r, float g, float b,
    BaseInstance* owner, uint16_t groupID)
{
    for (int i = 0; i < MAX_DYNAMIC_LIGHTS; ++i) {
        if (s_dynamicLights[i].lightID == 0) {
            LightInstance& l = s_dynamicLights[i];
            std::memset(&l, 0, sizeof(l));
            l.x = x;
            l.y = y;
            l.z = z;
            l.px = x;
            l.py = y;
            l.pz = z;
            l.radius = radius;
            l.cRadius = radius;
            l.r = r;
            l.g = g;
            l.b = b;
            l.mr = r;
            l.mg = g;
            l.mb = b;
            l.lightInstance = owner;
            l.group_id = groupID;
            l.lightID = s_nextLightID++;
            if (s_nextLightID == 0) {
                s_nextLightID = 1;
            }
            return l.lightID;
        }
    }
    return 0;
}

// PDB: 0x0045c020
void LIGHT_KillDynamicLightWithID(unsigned int lightID)
{
    LightInstance* l = LIGHT_Find(lightID);
    if (l) {
        std::memset(l, 0, sizeof(LightInstance));
    }
}

// PDB: 0x0045c050
void LIGHT_KillAllDynamicLightsWithGroup(uint16_t groupID)
{
    for (int i = 0; i < MAX_DYNAMIC_LIGHTS; ++i) {
        if (s_dynamicLights[i].lightID != 0 && s_dynamicLights[i].group_id == groupID) {
            std::memset(&s_dynamicLights[i], 0, sizeof(LightInstance));
        }
    }
}

// PDB: 0x0045c110
void LIGHT_KillAllDynamicLights()
{
    std::memset(s_dynamicLights, 0, sizeof(s_dynamicLights));
}

// PDB: 0x0045c190
void LIGHT_IrradianceLightSetup(Instance* inst)
{
    (void)inst;
}
