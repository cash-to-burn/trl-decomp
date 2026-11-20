#ifndef GAME_FORWARDDYNAMICS_H
#define GAME_FORWARDDYNAMICS_H

#include "cdc/cdcSys/Array.h"
#include "cdc/runtime/cdcMath/Math.h"
#include "game/g2/quatg2.h"
#include "game/instance.h"
#include <cstddef>
#include <cstdint>

struct Segment;

// PDB: FDDistanceRule (TI: 0x6f10, size: 0x10)
struct FDDistanceRule {
    /* 0x00 */ uint16_t point[2];
    /* 0x04 */ uint16_t flags[2];
    /* 0x08 */ float minDist; // Stored squared in DTP data
    /* 0x0c */ float maxDist; // Stored squared in DTP data
};
static_assert(sizeof(FDDistanceRule) == 0x10, "FDDistanceRule size mismatch");

// PDB: FDCapsuleRule (TI: 0x6dce, size: 0x0c)
struct FDCapsuleRule {
    /* 0x00 */ uint16_t point[2];
    /* 0x04 */ uint16_t flags[2];
    /* 0x08 */ float radius;
};
static_assert(sizeof(FDCapsuleRule) == 0x0c, "FDCapsuleRule size mismatch");

// PDB: FDPlaneRule (TI: 0x6eca, size: 0x08)
struct FDPlaneRule {
    /* 0x00 */ uint16_t point[1];
    /* 0x02 */ uint16_t flags[1];
    /* 0x04 */ int16_t planeSegment[2];
};
static_assert(sizeof(FDPlaneRule) == 0x08, "FDPlaneRule size mismatch");

// PDB: FDHandednessRule (TI: 0x7004, size: 0x08)
struct FDHandednessRule {
    /* 0x00 */ uint16_t movePt;
    /* 0x02 */ uint16_t point[3];
};
static_assert(sizeof(FDHandednessRule) == 0x08, "FDHandednessRule size mismatch");

// PDB: FDCollideRule (TI: 0x6de6, size: 0x08)
struct FDCollideRule {
    /* 0x00 */ uint32_t point;
    /* 0x04 */ float radius;
};
static_assert(sizeof(FDCollideRule) == 0x08, "FDCollideRule size mismatch");

// PDB: FDSphereCollideRule (TI: 0x700e, size: 0x08)
struct FDSphereCollideRule {
    /* 0x00 */ uint32_t point;
    /* 0x04 */ float radius;
};
static_assert(sizeof(FDSphereCollideRule) == 0x08, "FDSphereCollideRule size mismatch");

// PDB: FDSideCollideRule (TI: 0x6e86, size: 0x04)
struct FDSideCollideRule {
    /* 0x00 */ uint16_t point[2];
};
static_assert(sizeof(FDSideCollideRule) == 0x04, "FDSideCollideRule size mismatch");

// PDB: FDPointMoveRule (TI: 0x7023, size: 0x04)
struct FDPointMoveRule {
    /* 0x00 */ uint16_t point;
    /* 0x02 */ uint16_t count;
};
static_assert(sizeof(FDPointMoveRule) == 0x04, "FDPointMoveRule size mismatch");

// PDB: Sphere (TI: 0xbafc, size: 0x20)
struct alignas(16) Sphere {
    /* 0x00 */ cdc::Vector3 position;
    /* 0x10 */ float radius;
    /* 0x14 */ float radiusSquared;
    /* 0x18 */ uint8_t pad18[8];
};
static_assert(sizeof(Sphere) == 0x20, "Sphere size mismatch");
static_assert(offsetof(Sphere, radius) == 0x10, "Sphere::radius offset mismatch");
static_assert(offsetof(Sphere, radiusSquared) == 0x14, "Sphere::radiusSquared offset mismatch");

