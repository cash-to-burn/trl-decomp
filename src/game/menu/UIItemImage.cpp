// ============================================================================
// game/menu/UIItemImage.cpp — Retail-verified decompilation of
// game/menu/UIItemImage.obj
// Retail trl.exe range: 0x004ec6e0..0x004ecec7 (14 live functions:
//   5 UIImageManager + 9 UIItemImage)
// PDB module: game/menu/UIItemImage.obj (tr7.pdb delta -0x1840)
// ============================================================================

#include "game/menu/UIItemImage.h"

#include <cstring>

namespace {

constexpr uintptr_t kAddr_ImageCacheEntries = 0x01113740; // UIImageManager::Entry[16]
constexpr uintptr_t kAddr_ImageCacheCount   = 0x01113800; // int32_t
constexpr uintptr_t kAddr_ImageFnTable      = 0x00f1699c;
constexpr uintptr_t kAddr_ScreenScaleX      = 0x010fc860;
constexpr uintptr_t kAddr_ScreenScaleY      = 0x010fc864;
constexpr uintptr_t kAddr_MemMgrInitFlag    = 0x01159cf4;
constexpr uintptr_t kAddr_MemMgrInstance    = 0x01159cfc;

constexpr int kMaxCachedImages = 16;

inline UIImageManager::Entry* ImageCacheEntries()
{
    return reinterpret_cast<UIImageManager::Entry*>(kAddr_ImageCacheEntries);
}

inline int32_t& ImageCacheCount()
{
    return *reinterpret_cast<int32_t*>(kAddr_ImageCacheCount);
}

inline void Call_IMAGE_Free(void* img)
{
    reinterpret_cast<void (*)(void*)>(0x00401410)(img);
}

inline void* Call_IMAGE_Load(const char* name)
{
    return reinterpret_cast<void* (*)(const char*)>(0x00401480)(name);
}

inline void Call_IMAGE_DrawRGBA(void* img, float x, float y, float w, float h, float z,
                                float r, float g, float b, float a, int alphaBlend)
{
    reinterpret_cast<void (*)(void*, float, float, float, float, float,
                              float, float, float, float, int)>(0x00401530)(
        img, x, y, w, h, z, r, g, b, a, alphaBlend);
}

inline void Call_IMAGE_GetDims(void* img, int32_t* outW, int32_t* outH)
{
    reinterpret_cast<void (*)(void*, int32_t*, int32_t*)>(0x004018f0)(img, outW, outH);
}

inline void Call_IMAGE_DrawRGB(void* img, float x, float y, float w, float h, float z,
                               float r, float g, float b)
{
    reinterpret_cast<void (*)(void*, float, float, float, float, float,
                              float, float, float)>(0x00401910)(
        img, x, y, w, h, z, r, g, b);
}

inline bool Call_IsWidescreen()
{
    return reinterpret_cast<bool (*)()>(0x0040c6b0)();
}

inline int Call_UIAnimGroupSets_GetMaxAnimCount(UIAnimGroupSets* groupSets)
{
    using Fn = int (__thiscall*)(UIAnimGroupSets*);
    return reinterpret_cast<Fn>(0x004e8720)(groupSets);
}

inline void Call_UIAnimRun_Reset(UIAnimRun* run)
{
    using Fn = void (__thiscall*)(UIAnimRun*);
    reinterpret_cast<Fn>(0x004e8750)(run);
}

inline void Call_UIAnimRun_PopFromDrawInfo(UIAnimRun* run, UIDrawInfo* drawInfo)
{
    using Fn = void (__thiscall*)(UIAnimRun*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004e8810)(run, drawInfo);
}

inline void Call_UIAnimRun_PushToDrawInfo(UIAnimRun* run, UIDrawInfo* drawInfo, int flags)
{
    using Fn = void (__thiscall*)(UIAnimRun*, UIDrawInfo*, int);
    reinterpret_cast<Fn>(0x004e8880)(run, drawInfo, flags);
}

inline void Call_UIDrawInfo_GetDrawColorF(UIDrawInfo* info, float* a, float* r, float* g, float* b,
                                          float alphaMod, bool applyColorAnim)
{
    using Fn = void (__thiscall*)(UIDrawInfo*, float*, float*, float*, float*, float, bool);
    reinterpret_cast<Fn>(0x004eb760)(info, a, r, g, b, alphaMod, applyColorAnim);
}

inline void Call_UIDrawInfo_GetTransXYZ(UIDrawInfo* info, float* x, float* y, float* z)
{
    using Fn = void (__thiscall*)(UIDrawInfo*, float*, float*, float*);
    reinterpret_cast<Fn>(0x004eb8b0)(info, x, y, z);
}

inline void Call_UIDrawInfo_GetScaleXYZ(UIDrawInfo* info, float* sx, float* sy, float* sz)
{
    using Fn = void (__thiscall*)(UIDrawInfo*, float*, float*, float*);
    reinterpret_cast<Fn>(0x004eb980)(info, sx, sy, sz);
}

inline void Call_UIItem_GetAnchor(UIItem* item, float* ioX, float* ioY, UIDrawInfo* drawInfo)
{
    using Fn = void (__thiscall*)(UIItem*, float*, float*, UIDrawInfo*);
    reinterpret_cast<Fn>(0x004ebb60)(item, ioX, ioY, drawInfo);
}

inline void* Call_UIMemoryManager_Alloc(int size, int alignMode)
{
    return reinterpret_cast<void* (*)(int, int)>(0x004f3520)(size, alignMode);
}

inline bool Call_UIMemoryManager_IsHeapAlloc(void* ptr)
{
    return reinterpret_cast<bool (*)(void*)>(0x004f35f0)(ptr);
}

inline void Call_UIMenu_OnChangeSound(UIMenu* menu)
{
    using Fn = void (__thiscall*)(UIMenu*);
    reinterpret_cast<Fn>(0x004f3fb0)(menu);
}

inline float Call_UIScreen_GetBaseZ()
{
    return reinterpret_cast<float (*)()>(0x004f7030)();
}

inline void Call_MemMgr_Free(void* ptr)
{
    if (*reinterpret_cast<uint8_t*>(kAddr_MemMgrInitFlag) == 0) {
        reinterpret_cast<void (*)()>(0x005d9a00)();
    }
    void* mgr = *reinterpret_cast<void**>(kAddr_MemMgrInstance);
    void** vtable = *reinterpret_cast<void***>(mgr);
    using FreeFn = void (__thiscall*)(void*, void*);
    reinterpret_cast<FreeFn>(vtable[0x38 / 4])(mgr, ptr);
}

inline void Call_STREAM_Sync(int flags)
{
    reinterpret_cast<void (*)(int)>(0x005e7130)(flags);
}

// Retail: 0x004ec700 | PDB: 0x004edf40 (UIImageManager::BaseFreeImage)
void BaseFreeImage(int index)
{
    UIImageManager::Entry* entries = ImageCacheEntries();
    Call_IMAGE_Free(entries[index].image);
    entries[index].image = nullptr;

    int32_t count = ImageCacheCount();
    if (count > 1 && index + 1 != count) {
        entries[index] = entries[count - 1];
    }
    ImageCacheCount() = count - 1;
}

} // namespace

