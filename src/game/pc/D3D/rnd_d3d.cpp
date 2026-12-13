#include "game/pc/D3D/rnd_d3d.h"

#include "cdc/runtime/cdcRender/pc/shared/PCDeviceManager.h"
#include "game/pc/D3D/d3dterrain.h"
#include "game/pc/D3D/d3dtextr.h"
#include "game/pc/gamewindow.h"
#include "game/pc/shaders/boneshader.h"
#include "game/pc/shaders/dofshader.h"
#include "game/pc/shaders/lineshader.h"

#include <cstring>
#include <new>

namespace {

struct RndD3DVertexElement9 {
    uint16_t stream;
    uint16_t offset;
    uint8_t type;
    uint8_t method;
    uint8_t usage;
    uint8_t usageIndex;
};
static_assert(sizeof(RndD3DVertexElement9) == 8, "RndD3DVertexElement9 size mismatch");

// Retail 0x00f12744: BONEVERTEX declaration (stride 0x18)
static const RndD3DVertexElement9 kBoneVertexDecl[] = {
    { 0, 0x00, 2, 0, 0,  0 }, // FLOAT3 POSITION0
    { 0, 0x0c, 4, 0, 10, 0 }, // D3DCOLOR COLOR0
    { 0, 0x10, 1, 0, 5,  0 }, // FLOAT2 TEXCOORD0
    { 255, 0, 17, 0, 0,  0 }, // D3DDECL_END()
};

// Retail 0x00f12764: SHADOWVERTEX declaration (stride 0x20)
static const RndD3DVertexElement9 kShadowVertexDecl[] = {
    { 0, 0x00, 2, 0, 0,  0 }, // FLOAT3 POSITION0
    { 0, 0x0c, 4, 0, 10, 0 }, // D3DCOLOR COLOR0
    { 0, 0x10, 3, 0, 5,  0 }, // FLOAT4 TEXCOORD0
    { 255, 0, 17, 0, 0,  0 }, // D3DDECL_END()
};

// Retail 0x00f12784: LineVertex16 declaration (stride 0x10)
static const RndD3DVertexElement9 kLineVertexDecl[] = {
    { 0, 0x00, 2, 0, 0,  0 }, // FLOAT3 POSITION0
    { 0, 0x0c, 4, 0, 10, 0 }, // D3DCOLOR COLOR0
    { 255, 0, 17, 0, 0,  0 }, // D3DDECL_END()
};

struct RndIndexBufferLayout {
    void* vtable;        // +0x00
    uint32_t pad04;      // +0x04
    uint16_t* dataPtr;   // +0x08 (returned by 0x004219e0)
    uint32_t startIndex; // +0x0c
};

struct RndDynamicVBLayout {
    void* vtable;       // +0x00
    uint32_t pad04;     // +0x04
    void* dataPtr;      // +0x08
    uint32_t pad0C;     // +0x0c
    uint32_t pad10;     // +0x10
    uint32_t numVerts;  // +0x14
};

struct RndRenderTargetLayout {
    uint8_t pad00[0x10];
    uint32_t width;      // +0x10
    uint32_t height;     // +0x14
    uint8_t pad18[0x10];
    uint32_t vpX;        // +0x28
    uint32_t vpY;        // +0x2c
    uint32_t vpW;        // +0x30
    uint32_t vpH;        // +0x34
    float minZ;          // +0x38
    float maxZ;          // +0x3c
    uint8_t pad40;       // +0x40
};

static constexpr float kDepthBiasEps = 9.5367431640625e-07f; // retail 0x00f12740 (2^-20)
static constexpr float kInv255 = 0.003921568859368563f;      // retail 0x00efda94
static constexpr float kProjInvX = 0.001953125f;             // retail 0x00efd574 (1/512)
static constexpr float kProjInvY = 0.0022321429569274187f;   // retail 0x00efd570 (1/448)

static inline float ClampFloat(float v, float lo, float hi)
{
    if (v > hi) {
        return hi;
    }
    if (v < lo) {
        return lo;
    }
    return v;
}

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

#ifdef TRL_USE_RETAIL_GLOBALS
static inline float g_projectionDistance() { return *reinterpret_cast<const float*>(0x00f11c4cu); }
static inline uint8_t* g_displaySettings() { return reinterpret_cast<uint8_t*>(0x00f11f48u); }
static inline bool g_shadowsEnabled() { return *reinterpret_cast<const uint8_t*>(0x00f11f56u) != 0; }
static inline uint8_t& g_texScrollIsZero() { return *reinterpret_cast<uint8_t*>(0x00f1279cu); }
static inline void* g_drawableSortKeyPtr() { return reinterpret_cast<void*>(0x00f127a4u); }
static inline SimpleDrawableHashList& g_simpleHashList() { return *reinterpret_cast<SimpleDrawableHashList*>(0x00f127a8u); }
static inline void*& g_hwnd() { return *reinterpret_cast<void**>(0x00f40558u); }
static inline uint32_t& g_fogColor() { return *reinterpret_cast<uint32_t*>(0x010023a0u); }
static inline int32_t& g_hasSSE() { return *reinterpret_cast<int32_t*>(0x010023a4u); }
static inline uint32_t& g_bgColor() { return *reinterpret_cast<uint32_t*>(0x010023a8u); }
static inline int32_t& g_hasMMX() { return *reinterpret_cast<int32_t*>(0x010023acu); }
static inline float& g_fogNear() { return *reinterpret_cast<float*>(0x010023b0u); }
static inline float& g_fogFar() { return *reinterpret_cast<float*>(0x010023b4u); }
static inline uint32_t& g_fogSentinel() { return *reinterpret_cast<uint32_t*>(0x010023b8u); }
static inline uint32_t& g_backbufferHeight() { return *reinterpret_cast<uint32_t*>(0x010023bcu); }
static inline uint32_t& g_backbufferWidth() { return *reinterpret_cast<uint32_t*>(0x010023c0u); }
static inline cdc::PCDrawableList** g_drawLists() { return reinterpret_cast<cdc::PCDrawableList**>(0x010023c4u); }
static inline cdc::PCVertexShader*& g_boneShader() { return *reinterpret_cast<cdc::PCVertexShader**>(0x010023fcu); }
static inline cdc::PCVertexShader*& g_dofShader() { return *reinterpret_cast<cdc::PCVertexShader**>(0x01002400u); }
static inline cdc::PCVertexShader*& g_lineShader() { return *reinterpret_cast<cdc::PCVertexShader**>(0x01002408u); }
static inline uint32_t& g_numDrawables() { return *reinterpret_cast<uint32_t*>(0x0100240cu); }
static inline cdc::PCDeviceTexture*& g_shadowTex() { return *reinterpret_cast<cdc::PCDeviceTexture**>(0x01002410u); }
static inline D3DTransientHeap*& g_frameHeap() { return *reinterpret_cast<D3DTransientHeap**>(0x01002414u); }
static inline cdc::PCDeviceTexture*& g_reflectTex() { return *reinterpret_cast<cdc::PCDeviceTexture**>(0x01002418u); }
static inline void*& g_reflectDepth() { return *reinterpret_cast<void**>(0x0100241cu); }
static inline cdc::PCDeviceTexture*& g_backbufferCopyTex() { return *reinterpret_cast<cdc::PCDeviceTexture**>(0x01002420u); }
static inline void*& g_mainViewport() { return *reinterpret_cast<void**>(0x01002424u); }
static inline int32_t& g_isNextGen() { return *reinterpret_cast<int32_t*>(0x01002428u); }
static inline int32_t& g_inScene() { return *reinterpret_cast<int32_t*>(0x01002434u); }
static inline void*& g_boneVBPool() { return *reinterpret_cast<void**>(0x01002438u); }
static inline void*& g_shadowVBPool() { return *reinterpret_cast<void**>(0x0100243cu); }
static inline cdc::PCVertexFormat*& g_boneFmt() { return *reinterpret_cast<cdc::PCVertexFormat**>(0x01002440u); }
static inline cdc::PCVertexFormat*& g_shadowFmt() { return *reinterpret_cast<cdc::PCVertexFormat**>(0x01002444u); }
static inline cdc::PCVertexFormat*& g_lineFmt() { return *reinterpret_cast<cdc::PCVertexFormat**>(0x01002448u); }
static inline cdc::PCDynamicVertexBuffer*& g_curVB() { return *reinterpret_cast<cdc::PCDynamicVertexBuffer**>(0x0100244cu); }
static inline cdc::PCIndexPool*& g_indexPool() { return *reinterpret_cast<cdc::PCIndexPool**>(0x01002450u); }
static inline void*& g_lineVBPool() { return *reinterpret_cast<void**>(0x01002454u); }
static inline void*& g_lineVBHandle() { return *reinterpret_cast<void**>(0x01002458u); }
static inline void*& g_deviceCallback() { return *reinterpret_cast<void**>(0x0100245cu); }
static inline SimpleDrawable*& g_lastHUDDrawable() { return *reinterpret_cast<SimpleDrawable**>(0x01002460u); }
static inline uint32_t& g_backbufferCopyCount() { return *reinterpret_cast<uint32_t*>(0x01002464u); }
static inline cdc::Matrix& g_projMatrix() { return *reinterpret_cast<cdc::Matrix*>(0x01002470u); }
static inline uint32_t& g_waterReflectionUsed() { return *reinterpret_cast<uint32_t*>(0x010c091cu); }
static inline const cdc::Vector3* g_windVectorsFloat() { return reinterpret_cast<const cdc::Vector3*>(0x010fa1c0u); }
static inline uint8_t* g_deviceManager() { return *reinterpret_cast<uint8_t**>(0x01392d58u); }

static inline void Call_StateSetVSConstF(void* stateMgr, uint32_t reg, const float* data, uint32_t count)
{
    reinterpret_cast<void (__thiscall*)(void*, uint32_t, const float*, uint32_t)>(0x00ecb6f0u)(stateMgr, reg, data, count);
}
static inline void Call_StateSetIndices(void* stateMgr, cdc::PCIndexBuffer* ib)
{
    reinterpret_cast<void (__thiscall*)(void*, cdc::PCIndexBuffer*)>(0x00ecb1c0u)(stateMgr, ib);
}
static inline void Call_StateSetVertexBuffer(void* stateMgr, cdc::PCDynamicVertexBuffer* vb, cdc::PCVertexFormat* fmt)
{
    reinterpret_cast<void (__thiscall*)(void*, cdc::PCDynamicVertexBuffer*, cdc::PCVertexFormat*)>(0x00ecb630u)(stateMgr, vb, fmt);
}
static inline void Call_StateSetVertexShader(void* stateMgr, cdc::PCVertexShader* vs)
{
    reinterpret_cast<void (__thiscall*)(void*, cdc::PCVertexShader*)>(0x00ecb710u)(stateMgr, vs);
}
static inline void Call_StateSetPixelShader(void* stateMgr, void* ps)
{
    reinterpret_cast<void (__thiscall*)(void*, void*)>(0x00ecc0d0u)(stateMgr, ps);
}
static inline void Call_StateSetTexture(void* stateMgr, uint32_t stage, void* tex)
{
    reinterpret_cast<void (__thiscall*)(void*, uint32_t, void*)>(0x00ecc9a0u)(stateMgr, stage, tex);
}
static inline void Call_StateSetRenderState(void* stateMgr, uint32_t state, uint32_t val)
{
    reinterpret_cast<void (__thiscall*)(void*, uint32_t, uint32_t)>(0x0040e0d0u)(stateMgr, state, val);
}
static inline void Call_StateResetVertexCache(void* stateMgr)
{
    reinterpret_cast<void (__thiscall*)(void*)>(0x00ecbe10u)(stateMgr);
    reinterpret_cast<void (__thiscall*)(void*)>(0x00ecb440u)(stateMgr);
}
static inline void Call_StateSetVertexFormatNull(void* stateMgr, uint32_t arg)
{
    reinterpret_cast<void (__thiscall*)(void*, uint32_t)>(0x00ecb200u)(stateMgr, arg);
}
static inline cdc::PCIndexBuffer* Call_CreateBinIndexBuffer(cdc::PCIndexPool* pool, uint32_t count)
{
    return reinterpret_cast<cdc::PCIndexBuffer* (__thiscall*)(cdc::PCIndexPool*, uint32_t)>(0x00ec9a90u)(pool, count);
}
static inline void Call_AddDrawable(cdc::PCDrawableList* list, void* drawable)
{
    void** vtbl = *reinterpret_cast<void***>(list);
    reinterpret_cast<void (__thiscall*)(cdc::PCDrawableList*, void*)>(vtbl[0])(list, drawable);
}
static inline void Call_DrawListSort(cdc::PCDrawableList* list)
{
    reinterpret_cast<void (__thiscall*)(cdc::PCDrawableList*)>(0x00ec9420u)(list);
}
static inline void Call_DrawListSortPass(cdc::PCDrawableList* list, uint32_t pass)
{
    reinterpret_cast<void (__thiscall*)(cdc::PCDrawableList*, uint32_t)>(0x00ec93f0u)(list, pass);
}
static inline void Call_DrawListDraw(cdc::PCDrawableList* list, uint32_t pass, void* prevPtr)
{
    reinterpret_cast<void (__thiscall*)(cdc::PCDrawableList*, uint32_t, void*)>(0x00ec9000u)(list, pass, prevPtr);
}
static inline void Call_CopySurface(uint8_t* dm, void* src, void* srcRect, void* dst, void* dstRect)
{
    reinterpret_cast<void (__thiscall*)(uint8_t*, void*, void*, void*, void*)>(0x00ec5250u)(dm, src, srcRect, dst, dstRect);
}
static inline cdc::PCDynamicVertexBuffer* Call_VBPoolAlloc(void* pool, uint32_t count, int* outBase)
{
    return reinterpret_cast<cdc::PCDynamicVertexBuffer* (__thiscall*)(void*, uint32_t, int*)>(0x00ecdb30u)(pool, count, outBase);
}
static inline void Call_VBPoolReturn(void* pool, uint32_t count, cdc::PCDynamicVertexBuffer* vb)
{
    reinterpret_cast<void (__thiscall*)(void*, uint32_t, cdc::PCDynamicVertexBuffer*)>(0x00ecd830u)(pool, count, vb);
}
static inline void* Call_LineVBPoolAlloc(void* pool, uint32_t count)
{
    return reinterpret_cast<void* (__thiscall*)(void*, uint32_t)>(0x00ec9ec0u)(pool, count);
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
static inline void Call_DeviceSetTextureStageState(void* d3dDevice, uint32_t stage, uint32_t type, uint32_t val)
{
    void** vtbl = *reinterpret_cast<void***>(d3dDevice);
    reinterpret_cast<int (__stdcall*)(void*, uint32_t, uint32_t, uint32_t)>(vtbl[0x10cu / 4u])(d3dDevice, stage, type, val);
}
static inline void Call_DeviceClear(void* d3dDevice, uint32_t flags, uint32_t color, float z, uint32_t stencil)
{
    void** vtbl = *reinterpret_cast<void***>(d3dDevice);
    reinterpret_cast<int (__stdcall*)(void*, uint32_t, void*, uint32_t, uint32_t, float, uint32_t)>(vtbl[0xacu / 4u])(
        d3dDevice, 0u, nullptr, flags, color, z, stencil);
}
static inline void Call_RTApplyViewport(RndRenderTargetLayout* rt)
{
    reinterpret_cast<void (__thiscall*)(RndRenderTargetLayout*)>(0x00eca470u)(rt);
}
static inline void Call_RTClear(RndRenderTargetLayout* rt, uint32_t color)
{
    reinterpret_cast<void (__thiscall*)(RndRenderTargetLayout*, uint32_t)>(0x00eca440u)(rt, color);
}
static inline void Call_DMSetRenderTarget(uint8_t* dm, void* rt)
{
    reinterpret_cast<void (__thiscall*)(uint8_t*, void*)>(0x00ec54b0u)(dm, rt);
}
static inline void Call_DMSetDepthBuffer(uint8_t* dm, void* db)
{
    reinterpret_cast<void (__thiscall*)(uint8_t*, void*)>(0x00ec5510u)(dm, db);
}
static inline void Call_DMPushRenderTarget(uint8_t* dm)
{
    reinterpret_cast<void (__thiscall*)(void*, void*)>(0x005e32c0u)(dm + 0x1f4u, dm + 0x1e4u);
}
static inline void Call_DMPopRenderTarget(uint8_t* dm)
{
    reinterpret_cast<void (__thiscall*)(uint8_t*)>(0x00415e60u)(dm);
}
static inline void Call_FatalError(const char* msg)
{
    reinterpret_cast<void (*)(const char*)>(0x005d9c30u)(msg);
}
static inline uint8_t* Call_GetPCRD()
{
    return reinterpret_cast<uint8_t* (*)()>(0x00418730u)();
}
static inline cdc::PCDrawableList* Call_GetDOFList()
{
    return reinterpret_cast<cdc::PCDrawableList* (*)()>(0x00418740u)();
}
static inline void Call_EffectMgrBeginScene(void* effMgr)
{
    reinterpret_cast<void (__thiscall*)(void*)>(0x00617fa0u)(effMgr);
}
static inline void Call_EffectMgrPrepareDOF(void* effMgr, cdc::PCDrawableList* dofList)
{
    reinterpret_cast<void (__thiscall*)(void*, cdc::PCDrawableList*)>(0x006180a0u)(effMgr, dofList);
}
static inline void Call_EffectMgrEndScene(void* effMgr, void* mainViewport)
{
    reinterpret_cast<void (__thiscall*)(void*, void*)>(0x006180c0u)(effMgr, mainViewport);
}
static inline void* Call_AllocTempRenderTexture(void* effMgr)
{
    uint8_t* cache = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(effMgr) + 0x5cu);
    if (cache == nullptr) {
        return nullptr;
    }
    const uint32_t halfW = (*reinterpret_cast<const uint32_t*>(cache + 0x00u)) >> 1;
    const uint32_t halfH = (*reinterpret_cast<const uint32_t*>(cache + 0x04u)) >> 1;
    return reinterpret_cast<void* (__thiscall*)(void*, uint32_t, uint32_t)>(0x00ec25f0u)(cache, halfW, halfH);
}
static inline void Call_ReleaseDeviceTexture(void* tex)
{
    void** vtbl = *reinterpret_cast<void***>(tex);
    reinterpret_cast<void (__thiscall*)(void*)>(vtbl[6])(tex);
}
static inline void Call_RenderLayerBeginFrame()
{
    reinterpret_cast<void (*)()>(0x004186b0u)();
}
static inline void Call_RenderLayerEndFrame()
{
    reinterpret_cast<void (*)()>(0x00418700u)();
}
static inline void Call_RenderLayerSetupViewport()
{
    reinterpret_cast<void (*)()>(0x00419b70u)();
}
static inline void Call_RenderLayerRenderReflection()
{
    reinterpret_cast<void (*)()>(0x00419f20u)();
}
static inline void Call_RenderLayerBeginScene()
{
    reinterpret_cast<void (*)()>(0x00418d60u)();
}
static inline void Call_RenderLayerEndScene()
{
    reinterpret_cast<void (*)()>(0x00418d80u)();
}
static inline void Call_RenderLayerCreate(void* hwnd)
{
    reinterpret_cast<void (*)(void*)>(0x004193b0u)(hwnd);
}
static inline void Call_RenderLayerDestroy()
{
    reinterpret_cast<void (*)()>(0x00419740u)();
}
static inline void Call_PrevGenUnlockBuffers()
{
    uint8_t* vp = static_cast<uint8_t*>(g_boneVBPool());
    if (vp) {
        void* vb = *reinterpret_cast<void**>(vp + 8);
        void** vtbl = *reinterpret_cast<void***>(vb);
        reinterpret_cast<void (__thiscall*)(void*)>(vtbl[4])(vb);
    }
    uint8_t* sp = static_cast<uint8_t*>(g_shadowVBPool());
    if (sp) {
        void* vb = *reinterpret_cast<void**>(sp + 8);
        void** vtbl = *reinterpret_cast<void***>(vb);
        reinterpret_cast<void (__thiscall*)(void*)>(vtbl[4])(vb);
    }
    if (g_lineVBPool()) {
        reinterpret_cast<void (__thiscall*)(void*)>(0x00ec9e60u)(g_lineVBPool());
    }
    if (g_indexPool()) {
        reinterpret_cast<void (__thiscall*)(cdc::PCIndexPool*)>(0x00ec9770u)(g_indexPool());
    }
}
static inline void Call_LineVBFlush()
{
    if (g_lineVBPool()) {
        reinterpret_cast<void (__thiscall*)(void*, void*)>(0x00ec9dd0u)(g_lineVBPool(), g_lineVBHandle());
    }
}
static inline void Call_PrevGenBeginFramePools()
{
    uint8_t* vp = static_cast<uint8_t*>(g_boneVBPool());
    if (vp) {
        void* vb = *reinterpret_cast<void**>(vp + 8);
        void** vtbl = *reinterpret_cast<void***>(vb);
        reinterpret_cast<void (__thiscall*)(void*)>(vtbl[3])(vb);
        *reinterpret_cast<uint32_t*>(vp + 0x10) = 0;
        *reinterpret_cast<uint32_t*>(vp + 0x14) = 0;
        *reinterpret_cast<uint32_t*>(vp + 0x18) = 0;
    }
    uint8_t* sp = static_cast<uint8_t*>(g_shadowVBPool());
    if (sp) {
        void* vb = *reinterpret_cast<void**>(sp + 8);
        void** vtbl = *reinterpret_cast<void***>(vb);
        reinterpret_cast<void (__thiscall*)(void*)>(vtbl[3])(vb);
        *reinterpret_cast<uint32_t*>(sp + 0x10) = 0;
        *reinterpret_cast<uint32_t*>(sp + 0x14) = 0;
        *reinterpret_cast<uint32_t*>(sp + 0x18) = 0;
    }
    if (g_lineVBPool()) {
        reinterpret_cast<void (__thiscall*)(void*)>(0x00ec9e40u)(g_lineVBPool());
        g_lineVBHandle() = reinterpret_cast<void* (__thiscall*)(void*)>(0x00ec9e70u)(g_lineVBPool());
    }
}
static inline void Call_PrevGenInitResources()
{
    reinterpret_cast<void (*)()>(0x00414210u)();
}
static inline void Call_PrevGenShutdownResources()
{
    reinterpret_cast<void (*)()>(0x00414a70u)();
}
#else
static float s_projectionDistance = 512.0f;
static uint8_t s_displaySettings[64] = {};
static uint8_t s_shadowsEnabled = 1;
static uint8_t s_texScrollIsZero = 1;
static uint32_t s_drawableSortKey = 0;
static SimpleDrawable* s_simpleHashSlots[256] = {};
static SimpleDrawableHashList s_simpleHashList = { s_simpleHashSlots, 255u, 256u };
static void* s_hwnd = nullptr;
static uint32_t s_fogColor = 0;
static int32_t s_hasSSE = 0;
static uint32_t s_bgColor = 0;
static int32_t s_hasMMX = 0;
static float s_fogNear = 0.0f;
static float s_fogFar = 0.0f;
static uint32_t s_fogSentinel = 0;
static uint32_t s_backbufferHeight = 480;
static uint32_t s_backbufferWidth = 640;
static D3DDrawableList s_drawListStorage[14] = {};
static cdc::PCDrawableList* s_drawLists[14] = {
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[0]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[1]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[2]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[3]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[4]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[5]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[6]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[7]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[8]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[9]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[10]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[11]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[12]),
    reinterpret_cast<cdc::PCDrawableList*>(&s_drawListStorage[13])
};
static cdc::PCVertexShader* s_boneShader = nullptr;
static cdc::PCVertexShader* s_dofShader = nullptr;
static cdc::PCVertexShader* s_lineShader = nullptr;
static uint32_t s_numDrawables = 0;
static cdc::PCDeviceTexture* s_shadowTex = nullptr;
static uint8_t s_frameHeapBuf[8192] = {};
static D3DTransientHeap s_frameHeapObj = { s_frameHeapBuf, sizeof(s_frameHeapBuf), 0u };
static D3DTransientHeap* s_frameHeap = &s_frameHeapObj;
static cdc::PCDeviceTexture* s_reflectTex = nullptr;
static void* s_reflectDepth = nullptr;
static cdc::PCDeviceTexture* s_backbufferCopyTex = nullptr;
static void* s_mainViewport = nullptr;
static int32_t s_isNextGen = 0;
static int32_t s_inScene = 0;
static void* s_boneVBPool = nullptr;
static void* s_shadowVBPool = nullptr;
static cdc::PCVertexFormat* s_boneFmt = nullptr;
static cdc::PCVertexFormat* s_shadowFmt = nullptr;
static cdc::PCVertexFormat* s_lineFmt = nullptr;
static cdc::PCDynamicVertexBuffer* s_curVB = nullptr;
static cdc::PCIndexPool* s_indexPool = nullptr;
static void* s_lineVBPool = nullptr;
static void* s_lineVBHandle = nullptr;
static void* s_deviceCallback = nullptr;
static SimpleDrawable* s_lastHUDDrawable = nullptr;
static uint32_t s_backbufferCopyCount = 0;
static cdc::Matrix s_projMatrix = {};
static uint32_t s_waterReflectionUsed = 0;
static cdc::Vector3 s_windVectorsFloat[8] = {};
static uint8_t s_dummyDeviceManager[0x400] = {};

