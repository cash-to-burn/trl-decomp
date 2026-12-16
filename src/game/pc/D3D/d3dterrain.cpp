#include "game/pc/D3D/d3dterrain.h"

#include "game/pc/D3D/d3dtextr.h"

#include <cmath>
#include <cstring>
#include <new>

namespace {

// D3DVERTEXELEMENT9 layout (8 bytes) matching retail vertex declaration tables at 0x00f12618..0x00f126e7
struct TerrainD3DVertexElement9 {
    uint16_t stream;
    uint16_t offset;
    uint8_t type;
    uint8_t method;
    uint8_t usage;
    uint8_t usageIndex;
};
static_assert(sizeof(TerrainD3DVertexElement9) == 8, "TerrainD3DVertexElement9 size mismatch");

// Retail 0x00f12618: standard terrain vertex declaration (stride 0x14)
static const TerrainD3DVertexElement9 kTerrainDeclStd[] = {
    { 0, 0x00, 7, 0, 0,  0 }, // SHORT4 POSITION0
    { 0, 0x08, 4, 0, 10, 0 }, // D3DCOLOR COLOR0
    { 0, 0x0c, 6, 0, 5,  0 }, // SHORT2 TEXCOORD0
    { 0, 0x10, 6, 0, 5,  1 }, // SHORT2 TEXCOORD1
    { 255, 0, 17, 0, 0,  0 }, // D3DDECL_END()
};

// Retail 0x00f12640: standard terrain + envmap vertex declaration (stride 0x14)
static const TerrainD3DVertexElement9 kTerrainDeclStdEnv[] = {
    { 0, 0x00, 7, 0, 0,  0 }, // SHORT4 POSITION0
    { 0, 0x08, 4, 0, 10, 0 }, // D3DCOLOR COLOR0
    { 0, 0x0c, 4, 0, 5,  0 }, // D3DCOLOR TEXCOORD0
    { 0, 0x10, 6, 0, 5,  1 }, // SHORT2 TEXCOORD1
    { 255, 0, 17, 0, 0,  0 }, // D3DDECL_END()
};

// Retail 0x00f12668: VMO terrain vertex declaration (stride 0x24)
static const TerrainD3DVertexElement9 kTerrainDeclVMO[] = {
    { 0, 0x00, 7, 0, 0,  0 }, // SHORT4 POSITION0
    { 0, 0x08, 4, 0, 10, 0 }, // D3DCOLOR COLOR0
    { 0, 0x0c, 6, 0, 5,  0 }, // SHORT2 TEXCOORD0
    { 0, 0x10, 6, 0, 5,  1 }, // SHORT2 TEXCOORD1
    { 0, 0x14, 7, 0, 0,  1 }, // SHORT4 POSITION1
    { 0, 0x1c, 4, 0, 10, 1 }, // D3DCOLOR COLOR1
    { 0, 0x20, 6, 0, 5,  2 }, // SHORT2 TEXCOORD2
    { 255, 0, 17, 0, 0,  0 }, // D3DDECL_END()
};

// Retail 0x00f126a8: VMO terrain + envmap vertex declaration (stride 0x24)
static const TerrainD3DVertexElement9 kTerrainDeclVMOEnv[] = {
    { 0, 0x00, 7, 0, 0,  0 }, // SHORT4 POSITION0
    { 0, 0x08, 4, 0, 10, 0 }, // D3DCOLOR COLOR0
    { 0, 0x0c, 4, 0, 5,  0 }, // D3DCOLOR TEXCOORD0
    { 0, 0x10, 6, 0, 5,  1 }, // SHORT2 TEXCOORD1
    { 0, 0x14, 7, 0, 0,  1 }, // SHORT4 POSITION1
    { 0, 0x1c, 4, 0, 10, 1 }, // D3DCOLOR COLOR1
    { 0, 0x20, 6, 0, 5,  2 }, // SHORT2 TEXCOORD2
    { 255, 0, 17, 0, 0,  0 }, // D3DDECL_END()
};

// Retail dynamic light entry (stride 0x64 at 0x010e4c60, matching LightInstance in Light3d.h)
struct TerrainDynamicLight {
    float posX;         // +0x00
    float posY;         // +0x04
    float posZ;         // +0x08
    float radius;       // +0x0c
    float colorR;       // +0x10
    float colorG;       // +0x14
    float colorB;       // +0x18
    int32_t enabled;    // +0x1c (LightInstance::lightInstance pointer; non-null = active)
    uint8_t pad20[0x44];// +0x20..0x63
};
static_assert(sizeof(TerrainDynamicLight) == 0x64, "TerrainDynamicLight size mismatch");
static_assert(offsetof(TerrainDynamicLight, radius) == 0x0c, "TerrainDynamicLight::radius offset mismatch");
static_assert(offsetof(TerrainDynamicLight, enabled) == 0x1c, "TerrainDynamicLight::enabled offset mismatch");

// Retail VMO object entry (stride 0x70 at Terrain::vmoList +0x3c)
struct TerrainVMOObject {
    uint8_t pad00[0x14];
    float weights[2][8]; // +0x14 (set 0: +0x14..+0x30, set 1: +0x34..+0x50)
    uint8_t activeSet;   // +0x54
    uint8_t pad55[0x1b]; // +0x55..0x6f
};
static_assert(sizeof(TerrainVMOObject) == 0x70, "TerrainVMOObject size mismatch");
static_assert(offsetof(TerrainVMOObject, weights) == 0x14, "TerrainVMOObject::weights offset mismatch");
static_assert(offsetof(TerrainVMOObject, activeSet) == 0x54, "TerrainVMOObject::activeSet offset mismatch");

// Retail Terrain vertex buffer & VMO fields accessed by d3dterrain.obj
struct TerrainInternal {
    uint8_t pad00[0x3c];
    TerrainVMOObject* vmoList;               // +0x3c
    uint32_t pad40;                          // +0x40
    void* vertexData;                        // +0x44
    void* vmoVertexData;                     // +0x48
    uint32_t pad4C;                          // +0x4c
    cdc::PCStaticVertexBuffer* vb;           // +0x50
    uint32_t numVertices;                    // +0x54
    cdc::PCStaticVertexBuffer* vmoVB;        // +0x58
    uint32_t numVMOVertices;                 // +0x5c
};
static_assert(offsetof(TerrainInternal, vmoList) == 0x3c, "TerrainInternal::vmoList offset mismatch");
static_assert(offsetof(TerrainInternal, vertexData) == 0x44, "TerrainInternal::vertexData offset mismatch");
static_assert(offsetof(TerrainInternal, vb) == 0x50, "TerrainInternal::vb offset mismatch");
static_assert(offsetof(TerrainInternal, vmoVB) == 0x58, "TerrainInternal::vmoVB offset mismatch");

struct LevelInternal {
    Terrain* terrain; // +0x00
};

struct StreamUnitEntry {
    uint8_t used;       // +0x00 (2 = loaded, 4 = unloading)
    uint8_t pad01[3];
    Level* level;       // +0x04
    uint8_t pad08[0x54];// +0x08..0x5b
};
static_assert(sizeof(StreamUnitEntry) == 0x5c, "StreamUnitEntry size mismatch");

// Retail TransientHeapAllocator (returned by GetFrameHeap 0x00413970)
struct TransientHeapAllocatorLayout {
    uint8_t* base;     // +0x00
    uint32_t capacity; // +0x04
    uint32_t offset;   // +0x08
};

// Retail PCIndexBuffer fields accessed by TerrainDrawable::Draw & FinishUpTerrainGroup
struct PCIndexBufferLayout {
    void* vtable;       // +0x00
    uint32_t pad04;     // +0x04
    uint16_t* dataPtr;  // +0x08 (returned by 0x004219e0)
    uint32_t startIndex;// +0x0c
};

// Retail _ShadowData entry (stride 0x130 at g_shadowTracker + 0x10, matching game/shadow.h)
struct ShadowTrackerEntry {
    uint8_t pad00[0xc0];    // +0x000..+0x0bf (viewMatrix, projMatrix, depthMatrix)
    cdc::Matrix frustumMat; // +0x0c0..+0x0ff (frustumPlaneX/Y/Z/D)
    float nearPlaneX;       // +0x100
    float nearPlaneY;       // +0x104
    float nearPlaneZ;       // +0x108
    float nearPlaneW;       // +0x10c
    void* instance;         // +0x110
    float nearDist;         // +0x114
    float farDist;          // +0x118
    uint8_t pad11c[0x14];   // +0x11c..+0x12f
};
static_assert(sizeof(ShadowTrackerEntry) == 0x130, "ShadowTrackerEntry size mismatch");
static_assert(offsetof(ShadowTrackerEntry, frustumMat) == 0xc0, "ShadowTrackerEntry::frustumMat offset mismatch");
static_assert(offsetof(ShadowTrackerEntry, nearDist) == 0x114, "ShadowTrackerEntry::nearDist offset mismatch");

struct ShadowTrackerLayout {
    int32_t numShadows;             // +0x00
    uint32_t pad04[3];              // +0x04..+0x0f
    ShadowTrackerEntry entries[4];  // +0x10
};
static_assert(offsetof(ShadowTrackerLayout, entries) == 0x10, "ShadowTrackerLayout::entries offset mismatch");

static inline cdc::Vector3 TransformPoint3x4(const cdc::Matrix& m, float x, float y, float z)
{
    cdc::Vector3 out;
    out.x = m.col0.x * x + m.col1.x * y + m.col2.x * z + m.col3.x;
    out.y = m.col0.y * x + m.col1.y * y + m.col2.y * z + m.col3.y;
    out.z = m.col0.z * x + m.col1.z * y + m.col2.z * z + m.col3.z;
    out.w = 0.0f;
    return out;
}

static inline cdc::Vector3 TransformDir3x3(const cdc::Matrix& m, const cdc::Vector3& v)
{
    cdc::Vector3 out;
    out.x = m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z;
    out.y = m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z;
    out.z = m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z;
    out.w = 0.0f;
    return out;
}

static inline uint32_t PopCount32(uint32_t v)
{
    uint32_t count = 0;
    while (v != 0) {
        v &= (v - 1u);
        ++count;
    }
    return count;
}

#ifdef TRL_USE_RETAIL_GLOBALS
static inline int16_t* g_windVectors16() { return reinterpret_cast<int16_t*>(0x00f48950u); }
static inline Terrain*& g_curTerrain() { return *reinterpret_cast<Terrain**>(0x00f48990u); }
static inline TerrainGroup*& g_curTerrainGroup() { return *reinterpret_cast<TerrainGroup**>(0x00f48994u); }
static inline cdc::PCVertexFormat*& g_envVertexFormat() { return *reinterpret_cast<cdc::PCVertexFormat**>(0x00f48998u); }
static inline cdc::PCVertexFormat*& g_envVMOVertexFormat() { return *reinterpret_cast<cdc::PCVertexFormat**>(0x00f4899cu); }
static inline cdc::PCVertexShaderTable*& g_terrainShaders() { return *reinterpret_cast<cdc::PCVertexShaderTable**>(0x00f489a0u); }
static inline cdc::PCStaticVertexBufferPool*& g_terrainVBPool() { return *reinterpret_cast<cdc::PCStaticVertexBufferPool**>(0x00f489a4u); }
static inline cdc::Matrix& g_frustumMatA() { return *reinterpret_cast<cdc::Matrix*>(0x00f489b0u); }
static inline cdc::Matrix& g_frustumMatB() { return *reinterpret_cast<cdc::Matrix*>(0x00f489f0u); }
static inline HashList<TerrainDrawable>& g_terrainHashList() { return *reinterpret_cast<HashList<TerrainDrawable>*>(0x00f126ecu); }
static inline void* g_drawableSortKeyPtr() { return reinterpret_cast<void*>(0x00f127a4u); }
static inline uint32_t& g_numDrawablesThisFrame() { return *reinterpret_cast<uint32_t*>(0x0100240cu); }
static inline int32_t& g_isNextGen() { return *reinterpret_cast<int32_t*>(0x01002428u); }
static inline const cdc::Matrix& g_projMatrix() { return *reinterpret_cast<const cdc::Matrix*>(0x01002470u); }
static inline int32_t g_disableTerrainTextures() { return *reinterpret_cast<const int32_t*>(0x01075b10u); }
static inline uint32_t& g_waterReflectionUsed() { return *reinterpret_cast<uint32_t*>(0x010c091cu); }
static inline const ShadowTrackerLayout* g_shadowTracker() { return *reinterpret_cast<const ShadowTrackerLayout* const*>(0x010c092cu); }
static inline const uint8_t* g_lightEnabledFlags() { return reinterpret_cast<const uint8_t*>(0x010e4c50u); }
static inline const TerrainDynamicLight* g_dynamicLights() { return reinterpret_cast<const TerrainDynamicLight*>(0x010e4c60u); }
static inline const cdc::Vector3* g_windVectorsFloat() { return reinterpret_cast<const cdc::Vector3*>(0x010fa1c0u); }
static inline const cdc::Matrix& g_cameraFrustumA() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc5c0u); }
static inline const cdc::Matrix& g_cameraFrustumB() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc600u); }
static inline const cdc::Matrix& g_reflectFrustumA() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc640u); }
static inline const cdc::Matrix& g_reflectFrustumB() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc680u); }
static inline const cdc::Matrix& g_cameraWCTransform() { return *reinterpret_cast<const cdc::Matrix*>(0x010fc6c0u); }
static inline const cdc::Vector3& g_cameraPos() { return *reinterpret_cast<const cdc::Vector3*>(0x010fc820u); }
static inline float g_cameraFarPlane() { return *reinterpret_cast<const float*>(0x010fc850u); }
static inline StreamUnitEntry* g_streamUnits() { return reinterpret_cast<StreamUnitEntry*>(0x0115823cu); }
static inline uint8_t* g_deviceManager() { return *reinterpret_cast<uint8_t**>(0x01392d58u); }
static inline const void* g_nxShaderTerrain() { return reinterpret_cast<const void*>(0x01399000u); }

