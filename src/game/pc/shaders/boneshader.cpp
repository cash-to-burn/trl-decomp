#include "game/pc/shaders/boneshader.h"

// Exact retail Direct3D9 vs_1_1 bytecode extracted from trl.exe @ 0x0041a410 (PDB: 0x004193c0)
//   vs_1_1
//   dcl_position v0
//   dcl_color v1
//   dcl_texcoord v2
//   dp4 r2.x, v0, c0
//   dp4 r2.y, v0, c1
//   dp4 r2.z, v0, c2
//   dp4 r2.w, v0, c3
//   mov oD0, v1
//   add oT0, v2, c6
//   mad oFog, r2.z, c4.x, c4.y
//   mov oPos, r2
const uint32_t boneshader[42] = {
    0xfffe0101u, 0x0000001fu, 0x80000000u, 0x900f0000u, 0x0000001fu, 0x8000000au, 0x900f0001u, 0x0000001fu,
    0x80000005u, 0x900f0002u, 0x00000009u, 0x80010002u, 0x90e40000u, 0xa0e40000u, 0x00000009u, 0x80020002u,
    0x90e40000u, 0xa0e40001u, 0x00000009u, 0x80040002u, 0x90e40000u, 0xa0e40002u, 0x00000009u, 0x80080002u,
    0x90e40000u, 0xa0e40003u, 0x00000001u, 0xd00f0000u, 0x90e40001u, 0x00000002u, 0xe00f0000u, 0x90e40002u,
    0xa0e40006u, 0x00000004u, 0xc00f0001u, 0x80aa0002u, 0xa0000004u, 0xa0550004u, 0x00000001u, 0xc00f0000u,
    0x80e40002u, 0x0000ffffu,
};
static_assert(sizeof(boneshader) == 168, "boneshader bytecode size mismatch");
