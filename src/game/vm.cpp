#include "game/vm.h"

#include "cdc/runtime/cdcMath/Math.h"
#include "game/Stream/stream.h"
#include "game/camera/camera.h"
#include "game/camera/cameravv.h"
#include "game/collide.h"
#include "game/main.h"
#include <cmath>

namespace {

constexpr float kPiOver4 = 0.7853981852531433f;

// 0x0046e970 (PDB: 0x004702d0 / ?VM_SetTableToConstant@@YAXPAMM@Z)
void VM_SetTableToConstant(float* table, float value)
{
    for (int i = 0; i < 8; ++i) {
        table[i] = value;
    }
}

void ComputeCubicTangents(const float weights[8], float tangents[8])
{
    for (int i = 0; i < 8; ++i) {
        const float cur = weights[i];
        const float prev = weights[(i - 1) & 7];
        const float next = weights[(i + 1) & 7];
        if ((cur >= prev && cur >= next) || (cur <= prev && cur <= next)) {
            tangents[i] = 0.0f;
        } else {
            tangents[i] = (next - prev) * 0.5f;
        }
    }
}

float EvalCubicHermite(float w0, float w1, float m0, float m1, float t)
{
    if (t == 0.0f) {
        return w0;
    }
    const float t2 = t * t;
    const float t3 = t2 * t;
    const float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
    const float h10 = t3 - 2.0f * t2 + t;
    const float h01 = 3.0f * t2 - 2.0f * t3;
    const float h11 = t3 - t2;
    return h00 * w0 + h10 * m0 + h01 * w1 + h11 * m1;
}

void EvaluateAlgorithmicTable(float* dest, int algorithmicType, float timer)
{
    switch (algorithmicType) {
    case 1:
        VM_SetTableToConstant(dest, (std::sin(timer * kPiOver4) + 1.0f) * 0.5f);
        break;
    case 2:
        for (int i = 0; i < 8; ++i) {
            dest[i] = (std::sin((timer + static_cast<float>(i)) * kPiOver4) + 1.0f) * 0.5f;
        }
        break;
    case 3: {
        float val = timer * 0.25f;
        if (val > 1.0f) {
            val = 2.0f - val;
        }
        VM_SetTableToConstant(dest, val);
        break;
    }
    case 4:
        for (int i = 0; i < 8; ++i) {
            double val = std::fmod(static_cast<double>((timer + static_cast<float>(i)) * 0.25f), 2.0);
            if (val > 1.0) {
                val = 2.0 - val;
            }
            dest[i] = static_cast<float>(val);
        }
        break;
    case 5:
        VM_SetTableToConstant(dest, timer * 0.125f);
        break;
    case 6:
        for (int i = 0; i < 8; ++i) {
            dest[i] = static_cast<float>(
                std::fmod(static_cast<double>((timer + static_cast<float>(i)) * 0.125f), 1.0));
        }
        break;
    case 7:
        VM_SetTableToConstant(dest, 1.0f - timer * 0.125f);
        break;
    case 8:
        for (int i = 0; i < 8; ++i) {
            dest[i] = static_cast<float>(
                1.0 - std::fmod(static_cast<double>((timer + static_cast<float>(i)) * 0.125f), 1.0));
        }
        break;
    case 9:
        VM_SetTableToConstant(dest, 0.0f);
        break;
    case 10:
        VM_SetTableToConstant(dest, 1.0f);
        break;
    default:
        break;
    }
}

void AdvanceVMObjectTimer(VMObject* vmo, const VMOffsetTable* curTable)
{
    float t = vmo->timer;
    if (curTable->speed != 0.0f) {
        t += (8.0f / (curTable->speed * 30.0f)) * g_gameTracker.timeMult;
    }

    if ((vmo->flags & 0x0200u) != 0) {
        if (t >= 7.0f) {
            vmo->flags |= 0x0002u;
            t = 8.0f;
        }
    } else {
        while (t >= 8.0f) {
            t -= 8.0f;
        }
    }

    vmo->timer = t;

    if (vmo->currentVMOScale != vmo->targetVMOScale) {
        const float step = g_gameTracker.timeMult * vmo->VMOScaleSpeed;
        if (std::fabs(vmo->currentVMOScale - vmo->targetVMOScale) <= std::fabs(step)) {
            vmo->currentVMOScale = vmo->targetVMOScale;
        } else {
            vmo->currentVMOScale += step;
        }
    }

    vmo->flags |= 0x0400u;
}

} // namespace

