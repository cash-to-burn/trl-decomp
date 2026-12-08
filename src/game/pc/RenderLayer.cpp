#include "game/pc/RenderLayer.h"

#include "game/Stream/stream.h"

#include <cmath>
#include <cstring>

namespace cdcRenderLayer {

namespace {

constexpr int kMaxDeferredBatches = 256;

struct FogParams {
    float fogNear;
    float fogFar;
    float r;
    float g;
    float b;
    uint8_t enabled;
    uint8_t pad[3];
};

#ifdef TRL_USE_RETAIL_GLOBALS

inline uint32_t& BatchCount() {
    return *reinterpret_cast<uint32_t*>(0x01002700u);
}
inline int32_t& FogNearInt() {
    return *reinterpret_cast<int32_t*>(0x01002704u);
}
inline uint8_t& FogEnabled() {
    return *reinterpret_cast<uint8_t*>(0x01002708u);
}
inline cdc::RenderDevice*& PCRDPtr() {
    return *reinterpret_cast<cdc::RenderDevice**>(0x0100270cu);
}
inline int32_t& FogFarInt() {
    return *reinterpret_cast<int32_t*>(0x01002710u);
}
inline void*& ShadowLightRes() {
    return *reinterpret_cast<void**>(0x01002714u);
}
inline void*& ShadowLightInst() {
    return *reinterpret_cast<void**>(0x01002718u);
}
inline void*& DOFListPtr() {
    return *reinterpret_cast<void**>(0x0100271cu);
}
inline cdc::Vector& GlobalAmbient() {
    return *reinterpret_cast<cdc::Vector*>(0x01002720u);
}
inline cdc::Vector& FogColorVec() {
    return *reinterpret_cast<cdc::Vector*>(0x01002730u);
}
inline cdc::Vector& VertexColorMod() {
    return *reinterpret_cast<cdc::Vector*>(0x01002740u);
}
inline RenderViewportState& Viewport() {
    return *reinterpret_cast<RenderViewportState*>(0x01002750u);
}
inline cdc::Vector& BGColorVec() {
    return *reinterpret_cast<cdc::Vector*>(0x01002810u);
}
inline PrimitiveBatch* DeferredBatches() {
    return reinterpret_cast<PrimitiveBatch*>(0x01002820u);
}
inline uint8_t* GameTrackerBase() {
    return reinterpret_cast<uint8_t*>(0x010e52b0u);
}
inline uint8_t* CameraBase() {
    return reinterpret_cast<uint8_t*>(0x010fc5a0u);
}
inline float& ProjDistanceGlobal() {
    return *reinterpret_cast<float*>(0x00f11c4cu);
}
inline int32_t& BrightnessSetting() {
    return *reinterpret_cast<int32_t*>(0x00f12714u);
}
inline cdc::Vector* TerrainWindVecs() {
    return reinterpret_cast<cdc::Vector*>(0x010fa1c0u);
}

#else

static uint32_t s_batchCount = 0;
static int32_t s_fogNearInt = 0;
static uint8_t s_fogEnabled = 0;
static cdc::RenderDevice* s_pcrd = nullptr;
static int32_t s_fogFarInt = 0;
static void* s_shadowLightRes = nullptr;
static void* s_shadowLightInst = nullptr;
static void* s_dofList = nullptr;
static cdc::Vector s_globalAmbient = {};
static cdc::Vector s_fogColorVec = {};
static cdc::Vector s_vertexColorMod = {};
static RenderViewportState s_viewport = {};
static cdc::Vector s_bgColorVec = {};
static PrimitiveBatch s_deferredBatches[kMaxDeferredBatches] = {};
static uint8_t s_gameTrackerBuf[0x200] = {};
static uint8_t s_cameraBuf[0x500] = {};
static float s_projDistanceGlobal = 512.0f;
static int32_t s_brightnessSetting = 0x80;
static cdc::Vector s_terrainWindVecs[8] = {};

inline uint32_t& BatchCount() { return s_batchCount; }
inline int32_t& FogNearInt() { return s_fogNearInt; }
inline uint8_t& FogEnabled() { return s_fogEnabled; }
inline cdc::RenderDevice*& PCRDPtr() { return s_pcrd; }
inline int32_t& FogFarInt() { return s_fogFarInt; }
inline void*& ShadowLightRes() { return s_shadowLightRes; }
inline void*& ShadowLightInst() { return s_shadowLightInst; }
inline void*& DOFListPtr() { return s_dofList; }
inline cdc::Vector& GlobalAmbient() { return s_globalAmbient; }
inline cdc::Vector& FogColorVec() { return s_fogColorVec; }
inline cdc::Vector& VertexColorMod() { return s_vertexColorMod; }
inline RenderViewportState& Viewport() { return s_viewport; }
inline cdc::Vector& BGColorVec() { return s_bgColorVec; }
inline PrimitiveBatch* DeferredBatches() { return s_deferredBatches; }
inline uint8_t* GameTrackerBase() { return s_gameTrackerBuf; }
inline uint8_t* CameraBase() { return s_cameraBuf; }
inline float& ProjDistanceGlobal() { return s_projDistanceGlobal; }
inline int32_t& BrightnessSetting() { return s_brightnessSetting; }
inline cdc::Vector* TerrainWindVecs() { return s_terrainWindVecs; }

#endif

inline uint32_t SwapRB(uint32_t c) {
    return (c & 0xff00ff00u) | ((c & 0xffu) << 16) | ((c >> 16) & 0xffu);
}

inline void InitViewportDefaults(RenderViewportState& vp) {
    vp.x = 0.0f;
    vp.y = 0.0f;
    vp.width = 1.0f;
    vp.height = 1.0f;
    vp.minZ = 0.0f;
    vp.maxZ = 1.0f;
    vp.nearPlane = 1.0f;
    vp.farPlane = 100.0f;
    vp.fovY = 0.0f;
    vp.aspect = 1.0f;
    vp.scaleX = 1.0f;
    vp.scaleY = 1.0f;
    vp.viewMatrix.Identity();
    vp.clearFlags = 5u;
    vp.bgColor[0] = 0.0f;
    vp.bgColor[1] = 0.0f;
    vp.bgColor[2] = 0.0f;
    vp.bgColor[3] = 1.0f;
    vp.flag84 = 0;
    vp.flag85 = 0;
    vp.field88 = 0;
    vp.field8c = 0;
    vp.flag90 = 0;
    vp.useClipPlane = 0;
    vp.vertexModulation.x = 1.0f;
    vp.vertexModulation.y = 1.0f;
    vp.vertexModulation.z = 1.0f;
    vp.vertexModulation.w = 0.0f;
}

// Retail: 0x00418750 | PDB: 0x00417af0
static uint32_t DrawFlagsToPolyFlags(uint32_t flags) {
    uint32_t out = 0u;
    switch (flags & 0xfu) {
    case 1u: out = 3u; break;
    case 2u: out = 2u; break;
    case 3u: out = 4u; break;
    case 4u: out = 7u; break;
    default:
        if ((flags & 0x2000u) == 0u) {
            out = 1u;
        }
        break;
    }
    if ((flags & 0x10u) == 0u) {
        out |= 0x40u;
    }
    if ((flags & 0x80u) != 0u) {
        out |= 0x10u;
    }
    if ((flags & 0x400u) != 0u) {
        out |= 0x600u;
    }
    return out;
}

// Retail: 0x004187c0 | PDB: 0x00417b60
static RenderVertex24* ProcessDrawVertex2D(const DRAWVERTEX* src, uint32_t count) {
    RenderVertex24* dst = new RenderVertex24[count];
    for (uint32_t i = 0; i < count; ++i) {
        dst[i].x = (src[i].x + 1.0f) * 0.5f;
        dst[i].y = (src[i].y + 1.0f) * 0.5f;
        dst[i].z = src[i].z;
        dst[i].color = SwapRB(src[i].color);
        dst[i].u = src[i].u;
        dst[i].v = src[i].v;
    }
    return dst;
}

// Retail: 0x004197a0 | PDB: 0x004189e0
static RenderVertex24* ProcessDrawVertex3D(const DRAWVERTEX* src, uint32_t count) {
    RenderVertex24* dst = new RenderVertex24[count];
    const float* m = reinterpret_cast<const float*>(CameraBase() + 0x1e0); // 0x010fc780
    for (uint32_t i = 0; i < count; ++i) {
        const float x = src[i].x;
        const float y = src[i].y;
        const float z = src[i].z;
        dst[i].x = m[0] * x + m[4] * y + m[8] * z + m[12];
        dst[i].y = m[1] * x + m[5] * y + m[9] * z + m[13];
        dst[i].z = m[2] * x + m[6] * y + m[10] * z + m[14];
        dst[i].color = SwapRB(src[i].color);
        dst[i].u = src[i].u;
        dst[i].v = src[i].v;
    }
    return dst;
}

// Retail: 0x004198a0 | PDB: 0x00418ae0
static LineVertex16* ProcessLineVertex3D(const void* srcRaw, uint32_t count) {
    const LineVertex16* src = reinterpret_cast<const LineVertex16*>(srcRaw);
    LineVertex16* dst = new LineVertex16[count];
    const float* m = reinterpret_cast<const float*>(CameraBase() + 0x1e0); // 0x010fc780
    for (uint32_t i = 0; i < count; ++i) {
        const float x = src[i].x;
        const float y = src[i].y;
        const float z = src[i].z;
        dst[i].x = m[0] * x + m[4] * y + m[8] * z + m[12];
        dst[i].y = m[1] * x + m[5] * y + m[9] * z + m[13];
        dst[i].z = m[2] * x + m[6] * y + m[10] * z + m[14];
        dst[i].color = SwapRB(src[i].color);
    }
    return dst;
}

inline void* CallD3DTextrGetTextureMap(uint32_t tpageId) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using Fn = void* (*)(uint32_t);
    return reinterpret_cast<Fn>(0x0040e200u)(tpageId);
#else
    (void)tpageId;
    return nullptr;
#endif
}

// Retail: 0x00418a20 | PDB: 0x00417dc0
static void KickPrimitiveBatch(const PrimitiveBatch* batch) {
#ifdef TRL_USE_RETAIL_GLOBALS
    cdc::RenderDevice* dev = PCRDPtr();
    if (dev == nullptr) {
        return;
    }
    void** vtbl = *reinterpret_cast<void***>(dev);
    if (batch->kind == 0) {
        using Fn = void (__thiscall*)(void*, float, void*, uint32_t, uint32_t, void*);
        reinterpret_cast<Fn>(vtbl[0x3c / 4])(dev, batch->sortZ, batch->verts, batch->primCount,
                                             batch->polyFlags, batch->texture);
    } else if (batch->kind == 1) {
        using Fn = void (__thiscall*)(void*, float, void*, uint32_t, uint32_t, void*);
        reinterpret_cast<Fn>(vtbl[0x34 / 4])(dev, batch->sortZ, batch->verts, batch->primCount,
                                             batch->polyFlags, batch->texture);
    } else if (batch->kind == 2) {
        using Fn = void (__thiscall*)(void*, void*, uint32_t, uint32_t);
        reinterpret_cast<Fn>(vtbl[0x50 / 4])(dev, batch->verts, batch->primCount, batch->polyFlags);
    }
#else
    (void)batch;
#endif
}

static void FreeBatchVerts(const PrimitiveBatch* batch) {
    if (batch->kind == 2) {
        delete[] reinterpret_cast<LineVertex16*>(batch->verts);
    } else {
        delete[] reinterpret_cast<RenderVertex24*>(batch->verts);
    }
}

// Retail: 0x00418a90 | PDB: 0x00417e30
static void KickPrimitiveBatchList(PrimitiveBatch* list, uint32_t count) {
    for (uint32_t i = 0; i < count; ++i) {
        KickPrimitiveBatch(&list[i]);
        FreeBatchVerts(&list[i]);
    }
}

// Retail: 0x00418ed0 | PDB: 0x00418270
inline void** BuildTextureListFromData(const uint32_t* data) {
    const uint32_t count = data[0];
    void** list = new void*[count];
    for (uint32_t i = 0; i < count; ++i) {
        list[i] = CallD3DTextrGetTextureMap(data[1 + i]);
    }
    return list;
}

// Retail: 0x00418f10 | PDB: 0x004182b0
inline void** BuildShaderLibListFromResourceIDs(const uint32_t* data) {
    const uint32_t count = data[0];
    void** list = new void*[count];
#ifdef TRL_USE_RETAIL_GLOBALS
    void* shaderSection = *reinterpret_cast<void**>(0x01138834u);
    void** vtbl = *reinterpret_cast<void***>(shaderSection);
    using GetBaseFn = void* (__thiscall*)(void*, uint32_t);
    for (uint32_t i = 0; i < count; ++i) {
        list[i] = reinterpret_cast<GetBaseFn>(vtbl[0x20 / 4])(shaderSection, data[1 + i]);
    }
#else
    std::memset(list, 0, count * sizeof(void*));
#endif
    return list;
}

// Retail: 0x00418f60 | PDB: 0x00418300
inline void* BuildRMIFromData(const void* dataPtr) {
#ifdef TRL_USE_RETAIL_GLOBALS
    const uint32_t* hdr = reinterpret_cast<const uint32_t*>(dataPtr);
    const uint32_t* meshBlob = reinterpret_cast<const uint32_t*>(hdr[0]);
    const uint32_t* texData = reinterpret_cast<const uint32_t*>(hdr[1]);
    const uint32_t* shdData = reinterpret_cast<const uint32_t*>(hdr[2]);
    const uint32_t meshSize = meshBlob[0];
    if (meshSize == 0u) {
        return nullptr;
    }
    cdc::RenderDevice* dev = PCRDPtr();
    void** vtbl = *reinterpret_cast<void***>(dev);
    using AllocFn = void* (__thiscall*)(void*, uint32_t, uint32_t, const char*);
    void* meshCopy = reinterpret_cast<AllocFn>(vtbl[0xa8 / 4])(dev, meshSize, 0x20u, "");
    std::memcpy(meshCopy, meshBlob + 1, meshSize);

    void** texList = BuildTextureListFromData(texData);
    void** shdList = BuildShaderLibListFromResourceIDs(shdData);

    using CreateMeshFn = void* (__thiscall*)(void*, void*, void**, void**, uint32_t);
    using CreateInstFn = void* (__thiscall*)(void*, void*);
    void* mesh = reinterpret_cast<CreateMeshFn>(vtbl[0xb8 / 4])(dev, meshCopy, texList, shdList, 0u);
    void* inst = reinterpret_cast<CreateInstFn>(vtbl[0xbc / 4])(dev, mesh);

    delete[] texList;
    delete[] shdList;
    return inst;
#else
    (void)dataPtr;
    return nullptr;
#endif
}

// Retail: 0x00419d70 | PDB: 0x00418fb0
static void ReflectMatrix(cdc::Matrix* dst, const cdc::Matrix* src,
                          const cdc::Vector* normal, const cdc::Vector* planePoint) {
    const float nx = normal->x;
    const float ny = normal->y;
    const float nz = normal->z;

    const float* s = reinterpret_cast<const float*>(src);
    float* d = reinterpret_cast<float*>(dst);

    for (int row = 0; row < 3; ++row) {
        const float rx = s[row * 4 + 0];
        const float ry = s[row * 4 + 1];
        const float rz = s[row * 4 + 2];
        const float twoDot = 2.0f * (rx * nx + ry * ny + rz * nz);
        d[row * 4 + 0] = rx - twoDot * nx;
        d[row * 4 + 1] = ry - twoDot * ny;
        d[row * 4 + 2] = rz - twoDot * nz;
    }

    const float px = s[12];
    const float py = s[13];
    const float pz = s[14];
    const float twoDotP = 2.0f * ((px - planePoint->x) * nx +
                                  (py - planePoint->y) * ny +
                                  (pz - planePoint->z) * nz);
    d[12] = px - twoDotP * nx;
    d[13] = py - twoDotP * ny;
    d[14] = pz - twoDotP * nz;
}

} // namespace

