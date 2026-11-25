#ifndef CDC_RENDER_PC_SHARED_PCSHADERMANAGER_H
#define CDC_RENDER_PC_SHARED_PCSHADERMANAGER_H

#include "cdc/runtime/cdcRender/pc/shared/PCShaderTable.h"

namespace cdc {

class PCShaderManager {
public:
    PCShaderManager();
    ~PCShaderManager();

    void Init();
    void Shutdown();
    PCVertexShader* GetVertexShader(uint32_t tableID, uint32_t index);
    PCPixelShader* GetPixelShader(uint32_t tableID, uint32_t index);

private:
    static const uint32_t MAX_TABLES = 16;
    PCVertexShaderTable* m_vsTables[MAX_TABLES];
    PCPixelShaderTable* m_psTables[MAX_TABLES];
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCSHADERMANAGER_H