// PDB: SCollideInfo (TI: 0xbfcb, size: 0x1c)
struct SCollideInfo {
    /* 0x00 */ Sphere* sphere;
    /* 0x04 */ cdc::Vector3* oldPos;
    /* 0x08 */ void* collideFunc;
    /* 0x0c */ int id;
    /* 0x10 */ int segment;
    /* 0x14 */ Instance* instance;
    /* 0x18 */ void* prim;
};
static_assert(sizeof(SCollideInfo) == 0x1c, "SCollideInfo size mismatch");

// PDB: ForwardDynamics (TI: 0x6dfb, size: 0xa0)
struct alignas(16) ForwardDynamics {
    /* 0x00 */ uint32_t numPoints;
    /* 0x04 */ uint32_t numDistRules;
    /* 0x08 */ uint32_t numCapsuleRules;
    /* 0x0c */ uint32_t numPlaneRules;
    /* 0x10 */ uint32_t numHandRules;
    /* 0x14 */ uint32_t numCollideRules;
    /* 0x18 */ uint32_t numSphereCollideRules;
    /* 0x1c */ uint32_t numSideCollideRules;
    /* 0x20 */ uint32_t numPointMoveRules;
    /* 0x24 */ uint32_t numPasses;
    /* 0x28 */ FDDistanceRule* distRules;
    /* 0x2c */ FDCapsuleRule* capsuleRules;
    /* 0x30 */ FDPlaneRule* planeRules;
    /* 0x34 */ FDHandednessRule* handRules;
    /* 0x38 */ FDCollideRule* collideRules;
    /* 0x3c */ FDSphereCollideRule* sphereCollideRules;
    /* 0x40 */ FDSideCollideRule* sideCollideRules;
    /* 0x44 */ FDPointMoveRule* pointMoveRules;
    /* 0x48 */ uint8_t pad48[8];
    /* 0x50 */ cdc::Vector3 additionalAccel;
    /* 0x60 */ cdc::Vector3 lastAdditionalAccel;
    /* 0x70 */ float dragFactor;
    /* 0x74 */ float frictionFactor;
    /* 0x78 */ cdc::Vector3* ptList;
    /* 0x7c */ uint32_t* colUpdateFlagsBuffer;
    /* 0x80 */ float lastTimeMult;
    /* 0x84 */ uint32_t numCollisions;
    /* 0x88 */ cdc::Vector3* points;
    /* 0x8c */ cdc::Vector3* lastPoints;
    /* 0x90 */ uint32_t* colUpdateFlags;
    /* 0x94 */ uint32_t* lastColUpdateFlags;
    /* 0x98 */ cdc::Vector3* colPoints;
    /* 0x9c */ cdc::Vector3* colNormals;
};
static_assert(sizeof(ForwardDynamics) == 0xa0, "ForwardDynamics size mismatch");
static_assert(offsetof(ForwardDynamics, additionalAccel) == 0x50, "ForwardDynamics::additionalAccel offset mismatch");
static_assert(offsetof(ForwardDynamics, ptList) == 0x78, "ForwardDynamics::ptList offset mismatch");
static_assert(offsetof(ForwardDynamics, points) == 0x88, "ForwardDynamics::points offset mismatch");
static_assert(offsetof(ForwardDynamics, colNormals) == 0x9c, "ForwardDynamics::colNormals offset mismatch");

// PDB: ClothPoint (TI: 0x6f68, size: 0x14)
struct ClothPoint {
    /* 0x00 */ uint16_t segment;
    /* 0x02 */ uint16_t flags;
    /* 0x04 */ uint16_t jointOrder;
    /* 0x06 */ uint16_t upTo;
    /* 0x08 */ float x;
    /* 0x0c */ float y;
    /* 0x10 */ float z;
};
static_assert(sizeof(ClothPoint) == 0x14, "ClothPoint size mismatch");