// Retail: 0x004193b0 | PDB: 0x00418700
bool Create(void* hwnd) {
#ifdef TRL_USE_RETAIL_GLOBALS
    using CreatePCRDFn = cdc::RenderDevice* (*)(void*, uint32_t, uint32_t, int);
    const uint32_t width = *reinterpret_cast<const uint32_t*>(0x00f11c70u);
    const uint32_t height = *reinterpret_cast<const uint32_t*>(0x00f11c74u);
    PCRDPtr() = reinterpret_cast<CreatePCRDFn>(0x0060a830u)(hwnd, width, height, 1);
    uint32_t* dof = new uint32_t[4];
    dof[0] = 0x00efe0c0u;
    dof[1] = reinterpret_cast<uint32_t>(reinterpret_cast<uint8_t*>(PCRDPtr()) + 0x103e8u);
    dof[2] = 0u;
    dof[3] = 0u;
    DOFListPtr() = dof;
#else
    (void)hwnd;
    PCRDPtr() = nullptr;
    DOFListPtr() = nullptr;
#endif
    BGColorVec() = cdc::Vector{0.0f, 0.0f, 0.0f, 0.0f};
    FogEnabled() = 0;
    GlobalAmbient() = cdc::Vector{0.0f, 0.0f, 0.0f, 0.0f};
    VertexColorMod() = cdc::Vector{0.0f, 0.0f, 0.0f, 0.0f};
    return true;
}

