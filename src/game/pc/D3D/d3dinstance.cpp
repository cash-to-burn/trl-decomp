#include "game/pc/D3D/d3dinstance.h"

#include "game/pc/D3D/isse.h"
#include "game/pc/transform.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {

// Retail Model layout fields accessed by d3dinstance.obj
struct ModelInternal {
    uint32_t pad00;               // +0x00
    int32_t numSegments;          // +0x04
    int32_t numVirtualSegments;   // +0x08
    D3DModelSegment* segmentList; // +0x0c
    cdc::Vector3 scale;           // +0x10..+0x1f
    uint32_t numVertices;         // +0x20
    D3DModelVertex16* vertexList; // +0x24
    uint8_t pad28[0x30];          // +0x28..+0x57
    D3DModelStripInfo* stripList; // +0x58
    const uint32_t* envVertList;  // +0x5c (count followed by int16_t indices[])
    const uint32_t* reflVertList; // +0x60 (count followed by int16_t indices[])
    const uint32_t* vertexColors; // +0x64
};
static_assert(offsetof(ModelInternal, numSegments) == 0x04, "ModelInternal::numSegments offset mismatch");
static_assert(offsetof(ModelInternal, segmentList) == 0x0c, "ModelInternal::segmentList offset mismatch");
static_assert(offsetof(ModelInternal, scale) == 0x10, "ModelInternal::scale offset mismatch");
static_assert(offsetof(ModelInternal, numVertices) == 0x20, "ModelInternal::numVertices offset mismatch");
static_assert(offsetof(ModelInternal, stripList) == 0x58, "ModelInternal::stripList offset mismatch");
static_assert(offsetof(ModelInternal, vertexColors) == 0x64, "ModelInternal::vertexColors offset mismatch");

// Retail Object layout fields accessed by d3dinstance.obj
struct ObjectInternal {
    uint32_t oflags;        // +0x00
    uint8_t pad04[0x1c];
    Model** modelList;      // +0x20
    uint8_t pad24[0x53];
    int8_t lightSeg;        // +0x77
};
static_assert(offsetof(ObjectInternal, modelList) == 0x20, "ObjectInternal::modelList offset mismatch");
static_assert(offsetof(ObjectInternal, lightSeg) == 0x77, "ObjectInternal::lightSeg offset mismatch");

// Retail Instance layout fields accessed by d3dinstance.obj
struct InstanceInternal {
    uint8_t pad00[0x08];
    Instance* next;          // +0x08
    uint8_t pad0C[0x44];
    cdc::Vector3 scale;      // +0x50..+0x5f
    uint8_t pad60[0x08];
    float waterZ;            // +0x68
    uint32_t pad6C;          // +0x6c
    cdc::Vector3 offset70;   // +0x70..+0x7f
    cdc::Matrix* matrix;     // +0x80
    uint8_t pad84[0x0d];
    int8_t rootSeg;          // +0x91
    uint8_t pad92[0x02];
    ObjectInternal* object;  // +0x94
    uint8_t pad98[0x10];
    uint32_t flags2;         // +0xa8
    uint8_t padAC[0x04];
    int8_t currentModel;     // +0xb0
    uint8_t padB1;           // +0xb1
    int16_t lightGroup;      // +0xb2
    uint32_t padB4;          // +0xb4
    InstanceInternal* parent;// +0xb8
    uint8_t padBC[0x0c];
    uint8_t* fadeColors;     // +0xc8
    uint32_t padCC;          // +0xcc
    uint8_t fadeMode;        // +0xd0
    int8_t extraFadeMode;    // +0xd1
    uint8_t useParentWaterZ; // +0xd2
    uint8_t tintR;           // +0xd3
    uint8_t tintG;           // +0xd4
    uint8_t tintB;           // +0xd5
    uint8_t padD6[0x02];
    float drawGroupFade;     // +0xd8
    uint32_t hideMask0;      // +0xdc
    uint32_t hideMask1;      // +0xe0
    uint32_t useOffset70;    // +0xe4
    uint8_t padE8[0x14];
    void* sceneEntity;       // +0xfc
};
static_assert(offsetof(InstanceInternal, scale) == 0x50, "InstanceInternal::scale offset mismatch");
static_assert(offsetof(InstanceInternal, waterZ) == 0x68, "InstanceInternal::waterZ offset mismatch");
static_assert(offsetof(InstanceInternal, matrix) == 0x80, "InstanceInternal::matrix offset mismatch");
static_assert(offsetof(InstanceInternal, object) == 0x94, "InstanceInternal::object offset mismatch");
static_assert(offsetof(InstanceInternal, flags2) == 0xa8, "InstanceInternal::flags2 offset mismatch");
static_assert(offsetof(InstanceInternal, currentModel) == 0xb0, "InstanceInternal::currentModel offset mismatch");
static_assert(offsetof(InstanceInternal, parent) == 0xb8, "InstanceInternal::parent offset mismatch");
static_assert(offsetof(InstanceInternal, fadeColors) == 0xc8, "InstanceInternal::fadeColors offset mismatch");
static_assert(offsetof(InstanceInternal, fadeMode) == 0xd0, "InstanceInternal::fadeMode offset mismatch");
static_assert(offsetof(InstanceInternal, tintR) == 0xd3, "InstanceInternal::tintR offset mismatch");
static_assert(offsetof(InstanceInternal, drawGroupFade) == 0xd8, "InstanceInternal::drawGroupFade offset mismatch");
static_assert(offsetof(InstanceInternal, sceneEntity) == 0xfc, "InstanceInternal::sceneEntity offset mismatch");

// Retail ObjectTracker entry (94 entries * 0x24 = 0xd38 B at 0x01158520)
struct ObjectTrackerEntry {
    Object* object;     // +0x00
    uint16_t pad04;     // +0x04
    uint16_t status;    // +0x06 (2 = loaded)
    uint8_t pad08[0x1c];// +0x08..+0x23
};
static_assert(sizeof(ObjectTrackerEntry) == 0x24, "ObjectTrackerEntry size mismatch");

static constexpr int kObjectTrackerCount = 94;
static constexpr float kInv127 = 0.007874015718698502f;   // retail 0x00efda18 / 0x00efda20
static constexpr float kPredatorScale = 0.9696969985961914f; // retail 0x00efda34
static constexpr float kPredatorInvX = 0.001953125f;      // retail 0x00efd574 (1/512)
static constexpr float kPredatorInvY = 0.0022321429569274187f; // retail 0x00efd570 (1/448)

static inline cdc::Matrix MulMatrix4(const cdc::Matrix& a, const cdc::Matrix& b)
{
    cdc::Matrix out;
    const float* ma = &a.col0.x;
    const float* mb = &b.col0.x;
    float* mo = &out.col0.x;
    for (int col = 0; col < 4; ++col) {
        const float bx = mb[col * 4 + 0];
        const float by = mb[col * 4 + 1];
        const float bz = mb[col * 4 + 2];
        const float bw = mb[col * 4 + 3];
        mo[col * 4 + 0] = ma[0] * bx + ma[4] * by + ma[8]  * bz + ma[12] * bw;
        mo[col * 4 + 1] = ma[1] * bx + ma[5] * by + ma[9]  * bz + ma[13] * bw;
        mo[col * 4 + 2] = ma[2] * bx + ma[6] * by + ma[10] * bz + ma[14] * bw;
        mo[col * 4 + 3] = ma[3] * bx + ma[7] * by + ma[11] * bz + ma[15] * bw;
    }
    return out;
}