static inline float g_projectionDistance() { return s_projectionDistance; }
static inline uint8_t* g_displaySettings() { return s_displaySettings; }
static inline bool g_shadowsEnabled() { return s_shadowsEnabled != 0; }
static inline uint8_t& g_texScrollIsZero() { return s_texScrollIsZero; }
static inline void* g_drawableSortKeyPtr() { return &s_drawableSortKey; }
static inline SimpleDrawableHashList& g_simpleHashList() { return s_simpleHashList; }
static inline void*& g_hwnd() { return s_hwnd; }
static inline uint32_t& g_fogColor() { return s_fogColor; }
static inline int32_t& g_hasSSE() { return s_hasSSE; }
static inline uint32_t& g_bgColor() { return s_bgColor; }
static inline int32_t& g_hasMMX() { return s_hasMMX; }
static inline float& g_fogNear() { return s_fogNear; }
static inline float& g_fogFar() { return s_fogFar; }
static inline uint32_t& g_fogSentinel() { return s_fogSentinel; }
static inline uint32_t& g_backbufferHeight() { return s_backbufferHeight; }
static inline uint32_t& g_backbufferWidth() { return s_backbufferWidth; }
static inline cdc::PCDrawableList** g_drawLists() { return s_drawLists; }
static inline cdc::PCVertexShader*& g_boneShader() { return s_boneShader; }
static inline cdc::PCVertexShader*& g_dofShader() { return s_dofShader; }
static inline cdc::PCVertexShader*& g_lineShader() { return s_lineShader; }
static inline uint32_t& g_numDrawables() { return s_numDrawables; }
static inline cdc::PCDeviceTexture*& g_shadowTex() { return s_shadowTex; }
static inline D3DTransientHeap*& g_frameHeap() { return s_frameHeap; }
static inline cdc::PCDeviceTexture*& g_reflectTex() { return s_reflectTex; }
static inline void*& g_reflectDepth() { return s_reflectDepth; }
static inline cdc::PCDeviceTexture*& g_backbufferCopyTex() { return s_backbufferCopyTex; }
static inline void*& g_mainViewport() { return s_mainViewport; }
static inline int32_t& g_isNextGen() { return s_isNextGen; }
static inline int32_t& g_inScene() { return s_inScene; }
static inline void*& g_boneVBPool() { return s_boneVBPool; }
static inline void*& g_shadowVBPool() { return s_shadowVBPool; }
static inline cdc::PCVertexFormat*& g_boneFmt() { return s_boneFmt; }
static inline cdc::PCVertexFormat*& g_shadowFmt() { return s_shadowFmt; }
static inline cdc::PCVertexFormat*& g_lineFmt() { return s_lineFmt; }
static inline cdc::PCDynamicVertexBuffer*& g_curVB() { return s_curVB; }
static inline cdc::PCIndexPool*& g_indexPool() { return s_indexPool; }
static inline void*& g_lineVBPool() { return s_lineVBPool; }
static inline void*& g_lineVBHandle() { return s_lineVBHandle; }
static inline void*& g_deviceCallback() { return s_deviceCallback; }
static inline SimpleDrawable*& g_lastHUDDrawable() { return s_lastHUDDrawable; }
static inline uint32_t& g_backbufferCopyCount() { return s_backbufferCopyCount; }
static inline cdc::Matrix& g_projMatrix() { return s_projMatrix; }
static inline uint32_t& g_waterReflectionUsed() { return s_waterReflectionUsed; }
static inline const cdc::Vector3* g_windVectorsFloat() { return s_windVectorsFloat; }
static inline uint8_t* g_deviceManager() { return s_dummyDeviceManager; }

