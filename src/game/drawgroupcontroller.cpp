#include "game/drawgroupcontroller.h"

#include "game/instance.h"

#include <cstdint>

namespace {

// Retail LCG RNG state at 0x010e591c (gameTrackerX random seed).
inline uint32_t& RetailRandSeed()
{
#ifdef TRL_USE_RETAIL_GLOBALS
    return *reinterpret_cast<uint32_t*>(0x010e591c);
#else
    static uint32_t s_localSeed = 1u;
    return s_localSeed;
#endif
}

// SWAR 32-bit popcount matching retail 0x0052be39..0x0052be85.
inline int CountSetBits32(uint32_t x)
{
    x = x - ((x >> 1) & 0x55555555u);
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    x = (x + (x >> 4)) & 0x0f0f0f0fu;
    x = x + (x >> 8);
    x = (x + (x >> 16)) & 0x3fu;
    return static_cast<int>(x);
}

} // namespace

// Retail: 0x0052be00 | PDB: 0x0052dab0 (48 B)
// ?DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData@@YAXPAUInstance@@PAUDrawgroupIntroProp@@@Z
void DRAWGROUPCONTROLLER_ProcessDrawgroupIntroData(Instance* instance, DrawgroupIntroProp* prop)
{
    if (instance == nullptr || prop == nullptr) {
        return;
    }

    uint32_t mask = prop->drawgroups;
    int groupIdx = 32;
    while (mask != 0u) {
        --groupIdx;
        if ((mask & 1u) != 0u) {
            INSTANCE_HideUnhideDrawGroup(instance, groupIdx, 1);
        }
        mask >>= 1;
    }
}

// Retail: 0x0052be30 | PDB: 0x0052dae0 (195 B)
// ?DRAWGROUPCONTROLLER_UnhideRandomDrawgroup@@YAXPAUInstance@@PAUDrawGroupSetProp@@@Z
void DRAWGROUPCONTROLLER_UnhideRandomDrawgroup(Instance* instance, DrawGroupSetProp* prop)
{
    const uint32_t initialMask = prop->drawgroups;
    const int bitCount = CountSetBits32(initialMask);

    uint32_t& seed = RetailRandSeed();
    seed = seed * 0x41c64e6du + 0x3039u;
    const int randVal = static_cast<int>((seed >> 16) & 0x7fffu);

    // 0x00efe114 = 1.0f / 32767.0f (3.05185094e-5f), 0x00efd9a4 = 0.5f
    const int chosen = static_cast<int>(
        static_cast<float>(bitCount - 1) * (static_cast<float>(randVal) * (1.0f / 32767.0f)) + 0.5f);

    uint32_t mask = prop->drawgroups;
    int seenIndex = 0;
    int groupIdx = 32;
    while (mask != 0u) {
        --groupIdx;
        if ((mask & 1u) != 0u) {
            INSTANCE_HideUnhideDrawGroup(instance, groupIdx, (seenIndex == chosen) ? 1 : 0);
            ++seenIndex;
        }
        mask >>= 1;
    }
}

// Retail: 0x0052bf00 | PDB: 0x0052dbb0 (72 B)
// ?DRAWGROUPCONTROLLER_ProcessDrawgroupData@@YAXPAUInstance@@PAUDrawGroupControllerProp@@@Z
void DRAWGROUPCONTROLLER_ProcessDrawgroupData(Instance* instance, DrawGroupControllerProp* prop)
{
    if (instance == nullptr || prop == nullptr) {
        return;
    }

    for (int i = 0; i < prop->numDrawgroupSets; ++i) {
        if (prop->drawgroupsPtr[i] != nullptr) {
            DRAWGROUPCONTROLLER_UnhideRandomDrawgroup(instance, prop->drawgroupsPtr[i]);
        }
    }
}