static inline void Call_DRAW_AnimateAndScroll(ScrollInfo* scroll, AnimatedInfo* anim)
{
    reinterpret_cast<void (*)(ScrollInfo*, AnimatedInfo*)>(0x004068e0u)(scroll, anim);
}
static inline void Call_D3D_SetTextureScroll(float scrollOffset)
{
    reinterpret_cast<void (*)(float)>(0x00413800u)(scrollOffset);
}
static inline TransientHeapAllocatorLayout* Call_GetFrameHeap()
{
    return reinterpret_cast<TransientHeapAllocatorLayout* (*)()>(0x00413970u)();
}
static inline void* Call_GetIndexPool()
{
    return reinterpret_cast<void* (*)()>(0x00413980u)();
}
static inline void Call_D3D_SetLightOffset(const cdc::Vector3* offset)
{
    reinterpret_cast<void (*)(const cdc::Vector3*)>(0x00413b50u)(offset);
}
static inline cdc::PCDrawableList* Call_GetDrawListByTpageId(uint32_t tpageId, bool isReflect)
{
    return reinterpret_cast<cdc::PCDrawableList* (*)(uint32_t, bool)>(0x00413e90u)(tpageId, isReflect);
}
static inline void Call_cdcRenderLayer_PrepareAreaForDraw(Level* level)
{
    reinterpret_cast<void (*)(Level*)>(0x0041a060u)(level);
}
static inline void Call_cdcRenderLayer_ReleaseArea(Level* level)
{
    reinterpret_cast<void (*)(Level*)>(0x00419450u)(level);
}
static inline cdc::PCIndexBuffer* Call_CreateBinIndexBuffer(void* indexPool, uint32_t count)
{
    return reinterpret_cast<cdc::PCIndexBuffer* (__thiscall*)(void*, uint32_t)>(0x00ec9a90u)(indexPool, count);
}
static inline void Call_AddDrawable(cdc::PCDrawableList* list, TerrainDrawable* drawable)
{
    void** vtbl = *reinterpret_cast<void***>(list);
    reinterpret_cast<void (__thiscall*)(cdc::PCDrawableList*, TerrainDrawable*)>(vtbl[0])(list, drawable);
}
static inline cdc::PCVertexShader* Call_GetVertexShader(cdc::PCVertexShaderTable* table, uint32_t index)
{
    return reinterpret_cast<cdc::PCVertexShader* (__thiscall*)(cdc::PCVertexShaderTable*, uint32_t)>(0x00ecad60u)(table, index);
}
static inline void Call_DestroyShaderTable(cdc::PCVertexShaderTable* table)
{
    reinterpret_cast<void (__thiscall*)(cdc::PCVertexShaderTable*)>(0x00ecad00u)(table);
}
static inline cdc::PCVertexShaderTable* Call_NewShaderTable(const void* shaderData, bool a, bool b)
{
    void* mem = reinterpret_cast<void* (*)(uint32_t)>(0x0040eea0u)(0x1cu);
    if (!mem) {
        return nullptr;
    }
    return reinterpret_cast<cdc::PCVertexShaderTable* (__thiscall*)(void*, const void*, bool, bool)>(0x00ecaec0u)(mem, shaderData, a, b);
}
static inline cdc::PCStaticVertexBufferPool* Call_NewStaticVBPool(uint32_t size, uint32_t a, bool b)
{
    void* mem = reinterpret_cast<void* (*)(uint32_t)>(0x0040eea0u)(0x78u);
    if (!mem) {
        return nullptr;
    }
    return reinterpret_cast<cdc::PCStaticVertexBufferPool* (__thiscall*)(void*, uint32_t, uint32_t, bool)>(0x00eccd70u)(mem, size, a, b);
}
static inline cdc::PCStaticVertexBuffer* Call_NewStaticVB(cdc::PCStaticVertexBufferPool* pool)
{
    void* mem = reinterpret_cast<void* (*)(uint32_t)>(0x0040eea0u)(0x40u);
    if (!mem) {
        return nullptr;
    }
    return reinterpret_cast<cdc::PCStaticVertexBuffer* (__thiscall*)(void*, cdc::PCStaticVertexBufferPool*)>(0x00ecd030u)(mem, pool);
}
static inline void Call_CreateStaticVB(
    cdc::PCStaticVertexBuffer* vb,
    void* data,
    const TerrainD3DVertexElement9* decl,
    uint32_t stride,
    uint32_t count,
    void* cb)
{
    reinterpret_cast<void (__thiscall*)(cdc::PCStaticVertexBuffer*, void*, const TerrainD3DVertexElement9*, uint32_t, uint32_t, void*)>(
        0x00eccf90u)(vb, data, decl, stride, count, cb);
}
static inline void Call_DestroyStaticVB(cdc::PCStaticVertexBuffer* vb)
{
    reinterpret_cast<void (__thiscall*)(cdc::PCStaticVertexBuffer*)>(0x00eccfe0u)(vb);
}
static inline void Call_ScalarDelete(void* obj)
{
    if (!obj) {
        return;
    }
    void** vtbl = *reinterpret_cast<void***>(obj);
    reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(vtbl[0])(obj, 1u);
}
static inline cdc::PCVertexFormat* Call_CreateVertexFormat(const TerrainD3DVertexElement9* decl)
{
    return reinterpret_cast<cdc::PCVertexFormat* (*)(const TerrainD3DVertexElement9*)>(0x00ecd5e0u)(decl);
}
static inline void Call_StateSetIndices(void* stateMgr, cdc::PCIndexBuffer* ib)
{
    reinterpret_cast<void (__thiscall*)(void*, cdc::PCIndexBuffer*)>(0x00ecb1c0u)(stateMgr, ib);
}
static inline void Call_StateSetVertexBuffer(void* stateMgr, cdc::PCStaticVertexBuffer* vb, cdc::PCVertexFormat* fmtOverride)
{
    reinterpret_cast<void (__thiscall*)(void*, cdc::PCStaticVertexBuffer*, cdc::PCVertexFormat*)>(0x00ecb630u)(stateMgr, vb, fmtOverride);
}
static inline void Call_StateSetVSConstF(void* stateMgr, uint32_t reg, const float* data, uint32_t count)
{
    reinterpret_cast<void (__thiscall*)(void*, uint32_t, const float*, uint32_t)>(0x00ecb6f0u)(stateMgr, reg, data, count);
}
static inline void Call_StateSetVertexShader(void* stateMgr, cdc::PCVertexShader* vs)
{
    reinterpret_cast<void (__thiscall*)(void*, cdc::PCVertexShader*)>(0x00ecb710u)(stateMgr, vs);
}
static inline void Call_DrawIndexedPrimitiveCapped(
    void* d3dDevice, uint32_t primType, int32_t baseVertex, uint32_t minIndex,
    uint32_t numVertices, uint32_t startIndex, uint32_t primCount)
{
    reinterpret_cast<void (*)(void*, uint32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(0x00ec8e90u)(
        d3dDevice, primType, baseVertex, minIndex, numVertices, startIndex, primCount);
}
static inline void Call_DrawIndexedPrimitiveDirect(
    void* d3dDevice, uint32_t primType, int32_t baseVertex, uint32_t minIndex,
    uint32_t numVertices, uint32_t startIndex, uint32_t primCount)
{
    void** vtbl = *reinterpret_cast<void***>(d3dDevice);
    reinterpret_cast<int (__stdcall*)(void*, uint32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(vtbl[0x148u / 4u])(
        d3dDevice, primType, baseVertex, minIndex, numVertices, startIndex, primCount);
}
static inline uint32_t Call_VBGetBaseVertex(cdc::PCStaticVertexBuffer* vb)
{
    void** vtbl = *reinterpret_cast<void***>(vb);
    return reinterpret_cast<uint32_t (__thiscall*)(cdc::PCStaticVertexBuffer*)>(vtbl[1])(vb);
}
static inline uint32_t Call_VBGetNumVertices(cdc::PCStaticVertexBuffer* vb)
{
    void** vtbl = *reinterpret_cast<void***>(vb);
    return reinterpret_cast<uint32_t (__thiscall*)(cdc::PCStaticVertexBuffer*)>(vtbl[4])(vb);
}
static inline void Call_FatalError(const char* msg)
{
    reinterpret_cast<void (*)(const char*)>(0x005d9c30u)(msg);
}
#else
static int16_t s_windVectors16[32];
static Terrain* s_curTerrain = nullptr;
static TerrainGroup* s_curTerrainGroup = nullptr;
static cdc::PCVertexFormat* s_envVertexFormat = nullptr;
static cdc::PCVertexFormat* s_envVMOVertexFormat = nullptr;
static cdc::PCVertexShaderTable* s_terrainShaders = nullptr;
static cdc::PCStaticVertexBufferPool* s_terrainVBPool = nullptr;
static cdc::Matrix s_frustumMatA;
static cdc::Matrix s_frustumMatB;
static TerrainDrawable* s_hashTableSlots[256] = {};
static HashList<TerrainDrawable> s_terrainHashList = { s_hashTableSlots, 255u, 256u };
static uint32_t s_drawableSortKey = 0;
static uint32_t s_numDrawablesThisFrame = 0;
static int32_t s_isNextGen = 0;
static cdc::Matrix s_projMatrix = {};
static int32_t s_disableTerrainTextures = 0;
static uint32_t s_waterReflectionUsed = 0;
static ShadowTrackerLayout s_shadowTracker = {};
static uint8_t s_lightEnabledFlags[16] = {};
static TerrainDynamicLight s_dynamicLights[16] = {};
static cdc::Vector3 s_windVectorsFloat[8] = {};
static cdc::Matrix s_cameraFrustumA = {};
static cdc::Matrix s_cameraFrustumB = {};
static cdc::Matrix s_reflectFrustumA = {};
static cdc::Matrix s_reflectFrustumB = {};
static cdc::Matrix s_cameraWCTransform = {};
static cdc::Vector3 s_cameraPos = {};
static float s_cameraFarPlane = 100000.0f;
static StreamUnitEntry s_streamUnits[8] = {};
static uint8_t s_dummyDeviceManager[0x220] = {};
static uint8_t s_frameHeapBuffer[4096] = {};
static TransientHeapAllocatorLayout s_frameHeap = { s_frameHeapBuffer, sizeof(s_frameHeapBuffer), 0u };

static inline int16_t* g_windVectors16() { return s_windVectors16; }
static inline Terrain*& g_curTerrain() { return s_curTerrain; }
static inline TerrainGroup*& g_curTerrainGroup() { return s_curTerrainGroup; }
static inline cdc::PCVertexFormat*& g_envVertexFormat() { return s_envVertexFormat; }
static inline cdc::PCVertexFormat*& g_envVMOVertexFormat() { return s_envVMOVertexFormat; }
static inline cdc::PCVertexShaderTable*& g_terrainShaders() { return s_terrainShaders; }
static inline cdc::PCStaticVertexBufferPool*& g_terrainVBPool() { return s_terrainVBPool; }
static inline cdc::Matrix& g_frustumMatA() { return s_frustumMatA; }
static inline cdc::Matrix& g_frustumMatB() { return s_frustumMatB; }
static inline HashList<TerrainDrawable>& g_terrainHashList() { return s_terrainHashList; }
static inline void* g_drawableSortKeyPtr() { return &s_drawableSortKey; }
static inline uint32_t& g_numDrawablesThisFrame() { return s_numDrawablesThisFrame; }
static inline int32_t& g_isNextGen() { return s_isNextGen; }
static inline const cdc::Matrix& g_projMatrix() { return s_projMatrix; }
static inline int32_t g_disableTerrainTextures() { return s_disableTerrainTextures; }
static inline uint32_t& g_waterReflectionUsed() { return s_waterReflectionUsed; }
static inline const ShadowTrackerLayout* g_shadowTracker() { return &s_shadowTracker; }
static inline const uint8_t* g_lightEnabledFlags() { return s_lightEnabledFlags; }
static inline const TerrainDynamicLight* g_dynamicLights() { return s_dynamicLights; }
static inline const cdc::Vector3* g_windVectorsFloat() { return s_windVectorsFloat; }
static inline const cdc::Matrix& g_cameraFrustumA() { return s_cameraFrustumA; }
static inline const cdc::Matrix& g_cameraFrustumB() { return s_cameraFrustumB; }
static inline const cdc::Matrix& g_reflectFrustumA() { return s_reflectFrustumA; }
static inline const cdc::Matrix& g_reflectFrustumB() { return s_reflectFrustumB; }
static inline const cdc::Matrix& g_cameraWCTransform() { return s_cameraWCTransform; }
static inline const cdc::Vector3& g_cameraPos() { return s_cameraPos; }
static inline float g_cameraFarPlane() { return s_cameraFarPlane; }
static inline StreamUnitEntry* g_streamUnits() { return s_streamUnits; }
static inline uint8_t* g_deviceManager() { return s_dummyDeviceManager; }
static inline const void* g_nxShaderTerrain() { return nullptr; }

static inline void Call_DRAW_AnimateAndScroll(ScrollInfo*, AnimatedInfo*) {}
static inline void Call_D3D_SetTextureScroll(float) {}
static inline TransientHeapAllocatorLayout* Call_GetFrameHeap() { return &s_frameHeap; }
static inline void* Call_GetIndexPool() { return nullptr; }
static inline void Call_D3D_SetLightOffset(const cdc::Vector3*) {}
static inline cdc::PCDrawableList* Call_GetDrawListByTpageId(uint32_t, bool) { return nullptr; }
static inline void Call_cdcRenderLayer_PrepareAreaForDraw(Level*) {}
static inline void Call_cdcRenderLayer_ReleaseArea(Level*) {}
static inline cdc::PCIndexBuffer* Call_CreateBinIndexBuffer(void*, uint32_t) { return nullptr; }
static inline void Call_AddDrawable(cdc::PCDrawableList*, TerrainDrawable*) {}
static inline cdc::PCVertexShader* Call_GetVertexShader(cdc::PCVertexShaderTable*, uint32_t) { return nullptr; }
static inline void Call_DestroyShaderTable(cdc::PCVertexShaderTable*) {}
static inline cdc::PCVertexShaderTable* Call_NewShaderTable(const void*, bool, bool) { return nullptr; }
static inline cdc::PCStaticVertexBufferPool* Call_NewStaticVBPool(uint32_t, uint32_t, bool) { return nullptr; }
static inline cdc::PCStaticVertexBuffer* Call_NewStaticVB(cdc::PCStaticVertexBufferPool*) { return nullptr; }
static inline void Call_CreateStaticVB(cdc::PCStaticVertexBuffer*, void*, const TerrainD3DVertexElement9*, uint32_t, uint32_t, void*) {}
static inline void Call_DestroyStaticVB(cdc::PCStaticVertexBuffer*) {}
static inline void Call_ScalarDelete(void*) {}
static inline cdc::PCVertexFormat* Call_CreateVertexFormat(const TerrainD3DVertexElement9*) { return nullptr; }
static inline void Call_StateSetIndices(void*, cdc::PCIndexBuffer*) {}
static inline void Call_StateSetVertexBuffer(void*, cdc::PCStaticVertexBuffer*, cdc::PCVertexFormat*) {}
static inline void Call_StateSetVSConstF(void*, uint32_t, const float*, uint32_t) {}
static inline void Call_StateSetVertexShader(void*, cdc::PCVertexShader*) {}
static inline void Call_DrawIndexedPrimitiveCapped(void*, uint32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t) {}
static inline void Call_DrawIndexedPrimitiveDirect(void*, uint32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t) {}
static inline uint32_t Call_VBGetBaseVertex(cdc::PCStaticVertexBuffer*) { return 0u; }
static inline uint32_t Call_VBGetNumVertices(cdc::PCStaticVertexBuffer*) { return 0u; }
static inline void Call_FatalError(const char*) {}
#endif

} // namespace

// Retail: 0x0040a520 | PDB: 0x0040ace0
uint32_t CreateVertexShaderFlags(uint32_t numLights, uint32_t matFlags)
{
    if (numLights > 6u) {
        numLights = 6u;
    }
    uint32_t shaderFlags = (numLights & 7u) << 2;
    const uint32_t envBits = matFlags & 0xc0u;
    if (envBits == 0x40u) {
        shaderFlags |= 0x01u;
    } else if (envBits == 0x80u) {
        shaderFlags |= 0x02u;
    }
    if (matFlags & 0x01u) {
        shaderFlags |= 0x20u;
    }
    if (matFlags & 0x04u) {
        shaderFlags |= 0x80u;
    }
    if (matFlags & 0x08u) {
        shaderFlags |= 0x100u;
    }
    if (matFlags & 0x10u) {
        shaderFlags |= 0x200u;
    }
    if (matFlags & 0x02u) {
        shaderFlags |= 0x40u;
    }
    return shaderFlags;
}

// Retail: 0x0040adf0 | PDB: 0x0040b5b0
uint32_t CreateVertexShaderFlagsDOF(uint32_t matFlags)
{
    uint32_t shaderFlags = 3u;
    if (matFlags & 0x02u) {
        shaderFlags |= 0x40u;
    }
    if (matFlags & 0x04u) {
        shaderFlags |= 0x80u;
    }
    if (matFlags & 0x08u) {
        shaderFlags |= 0x100u;
    }
    if (matFlags & 0x10u) {
        shaderFlags |= 0x200u;
    }
    return shaderFlags;
}

// Retail: 0x0040a590 | PDB: 0x0040ad50
int D3D_ActivateLights(uint32_t lightMask)
{
    float constants[48]; // 6 lights * 2 float4 registers (pos/radius + scaled color)
    const uint8_t* enabledFlags = g_lightEnabledFlags();
    const TerrainDynamicLight* lights = g_dynamicLights();

    int count = 0;
    for (int i = 0; i < 16; ++i) {
        const TerrainDynamicLight& light = lights[i];
        if (light.enabled == 0 || enabledFlags[i] == 0u) {
            continue;
        }
        if (light.colorR == 0.0f && light.colorG == 0.0f && light.colorB == 0.0f) {
            continue;
        }
        if ((lightMask & (1u << i)) == 0u) {
            continue;
        }
        if (count == 6) {
            break;
        }
        const float radius = light.radius;
        const float invRadius = 1.0f / radius;
        constexpr float kInv256 = 1.0f / 256.0f; // retail 0x00efd9f0
        float* dst = &constants[count * 8];
        dst[0] = light.posX;
        dst[1] = light.posY;
        dst[2] = light.posZ;
        dst[3] = radius;
        dst[4] = (invRadius * light.colorR) * kInv256;
        dst[5] = (invRadius * light.colorG) * kInv256;
        dst[6] = (invRadius * light.colorB) * kInv256;
        dst[7] = 0.0f;
        ++count;
    }

    if (count > 0) {
        uint8_t* dm = g_deviceManager();
        void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
        Call_StateSetVSConstF(stateMgr, 0x10u, constants, static_cast<uint32_t>(count * 2));
    }
    return count;
}

// Retail: 0x0040a6a0 | PDB: 0x0040ae60
void SetupVMOPalette(TerrainTextureStripInfo* strip, Terrain* terrain)
{
    static constexpr float kInv255 = 0.003921568859368563f; // retail 0x00efda94
    const TerrainInternal* ti = reinterpret_cast<const TerrainInternal*>(terrain);
    const TerrainVMOObject& vmo = ti->vmoList[strip->vmoObjectIndex];
    const float* weights = vmo.weights[vmo.activeSet != 0u ? 1 : 0];

    float palette[32];
    for (int i = 0; i < 8; ++i) {
        const float w0 = weights[i];
        const float w1 = weights[(i + 1) & 7];
        palette[i * 4 + 0] = w0;
        palette[i * 4 + 1] = (w1 - w0) * kInv255;
        palette[i * 4 + 2] = 0.0f;
        palette[i * 4 + 3] = 1.0f;
    }

    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetVSConstF(stateMgr, 0x1du, palette, 8u);
}

// Retail: 0x0040a8b0 | PDB: 0x0040b070
void ClearTerrainGroupLists(TerrainGroup* terrainGroup)
{
    XboxPcMaterialListHeader* matList = terrainGroup->XboxPcMaterialList;
    const uint32_t count = static_cast<uint32_t>(matList->numMaterials);
    for (uint32_t i = 0; i < count; ++i) {
        matList->materials[i].numStrips = 0u;
    }
}

// Retail: 0x0040a8f0 | PDB: 0x0040b0b0
void DrawTerrainStrip(TerrainTextureStripInfo* strip, TerrainGroup* terrainGroup, uint32_t lightMask)
{
    while (strip->vertexCount != 0) {
        XboxPcMaterialStripList& mat = terrainGroup->XboxPcMaterialList->materials[strip->matIdx];
        mat.strips[mat.numStrips] = strip;
        strip->lightFlags = lightMask;
        ++mat.numStrips;
        strip = strip->nextTexture;
    }
}

// Retail: 0x0040a930 | PDB: 0x0040b0f0
TerrainDrawable::TerrainDrawable(
    XboxPcMaterialStripList* inMatList,
    TerrainTextureStripInfo* inStrip,
    Terrain* inTerrain,
    TerrainGroup* inTerrainGroup)
{
    sortKeyPtr = g_drawableSortKeyPtr();
    sortZ = 0.0f;
    matList = inMatList;
    strip = inStrip;
    terrain = inTerrain;
    terrainGroup = inTerrainGroup;
    tpageId = inMatList->tpageid;
    indexBuffer = nullptr;
    numIndices = 0u;

    if ((inTerrainGroup->flags & 0x1100000) != 0) {
        tpageId = (tpageId & 0xfff3ffffu) | 0x20000u;
    }

    if ((tpageId & 0xe0000u) == 0x80000u && (tpageId & 0x1e000u) == 0x4000u) {
        g_waterReflectionUsed() = 1u;
        tpageId = (tpageId & 0xfff0dfffu) | 0x2000c000u;
    }

    if (g_disableTerrainTextures() != 0) {
        tpageId &= 0xfffff800u;
    }

    if ((inTerrainGroup->flags & 0x80000) != 0) {
        tpageId |= 0x100000u;
    }

    const bool isReflect = (static_cast<uint32_t>(inTerrainGroup->flags) >> 31) != 0u;
    drawList = Call_GetDrawListByTpageId(tpageId, isReflect);

    const uint32_t numLights = PopCount32(inStrip->lightFlags);
    const uint32_t vsFlags = CreateVertexShaderFlags(numLights, inMatList->flags);
    vertexShader = Call_GetVertexShader(g_terrainShaders(), vsFlags);
}

// Retail: 0x0040aa30 | PDB: 0x0040b1f0
void TerrainDrawable::InitAddToRenderList(uint32_t indexCount)
{
    void* indexPool = Call_GetIndexPool();
    indexBuffer = Call_CreateBinIndexBuffer(indexPool, indexCount);
    Call_AddDrawable(drawList, this);
    ++g_numDrawablesThisFrame();
}

// Retail: 0x0040aa60 | PDB: 0x0040b220
void TerrainDrawable::Draw(uint32_t pass, TerrainDrawableBase* prev)
{
    if (pass == 0x1000u && (tpageId & 0x20000u) != 0u) {
        return;
    }

    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetIndices(stateMgr, indexBuffer);

    const TerrainInternal* ti = reinterpret_cast<const TerrainInternal*>(terrain);
    const bool isVMO = (matList->flags & 0x02u) != 0u;
    cdc::PCStaticVertexBuffer* vb = isVMO ? ti->vmoVB : ti->vb;

    cdc::PCVertexFormat* fmtOverride = nullptr;
    if ((matList->flags & 0xc0u) != 0u) {
        // Upload transposed 2x4 camera basis (rows 0 and 1 of cameraWCTransform) to VS c40..c41
        const cdc::Matrix& wc = g_cameraWCTransform();
        float envBasis[8] = {
            wc.col0.x, wc.col1.x, wc.col2.x, 0.0f,
            wc.col0.y, wc.col1.y, wc.col2.y, 0.0f
        };
        Call_StateSetVSConstF(stateMgr, 0x28u, envBasis, 2u);

        // Upload cameraPos - group->globalOffset, 0.5f to VS c44
        const cdc::Vector3& camPos = g_cameraPos();
        float envEye[4] = {
            camPos.x - terrainGroup->globalOffset.x,
            camPos.y - terrainGroup->globalOffset.y,
            camPos.z - terrainGroup->globalOffset.z,
            0.5f
        };
        Call_StateSetVSConstF(stateMgr, 0x2cu, envEye, 1u);
        fmtOverride = isVMO ? g_envVMOVertexFormat() : g_envVertexFormat();
    }

    Call_StateSetVertexBuffer(stateMgr, vb, fmtOverride);

    cdc::PCVertexShader* vs = vertexShader;
    if (pass == 0x1000u) {
        const uint32_t dofFlags = CreateVertexShaderFlagsDOF(matList->flags);
        vs = Call_GetVertexShader(g_terrainShaders(), dofFlags);
    }
    Call_StateSetVertexShader(stateMgr, vs);

    Call_D3D_SetTextureScroll(strip->texScrollOffset);

    const TerrainDrawable* prevTerrain = nullptr;
    if (prev != nullptr && *reinterpret_cast<void**>(prev) == *reinterpret_cast<void**>(this)) {
        prevTerrain = static_cast<const TerrainDrawable*>(prev);
    }

    if (prevTerrain == nullptr || prevTerrain->terrainGroup != terrainGroup) {
        Call_D3D_SetLightOffset(&terrainGroup->globalOffset);

        const float* p = &g_projMatrix().col0.x;
        const float* g = &terrainGroup->matrix.col0.x;
        float mvpT[16];
        for (int row = 0; row < 4; ++row) {
            mvpT[row * 4 + 0] = p[row + 0] * g[0]  + p[row + 4] * g[1]  + p[row + 8]  * g[2]  + p[row + 12] * g[3];
            mvpT[row * 4 + 1] = p[row + 0] * g[4]  + p[row + 4] * g[5]  + p[row + 8]  * g[6]  + p[row + 12] * g[7];
            mvpT[row * 4 + 2] = p[row + 0] * g[8]  + p[row + 4] * g[9]  + p[row + 8]  * g[10] + p[row + 12] * g[11];
            mvpT[row * 4 + 3] = p[row + 0] * g[12] + p[row + 4] * g[13] + p[row + 8]  * g[14] + p[row + 12] * g[15];
        }
        Call_StateSetVSConstF(stateMgr, 0u, mvpT, 4u);
    }

    if (strip->vmoObjectIndex >= 0) {
        if (prevTerrain == nullptr || prevTerrain->strip->vmoObjectIndex != strip->vmoObjectIndex) {
            SetupVMOPalette(strip, terrain);
        }
    }

    if (strip->lightFlags != 0u) {
        if (prevTerrain == nullptr || prevTerrain->strip->lightFlags != strip->lightFlags) {
            D3D_ActivateLights(strip->lightFlags);
        }
    }

    void* d3dDevice = *reinterpret_cast<void**>(dm + 0x20u);
    const uint32_t vbBaseOffset = (strip->vmoObjectIndex == -1) ? matList->vbBaseOffset : 0u;
    if (d3dDevice == nullptr) {
        return;
    }

    if (pass != 0x1000u) {
        D3DTEX_SetTPageStateCached(tpageId);
    }

    const PCIndexBufferLayout* ibLayout = reinterpret_cast<const PCIndexBufferLayout*>(indexBuffer);
    const uint32_t primCount = numIndices / 3u;
    const uint32_t startIndex = ibLayout->startIndex;
    const uint32_t numVertices = Call_VBGetNumVertices(vb) - vbBaseOffset;
    const int32_t baseVertex = static_cast<int32_t>(Call_VBGetBaseVertex(vb) + vbBaseOffset);

    const uint32_t capsFlags = *reinterpret_cast<const uint32_t*>(dm + 0x1dcu);
    if ((capsFlags & 0x20u) != 0u) {
        Call_DrawIndexedPrimitiveCapped(d3dDevice, 4u, baseVertex, 0u, numVertices, startIndex, primCount);
    } else {
        Call_DrawIndexedPrimitiveDirect(d3dDevice, 4u, baseVertex, 0u, numVertices, startIndex, primCount);
    }
}

// Retail: 0x0040ae30 | PDB: 0x0040b5f0
bool TerrainDrawable::Compare(uint32_t pass, TerrainDrawableBase* otherBase)
{
    (void)pass;
    const TerrainDrawable* other = static_cast<const TerrainDrawable*>(otherBase);
    if (terrain != other->terrain) {
        return terrain < other->terrain;
    }
    if (vertexShader != other->vertexShader) {
        return vertexShader < other->vertexShader;
    }
    const PCIndexBufferLayout* ibA = reinterpret_cast<const PCIndexBufferLayout*>(indexBuffer);
    const PCIndexBufferLayout* ibB = reinterpret_cast<const PCIndexBufferLayout*>(other->indexBuffer);
    if (ibA->dataPtr != ibB->dataPtr) {
        return ibA->dataPtr < ibB->dataPtr;
    }
    if (tpageId != other->tpageId) {
        return tpageId < other->tpageId;
    }
    if (strip->vmoObjectIndex != other->strip->vmoObjectIndex) {
        return strip->vmoObjectIndex < other->strip->vmoObjectIndex;
    }
    if (strip->lightFlags != other->strip->lightFlags) {
        return strip->lightFlags < other->strip->lightFlags;
    }
    if (strip->texScrollOffset != other->strip->texScrollOffset) {
        return strip->texScrollOffset < other->strip->texScrollOffset;
    }
    return this < other;
}

// Retail: 0x0040af10 | PDB: 0x0040b6d0
uint32_t BuildLightList(OctreeSphere* sphere, uint32_t lightMask)
{
    (void)lightMask;
    const uint8_t* enabledFlags = g_lightEnabledFlags();
    const TerrainDynamicLight* lights = g_dynamicLights();

    uint32_t candidateMask = 0xffffu;
    for (int i = 0; i < 16; ++i) {
        const TerrainDynamicLight& light = lights[i];
        if (light.enabled == 0 || enabledFlags[i] == 0u ||
            (light.colorR == 0.0f && light.colorG == 0.0f && light.colorB == 0.0f)) {
            candidateMask &= ~(1u << i);
        }
    }

    const TerrainGroup* group = g_curTerrainGroup();
    const float sx = sphere->x;
    const float sy = sphere->y;
    const float sz = sphere->z;
    const float sr = sphere->radius;
    const float gx = group->globalOffset.x;
    const float gy = group->globalOffset.y;
    const float gz = group->globalOffset.z;

    uint32_t activeMask = 0u;
    for (int i = 0; i < 16; ++i) {
        const uint32_t bit = 1u << i;
        if ((candidateMask & bit) == 0u) {
            continue;
        }
        const TerrainDynamicLight& light = lights[i];
        const float dx = sx - (light.posX - gx);
        const float dy = sy - (light.posY - gy);
        const float dz = sz - (light.posZ - gz);
        const float distSq = dx * dx + dy * dy + dz * dz;
        const float maxDist = light.radius + sr;
        if (maxDist * maxDist > distSq) {
            activeMask |= bit;
        }
    }
    return activeMask;
}

// Retail: 0x0040b660 | PDB: 0x0040be20
void DRAW_PrepareAreaForDraw(Level* level)
{
    uint8_t* dm = g_deviceManager();
    if (*reinterpret_cast<const uint32_t*>(dm + 0x10u) != 0u) {
        return;
    }
    if (g_isNextGen() != 0) {
        Call_cdcRenderLayer_PrepareAreaForDraw(level);
        return;
    }

    TerrainInternal* ti = reinterpret_cast<TerrainInternal*>(reinterpret_cast<LevelInternal*>(level)->terrain);
    if (ti->vb == nullptr && ti->numVertices != 0u) {
        cdc::PCStaticVertexBuffer* vb = Call_NewStaticVB(g_terrainVBPool());
        Call_CreateStaticVB(vb, ti->vertexData, kTerrainDeclStd, 0x14u, ti->numVertices, nullptr);
        ti->vb = vb;
    }
    if (ti->vmoVB == nullptr && ti->numVMOVertices != 0u) {
        cdc::PCStaticVertexBuffer* vmoVB = Call_NewStaticVB(g_terrainVBPool());
        Call_CreateStaticVB(vmoVB, ti->vmoVertexData, kTerrainDeclVMO, 0x24u, ti->numVMOVertices, nullptr);
        ti->vmoVB = vmoVB;
    }
}

// Retail: 0x0040b720 | PDB: 0x0040bee0
void DRAW_ReleaseArea(Level* level)
{
    if (g_isNextGen() != 0) {
        Call_cdcRenderLayer_ReleaseArea(level);
        return;
    }

    TerrainInternal* ti = reinterpret_cast<TerrainInternal*>(reinterpret_cast<LevelInternal*>(level)->terrain);
    if (ti->vb != nullptr) {
        Call_DestroyStaticVB(ti->vb);
        Call_ScalarDelete(ti->vb);
        ti->vb = nullptr;
    }
    if (ti->vmoVB != nullptr) {
        Call_DestroyStaticVB(ti->vmoVB);
        Call_ScalarDelete(ti->vmoVB);
        ti->vmoVB = nullptr;
    }
}

// Retail: 0x0040b790 | PDB: 0x0040bf50
void D3DTERRAIN_Init()
{
    if (g_isNextGen() == 0) {
        g_terrainVBPool() = Call_NewStaticVBPool(0x64b540u, 0u, false);
        g_terrainShaders() = Call_NewShaderTable(g_nxShaderTerrain(), false, false);
        g_envVertexFormat() = Call_CreateVertexFormat(kTerrainDeclStdEnv);
        g_envVMOVertexFormat() = Call_CreateVertexFormat(kTerrainDeclVMOEnv);
    }

    StreamUnitEntry* units = g_streamUnits();
    for (int i = 0; i < 8; ++i) {
        if (units[i].used == 2u) {
            DRAW_PrepareAreaForDraw(units[i].level);
        }
    }
}

// Retail: 0x0040b870 | PDB: 0x0040c030
void D3DTERRAIN_Shutdown()
{
    StreamUnitEntry* units = g_streamUnits();
    for (int i = 0; i < 8; ++i) {
        if (units[i].used == 2u || units[i].used == 4u) {
            DRAW_ReleaseArea(units[i].level);
        }
    }

    if (g_isNextGen() == 0) {
        g_envVertexFormat() = nullptr;
        g_envVMOVertexFormat() = nullptr;
        if (g_terrainShaders() != nullptr) {
            Call_DestroyShaderTable(g_terrainShaders());
            Call_ScalarDelete(g_terrainShaders());
            g_terrainShaders() = nullptr;
        }
        if (g_terrainVBPool() != nullptr) {
            Call_ScalarDelete(g_terrainVBPool());
            g_terrainVBPool() = nullptr;
        }
    }
}

// Retail: 0x0040b950 | PDB: 0x0040c110
template <>
TerrainDrawable* HashList<TerrainDrawable>::Insert(TerrainDrawable* drawable, uint32_t indexCount)
{
    if (indexCount > maxIndices - 6u) {
        drawable->InitAddToRenderList(indexCount);
        return drawable;
    }

    const uint32_t rawHash =
        (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(drawable->matList)) << 6) ^
        (drawable->tpageId >> 8) ^
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(drawable->drawList)) ^
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(drawable->terrain)) ^
        drawable->tpageId;
    uint32_t slot = rawHash & mask;

    while (slot <= mask) {
        TerrainDrawable* existing = table[slot];
        if (existing == nullptr) {
            break;
        }
        if (existing->matList == drawable->matList &&
            existing->terrain == drawable->terrain &&
            existing->terrainGroup == drawable->terrainGroup &&
            existing->strip->vmoObjectIndex == drawable->strip->vmoObjectIndex &&
            existing->strip->lightFlags == drawable->strip->lightFlags &&
            existing->strip->texScrollOffset == drawable->strip->texScrollOffset) {
            break;
        }
        ++slot;
    }

    if (slot >= mask) {
        drawable->InitAddToRenderList(indexCount);
        return drawable;
    }

    TerrainDrawable* existing = table[slot];
    if (existing == nullptr) {
        table[slot] = drawable;
        drawable->InitAddToRenderList(maxIndices);
        return drawable;
    }

    if (existing->numIndices + indexCount > maxIndices) {
        table[slot] = drawable;
        drawable->InitAddToRenderList(maxIndices);
        return drawable;
    }

    return existing;
}