// 0x004702f0 in PDB ICF (?VM_VMObjectSetColor@@YAXPAULevel@@PAUVMObject@@@Z)
void VM_VMObjectSetColor(Level* level, VMObject* vmo)
{
    (void)level;
    (void)vmo;
}

// 0x0046e990 (PDB: 0x00470300 / ?VM_VMObjectSetTable@@YAXPAULevel@@PAUVMObject@@H@Z)
void VM_VMObjectSetTable(Level* level, VMObject* vmo, int tableIdx)
{
    (void)level;
    vmo->currentIdx = static_cast<uint8_t>(tableIdx);
    vmo->timer = 0.0f;
}

// 0x0046e9b0 (PDB: 0x00470320 / ?VM_ProcessVMObjectList@@YAXPAULevel@@PAUCameraCore@@@Z)
void VM_ProcessVMObjectList(Level* level, CameraCore* cameraCore)
{
    Terrain* terrain = level->terrain;
    const int numVMObjects = terrain->numVMObjects;
    if (numVMObjects == 0) {
        return;
    }

    VMObject* vmo = terrain->vmobjectList;
    VMOffsetTable* vmTables = terrain->vmTableList;

    for (int objIdx = 0; objIdx < numVMObjects; ++objIdx, ++vmo) {
        if ((vmo->flags & 0x0002u) == 0) {
            AdvanceVMObjectTimer(vmo, &vmTables[vmo->currentIdx]);
        }

        if ((vmo->flags & 0x0400u) == 0) {
            continue;
        }

        // Retail CAMERA_SphereIntersectsViewVolume (0x0048da60) reads radius at +0x10 (MSphere),
        // while decomp cameravv.cpp currently reads sphere->w at +0x0c; populate both.
        struct alignas(16) VMSphere {
            cdc::Vector3 center;
            float radius;
        };
        VMSphere sphere;
        sphere.center = cdc::Vector3::Make(vmo->posX, vmo->posY, vmo->posZ, vmo->radius);
        sphere.radius = vmo->radius;
        if (CAMERA_SphereIntersectsViewVolume(&sphere.center, cameraCore) == 0) {
            continue;
        }

        const VMOffsetTable* curTable = &vmTables[vmo->currentIdx];
        const int keyIdx = static_cast<int>(vmo->timer);
        const float frac = vmo->timer - static_cast<float>(keyIdx);

        const uint8_t destIdx = static_cast<uint8_t>(vmo->currentDestTable ^ 1u);
        vmo->currentDestTable = destIdx;
        float* dest = vmo->table[destIdx];

        if (curTable->alogorithmicType != 0) {
            EvaluateAlgorithmicTable(dest, curTable->alogorithmicType, vmo->timer);
        } else if ((vmo->flags & 0x4000u) != 0) {
            float tangents[8];
            ComputeCubicTangents(curTable->weight, tangents);
            for (int i = 0; i < 8; ++i) {
                const int k0 = (keyIdx + i) & 7;
                const int k1 = (k0 + 1) & 7;
                dest[i] = EvalCubicHermite(
                    curTable->weight[k0],
                    curTable->weight[k1],
                    tangents[k0],
                    tangents[k1],
                    frac);
            }
        } else {
            for (int i = 0; i < 8; ++i) {
                const int k0 = (keyIdx + i) & 7;
                const int k1 = (k0 + 1) & 7;
                dest[i] = curTable->weight[k0] + (curTable->weight[k1] - curTable->weight[k0]) * frac;
            }
        }

        for (int i = 0; i < 8; ++i) {
            dest[i] *= vmo->currentVMOScale;
        }

        vmo->flags &= static_cast<uint16_t>(~0x0400u);
    }
}
