#include "game/specialisation.h"

#include "game/resolve/resolve.h"

// 0x0045c390 (returns global cdc::MSFileSystem* interface)
extern void* GetResolveFileSystem();

// 0x004e4080 (reloads localized string bank for active specialisation/language)
extern void localstr_reload();

namespace {

void FS_ProcessRequests(void* fs)
{
    void* const* vt = *reinterpret_cast<void* const**>(fs);
    using Fn = void(__thiscall*)(void*);
    reinterpret_cast<Fn>(vt[0x1c / sizeof(void*)])(fs);
}

int FS_HasPendingRequests(void* fs)
{
    void* const* vt = *reinterpret_cast<void* const**>(fs);
    using Fn = int(__thiscall*)(void*);
    return reinterpret_cast<Fn>(vt[0x18 / sizeof(void*)])(fs);
}

unsigned int FS_GetSpecialisationMask(void* fs)
{
    void* const* vt = *reinterpret_cast<void* const**>(fs);
    using Fn = unsigned int(__thiscall*)(void*);
    return reinterpret_cast<Fn>(vt[0x14 / sizeof(void*)])(fs);
}

void FS_SetSpecialisationMask(void* fs, unsigned int mask)
{
    void* const* vt = *reinterpret_cast<void* const**>(fs);
    using Fn = void(__thiscall*)(void*, unsigned int);
    reinterpret_cast<Fn>(vt[0x10 / sizeof(void*)])(fs, mask);
}

} // namespace

int Specialisation::s_state = 2;              // 0x00f15a60
unsigned int Specialisation::s_targetMask = 0; // 0x010f0f2c

// 0x00467ca0 (PDB: 0x00469660 / ?ContinueChange@Specialisation@@SAXXZ)
void Specialisation::ContinueChange()
{
    if (s_state == 2) {
        return;
    }

    void* fs = GetResolveFileSystem();
    FS_ProcessRequests(fs);

    if (FS_HasPendingRequests(fs) == 0) {
        ++s_state;
        if (s_state == 1) {
            unsigned int oldMask = FS_GetSpecialisationMask(fs);
            FS_SetSpecialisationMask(fs, s_targetMask);
            localstr_reload();
            Resolve::ChangeSpecialisation(oldMask, s_targetMask);
        }
    }
}

// 0x00467d10 (PDB: 0x004696d0 / ?BlockingChange@Specialisation@@SAXI@Z)
void Specialisation::BlockingChange(unsigned int specMask)
{
    void* fs = GetResolveFileSystem();
    if (FS_GetSpecialisationMask(fs) != specMask) {
        s_state = 0;
        s_targetMask = specMask;
        while (s_state != 2) {
            ContinueChange();
        }
    }
}
