#ifndef GAME_PHYSICS_MULTIBODYCLIENT_H
#define GAME_PHYSICS_MULTIBODYCLIENT_H

#include <cstddef>
#include <cstdint>
#include "cdc/runtime/cdcMath/Math.h"
#include "game/Multibody/src/Body.h"
#include "game/Multibody/src/Geometry.h"
#include "game/Multibody/src/Joint.h"
#include "game/Multibody/src/LineProbe.h"
#include "game/Multibody/src/MassProperties.h"
#include "game/Multibody/src/MultibodyTypes.h"
#include "game/collide.h"
#include "game/instance.h"

struct CharacterProxy;
struct IndexedFace;
struct LayeredSound;
struct PCollideInfo;
struct RagdollBone;
struct TerrainGroup;

// PDB: PhysCollideGameData (size: 0x04, TI: 0x59af)
struct PhysCollideGameData {
    uint16_t mass;            // 0x00
    int8_t buoyancyFactor;    // 0x02
    int8_t explosionFactor;   // 0x03
};
static_assert(sizeof(PhysCollideGameData) == 0x04, "PhysCollideGameData size mismatch");

// PDB: GameplayGameData (size: 0x04, TI: 0x59a6)
struct GameplayGameData {
    int8_t iHitMaterialType;  // 0x00
    int8_t pad;               // 0x01
    uint8_t damage;           // 0x02
    uint8_t pad03;            // 0x03
};
static_assert(sizeof(GameplayGameData) == 0x04, "GameplayGameData size mismatch");

// PDB: HBox (size: 0x40, TI: 0x59cf)
struct alignas(16) HBox {
    cdc::Vector3 width;              // 0x00
    cdc::Vector3 pos;                // 0x10
    cdc::Quat quat;                  // 0x20
    uint8_t flags;                   // 0x30
    uint8_t pad031;                  // 0x31
    int8_t id;                       // 0x32
    int8_t rank;                     // 0x33
    PhysCollideGameData physCollide; // 0x34
    GameplayGameData gameplay;       // 0x38
    uint32_t pad03c;                 // 0x3c
};
static_assert(offsetof(HBox, flags) == 0x30, "HBox::flags offset mismatch");
static_assert(offsetof(HBox, physCollide) == 0x34, "HBox::physCollide offset mismatch");
static_assert(sizeof(HBox) == 0x40, "HBox size mismatch");

// PDB: HCapsule (size: 0x30, TI: 0x59bc)
struct alignas(16) HCapsule {
    cdc::Vector3 pos;                // 0x00
    cdc::Quat quat;                  // 0x10
    uint8_t flags;                   // 0x20
    uint8_t pad021;                  // 0x21
    int8_t id;                       // 0x22
    int8_t rank;                     // 0x23
    uint16_t radius;                 // 0x24
    uint16_t length;                 // 0x26
    PhysCollideGameData physCollide; // 0x28
    GameplayGameData gameplay;       // 0x2c
};
static_assert(offsetof(HCapsule, radius) == 0x24, "HCapsule::radius offset mismatch");
static_assert(offsetof(HCapsule, length) == 0x26, "HCapsule::length offset mismatch");
static_assert(sizeof(HCapsule) == 0x30, "HCapsule size mismatch");

// PDB: HSphere (size: 0x18, TI: 0x59b3)
struct HSphere {
    uint8_t flags;                   // 0x00
    uint8_t pad001;                  // 0x01
    int8_t id;                       // 0x02
    int8_t rank;                     // 0x03
    uint16_t radius;                 // 0x04
    int16_t pos[3];                  // 0x06 (PDB: Position position)
    uint32_t radiusSquared;          // 0x0c
    PhysCollideGameData physCollide; // 0x10
    GameplayGameData gameplay;       // 0x14
};
static_assert(offsetof(HSphere, pos) == 0x06, "HSphere::pos offset mismatch");
static_assert(offsetof(HSphere, physCollide) == 0x10, "HSphere::physCollide offset mismatch");
static_assert(sizeof(HSphere) == 0x18, "HSphere size mismatch");

