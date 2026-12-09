#pragma once

#ifndef GAME_PC_D3D_RND_D3D_H
#define GAME_PC_D3D_RND_D3D_H

#include "common.h"

#ifdef __cplusplus
#include "cdc/runtime/cdcMath/Math.h"
#include "game/pc/D3D/d3dshadow.h"
#include "game/pc/D3D/pcbgobject.h"

#include <cstddef>
#include <cstdint>

namespace cdc {
class PCDrawableList;
class PCDynamicVertexBuffer;
class PCIndexBuffer;
class PCIndexPool;
class PCRenderTarget;
class PCStateManager;
class PCVertexFormat;
class PCVertexShader;
class TransientHeapAllocator;
} // namespace cdc

// Retail 0x0c-byte transient frame heap allocator layout
struct D3DTransientHeap {
    uint8_t* base;     // +0x00
    uint32_t capacity; // +0x04
    uint32_t offset;   // +0x08
};
static_assert(sizeof(D3DTransientHeap) == 0x0c, "D3DTransientHeap size mismatch");

// Retail 0x10-byte PCDrawableList layout
struct D3DDrawableListNode {
    D3DDrawableListNode* next; // +0x00
    void* drawable;            // +0x04
};

struct D3DDrawableList {
    void* vtable;             // +0x00
    D3DTransientHeap* heap;   // +0x04
    D3DDrawableListNode* head;// +0x08
    uint32_t count;           // +0x0c
};
static_assert(sizeof(D3DDrawableList) == 0x10, "D3DDrawableList size mismatch");

// Retail 0x30-byte SimpleDrawable / BasicDrawable / HUDDrawable layout
struct D3DSimpleDrawableBase {
    virtual ~D3DSimpleDrawableBase() = default;
    virtual void Draw(uint32_t pass, D3DSimpleDrawableBase* prev) = 0;
    virtual bool Compare(uint32_t pass, D3DSimpleDrawableBase* other) = 0;

    void* sortKeyPtr; // +0x04 (retail 0x00f127a4)
    float sortZ;      // +0x08
};
static_assert(sizeof(D3DSimpleDrawableBase) == 0x0c, "D3DSimpleDrawableBase size mismatch");

class SimpleDrawable : public D3DSimpleDrawableBase {
public:
    uint32_t tpageId;                   // +0x0c
    cdc::PCIndexBuffer* indexBuffer;    // +0x10
    cdc::PCDynamicVertexBuffer* vb;     // +0x14
    cdc::PCIndexPool* indexPool;        // +0x18
    uint32_t numIndices;                // +0x1c
    cdc::PCDrawableList* drawList;      // +0x20
    float texScrollOffset;              // +0x24
    float zBias;                        // +0x28
    uint32_t capacity;                  // +0x2c (used by HUDDrawable)

    // Retail: 0x004136a0 | PDB: 0x00412a90
    void InitAddToRenderList(uint32_t indexCount);

    // Retail: 0x004156a0 | PDB: 0x00414af0 (BasicDrawable::Draw)
    void Draw(uint32_t pass, D3DSimpleDrawableBase* prev) override;

    // Retail: 0x004136d0 | PDB: 0x00412ac0
    bool Compare(uint32_t pass, D3DSimpleDrawableBase* other) override;
};
static_assert(sizeof(SimpleDrawable) == 0x30, "SimpleDrawable size mismatch");

// Retail 0x30-byte ShadowDrawable layout
class ShadowDrawable : public D3DSimpleDrawableBase {
public:
    D3DDrawableList modelList;      // +0x0c..+0x1b
    D3DDrawableList projectionList; // +0x1c..+0x2b
    uint32_t pad2C;                 // +0x2c

    // Retail: 0x00414a50 | PDB: 0x00413ea0
    ~ShadowDrawable() override;

    // Retail: 0x00415aa0 | PDB: 0x00414ef0
    void Draw(uint32_t pass, D3DSimpleDrawableBase* prev) override;

    bool Compare(uint32_t pass, D3DSimpleDrawableBase* other) override;
};
static_assert(sizeof(ShadowDrawable) == 0x30, "ShadowDrawable size mismatch");

// Retail 0x0c-byte HashList<SimpleDrawable> (0x00f127a8)
struct SimpleDrawableHashList {
    SimpleDrawable** table; // +0x00
    uint32_t mask;          // +0x04
    uint32_t maxIndices;    // +0x08

    // Retail: 0x00414000 | PDB: 0x00413470
    SimpleDrawable* Insert(SimpleDrawable* drawable, uint32_t indexCount);
};
static_assert(sizeof(SimpleDrawableHashList) == 0x0c, "SimpleDrawableHashList size mismatch");

// Retail: 0x00413800 | PDB: 0x00412bf0
void D3D_SetTextureScroll(float scrollOffset);

// Retail: 0x004159c0 | PDB: 0x00414e10
void D3D_InitTextureScroll();

// Retail: 0x00413880 | PDB: 0x00412c70
bool D3D_PreInit();

