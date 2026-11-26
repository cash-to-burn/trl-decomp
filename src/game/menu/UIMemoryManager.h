#ifndef GAME_MENU_UIMEMORYMANAGER_H
#define GAME_MENU_UIMEMORYMANAGER_H

#include <cstddef>
#include <cstdint>

namespace UIMemoryManager {

// PDB TI: 0x9b07 / size: 0x2c (44 bytes)
struct LinearMemoryManager {
    uint8_t* endMark;      // 0x00
    uint8_t* currentFree;  // 0x04
    uint8_t* markStack[8]; // 0x08
    int32_t topIndex;      // 0x28

    void* Alloc(int size, int alignMode); // 0x004f3220 (PDB: 0x004f4a30)
};
static_assert(sizeof(LinearMemoryManager) == 0x2c, "LinearMemoryManager size mismatch");
static_assert(offsetof(LinearMemoryManager, endMark) == 0x00, "LinearMemoryManager::endMark offset mismatch");
static_assert(offsetof(LinearMemoryManager, currentFree) == 0x04, "LinearMemoryManager::currentFree offset mismatch");
static_assert(offsetof(LinearMemoryManager, markStack) == 0x08, "LinearMemoryManager::markStack offset mismatch");
static_assert(offsetof(LinearMemoryManager, topIndex) == 0x28, "LinearMemoryManager::topIndex offset mismatch");

void Init(int totalBytes);                   // 0x004f3270 (PDB: 0x004f4a80)
void InitHUD(int totalBytes);                // 0x004f32c0 (PDB: 0x004f4ad0)
void Destroy();                              // 0x004f3310 (PDB: 0x004f4b20)
void DestroyHUD();                           // 0x004f3370 (PDB: 0x004f4b80)
void SetMemoryMode(int mode);                // 0x004f33f0 (PDB: 0x004f4c00)
void SetHeapAlloc(bool useHeap);             // 0x004f3400 (PDB: 0x004f4c10)
void PushMark();                             // 0x004f3410 (PDB: 0x004f4c20)
void PopMark();                              // 0x004f3460 (PDB: 0x004f4c70)
void PopAllMarks();                          // 0x004f34c0 (PDB: 0x004f4cd0)
void* Alloc(int size, int alignMode = 2);    // 0x004f3520 (PDB: 0x004f4d30)
bool IsHeapAlloced(const void* ptr);         // 0x004f35f0 (PDB: 0x004f4e00)
int MemoryUsed();                            // PDB: 0x004f4e80 (/OPT:REF stripped in retail)
int MemoryFree();                            // PDB: 0x004f4eb0 (/OPT:REF stripped in retail)
int MemoryTotal();                           // 0x004f3670 (PDB: 0x004f4ee0)

} // namespace UIMemoryManager

#endif // GAME_MENU_UIMEMORYMANAGER_H
