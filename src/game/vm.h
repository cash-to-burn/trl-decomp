#pragma once

#ifndef GAME_VM_H
#define GAME_VM_H

#include <cstddef>
#include <cstdint>

struct CameraCore;
struct Level;

// 0x6e84 in PDB / size: 0x28 (40 bytes)
struct VMOffsetTable {
    float speed;                // 0x00
    int alogorithmicType;       // 0x04
    float weight[8];            // 0x08
};
static_assert(sizeof(VMOffsetTable) == 0x28, "VMOffsetTable size mismatch");
static_assert(offsetof(VMOffsetTable, weight) == 0x08, "VMOffsetTable::weight offset mismatch");

// 0x6eef in PDB / size: 0x70 (112 bytes)
struct VMObject {
    float table[2][8];          // 0x00 (64 bytes double-buffered morph weights)
    float posX;                 // 0x40
    float posY;                 // 0x44
    float posZ;                 // 0x48
    float radius;               // 0x4c
    uint16_t flags;             // 0x50 (0x0002=paused, 0x0200=oneshot, 0x0400=dirty, 0x4000=cubic)
    uint8_t uniqueID;           // 0x52
    uint8_t pad53;              // 0x53
    uint8_t currentDestTable;   // 0x54
    uint8_t currentIdx;         // 0x55
    uint16_t pad56;             // 0x56
    float timer;                // 0x58
    char* name;                 // 0x5c
    float currentVMOScale;      // 0x60
    float targetVMOScale;       // 0x64
    float VMOScaleSpeed;        // 0x68
    uint32_t pad6c;             // 0x6c
};
static_assert(sizeof(VMObject) == 0x70, "VMObject size mismatch");
static_assert(offsetof(VMObject, posX) == 0x40, "VMObject::posX offset mismatch");
static_assert(offsetof(VMObject, flags) == 0x50, "VMObject::flags offset mismatch");
static_assert(offsetof(VMObject, currentDestTable) == 0x54, "VMObject::currentDestTable offset mismatch");
static_assert(offsetof(VMObject, currentIdx) == 0x55, "VMObject::currentIdx offset mismatch");
static_assert(offsetof(VMObject, timer) == 0x58, "VMObject::timer offset mismatch");
static_assert(offsetof(VMObject, currentVMOScale) == 0x60, "VMObject::currentVMOScale offset mismatch");

// 0x004702f0 in PDB ICF (0x0046e990 empty slot / ?VM_VMObjectSetColor@@YAXPAULevel@@PAUVMObject@@@Z)
void VM_VMObjectSetColor(Level* level, VMObject* vmo);

// 0x0046e990 (PDB: 0x00470300 / ?VM_VMObjectSetTable@@YAXPAULevel@@PAUVMObject@@H@Z)
void VM_VMObjectSetTable(Level* level, VMObject* vmo, int tableIdx);

// 0x0046e9b0 (PDB: 0x00470320 / ?VM_ProcessVMObjectList@@YAXPAULevel@@PAUCameraCore@@@Z)
void VM_ProcessVMObjectList(Level* level, CameraCore* cameraCore);

#endif // GAME_VM_H
