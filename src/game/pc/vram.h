#ifndef GAME_PC_VRAM_H
#define GAME_PC_VRAM_H

#include "game/resolve/resolvesection.h"

#include <cstddef>
#include <cstdint>

struct Object;
struct ObjectTracker;
struct StreamUnit;

// Retail: 0x004031b0 | PDB: 0x004037d0
void VRAM_InitVramBlockCache();

// Retail: 0x004031d0 | PDB: 0x004037f0
bool VRAM_TPageIDLoaded(uint32_t tpageID);

// Retail: 0x00403200 | PDB: 0x00403820
void VRAM_UpdateObject(ObjectTracker* tracker);

// Retail: 0x00403310 | PDB: 0x00403930
void VRAM_UpdateUnit(StreamUnit* unit);

// PDB: TextureSection (size 0x0c, vtable 0x00efd58c)
class TextureSection : public ResolveSection {
public:
    TextureSection() : m_state(0), m_dataSize(0) {}

    // Retail: 0x004034e0 | PDB: 0x00403b00
    unsigned int StartResource(int id, unsigned short type, unsigned int size, bool& loaded) override;
    // Retail: 0x00403530 | PDB: 0x00403b50
    void UpdateResourceA(unsigned int handle, int arg1, unsigned int arg2) override;
    // Retail: 0x00403550 | PDB: 0x00403b70
    void ReleaseResource(unsigned int handle) override;
    // Retail: 0x00403590 | PDB: 0x00403bb0
    unsigned int HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset) override;
    // PDB: 0x0055d060
    void HandleResourceEnd(unsigned int handle, const SectionInfo& info) override;
    // PDB: 0x004990d0
    void HandleResourceCancel(unsigned int handle) override;
    // PDB: 0x0061c550
    bool CanUpdate() override;
    // PDB: 0x005de930
    void* GetBasePointer(unsigned int handle) override;
    // PDB: 0x005de930
    unsigned int GetSize(unsigned int handle) override;
    // Retail: 0x00403650 | PDB: 0x00403c70
    unsigned int GetRefCount(unsigned int handle) override;
    // Retail: 0x00403670 | PDB: 0x00403c90
    unsigned int FindResourceA(int id) override;

private:
    int32_t m_state;     // 0x04
    uint32_t m_dataSize; // 0x08
};
static_assert(sizeof(TextureSection) == 0x0c, "TextureSection size mismatch");

// Retail: 0x00403690 | PDB: 0x00403cb0
ResolveSection* CreateTextureSection();

#endif // GAME_PC_VRAM_H
