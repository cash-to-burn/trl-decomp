#include "cdc/runtime/cdcCine/CineCommand.h"
#include "cdc/runtime/cdcCine/CineCommandFactory.h"
#include "cdc/runtime/cdcCine/CineLoader.h"

// 0x0041e140 (PDB: 0x0041d110 / ?SwitchToCineCamera@@YAXXZ) in game/CDCCine.obj
extern void SwitchToCineCamera();

namespace cdc {

template <>
const char* CineCommandCreator<CameraSelectCineCommand>::s_name = "CameraSelect"; // 0x00f18470 -> "CameraSelect" (0x00f074fc)

// 0x005e0200 (PDB: 0x005e2f30 / ?Load@?$CineCommandCreator@VCameraSelectCineCommand@cdc@@@cdc@@SAPAVRuntimeCineCommand@2@AAVDataLoader@2@@Z)
template <>
RuntimeCineCommand* CineCommandCreator<CameraSelectCineCommand>::Load(DataLoader& loader)
{
    CameraSelectCineCommand* cmd = new CameraSelectCineCommand();
    cmd->m_resource = loader.LoadID();
    return cmd;
}

// 0x005e0280 (PDB: 0x005e2fb0 / ?Create@?$CineCommandCreator@VCameraSelectCineCommand@cdc@@@cdc@@SAPAVRuntimeCineCommand@2@XZ)
template RuntimeCineCommand* CineCommandCreator<CameraSelectCineCommand>::Create();

// 0x005e02b0 (PDB: 0x005e2fe0 / ?GetName@CameraSelectCineCommand@cdc@@UBEPBDXZ)
const char* CameraSelectCineCommand::GetName() const
{
    return CineCommandCreator<CameraSelectCineCommand>::s_name;
}

// 0x005e0260 (PDB: 0x005e2f90 / ?Activate@CameraSelectCineCommand@cdc@@UBEXAAVCineSplineInstance@2@AAVNodeActivateData@2@@Z)
void CameraSelectCineCommand::Activate(CineSplineInstance& /*splineInst*/, NodeActivateData& data) const
{
    *data.m_curViewSplineID = m_resource;
    SwitchToCineCamera();
}

// 0x005e0320 (PDB: 0x005e3050 / ?RegisterBasicCineCommands@cdc@@YAXXZ)
void RegisterBasicCineCommands()
{
    RegisterCineCommand<CameraSelectCineCommand>();
}

} // namespace cdc