static inline void Call_StateSetVSConstF(void*, uint32_t, const float*, uint32_t) {}
static inline void Call_StateSetIndices(void*, cdc::PCIndexBuffer*) {}
static inline void Call_StateSetVertexBuffer(void*, cdc::PCDynamicVertexBuffer*, cdc::PCVertexFormat*) {}
static inline void Call_StateSetVertexShader(void*, cdc::PCVertexShader*) {}
static inline void Call_StateSetPixelShader(void*, void*) {}
static inline void Call_StateSetTexture(void*, uint32_t, void*) {}
static inline void Call_StateSetRenderState(void*, uint32_t, uint32_t) {}
static inline void Call_StateResetVertexCache(void*) {}
static inline void Call_StateSetVertexFormatNull(void*, uint32_t) {}
static inline cdc::PCIndexBuffer* Call_CreateBinIndexBuffer(cdc::PCIndexPool*, uint32_t) { return nullptr; }
static inline void Call_AddDrawable(cdc::PCDrawableList*, void*) {}
static inline void Call_DrawListSort(cdc::PCDrawableList*) {}
static inline void Call_DrawListSortPass(cdc::PCDrawableList*, uint32_t) {}
static inline void Call_DrawListDraw(cdc::PCDrawableList*, uint32_t, void*) {}
static inline void Call_CopySurface(uint8_t*, void*, void*, void*, void*) {}
static inline cdc::PCDynamicVertexBuffer* Call_VBPoolAlloc(void*, uint32_t, int* outBase)
{
    if (outBase) {
        *outBase = 0;
    }
    return nullptr;
}
static inline void Call_VBPoolReturn(void*, uint32_t, cdc::PCDynamicVertexBuffer*) {}
static inline void* Call_LineVBPoolAlloc(void*, uint32_t) { return nullptr; }
static inline void Call_DrawIndexedPrimitiveCapped(void*, uint32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t) {}
static inline void Call_DrawIndexedPrimitiveDirect(void*, uint32_t, int32_t, uint32_t, uint32_t, uint32_t, uint32_t) {}
static inline void Call_DeviceSetTextureStageState(void*, uint32_t, uint32_t, uint32_t) {}
static inline void Call_DeviceClear(void*, uint32_t, uint32_t, float, uint32_t) {}
static inline void Call_RTApplyViewport(RndRenderTargetLayout*) {}
static inline void Call_RTClear(RndRenderTargetLayout*, uint32_t) {}
static inline void Call_DMSetRenderTarget(uint8_t*, void*) {}
static inline void Call_DMSetDepthBuffer(uint8_t*, void*) {}
static inline void Call_DMPushRenderTarget(uint8_t*) {}
static inline void Call_DMPopRenderTarget(uint8_t*) {}
static inline void Call_FatalError(const char*) {}
static inline uint8_t* Call_GetPCRD() { return nullptr; }
static inline cdc::PCDrawableList* Call_GetDOFList() { return nullptr; }
static inline void Call_EffectMgrBeginScene(void*) {}
static inline void Call_EffectMgrPrepareDOF(void*, cdc::PCDrawableList*) {}
static inline void Call_EffectMgrEndScene(void*, void*) {}
static inline void* Call_AllocTempRenderTexture(void*) { return nullptr; }
static inline void Call_ReleaseDeviceTexture(void*) {}
static inline void Call_RenderLayerBeginFrame() {}
static inline void Call_RenderLayerEndFrame() {}
static inline void Call_RenderLayerSetupViewport() {}
static inline void Call_RenderLayerRenderReflection() {}
static inline void Call_RenderLayerBeginScene() {}
static inline void Call_RenderLayerEndScene() {}
static inline void Call_RenderLayerCreate(void*) {}
static inline void Call_RenderLayerDestroy() {}
static inline void Call_PrevGenUnlockBuffers() {}
static inline void Call_LineVBFlush() {}
static inline void Call_PrevGenBeginFramePools() {}
static inline void Call_PrevGenInitResources() {}
static inline void Call_PrevGenShutdownResources() {}
#endif