// Retail: 0x0040bc70 | PDB: 0x0040c430
void D3DTERRAIN_ResetHash()
{
    HashList<TerrainDrawable>& hl = g_terrainHashList();
    if (hl.table != nullptr) {
        std::memset(hl.table, 0, static_cast<size_t>(hl.mask + 1u) * sizeof(TerrainDrawable*));
    }
}

// Retail: 0x0040bca0 | PDB: 0x0040c460
void FinishUpTerrainGroup(TerrainGroup* terrainGroup, Terrain* terrain)
{
    XboxPcMaterialListHeader* matHeader = terrainGroup->XboxPcMaterialList;
    const int32_t numMaterials = matHeader->numMaterials;
    if (numMaterials <= 0) {
        return;
    }

    for (int32_t i = 0; i < numMaterials; ++i) {
        const int16_t matIdx = terrainGroup->sortedMaterials[i];
        XboxPcMaterialStripList& mat = matHeader->materials[matIdx];
        if (mat.numStrips == 0u) {
            continue;
        }

        const uint32_t rawTpageId = mat.tpageid;
        for (uint32_t s = 0u; s < mat.numStrips; ++s) {
            TerrainTextureStripInfo* strip = mat.strips[s];

            TransientHeapAllocatorLayout* heap = Call_GetFrameHeap();
            TerrainDrawable* drawable = nullptr;
            if (heap->offset + sizeof(TerrainDrawable) <= heap->capacity) {
                void* mem = heap->base + heap->offset;
                heap->offset += sizeof(TerrainDrawable);
                if (mem != nullptr) {
                    drawable = new (mem) TerrainDrawable(&mat, strip, terrain, terrainGroup);
                }
            } else {
                Call_FatalError("Out of transient heap space!");
            }

            if (drawable == nullptr) {
                continue;
            }

            const bool isTransparent =
                (drawable->tpageId & 0xe0000u) == 0u &&
                (drawable->tpageId & 0x1e000u) != 0u;

            if (!isTransparent) {
                drawable = g_terrainHashList().Insert(drawable, static_cast<uint32_t>(strip->vertexCount));
            } else {
                drawable->InitAddToRenderList(static_cast<uint32_t>(strip->vertexCount));
            }

            PCIndexBufferLayout* ibLayout = reinterpret_cast<PCIndexBufferLayout*>(drawable->indexBuffer);
            const uint32_t count = static_cast<uint32_t>(strip->vertexCount);
            if (ibLayout != nullptr && ibLayout->dataPtr != nullptr) {
                uint16_t* dst = ibLayout->dataPtr + drawable->numIndices;
                const uint16_t* src = reinterpret_cast<const uint16_t*>(strip + 1);
                std::memcpy(dst, src, count * sizeof(uint16_t));
            }
            drawable->numIndices += count;

            if (isTransparent) {
                const float vx = static_cast<float>(strip->sortVertexMaterial[0]);
                const float vy = static_cast<float>(strip->sortVertexMaterial[1]);
                const float vz = static_cast<float>(strip->sortVertexMaterial[2]);
                float sortZ =
                    vx * terrainGroup->matrix.col0.z +
                    vy * terrainGroup->matrix.col1.z +
                    vz * terrainGroup->matrix.col2.z +
                    terrainGroup->matrix.col3.z;

                if ((terrainGroup->flags & 0x1100000) != 0) {
                    sortZ += 100000.0f; // retail 0x00efdab4
                } else {
                    sortZ += static_cast<float>(strip->sortPush);
                }

                if (terrainGroup->flags < 0) {
                    sortZ += 2000000.0f; // retail 0x00efdab0
                } else if ((rawTpageId & 0xe0000u) == 0x80000u && (rawTpageId & 0x1e000u) == 0x4000u) {
                    sortZ = 1005000.0f; // retail 0x00efdaac
                }

                drawable->sortZ = sortZ;
            }
        }
    }
}

