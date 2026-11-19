#pragma once

#ifndef GAME_LIST_H
#define GAME_LIST_H

#include <cstddef>

// Size: 0x08 bytes (TI: 0x5aa7)
struct NodeType {
    /* 0x00 */ NodeType* prev;
    /* 0x04 */ NodeType* next;
};
static_assert(sizeof(NodeType) == 0x08, "NodeType size mismatch");

void LIST_InsertFunc(NodeType* list, NodeType* node); // 0x0045b990 (PDB: 0x0045d070)
void LIST_DeleteFunc(NodeType* node);                 // 0x0045b9b0 (PDB: 0x0045d090)
NodeType* LIST_GetFunc(NodeType* list);               // 0x0045ba00 (PDB: 0x0045d0e0)

#endif // GAME_LIST_H