static inline void SetRenderTargetDepthRange(RndRenderTargetLayout* rt, float minZ, float maxZ)
{
    if (!rt) {
        return;
    }
    rt->minZ = ClampFloat(minZ, 0.0f, 1.0f);
    rt->maxZ = ClampFloat(maxZ, minZ, 1.0f);
    Call_RTApplyViewport(rt);
}

static inline void SetRenderTargetViewport(RndRenderTargetLayout* rt, float x, float y, float w, float h)
{
    if (!rt) {
        return;
    }
    const float cx = ClampFloat(x, 0.0f, 1.0f);
    const float cy = ClampFloat(y, 0.0f, 1.0f);
    const float cw = ClampFloat(w, 0.0f, 1.0f - cx);
    const float ch = ClampFloat(h, 0.0f, 1.0f - cy);
    rt->vpX = static_cast<uint32_t>(static_cast<float>(rt->width) * cx);
    rt->vpY = static_cast<uint32_t>(static_cast<float>(rt->height) * cy);
    rt->vpW = static_cast<uint32_t>(static_cast<float>(rt->width) * cw);
    rt->vpH = static_cast<uint32_t>(static_cast<float>(rt->height) * ch);
    Call_RTApplyViewport(rt);
}

static inline void SetVertexConstantMatrix4x4(void* stateMgr, uint32_t reg, const cdc::Matrix& mat)
{
    const float* m = &mat.col0.x;
    float transposed[16] = {
        m[0], m[4], m[8],  m[12],
        m[1], m[5], m[9],  m[13],
        m[2], m[6], m[10], m[14],
        m[3], m[7], m[11], m[15]
    };
    Call_StateSetVSConstF(stateMgr, reg, transposed, 4u);
}

static inline void* AllocFromFrameHeap(uint32_t size)
{
    D3DTransientHeap* heap = g_frameHeap();
    if (heap->offset + size > heap->capacity) {
        Call_FatalError("Out of transient heap space!");
        return nullptr;
    }
    void* mem = heap->base + heap->offset;
    heap->offset += size;
    return mem;
}

static inline SimpleDrawable* NewSimpleDrawable(
    uint32_t tpageId,
    cdc::PCDrawableList* drawList,
    cdc::PCDynamicVertexBuffer* vb,
    cdc::PCIndexPool* indexPool,
    float sortZ,
    float texScrollOffset)
{
    void* mem = AllocFromFrameHeap(sizeof(SimpleDrawable));
    if (!mem) {
        return nullptr;
    }
    SimpleDrawable* d = new (mem) SimpleDrawable();
    d->sortKeyPtr = g_drawableSortKeyPtr();
    d->sortZ = sortZ;
    d->tpageId = tpageId;
    d->indexBuffer = nullptr;
    d->vb = vb;
    d->indexPool = indexPool;
    d->numIndices = 0u;
    d->drawList = drawList;
    d->texScrollOffset = texScrollOffset;
    d->zBias = 0.0f;
    d->capacity = 0u;
    return d;
}

} // namespace

// Retail: 0x004136a0 | PDB: 0x00412a90
void SimpleDrawable::InitAddToRenderList(uint32_t indexCount)
{
    indexBuffer = Call_CreateBinIndexBuffer(indexPool, indexCount);
    Call_AddDrawable(drawList, this);
    ++g_numDrawables();
}

// Retail: 0x004136d0 | PDB: 0x00412ac0
bool SimpleDrawable::Compare(uint32_t pass, D3DSimpleDrawableBase* otherBase)
{
    (void)pass;
    const SimpleDrawable* other = static_cast<const SimpleDrawable*>(otherBase);
    if (vb != other->vb) {
        if (vb < other->vb) {
            return true;
        }
        if (vb > other->vb) {
            return false;
        }
    }
    if (indexBuffer != other->indexBuffer) {
        if (indexBuffer < other->indexBuffer) {
            return true;
        }
        if (indexBuffer > other->indexBuffer) {
            return false;
        }
    }
    if (tpageId != other->tpageId) {
        return tpageId < other->tpageId;
    }
    if (texScrollOffset != other->texScrollOffset) {
        return texScrollOffset < other->texScrollOffset;
    }
    return this < other;
}