// Retail: 0x00413930 | PDB: 0x00412d20
void D3D_FinalRelease();

// Retail: 0x00413970 | PDB: 0x00412d60
cdc::TransientHeapAllocator* GetFrameHeap();

// Retail: 0x00413980 | PDB: 0x00412d70
cdc::PCIndexPool* GetIndexPool();

// Retail: 0x00413990 | PDB: 0x00412d80
bool D3D_IsSuspended();

// Retail: 0x004139a0 | PDB: 0x00412e10
bool D3D_Init();

// Retail: 0x00413a20 | PDB: 0x00412e90
void D3D_Shutdown();

// Retail: 0x00413a40 | PDB: 0x00412eb0
void D3D_SetBGColor(uint32_t r, uint32_t g, uint32_t b);

// Retail: 0x00413a60 | PDB: 0x00412ed0
void D3D_SetFog(uint32_t r, uint32_t g, uint32_t b, float fogNear, float fogFar);

// Retail: 0x00413b50 | PDB: 0x00412fc0
void D3D_SetLightOffset(const cdc::Vector3* offset);

// Retail: 0x00413b90 | PDB: 0x00413000
void D3D_SetBendConstants();

// Retail: 0x00413d80 | PDB: 0x004131f0
void D3D_CreateBackbufferCopy();

// Retail: 0x00413dc0 | PDB: 0x00413230
bool D3D_TPageIDZSorted(uint32_t tpageId);

// Retail: 0x00413de0 | PDB: 0x00413250
uint32_t DetermineRenderPass(uint32_t tpageId, bool isReflect);

// Retail: 0x00413e90 | PDB: 0x00413300
cdc::PCDrawableList* GetDrawListByTpageId(uint32_t tpageId, bool isReflect);

// Retail: 0x00413eb0 | PDB: 0x00413320
void D3D_SetIndicesPtr(SimpleDrawable* drawable, uint16_t* endPtr, float sortZ, float zBias);

// Retail: 0x00413ef0 | PDB: 0x00413360
void D3D_GetVB(BONEVERTEX** outVerts, int* outBase, uint32_t count);

// Retail: 0x00413f40 | PDB: 0x004133b0
void D3D_GetShadowVB(SHADOWVERTEX** outVerts, int* outBase, uint32_t count);

// Retail: 0x00413f90 | PDB: 0x00413400
void D3D_ReturnShadowVBVertices(uint32_t unusedCount);

// Retail: 0x00413fc0 | PDB: 0x00413430
void D3D_GetLineVB(void** outVerts, uint32_t count);

// Retail: 0x00414210 | PDB: 0x00413660
void D3D_PrevGen_Init();

// Retail: 0x00414530 | PDB: 0x004139a0
void D3D_BeginScene(bool renderReflection);

// Retail: 0x00414670 | PDB: 0x00413ae0
SimpleDrawable* D3D_GetShadowModelIndicesPtr(ShadowDrawable* shadow, uint32_t tpageId, uint32_t count, uint16_t** outPtr);

// Retail: 0x004146d0 | PDB: 0x00413b40
SimpleDrawable* D3D_GetShadowProjectionIndicesPtr(ShadowDrawable* shadow, uint32_t tpageId, uint32_t count, uint16_t** outPtr);

// Retail: 0x00414740 | PDB: 0x00413bb0
SimpleDrawable* D3D_GetIndicesPtrForPass(uint32_t passIndex, uint32_t tpageId, uint32_t count, uint16_t** outPtr, float texScrollOffset);

// Retail: 0x004147d0 | PDB: 0x00413c40
SimpleDrawable* D3D_GetIndicesPtr(uint32_t tpageId, uint32_t count, uint16_t** outPtr, float texScrollOffset, bool isReflect);

// Retail: 0x00414800 | PDB: 0x00413c70
SimpleDrawable* D3D_GetHUDIndicesPtr(uint32_t tpageId, uint32_t count, uint16_t** outPtr, float sortZ);

// Retail: 0x00414a70 | PDB: 0x00413ec0
void D3D_PrevGen_Shutdown();

// Retail: 0x00414c30 | PDB: 0x00414080
void D3D_ActivateMatrix(float zBias);

// Retail: 0x00414ce0 | PDB: 0x00414130
void D3D_RestoreStateAfterFSFX();

// Retail: 0x00414e50 | PDB: 0x004142a0
void D3D_PrevGen_EndScene();

// Retail: 0x00415630 | PDB: 0x00414a80
void D3D_EndScene();

// Retail: 0x00415680 | PDB: 0x00414ad0
ShadowDrawable* D3D_AllocateShadow();
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Legacy startup wrappers used by mainvm.cpp (map directly to D3D_PreInit / D3D_Init / D3D_FinalRelease / D3D_Shutdown)
bool D3D_InitManager(void);
bool D3D_InitDevice(bool param);
void D3D_ShutdownDevice(void);
void RND_Shutdown(void);

#ifdef __cplusplus
}
#endif

#endif // GAME_PC_D3D_RND_D3D_H
