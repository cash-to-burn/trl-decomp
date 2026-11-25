#ifndef CDC_RENDER_CDCRENDER_H
#define CDC_RENDER_CDCRENDER_H

#include <cstdint>

namespace cdc {

class RenderDevice;

RenderDevice* CreateRenderDevice();
void DestroyRenderDevice(RenderDevice* device);

} // namespace cdc

#endif // CDC_RENDER_CDCRENDER_H