// PDB: ClothJointMap (TI: 0x6ec6, size: 0x28)
struct ClothJointMap {
    /* 0x00 */ uint16_t segment;
    /* 0x02 */ uint16_t flags;
    /* 0x04 */ uint8_t axis;
    /* 0x05 */ uint8_t jointOrder;
    /* 0x06 */ uint16_t center;
    /* 0x08 */ uint16_t points[4];
    /* 0x10 */ float xMin;
    /* 0x14 */ float xMax;
    /* 0x18 */ float yMin;
    /* 0x1c */ float yMax;
    /* 0x20 */ float zMin;
    /* 0x24 */ float zMax;
};
static_assert(sizeof(ClothJointMap) == 0x28, "ClothJointMap size mismatch");

// PDB: ClothSetup (TI: 0x7025, size: 0x4c)
struct ClothSetup {
    /* 0x00 */ float gravity;
    /* 0x04 */ float drag;
    /* 0x08 */ float windResponse;
    /* 0x0c */ uint16_t flags;
    /* 0x0e */ uint16_t positionPoint;
    /* 0x10 */ uint16_t numPoints;
    /* 0x12 */ uint16_t numMaps;
    /* 0x14 */ uint16_t numDistRules;
    /* 0x16 */ uint16_t numCapsuleRules;
    /* 0x18 */ uint16_t numPlaneRules;
    /* 0x1a */ uint16_t numHandRules;
    /* 0x1c */ uint16_t numCollides;
    /* 0x1e */ uint16_t numSphereCollides;
    /* 0x20 */ uint16_t numSideCollides;
    /* 0x22 */ uint16_t numPointMoveRules;
    /* 0x24 */ ClothPoint* points;
    /* 0x28 */ ClothJointMap* maps;
    /* 0x2c */ FDDistanceRule* distRules;
    /* 0x30 */ FDCapsuleRule* capsuleRules;
    /* 0x34 */ FDPlaneRule* planeRules;
    /* 0x38 */ FDHandednessRule* handRules;
    /* 0x3c */ FDCollideRule* collideRules;
    /* 0x40 */ FDSphereCollideRule* sphereCollideRules;
    /* 0x44 */ FDSideCollideRule* sideCollideRules;
    /* 0x48 */ FDPointMoveRule* pointMoveRules;
};
static_assert(sizeof(ClothSetup) == 0x4c, "ClothSetup size mismatch");

// PDB: Cloth (TI: 0x6fe8, size: 0xf0)
struct alignas(16) Cloth {
    /* 0x00 */ Instance* instance;
    /* 0x04 */ uint16_t flags;
    /* 0x06 */ uint16_t dataFlags;
    /* 0x08 */ uint32_t time;
    /* 0x0c */ float timeMult;
    /* 0x10 */ uint32_t stableTime;
    /* 0x14 */ float impulseMin;
    /* 0x18 */ float impulseMax;
    /* 0x1c */ uint32_t numImpulses;
    /* 0x20 */ uint32_t impulseTimer;
    /* 0x24 */ uint32_t impulseTimeBetween;
    /* 0x28 */ uint8_t pad28[8];
    /* 0x30 */ ForwardDynamics fd;
    /* 0xd0 */ uint32_t numPoints;
    /* 0xd4 */ uint32_t numJointMaps;
    /* 0xd8 */ uint32_t positionPoint;
    /* 0xdc */ ClothPoint* points;
    /* 0xe0 */ ClothJointMap* jointMaps;
    /* 0xe4 */ float windResponse;
    /* 0xe8 */ uint8_t padE8[8];
};
static_assert(sizeof(Cloth) == 0xf0, "Cloth size mismatch");
static_assert(offsetof(Cloth, fd) == 0x30, "Cloth::fd offset mismatch");
static_assert(offsetof(Cloth, numPoints) == 0xd0, "Cloth::numPoints offset mismatch");
static_assert(offsetof(Cloth, windResponse) == 0xe4, "Cloth::windResponse offset mismatch");

