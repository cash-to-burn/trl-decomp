#include "game/Monster/monster.h"

#include "game/instance.h"
#include "game/obtable.h"

// 0x004f9100 (PDB: 0x004fac30)
Instance* MON_FindHeldObject(Instance* instance, int segOrMarker, unsigned int objectID)
{
    Instance* child = instance->LinkChild;
    while (child) {
        bool matched = false;
        if (segOrMarker >= 0) {
            matched = (child->ParentLinkNode == segOrMarker);
        } else {
            matched = (child->linkMarkerIndex == -segOrMarker);
        }

        if (matched && child->object && static_cast<unsigned int>(child->object->uniqueID) == objectID) {
            return child;
        }
        child = child->LinkSibling;
    }
    return nullptr;
}
