// ============================================================================
// game/menu/UIItemModel.cpp — Retail-verified decompilation of
// game/menu/UIItemModel.obj
// Retail trl.exe range: 0x004ee160..0x004eecd9 (13 live functions)
// PDB module: game/menu/UIItemModel.obj (tr7.pdb delta -0x1840)
// ============================================================================

#include "game/menu/UIItemModel.h"

#include <cstring>

namespace {

constexpr uintptr_t kAddr_ModelFnTable       = 0x00f16a64;
constexpr uintptr_t kAddr_CurrentStreamUnit  = 0x010e5398; // uint32_t
constexpr uintptr_t kAddr_CameraMatrix       = 0x010fc780; // float[16] (4x4 matrix)
constexpr uintptr_t kAddr_ProjDistance       = 0x010fc854; // float
constexpr uintptr_t kAddr_InputSystem        = 0x011015c0; // void*
constexpr uintptr_t kAddr_FadeGroupAlphas    = 0x011136f8; // float[]
constexpr uintptr_t kAddr_AnimCallback       = 0x00455ba0;

inline uint8_t* BytePtr(void* p)
{
    return reinterpret_cast<uint8_t*>(p);
}

inline void** FnSlots(UIItem* item)
{
    return reinterpret_cast<void**>(item->fnTable);
}

inline void Call_Anim_PlayBlend(void* anim, const void* blendData, int a2, int a3)
{
    using Fn = void (__thiscall*)(void*, const void*, int, int);
    reinterpret_cast<Fn>(0x0041a8b0)(anim, blendData, a2, a3);
}

inline const void* Call_Anim_GetBlendData(Instance* inst, int blendIndex)
{
    return reinterpret_cast<const void* (*)(Instance*, int)>(0x0041acf0)(inst, blendIndex);
}

inline void Call_INSTANCE_SetCurrentStreamUnitID(Instance* inst, uint32_t unitId)
{
    reinterpret_cast<void (*)(Instance*, uint32_t)>(0x00455db0)(inst, unitId);
}

inline void Call_INSTANCE_ReallyRemoveInstance(Instance* inst, int a1, int a2)
{
    reinterpret_cast<void (*)(Instance*, int, int)>(0x00457220)(inst, a1, a2);
}

inline Instance* Call_INSTANCE_BirthObjectNoParent(uint32_t unitId, const float* pos4,
                                                   const float* rot4, void* introData,
                                                   void* object, int a5, int a6)
{
    return reinterpret_cast<Instance* (*)(uint32_t, const float*, const float*,
                                          void*, void*, int, int)>(0x00458600)(
        unitId, pos4, rot4, introData, object, a5, a6);
}

inline void Call_G2AnimSection_SetCallback(void* section, uintptr_t cbAddr, Instance* inst)
{
    using Fn = void (__thiscall*)(void*, uintptr_t, Instance*);
    reinterpret_cast<Fn>(0x00470920)(section, cbAddr, inst);
}

inline void Call_G2AnimSection_Reset(void* section)
{
    using Fn = void (__thiscall*)(void*);
    reinterpret_cast<Fn>(0x004746e0)(section);
}

inline void Call_G2Anim_EnableSection(Instance* inst, int a1, int a2, int lastSeg)
{
    reinterpret_cast<void (*)(Instance*, int, int, int)>(0x004debd0)(inst, a1, a2, lastSeg);
}

inline void Call_G2Anim_Init(Instance* inst, int sectionCount)
{
    reinterpret_cast<void (*)(Instance*, int)>(0x004dec00)(inst, sectionCount);
}

inline void Call_INSTANCE_AnimUpdate(Instance* inst)
{
    reinterpret_cast<void (*)(Instance*)>(0x004dedc0)(inst);
}

inline void Call_INSTANCE_PostTransform1(Instance* inst)
{
    reinterpret_cast<void (*)(Instance*)>(0x004deed0)(inst);
}

inline void Call_INSTANCE_PostTransform2(Instance* inst)
{
    reinterpret_cast<void (*)(Instance*)>(0x004deef0)(inst);
}

inline void Call_INSTANCE_BuildTransforms(Instance* inst)
{
    reinterpret_cast<void (*)(Instance*)>(0x004dfc60)(inst);
}

inline void Call_MatrixToEuler(float* outEuler4, const float* mat4x4, int order)
{
    reinterpret_cast<void (*)(float*, const float*, int)>(0x004e0120)(outEuler4, mat4x4, order);
}

inline uint8_t Call_Input_GetKeyState(void* inputSys, int keyCode)
{
    using Fn = uint8_t (__thiscall*)(void*, int);
    return reinterpret_cast<Fn>(0x004e3bf0)(inputSys, keyCode);
}

inline void Call_UIDrawInfo_Clear(void* drawInfo)
{
    using Fn = void (__thiscall*)(void*);
    reinterpret_cast<Fn>(0x004eb270)(drawInfo);
}

inline void Call_UIDrawInfo_GetDrawColor8(void* drawInfo, float* alphaF,
                                          uint8_t* r, uint8_t* g, uint8_t* b,
                                          float fadeAlpha, bool applyColorAnim)
{
    using Fn = void (__thiscall*)(void*, float*, uint8_t*, uint8_t*, uint8_t*, float, bool);
    reinterpret_cast<Fn>(0x004eb670)(drawInfo, alphaF, r, g, b, fadeAlpha, applyColorAnim);
}

inline void Call_UIDrawInfo_GetTransXYZ(void* drawInfo, float* x, float* y, float* z)
{
    using Fn = void (__thiscall*)(void*, float*, float*, float*);
    reinterpret_cast<Fn>(0x004eb8b0)(drawInfo, x, y, z);
}

inline void Call_UIItem_GetAnchor(UIItem* item, float* ioX, float* ioY, void* drawInfo)
{
    using Fn = void (__thiscall*)(UIItem*, float*, float*, void*);
    reinterpret_cast<Fn>(0x004ebb60)(item, ioX, ioY, drawInfo);
}

inline void* Call_UIMemoryManager_Alloc(int size, int alignMode)
{
    return reinterpret_cast<void* (*)(int, int)>(0x004f3520)(size, alignMode);
}

inline void Call_INSTANCE_SetupUIModel(Instance* inst)
{
    reinterpret_cast<void (*)(Instance*)>(0x00553550)(inst);
}

inline void* Call_STREAM_LoadObject(const char* name, int loadFlag)
{
    return reinterpret_cast<void* (*)(const char*, int)>(0x005d3e00)(name, loadFlag);
}

inline void Call_STREAM_RemoveObject(void* tracker)
{
    reinterpret_cast<void (*)(void*)>(0x005d3f10)(tracker);
}

inline bool Call_STREAM_PollLoadQueue()
{
    return reinterpret_cast<bool (*)()>(0x005d4d50)();
}

inline float* Call_Matrix_MulVec4(float* outVec4, const float* mat4x4, const float* inVec4)
{
    return reinterpret_cast<float* (*)(float*, const float*, const float*)>(0x005dd820)(
        outVec4, mat4x4, inVec4);
}

inline void Call_STREAM_Sync(int flags)
{
    reinterpret_cast<void (*)(int)>(0x005e7130)(flags);
}

// Retail: 0x004ee1f0 | PDB: 0x004efa30 (UIModel_InitInstance)
void UIModel_InitInstance(Instance* inst)
{
    void* obj = *reinterpret_cast<void**>(BytePtr(inst) + 0x94);
    if (*reinterpret_cast<int8_t*>(BytePtr(obj) + 0x04) >= 0) {
        Call_G2Anim_Init(inst, 1);

        void* obj2 = *reinterpret_cast<void**>(BytePtr(inst) + 0x94);
        void** models = *reinterpret_cast<void***>(BytePtr(obj2) + 0x20);
        int8_t curModel = *reinterpret_cast<int8_t*>(BytePtr(inst) + 0xb0);
        void* model = models[curModel];
        uint16_t numSegs = *reinterpret_cast<uint16_t*>(BytePtr(model) + 0x04);
        Call_G2Anim_EnableSection(inst, 0, 0, static_cast<uint16_t>(numSegs - 1));

        void* anim = *reinterpret_cast<void**>(BytePtr(inst) + 0xf4);
        int32_t sectionCount = *reinterpret_cast<int32_t*>(BytePtr(anim) + 0x08);
        for (int32_t i = 0; i < sectionCount; ++i) {
            void* sectionsBase = *reinterpret_cast<void**>(BytePtr(anim) + 0x04);
            Call_G2AnimSection_SetCallback(BytePtr(sectionsBase) + i * 0x5f0, kAddr_AnimCallback, inst);
            anim = *reinterpret_cast<void**>(BytePtr(inst) + 0xf4);
            sectionCount = *reinterpret_cast<int32_t*>(BytePtr(anim) + 0x08);
        }
    }

    Call_INSTANCE_BuildTransforms(inst);
}

} // namespace

