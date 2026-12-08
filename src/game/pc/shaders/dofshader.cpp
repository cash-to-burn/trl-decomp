#include "game/pc/shaders/dofshader.h"

// Exact retail Direct3D9 vs_1_1 bytecode extracted from trl.exe @ 0x0041a4c0 (PDB: 0x00419470)
//   vs_1_1
//   dcl_position v0
//   dcl_texcoord v1
//   dp4 r2.x, v0, c0
//   dp4 r2.y, v0, c1
//   dp4 r2.z, v0, c2
//   dp4 r2.w, v0, c3
//   mov oPos, r2
//   add oT0, v1, c6
//   rcp r2.w, r2.w
//   mul r3.x, r2.z, r2.w
//   mad oT2.x, r3.x, c38.x, c38.y
//   mov oT2.y, c38.z
const uint32_t dofshader[46] = {
    0xfffe0101u, 0x0000001fu, 0x80000000u, 0x900f0000u, 0x0000001fu, 0x80000005u, 0x900f0001u, 0x00000009u,
    0x80010002u, 0x90e40000u, 0xa0e40000u, 0x00000009u, 0x80020002u, 0x90e40000u, 0xa0e40001u, 0x00000009u,
    0x80040002u, 0x90e40000u, 0xa0e40002u, 0x00000009u, 0x80080002u, 0x90e40000u, 0xa0e40003u, 0x00000001u,
    0xc00f0000u, 0x80e40002u, 0x00000002u, 0xe00f0000u, 0x90e40001u, 0xa0e40006u, 0x00000006u, 0x80080002u,
    0x80ff0002u, 0x00000005u, 0x80010003u, 0x80aa0002u, 0x80ff0002u, 0x00000004u, 0xe0010002u, 0x80000003u,
    0xa0000026u, 0xa0550026u, 0x00000001u, 0xe0020002u, 0xa0aa0026u, 0x0000ffffu,
};
static_assert(sizeof(dofshader) == 184, "dofshader bytecode size mismatch");