// Retail: 0x004156a0 | PDB: 0x00414af0 (BasicDrawable::Draw)
void SimpleDrawable::Draw(uint32_t pass, D3DSimpleDrawableBase* prev)
{
    if (pass == 0x1000u && (tpageId & 0x20000u) != 0u) {
        return;
    }

    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetIndices(stateMgr, indexBuffer);
    Call_StateSetVertexBuffer(stateMgr, vb, nullptr);
    Call_StateSetVertexShader(stateMgr, (pass == 0x1000u) ? g_dofShader() : g_boneShader());

    const SimpleDrawable* prevSimple = nullptr;
    if (prev != nullptr && *reinterpret_cast<void**>(prev) == *reinterpret_cast<void**>(this)) {
        prevSimple = static_cast<const SimpleDrawable*>(prev);
    }

    if (prevSimple == nullptr || prevSimple->zBias != zBias) {
        D3D_ActivateMatrix(zBias);
    }
    if (prevSimple == nullptr || prevSimple->texScrollOffset != texScrollOffset) {
        D3D_SetTextureScroll(texScrollOffset);
    }

    if (numIndices == 0u) {
        return;
    }
    void* d3dDevice = *reinterpret_cast<void**>(dm + 0x20u);
    if (d3dDevice == nullptr) {
        return;
    }

    if (pass != 0x1000u) {
        D3DTEX_SetTPageStateCached(tpageId);
    }

    const RndIndexBufferLayout* ib = reinterpret_cast<const RndIndexBufferLayout*>(indexBuffer);
    const uint32_t startIndex = (ib != nullptr) ? ib->startIndex : 0u;
    const uint32_t primCount = numIndices / 3u;
    const uint32_t maxVerts = (pass == 0x20u) ? 0x4000u : 0x5555u;
    const uint32_t capsFlags = *reinterpret_cast<const uint32_t*>(dm + 0x1dcu);

    if ((capsFlags & 0x20u) != 0u) {
        Call_DrawIndexedPrimitiveCapped(d3dDevice, 4u, 0, 0u, maxVerts, startIndex, primCount);
    } else {
        Call_DrawIndexedPrimitiveDirect(d3dDevice, 4u, 0, 0u, maxVerts, startIndex, primCount);
    }
}

// Retail: 0x00414a50 | PDB: 0x00413ea0
ShadowDrawable::~ShadowDrawable()
{
    modelList.head = nullptr;
    modelList.count = 0u;
    projectionList.head = nullptr;
    projectionList.count = 0u;
}

bool ShadowDrawable::Compare(uint32_t pass, D3DSimpleDrawableBase* other)
{
    (void)pass;
    return this < other;
}

// Retail: 0x00415aa0 | PDB: 0x00414ef0
void ShadowDrawable::Draw(uint32_t pass, D3DSimpleDrawableBase* prev)
{
    (void)prev;
    if (modelList.count == 0u || projectionList.count == 0u) {
        return;
    }

    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetRenderState(stateMgr, 7u, 0u); // D3DRS_ZENABLE = FALSE

    RndRenderTargetLayout* shadowRT = nullptr;
    if (g_shadowTex() != nullptr) {
        shadowRT = *reinterpret_cast<RndRenderTargetLayout**>(reinterpret_cast<uint8_t*>(g_shadowTex()) + 0x38u);
    }

    Call_DMPushRenderTarget(dm);
    Call_DMSetRenderTarget(dm, shadowRT);
    if (shadowRT != nullptr) {
        shadowRT->minZ = 0.0f;
        shadowRT->maxZ = 1.0f;
        shadowRT->pad40 = 0u;
        SetRenderTargetViewport(shadowRT, 0.0f, 0.0f, 1.0f, 1.0f);
        Call_RTClear(shadowRT, 0xff000000u);

        shadowRT->minZ = 0.0f;
        shadowRT->maxZ = 1.0f;
        shadowRT->pad40 = 0u;
        SetRenderTargetViewport(shadowRT, 0.00390625f, 0.00390625f, 0.9921875f, 0.9921875f);
    }

    g_projMatrix().col0.x = 1.0f;
    g_projMatrix().col1.y = -1.0f;
    D3D_ActivateMatrix(0.0f);

    Call_DrawListDraw(reinterpret_cast<cdc::PCDrawableList*>(&modelList), pass, sortKeyPtr);

    const float proj = g_projectionDistance();
    g_projMatrix().col0.x = (proj * kProjInvX) * 2.0f;
    g_projMatrix().col1.y = (proj * kProjInvY) * -2.0f;
    D3D_ActivateMatrix(0.0f);

    Call_DMPopRenderTarget(dm);
    RndRenderTargetLayout* curRT = *reinterpret_cast<RndRenderTargetLayout**>(dm + 0x1e4u);
    SetRenderTargetDepthRange(curRT, kDepthBiasEps, 1.0f - kDepthBiasEps);

    Call_StateSetRenderState(stateMgr, 7u, 1u); // D3DRS_ZENABLE = TRUE

    void* d3dDevice = *reinterpret_cast<void**>(dm + 0x20u);
    if (d3dDevice != nullptr) {
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 0x18u, 0x100u); // D3DTSS_TEXTURETRANSFORMFLAGS = PROJECTED
    }

    Call_DrawListDraw(reinterpret_cast<cdc::PCDrawableList*>(&projectionList), 0x20u, sortKeyPtr);

    if (d3dDevice != nullptr) {
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 0x18u, 0u);
    }
}

// Retail: 0x00414000 | PDB: 0x00413470
SimpleDrawable* SimpleDrawableHashList::Insert(SimpleDrawable* drawable, uint32_t indexCount)
{
    if (indexCount > maxIndices - 6u) {
        drawable->InitAddToRenderList(indexCount);
        return drawable;
    }

    const uint32_t rawHash =
        (drawable->tpageId >> 8) ^
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(drawable->drawList)) ^
        drawable->tpageId;
    uint32_t slot = rawHash & mask;

    while (slot <= mask) {
        SimpleDrawable* existing = table[slot];
        if (existing == nullptr) {
            break;
        }
        if (existing->tpageId == drawable->tpageId &&
            existing->drawList == drawable->drawList &&
            existing->texScrollOffset == drawable->texScrollOffset &&
            existing->vb == drawable->vb) {
            break;
        }
        ++slot;
    }

    if (slot >= mask) {
        drawable->InitAddToRenderList(indexCount);
        return drawable;
    }

    SimpleDrawable* existing = table[slot];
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

// Retail: 0x00413800 | PDB: 0x00412bf0
void D3D_SetTextureScroll(float scrollOffset)
{
    if (scrollOffset == 0.0f && g_texScrollIsZero() != 0u) {
        return;
    }
    float c6[4] = { 0.0f, scrollOffset, 0.0f, 0.000244140625f }; // 1/4096 = 0x39800000
    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetVSConstF(stateMgr, 6u, c6, 1u);
    g_texScrollIsZero() = (scrollOffset == 0.0f) ? 1u : 0u;
}

// Retail: 0x004159c0 | PDB: 0x00414e10
void D3D_InitTextureScroll()
{
    float c6[4] = { 0.0f, 0.0f, 0.0f, 0.000244140625f };
    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetVSConstF(stateMgr, 6u, c6, 1u);
    g_texScrollIsZero() = 1u;
}

// Retail: 0x00413880 | PDB: 0x00412c70
bool D3D_PreInit()
{
    g_hasSSE() = 1;
    g_hasMMX() = 1;
    return cdc::PCDeviceManager::CreateInstance() != nullptr;
}

// Retail: 0x00413930 | PDB: 0x00412d20
void D3D_FinalRelease()
{
    cdc::PCDeviceManager::DestroyInstance();
}

// Retail: 0x00413970 | PDB: 0x00412d60
cdc::TransientHeapAllocator* GetFrameHeap()
{
    return reinterpret_cast<cdc::TransientHeapAllocator*>(g_frameHeap());
}

// Retail: 0x00413980 | PDB: 0x00412d70
cdc::PCIndexPool* GetIndexPool()
{
    return g_indexPool();
}

// Retail: 0x00413990 | PDB: 0x00412d80
bool D3D_IsSuspended()
{
    uint8_t* dm = g_deviceManager();
    return *reinterpret_cast<const uint32_t*>(dm + 0x10u) != 0u;
}

// Retail: 0x004139a0 | PDB: 0x00412e10
bool D3D_Init()
{
    cdc::PCDeviceManager* mgr = cdc::PCDeviceManager::GetInstance();
    if (!mgr || !mgr->CreateDevice(reinterpret_cast<const cdc::PCVideoConfig*>(g_displaySettings()))) {
        return false;
    }
    Call_RenderLayerCreate(g_hwnd());
    D3DTEX_Init();
    return true;
}

// Retail: 0x00413a20 | PDB: 0x00412e90
void D3D_Shutdown()
{
    D3DTEX_Shutdown(true);
    Call_RenderLayerDestroy();
}

// Retail: 0x00413a40 | PDB: 0x00412eb0
void D3D_SetBGColor(uint32_t r, uint32_t g, uint32_t b)
{
    g_bgColor() = (((r << 8) + g) << 8) + b;
}

// Retail: 0x00413a60 | PDB: 0x00412ed0
void D3D_SetFog(uint32_t r, uint32_t g, uint32_t b, float fogNear, float fogFar)
{
    uint8_t* dm = g_deviceManager();
    if (*reinterpret_cast<const uint32_t*>(dm + 0x10u) != 0u) {
        return;
    }

    if (fogFar - fogNear < 300.0f) {
        fogNear = fogFar - 300.0f;
    }
    if (fogNear < 0.0f) {
        fogNear = 0.0f;
    }

    g_fogColor() = (((r << 8) + g) << 8) + b;
    if (fogNear == g_fogNear() && fogFar == g_fogFar()) {
        return;
    }

    const float invRange = 1.0f / (fogNear - fogFar);
    float c4[4] = { invRange, -(invRange * fogFar), 0.0f, 1.0f };
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetVSConstF(stateMgr, 4u, c4, 1u);
    g_fogNear() = fogNear;
    g_fogFar() = fogFar;
}

// Retail: 0x00413b50 | PDB: 0x00412fc0
void D3D_SetLightOffset(const cdc::Vector3* offset)
{
    float c28[4] = { offset->x, offset->y, offset->z, 0.0f };
    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetVSConstF(stateMgr, 0x1cu, c28, 1u);
}