namespace UIImageManager {

// Retail: 0x004ec6e0 | PDB: 0x004edf20
void Init()
{
    std::memset(ImageCacheEntries(), 0, sizeof(Entry) * kMaxCachedImages);
    ImageCacheCount() = 0;
}

// Retail: 0x004ec760 | PDB: 0x004edfa0
void Process()
{
    Entry* entries = ImageCacheEntries();
    for (int i = ImageCacheCount() - 1; i >= 0; --i) {
        if (entries[i].refCount < 0) {
            ++entries[i].refCount;
            if (entries[i].refCount == 0) {
                BaseFreeImage(i);
            }
        }
    }
}

// Retail: 0x004ec7a0 | PDB: 0x004edfe0 (UIImageManager::LoadImageA)
void* LoadImageEntry(const char* name, uint32_t /*bufferSize*/)
{
    Entry* entries = ImageCacheEntries();
    int32_t count = ImageCacheCount();

    for (int i = 0; i < count; ++i) {
        if (entries[i].image != nullptr && std::strcmp(entries[i].name, name) == 0) {
            if (entries[i].refCount >= 0) {
                ++entries[i].refCount;
            } else {
                entries[i].refCount = 1;
            }
            return entries[i].image;
        }
    }

    if (count + 1 >= kMaxCachedImages) {
        return nullptr;
    }

    Call_STREAM_Sync(0);
    void* img = Call_IMAGE_Load(name);
    entries[count].image = img;
    Call_STREAM_Sync(0);

    if (entries[count].image == nullptr) {
        return nullptr;
    }

    entries[count].name = name;
    entries[count].refCount = 1;
    ImageCacheCount() = ImageCacheCount() + 1;
    return entries[count].image;
}

// Retail: 0x004ec880 | PDB: 0x004ee0c0
void FreeImage(const char* name, int delayFrames)
{
    Entry* entries = ImageCacheEntries();
    for (int i = 0; i < ImageCacheCount(); ++i) {
        if (std::strcmp(entries[i].name, name) == 0 && entries[i].refCount > 0) {
            --entries[i].refCount;
            if (entries[i].refCount == 0) {
                if (delayFrames > 0) {
                    entries[i].refCount = -delayFrames;
                } else {
                    BaseFreeImage(i);
                }
            }
            return;
        }
    }
}

} // namespace UIImageManager

