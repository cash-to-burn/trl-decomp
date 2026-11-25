#ifndef CDC_RENDER_PC_SHARED_PCCONFIGDIALOG_H
#define CDC_RENDER_PC_SHARED_PCCONFIGDIALOG_H

#include <cstdint>

namespace cdc {

struct PCConfigDialogOptions {
    uint32_t adapterIndex;
    uint32_t width;
    uint32_t height;
    uint32_t refreshRate;
    bool fullscreen;
    bool nextGen;
    bool fsaa;
};

class PCConfigDialog {
public:
    static bool Show(PCConfigDialogOptions* options);
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCCONFIGDIALOG_H