static inline cdc::Vector3 MakeVec3(float x, float y, float z, float w = 0.0f)
{
    cdc::Vector3 out;
    out.x = x;
    out.y = y;
    out.z = z;
    out.w = w;
    return out;
}

static inline cdc::Vector3 Mul3x3Vec(const cdc::Matrix& m, const cdc::Vector& v)
{
    cdc::Vector3 out;
    out.x = m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z;
    out.y = m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z;
    out.z = m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z;
    out.w = 0.0f;
    return out;
}

static inline cdc::Vector3 Mul3x4Vec(const cdc::Matrix& m, const cdc::Vector& v)
{
    cdc::Vector3 out;
    out.x = m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z + m.col3.x;
    out.y = m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z + m.col3.y;
    out.z = m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z + m.col3.z;
    out.w = 0.0f;
    return out;
}

static inline int ClampByte(int v)
{
    if (v < 0) {
        return 0;
    }
    if (v > 255) {
        return 255;
    }
    return v;
}

static inline void StorePackedUV(BONEVERTEX& dst, uint32_t packedUV)
{
    const uint32_t uBits = packedUV << 16;
    const uint32_t vBits = packedUV & 0xffff0000u;
    std::memcpy(&dst.u, &uBits, sizeof(float));
    std::memcpy(&dst.v, &vBits, sizeof(float));
}

static inline void ScaleSHMatrix(cdc::Vector* regList, const cdc::Vector3& s)
{
    // Multiply columns 0..2 of the 3 4x4 SH matrices by (s.x, s.y, s.z)
    for (int m = 0; m < 3; ++m) {
        cdc::Matrix* mat = reinterpret_cast<cdc::Matrix*>(&regList[m * 4]);
        TRANS_ScaleMatrixf(mat, &s);
    }
    // Scale col3 of each SH matrix by s.x, s.y, s.z respectively
    regList[3].x  *= s.x; regList[3].y  *= s.x; regList[3].z  *= s.x;
    regList[7].x  *= s.y; regList[7].y  *= s.y; regList[7].z  *= s.y;
    regList[11].x *= s.z; regList[11].y *= s.z; regList[11].z *= s.z;
}

#ifdef TRL_USE_RETAIL_GLOBALS
static inline float g_projectionDistance() { return *reinterpret_cast<const float*>(0x00f11c4cu); }
static inline void*& g_scratchAlloc() { return *reinterpret_cast<void**>(0x00f406b0u); }
static inline cdc::Matrix*& g_scratchMat0() { return *reinterpret_cast<cdc::Matrix**>(0x00f406b4u); }
static inline cdc::Matrix*& g_scratchMat1() { return *reinterpret_cast<cdc::Matrix**>(0x00f406b8u); }
static inline const cdc::Vector* g_fullBrightRegList() { return reinterpret_cast<const cdc::Vector*>(0x00f406c0u); }
static inline cdc::Matrix* g_boneScaledMats() { return reinterpret_cast<cdc::Matrix*>(0x00f40790u); }
static inline cdc::Matrix* g_boneViewMats() { return reinterpret_cast<cdc::Matrix*>(0x00f44790u); }
static inline cdc::Vector* g_instRegList() { return reinterpret_cast<cdc::Vector*>(0x00f48790u); }
static inline cdc::Vector* g_drawInstRegList() { return reinterpret_cast<cdc::Vector*>(0x00f48870u); }
static inline cdc::Vector* g_drawInstAmbient() { return reinterpret_cast<cdc::Vector*>(0x00f48930u); }
static inline int32_t g_hasSSE() { return *reinterpret_cast<const int32_t*>(0x010023a4u); }
static inline int32_t g_isNextGen() { return *reinterpret_cast<const int32_t*>(0x01002428u); }
static inline float g_predatorScaleX() { return *reinterpret_cast<const float*>(0x0100242cu); }
static inline float g_predatorScaleY() { return *reinterpret_cast<const float*>(0x01002430u); }
static inline int32_t g_disableTextures() { return *reinterpret_cast<const int32_t*>(0x01075b10u); }
static inline int32_t g_forceFlag800() { return *reinterpret_cast<const int32_t*>(0x01075b14u); }
static inline uint32_t& g_waterReflectionUsed() { return *reinterpret_cast<uint32_t*>(0x010c091cu); }
static inline InstanceInternal* g_instanceListHead() { return *reinterpret_cast<InstanceInternal**>(0x010c59e4u); }
static inline InstanceInternal* g_playerInstance() { return *reinterpret_cast<InstanceInternal**>(0x010e52bcu); }
static inline InstanceInternal* g_extraInstanceListHead() { return *reinterpret_cast<InstanceInternal**>(0x010e5bc8u); }
static inline const cdc::Matrix& g_cameraWCTransform() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc6c0u); }
static inline const cdc::Matrix& g_cameraUITransform() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc700u); }
static inline int16_t g_cameraMode() { return *reinterpret_cast<const int16_t*>(0x010fc8b4u); }
static inline uint8_t g_cameraFlags() { return *reinterpret_cast<const uint8_t*>(0x010fd708u); }
static inline const uint8_t* g_playerStruct() { return *reinterpret_cast<const uint8_t* const*>(0x0111707cu); }
static inline ObjectTrackerEntry* g_objectTracker() { return reinterpret_cast<ObjectTrackerEntry*>(0x01158520u); }
static inline uint8_t* g_deviceManager() { return *reinterpret_cast<uint8_t**>(0x01392d58u); }