// Retail: 0x004ec8f0 | PDB: 0x004ee130
UIAnimRun* UIItemImage_GetAnimRun(UIItem* item)
{
    UIItemImageRunData* run = static_cast<UIItemImage*>(item)->runImage;
    return (run != nullptr) ? &run->animRun : nullptr;
}

// Retail: 0x004ec910 | PDB: 0x004ee150
UIAnimGroupSets* UIItemImage_GetAnimGroupSets(UIItem* item)
{
    return static_cast<UIItemImage*>(item)->animGroup;
}

// Retail: 0x004ec920 | PDB: 0x004ee160
const char* UIItemImage::GetCurrentImageName() const
{
    bool wide = Call_IsWidescreen();
    if (imageListCount != 0 && currentImage != -1) {
        const UIImageItem& entry = ExtraImages()[currentImage];
        if (wide && std::strcmp(entry.widename, "none") != 0) {
            return entry.widename;
        }
        return entry.filename;
    }

    if (wide && std::strcmp(widename, "none") != 0) {
        return widename;
    }
    return filename;
}

// Retail: 0x004ec9a0 | PDB: 0x004ee1e0
int UIItemImage::ProcessImage(UIMenu* menu, int ctrl)
{
    if (imageListCount <= 0) {
        return 0;
    }

    if (ctrl == 3) {
        --currentImage;
        if (currentImage < 0) {
            currentImage = static_cast<int16_t>(imageListCount - 1);
        }
        if (menu != nullptr) {
            Call_UIMenu_OnChangeSound(menu);
        }
        return 3;
    }

    if (ctrl == 4) {
        if (currentImage < 0) {
            currentImage = 0;
        }
        ++currentImage;
        if (currentImage >= imageListCount) {
            currentImage = 0;
        }
        if (menu != nullptr) {
            Call_UIMenu_OnChangeSound(menu);
        }
        return 4;
    }

    return 0;
}

// Retail: 0x004eca30 | PDB: 0x004ee270
void UIItemImage_Draw(UIItem* item, UIDrawInfo* drawInfo)
{
    UIItemImage* imgItem = static_cast<UIItemImage*>(item);
    bool dynamicLoad = ((imgItem->imageFlag >> 13) & 1u) != 0;

    if ((imgItem->itemFlags & 0x8000u) != 0) {
        return;
    }
    if (!dynamicLoad && imgItem->image == nullptr) {
        return;
    }

    float ax = imgItem->anchorX;
    float ay = imgItem->anchorY;
    float az = imgItem->anchorZ;
    float w  = imgItem->width;
    float h  = imgItem->height;
    float sx = 1.0f;
    float sy = 1.0f;
    float sz = 1.0f;

    if (imgItem->runImage != nullptr) {
        Call_UIAnimRun_PushToDrawInfo(&imgItem->runImage->animRun, drawInfo, 1);
    }

    Call_UIItem_GetAnchor(imgItem, &ax, &ay, drawInfo);

    if ((imgItem->itemFlags & 0x0080u) == 0) {
        Call_UIDrawInfo_GetScaleXYZ(drawInfo, &sx, &sy, &sz);
        if (sx <= 0.0f || sy <= 0.0f) {
            if (imgItem->runImage != nullptr) {
                Call_UIAnimRun_PopFromDrawInfo(&imgItem->runImage->animRun, drawInfo);
            }
            return;
        }
    }

    if (dynamicLoad) {
        imgItem->image = UIImageManager::LoadImageEntry(
            imgItem->GetCurrentImageName(), imgItem->bufferSize);
        if (imgItem->image == nullptr) {
            if (imgItem->runImage != nullptr) {
                Call_UIAnimRun_PopFromDrawInfo(&imgItem->runImage->animRun, drawInfo);
            }
            return;
        }
    }

    if (w == 0.0f || h == 0.0f) {
        int32_t imgW = 0;
        int32_t imgH = 0;
        Call_IMAGE_GetDims(imgItem->image, &imgW, &imgH);
        if (w == 0.0f) {
            w = static_cast<float>(imgW) * (1.0f / 512.0f);
        }
        if (h == 0.0f) {
            h = static_cast<float>(imgH) * (1.0f / 448.0f);
        }
    }

    if ((imgItem->itemFlags & 0x0100u) == 0) {
        Call_UIDrawInfo_GetTransXYZ(drawInfo, &ax, &ay, &az);
    }

    az = az * sz + Call_UIScreen_GetBaseZ();
    w *= sx;
    h *= sy;

    if ((imgItem->imageFlag & 0x4000u) != 0) {
        float scaleX = *reinterpret_cast<float*>(kAddr_ScreenScaleX);
        float scaleY = *reinterpret_cast<float*>(kAddr_ScreenScaleY);
        ax = (ax - 0.5f) * scaleX + 0.5f;
        ay = (ay - 0.5f) * scaleY + 0.5f;
        w *= scaleX;
        h *= scaleY;
    }

    if (imgItem->alignHorz == 1) {
        ax -= static_cast<float>(static_cast<double>(w) * 0.5);
    } else if (imgItem->alignHorz == 2) {
        ax -= w;
    }

    if (imgItem->alignVert == 1) {
        ay -= static_cast<float>(static_cast<double>(h) * 0.5);
    } else if (imgItem->alignVert == 2) {
        ay -= h;
    }

    float cr = imgItem->r;
    float cg = imgItem->g;
    float cb = imgItem->b;
    float ca = imgItem->a;
    bool applyColorAnim = ((imgItem->itemFlags & 0x0200u) != 0x0200u);
    Call_UIDrawInfo_GetDrawColorF(drawInfo, &ca, &cr, &cg, &cb, 1.0f, applyColorAnim);

    if ((imgItem->imageFlag & 0x8000u) != 0) {
        Call_IMAGE_DrawRGBA(imgItem->image, ax, ay, w, h, az, cr, cg, cb, ca, 1);
    } else {
        Call_IMAGE_DrawRGB(imgItem->image, ax, ay, w, h, az, cr, cg, cb);
    }

    if (dynamicLoad) {
        UIImageManager::FreeImage(imgItem->GetCurrentImageName(), 2);
        imgItem->image = nullptr;
    }

    if (imgItem->runImage != nullptr) {
        Call_UIAnimRun_PopFromDrawInfo(&imgItem->runImage->animRun, drawInfo);
    }
}