// Retail: 0x0040beb0 | PDB: 0x0040c670
uint32_t SetupShadowInfo(OctreeSphere* sphere, uint32_t shadowMask)
{
    if (shadowMask == 0u) {
        return 0u;
    }

    const TerrainGroup* group = g_curTerrainGroup();
    const float sx = sphere->x + group->globalOffset.x;
    const float sy = sphere->y + group->globalOffset.y;
    const float sz = sphere->z + group->globalOffset.z;
    const float radius = sphere->radius;
    const float negRadius = -radius;

    const ShadowTrackerLayout* tracker = g_shadowTracker();
    uint32_t outMask = shadowMask;
    uint32_t remaining = shadowMask;

    for (int32_t i = 0; remaining != 0u; ++i, remaining >>= 1u) {
        if ((remaining & 1u) == 0u) {
            continue;
        }
        const ShadowTrackerEntry& entry = tracker->entries[i];
        const cdc::Matrix& m = entry.frustumMat;
        const float vx = m.col0.x * sx + m.col1.x * sy + m.col2.x * sz + m.col3.x;
        const float vy = m.col0.y * sx + m.col1.y * sy + m.col2.y * sz + m.col3.y;
        const float vz = m.col0.z * sx + m.col1.z * sy + m.col2.z * sz + m.col3.z;
        const float vw = m.col0.w * sx + m.col1.w * sy + m.col2.w * sz + m.col3.w;
        const float dNear = entry.nearPlaneX * sx + entry.nearPlaneY * sy + entry.nearPlaneZ * sz + entry.nearPlaneW;

        if ((entry.nearDist - radius) > vx ||
            (entry.farDist + radius) <= vx ||
            vy <= negRadius ||
            vz <= negRadius ||
            vw <= negRadius ||
            dNear <= negRadius) {
            outMask ^= (1u << i);
        }
    }

    return outMask;
}