static inline void Call_cdcRenderLayer_PrepareObject(Object* obj)
{
    reinterpret_cast<void (*)(Object*)>(0x00419010u)(obj);
}
static inline void Call_cdcRenderLayer_ReleaseObject(Object* obj)
{
    reinterpret_cast<void (*)(Object*)>(0x00419060u)(obj);
}
static inline void Call_KillSCI(void* entity)
{
    void** vtbl = *reinterpret_cast<void***>(entity);
    void* drawable = reinterpret_cast<void* (__thiscall*)(void*)>(vtbl[3])(entity);
    reinterpret_cast<void (__thiscall*)(void*)>(0x005c0c00u)(drawable);
}
static inline void* Call_OperatorNew(uint32_t size)
{
    return reinterpret_cast<void* (*)(uint32_t)>(0x0040eea0u)(size);
}
static inline void Call_OperatorDelete(void* ptr)
{
    reinterpret_cast<void (*)(void*)>(0x005d9b70u)(ptr);
}
static inline void Call_D3D_GetVB(BONEVERTEX** outVerts, int* outBase, uint32_t count)
{
    reinterpret_cast<void (*)(BONEVERTEX**, int*, uint32_t)>(0x00413ef0u)(outVerts, outBase, count);
}
static inline void* Call_D3D_GetIndicesPtr(uint32_t tpageId, int32_t count, uint16_t** outPtr, uint32_t flags, uint32_t isReflect)
{
    return reinterpret_cast<void* (*)(uint32_t, int32_t, uint16_t**, uint32_t, uint32_t)>(0x004147d0u)(
        tpageId, count, outPtr, flags, isReflect);
}
static inline void Call_D3D_SetIndicesPtr(void* handle, uint16_t* endPtr, float sortZ, float zBias)
{
    reinterpret_cast<void (*)(void*, uint16_t*, float, float)>(0x00413eb0u)(handle, endPtr, sortZ, zBias);
}
static inline bool Call_D3D_TPageIDZSorted(uint32_t tpageId)
{
    return reinterpret_cast<bool (*)(uint32_t)>(0x00413dc0u)(tpageId);
}
static inline int Call_GetMarkerMatrix(Instance* inst, int markerId, cdc::Matrix* outMat, int flags)
{
    return reinterpret_cast<int (*)(Instance*, int, cdc::Matrix*, int)>(0x00425720u)(inst, markerId, outMat, flags);
}
static inline void Call_LIGHT_IrradianceLightSetup(
    const cdc::Vector3* pos, cdc::Vector* regList, cdc::Vector* ambient, int isPlayer, int lightMode, int lightGroup)
{
    reinterpret_cast<void (*)(const cdc::Vector3*, cdc::Vector*, cdc::Vector*, int, int, int)>(0x0045aab0u)(
        pos, regList, ambient, isPlayer, lightMode, lightGroup);
}
#else
static float s_projectionDistance = 512.0f;
static void* s_scratchAlloc = nullptr;
static cdc::Matrix* s_scratchMat0 = nullptr;
static cdc::Matrix* s_scratchMat1 = nullptr;
static cdc::Vector s_fullBrightRegList[13] = {};
static cdc::Matrix s_boneScaledMats[256] = {};
static cdc::Matrix s_boneViewMats[256] = {};
static cdc::Vector s_instRegList[13] = {};
static cdc::Vector s_drawInstRegList[13] = {};
static cdc::Vector s_drawInstAmbient = {};
static int32_t s_hasSSE = 0;
static int32_t s_isNextGen = 0;
static float s_predatorScaleX = 1.0f;
static float s_predatorScaleY = 1.0f;
static int32_t s_disableTextures = 0;
static int32_t s_forceFlag800 = 0;
static uint32_t s_waterReflectionUsed = 0;
static InstanceInternal* s_instanceListHead = nullptr;
static InstanceInternal* s_playerInstance = nullptr;
static InstanceInternal* s_extraInstanceListHead = nullptr;
static cdc::Matrix s_cameraWCTransform = {};
static cdc::Matrix s_cameraUITransform = {};
static int16_t s_cameraMode = 0;
static uint8_t s_cameraFlags = 0;
static uint8_t* s_playerStruct = nullptr;
static ObjectTrackerEntry s_objectTracker[kObjectTrackerCount] = {};
static uint8_t s_dummyDeviceManager[0x220] = {};

static inline float g_projectionDistance() { return s_projectionDistance; }
static inline void*& g_scratchAlloc() { return s_scratchAlloc; }
static inline cdc::Matrix*& g_scratchMat0() { return s_scratchMat0; }
static inline cdc::Matrix*& g_scratchMat1() { return s_scratchMat1; }
static inline const cdc::Vector* g_fullBrightRegList() { return s_fullBrightRegList; }
static inline cdc::Matrix* g_boneScaledMats() { return s_boneScaledMats; }
static inline cdc::Matrix* g_boneViewMats() { return s_boneViewMats; }
static inline cdc::Vector* g_instRegList() { return s_instRegList; }
static inline cdc::Vector* g_drawInstRegList() { return s_drawInstRegList; }
static inline cdc::Vector* g_drawInstAmbient() { return &s_drawInstAmbient; }
static inline int32_t g_hasSSE() { return s_hasSSE; }
static inline int32_t g_isNextGen() { return s_isNextGen; }
static inline float g_predatorScaleX() { return s_predatorScaleX; }
static inline float g_predatorScaleY() { return s_predatorScaleY; }
static inline int32_t g_disableTextures() { return s_disableTextures; }
static inline int32_t g_forceFlag800() { return s_forceFlag800; }
static inline uint32_t& g_waterReflectionUsed() { return s_waterReflectionUsed; }
static inline InstanceInternal* g_instanceListHead() { return s_instanceListHead; }
static inline InstanceInternal* g_playerInstance() { return s_playerInstance; }
static inline InstanceInternal* g_extraInstanceListHead() { return s_extraInstanceListHead; }
static inline const cdc::Matrix& g_cameraWCTransform() { return s_cameraWCTransform; }
static inline const cdc::Matrix& g_cameraUITransform() { return s_cameraUITransform; }
static inline int16_t g_cameraMode() { return s_cameraMode; }
static inline uint8_t g_cameraFlags() { return s_cameraFlags; }
static inline const uint8_t* g_playerStruct() { return s_playerStruct; }
static inline ObjectTrackerEntry* g_objectTracker() { return s_objectTracker; }
static inline uint8_t* g_deviceManager() { return s_dummyDeviceManager; }

static inline void Call_cdcRenderLayer_PrepareObject(Object*) {}
static inline void Call_cdcRenderLayer_ReleaseObject(Object*) {}
static inline void Call_KillSCI(void*) {}
static inline void* Call_OperatorNew(uint32_t size) { return std::malloc(size); }
static inline void Call_OperatorDelete(void* ptr) { std::free(ptr); }
static inline void Call_D3D_GetVB(BONEVERTEX** outVerts, int* outBase, uint32_t)
{
    *outVerts = nullptr;
    *outBase = 0;
}
static inline void* Call_D3D_GetIndicesPtr(uint32_t, int32_t, uint16_t** outPtr, uint32_t, uint32_t)
{
    *outPtr = nullptr;
    return nullptr;
}
static inline void Call_D3D_SetIndicesPtr(void*, uint16_t*, float, float) {}
static inline bool Call_D3D_TPageIDZSorted(uint32_t tpageId)
{
    return ((tpageId & 0x1e000u) != 0u) && ((tpageId & 0xe0000u) == 0u);
}
static inline int Call_GetMarkerMatrix(Instance*, int, cdc::Matrix*, int) { return 0; }
static inline void Call_LIGHT_IrradianceLightSetup(
    const cdc::Vector3*, cdc::Vector*, cdc::Vector*, int, int, int) {}
#endif

static inline bool IsSpecialPassStrip(
    const InstanceInternal* inst,
    uint32_t tpageId,
    uint32_t drawFlags,
    uint8_t drawGroup)
{
    if (inst == nullptr) {
        return true;
    }
    if ((tpageId & 0x4000000u) != 0u) {
        return true;
    }
    if ((tpageId & 0xe0000u) == 0x80000u && (drawFlags & 0x400u) == 0u) {
        return true;
    }
    if ((drawFlags & 0x200u) != 0u) {
        const uint32_t groupBit = 1u << (static_cast<uint32_t>(inst->fadeMode) - 0x80u);
        if (((1u << drawGroup) & groupBit) != 0u) {
            return true;
        }
    }
    return false;
}

} // namespace

