#ifndef GAME_MENU_UIMEMORYMANAGER_H
#define GAME_MENU_UIMEMORYMANAGER_H

#include <cstddef>
#include <cstdint>

namespace UIMemoryManager {

struct LinearMemoryManager {
    uint8_t* m_base;
    size_t m_totalSize;
    size_t m_offset;
    size_t m_marks[8];
    int m_markCount;

    void* Alloc(size_t size, size_t align = 16); // PDB: 0x004f4a30
};

void Init(size_t totalBytes);       // PDB: 0x004f4a80
void InitHUD(size_t totalBytes);    // PDB: 0x004f4ad0
void Destroy();                     // PDB: 0x004f4b20
void DestroyHUD();                  // PDB: 0x004f4b80
void SetMemoryMode(int mode);       // PDB: 0x004f4c00
void SetHeapAlloc(bool useHeap);    // PDB: 0x004f4c10
void PushMark();                    // PDB: 0x004f4c20
void PopMark();                     // PDB: 0x004f4c70
void PopAllMarks();                 // PDB: 0x004f4cd0
void* Alloc(size_t size);           // PDB: 0x004f4d30
bool IsHeapAlloced(const void* ptr);// PDB: 0x004f4e00
size_t MemoryUsed();                // PDB: 0x004f4e80
size_t MemoryFree();                // PDB: 0x004f4eb0
size_t MemoryTotal();               // PDB: 0x004f4ee0

} // namespace UIMemoryManager

#endif // GAME_MENU_UIMEMORYMANAGER_H
