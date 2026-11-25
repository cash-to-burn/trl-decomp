#ifndef GAME_LIGHT3D_H
#define GAME_LIGHT3D_H

#include <cstddef>
#include <cstdint>

struct BaseInstance;
struct Instance;

// PDB TI: 0x6dc6 / size: 0x64 (100 bytes)
struct LightInstance {
    float x;                       // 0x00
    float y;                       // 0x04
    float z;                       // 0x08
    float radius;                  // 0x0c
    float r;                       // 0x10
    float g;                       // 0x14
    float b;                       // 0x18
    BaseInstance* lightInstance;   // 0x1c
    float mr;                      // 0x20
    float mg;                      // 0x24
    float mb;                      // 0x28
    int diffTime;                  // 0x2c
    int lifeTime;                  // 0x30
    signed char inBSP;             // 0x34
    signed char Priority;          // 0x35
    uint16_t segment;              // 0x36
    signed char lightNumber;       // 0x38
    signed char castShadow;        // 0x39
    uint16_t group_id;             // 0x3a
    uint16_t fadein;               // 0x3c
    uint16_t fadeout;              // 0x3e
    float px;                      // 0x40
    float py;                      // 0x44
    float pz;                      // 0x48
    float cRadius;                 // 0x4c
    uint16_t nx;                   // 0x50
    uint16_t ny;                   // 0x52
    uint16_t nz;                   // 0x54
    uint16_t hotspotAngle;         // 0x56
    uint16_t falloffAngle;         // 0x58
    uint16_t pad;                  // 0x5a
    unsigned int lightID;          // 0x5c
    void* pLightResource;          // 0x60
};
static_assert(sizeof(LightInstance) == 0x64, "LightInstance size mismatch");

void LIGHT_InitDynamicLights();                                                                    // PDB: 0x0045af60
void LIGHT_KillDynamicLightInstanceFadeoutWithGroup(BaseInstance* inst, int groupID, int fadeout); // PDB: 0x0045afa0
void LIGHT_KillDynamicLightInstanceFadeout(BaseInstance* inst, int fadeout);                       // PDB: 0x0045b0d0
void LIGHT_SetDynamicLightPosition(unsigned int lightID, float x, float y, float z);               // PDB: 0x0045b0f0
void LIGHT_SetDynamicLightColorAndRadius(unsigned int lightID, float r, float g, float b, float radius); // PDB: 0x0045b110
void LIGHT_SetDynamicLightFadeTimes(unsigned int lightID, uint16_t fadein, uint16_t fadeout);      // PDB: 0x0045b170
void LIGHT_SetLightTable(void* table);                                                             // PDB: 0x0045b190
void LIGHT_SetLightTableInstance(Instance* inst);                                                  // PDB: 0x0045b2e0
void LIGHT_RelocateDynamicLights(intptr_t offset);                                                 // PDB: 0x0045b310
LightInstance* LIGHT_Find(unsigned int lightID);                                                   // PDB: 0x0045b960
void LIGHT_AddLightResource(LightInstance* light, void* resource);                                 // PDB: 0x0045b9a0
void LIGHT_CalcShadowPositions(Instance* inst);                                                    // PDB: 0x0045b9b0
void LIGHT_UpdateDynamicLightPositions(int deltaTime);                                             // PDB: 0x0045bc70
unsigned int LIGHT_CreateDynamicLight(float x, float y, float z, float radius, float r, float g, float b, BaseInstance* owner, uint16_t groupID); // PDB: 0x0045be40
void LIGHT_KillDynamicLightWithID(unsigned int lightID);                                           // PDB: 0x0045c020
void LIGHT_KillAllDynamicLightsWithGroup(uint16_t groupID);                                        // PDB: 0x0045c050
void LIGHT_KillAllDynamicLights();                                                                 // PDB: 0x0045c110
void LIGHT_IrradianceLightSetup(Instance* inst);                                                   // PDB: 0x0045c190

#endif // GAME_LIGHT3D_H
