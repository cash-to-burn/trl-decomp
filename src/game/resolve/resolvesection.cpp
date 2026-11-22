#include "game/resolve/resolvesection.h"

#include "game/resolve/animationsection.h"
#include "game/resolve/dtpdatasection.h"
#include "game/resolve/genericsection.h"
#include "game/resolve/shaderlibsection.h"

ResolveSection* ResolveSection::s_pSection[NUM_SECTION_TYPES] = {}; // 0x01138810 (PDB seg 3:0x00229a70)

// 0x005bab20 (PDB: 0x005bd490 / ?StartResource@EmptySection@@UAEIHGIAA_N@Z)
unsigned int EmptySection::StartResource(int id, unsigned short type, unsigned int size, bool& loaded)
{
    (void)id;
    (void)type;
    (void)size;
    loaded = true;
    return 0;
}

// 0x00613790 (PDB: 0x00450370 / ?ReleaseResource@EmptySection@@UAEXI@Z)
void EmptySection::ReleaseResource(unsigned int handle)
{
    (void)handle;
}

// 0x005bab30 (PDB: 0x005bd4a0 / ?HandleResourceData@EmptySection@@UAEHIPBDII@Z)
unsigned int EmptySection::HandleResourceData(unsigned int handle, const char* pData, unsigned int dataSize, unsigned int offset)
{
    (void)handle;
    (void)pData;
    (void)offset;
    return dataSize;
}

// 0x004693a0 (PDB: 0x0055d060 / ?HandleResourceEnd@EmptySection@@UAEXIABUSectionInfo@@@Z)
void EmptySection::HandleResourceEnd(unsigned int handle, const SectionInfo& info)
{
    (void)handle;
    (void)info;
}

// 0x00613790 (PDB: 0x00450370 / ?HandleResourceCancel@EmptySection@@UAEXI@Z)
void EmptySection::HandleResourceCancel(unsigned int handle)
{
    (void)handle;
}

// 0x005da080 (PDB: 0x005de930 / ?GetBasePointer@EmptySection@@UAEPAXI@Z)
void* EmptySection::GetBasePointer(unsigned int handle)
{
    (void)handle;
    return nullptr;
}

// 0x005da080 (PDB: 0x005de930 / ?GetSize@EmptySection@@UAEII@Z)
unsigned int EmptySection::GetSize(unsigned int handle)
{
    (void)handle;
    return 0;
}

// 0x005bab40 (PDB: 0x005bd4b0 / ?GetRefCount@EmptySection@@UAEII@Z)
unsigned int EmptySection::GetRefCount(unsigned int handle)
{
    (void)handle;
    return 1;
}

// 0x005da080 (PDB: 0x005de930 / ?FindResourceA@EmptySection@@UAEIH@Z)
unsigned int EmptySection::FindResourceA(int id)
{
    (void)id;
    return 0;
}

// 0x005bab50 (PDB: 0x005bd4c0 / ?Init@ResolveSection@@SAXXZ)
void ResolveSection::Init()
{
    s_pSection[SECTION_EMPTY] = new EmptySection();
    s_pSection[SECTION_GENERAL] = new GenericSection();
    s_pSection[SECTION_ANIMATION] = new AnimationSection();
    s_pSection[SECTION_PUSHBUFFER] = new GenericSection();
    s_pSection[SECTION_WAVE] = CreateWaveSection();
    s_pSection[SECTION_TEXTURE] = CreateTextureSection();
    s_pSection[SECTION_DTPDATA] = new DTPDataSection();
    s_pSection[SECTION_SHADERLIB] = new ShaderLibSection();
}

void ResolveSection::Register(SectionType type, ResolveSection* pSection)
{
    if (type >= 0 && type < NUM_SECTION_TYPES) {
        s_pSection[type] = pSection;
    }
}

ResolveSection* ResolveSection::Get(SectionType type)
{
    if (type >= 0 && type < NUM_SECTION_TYPES) {
        return s_pSection[type];
    }
    return nullptr;
}