// Retail: 0x0040bff0 | PDB: 0x0040c7b0
void DrawOctreeSphereNoClip(OctreeSphere* sphere, uint32_t lightMask, uint32_t shadowMask)
{
    if (shadowMask != 0u) {
        shadowMask = SetupShadowInfo(sphere, shadowMask);
    }
    if (lightMask != 0u) {
        lightMask = BuildLightList(sphere, lightMask);
    }

    if (sphere->numChildren == 0) {
        if (shadowMask != 0u) {
            D3DShadow_AddTerrainStrip(sphere->strip, shadowMask, g_curTerrainGroup(), g_curTerrain());
        }
        DrawTerrainStrip(sphere->strip, g_curTerrainGroup(), lightMask);
        return;
    }

    for (int32_t i = sphere->numChildren - 1; i >= 0; --i) {
        DrawOctreeSphereNoClip(sphere->children[i], lightMask, shadowMask);
    }
}

// Retail: 0x0040c090 | PDB: 0x0040c850
void DrawOctreeSphere(OctreeSphere* sphere, uint32_t lightMask, uint32_t shadowMask)
{
    const float sx = static_cast<float>(sphere->x);
    const float sy = static_cast<float>(sphere->y);
    const float sz = static_cast<float>(sphere->z);
    const float radius = static_cast<float>(sphere->radius);
    const float negRadius = -radius;

    const cdc::Vector3 fA = TransformPoint3x4(g_frustumMatA(), sx, sy, sz);
    const cdc::Vector3 fB = TransformPoint3x4(g_frustumMatB(), sx, sy, sz);

    // Reject if outside any of the 6 frustum planes
    if (fA.x <= negRadius ||
        (g_cameraFarPlane() + radius) <= fA.x ||
        fA.y <= negRadius ||
        fA.z <= negRadius ||
        fB.x <= negRadius ||
        fB.y <= negRadius) {
        return;
    }

    if (shadowMask != 0u) {
        shadowMask = SetupShadowInfo(sphere, shadowMask);
    }
    if (lightMask != 0u) {
        lightMask = BuildLightList(sphere, lightMask);
    }

    if (sphere->numChildren == 0) {
        if (shadowMask != 0u) {
            D3DShadow_AddTerrainStrip(sphere->strip, shadowMask, g_curTerrainGroup(), g_curTerrain());
        }
        DrawTerrainStrip(sphere->strip, g_curTerrainGroup(), lightMask);
        return;
    }

    // If completely inside all 6 frustum planes, switch to DrawOctreeSphereNoClip
    const bool fullyInside =
        (fA.x > radius) &&
        ((g_cameraFarPlane() - radius) > fA.x) &&
        (fA.y > radius) &&
        (fA.z > radius) &&
        (fB.x > radius) &&
        (fB.y > radius);

    if (fullyInside) {
        for (int32_t i = sphere->numChildren - 1; i >= 0; --i) {
            DrawOctreeSphereNoClip(sphere->children[i], lightMask, shadowMask);
        }
    } else {
        for (int32_t i = sphere->numChildren - 1; i >= 0; --i) {
            DrawOctreeSphere(sphere->children[i], lightMask, shadowMask);
        }
    }
}

