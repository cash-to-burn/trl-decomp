#pragma once

#ifndef GAME_GENERIC_H
#define GAME_GENERIC_H

struct GameTracker;
struct Instance;

// 0x00453110 (PDB: 0x00454650 / ?GenericInit@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GenericInit(Instance* instance, GameTracker* gameTracker);

// 0x004702f0 in retail ICF (PDB: ?GenericCollide@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GenericCollide(Instance* instance, GameTracker* gameTracker);

// 0x004531e0 (PDB: 0x00454720 / ?GenericProcess@@YAXPAUInstance@@PAUGameTracker@@@Z)
void GenericProcess(Instance* instance, GameTracker* gameTracker);

// 0x00453200 (PDB: 0x00454740 / ?GenericQuery@@YAIPAUInstance@@I@Z)
unsigned int GenericQuery(Instance* instance, unsigned int query);

// 0x004534d0 (PDB: 0x00454a10 / ?GenericMessage@@YAXPAUInstance@@II@Z)
void GenericMessage(Instance* instance, unsigned int message, unsigned int data);

// 0x00453620 (PDB: 0x00454b60 / ?GenericProcessIntroData@@YAXPAUInstance@@PAX@Z)
void GenericProcessIntroData(Instance* instance, void* introData);

#endif // GAME_GENERIC_H
