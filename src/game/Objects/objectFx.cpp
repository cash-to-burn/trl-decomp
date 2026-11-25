#include "game/Objects/objectFx.h"

#include "game/instance.h"

void ObjectFx_Init(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (!instance) {
        return;
    }
}

void ObjectFx_Process(Instance* instance, GameTracker* gameTracker)
{
    (void)gameTracker;
    if (!instance) {
        return;
    }
}

void ObjectFx_Message(Instance* instance, unsigned int message, uintptr_t data)
{
    (void)instance;
    (void)message;
    (void)data;
}

uintptr_t ObjectFx_Query(Instance* instance, unsigned int query)
{
    (void)instance;
    (void)query;
    return 0;
}