// Retail: 0x004081c0 | PDB: 0x00408980
void TransformBoneVerticesLightSrcColor(
    const D3DModelVertex16* startVert,
    const D3DModelVertex16* endVert,
    BONEVERTEX* dstVerts,
    const uint32_t* srcColors,
    const cdc::Matrix* boneMvp,
    const cdc::Vector* lightRegList,
    const cdc::Matrix* worldBoneMat)
{
    if (startVert > endVert) {
        return;
    }

    const cdc::Matrix& mvp = *boneMvp;
    const cdc::Matrix& wMat = *worldBoneMat;
    const cdc::Matrix& shR = *reinterpret_cast<const cdc::Matrix*>(&lightRegList[0]);
    const cdc::Matrix& shG = *reinterpret_cast<const cdc::Matrix*>(&lightRegList[4]);
    const cdc::Matrix& shB = *reinterpret_cast<const cdc::Matrix*>(&lightRegList[8]);
    const cdc::Vector& ambient = lightRegList[12];

    const D3DModelVertex16* v = startVert;
    BONEVERTEX* dst = dstVerts;
    const uint32_t* col = srcColors;

    for (; v <= endVert; ++v, ++dst, ++col) {
        const float vx = static_cast<float>(v->x);
        const float vy = static_cast<float>(v->y);
        const float vz = static_cast<float>(v->z);

        dst->x = vx * mvp.col0.x + vy * mvp.col1.x + vz * mvp.col2.x + mvp.col3.x;
        dst->y = vx * mvp.col0.y + vy * mvp.col1.y + vz * mvp.col2.y + mvp.col3.y;
        dst->z = vx * mvp.col0.z + vy * mvp.col1.z + vz * mvp.col2.z + mvp.col3.z;
        StorePackedUV(*dst, v->packedUV);

        const float lnx = static_cast<float>(v->nx) * kInv127;
        const float lny = static_cast<float>(v->ny) * kInv127;
        const float lnz = static_cast<float>(v->nz) * kInv127;

        const float nx = lnx * wMat.col0.x + lny * wMat.col1.x + lnz * wMat.col2.x;
        const float ny = lnx * wMat.col0.y + lny * wMat.col1.y + lnz * wMat.col2.y;
        const float nz = lnx * wMat.col0.z + lny * wMat.col1.z + lnz * wMat.col2.z;

        // Ramamoorthi SH quadratic form: n^T * M * n + ambient
        const float rx = nx * shR.col0.x + ny * shR.col1.x + nz * shR.col2.x + shR.col3.x;
        const float ry = nx * shR.col0.y + ny * shR.col1.y + nz * shR.col2.y + shR.col3.y;
        const float rz = nx * shR.col0.z + ny * shR.col1.z + nz * shR.col2.z + shR.col3.z;

        const float gx = nx * shG.col0.x + ny * shG.col1.x + nz * shG.col2.x + shG.col3.x;
        const float gy = nx * shG.col0.y + ny * shG.col1.y + nz * shG.col2.y + shG.col3.y;
        const float gz = nx * shG.col0.z + ny * shG.col1.z + nz * shG.col2.z + shG.col3.z;

        const float bx = nx * shB.col0.x + ny * shB.col1.x + nz * shB.col2.x + shB.col3.x;
        const float by = nx * shB.col0.y + ny * shB.col1.y + nz * shB.col2.y + shB.col3.y;
        const float bz = nx * shB.col0.z + ny * shB.col1.z + nz * shB.col2.z + shB.col3.z;

        const float lightR = nx * rx + ny * gx + nz * bx + ambient.x;
        const float lightG = nx * ry + ny * gy + nz * by + ambient.y;
        const float lightB = nx * rz + ny * gz + nz * bz + ambient.z;
        const float lightA = ambient.w;

        const uint32_t sc = *col;
        const int sr = static_cast<int>((sc >> 16) & 0xffu);
        const int sg = static_cast<int>((sc >> 8) & 0xffu);
        const int sb = static_cast<int>(sc & 0xffu);
        const int sa = static_cast<int>((sc >> 24) & 0xffu);

        const int outR = ClampByte(static_cast<int>(static_cast<float>(sr) * lightR));
        const int outG = ClampByte(static_cast<int>(static_cast<float>(sg) * lightG));
        const int outB = ClampByte(static_cast<int>(static_cast<float>(sb) * lightB));
        const int outA = ClampByte(static_cast<int>(static_cast<float>(sa) * lightA));

        dst->color = (static_cast<uint32_t>(outA) << 24) |
                     (static_cast<uint32_t>(outR) << 16) |
                     (static_cast<uint32_t>(outG) << 8) |
                     static_cast<uint32_t>(outB);
    }
}

// Retail: 0x004085c0 | PDB: 0x00408d80
void TransformBoneVerticesLightSrcColor_ISSE(
    const D3DModelVertex16* startVert,
    BONEVERTEX* dstVerts,
    const D3DModelVertex16* endVert,
    const cdc::Matrix* boneMvp,
    const cdc::Vector* lightRegList,
    const uint32_t* srcColors,
    const cdc::Matrix* worldBoneMat)
{
    // Exact scalar equivalent of the SSE/MMX loop at 0x004085c0..0x00408761
    TransformBoneVerticesLightSrcColor(
        startVert, endVert, dstVerts, srcColors, boneMvp, lightRegList, worldBoneMat);
}

// Retail: 0x00408770 | PDB: 0x00408f30
void DRAW_ReleaseObject(Object* object)
{
    if (g_isNextGen() != 0) {
        Call_cdcRenderLayer_ReleaseObject(object);
    }
}

// Retail: 0x00408780 | PDB: 0x00408f40
void DRAW_PrepareObjectForDraw(Object* object)
{
    if (g_isNextGen() != 0) {
        Call_cdcRenderLayer_PrepareObject(object);
    }
}

// Retail: 0x00408790 | PDB: 0x00408f50
void D3DINSTANCE_Init()
{
    ObjectTrackerEntry* tracker = g_objectTracker();
    for (int i = 0; i < kObjectTrackerCount; ++i) {
        if (tracker[i].status == 2u && g_isNextGen() != 0) {
            Call_cdcRenderLayer_PrepareObject(tracker[i].object);
        }
    }

    void* mem = std::malloc(0x210u);
    g_scratchAlloc() = mem;
    const uintptr_t base = reinterpret_cast<uintptr_t>(mem);
    g_scratchMat0() = reinterpret_cast<cdc::Matrix*>((base + 0x0fu) & ~uintptr_t(0x0fu));
    g_scratchMat1() = reinterpret_cast<cdc::Matrix*>((base + 0x8fu) & ~uintptr_t(0x0fu));
}

// Retail: 0x004087f0 | PDB: 0x00408fb0
void D3DINSTANCE_Shutdown()
{
    if (g_isNextGen() != 0) {
        for (InstanceInternal* inst = g_instanceListHead(); inst != nullptr;
             inst = reinterpret_cast<InstanceInternal*>(inst->next)) {
            if (inst->sceneEntity != nullptr) {
                Call_KillSCI(inst->sceneEntity);
            }
        }
        for (InstanceInternal* inst = g_extraInstanceListHead(); inst != nullptr;
             inst = reinterpret_cast<InstanceInternal*>(inst->next)) {
            if (inst->sceneEntity != nullptr) {
                Call_KillSCI(inst->sceneEntity);
            }
        }
    }

    ObjectTrackerEntry* tracker = g_objectTracker();
    for (int i = 0; i < kObjectTrackerCount; ++i) {
        if (tracker[i].status == 2u && g_isNextGen() != 0) {
            Call_cdcRenderLayer_ReleaseObject(tracker[i].object);
        }
    }

    std::free(g_scratchAlloc());
    g_scratchAlloc() = nullptr;
    g_scratchMat0() = nullptr;
}