// Retail: 0x00413b90 | PDB: 0x00413000
void D3D_SetBendConstants()
{
    const cdc::Vector3* wind = g_windVectorsFloat();
    float bend[32];
    for (int i = 0; i < 8; ++i) {
        bend[i * 4 + 0] = wind[i].x * kInv255;
        bend[i * 4 + 1] = wind[i].y * kInv255;
        bend[i * 4 + 2] = wind[i].z * kInv255;
        bend[i * 4 + 3] = 0.0f;
    }
    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    Call_StateSetVSConstF(stateMgr, 8u, bend, 8u);
}

// Retail: 0x00413d80 | PDB: 0x004131f0
void D3D_CreateBackbufferCopy()
{
    void* dstSurf = (g_backbufferCopyTex() != nullptr)
        ? (reinterpret_cast<uint8_t*>(g_backbufferCopyTex()) + 0x10u)
        : nullptr;
    void* srcSurf = nullptr;
    if (g_mainViewport() != nullptr) {
        uint8_t* rt = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(g_mainViewport()) + 0x0cu);
        if (rt != nullptr) {
            srcSurf = rt + 0x0cu;
        }
    }
    Call_CopySurface(g_deviceManager(), srcSurf, nullptr, dstSurf, nullptr);
    ++g_backbufferCopyCount();
}

// Retail: 0x00413dc0 | PDB: 0x00413230
bool D3D_TPageIDZSorted(uint32_t tpageId)
{
    return ((tpageId & 0x1e000u) != 0u) && ((tpageId & 0xe0000u) == 0u);
}

// Retail: 0x00413de0 | PDB: 0x00413250
uint32_t DetermineRenderPass(uint32_t tpageId, bool isReflect)
{
    const uint32_t mode = tpageId & 0xe0000u;
    if (isReflect) {
        if (mode == 0xa0000u) {
            return 9u;
        }
        if (mode == 0x60000u) {
            return 10u;
        }
        if ((tpageId & 0x1e000u) != 0u && mode == 0u) {
            return 11u;
        }
        return 8u;
    }

    if (mode == 0x60000u) {
        return 4u;
    }
    if (mode == 0x20000u) {
        return ((tpageId & 0x1e000u) != 0u) ? 1u : 0u;
    }
    if (mode == 0x40000u) {
        return 6u;
    }
    if (mode == 0x80000u) {
        return 7u;
    }
    if (mode == 0xa0000u) {
        return 3u;
    }
    return ((tpageId & 0x1e000u) != 0u) ? 12u : 2u;
}

// Retail: 0x00413e90 | PDB: 0x00413300
cdc::PCDrawableList* GetDrawListByTpageId(uint32_t tpageId, bool isReflect)
{
    return g_drawLists()[DetermineRenderPass(tpageId, isReflect)];
}

// Retail: 0x00413eb0 | PDB: 0x00413320
void D3D_SetIndicesPtr(SimpleDrawable* drawable, uint16_t* endPtr, float sortZ, float zBias)
{
    if (drawable != nullptr && drawable->indexBuffer != nullptr) {
        const RndIndexBufferLayout* ib = reinterpret_cast<const RndIndexBufferLayout*>(drawable->indexBuffer);
        if (ib->dataPtr != nullptr && endPtr != nullptr) {
            const intptr_t unused = static_cast<intptr_t>((ib->dataPtr + drawable->numIndices) - endPtr);
            if (unused != 0) {
                drawable->numIndices -= static_cast<uint32_t>(unused);
            }
        }
        drawable->sortZ = sortZ;
        drawable->zBias = zBias;
    }
}

// Retail: 0x00413ef0 | PDB: 0x00413360
void D3D_GetVB(BONEVERTEX** outVerts, int* outBase, uint32_t count)
{
    g_curVB() = Call_VBPoolAlloc(g_boneVBPool(), count, outBase);
    if (g_curVB() != nullptr) {
        const RndDynamicVBLayout* vb = reinterpret_cast<const RndDynamicVBLayout*>(g_curVB());
        *outVerts = static_cast<BONEVERTEX*>(vb->dataPtr) + *outBase;
    } else {
        *outVerts = nullptr;
    }
}

// Retail: 0x00413f40 | PDB: 0x004133b0
void D3D_GetShadowVB(SHADOWVERTEX** outVerts, int* outBase, uint32_t count)
{
    g_curVB() = Call_VBPoolAlloc(g_shadowVBPool(), count, outBase);
    if (g_curVB() != nullptr) {
        const RndDynamicVBLayout* vb = reinterpret_cast<const RndDynamicVBLayout*>(g_curVB());
        *outVerts = static_cast<SHADOWVERTEX*>(vb->dataPtr) + *outBase;
    } else {
        *outVerts = nullptr;
    }
}

// Retail: 0x00413f90 | PDB: 0x00413400
void D3D_ReturnShadowVBVertices(uint32_t unusedCount)
{
    Call_VBPoolReturn(g_shadowVBPool(), unusedCount, g_curVB());
    if (g_curVB() != nullptr) {
        RndDynamicVBLayout* vb = reinterpret_cast<RndDynamicVBLayout*>(g_curVB());
        vb->numVerts -= unusedCount;
    }
}

// Retail: 0x00413fc0 | PDB: 0x00413430
void D3D_GetLineVB(void** outVerts, uint32_t count)
{
    g_curVB() = nullptr;
    if (count != 0u) {
        *outVerts = Call_LineVBPoolAlloc(g_lineVBPool(), count);
    }
}

// Retail: 0x00414210 | PDB: 0x00413660
void D3D_PrevGen_Init()
{
    (void)kBoneVertexDecl;
    (void)kShadowVertexDecl;
    (void)kLineVertexDecl;
    (void)boneshader;
    (void)dofshader;
    (void)lineshader;
    Call_PrevGenInitResources();
}

// Retail: 0x00414530 | PDB: 0x004139a0
void D3D_BeginScene(bool renderReflection)
{
    Call_RenderLayerBeginFrame();
    if (g_isNextGen() != 0) {
        Call_RenderLayerSetupViewport();
        if (renderReflection) {
            Call_RenderLayerRenderReflection();
        }
        Call_RenderLayerBeginScene();
        g_inScene() = 1;
        return;
    }

    uint8_t* dm = g_deviceManager();
    if (*reinterpret_cast<const uint32_t*>(dm + 0x10u) == 0u) {
        uint8_t* pcrd = Call_GetPCRD();
        if (pcrd != nullptr) {
            void* vp = *reinterpret_cast<void**>(pcrd + 0x102e8u);
            g_mainViewport() = vp;
            if (vp != nullptr) {
                RndRenderTargetLayout* rt = *reinterpret_cast<RndRenderTargetLayout**>(static_cast<uint8_t*>(vp) + 0x0cu);
                if (rt != nullptr) {
                    g_backbufferWidth() = rt->width;
                    g_backbufferHeight() = rt->height;
                }
            }
            void* effMgr = *reinterpret_cast<void**>(pcrd + 0x104c4u);
            if (effMgr != nullptr) {
                Call_EffectMgrBeginScene(effMgr);
            }
        }

        if (g_frameHeap() != nullptr) {
            g_frameHeap()->offset = 0u;
        }
        Call_PrevGenBeginFramePools();

        for (int i = 0; i < 14; ++i) {
            D3DDrawableList* dl = reinterpret_cast<D3DDrawableList*>(g_drawLists()[i]);
            if (dl != nullptr) {
                dl->head = nullptr;
                dl->count = 0u;
            }
        }

        SimpleDrawableHashList& hl = g_simpleHashList();
        if (hl.table != nullptr) {
            std::memset(hl.table, 0, static_cast<size_t>(hl.mask + 1u) * sizeof(SimpleDrawable*));
        }
        D3DTERRAIN_ResetHash();
        g_lastHUDDrawable() = nullptr;
    }

    g_inScene() = 1;
}

// Retail: 0x00414670 | PDB: 0x00413ae0
SimpleDrawable* D3D_GetShadowModelIndicesPtr(ShadowDrawable* shadow, uint32_t tpageId, uint32_t count, uint16_t** outPtr)
{
    SimpleDrawable* d = NewSimpleDrawable(
        tpageId,
        reinterpret_cast<cdc::PCDrawableList*>(&shadow->modelList),
        g_curVB(),
        g_indexPool(),
        0.0f,
        0.0f);
    if (!d) {
        *outPtr = nullptr;
        return nullptr;
    }
    d = g_simpleHashList().Insert(d, count);
    const RndIndexBufferLayout* ib = reinterpret_cast<const RndIndexBufferLayout*>(d->indexBuffer);
    *outPtr = (ib != nullptr && ib->dataPtr != nullptr) ? (ib->dataPtr + d->numIndices) : nullptr;
    d->numIndices += count;
    return d;
}

// Retail: 0x004146d0 | PDB: 0x00413b40
SimpleDrawable* D3D_GetShadowProjectionIndicesPtr(ShadowDrawable* shadow, uint32_t tpageId, uint32_t count, uint16_t** outPtr)
{
    SimpleDrawable* d = NewSimpleDrawable(
        tpageId,
        reinterpret_cast<cdc::PCDrawableList*>(&shadow->projectionList),
        g_curVB(),
        g_indexPool(),
        0.0f,
        0.0f);
    if (!d) {
        *outPtr = nullptr;
        return nullptr;
    }
    d->InitAddToRenderList(count);
    const RndIndexBufferLayout* ib = reinterpret_cast<const RndIndexBufferLayout*>(d->indexBuffer);
    *outPtr = (ib != nullptr && ib->dataPtr != nullptr) ? (ib->dataPtr + d->numIndices) : nullptr;
    d->numIndices += count;
    return d;
}