bool Create() {
    return Create(nullptr);
}

// Retail: 0x00419740 | PDB: 0x004189a0
void Destroy() {
    if (DOFListPtr() != nullptr) {
        delete[] reinterpret_cast<uint32_t*>(DOFListPtr());
        DOFListPtr() = nullptr;
    }
#ifdef TRL_USE_RETAIL_GLOBALS
    if (ShadowLightInst() != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(ShadowLightInst());
        using ReleaseFn = void (__thiscall*)(void*);
        reinterpret_cast<ReleaseFn>(vtbl[0])(ShadowLightInst());
        void** resVtbl = *reinterpret_cast<void***>(ShadowLightRes());
        reinterpret_cast<ReleaseFn>(resVtbl[0x08 / 4])(ShadowLightRes());
        ShadowLightInst() = nullptr;
        ShadowLightRes() = nullptr;
    }
    if (PCRDPtr() != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(PCRDPtr());
        using DestroyFn = void (__thiscall*)(void*);
        reinterpret_cast<DestroyFn>(vtbl[0x04 / 4])(PCRDPtr());
    }
#else
    ShadowLightInst() = nullptr;
    ShadowLightRes() = nullptr;
#endif
}

// Retail: 0x00418730 | PDB: 0x00417ad0
cdc::RenderDevice* GetPCRD() {
    return PCRDPtr();
}

