#include "game/pc/shaders/g_pDTCPixelShader.h"

// Exact retail Direct3D9 ps_1_1 depth-to-color bytecode extracted from trl.exe @ 0x0041a670 (PDB: 0x00419620)
//   ps_1_1
//   tex t0
//   tex t2
//   mov r0, t2
//   mov r0.a, t0.a
const uint32_t g_pDTCPixelShader[12] = {
    0xffff0101u, 0x00000042u, 0xb00f0000u, 0x00000042u, 0xb00f0002u, 0x00000001u, 0x800f0000u, 0xb0e40002u,
    0x00000001u, 0x80080000u, 0xb0ff0000u, 0x0000ffffu,
};
static_assert(sizeof(g_pDTCPixelShader) == 48, "g_pDTCPixelShader bytecode size mismatch");