// Retail: 0x00414740 | PDB: 0x00413bb0
SimpleDrawable* D3D_GetIndicesPtrForPass(uint32_t passIndex, uint32_t tpageId, uint32_t count, uint16_t** outPtr, float texScrollOffset)
{
    SimpleDrawable* d = NewSimpleDrawable(
        tpageId,
        g_drawLists()[passIndex],
        g_curVB(),
        g_indexPool(),
        0.0f,
        texScrollOffset);
    if (!d) {
        *outPtr = nullptr;
        return nullptr;
    }
    if (passIndex == 12u) {
        d->InitAddToRenderList(count);
    } else {
        d = g_simpleHashList().Insert(d, count);
    }
    const RndIndexBufferLayout* ib = reinterpret_cast<const RndIndexBufferLayout*>(d->indexBuffer);
    *outPtr = (ib != nullptr && ib->dataPtr != nullptr) ? (ib->dataPtr + d->numIndices) : nullptr;
    d->numIndices += count;
    return d;
}

// Retail: 0x004147d0 | PDB: 0x00413c40
SimpleDrawable* D3D_GetIndicesPtr(uint32_t tpageId, uint32_t count, uint16_t** outPtr, float texScrollOffset, bool isReflect)
{
    const uint32_t passIndex = DetermineRenderPass(tpageId, isReflect);
    return D3D_GetIndicesPtrForPass(passIndex, tpageId, count, outPtr, texScrollOffset);
}

// Retail: 0x00414800 | PDB: 0x00413c70
SimpleDrawable* D3D_GetHUDIndicesPtr(uint32_t tpageId, uint32_t count, uint16_t** outPtr, float sortZ)
{
    SimpleDrawable* hud = g_lastHUDDrawable();
    if (hud == nullptr ||
        (hud->capacity - hud->numIndices) < count ||
        hud->tpageId != tpageId ||
        hud->sortZ != sortZ ||
        hud->vb != g_curVB()) {
        const uint32_t allocCount = (count > 256u) ? count : 256u;
        hud = NewSimpleDrawable(tpageId, g_drawLists()[13], g_curVB(), g_indexPool(), sortZ, 0.0f);
        if (hud != nullptr) {
            hud->capacity = allocCount;
            hud->InitAddToRenderList(allocCount);
        }
        g_lastHUDDrawable() = hud;
    }

    if (!hud) {
        *outPtr = nullptr;
        return nullptr;
    }

    const RndIndexBufferLayout* ib = reinterpret_cast<const RndIndexBufferLayout*>(hud->indexBuffer);
    *outPtr = (ib != nullptr && ib->dataPtr != nullptr) ? (ib->dataPtr + hud->numIndices) : nullptr;
    hud->numIndices += count;
    return hud;
}

// Retail: 0x00414a70 | PDB: 0x00413ec0
void D3D_PrevGen_Shutdown()
{
    Call_PrevGenShutdownResources();
}

// Retail: 0x00414c30 | PDB: 0x00414080
void D3D_ActivateMatrix(float zBias)
{
    cdc::Matrix mat = g_projMatrix();
    if (zBias != 0.0f) {
        cdc::Matrix biasMat;
        std::memset(&biasMat, 0, sizeof(biasMat));
        biasMat.col0.x = 1.0f;
        biasMat.col1.y = 1.0f;
        biasMat.col2.z = 1.0f - zBias;
        biasMat.col3.z = zBias;
        biasMat.col3.w = 1.0f;
        mat = MulMatrix4(biasMat, g_projMatrix());
    }
    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    SetVertexConstantMatrix4x4(stateMgr, 0u, mat);
}

// Retail: 0x00414ce0 | PDB: 0x00414130
void D3D_RestoreStateAfterFSFX()
{
    uint8_t* dm = g_deviceManager();
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);
    RndRenderTargetLayout* curRT = *reinterpret_cast<RndRenderTargetLayout**>(dm + 0x1e4u);

    SetRenderTargetDepthRange(curRT, kDepthBiasEps, 1.0f);
    Call_StateSetPixelShader(stateMgr, nullptr);
    Call_StateSetTexture(stateMgr, 1u, nullptr);

    void* d3dDevice = *reinterpret_cast<void**>(dm + 0x20u);
    if (d3dDevice != nullptr) {
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 1u, 5u);  // COLOROP = MODULATE2X
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 2u, 2u);  // COLORARG1 = TEXTURE
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 3u, 0u);  // COLORARG2 = DIFFUSE
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 4u, 5u);  // ALPHAOP = MODULATE2X
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 5u, 2u);  // ALPHAARG1 = TEXTURE
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 6u, 0u);  // ALPHAARG2 = DIFFUSE
        Call_DeviceSetTextureStageState(d3dDevice, 0u, 0x18u, 0u); // TEXTURETRANSFORMFLAGS = DISABLE
    }

    Call_StateSetRenderState(stateMgr, 0xa8u, 0x0fu); // COLORWRITEENABLE = RGBA
    Call_StateSetRenderState(stateMgr, 7u, 1u);       // ZENABLE = TRUE
    Call_StateSetRenderState(stateMgr, 0x0eu, 0u);    // ZWRITEENABLE = FALSE
    Call_StateSetRenderState(stateMgr, 0x17u, 4u);    // ZFUNC = LESSEQUAL
    Call_StateSetRenderState(stateMgr, 0x19u, 7u);    // ALPHAFUNC = GREATEREQUAL

    D3DTEX_FlushStateCache();
}

