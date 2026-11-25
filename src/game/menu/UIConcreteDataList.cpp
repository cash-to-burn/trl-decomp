#include "game/menu/UIConcreteDataList.h"

#include "game/menu/UIDataList.h"

bool UIConcreteDataList_Fill(UIDataList* list, int listType)
{
    if (!list) {
        return false;
    }
    (void)listType;
    list->RefreshItems();
    return true;
}