cdc::RenderDevice* GetDevice() {
    return PCRDPtr();
}

// Retail: 0x00418740 | PDB: 0x00417ae0
void* GetDOFList() {
    return DOFListPtr();
}

// Retail: 0x004186b0 | PDB: 0x00417a50
void BeginFrame() {
    const uint8_t* gt = GameTrackerBase();
    const uint8_t gameMode = gt[0xe3];
    float dt = 0.0f;
    if (gameMode != 6 && gameMode != 10) {
        dt = *reinterpret_cast<const float*>(gt + 0x128) * (1.0f / 30.0f);
    }
#ifdef TRL_USE_RETAIL_GLOBALS
    cdc::RenderDevice* dev = PCRDPtr();
    if (dev != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(dev);
        using VoidFn = void (__thiscall*)(void*);
        using BeginFn = void (__thiscall*)(void*, float);
        reinterpret_cast<VoidFn>(vtbl[0xe8 / 4])(dev);
        reinterpret_cast<BeginFn>(vtbl[0x0c / 4])(dev, dt);
    }
#else
    (void)dt;
#endif
}

// Retail: 0x00418700 | PDB: 0x00417aa0
void EndFrame() {
    const float brightness = static_cast<float>(BrightnessSetting()) * (1.0f / 128.0f);
#ifdef TRL_USE_RETAIL_GLOBALS
    cdc::RenderDevice* dev = PCRDPtr();
    if (dev != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(dev);
        using SetBrightFn = void (__thiscall*)(void*, float);
        using EndFn = void (__thiscall*)(void*);
        reinterpret_cast<SetBrightFn>(vtbl[0xd4 / 4])(dev, brightness);
        reinterpret_cast<EndFn>(vtbl[0x10 / 4])(dev);
    }
#else
    (void)brightness;
#endif
}

// Retail: 0x00418d60 | PDB: 0x00418100
void D3D_BeginScene() {
#ifdef TRL_USE_RETAIL_GLOBALS
    cdc::RenderDevice* dev = PCRDPtr();
    if (dev != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(dev);
        using BeginSceneFn = void (__thiscall*)(void*, RenderViewportState*);
        reinterpret_cast<BeginSceneFn>(vtbl[0x14 / 4])(dev, &Viewport());
    }
#endif
}

