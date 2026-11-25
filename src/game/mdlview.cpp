#include "game/mdlview.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/instance.h"

namespace {

static Instance* s_mdlviewInstance = nullptr;
static bool s_mdlviewShowHelp = false;
static bool s_mdlviewTakeScreenshot = false;
static float s_mdlviewCamDist = 300.0f;
static float s_mdlviewCamYaw = 0.0f;
static float s_mdlviewCamPitch = 0.0f;

} // anonymous namespace

// PDB: 0x00461d60
void MDLVIEW_InitInstance(Instance* inst)
{
    s_mdlviewInstance = inst;
    if (!inst) {
        return;
    }
    MDLVIEW_ResetToCenter(inst);
    MDLVIEW_MoveModelToFloor(inst);
}

// PDB: 0x00461e30
Instance* MDLVIEW_IntroduceInstance(Object* obj)
{
    (void)obj;
    return s_mdlviewInstance;
}

// PDB: 0x00461f90
void MDLVIEW_StartHelp()
{
    s_mdlviewShowHelp = !s_mdlviewShowHelp;
}

// PDB: 0x00461fa0
void MDLVIEW_TakeScreenShot()
{
    s_mdlviewTakeScreenshot = true;
}

// PDB: 0x00461fb0
void MDLVIEW_Camera()
{
    if (!s_mdlviewInstance) {
        return;
    }
    if (s_mdlviewCamDist < 50.0f) {
        s_mdlviewCamDist = 50.0f;
    }
    (void)s_mdlviewCamYaw;
    (void)s_mdlviewCamPitch;
}

// PDB: 0x004620c0
void MDLVIEW_MoveModelToFloor(Instance* inst)
{
    if (!inst) {
        return;
    }
    inst->position.z = 0.0f;
}

// PDB: 0x00462190
void MDLVIEW_ResetToCenter(Instance* inst)
{
    if (!inst) {
        return;
    }
    inst->position = cdc::Vector3::Make(0.0f, 0.0f, 0.0f);
    inst->rotation.x = 0.0f;
    inst->rotation.y = 0.0f;
    inst->rotation.z = 0.0f;
    s_mdlviewCamDist = 300.0f;
    s_mdlviewCamYaw = 0.0f;
    s_mdlviewCamPitch = 0.0f;
}