// Retail: 0x00408900 | PDB: 0x004090c0
void InstanceDraw(
    Model* model,
    cdc::Vector* lightRegList,
    cdc::Matrix* viewMat,
    cdc::Matrix* boneMatrices,
    uint32_t hideDrawGroupMask,
    float alpha,
    uint32_t drawFlags,
    Instance* instance,
    uint8_t* fadeColors,
    float zBias,
    cdc::Matrix* extraBoneMatrices)
{
    uint8_t* dm = g_deviceManager();
    if (*reinterpret_cast<const uint32_t*>(dm + 0x10u) != 0u) {
        return;
    }

    const ModelInternal* mi = reinterpret_cast<const ModelInternal*>(model);
    if (mi->numVertices == 0u) {
        return;
    }

    const int32_t numSegs = mi->numSegments;
    const int32_t totalSegs = numSegs + mi->numVirtualSegments;
    const int32_t extraSegStart = (extraBoneMatrices != nullptr) ? numSegs : (totalSegs + 1);

    InstanceInternal* inst = reinterpret_cast<InstanceInternal*>(instance);
    BONEVERTEX* sharedVB = nullptr;
    int sharedVBBase = 0;
    if (inst != nullptr) {
        Call_D3D_GetVB(&sharedVB, &sharedVBBase, mi->numVertices);
    }

    const uint32_t specialAlphaFlag = drawFlags & 0x44u;
    if (specialAlphaFlag != 0u) {
        alpha = 0.0f;
    }

    // Build instance lighting register list (13 cdc::Vectors at 0x00f48790)
    cdc::Vector* instLights = g_instRegList();
    if (inst != nullptr && (drawFlags & 0x08u) != 0u) {
        std::memcpy(instLights, g_fullBrightRegList(), 13u * sizeof(cdc::Vector));
        instLights[12].x = static_cast<float>(inst->tintR) * (1.0f / 256.0f);
        instLights[12].y = static_cast<float>(inst->tintG) * (1.0f / 256.0f);
        instLights[12].z = static_cast<float>(inst->tintB) * (1.0f / 256.0f);
    } else {
        std::memcpy(instLights, lightRegList, 13u * sizeof(cdc::Vector));
        if (inst != nullptr && (inst->flags2 & 0x40000000u) != 0u) {
            const float tr = static_cast<float>(inst->tintR) * (1.0f / 128.0f);
            const float tg = static_cast<float>(inst->tintG) * (1.0f / 128.0f);
            const float tb = static_cast<float>(inst->tintB) * (1.0f / 128.0f);
            if (inst->fadeMode == 7u) {
                instLights[12].x += tr;
                instLights[12].y += tg;
                instLights[12].z += tb;
            } else {
                const cdc::Vector3 tint = MakeVec3(tr, tg, tb, 1.0f);
                instLights[0].x *= tint.x; instLights[0].y *= tint.y; instLights[0].z *= tint.z;
                instLights[4].x *= tint.x; instLights[4].y *= tint.y; instLights[4].z *= tint.z;
                instLights[8].x *= tint.x; instLights[8].y *= tint.y; instLights[8].z *= tint.z;

                instLights[3].x  *= tr; instLights[3].y  *= tr; instLights[3].z  *= tr;
                instLights[7].x  *= tg; instLights[7].y  *= tg; instLights[7].z  *= tg;
                instLights[11].x *= tb; instLights[11].y *= tb; instLights[11].z *= tb;

                instLights[12].x *= tr;
                instLights[12].y *= tg;
                instLights[12].z *= tb;
            }
        }
        if ((drawFlags & 0x800u) != 0u && inst != nullptr) {
            if (inst->scale.x != 1.0f || inst->scale.y != 1.0f || inst->scale.z != 1.0f) {
                const cdc::Vector3 invScale = MakeVec3(
                    1.0f / inst->scale.x,
                    1.0f / inst->scale.y,
                    1.0f / inst->scale.z,
                    1.0f);
                ScaleSHMatrix(instLights, invScale);
            }
        }
    }

    if (inst != nullptr) {
        instLights[12].w = alpha;
    }

    // Prepare per-vertex source colors
    bool allocatedSrcColors = false;
    const uint32_t* srcColors = nullptr;
    if (inst != nullptr && inst->extraFadeMode != 0 && fadeColors != nullptr) {
        uint32_t* tmp = static_cast<uint32_t*>(Call_OperatorNew(mi->numVertices * sizeof(uint32_t)));
        allocatedSrcColors = true;
        srcColors = tmp;
        const int mode = static_cast<int>(inst->extraFadeMode);
        for (uint32_t i = 0; i < mi->numVertices; ++i) {
            const uint8_t v = static_cast<uint8_t>(fadeColors[i] & 0x7fu);
            uint32_t c = 0u;
            switch (mode) {
            case 2:
                c = 0x80000000u | (uint32_t(v) << 16) | (uint32_t(v) << 8) | uint32_t(v);
                break;
            case 3:
                c = (uint32_t(v) << 24) | 0x00808080u;
                break;
            case 4:
                c = (uint32_t(0x80u - v) << 24) | 0x00808080u;
                break;
            case 5: {
                const uint8_t inv = static_cast<uint8_t>(0x80u - v);
                c = 0x80000000u | (uint32_t(inv) << 16) | (uint32_t(inv) << 8) | uint32_t(inv);
                break;
            }
            case 6:
                c = uint32_t(0x80u - v) << 24;
                break;
            case 7:
                c = uint32_t(v) << 24;
                break;
            case 8: {
                const uint8_t half = static_cast<uint8_t>(v >> 1);
                c = (uint32_t(v) << 24) | (uint32_t(half) << 16) | (uint32_t(half) << 8) | uint32_t(half);
                break;
            }
            default:
                c = (uint32_t(v) << 24) | (uint32_t(v) << 16) | (uint32_t(v) << 8) | uint32_t(v);
                break;
            }
            tmp[i] = c;
        }
    } else if (inst != nullptr && ((drawFlags & 0x08u) != 0u || mi->vertexColors == nullptr)) {
        uint32_t* tmp = static_cast<uint32_t*>(Call_OperatorNew(mi->numVertices * sizeof(uint32_t)));
        allocatedSrcColors = true;
        srcColors = tmp;
        for (uint32_t i = 0; i < mi->numVertices; ++i) {
            tmp[i] = 0x80808080u;
        }
    } else {
        srcColors = mi->vertexColors;
    }

    const D3DModelVertex16* vertList = mi->vertexList;
    uint32_t envRemain = (mi->envVertList != nullptr) ? mi->envVertList[0] : 0u;
    const int16_t* envPtr = (mi->envVertList != nullptr) ? reinterpret_cast<const int16_t*>(mi->envVertList + 1) : nullptr;
    uint32_t reflRemain = (mi->reflVertList != nullptr) ? mi->reflVertList[0] : 0u;
    const int16_t* reflPtr = (mi->reflVertList != nullptr) ? reinterpret_cast<const int16_t*>(mi->reflVertList + 1) : nullptr;

    // Transform all bone segments into sharedVB when instance != nullptr
    if (inst != nullptr && sharedVB != nullptr && totalSegs > 0) {
        cdc::Matrix localScratch;
        cdc::Matrix* workMat = (g_scratchMat1() != nullptr) ? g_scratchMat1() : &localScratch;

        for (int32_t seg = 0; seg < totalSegs; ++seg) {
            const D3DModelSegment& s = mi->segmentList[seg];
            if (s.lastVertex == -1) {
                continue;
            }

            const cdc::Matrix* worldBone =
                (seg >= extraSegStart && extraBoneMatrices != nullptr)
                    ? &extraBoneMatrices[seg - extraSegStart]
                    : &boneMatrices[seg];

            if (g_hasSSE() != 0) {
                TRANS_MulMatrix4f_ISSE(viewMat, worldBone, workMat);
                TRANS_ScaleMatrixf(workMat, &mi->scale);
                TransformBoneVerticesLightSrcColor_ISSE(
                    &vertList[s.firstVertex],
                    &sharedVB[s.firstVertex],
                    &vertList[s.lastVertex],
                    workMat,
                    instLights,
                    &srcColors[s.firstVertex],
                    worldBone);
            } else {
                *workMat = MulMatrix4(*viewMat, *worldBone);
                TRANS_ScaleMatrixf(workMat, &mi->scale);
                TransformBoneVerticesLightSrcColor(
                    &vertList[s.firstVertex],
                    &vertList[s.lastVertex],
                    &sharedVB[s.firstVertex],
                    &srcColors[s.firstVertex],
                    workMat,
                    instLights,
                    worldBone);
            }

            if ((drawFlags & 0x400u) != 0u) {
                const uint32_t predColor = (static_cast<uint32_t>(static_cast<int>(alpha * 128.0f)) << 24) | 0x00808080u;
                const float proj = g_projectionDistance();
                for (int32_t vi = s.firstVertex; vi <= s.lastVertex; ++vi) {
                    const cdc::Vector3 lp = MakeVec3(
                        static_cast<float>(vertList[vi].x),
                        static_cast<float>(vertList[vi].y),
                        static_cast<float>(vertList[vi].z));
                    const cdc::Vector3 vp = Mul3x4Vec(*workMat, lp);
                    const float invZ = 1.0f / vp.z;
                    sharedVB[vi].color = predColor;
                    sharedVB[vi].u = (vp.x * invZ * (proj * kPredatorInvX) * kPredatorScale + 0.5f) * g_predatorScaleX();
                    sharedVB[vi].v = (vp.y * invZ * (proj * kPredatorInvY) * kPredatorScale + 0.5f) * g_predatorScaleY();
                }
            } else {
                // Sphere-mapped environment vertices
                if (envRemain > 0u && envPtr != nullptr && *envPtr <= s.lastVertex) {
                    *workMat = MulMatrix4(*viewMat, *worldBone);
                    while (envRemain > 0u && *envPtr <= s.lastVertex) {
                        const int16_t vi = *envPtr++;
                        const float lnx = static_cast<float>(vertList[vi].nx) * kInv127;
                        const float lny = static_cast<float>(vertList[vi].ny) * kInv127;
                        const float lnz = static_cast<float>(vertList[vi].nz) * kInv127;
                        const float enx = lnx * workMat->col0.x + lny * workMat->col1.x + lnz * workMat->col2.x;
                        const float eny = lnx * workMat->col0.y + lny * workMat->col1.y + lnz * workMat->col2.y;
                        sharedVB[vi].u = (enx + 1.0f) * 0.5f;
                        sharedVB[vi].v = (eny + 1.0f) * 0.5f;
                        --envRemain;
                    }
                }
                // Eye-reflected environment vertices
                if (reflRemain > 0u && reflPtr != nullptr && *reflPtr <= s.lastVertex) {
                    while (reflRemain > 0u && *reflPtr <= s.lastVertex) {
                        const int16_t vi = *reflPtr++;
                        const cdc::Vector3 ln = MakeVec3(
                            static_cast<float>(vertList[vi].nx) * kInv127,
                            static_cast<float>(vertList[vi].ny) * kInv127,
                            static_cast<float>(vertList[vi].nz) * kInv127);
                        const cdc::Vector3 wn = Mul3x3Vec(*viewMat, ln);
                        const cdc::Vector3 eye = MakeVec3(sharedVB[vi].x, sharedVB[vi].y, sharedVB[vi].z);
                        const float dot = wn.x * eye.x + wn.y * eye.y + wn.z * eye.z;
                        float rx = eye.x - 2.0f * dot * wn.x;
                        float ry = eye.y - 2.0f * dot * wn.y;
                        float rz = eye.z - 2.0f * dot * wn.z;
                        const float lenSq = rx * rx + ry * ry + rz * rz;
                        if (lenSq > 0.0f) {
                            const float invLen = 1.0f / std::sqrt(lenSq);
                            rx *= invLen;
                            ry *= invLen;
                        }
                        sharedVB[vi].u = rx * 0.5f + 0.5f;
                        sharedVB[vi].v = ry * 0.5f + 0.5f;
                        --reflRemain;
                    }
                }
            }
        }
    }

    // Two-pass strip submission (pass 0 = shared VB, pass 1 = per-strip VB)
    bool builtBoneMats = false;
    const int startPass = (inst != nullptr) ? 0 : 1;
    for (int pass = startPass; pass < 2; ++pass) {
        for (const D3DModelStripInfo* strip = mi->stripList;
             strip != nullptr && strip->numIndices != 0;
             strip = strip->nextStrip) {

            if ((hideDrawGroupMask & (1u << strip->drawGroup)) != 0u) {
                continue;
            }

            uint32_t tpageId = strip->tpageId;
            if ((drawFlags & 0x0cu) != 0u) {
                const uint32_t mode = tpageId & 0xe0000u;
                if (mode == 0xa0000u || mode == 0x60000u) {
                    continue;
                }
            }
            if ((drawFlags & 0x10u) != 0u) {
                tpageId &= 0xfffe1fffu;
            }
            if ((drawFlags & 0x02u) != 0u) {
                tpageId &= 0xfffff800u;
            }
            if ((tpageId & 0xe0000u) == 0x80000u && (tpageId & 0x1e000u) == 0x4000u) {
                if (inst != nullptr && inst->fadeColors != nullptr) {
                    continue;
                }
                tpageId = (tpageId & 0xfff1ffffu) | 0x20000000u;
                g_waterReflectionUsed() = 1u;
            }
            if ((tpageId & 0xe0000u) == 0x80000u || (drawFlags & 0x400u) != 0u) {
                tpageId = (tpageId & 0xff39fcffu) | 0x001804ffu;
            }
            if ((drawFlags & 0x04u) != 0u) {
                if ((tpageId & 0x1e000u) != 0u && (tpageId & 0xe0000u) != 0x40000u) {
                    continue;
                }
            }
            if (specialAlphaFlag != 0u) {
                tpageId = (tpageId & 0xfff43fffu) | 0x00043000u;
            } else {
                if (alpha < 1.0f && (tpageId & 0x1e000u) == 0u) {
                    tpageId |= 0x2000u;
                }
                if (inst != nullptr) {
                    const int8_t efm = inst->extraFadeMode;
                    if (efm != 0 && efm != 3 && efm != 4) {
                        tpageId |= 0x80000000u;
                    }
                }
            }

            const bool isSpecial = IsSpecialPassStrip(inst, tpageId, drawFlags, strip->drawGroup);
            const uint16_t* stripIndices = reinterpret_cast<const uint16_t*>(strip + 1);
            void* ibHandle = nullptr;
            uint16_t* ibEnd = nullptr;

            if (isSpecial && pass == 1) {
                if (!builtBoneMats) {
                    cdc::Matrix* viewMats = g_boneViewMats();
                    cdc::Matrix* scaledMats = g_boneScaledMats();
                    for (int32_t i = 0; i < totalSegs; ++i) {
                        viewMats[i] = MulMatrix4(*viewMat, boneMatrices[i]);
                    }
                    std::memcpy(scaledMats, viewMats, static_cast<size_t>(totalSegs) * sizeof(cdc::Matrix));
                    for (int32_t i = 0; i < totalSegs; ++i) {
                        TRANS_ScaleMatrixf(&scaledMats[i], &mi->scale);
                    }
                    builtBoneMats = true;
                }

                cdc::Vector stripLights[13];
                const cdc::Vector* lightSrc =
                    (inst != nullptr && (tpageId & 0x4000000u) != 0u) ? g_fullBrightRegList() : instLights;
                std::memcpy(stripLights, lightSrc, sizeof(stripLights));
                if (inst != nullptr) {
                    stripLights[12].w = alpha;
                    if ((drawFlags & 0x200u) != 0u) {
                        const uint32_t groupBit = 1u << (static_cast<uint32_t>(inst->fadeMode) - 0x80u);
                        if (((1u << strip->drawGroup) & groupBit) != 0u) {
                            stripLights[12].w = (1.0f - inst->drawGroupFade) * alpha;
                            if ((tpageId & 0x1e000u) == 0u) {
                                tpageId |= 0x2000u;
                            }
                        }
                    }
                }

                BONEVERTEX* stripVB = nullptr;
                int stripVBBase = 0;
                Call_D3D_GetVB(&stripVB, &stripVBBase, static_cast<uint32_t>(strip->numIndices));

                if (stripVB != nullptr) {
                    for (int i = 0; i < strip->numIndices; ++i) {
                        const uint16_t vi = stripIndices[i];
                        const D3DModelVertex16& sv = vertList[vi];
                        const int16_t seg = sv.segIndex;
                        std::memset(&stripVB[i], 0, sizeof(BONEVERTEX));
                        TransformBoneVerticesLightSrcColor(
                            &sv, &sv, &stripVB[i], &srcColors[vi],
                            &g_boneScaledMats()[seg], stripLights, &boneMatrices[seg]);
                    }

                    if ((tpageId & 0xe0000u) == 0x80000u && (inst == nullptr || (drawFlags & 0x400u) == 0u)) {
                        const uint32_t predColor = (static_cast<uint32_t>(static_cast<int>(alpha * 128.0f)) << 24) | 0x00808080u;
                        const float proj = g_projectionDistance();
                        for (int i = 0; i < strip->numIndices; ++i) {
                            const uint16_t vi = stripIndices[i];
                            const D3DModelVertex16& sv = vertList[vi];
                            const cdc::Matrix& m = g_boneScaledMats()[sv.segIndex];
                            const cdc::Vector3 lp = MakeVec3(
                                static_cast<float>(sv.x), static_cast<float>(sv.y), static_cast<float>(sv.z));
                            const cdc::Vector3 vp = Mul3x4Vec(m, lp);
                            const float invZ = 1.0f / vp.z;
                            stripVB[i].color = predColor;
                            stripVB[i].u = (vp.x * invZ * (proj * kPredatorInvX) * kPredatorScale + 0.5f) * g_predatorScaleX();
                            stripVB[i].v = (vp.y * invZ * (proj * kPredatorInvY) * kPredatorScale + 0.5f) * g_predatorScaleY();
                        }
                    } else if ((tpageId & 0x8000000u) != 0u) {
                        for (int i = 0; i < strip->numIndices; ++i) {
                            const uint16_t vi = stripIndices[i];
                            const D3DModelVertex16& sv = vertList[vi];
                            const cdc::Matrix& m = g_boneViewMats()[sv.segIndex];
                            const float lnx = static_cast<float>(sv.nx) * kInv127;
                            const float lny = static_cast<float>(sv.ny) * kInv127;
                            const float lnz = static_cast<float>(sv.nz) * kInv127;
                            const float enx = lnx * m.col0.x + lny * m.col1.x + lnz * m.col2.x;
                            const float eny = lnx * m.col0.y + lny * m.col1.y + lnz * m.col2.y;
                            stripVB[i].u = (enx + 1.0f) * 0.5f;
                            stripVB[i].v = (eny + 1.0f) * 0.5f;
                        }
                    }
                }

                if (g_disableTextures() != 0) {
                    tpageId &= 0xfffff800u;
                }
                if (g_forceFlag800() != 0) {
                    tpageId |= 0x800u;
                }

                uint16_t* dstIdx = nullptr;
                ibHandle = Call_D3D_GetIndicesPtr(tpageId, strip->numIndices, &dstIdx, strip->stripFlags, drawFlags & 1u);
                if (dstIdx != nullptr) {
                    if ((drawFlags & 1u) != 0u) {
                        for (int i = 0; i < strip->numIndices; i += 3) {
                            dstIdx[0] = static_cast<uint16_t>(stripVBBase + i + 2);
                            dstIdx[1] = static_cast<uint16_t>(stripVBBase + i + 1);
                            dstIdx[2] = static_cast<uint16_t>(stripVBBase + i + 0);
                            dstIdx += 3;
                        }
                        ibEnd = dstIdx;
                    } else {
                        for (int i = 0; i < strip->numIndices; ++i) {
                            dstIdx[i] = static_cast<uint16_t>(stripVBBase + i);
                        }
                        ibEnd = dstIdx + strip->numIndices;
                    }
                }
            } else if (!isSpecial && pass == 0) {
                if (g_disableTextures() != 0) {
                    tpageId &= 0xfffff800u;
                }
                if (g_forceFlag800() != 0) {
                    tpageId |= 0x800u;
                }

                uint16_t* dstIdx = nullptr;
                ibHandle = Call_D3D_GetIndicesPtr(tpageId, strip->numIndices, &dstIdx, strip->stripFlags, drawFlags & 1u);
                if (dstIdx != nullptr) {
                    if ((drawFlags & 1u) != 0u) {
                        for (int i = 0; i < strip->numIndices; i += 3) {
                            dstIdx[0] = static_cast<uint16_t>(stripIndices[i + 2] + sharedVBBase);
                            dstIdx[1] = static_cast<uint16_t>(stripIndices[i + 1] + sharedVBBase);
                            dstIdx[2] = static_cast<uint16_t>(stripIndices[i + 0] + sharedVBBase);
                            dstIdx += 3;
                        }
                        ibEnd = dstIdx;
                    } else {
                        ibEnd = WriteTerrainIndices_ISSE(stripIndices, dstIdx, strip->numIndices, sharedVBBase);
                    }
                }
            } else {
                continue;
            }

            // Compute sortZ for Z-sorted tpages and finalize index range
            float sortZ = 0.0f;
            if (Call_D3D_TPageIDZSorted(tpageId)) {
                const uint16_t v0Idx = stripIndices[0];
                const D3DModelVertex16& v0 = vertList[v0Idx];
                const cdc::Matrix& bm = boneMatrices[v0.segIndex];
                const cdc::Matrix& wc = g_cameraWCTransform();

                const float cz0 = wc.col0.z * bm.col0.x + wc.col1.z * bm.col0.y + wc.col2.z * bm.col0.z + wc.col3.z * bm.col0.w;
                const float cz1 = wc.col0.z * bm.col1.x + wc.col1.z * bm.col1.y + wc.col2.z * bm.col1.z + wc.col3.z * bm.col1.w;
                const float cz2 = wc.col0.z * bm.col2.x + wc.col1.z * bm.col2.y + wc.col2.z * bm.col2.z + wc.col3.z * bm.col2.w;
                const float cz3 = wc.col0.z * bm.col3.x + wc.col1.z * bm.col3.y + wc.col2.z * bm.col3.z + wc.col3.z * bm.col3.w;

                sortZ = (cz0 * static_cast<float>(v0.x) +
                         cz1 * static_cast<float>(v0.y) +
                         cz2 * static_cast<float>(v0.z)) * mi->scale.x +
                        cz3 + static_cast<float>(strip->sortPush);

                if ((tpageId & 0x8000000u) != 0u && alpha < 1.0f) {
                    sortZ -= 184.0f; // retail 0x00efda30
                }
                if ((drawFlags & 1u) != 0u) {
                    sortZ += 5000.0f; // retail 0x00efd9dc
                }
            }

            Call_D3D_SetIndicesPtr(ibHandle, ibEnd, sortZ, zBias);
        }
    }

    if (allocatedSrcColors) {
        Call_OperatorDelete(const_cast<uint32_t*>(srcColors));
    }
}