// Retail: 0x0040c2b0 | PDB: 0x0040ca70
void DRAW_DrawTerrainGroup(Terrain* terrain, TerrainGroup* terrainGroup)
{
    uint8_t* dm = g_deviceManager();
    if (*reinterpret_cast<const uint32_t*>(dm + 0x10u) != 0u) {
        return;
    }
    if (terrainGroup->flags < 0 && dm[0x182u] == 0u) {
        return;
    }
    if (g_isNextGen() != 0) {
        return;
    }

    Call_DRAW_AnimateAndScroll(terrainGroup->octreeScrollInfo, terrainGroup->octreeAnimatedInfo);
    ClearTerrainGroupLists(terrainGroup);

    // Convert 8 float wind vectors (0x010fa1c0) to 16-bit integer table (0x00f48950, stride 8 B)
    const cdc::Vector3* windFloat = g_windVectorsFloat();
    int16_t* wind16 = g_windVectors16();
    for (int i = 0; i < 8; ++i) {
        wind16[i * 4 + 0] = static_cast<int16_t>(windFloat[i].x);
        wind16[i * 4 + 1] = static_cast<int16_t>(windFloat[i].y);
        wind16[i * 4 + 2] = static_cast<int16_t>(windFloat[i].z);
    }

    // Copy camera (or reflection) frustum matrices and displace translation by group->globalOffset
    if ((terrainGroup->flags & 0x400000) != 0) {
        g_frustumMatA() = g_reflectFrustumA();
        g_frustumMatB() = g_reflectFrustumB();
    } else {
        g_frustumMatA() = g_cameraFrustumA();
        g_frustumMatB() = g_cameraFrustumB();
    }

    const float gx = terrainGroup->globalOffset.x;
    const float gy = terrainGroup->globalOffset.y;
    const float gz = terrainGroup->globalOffset.z;

    cdc::Matrix& fA = g_frustumMatA();
    fA.col3.x += fA.col0.x * gx + fA.col1.x * gy + fA.col2.x * gz;
    fA.col3.y += fA.col0.y * gx + fA.col1.y * gy + fA.col2.y * gz;
    fA.col3.z += fA.col0.z * gx + fA.col1.z * gy + fA.col2.z * gz;

    cdc::Matrix& fB = g_frustumMatB();
    fB.col3.x += fB.col0.x * gx + fB.col1.x * gy + fB.col2.x * gz;
    fB.col3.y += fB.col0.y * gx + fB.col1.y * gy + fB.col2.y * gz;

    // Build group->matrix = wcTransform translated by globalOffset in world space
    terrainGroup->matrix = g_cameraWCTransform();
    const cdc::Vector3 displaced = TransformDir3x3(terrainGroup->matrix, terrainGroup->globalOffset);
    terrainGroup->matrix.col3.x += displaced.x;
    terrainGroup->matrix.col3.y += displaced.y;
    terrainGroup->matrix.col3.z += displaced.z;

    uint32_t shadowMask = 0u;
    if ((static_cast<uint32_t>(terrainGroup->flags) & 0x81320041u) == 0u) {
        const ShadowTrackerLayout* tracker = g_shadowTracker();
        for (int32_t i = tracker->numShadows - 1; i >= 0; --i) {
            shadowMask |= (1u << i);
        }
    }

    g_curTerrain() = terrain;
    g_curTerrainGroup() = terrainGroup;

    uint32_t lightMask = 0u;
    const TerrainDynamicLight* lights = g_dynamicLights();
    for (int i = 0; i < 16; ++i) {
        if (lights[i].enabled != 0) {
            lightMask |= (1u << i);
        }
    }

    DrawOctreeSphere(terrainGroup->octreeSphere, lightMask, shadowMask);
    FinishUpTerrainGroup(terrainGroup, terrain);
}