// Retail: 0x00418d80 | PDB: 0x00418120
void D3D_EndScene() {
#ifdef TRL_USE_RETAIL_GLOBALS
    cdc::RenderDevice* dev = PCRDPtr();
    if (dev != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(dev);
        using EndSceneFn = void (__thiscall*)(void*);
        using BeginSceneFn = void (__thiscall*)(void*, RenderViewportState*);
        reinterpret_cast<EndSceneFn>(vtbl[0x20 / 4])(dev);
        Viewport().clearFlags = 0u;
        reinterpret_cast<BeginSceneFn>(vtbl[0x14 / 4])(dev, &Viewport());
        if (BatchCount() != 0u) {
            KickPrimitiveBatchList(DeferredBatches(), BatchCount());
        }
        reinterpret_cast<EndSceneFn>(vtbl[0x20 / 4])(dev);
    }
#else
    Viewport().clearFlags = 0u;
    if (BatchCount() != 0u) {
        KickPrimitiveBatchList(DeferredBatches(), BatchCount());
    }
#endif
}

// Retail: 0x00418dd0 | PDB: 0x00418170
void G2_SetBGColor(const cdc::Vector* color) {
    constexpr float kInv255 = 1.0f / 255.0f;
    BGColorVec().x = color->x * kInv255;
    BGColorVec().y = color->y * kInv255;
    BGColorVec().z = color->z * kInv255;
}

// Retail: 0x00418e10 | PDB: 0x004181b0
void G2_SetFog(const cdc::Vector* color, float fogNear, float fogFar) {
    FogColorVec() = *color;
    FogNearInt() = static_cast<int32_t>(fogNear);
    FogFarInt() = static_cast<int32_t>(fogFar);
    FogEnabled() = 1;
}

// Retail: 0x00418e60 | PDB: 0x00418200
void G2_SetGlobalAmbient(const cdc::Vector* color) {
    GlobalAmbient() = *color;
}

// Retail: 0x00418e90 | PDB: 0x00418230
cdc::Vector* GetVertexColorModulation() {
    return &VertexColorMod();
}

// Retail: 0x00418ea0 | PDB: 0x00418240
void G2_SetVertexColorModulation(const cdc::Vector* color) {
    VertexColorMod() = *color;
}

// Retail: 0x00418ad0 | PDB: 0x00417e70
void DRAW_DrawTriangles2DForceSort(uint32_t flags, uint32_t tpageId,
                                   const DRAWVERTEX* verts, uint32_t triCount, float sortZ) {
    PrimitiveBatch batch;
    batch.kind = 0;
    batch.primCount = triCount;
    batch.polyFlags = DrawFlagsToPolyFlags(flags) | 0x1000u;
    batch.sortZ = sortZ;
    batch.texture = CallD3DTextrGetTextureMap(tpageId);
    batch.verts = ProcessDrawVertex2D(verts, triCount * 3u);

    if ((flags & 0x400u) != 0u) {
        const uint32_t idx = BatchCount();
        DeferredBatches()[idx] = batch;
        BatchCount() = idx + 1u;
        return;
    }

    KickPrimitiveBatch(&batch);
    FreeBatchVerts(&batch);
}

// Retail: 0x00418b90 | PDB: 0x00417f30
void DRAW_DrawQuads2DForceSort(uint32_t flags, uint32_t tpageId,
                               const DRAWVERTEX* verts, uint32_t quadCount, float sortZ) {
    PrimitiveBatch batch;
    batch.kind = 0;
    batch.primCount = quadCount;
    batch.polyFlags = DrawFlagsToPolyFlags(flags) | 0x11000u;
    batch.sortZ = sortZ;
    batch.texture = CallD3DTextrGetTextureMap(tpageId);
    batch.verts = ProcessDrawVertex2D(verts, quadCount * 4u);

    if ((flags & 0x400u) != 0u) {
        const uint32_t idx = BatchCount();
        DeferredBatches()[idx] = batch;
        BatchCount() = idx + 1u;
        return;
    }

    KickPrimitiveBatch(&batch);
    FreeBatchVerts(&batch);
}

// Retail: 0x004199a0 | PDB: 0x00418be0
void DRAW_DrawTriangles(uint32_t flags, uint32_t tpageId,
                        const DRAWVERTEX* verts, uint32_t triCount) {
    PrimitiveBatch batch;
    batch.kind = 1;
    batch.primCount = triCount;
    batch.polyFlags = DrawFlagsToPolyFlags(flags);
    batch.sortZ = 0.0f;
    batch.texture = CallD3DTextrGetTextureMap(tpageId);
    batch.verts = ProcessDrawVertex3D(verts, triCount * 3u);

    if ((flags & 0x400u) != 0u) {
        const uint32_t idx = BatchCount();
        DeferredBatches()[idx] = batch;
        BatchCount() = idx + 1u;
        return;
    }

    KickPrimitiveBatch(&batch);
    FreeBatchVerts(&batch);
}

// Retail: 0x00419a60 | PDB: 0x00418ca0
void DRAW_DrawQuads(uint32_t flags, uint32_t tpageId,
                    const DRAWVERTEX* verts, uint32_t quadCount) {
    PrimitiveBatch batch;
    batch.kind = 1;
    batch.primCount = quadCount;
    batch.polyFlags = DrawFlagsToPolyFlags(flags) | 0x10000u;
    batch.sortZ = 0.0f;
    batch.texture = CallD3DTextrGetTextureMap(tpageId);
    batch.verts = ProcessDrawVertex3D(verts, quadCount * 4u);

    if ((flags & 0x400u) != 0u) {
        const uint32_t idx = BatchCount();
        DeferredBatches()[idx] = batch;
        BatchCount() = idx + 1u;
        return;
    }

    KickPrimitiveBatch(&batch);
    FreeBatchVerts(&batch);
}