// Retail: 0x0040a040 | PDB: 0x0040a800
void DRAW_DrawInstance(
    Instance* instance,
    int32_t unused1,
    int32_t unused2,
    int32_t fadeValue,
    uint32_t drawFlags,
    Model* overrideModel,
    int32_t unused6,
    uint8_t* fadeColors,
    cdc::Matrix* extraBoneMatrices)
{
    (void)unused1;
    (void)unused2;
    (void)unused6;

    if (g_isNextGen() != 0) {
        return;
    }

    uint8_t* dm = g_deviceManager();
    if (dm[0x182u] == 0u && (drawFlags & 1u) != 0u) {
        return;
    }

    const float alpha = 1.0f - static_cast<float>(fadeValue) * 0.000244140625f; // 1/4096 (0x00efda44)
    if ((drawFlags & 0x44u) == 0u && alpha <= 0.0010000000474974513f) { // retail 0x00efda40
        return;
    }

    InstanceInternal* inst = reinterpret_cast<InstanceInternal*>(instance);
    ObjectInternal* obj = inst->object;
    Model* model = (overrideModel != nullptr) ? overrideModel : obj->modelList[inst->currentModel];
    if (fadeColors == nullptr) {
        fadeColors = inst->fadeColors;
    }

    const uint32_t isReflect = drawFlags & 1u;
    cdc::Matrix viewMat;
    if (isReflect != 0u) {
        viewMat = g_cameraWCTransform();
        const float waterZ =
            (inst->parent != nullptr && inst->parent->useParentWaterZ != 0u)
                ? inst->parent->waterZ
                : inst->waterZ;
        const cdc::Vector3 mirrorShift = MakeVec3(0.0f, 0.0f, waterZ * 2.0f);
        const cdc::Vector3 d = Mul3x3Vec(viewMat, mirrorShift);
        viewMat.col3.x += d.x;
        viewMat.col3.y += d.y;
        viewMat.col3.z += d.z;
        const cdc::Vector3 flipZ = MakeVec3(1.0f, 1.0f, -1.0f);
        TRANS_ScaleMatrixf(&viewMat, &flipZ);
    } else if ((drawFlags & 0x20u) != 0u) {
        viewMat = g_cameraUITransform();
        const float uiScale = 512.0f / g_projectionDistance();
        viewMat.col0.x *= uiScale; viewMat.col0.y *= uiScale;
        viewMat.col1.x *= uiScale; viewMat.col1.y *= uiScale;
        viewMat.col2.x *= uiScale; viewMat.col2.y *= uiScale;
        viewMat.col3.x *= uiScale; viewMat.col3.y *= uiScale;
    } else {
        viewMat = g_cameraWCTransform();
    }

    cdc::Vector* regList = g_drawInstRegList();
    if ((obj->oflags & 0x2000000u) != 0u) {
        std::memcpy(regList, g_fullBrightRegList(), 13u * sizeof(cdc::Vector));
    } else {
        const cdc::Vector& rootPos = inst->matrix[inst->rootSeg].col3;
        cdc::Vector3 samplePos = MakeVec3(rootPos.x, rootPos.y, rootPos.z, rootPos.w);
        const int lightSeg = static_cast<int>(obj->lightSeg);
        if (lightSeg == -127) {
            if (inst->useOffset70 != 0u) {
                samplePos = Mul3x4Vec(inst->matrix[0], inst->offset70);
            }
        } else if (lightSeg < 0) {
            cdc::Matrix markerMat;
            if (Call_GetMarkerMatrix(instance, -lightSeg, &markerMat, 0) != 0) {
                samplePos = MakeVec3(markerMat.col3.x, markerMat.col3.y, markerMat.col3.z, markerMat.col3.w);
            }
        } else {
            const cdc::Vector& lp = inst->matrix[lightSeg].col3;
            samplePos = MakeVec3(lp.x, lp.y, lp.z, lp.w);
        }

        int lightMode = 0;
        if ((obj->oflags & 0x100u) != 0u) {
            lightMode = 2;
        } else if ((obj->oflags & 0x8000000u) != 0u) {
            lightMode = 1;
        }
        const int isPlayer = (inst == g_playerInstance()) ? 1 : 0;
        Call_LIGHT_IrradianceLightSetup(
            &samplePos, regList, g_drawInstAmbient(), isPlayer, lightMode, inst->lightGroup);
    }

    const uint32_t hideMask = inst->hideMask0 | inst->hideMask1;
    float zBias = 0.0f;
    InstanceInternal* player = g_playerInstance();
    if ((inst == player || inst->parent == player) && isReflect == 0u) {
        const uint8_t* playerData = g_playerStruct();
        const bool normalCam =
            (playerData != nullptr) &&
            (playerData[0xf60u] == 0u) &&
            ((g_cameraFlags() & 0x40u) == 0u) &&
            (g_cameraMode() != 12) &&
            (g_cameraMode() != 11);

        if (normalCam) {
            const cdc::Vector3 vp = Mul3x4Vec(g_cameraWCTransform(), player->matrix[player->rootSeg].col3);
            zBias = ((overrideModel != nullptr) ? 80.0f : 64.0f) / vp.z + 1.0f;
        } else if (overrideModel != nullptr) {
            const cdc::Vector3 vp = Mul3x4Vec(g_cameraWCTransform(), player->matrix[player->rootSeg].col3);
            zBias = 16.0f / vp.z + 1.0f;
        }
    }

    InstanceDraw(
        model,
        regList,
        &viewMat,
        inst->matrix,
        hideMask,
        alpha,
        drawFlags,
        instance,
        fadeColors,
        zBias,
        extraBoneMatrices);
}
