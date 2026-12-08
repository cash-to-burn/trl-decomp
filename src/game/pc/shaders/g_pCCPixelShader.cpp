#include "game/pc/shaders/g_pCCPixelShader.h"

// Exact retail Direct3D9 ps_1_1 color-conversion LUT bytecode extracted from trl.exe @ 0x0041a610 (PDB: 0x004195c0)
//   ps_1_1
//   tex t0
//   texreg2ar t1, t0
//   texreg2gb t2, t0
//   texreg2gb t3, t0
//   add r1, t1, t2
//   add r0, t3, r1
const uint32_t g_pCCPixelShader[21] = {
    0xffff0101u, 0x00000042u, 0xb00f0000u, 0x00000045u, 0xb00f0001u, 0xb0e40000u, 0x00000046u, 0xb00f0002u,
    0xb0e40000u, 0x00000046u, 0xb00f0003u, 0xb0e40000u, 0x00000002u, 0x800f0001u, 0xb0e40001u, 0xb0e40002u,
    0x00000002u, 0x800f0000u, 0xb0e40003u, 0x80e40001u, 0x0000ffffu,
};
static_assert(sizeof(g_pCCPixelShader) == 84, "g_pCCPixelShader bytecode size mismatch");
