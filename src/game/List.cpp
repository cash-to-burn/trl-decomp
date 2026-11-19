#include "game/List.h"

// 0x0045b990 (PDB: 0x0045d070 / ?LIST_InsertFunc@@YAXPAUNodeType@@0@Z)
void LIST_InsertFunc(NodeType* list, NodeType* node)
{
    node->prev = list;
    node->next = list->next;
    if (list->next != nullptr) {
        list->next->prev = node;
    }
    list->next = node;
}

// 0x0045b9b0 (PDB: 0x0045d090 / ?LIST_DeleteFunc@@YAXPAUNodeType@@@Z)
void LIST_DeleteFunc(NodeType* node)
{
    if (node->prev != nullptr && node->next != nullptr) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    } else if (node->next != nullptr) {
        node->next->prev = nullptr;
    } else if (node->prev != nullptr) {
        node->prev->next = nullptr;
    }
    node->next = nullptr;
    node->prev = nullptr;
}

// 0x0045ba00 (PDB: 0x0045d0e0 / ?LIST_GetFunc@@YAPAUNodeType@@PAU1@@Z)
NodeType* LIST_GetFunc(NodeType* list)
{
    NodeType* node = list->next;
    if (node != nullptr) {
        LIST_DeleteFunc(node);
    }
    return node;
}