// Retail: 0x00419b20 | PDB: 0x00418d60
void DRAW_DrawLines(const void* verts, uint32_t lineCount) {
    PrimitiveBatch batch;
    batch.kind = 2;
    batch.primCount = lineCount;
    batch.polyFlags = 0u;
    batch.sortZ = 0.0f;
    batch.texture = nullptr;
    batch.verts = ProcessLineVertex3D(verts, lineCount * 2u);

    KickPrimitiveBatch(&batch);
    FreeBatchVerts(&batch);
}

// Retail: 0x00419010 | PDB: 0x004183b0
void DRAW_PrepareObjectForDraw(Object* object) {
#ifdef TRL_USE_RETAIL_GLOBALS
    uint8_t* obj = reinterpret_cast<uint8_t*>(object);
    const uint32_t numModels = static_cast<uint32_t>(*reinterpret_cast<const int16_t*>(obj + 0x18));
    using GetDtpFn = void* (*)(uint32_t);
    for (uint32_t i = 0; i < numModels; ++i) {
        uint8_t** modelList = *reinterpret_cast<uint8_t***>(obj + 0x20);
        uint8_t* model = modelList[i];
        const uint32_t dtpId = *reinterpret_cast<const uint32_t*>(model + 0x8c);
        void* dtpData = reinterpret_cast<GetDtpFn>(0x005b99e0u)(dtpId);
        if (dtpData != nullptr) {
            void* rmi = BuildRMIFromData(dtpData);
            if (rmi != nullptr) {
                *reinterpret_cast<void**>(model + 0x90) = rmi;
            }
        }
    }
#else
    (void)object;
#endif
}

// Retail: 0x00419060 | PDB: 0x00418400
void DRAW_ReleaseObject(Object* object) {
#ifdef TRL_USE_RETAIL_GLOBALS
    uint8_t* obj = reinterpret_cast<uint8_t*>(object);
    const uint32_t numModels = static_cast<uint32_t>(*reinterpret_cast<const int16_t*>(obj + 0x18));
    for (uint32_t i = 0; i < numModels; ++i) {
        uint8_t** modelList = *reinterpret_cast<uint8_t***>(obj + 0x20);
        uint8_t* model = modelList[i];
        void* rmi = *reinterpret_cast<void**>(model + 0x90);
        if (rmi != nullptr) {
            void** vtbl = *reinterpret_cast<void***>(rmi);
            using GetMeshFn = void* (__thiscall*)(void*);
            using ReleaseFn = void (__thiscall*)(void*);
            void* mesh = reinterpret_cast<GetMeshFn>(vtbl[0x10 / 4])(rmi);
            reinterpret_cast<ReleaseFn>(vtbl[0])(rmi);
            void** meshVtbl = *reinterpret_cast<void***>(mesh);
            reinterpret_cast<ReleaseFn>(meshVtbl[0])(mesh);
            *reinterpret_cast<void**>(model + 0x90) = nullptr;
        }
    }
#else
    (void)object;
#endif
}

// Retail: 0x00419170 | PDB: 0x00418510
void DRAW_PrepareAreaForDraw(Level* level) {
#ifdef TRL_USE_RETAIL_GLOBALS
    uint8_t* lvl = reinterpret_cast<uint8_t*>(level);
    const int32_t unitId = *reinterpret_cast<const int32_t*>(lvl + 0xb4);
    cdc::RenderDevice* dev = PCRDPtr();
    if (dev != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(dev);
        using VoidFn = void (__thiscall*)(void*);
        reinterpret_cast<VoidFn>(vtbl[0x80 / 4])(dev);
    }

    if (ShadowLightInst() == nullptr) {
        cdc::Vector camPos = *reinterpret_cast<const cdc::Vector*>(CameraBase());
        cdc::Vector zeroVec = {0.0f, 0.0f, 0.0f, 0.0f};
        using CreateSunFn = void (*)(const cdc::Vector*, const cdc::Vector*);
        reinterpret_cast<CreateSunFn>(0x004185c0u)(&camPos, &zeroVec);
    }

    if (dev != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(dev);
        using SetLightFn = void (__thiscall*)(void*, void**, uint32_t);
        reinterpret_cast<SetLightFn>(vtbl[0x84 / 4])(dev, &ShadowLightInst(), 1u);
    }

    uint8_t* inst = *reinterpret_cast<uint8_t**>(0x010c59e4u);
    while (inst != nullptr) {
        if (static_cast<int32_t>(*reinterpret_cast<const int16_t*>(inst + 0xb2)) == unitId &&
            (*reinterpret_cast<const uint32_t*>(inst + 0xa4) & 0x800u) == 0u) {
            const uint8_t* obj = *reinterpret_cast<const uint8_t* const*>(inst + 0x94);
            const char* objName = *reinterpret_cast<const char* const*>(obj + 0x48);
            if (std::strstr(objName, "cine_lara") != nullptr ||
                std::strstr(objName, "costume_lara") != nullptr) {
                void* entity = *reinterpret_cast<void**>(inst + 0xfc);
                if (entity != nullptr) {
                    void** entVtbl = *reinterpret_cast<void***>(entity);
                    using GetDrawFn = void* (__thiscall*)(void*);
                    void* drawable = reinterpret_cast<GetDrawFn>(entVtbl[0x0c / 4])(entity);
                    void* mat = *reinterpret_cast<void**>(inst + 0x80);
                    void** drawVtbl = *reinterpret_cast<void***>(drawable);
                    using SetMatFn = void (__thiscall*)(void*, void*, int);
                    reinterpret_cast<SetMatFn>(drawVtbl[0x14 / 4])(drawable, mat, 1);
                }
            }
        }
        inst = *reinterpret_cast<uint8_t**>(inst + 0x08);
    }
#else
    (void)level;
#endif
}

