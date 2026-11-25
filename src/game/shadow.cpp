#include "game/shadow.h"

static bool s_shadowsEnabled = true;

void Shadow_Init()
{
    s_shadowsEnabled = true;
}

void Shadow_Reset()
{
}

void Shadow_Update(Instance* instance)
{
    (void)instance;
}

// PDB: 0x0040e6e0
void Shadow_Draw(GameTracker* gameTracker)
{
    (void)gameTracker;
    if (!s_shadowsEnabled) {
        return;
    }
}