// PDB: RigidBodyProp (size: 0x30, TI: 0x6c43)
struct RigidBodyProp {
    enum RigidBodyPropFlags {
        autoSleepFlag = 1,
        startSleepingFlag = 2
    };

    float restitution;             // 0x00
    float friction;                // 0x04
    float linearDrag;              // 0x08
    float angularDrag;             // 0x0c
    float sleepLinearThreshold;    // 0x10
    float sleepAngularThreshold;   // 0x14
    int contactRank;               // 0x18
    float massOverride;            // 0x1c
    LayeredSound* sound;           // 0x20
    LayeredSound* soundWater;      // 0x24
    float damageFactor;            // 0x28
    unsigned short flags;          // 0x2c
    uint16_t pad02e;               // 0x2e
};
static_assert(offsetof(RigidBodyProp, sound) == 0x20, "RigidBodyProp::sound offset mismatch");
static_assert(offsetof(RigidBodyProp, flags) == 0x2c, "RigidBodyProp::flags offset mismatch");
static_assert(sizeof(RigidBodyProp) == 0x30, "RigidBodyProp size mismatch");

// PDB: GeometryClientData (size: 0x10)
struct GeometryClientData {
    BaseInstance* instance;   // 0x00
    HPrim* prim;              // 0x04
    RagdollBone* bone;        // 0x08
    CharacterProxy* proxy;    // 0x0c
};
static_assert(sizeof(GeometryClientData) == 0x10, "GeometryClientData size mismatch");

// PDB: AnimatedGeoms (size: 0xa4, TI: 0x69f6)
struct AnimatedGeoms {
    Geometry* geom[32];    // 0x00
    int8_t segment[32];    // 0x80
    int numGeoms;          // 0xa0

    void AddGeom(Geometry* g, short seg);
    // 0x00553870 (PDB: 0x00555a90 / ?RemoveGeom@AnimatedGeoms@@QAEXH@Z)
    void RemoveGeom(int index);
    // 0x005561e0 (PDB: 0x005582d0 / ?UpdateGeomTransforms@AnimatedGeoms@@QAEXPAVBaseInstance@@@Z)
    void UpdateGeomTransforms(BaseInstance* instance);
};
static_assert(offsetof(AnimatedGeoms, segment) == 0x80, "AnimatedGeoms::segment offset mismatch");
static_assert(offsetof(AnimatedGeoms, numGeoms) == 0xa0, "AnimatedGeoms::numGeoms offset mismatch");
static_assert(sizeof(AnimatedGeoms) == 0xa4, "AnimatedGeoms size mismatch");

// PDB: MiniInstanceList (size: 0xa010)
struct MiniInstanceList {
    int numInstances;           // 0x0000
    int nextInstanceID;         // 0x0004
    BaseInstance* first;        // 0x0008
    BaseInstance* first_free;   // 0x000c
    BaseInstance instance[160]; // 0x0010
};
static_assert(offsetof(MiniInstanceList, instance) == 0x0010, "MiniInstanceList::instance offset mismatch");
static_assert(sizeof(MiniInstanceList) == 0xa010, "MiniInstanceList size mismatch");

// PDB: LineTerrainResult (size: 0x08)
struct LineTerrainResult {
    IndexedFace* face;         // 0x00
    TerrainGroup* terrainGroup;// 0x04
};
static_assert(sizeof(LineTerrainResult) == 0x08, "LineTerrainResult size mismatch");

// PDB: LineProbeResult (size: 0x30, TI: 0x8772)
struct alignas(16) LineProbeResult {
    enum hitType {
        NoType = 0,
        TerrainType = 1,
        GeometryType = 2
    };

    int type;                           // 0x00
    LineTerrainResult lineTerrainResult;// 0x04
    Geometry* geom;                     // 0x0c
    cdc::Vector3 point;                 // 0x10
    cdc::Vector3 normal;                // 0x20

    LineProbeResult() : type(NoType), lineTerrainResult{nullptr, nullptr}, geom(nullptr) {}
};
static_assert(offsetof(LineProbeResult, geom) == 0x0c, "LineProbeResult::geom offset mismatch");
static_assert(offsetof(LineProbeResult, point) == 0x10, "LineProbeResult::point offset mismatch");
static_assert(offsetof(LineProbeResult, normal) == 0x20, "LineProbeResult::normal offset mismatch");
static_assert(sizeof(LineProbeResult) == 0x30, "LineProbeResult size mismatch");

