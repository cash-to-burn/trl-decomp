#include "game/WaterProxy.h"

#include "cdc/runtime/cdcRender/pc/shared/PCDeviceManager.h"
#include <cstdint>

namespace cdc {
class RenderDevice;
}

namespace cdcRenderLayer {
// 0x00418730 (returns *(cdc::RenderDevice**)0x0100270c)
extern cdc::RenderDevice* GetDevice();
} // namespace cdcRenderLayer

namespace {

// Retail PCDeviceManager::s_pInstance (0x01392d58) has a byte flag at +0x198
// controlling whether next-gen water distortion is active.
inline bool IsWaterDistortionEnabled()
{
    const cdc::PCDeviceManager* mgr = cdc::PCDeviceManager::GetInstance();
    if (!mgr) {
        return false;
    }
    const uint8_t* raw = reinterpret_cast<const uint8_t*>(mgr);
    return raw[0x198] != 0;
}

// Invokes cdc::RenderDevice vtable slot +0xcc (AddWaterDistortion(const cdc::Vector&)).
inline void CallRenderDeviceAddWaterDistortion(cdc::RenderDevice* device, const cdc::Vector& disturbance)
{
#if defined(_WIN32) || defined(__i386__)
    using AddWaterDistortionFn = void(__thiscall*)(cdc::RenderDevice*, const cdc::Vector*);
#else
    using AddWaterDistortionFn = void (*)(cdc::RenderDevice*, const cdc::Vector*);
#endif
    void* const* vtable = *reinterpret_cast<void* const* const*>(device);
    AddWaterDistortionFn fn = reinterpret_cast<AddWaterDistortionFn>(vtable[0xcc / sizeof(void*)]);
    fn(device, &disturbance);
}

} // namespace

// 0x0046f2f0 (PDB: 0x00470c60 / ?WaterProxyDisturbPoint@@YAXABVVector3@cdc@@M@Z)
void WaterProxyDisturbPoint(const cdc::Vector3& pos, float strength)
{
    if (!IsWaterDistortionEnabled()) {
        return;
    }

    cdc::RenderDevice* device = cdcRenderLayer::GetDevice();
    cdc::Vector disturbance;
    disturbance.x = pos.x;
    disturbance.y = pos.y;
    disturbance.z = pos.z;
    disturbance.w = strength;
    CallRenderDeviceAddWaterDistortion(device, disturbance);
}

// 0x0046f360 (PDB: 0x00470cd0 / ?WaterProxyDisturbLinear@@YAXABVVector3@cdc@@0M@Z)
void WaterProxyDisturbLinear(const cdc::Vector3& pos0, const cdc::Vector3& pos1, float strength)
{
    (void)pos1;
    if (!IsWaterDistortionEnabled()) {
        return;
    }

    cdc::RenderDevice* device = cdcRenderLayer::GetDevice();
    cdc::Vector disturbance;
    disturbance.x = pos0.x;
    disturbance.y = pos0.y;
    disturbance.z = pos0.z;
    disturbance.w = strength;
    CallRenderDeviceAddWaterDistortion(device, disturbance);
}