// Retail: 0x004ee160 | PDB: 0x004ef9a0
void UIItemModel_SetColor(UIItem* item, uint32_t color)
{
    if ((item->itemFlags & 0x4000u) != 0) {
        return;
    }
    UIItemModel* model = static_cast<UIItemModel*>(item);
    model->runModel->colorAlpha = static_cast<uint8_t>(color >> 24);
    model->runModel->colorBlue  = static_cast<uint8_t>((color >> 16) & 0xffu);
    model->runModel->colorGreen = static_cast<uint8_t>((color >> 8) & 0xffu);
    model->runModel->colorRed   = static_cast<uint8_t>(color & 0xffu);
}

// Retail: 0x004ee1a0 | PDB: 0x004ef9e0
void UIItemModel_ResetColor(UIItem* item)
{
    UIItemModel* model = static_cast<UIItemModel*>(item);
    uint32_t color = model->style->color;
    if ((item->itemFlags & 0x4000u) != 0) {
        return;
    }
    model->runModel->colorAlpha = static_cast<uint8_t>(color >> 24);
    model->runModel->colorBlue  = static_cast<uint8_t>((color >> 16) & 0xffu);
    model->runModel->colorGreen = static_cast<uint8_t>((color >> 8) & 0xffu);
    model->runModel->colorRed   = static_cast<uint8_t>(color & 0xffu);
}