// PDB: LineProbeContext (size: 0x40)
struct alignas(16) LineProbeContext {
    LineProbeResult result; // 0x00
    unsigned int flags;     // 0x30
    uint32_t pad034[3];     // 0x34..0x3f
};
static_assert(offsetof(LineProbeContext, flags) == 0x30, "LineProbeContext::flags offset mismatch");
static_assert(sizeof(LineProbeContext) == 0x40, "LineProbeContext size mismatch");

extern MultibodySystem* gMultibodySystem;          // 0x01116f50 (PDB: 0x0111a100)
extern cdc::Vector3 gLineProbeColor;               // 0x01116f60 (PDB: 0x0111a110)
extern MiniInstanceList gMiniInstanceList;
extern int gMiniInstanceIntroUniqueIDs[160];
extern int gMiniInstanceStreamIDs[160];

// 0x00552090 (PDB: 0x00554090)
float MULTIBODY_ComputeApproxImpulse(const Contact* contact);
// 0x005526c0 (PDB: 0x005546c0)
unsigned char GetHprimHitpoints(const GeometryClientData* gcd);
// 0x00552700 (PDB: 0x00554700)
void Contact2Damage(Contact* contact, int hitpoints, bool arg2);
// 0x00552e70 (PDB: 0x00554e70)
void MULTIBODY_PrintWarning(const char* fmt, ...);
// 0x00552ea0 (PDB: 0x00554ea0)
void UpdateWarning(void);
// 0x00552f00 (PDB: 0x00554f00)
void MULTIBODY_Destroy(void);
// 0x00552f30 (PDB: 0x00554f30)
void MULTIBODY_Throw(Body* body, float speed);
// 0x00553150 (PDB: 0x00555150)
bool ExplosionVsMeshCallback(Mesh* mesh, void* clientData);
// 0x00553170 (PDB: 0x00555170)
void MULTIBODY_ApplyExternalForces(
    unsigned int flags,
    BaseInstance* instance,
    Instance* targetInstance,
    const cdc::Vector3* v1,
    const cdc::Vector3* v2,
    const cdc::Vector3* v3,
    const cdc::Vector3* v4);
// 0x005531d0 (PDB: 0x005551d0)
void MULTIBODY_InitBodyProperties(Body* body, const RigidBodyProp* prop);
// 0x00555240 (PDB)
void MULTIBODY_SyncBodyProperties(Body* body, const RigidBodyProp* prop);
// 0x00553240 (PDB: 0x00555330)
Geometry* MULTIBODY_CreateGeometryFromHPrim(
    HPrim* prim,
    const cdc::Vector3* comOffset,
    const RigidBodyProp* prop,
    BaseInstance* instance);
// 0x00553440 (PDB: 0x00555530)
void MULTIBODY_AddGeometriesToBody(
    Body* body,
    const HModel* hmodel,
    const cdc::Vector3* comOffset,
    const RigidBodyProp* prop,
    BaseInstance* instance);
// 0x00553490 (PDB: 0x00555580)
void MULTIBODY_AddGeometriesToBody(
    Body* body,
    const HModel* hmodel,
    int segment,
    const cdc::Vector3* comOffset,
    const RigidBodyProp* prop,
    BaseInstance* instance);
// 0x005534f0 (PDB: 0x005555e0)
void MULTIBODY_RemoveBodyFromRigidBodySystem(Body* body);
// 0x00553550 (PDB: 0x00555640)
void MULTIBODY_RemoveInstanceFromRigidBodySystem(BaseInstance* instance);
// 0x005536b0 (PDB: 0x005557a0)
bool LineProbeCulling(Geometry* geom, void* clientData);
// 0x00553910 (PDB: 0x00555a00)
bool LineProbeVsMeshCallback(Mesh* mesh, void* clientData);
// 0x005539f0 (PDB: 0x00555ae0)
void MULTIBODY_UpdateInstanceMatrices(BaseInstance* instance, const cdc::Matrix* mat);
// 0x00553d90 (PDB: 0x00555e80)
float MULTIBODY_ComputeImpulse(const Contact* contact);
// 0x00554140 (PDB: 0x00556230)
void MULTIBODY_Init(void);
// 0x005546e0 (PDB: 0x005567d0)
void MULTIBODY_Step(float dt);
// 0x00554860 (PDB: 0x00556950)
void MULTIBODY_ExplosionToGeom(
    Instance* attacker,
    Geometry* geom,
    const cdc::Vector3* origin,
    float radius,
    float strength,
    float damage,
    unsigned int flags,
    unsigned int collideMask);