// PDB: ClothMarkerPlaneData (TI: 0xbfcf, size: 0x20)
struct alignas(16) ClothMarkerPlaneData {
    /* 0x00 */ cdc::Vector3 normal;
    /* 0x10 */ cdc::Vector3 position;
};
static_assert(sizeof(ClothMarkerPlaneData) == 0x20, "ClothMarkerPlaneData size mismatch");
static_assert(sizeof(cdc::Pair<int, ClothMarkerPlaneData>) == 0x30, "Pair<int, ClothMarkerPlaneData> size mismatch");

// Globals
extern cdc::ArrayMap<int, ClothMarkerPlaneData> gClothMarkerCache; // 0x0107f5e4 (PDB: 0x01082320)
extern int gLoadingCloth;                                          // 0x010c0994 (PDB: 0x010c36c8)

// Forward Dynamics Core API
// 0x00432580 (PDB: 0x004338c0)
int CLOTH_ForwardDynamicsAllocatePoints(ForwardDynamics* fd);
// 0x00432660 (PDB: 0x004339a0)
void CLOTH_ForwardDynamicsDeallocatePoints(ForwardDynamics* fd);
// 0x004326c0 (PDB: 0x00433a00)
void CLOTH_SetUpForwardDynamics(
    ForwardDynamics* fd,
    unsigned int numPoints,
    unsigned int numDistRules,
    unsigned int numCapsuleRules,
    unsigned int numPlaneRules,
    unsigned int numHandRules,
    unsigned int numCollideRules,
    unsigned int numSphereCollideRules,
    unsigned int numSideCollideRules,
    unsigned int numPointMoveRules,
    FDDistanceRule* distRules,
    FDCapsuleRule* capsuleRules,
    FDPlaneRule* planeRules,
    FDHandednessRule* handRules,
    FDCollideRule* collideRules,
    FDSphereCollideRule* sphereCollideRules,
    FDSideCollideRule* sideCollideRules,
    FDPointMoveRule* pointMoveRules,
    unsigned int numPasses,
    cdc::Vector3* additionalAccel,
    float drag);
// 0x004327d0 (PDB: 0x00433b10)
unsigned int CLOTH_ForwardDynamicsExecuteHandednessRules(
    cdc::Vector3* points,
    cdc::Vector3* lastPoints,
    FDHandednessRule* rules,
    int numRules);
// 0x00432930 (PDB: 0x00433c70)
void CLOTH_ForwardDynamicsExecuteCapsuleRules(ForwardDynamics* fd);
// 0x00432be0 (PDB: 0x00433f20)
void CLOTH_ForwardDynamicsHandleSphereCollision(
    ForwardDynamics* fd,
    SCollideInfo* scollideInfo,
    int ptIndex,
    float radius);
// 0x004332b0 (PDB: 0x004345f0)
void CLOTH_ForwardDynamicsExecuteDistanceRules(
    cdc::Vector3* points,
    cdc::Vector3* colNormals,
    unsigned int* colUpdateFlags,
    FDDistanceRule* rules,
    int numRules);
// 0x004334f0 (PDB: 0x00434830)
void CLOTH_ForwardDynamicsMovePoints(ForwardDynamics* fd, float timeMult);
// 0x004336d0 (PDB: 0x00434a10)
void CLOTH_ForwardDynamicsHandleCollisions(Instance* instance, ForwardDynamics* fd);
// 0x00433890 (PDB: 0x00434bd0)
void CLOTH_RelocateForwardDynamics(ForwardDynamics* fd, const cdc::Vector3& offset);
// 0x00434d10 (PDB: 0x00436050)
void CLOTH_ForwardDynamicsExecutePlaneRules(ForwardDynamics* fd, Cloth* cloth);
// 0x004351f0 (PDB: 0x00436530)
void CLOTH_ForwardDynamicsConstrainPoints(ForwardDynamics* fd, Cloth* cloth);

// Cloth Lifecycle & Simulation API
// 0x00432cd0 (PDB: 0x00434010)
unsigned int CLOTH_SetupCloth(
    Instance* instance,
    ClothSetup* setup,
    unsigned int numPasses,
    Cloth* cloth);
