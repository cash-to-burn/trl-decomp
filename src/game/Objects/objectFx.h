#ifndef GAME_OBJECTS_OBJECTFX_H
#define GAME_OBJECTS_OBJECTFX_H

#include <cstdint>

struct Instance;
struct GameTracker;

struct ObjectFxData {
    int fxID;           // 0x00
    int flags;          // 0x04
    float timer;        // 0x08
    float duration;     // 0x0c
    bool active;        // 0x10
    uint8_t pad11[3];   // 0x11
};

void ObjectFx_Init(Instance* instance, GameTracker* gameTracker);
void ObjectFx_Process(Instance* instance, GameTracker* gameTracker);
void ObjectFx_Message(Instance* instance, unsigned int message, uintptr_t data);
uintptr_t ObjectFx_Query(Instance* instance, unsigned int query);

#endif // GAME_OBJECTS_OBJECTFX_H