// Retail: 0x004ee1e0 | PDB: 0x004efa20
void UIItemModel::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_ModelFnTable);
}

// Retail: 0x004ee270 | PDB: 0x004efab0
void UIItemModel::RemoveInstance()
{
    if (runModel != nullptr && runModel->instance != nullptr && runModel->refCount == 1) {
        Instance* inst = runModel->instance;
        uint32_t& flags = *reinterpret_cast<uint32_t*>(BytePtr(inst) + 0xa4);
        flags = (flags & ~0x400u) | 0x20u;
        Call_INSTANCE_ReallyRemoveInstance(inst, 0, 0);

        void* tracker = Call_STREAM_LoadObject(name, -1);
        Call_STREAM_RemoveObject(tracker);
        runModel->instance = nullptr;
    }
}

// Retail: 0x004ee2d0 | PDB: 0x004efb10
bool UIItemModel_Init(UIItem* item)
{
    UIItemModel* model = static_cast<UIItemModel*>(item);
    if (model->runModel != nullptr) {
        ++model->runModel->refCount;
        return true;
    }

    UIItemModelRun* run = reinterpret_cast<UIItemModelRun*>(Call_UIMemoryManager_Alloc(0x110, 2));
    model->runModel = run;
    if (run == nullptr) {
        return false;
    }

    run->refCount = 1;
    Call_UIDrawInfo_Clear(model->runModel->drawInfo);
    model->runModel->modelRunFlags = 0;
    model->runModel->modelRotZ     = 0.0f;
    model->runModel->instance      = nullptr;

    if (model->style != nullptr) {
        UIItemModel_SetColor(item, model->style->color);
        return true;
    }
    return false;
}

// Retail: 0x004ee350 | PDB: 0x004efb90
void UIItemModel_Destroy(UIItem* item)
{
    UIItemModel* model = static_cast<UIItemModel*>(item);
    if (model->runModel != nullptr && model->runModel->refCount > 0) {
        model->RemoveInstance();
        --model->runModel->refCount;
        if (model->runModel->refCount == 0) {
            model->runModel = nullptr;
        }
    }
}