// 0x00432e10 (PDB: 0x00434150)
void CLOTH_CleanUpCloth(Cloth* cloth);
// 0x00432e30 (PDB: 0x00434170)
void CLOTH_ClothGetEulerAnglesFromMatrix(
    cdc::Matrix* matrix,
    unsigned int jointOrder,
    _G2EulerAngles_Type* euler);
// 0x00432ef0 (PDB: 0x00434230)
void CLOTH_ClothApplyMatrixFromEulerAngles(
    _G2EulerAngles_Type* euler,
    unsigned int jointOrder,
    int upTo,
    cdc::Matrix* matrix);
// 0x00433040 (PDB: 0x00434380)
void CLOTH_ClothAddImpulses(Cloth* cloth);
// 0x00433150 (PDB: 0x00434490)
void CLOTH_ClothAddWind(Cloth* cloth, float timeMult);
// 0x004338f0 (PDB: 0x00434c30)
void CLOTH_SegmentPivot(Segment* segmentList, int segmentIndex, cdc::Vector3* outPivot);
// 0x00433960 (PDB: 0x00434ca0)
void CLOTH_ConvertMatrixToInterpState(Instance* instance);
// 0x00433bb0 (PDB: 0x00434ef0)
void CLOTH_TurnOffCloth(Cloth* cloth, unsigned int convertToInterp);
// 0x00433bf0 (PDB: 0x00434f30)
void CLOTH_RelocateAllCloth(Instance* instance, const cdc::Vector3& offset);
// 0x00433c50 (PDB: 0x00434f90)
void CLOTH_ReorientAllCloth(
    Instance* instance,
    const cdc::Euler& oldRot,
    const cdc::Euler& newRot);
// 0x00434100 (PDB: 0x00435440)
void CLOTH_ClothApplyTransformInOrderUpTo(
    cdc::Matrix* matrix,
    unsigned int jointOrder,
    unsigned int upTo,
    cdc::Vector3* vec);
// 0x004341b0 (PDB: 0x004354f0)
unsigned int CLOTH_ClothSetPoints(Cloth* cloth, unsigned int setAll);
// 0x004342c0 (PDB: 0x00435600)
unsigned int CLOTH_InitClothState(Cloth* cloth);
// 0x004342e0 (PDB: 0x00435620)
void CLOTH_TurnOnCloth(Cloth* cloth);
// 0x004343e0 (PDB: 0x00435720)
void CLOTH_ClothConstrainMatrix(
    ClothJointMap* map,
    cdc::Matrix* parentMatrix,
    cdc::Matrix* outMatrix);
// 0x004345b0 (PDB: 0x004358f0)
void CLOTH_ClothJointMapToMatrix(
    ClothJointMap* map,
    cdc::Vector3* points,
    cdc::Matrix* parentMatrix,
    cdc::Matrix* outMatrix);
// 0x00434990 (PDB: 0x00435cd0)
int CLOTH_ClothSetMatrix(
    Cloth* cloth,
    int segmentIndex,
    cdc::Matrix* parentMatrix,
    cdc::Matrix* outMatrix);
// 0x00434c00 (PDB: 0x00435f40)
void CLOTH_ClothUpdateSegment(Cloth* cloth, int segmentIndex);
// 0x004352b0 (PDB: 0x004365f0)
int CLOTH_ClothUpdateState(Cloth* cloth);
// 0x00435360 (PDB: 0x004366a0)
void CLOTH_RelaxAllCloth(Instance* instance, int numSteps);
// 0x00435400 (PDB: 0x00436740)
void CLOTH_ClothUpdateAllSegments(Cloth* cloth);
// 0x00435730 (PDB: 0x00436a70)
void CLOTH_UpdateAllCloth(Instance* instance);

#endif // GAME_FORWARDDYNAMICS_H