// 0x00554bd0 (PDB: 0x00556cc0)
void MULTIBODY_ExplosionToTarget(
    Instance* attacker,
    BaseInstance* target,
    const cdc::Vector3* origin,
    float radius,
    float strength,
    float damage,
    unsigned int flags,
    unsigned int collideMask);
// 0x00554ce0 (PDB: 0x00556dd0)
void MULTIBODY_Explosion(
    Instance* attacker,
    const cdc::Vector3* origin,
    float radius,
    float strength,
    float damage,
    unsigned int flags,
    unsigned int collideMask);
// 0x00554dd0 (PDB: 0x00556ec0)
void MULTIBODY_CalcMassPropertiesFromHPrim(const HPrim* prim, MassProperties* mp);
// 0x00554fc0 (PDB: 0x005570b0)
void MULTIBODY_CalcMassPropertiesFromHModel(const HModel* hmodel, MassProperties* mp);
// 0x00555000 (PDB: 0x005570f0)
void MULTIBODY_CalcMassPropertiesFromHModel(const HModel* hmodel, int segment, MassProperties* mp);
// 0x00555050 (PDB: 0x00557140)
void MULTIBODY_RemoveHPrimFromRigidBodySystem(BaseInstance* instance, HPrim* prim);
// 0x00555130 (PDB: 0x00557220)
void MULTIBODY_InitBodyPosition(Body* body, const MassProperties* mp, const BaseInstance* instance);
// 0x005551d0 (PDB: 0x005572c0)
void MULTIBODY_InitBodyPosition(Body* body, const MassProperties* mp, const BaseInstance* instance, int segment);
// 0x00555260 (PDB: 0x00557350)
void MULTIBODY_CreateAnimatedGeomsFromModel(BaseInstance* instance, int segment, const RigidBodyProp* prop);
// 0x005556a0 (PDB: 0x00557790)
bool MULTIBODY_CreateBodyFromModel(BaseInstance* instance, int modelIndex, const RigidBodyProp* prop, cdc::Matrix* initialMat);
// 0x00555990 (PDB: 0x00557a80)
Body* MULTIBODY_CreateBodyFromBone(BaseInstance* instance, int modelIndex, int boneIndex, const RigidBodyProp* prop, cdc::Matrix* initialMat);
// 0x00555c10 (PDB: 0x00557d00)
void MULTIBODY_UpdateInstanceFromBody(BaseInstance* instance, const Body* body);
// 0x00555d30 (PDB: 0x00557e20)
void MULTIBODY_UpdateBodyFromInstance(Body* body, const BaseInstance* instance);
// 0x00555dd0 (PDB: 0x00557ec0)
bool MULTIBODY_LineProbe(
    unsigned int flags,
    const cdc::Vector3* start,
    const cdc::Vector3* end,
    LineProbeResult* result,
    BaseInstance* ignoreInstance);
// 0x00556060 (PDB: 0x00558150)
void MULTIBODY_LegacyLineProbe(unsigned int flags, PCollideInfo* info, BaseInstance* player);
// 0x00556530 (PDB: 0x00558620)
void MULTIBODY_UpdateInstanceMatricesFromBody(BaseInstance* instance);
// 0x00556610 (PDB: 0x00558700)
void MULTIBODY_UpdateInstancesFromBodies(void);
// 0x00556780 (PDB: 0x00558870)
void MULTIBODY_UpdateMiniInstancesFromBodies(void);

#endif // GAME_PHYSICS_MULTIBODYCLIENT_H