// Retail: 0x004ee380 | PDB: 0x004efbc0
void UIItemModel_DoBack(UIItem* item, bool forceRemove)
{
    if (!forceRemove) {
        return;
    }
    UIItemModel* model = static_cast<UIItemModel*>(item);
    if (model->runModel != nullptr && model->runModel->instance != nullptr) {
        uint32_t unitId = *reinterpret_cast<uint32_t*>(kAddr_CurrentStreamUnit);
        if (unitId != 0) {
            Call_INSTANCE_SetCurrentStreamUnitID(model->runModel->instance, unitId);
        }
        *reinterpret_cast<uint32_t*>(BytePtr(model->runModel->instance) + 0xa4) |= 0x800u;
        model->RemoveInstance();
    }
}

// Retail: 0x004ee3d0 | PDB: 0x004efc10
void UIItemModel_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    if ((item->itemFlags & 0x8000u) != 0) {
        return;
    }
    UIItemModel* model = static_cast<UIItemModel*>(item);
    std::memcpy(model->runModel->drawInfo, drawInfo, 0xe0);

    if ((model->runModel->modelRunFlags & 0xf) != 0) {
        using DoFrontFn = void (*)(UIItem*);
        reinterpret_cast<DoFrontFn>(FnSlots(item)[0x08 / 4])(item);
    }
}