// Retail: 0x00419450 | PDB: 0x00418640
void DRAW_ReleaseArea(Level* level) {
#ifdef TRL_USE_RETAIL_GLOBALS
    uint8_t* lvl = reinterpret_cast<uint8_t*>(level);
    const int32_t unitId = *reinterpret_cast<const int32_t*>(lvl + 0xb4);
    StreamUnit* unit = STREAM_GetStreamUnitWithID(unitId);
    if (unit != nullptr && *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(unit) + 0x58) != nullptr) {
        using DumpFn = void (*)(StreamUnit*);
        reinterpret_cast<DumpFn>(0x005c1c80u)(unit);
    }

    uint8_t* terrain = *reinterpret_cast<uint8_t**>(lvl + 0x00);
    const uint32_t numGroups = *reinterpret_cast<const uint32_t*>(terrain + 0x14);
    for (uint32_t i = 0; i < numGroups; ++i) {
        uint8_t* group = *reinterpret_cast<uint8_t**>(terrain + 0x18) + i * 0xb0;
        void* renderTerrain = *reinterpret_cast<void**>(group + 0x9c);
        if (renderTerrain != nullptr) {
            void** vtbl = *reinterpret_cast<void***>(renderTerrain);
            using ReleaseFn = void (__thiscall*)(void*);
            reinterpret_cast<ReleaseFn>(vtbl[0])(renderTerrain);
            *reinterpret_cast<void**>(group + 0x9c) = nullptr;
        }
    }

    uint8_t* terrainList = *reinterpret_cast<uint8_t**>(terrain + 0x64);
    if (terrainList != nullptr) {
        const uint32_t count = *reinterpret_cast<const uint32_t*>(terrainList + 0x00);
        void** items = *reinterpret_cast<void***>(terrainList + 0x04);
        for (uint32_t i = 0; i < count; ++i) {
            if (items[i] != nullptr) {
                void** vtbl = *reinterpret_cast<void***>(items[i]);
                using ReleaseFn = void (__thiscall*)(void*);
                reinterpret_cast<ReleaseFn>(vtbl[0])(items[i]);
            }
        }
        *reinterpret_cast<void**>(terrain + 0x64) = nullptr;
    }

    const uint32_t numBG = *reinterpret_cast<const uint32_t*>(terrain + 0x30);
    uint8_t* bgObj = *reinterpret_cast<uint8_t**>(terrain + 0x34);
    for (uint32_t i = 0; i < numBG; ++i, bgObj += 0x60) {
        void* rmi = *reinterpret_cast<void**>(bgObj + 0x5c);
        if (rmi != nullptr) {
            void** vtbl = *reinterpret_cast<void***>(rmi);
            using GetMeshFn = void* (__thiscall*)(void*);
            using ReleaseFn = void (__thiscall*)(void*);
            void* mesh = reinterpret_cast<GetMeshFn>(vtbl[0x10 / 4])(rmi);
            reinterpret_cast<ReleaseFn>(vtbl[0])(rmi);
            void** meshVtbl = *reinterpret_cast<void***>(mesh);
            reinterpret_cast<ReleaseFn>(meshVtbl[0])(mesh);
            *reinterpret_cast<void**>(bgObj + 0x5c) = nullptr;
        }
    }
#else
    (void)level;
#endif
}

