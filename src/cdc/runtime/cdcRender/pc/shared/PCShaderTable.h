#ifndef CDC_RENDER_PC_SHARED_PCSHADERTABLE_H
#define CDC_RENDER_PC_SHARED_PCSHADERTABLE_H

#include "cdc/runtime/cdcRender/pc/shared/PCPixelShader.h"
#include "cdc/runtime/cdcRender/pc/shared/PCVertexShader.h"

namespace cdc {

class PCShaderTable {
public:
    virtual ~PCShaderTable() = default;
    virtual void PreWarm();                                // PDB: 0x00ecd7f0
    virtual void PreWarmShader(uint32_t index) = 0;
};

class PCVertexShaderTable : public PCShaderTable {
public:
    explicit PCVertexShaderTable(uint32_t count);          // PDB: 0x00ecd820
    ~PCVertexShaderTable() override;                       // PDB: 0x00ecd8f0

    void Destroy();                                        // PDB: 0x00ecd660
    PCVertexShader* GetVertexShader(uint32_t index);       // PDB: 0x00ecd6c0
    void PreWarmShader(uint32_t index) override;           // PDB: 0x00450370

private:
    PCVertexShader** m_shaders;
    uint32_t m_count;
};

class PCPixelShaderTable : public PCShaderTable {
public:
    explicit PCPixelShaderTable(uint32_t count);           // PDB: 0x00ecd910
    ~PCPixelShaderTable() override;                        // PDB: 0x00ecd9e0

    void Destroy();                                        // PDB: 0x00ecd710
    PCPixelShader* GetPixelShader(uint32_t index);         // PDB: 0x00ecd770
    void PreWarmShader(uint32_t index) override;           // PDB: 0x00ecda00

private:
    PCPixelShader** m_shaders;
    uint32_t m_count;
};

} // namespace cdc

#endif // CDC_RENDER_PC_SHARED_PCSHADERTABLE_H