// Retail: 0x004ee410 | PDB: 0x004efc50
bool UIItemModel::LoadInstance()
{
    void* tracker = Call_STREAM_LoadObject(name, 1);
    if (tracker == nullptr) {
        return false;
    }

    while (*reinterpret_cast<int16_t*>(BytePtr(tracker) + 0x0e) != 2) {
        if (!Call_STREAM_PollLoadQueue()) {
            break;
        }
        Call_STREAM_Sync(0);
    }

    uint8_t* intro = runModel->introData;
    *reinterpret_cast<uint32_t*>(intro + 0x00) = 1;
    *reinterpret_cast<uint32_t*>(intro + 0x04) = 0;
    *reinterpret_cast<uint32_t*>(intro + 0x08) = 0;
    *reinterpret_cast<uint8_t*>(intro + 0x0c)  = modelIndex;
    *reinterpret_cast<uint16_t*>(intro + 0x10) = 0;
    *reinterpret_cast<uint16_t*>(intro + 0x12) = 0;

    float zeroPos[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float zeroRot[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    uint32_t unitId = *reinterpret_cast<uint32_t*>(kAddr_CurrentStreamUnit);
    void* object = *reinterpret_cast<void**>(BytePtr(tracker) + 0x08);

    runModel->instance = Call_INSTANCE_BirthObjectNoParent(
        unitId, zeroPos, zeroRot, intro, object, 0, 0);
    if (runModel->instance == nullptr) {
        return false;
    }

    Instance* inst = runModel->instance;
    *reinterpret_cast<uint32_t*>(BytePtr(inst) + 0xa4) |= 0x400u;
    uint32_t& flags2 = *reinterpret_cast<uint32_t*>(BytePtr(inst) + 0xa8);
    flags2 = (flags2 & ~0x40u) | 0x20000000u | 0x10000u | 0x20000u | 0x100000u;

    Call_INSTANCE_SetupUIModel(inst);
    UIModel_InitInstance(runModel->instance);

    inst = runModel->instance;
    void* obj = *reinterpret_cast<void**>(BytePtr(inst) + 0x94);
    if (*reinterpret_cast<int8_t*>(BytePtr(obj) + 0x04) >= 0) {
        void* anim = *reinterpret_cast<void**>(BytePtr(inst) + 0xf4);
        if (anim != nullptr) {
            Call_G2AnimSection_Reset(*reinterpret_cast<void**>(BytePtr(anim) + 0x04));

            if (defaultAnimBlendIndex >= 0) {
                const void* blendSrc = Call_Anim_GetBlendData(runModel->instance, defaultAnimBlendIndex);
                if (blendSrc != nullptr) {
                    uint8_t blendCopy[32];
                    std::memcpy(blendCopy, blendSrc, sizeof(blendCopy));
                    blendCopy[0x17] = 0;
                    void* instAnim = *reinterpret_cast<void**>(BytePtr(runModel->instance) + 0xf4);
                    Call_Anim_PlayBlend(instAnim, blendCopy, 0, 1);
                }
            }

            Call_INSTANCE_BuildTransforms(runModel->instance);
            Call_INSTANCE_PostTransform1(runModel->instance);
            Call_INSTANCE_PostTransform2(runModel->instance);
        }
    }

    *reinterpret_cast<uint32_t*>(BytePtr(runModel->instance) + 0xa4) |= 0x800u;
    Call_STREAM_Sync(0);
    return true;
}

// Retail: 0x004ee670 | PDB: 0x004efea0
void UIItemModel::PositionObjectForCamera()
{
    float ax = anchorX;
    float ay = anchorY;
    float az = static_cast<float>(anchorZ);
    Call_UIItem_GetAnchor(this, &ax, &ay, runModel->drawInfo);

    if ((itemFlags & 0x0100u) == 0) {
        Call_UIDrawInfo_GetTransXYZ(runModel->drawInfo, &ax, &ay, &az);
    }

    if ((itemFlags & 0x1000u) != 0) {
        const float* drawAnchor = reinterpret_cast<const float*>(runModel->drawInfo);
        if (drawAnchor[0] == 0.0f && drawAnchor[1] == 0.0f) {
            *reinterpret_cast<uint32_t*>(BytePtr(runModel->instance) + 0xa4) |= 0x800u;
            Call_INSTANCE_PostTransform1(runModel->instance);
            Call_INSTANCE_PostTransform2(runModel->instance);
            return;
        }
    }

    Instance* inst = runModel->instance;
    void* obj = *reinterpret_cast<void**>(BytePtr(inst) + 0x94);
    if (*reinterpret_cast<int8_t*>(BytePtr(obj) + 0x04) >= 0) {
        void* anim = *reinterpret_cast<void**>(BytePtr(inst) + 0xf4);
        void* sec = *reinterpret_cast<void**>(BytePtr(anim) + 0x04);
        *reinterpret_cast<uint8_t*>(BytePtr(sec) + 0x14e) &= static_cast<uint8_t>(~0x04u);
        Call_INSTANCE_AnimUpdate(runModel->instance);
    }

    float projDist = *reinterpret_cast<float*>(kAddr_ProjDistance);
    const float* fadeAlphas = reinterpret_cast<const float*>(kAddr_FadeGroupAlphas);

    *reinterpret_cast<uint8_t*>(BytePtr(runModel->instance) + 0xd0) = 0;
    *reinterpret_cast<float*>(BytePtr(runModel->instance) + 0xcc) = 1.0f - fadeAlphas[fadeGroupID];

    float alphaF = static_cast<float>(runModel->colorAlpha);
    uint8_t r = runModel->colorRed;
    uint8_t g = runModel->colorGreen;
    uint8_t b = runModel->colorBlue;
    bool applyColorAnim = ((itemFlags & 0x0200u) != 0x0200u);
    Call_UIDrawInfo_GetDrawColor8(runModel->drawInfo, &alphaF, &r, &g, &b,
                                  fadeAlphas[fadeGroupID], applyColorAnim);

    if (alphaF != 128.0f) {
        *reinterpret_cast<float*>(BytePtr(runModel->instance) + 0xcc) =
            1.0f - alphaF * (1.0f / 128.0f);
    }

    inst = runModel->instance;
    uint32_t& instFlags = *reinterpret_cast<uint32_t*>(BytePtr(inst) + 0xa4);
    if (*reinterpret_cast<float*>(BytePtr(inst) + 0xcc) > 0.0f) {
        instFlags |= 0x40000000u;
    } else {
        instFlags &= ~0x40000800u;
    }

    *reinterpret_cast<uint8_t*>(BytePtr(runModel->instance) + 0xd3) = r;
    *reinterpret_cast<uint8_t*>(BytePtr(runModel->instance) + 0xd4) = g;
    *reinterpret_cast<uint8_t*>(BytePtr(runModel->instance) + 0xd5) = b;
    *reinterpret_cast<uint32_t*>(BytePtr(runModel->instance) + 0xa8) |= 0x40000000u;

    float invProj = 1.0f / projDist;
    float zScale = invProj * az;
    float camPos[4] = {
        (ax * 512.0f - 256.0f) * zScale,
        (ay * 384.0f - 192.0f) * zScale,
        az,
        0.0f
    };

    const float* camMat = reinterpret_cast<const float*>(kAddr_CameraMatrix);
    float worldPos[4];
    float* resPos = Call_Matrix_MulVec4(worldPos, camMat, camPos);
    std::memcpy(BytePtr(runModel->instance) + 0x10, resPos, 16);

    float unitScale = invProj * 512.0f;
    *reinterpret_cast<float*>(BytePtr(runModel->instance) + 0x54) = unitScale * scaleX;
    *reinterpret_cast<float*>(BytePtr(runModel->instance) + 0x50) = unitScale * scaleX;
    *reinterpret_cast<float*>(BytePtr(runModel->instance) + 0x58) = unitScale * scaleY;

    float rotMat[16];
    std::memcpy(rotMat, camMat, sizeof(rotMat));
    float row1[4] = { rotMat[4], rotMat[5], rotMat[6], rotMat[7] };
    rotMat[4]  = rotMat[8];
    rotMat[5]  = rotMat[9];
    rotMat[6]  = rotMat[10];
    rotMat[7]  = rotMat[11];
    rotMat[8]  = -row1[0];
    rotMat[9]  = -row1[1];
    rotMat[10] = -row1[2];
    rotMat[11] = -row1[3];

    float euler[4];
    Call_MatrixToEuler(euler, rotMat, 0x15);

    if (((modelFlags >> 15) & 1u) != 0) {
        euler[2] += 1.5707963705062866f;
    }

    void* inputSys = *reinterpret_cast<void**>(kAddr_InputSystem);
    if ((Call_Input_GetKeyState(inputSys, 0x14b) & 0x04u) != 0) {
        runModel->modelRotZ -= rotZStickSpeed * 0.01745329238474369f;
    }
    inputSys = *reinterpret_cast<void**>(kAddr_InputSystem);
    if ((Call_Input_GetKeyState(inputSys, 0x14d) & 0x04u) != 0) {
        runModel->modelRotZ += rotZStickSpeed * 0.01745329238474369f;
    }

    euler[2] += runModel->modelRotZ;
    std::memcpy(BytePtr(runModel->instance) + 0x30, euler, 16);

    *reinterpret_cast<uint32_t*>(BytePtr(runModel->instance) + 0xa8) |= 0x80000000u;
    Call_INSTANCE_BuildTransforms(runModel->instance);
    *reinterpret_cast<uint32_t*>(BytePtr(runModel->instance) + 0xa8) &= ~0x00000001u;
    *reinterpret_cast<uint32_t*>(BytePtr(runModel->instance) + 0xa4) |= 0x00000200u;

    Call_INSTANCE_PostTransform1(runModel->instance);
    Call_INSTANCE_PostTransform2(runModel->instance);
}

// Retail: 0x004eec00 | PDB: 0x004f0430
void UIItemModel_DoFront(UIItem* item)
{
    UIItemModel* model = static_cast<UIItemModel*>(item);
    if (model->runModel != nullptr && model->runModel->instance == nullptr) {
        model->LoadInstance();
    }

    if (model->runModel == nullptr || model->runModel->instance == nullptr) {
        return;
    }

    uint32_t unitId = *reinterpret_cast<uint32_t*>(kAddr_CurrentStreamUnit);
    if ((model->runModel->modelRunFlags & 0xf) != 0) {
        if (unitId != 0) {
            Call_INSTANCE_SetCurrentStreamUnitID(model->runModel->instance, unitId);
        }
        --model->runModel->modelRunFlags;
        model->PositionObjectForCamera();
        if ((model->runModel->modelRunFlags & 0xf) <= 2) {
            *reinterpret_cast<uint32_t*>(BytePtr(model->runModel->instance) + 0xa4) &= ~0x800u;
        }
    } else {
        if (unitId != 0) {
            Call_INSTANCE_SetCurrentStreamUnitID(model->runModel->instance, unitId);
        }
        model->runModel->modelRunFlags |= 4;
        *reinterpret_cast<uint32_t*>(BytePtr(model->runModel->instance) + 0xa4) |= 0x800u;
        Call_INSTANCE_PostTransform1(model->runModel->instance);
        Call_INSTANCE_PostTransform2(model->runModel->instance);
    }
}

// Retail: 0x004eecc0 | PDB: 0x004f04f0
int UIItemModel_Process(UIItem* item, UIMenu* /*menu*/, int /*ctrl*/)
{
    UIItemModel* model = static_cast<UIItemModel*>(item);
    if (model->runModel != nullptr && model->runModel->instance != nullptr) {
        model->PositionObjectForCamera();
    }
    return 0;
}
