#include "cdc/runtime/cdcRender/cdcRender.h"

#include "cdc/runtime/cdcRender/pc/pcrenderdevice.h"

namespace cdc {

RenderDevice* CreateRenderDevice()
{
    return new PCRenderDevice();
}

void DestroyRenderDevice(RenderDevice* device)
{
    delete device;
}

} // namespace cdc