// Retail: 0x004ecd90 | PDB: 0x004ee5d0
void UIItemImage::SetVirtualTable()
{
    fnTable = reinterpret_cast<UIItemFnTable*>(kAddr_ImageFnTable);
}

// Retail: 0x004ecda0 | PDB: 0x004ee5e0
bool UIItemImage_Init(UIItem* item)
{
    UIItemImage* imgItem = static_cast<UIItemImage*>(item);
    UIItemImageRunData* run = imgItem->runImage;

    if (run == nullptr) {
        if (imgItem->animGroup != nullptr) {
            int maxSounds = Call_UIAnimGroupSets_GetMaxAnimCount(imgItem->animGroup);
            run = reinterpret_cast<UIItemImageRunData*>(
                Call_UIMemoryManager_Alloc(maxSounds * 4 + 0x10, 2));
            imgItem->runImage = run;
            if (run != nullptr) {
                run->refCount = 1;
                imgItem->runImage->animRun.soundCount = maxSounds;
                Call_UIAnimRun_Reset(&imgItem->runImage->animRun);
            }
        }
    } else {
        ++run->refCount;
    }

    if (((imgItem->imageFlag >> 13) & 1u) != 0) {
        imgItem->image = nullptr;
        return true;
    }

    imgItem->image = UIImageManager::LoadImageEntry(
        imgItem->GetCurrentImageName(), imgItem->bufferSize);
    return imgItem->image != nullptr;
}

// Retail: 0x004ece30 | PDB: 0x004ee670
void UIItemImage_Destroy(UIItem* item)
{
    UIItemImage* imgItem = static_cast<UIItemImage*>(item);
    UIItemImageRunData* run = imgItem->runImage;

    if (run != nullptr) {
        --run->refCount;
        if (imgItem->runImage->refCount <= 0) {
            if (Call_UIMemoryManager_IsHeapAlloc(imgItem->runImage)) {
                Call_MemMgr_Free(imgItem->runImage);
            }
            imgItem->runImage = nullptr;
        }
    }

    if (imgItem->image != nullptr) {
        UIImageManager::FreeImage(imgItem->GetCurrentImageName(), 1);
    }
}

// Retail: 0x004ecea0 | PDB: 0x004ee6e0
int UIItemImage_Process(UIItem* item, UIMenu* menu, int ctrl)
{
    if ((ctrl == 3 || ctrl == 4) && (item->itemFlags & 0x8000u) == 0) {
        return static_cast<UIItemImage*>(item)->ProcessImage(menu, ctrl);
    }
    return 0;
}
