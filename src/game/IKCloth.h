#ifndef GAME_IKCLOTH_H
#define GAME_IKCLOTH_H

#include <cstddef>
#include <cstdint>

struct Instance;

// Size: 0x30 bytes (TI: 0xbe1b)
struct ClothNode {
    /* 0x000 */ Instance* instance;
    /* 0x004 */ int type;
    /* 0x008 */ int index;
    /* 0x00c */ int influenceIndex;
    /* 0x010 */ int frames;
    /* 0x014 */ int collisionIndex;
    /* 0x018 */ float radius;
    /* 0x01c */ float weight;
    /* 0x020 */ float vecX;
    /* 0x024 */ float vecY;
    /* 0x028 */ float vecZ;
    /* 0x02c */ float vecW;
};
static_assert(sizeof(ClothNode) == 0x30, "ClothNode size mismatch");
static_assert(offsetof(ClothNode, influenceIndex) == 0x0c, "ClothNode::influenceIndex offset mismatch");
static_assert(offsetof(ClothNode, weight) == 0x1c, "ClothNode::weight offset mismatch");

// 0x004543c0 (PDB: 0x004559c0 / ?COLLIDE_ClothFollowerInterpDone@@YAXPAUClothNode@@@Z)
void COLLIDE_ClothFollowerInterpDone(ClothNode* node);

#endif // GAME_IKCLOTH_H
