#ifndef GAME_MENU_UICONCRETEDATALIST_H
#define GAME_MENU_UICONCRETEDATALIST_H

struct UIDataItem;
struct UIDataList;
struct UIMenu;

// Retail: 0x004e9070 | PDB: 0x004ea5d0
void* UIDataItem_GetUniqueID(UIDataItem* item);

// Retail: 0x004e9080 | PDB: 0x004ea5e0
bool UIDataItems_MatchID(void* idA, void* idB);

// Retail: ICF-shared (returns false) | PDB: 0x0061c550
bool UIDefaultDataListCreate(UIDataList* list, UIMenu* menu);

// Retail: 0x004e9090 | PDB: 0x004ea5f0
bool UIUnlockablesDataListCreate(UIDataList* list, UIMenu* menu);

// Retail: 0x004e9130 | PDB: 0x004ea690
bool UIPlayerGearDataListCreate(UIDataList* list, UIMenu* menu);

// Retail: 0x004e91a0
void* UILevelDialogueGetText(void* gameData, int itemIndex, int textIndex);

// Retail: 0x004e91b0 | PDB: 0x004ea710
bool UILevelDialogueDataListCreate(UIDataList* list, UIMenu* menu);

// Retail: 0x004e9210 | PDB: 0x004ea770
bool UISGSaveGamesIsUpdated(UIDataList* list);

// Retail: 0x004e9220 | PDB: 0x004ea780
bool UISGLoadGamesIsUpdated(UIDataList* list);

// Retail: 0x004e9250 | PDB: 0x004ea7f0
int UISGSaveGameSelectProcess(UIDataList* list, UIDataItem* item, int ctrl);

// Retail: 0x004e92a0 | PDB: 0x004ea840
int UISGLoadGameSelectProcess(UIDataList* list, UIDataItem* item, int ctrl);

// Retail: 0x004e92f0 | PDB: 0x004ea980
bool UIControllerConfigIsUpdated(UIDataList* list);

// Retail: 0x004e9310 | PDB: 0x004ea9a0
int UIControllerConfigSelectProcess(UIDataList* list, UIDataItem* item, int ctrl);

// Retail: 0x004e93c0
void* UISGGetSaveText(void* gameData, int itemIndex, int textIndex);

// Retail: 0x004e9400 | PDB: 0x004ea890
bool UISGSaveGamesDataList(UIDataList* list, UIMenu* menu);

// Retail: 0x004e9480 | PDB: 0x004ea910
bool UISGLoadGamesDataList(UIDataList* list, UIMenu* menu);

// Retail: 0x004e94f0
void* UIControllerConfigGetText(void* gameData, int itemIndex, int textIndex);

// Retail: 0x004e9630 | PDB: 0x004eab20
bool UIControllerConfigDataList(UIDataList* list, UIMenu* menu);

#endif // GAME_MENU_UICONCRETEDATALIST_H