// Retail: 0x00419b70 | PDB: 0x00418db0
void SetupViewport() {
    RenderViewportState& vp = Viewport();
    InitViewportDefaults(vp);

    vp.vertexModulation = VertexColorMod();
    vp.viewMatrix = *reinterpret_cast<const cdc::Matrix*>(CameraBase() + 0x1e0); // 0x010fc780
    float* vm = reinterpret_cast<float*>(&vp.viewMatrix);
    vm[4] = -vm[4];
    vm[5] = -vm[5];
    vm[6] = -vm[6];

    vp.nearPlane = 16.0f;
    vp.farPlane = 131071.0f;
    vp.aspect = 4.0f / 3.0f;
    vp.fovY = 2.0f * std::atan(1.0f / (2.0f * ProjDistanceGlobal() * (1.0f / 384.0f)));

#ifdef TRL_USE_RETAIL_GLOBALS
    using IsWidescreenFn = bool (*)();
    if (reinterpret_cast<IsWidescreenFn>(0x0040c6b0u)()) {
        vp.aspect *= (4.0f / 3.0f);
    }
#endif

    vp.bgColor[0] = BGColorVec().x;
    vp.bgColor[1] = BGColorVec().y;
    vp.bgColor[2] = BGColorVec().z;
    vp.bgColor[3] = BGColorVec().w;

    FogParams fog = {};
    fog.enabled = FogEnabled();
    if (fog.enabled != 0) {
        constexpr float kInv255 = 1.0f / 255.0f;
        fog.r = FogColorVec().x * kInv255;
        fog.g = FogColorVec().y * kInv255;
        fog.b = FogColorVec().z * kInv255;
        fog.fogNear = static_cast<float>(FogNearInt());
        fog.fogFar = static_cast<float>(FogFarInt());
    }

#ifdef TRL_USE_RETAIL_GLOBALS
    cdc::RenderDevice* dev = PCRDPtr();
    if (dev != nullptr) {
        void** vtbl = *reinterpret_cast<void***>(dev);
        using SetFogFn = void (__thiscall*)(void*, const FogParams*);
        using SetAmbFn = void (__thiscall*)(void*, float, float, float);
        using SetWindFn = void (__thiscall*)(void*, uint32_t, const cdc::Vector*);
        constexpr float kInv255 = 1.0f / 255.0f;
        reinterpret_cast<SetFogFn>(vtbl[0xa4 / 4])(dev, &fog);
        reinterpret_cast<SetAmbFn>(vtbl[0x68 / 4])(dev,
                                                   GlobalAmbient().x * kInv255,
                                                   GlobalAmbient().y * kInv255,
                                                   GlobalAmbient().z * kInv255);
        BatchCount() = 0u;
        cdc::Vector* wind = TerrainWindVecs();
        for (uint32_t i = 0; i < 8u; ++i) {
            reinterpret_cast<SetWindFn>(vtbl[0xa0 / 4])(dev, i, &wind[i]);
        }
    }
#else
    BatchCount() = 0u;
#endif
}

// Retail: 0x00419f20 | PDB: 0x00419160
void RenderReflectionBuffer() {
#ifdef TRL_USE_RETAIL_GLOBALS
    const uint8_t* cfg = *reinterpret_cast<const uint8_t* const*>(0x01392d58u);
    if (cfg == nullptr || cfg[0x182] == 0 || cfg[0x198] == 0) {
        return;
    }

    cdc::RenderDevice* dev = PCRDPtr();
    if (dev == nullptr) {
        return;
    }
    void** vtbl = *reinterpret_cast<void***>(dev);
    using GetReflPlaneFn = bool (__thiscall*)(void*, cdc::Vector*, cdc::Vector*, void**);
    cdc::Vector planePoint = {};
    cdc::Vector planeNormal = {};
    void* reflObj = nullptr;
    if (!reinterpret_cast<GetReflPlaneFn>(vtbl[0xd0 / 4])(dev, &planePoint, &planeNormal, &reflObj)) {
        return;
    }

    void** reflVtbl = *reinterpret_cast<void***>(reflObj);
    using GetUserDataFn = void* (__thiscall*)(void*);
    uint8_t* userData = reinterpret_cast<uint8_t*>(reinterpret_cast<GetUserDataFn>(reflVtbl[0x2c / 4])(reflObj));
    if (userData == nullptr) {
        return;
    }

    uint8_t* unit = *reinterpret_cast<uint8_t**>(userData + 0x04);
    void* cellGroup = *reinterpret_cast<void**>(unit + 0x58);
    void** cgVtbl = *reinterpret_cast<void***>(cellGroup);
    using GetOriginFn = const cdc::Vector* (__thiscall*)(void*);
    const cdc::Vector* origin = reinterpret_cast<GetOriginFn>(cgVtbl[0x14 / 4])(cellGroup);
    planePoint.x += origin->x;
    planePoint.y += origin->y;
    planePoint.z += origin->z;

    uint8_t* group = *reinterpret_cast<uint8_t**>(userData + 0x00);
    if (group != nullptr) {
        const cdc::Vector* gOff = reinterpret_cast<const cdc::Vector*>(group + 0x10);
        planePoint.x += gOff->x;
        planePoint.y += gOff->y;
        planePoint.z += gOff->z;
    }

    RenderViewportState& vp = Viewport();
    const cdc::Matrix savedView = vp.viewMatrix;
    ReflectMatrix(&vp.viewMatrix, &savedView, &planeNormal, &planePoint);
    vp.useClipPlane = 1;
    const float d = planeNormal.x * planePoint.x + planeNormal.y * planePoint.y + planeNormal.z * planePoint.z;
    vp.clipPlane = cdc::Vector{planeNormal.x, planeNormal.y, planeNormal.z, d};

    using BeginSceneFn = void (__thiscall*)(void*, RenderViewportState*);
    using EndSceneFn = void (__thiscall*)(void*);
    using GetCellFn = void* (__thiscall*)(void*, int);
    using RenderSceneFn = void (*)(void*);
    reinterpret_cast<BeginSceneFn>(vtbl[0x14 / 4])(dev, &vp);
    void* cell = reinterpret_cast<GetCellFn>(cgVtbl[0x0c / 4])(cellGroup, 0);
    reinterpret_cast<RenderSceneFn>(0x005c3820u)(cell);
    reinterpret_cast<EndSceneFn>(vtbl[0x20 / 4])(dev);

    vp.viewMatrix = savedView;
    vp.useClipPlane = 0;
#else
    RenderViewportState& vp = Viewport();
    const cdc::Matrix savedView = vp.viewMatrix;
    const cdc::Vector zero = {0.0f, 0.0f, 0.0f, 0.0f};
    ReflectMatrix(&vp.viewMatrix, &savedView, &zero, &zero);
    vp.viewMatrix = savedView;
#endif
}

} // namespace cdcRenderLayer
