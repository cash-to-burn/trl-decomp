#include "game/enemy/enemydebug.h"

#include "game/camera/camera.h"
#include "game/instance.h"

#include <cstdarg>
#include <cstdio>

extern Camera theCamera;                                                                        // 0x010fc5a0
extern void TRANS_SetTransformMatrixf(cdc::Matrix* m);                                          // 0x00402700 (PDB: 0x00402c70)
extern cdc::Vector3* TRANS_RotTransPersVectorf(const cdc::Vector3* vIn, cdc::Vector3* vOut);    // 0x00402710 (PDB: 0x00402c80)
extern void Font_SetCursor(float x, float y);                                                   // 0x00431320 (Font::SetCursor)
extern void Font_GetCursor(float* x, float* y);                                                 // 0x00431340 (Font::GetCursor)
extern void FONT_Print(const char* fmt, ...);                                                   // 0x00432510 (Font::Print)

namespace {

// 0x004b12c0 (PDB: 0x004b2e30 / LPROC ENEMY_CheatPrintXYCommon)
void ENEMY_CheatPrintXYCommon(Instance* instance, const cdc::Vector3* offset, int xOff, int yOff, const char* text)
{
    TRANS_SetTransformMatrixf(reinterpret_cast<cdc::Matrix*>(
        reinterpret_cast<uint8_t*>(&theCamera) + 0x120));

    cdc::Vector3 worldPos;
    if (instance) {
        if (!instance->matrix || !(instance->iflags & 0x200)) {
            return;
        }
        worldPos = instance->position;
        if (offset) {
            worldPos = worldPos + *offset;
        }
    } else {
        if (!offset) {
            return;
        }
        worldPos = *offset;
    }

    cdc::Vector3 screenPos = worldPos;
    TRANS_RotTransPersVectorf(&screenPos, &screenPos);
    if (screenPos.z <= 0.0f) {
        return;
    }

    float prevX = 0.0f;
    float prevY = 0.0f;
    Font_GetCursor(&prevX, &prevY);

    const float drawX = static_cast<float>(static_cast<int>(screenPos.x) + xOff);
    const float drawY = static_cast<float>(static_cast<int>(screenPos.y) + yOff);
    Font_SetCursor(drawX, drawY);
    FONT_Print("%s", text);
    Font_SetCursor(prevX, prevY);
}

} // namespace

// 0x004702f0 (PDB: 0x004702f0 / ICF no-op)
void ENEMY_NextDebugEnemy()
{
}

// 0x004702f0 (PDB: 0x004702f0 / ICF no-op)
void ENEMY_PrevDebugEnemy()
{
}

// 0x004b13e0 (PDB: 0x004b2f50)
void ENEMY_CheatPrintXY(Instance* instance, const cdc::Vector3* offset, int xOff, int yOff, const char* fmt, ...)
{
    char buf[200];
    va_list args;
    va_start(args, fmt);
    std::vsprintf(buf, fmt, args);
    va_end(args);

    ENEMY_CheatPrintXYCommon(instance, offset, xOff, yOff, buf);
}