// Retail: 0x00414e50 | PDB: 0x004142a0
void D3D_PrevGen_EndScene()
{
    uint8_t* dm = g_deviceManager();
    if (*reinterpret_cast<const uint32_t*>(dm + 0x10u) != 0u) {
        return;
    }

    uint8_t* pcrd = Call_GetPCRD();
    void* effMgr = (pcrd != nullptr) ? *reinterpret_cast<void**>(pcrd + 0x104c4u) : nullptr;
    void* stateMgr = *reinterpret_cast<void**>(dm + 0x214u);

    g_backbufferCopyCount() = 0u;
    g_numDrawables() = 0u;
    g_curVB() = nullptr;

    Call_PrevGenUnlockBuffers();
    if (*reinterpret_cast<const uint32_t*>(dm + 0x10u) != 0u) {
        return;
    }

    RndRenderTargetLayout* curRT = *reinterpret_cast<RndRenderTargetLayout**>(dm + 0x1e4u);
    SetRenderTargetDepthRange(curRT, kDepthBiasEps, 1.0f);

    // Build projection matrix at 0x01002470
    const float proj = g_projectionDistance();
    std::memset(&g_projMatrix(), 0, sizeof(cdc::Matrix));
    g_projMatrix().col0.x = (proj * kProjInvX) * 2.0f;
    g_projMatrix().col1.y = (proj * kProjInvY) * -2.0f;
    g_projMatrix().col2.z = 1.0001220703125f;  // 0x3f800400 (far / (far - near))
    g_projMatrix().col2.w = 1.0f;              // 0x3f800000
    g_projMatrix().col3.z = -16.001953125f;    // 0xc1800400 (-near * far / (far - near))

    D3D_SetBendConstants();
    D3D_ActivateMatrix(0.0f);

    // Copy pass 2 (opaque world) and pass 6 (z-written) drawables into DOF list
    cdc::PCDrawableList* dofList = Call_GetDOFList();
    if (dofList != nullptr) {
        const D3DDrawableList* list2 = reinterpret_cast<const D3DDrawableList*>(g_drawLists()[2]);
        for (const D3DDrawableListNode* n = list2->head; n != nullptr; n = n->next) {
            Call_AddDrawable(dofList, n->drawable);
        }
        const D3DDrawableList* list6 = reinterpret_cast<const D3DDrawableList*>(g_drawLists()[6]);
        for (const D3DDrawableListNode* n = list6->head; n != nullptr; n = n->next) {
            Call_AddDrawable(dofList, n->drawable);
        }
    }

    const bool lateDOF = (dm[0x173u] != 0u);
    if (!lateDOF && effMgr != nullptr && dofList != nullptr) {
        Call_StateResetVertexCache(stateMgr);
        Call_EffectMgrPrepareDOF(effMgr, dofList);
        D3DDrawableList* dlDof = reinterpret_cast<D3DDrawableList*>(dofList);
        dlDof->head = nullptr;
        dlDof->count = 0u;
        D3D_RestoreStateAfterFSFX();
        Call_StateSetVertexFormatNull(stateMgr, 0u);
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    uint32_t dummyPrev = 0x00efe064u; // retail NullDrawableContext vtable (0x00414ff4)
#else
    uint32_t dummyPrev = 0u;
#endif
    Call_StateSetRenderState(stateMgr, 7u, 1u);           // ZENABLE = TRUE
    Call_StateSetRenderState(stateMgr, 0x34u, 1u);        // STENCILENABLE = TRUE
    Call_StateSetRenderState(stateMgr, 0x39u, 0xffu);     // STENCILREF = 0xff
    Call_StateSetRenderState(stateMgr, 0x3bu, 0xffffffffu);// STENCILWRITEMASK = ~0
    Call_StateSetRenderState(stateMgr, 0x0eu, 0u);        // ZWRITEENABLE = FALSE
    Call_StateSetRenderState(stateMgr, 0x19u, 7u);        // ALPHAFUNC = GREATEREQUAL
    Call_StateSetRenderState(stateMgr, 0x18u, 1u);        // ALPHAREF = 1

    void* d3dDevice = *reinterpret_cast<void**>(dm + 0x20u);
    if (d3dDevice != nullptr) {
        Call_DeviceClear(d3dDevice, 7u, g_bgColor(), 1.0f, 0u);
    }

    // Sort draw lists
    Call_DrawListSort(g_drawLists()[12]);
    if (g_waterReflectionUsed() != 0u && dm[0x182u] != 0u) {
        Call_DrawListSort(g_drawLists()[11]);
    }
    Call_DrawListSort(g_drawLists()[13]);
    Call_DrawListSortPass(g_drawLists()[0], 0x10u);
    Call_DrawListSortPass(g_drawLists()[1], 0x10u);
    Call_DrawListSortPass(g_drawLists()[2], 0x10u);
    Call_DrawListSortPass(g_drawLists()[3], 0x10u);
    Call_DrawListSortPass(g_drawLists()[4], 0x10u);
    Call_DrawListSortPass(g_drawLists()[6], 0x10u);
    Call_DrawListSortPass(g_drawLists()[7], 0x200u);
    if (dm[0x182u] != 0u) {
        Call_DrawListSortPass(g_drawLists()[8], 0x800u);
        Call_DrawListSortPass(g_drawLists()[9], 0x800u);
        Call_DrawListSortPass(g_drawLists()[10], 0x800u);
    }

    // Draw background passes (0, 1) with ZWRITE=FALSE
    Call_StateSetRenderState(stateMgr, 0x0eu, 0u);
    Call_DrawListDraw(g_drawLists()[0], 0x10u, &dummyPrev);
    Call_DrawListDraw(g_drawLists()[1], 0x10u, &dummyPrev);

    // Draw opaque world (pass 2) with ZWRITE=TRUE
    Call_StateSetRenderState(stateMgr, 0x0eu, 1u);
    Call_DrawListDraw(g_drawLists()[2], 0x10u, &dummyPrev);

    // Draw alpha-tested world (pass 3) with ZWRITE=FALSE, ALPHATEST=FALSE
    Call_StateSetRenderState(stateMgr, 0x0eu, 0u);
    D3DTEX_UpdateGlobalAlphaTestEnable(false);
    Call_DrawListDraw(g_drawLists()[3], 0x10u, &dummyPrev);
    D3DTEX_UpdateGlobalAlphaTestEnable(true);

    // Draw decals (pass 4) with depth range [0, 1 - eps] and RGB-only color write
    SetRenderTargetDepthRange(curRT, 0.0f, 1.0f - kDepthBiasEps);
    Call_StateSetRenderState(stateMgr, 0x0eu, 0u);
    D3DTEX_UpdateGlobalColorWrite(7u);
    Call_DrawListDraw(g_drawLists()[4], 0x10u, &dummyPrev);
    D3DTEX_UpdateGlobalColorWrite(0x0fu);

    // Draw projected shadows (pass 5)
    if (g_shadowsEnabled()) {
        Call_DrawListDraw(g_drawLists()[5], 4u, &dummyPrev);
    }

    // Draw z-written overlay (pass 6) with depth range [eps, 1] and ZWRITE=TRUE
    SetRenderTargetDepthRange(curRT, kDepthBiasEps, 1.0f);
    Call_StateSetRenderState(stateMgr, 0x0eu, 1u);
    Call_DrawListDraw(g_drawLists()[6], 0x10u, &dummyPrev);
    Call_StateSetRenderState(stateMgr, 0x0eu, 0u);

    // Refraction / predator pass (pass 7) using temporary half-res backbuffer copy (slot 0x4ff)
    if (effMgr != nullptr) {
        void* tempTex = Call_AllocTempRenderTexture(effMgr);
        if (tempTex != nullptr) {
            void* dstSurf = static_cast<uint8_t*>(tempTex) + 0x10u;
            void* srcSurf = nullptr;
            if (g_mainViewport() != nullptr) {
                uint8_t* rt = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(g_mainViewport()) + 0x0cu);
                if (rt != nullptr) {
                    srcSurf = rt + 0x0cu;
                }
            }
            Call_CopySurface(dm, srcSurf, nullptr, dstSurf, nullptr);
            D3DTEX_UpdateSpecialTexture(0x4ffu, static_cast<cdc::PCDeviceTexture*>(tempTex));
            Call_DrawListDraw(g_drawLists()[7], 0x200u, &dummyPrev);
            Call_ReleaseDeviceTexture(tempTex);
            D3DTEX_UpdateSpecialTexture(0x4ffu, nullptr);
        }
    }

    // Water reflection passes (8, 9, 10, 11)
    if (g_waterReflectionUsed() != 0u && dm[0x182u] != 0u && g_reflectTex() != nullptr) {
        void* reflRT = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(g_reflectTex()) + 0x38u);
        Call_DMSetRenderTarget(dm, reflRT);
        Call_DMSetDepthBuffer(dm, g_reflectDepth());
        SetRenderTargetDepthRange(static_cast<RndRenderTargetLayout*>(reflRT), kDepthBiasEps, 1.0f);
        if (d3dDevice != nullptr) {
            Call_DeviceClear(d3dDevice, 7u, 0u, 1.0f, 0u);
        }

        Call_StateSetRenderState(stateMgr, 0x0eu, 1u);
        Call_DrawListDraw(g_drawLists()[8], 0x800u, &dummyPrev);
        Call_StateSetRenderState(stateMgr, 0x0eu, 0u);
        Call_DrawListDraw(g_drawLists()[9], 0x800u, &dummyPrev);

        SetRenderTargetDepthRange(static_cast<RndRenderTargetLayout*>(reflRT), 0.0f, 1.0f - kDepthBiasEps);
        D3DTEX_UpdateGlobalColorWrite(7u);
        Call_DrawListDraw(g_drawLists()[10], 0x10u, &dummyPrev);
        D3DTEX_UpdateGlobalColorWrite(0x0fu);

        SetRenderTargetDepthRange(static_cast<RndRenderTargetLayout*>(reflRT), kDepthBiasEps, 1.0f);
        Call_DrawListDraw(g_drawLists()[11], 0x800u, &dummyPrev);

        if (g_mainViewport() != nullptr) {
            uint8_t* vp = static_cast<uint8_t*>(g_mainViewport());
            Call_DMSetRenderTarget(dm, *reinterpret_cast<void**>(vp + 0x0cu));
            Call_DMSetDepthBuffer(dm, *reinterpret_cast<void**>(vp + 0x10u));
        }
    }

    // Main Z-sorted transparent pass (pass 12)
    g_waterReflectionUsed() = 0u;
    Call_DrawListDraw(g_drawLists()[12], 8u, &dummyPrev);
    Call_StateSetRenderState(stateMgr, 0x38u, 8u); // STENCILFUNC = ALWAYS

    Call_StateResetVertexCache(stateMgr);
    if (lateDOF && effMgr != nullptr && dofList != nullptr) {
        Call_EffectMgrPrepareDOF(effMgr, dofList);
        D3DDrawableList* dlDof = reinterpret_cast<D3DDrawableList*>(dofList);
        dlDof->head = nullptr;
        dlDof->count = 0u;
    }

    if (effMgr != nullptr) {
        Call_EffectMgrEndScene(effMgr, g_mainViewport());
    }
    D3D_RestoreStateAfterFSFX();

    // HUD pass (pass 13) + debug lines
    Call_DrawListDraw(g_drawLists()[13], 0x10u, &dummyPrev);
    D3DTEX_SetTPageStateCached(0u);
    Call_StateSetVertexShader(stateMgr, g_lineShader());
    Call_LineVBFlush();

    D3DTEX_ClearUsedFlag(0x4fd);
    D3DTEX_ClearUsedFlag(0x4fe);
    D3DTEX_ClearUsedFlag(0x4ff);
}

// Retail: 0x00415630 | PDB: 0x00414a80
void D3D_EndScene()
{
    if (g_inScene() == 0) {
        return;
    }
    g_inScene() = 0;

    if (g_isNextGen() != 0) {
        Call_RenderLayerEndScene();
    } else {
        D3DTEX_FlushStateCache();
        D3D_PrevGen_EndScene();
    }

    Call_RenderLayerEndFrame();

    if (g_isNextGen() == 0 && !D3D_IsSuspended()) {
        D3D_RestoreStateAfterFSFX();
    }
}

// Retail: 0x00415680 | PDB: 0x00414ad0
ShadowDrawable* D3D_AllocateShadow()
{
    void* mem = AllocFromFrameHeap(sizeof(ShadowDrawable));
    if (!mem) {
        return nullptr;
    }
    ShadowDrawable* s = new (mem) ShadowDrawable();
    s->sortKeyPtr = g_drawableSortKeyPtr();
    s->sortZ = 0.0f;
    s->modelList.vtable = nullptr;
    s->modelList.heap = g_frameHeap();
    s->modelList.head = nullptr;
    s->modelList.count = 0u;
    s->projectionList.vtable = nullptr;
    s->projectionList.heap = g_frameHeap();
    s->projectionList.head = nullptr;
    s->projectionList.count = 0u;
    s->pad2C = 0u;

    Call_AddDrawable(g_drawLists()[5], s);
    return s;
}

extern "C" {

bool D3D_InitManager(void)
{
    return D3D_PreInit();
}

bool D3D_InitDevice(bool param)
{
    (void)param;
    return D3D_Init();
}

void D3D_ShutdownDevice(void)
{
    D3D_FinalRelease();
}

void RND_Shutdown(void)
{
    D3D_Shutdown();
}

} // extern "C"
