#ifndef GAME_MENU_MENUCOMMAND_H
#define GAME_MENU_MENUCOMMAND_H

#include <cstddef>
#include <cstdint>

struct UIMenu;
struct UIMenuItem;

typedef int (*MenuCommandFn)(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);
typedef int (*MenuProcessFn)(int param);
typedef bool (*MenuBooleanFn)(int param);

// Gamepad axes combo entry used by InitAxesComboList / SetCurrentAxesCombo / ApplySelectedAxesCombo
// Retail array at 0x01111e70 (64 entries, stride 0x48)
struct GamepadAxesCombo {
    uint32_t axisX;     // +0x00
    uint32_t axisY;     // +0x04
    char     name[64];  // +0x08
};
static_assert(sizeof(GamepadAxesCombo) == 0x48, "GamepadAxesCombo size mismatch");
static_assert(offsetof(GamepadAxesCombo, axisX) == 0x00, "GamepadAxesCombo::axisX offset mismatch");
static_assert(offsetof(GamepadAxesCombo, axisY) == 0x04, "GamepadAxesCombo::axisY offset mismatch");
static_assert(offsetof(GamepadAxesCombo, name)  == 0x08, "GamepadAxesCombo::name offset mismatch");

// ============================================================================
// Lookup Dispatchers (Retail 0x004e5ce0..0x004e5d0b | PDB 0x004e75e0..0x004e760c)
// ============================================================================
MenuCommandFn LookupMenuItemCommand(int commandID); // Retail: 0x004e5ce0 (SecuROM-wrapped) | PDB: 0x004e75e0
MenuProcessFn LookupMenuItemProcess(int processID); // Retail: 0x004e5cf0 | PDB: 0x004e75f0
MenuBooleanFn LookupBooleanFunction(int boolID);    // Retail: 0x004e5d00 | PDB: 0x004e7600

// ============================================================================
// Global Menu Commands
// ============================================================================
int  menucommand_none(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);                 // Retail: ICF 0x0042ef20 | PDB: 0x00412a80
int  menucommand_CloseMenu(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);            // Retail: 0x004e4180 | PDB: 0x004e5b00
int  menucommand_OpenMenu(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);             // Retail: 0x004e41d0 | PDB: 0x004e5b50
int  menucommand_PushScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);           // Retail: 0x004e4220 | PDB: 0x004e5ba0
void DoDumpAllLevelsAndInstances();                                                                               // Retail: 0x004e4260 | PDB: 0x004e5be0
int  menucommand_DumpAndPushScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);    // Retail: 0x004e42e0 | PDB: 0x004e5c60
int  menucommand_PopScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);            // Retail: 0x004e4320 | PDB: 0x004e5ca0
int  menucommand_CloseScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);          // Retail: 0x004e4360 | PDB: 0x004e5ce0
int  menucommand_DialogYes(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);            // Retail: 0x004e43a0 | PDB: 0x004e5d20
int  menucommand_DialogNo(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);             // Retail: 0x004e43d0 | PDB: 0x004e5d50
int  menucommand_SaveGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);             // Retail: 0x004e4400 | PDB: 0x004e5d80
int  menucommand_LoadGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);             // Retail: 0x004e4470 | PDB: 0x004e5df0
int  menucommand_QuitGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);             // Retail: 0x004e44b0 | PDB: 0x004e5e30
int  menucommand_QuitToMansion(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);        // Retail: 0x004e4510 | PDB: 0x004e5e90
int  menucommand_ExitGame(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);             // Retail: 0x004e4560 | PDB: 0x004e5ee0
int  menucommand_SlideShow(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);            // Retail: 0x004e4580 | PDB: 0x004e5f00
int  menucommand_PlayCinematic(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);        // Retail: 0x004e45d0 | PDB: 0x004e5f50
int  menucommand_SkipCinematic(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);        // Retail: 0x004e4630 | PDB: 0x004e5fb0
int  menucommand_PlayMusic(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);            // Retail: 0x004e4670 | PDB: 0x004e5ff0
int  menucommand_StopMusicCloseScreen(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl); // Retail: 0x004e4730 | PDB: 0x004e60b0
int  menuCommand_ContinueLoadLevel(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);    // Retail: 0x004e4770 | PDB: 0x004e60f0
int  menucommand_LoadLevel(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);            // Retail: 0x004e47b0 | PDB: 0x004e6130
int  menuCommand_SetGameDifficulty(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);    // Retail: 0x004e48c0 | PDB: 0x004e6240
int  menucommand_LoadNextLevel(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);        // Retail: 0x004e4910 | PDB: 0x004e6290
int  menucommand_PopScreenAndUnpause(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);  // Retail: 0x004e4c20 | PDB: 0x004e65a0
int  menucommand_XboxPcStartup(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);        // Retail: 0x004e4c80 | PDB: 0x004e6600
int  menucommand_PcTestDisplayMode(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);    // Retail: 0x004e4cc0 | PDB: 0x004e6640
int  menucommand_PcCycleDisplayModeOption(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl); // Retail: 0x004e4d20 | PDB: 0x004e66a0
int  menucommand_PcUndoDisplayMode(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);    // Retail: 0x004e4d40 | PDB: 0x004e66c0
int  menucommand_PcRestoreDefaultControls(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl); // Retail: 0x004e4da0 | PDB: 0x004e6720
void SetCurrentAxesCombo();                                                                                       // Retail: 0x004e4e50 | PDB: 0x004e67d0
void ApplySelectedAxesCombo();                                                                                    // Retail: 0x004e4f20 | PDB: 0x004e6890
int  menucommand_PcCycleGamepadAxes(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);   // Retail: 0x004e5090 | PDB: 0x004e69b0
void SwitchToNextGenContent(void* userData);                                                                      // Retail: 0x004e51c0 | PDB: 0x004e6ae0
int  menucommand_PcSwitchNextgenContent(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl); // Retail: 0x004e51f0 | PDB: 0x004e6b10
void InitAxesComboList();                                                                                         // Retail: 0x004e5ee0 | PDB: 0x004e77e0
void InitGamepadList();                                                                                           // Retail: 0x004e60c0 (PC patch)
int  menucommand_PcCycleGamepad(UIMenu* menu, UIMenuItem* menuItem, int param, char* textParam, int ctrl);       // Retail: 0x004e6280 (PC patch)

// ============================================================================
// Menu Process Callbacks
// ============================================================================
int QuitToMansionProcess(int param);            // Retail: 0x004e5280 | PDB: 0x004e6ba0
int WaitQuitGameProcess(int param);             // Retail: 0x004e52c0 | PDB: 0x004e6be0
int WaitCloseScreenThenPushScreen(int param);   // Retail: 0x004e52f0 | PDB: 0x004e6c10
int WaitCloseScreenRefreshSaveGames(int param); // Retail: 0x004e5380 | PDB: 0x004e6ca0
int WaitPlayCinematicProcess(int param);        // Retail: 0x004e53a0 | PDB: 0x004e6cc0
int UpdateDisplayProcess(int param);            // Retail: 0x004e5410 | PDB: 0x004e6d30
int WaitCloseScreenSwitchCostume(int param);    // Retail: 0x004e63b0 | PDB: 0x004e79c0
int WaitCloseScreenDumpObjects(int param);      // Retail: 0x004e64e0 | PDB: 0x004e7af0

// ============================================================================
// Menu Boolean Predicates
// ============================================================================
bool AreDebugMenusEnabled(int param);           // Retail: 0x004e5430 | PDB: 0x004e6d50
bool IsMenuOpen(int param);                     // Retail: 0x004e5440 | PDB: 0x004e6d60
bool CanSaveGame(int param);                    // Retail: 0x004e5470 | PDB: 0x004e6d90
bool IsChronicleCinePlaying(int param);         // Retail: 0x004e5530 | PDB: 0x004e6e50
bool IsSkippableCinePlaying(int param);         // Retail: 0x004e5540 | PDB: 0x004e6e60
bool IsAnyBlockingCinePlaying(int param);       // Retail: 0x004e5580 | PDB: 0x004e6ea0
bool IsMissionLessEqual1(int param);            // Retail: 0x004e55b0 | PDB: 0x004e6ed0
bool IsMissionGreaterThan(int param);           // Retail: 0x004e55d0 | PDB: 0x004e6ef0
bool IsE3Build(int param);                      // Retail: 0x004e55f0 | PDB: 0x004e6f10
bool IsDemoBuild(int param);                    // Retail: 0x004e5600 | PDB: 0x004e6f20
bool IsFrontEnd(int param);                     // Retail: 0x004e5610 | PDB: 0x004e6f30
bool IsMansionLevel(int param);                 // Retail: 0x004e5620 | PDB: 0x004e6f40
bool IsMansionRestricted(int param);            // Retail: 0x004e56a0 | PDB: 0x004e6fc0
bool IsSavingGame(int param);                   // Retail: 0x004e56e0 | PDB: 0x004e7000
bool IsChapterPlayed(int param);                // Retail: 0x004e56f0 | PDB: 0x004e7010
bool IsPlayerGearSwitchable(int param);         // Retail: 0x004e5720 | PDB: 0x004e7040
bool IsPlayerPLSPresent(int param);             // Retail: 0x004e5740 | PDB: 0x004e7060
bool IsPlayerGrapplePresent(int param);         // Retail: 0x004e5780 | PDB: 0x004e70a0
bool IsPlayerBinocsPresent(int param);          // Retail: 0x004e57a0 | PDB: 0x004e70c0
bool IsGearGameValueFull(int param);            // Retail: 0x004e57c0 | PDB: 0x004e70e0
bool IsGameValueZero(int param);                // Retail: 0x004e5820 | PDB: 0x004e7140
bool IsGameValueLessThan100(int param);         // Retail: 0x004e5850 | PDB: 0x004e7170
bool IsFadeGroupZero(int param);                // Retail: 0x004e5880 | PDB: 0x004e71a0
bool IsGameFinished(int param);                 // Retail: 0x004e58a0 | PDB: 0x004e71c0
bool IsUnlockedByTextID(int param);             // Retail: 0x004e58c0 | PDB: 0x004e71e0
bool IsGameTextIDSet(int param);                // Retail: 0x004e58e0 | PDB: 0x004e7200
bool IsGoalCompleted(int param);                // Retail: 0x004e5910 | PDB: 0x004e7230
bool IsVehicleDirForward(int param);            // Retail: 0x004e5950 | PDB: 0x004e7270
bool IsVehicleUnit(int param);                  // Retail: 0x004e5970 | PDB: 0x004e7290
bool InBinocAnalyzeMode(int param);             // Retail: 0x004e59d0 | PDB: 0x004e72f0
bool XboxPcCanSave(int param);                  // Retail: 0x004e59e0 | PDB: 0x004e7300
bool XboxPcCanLoad(int param);                  // Retail: 0x004e5a00 | PDB: 0x004e7320
bool XboxPcAutosaveValid(int param);            // Retail: 0x004e5a40 | PDB: 0x004e7330
bool XboxPcAutosaveNotCompleted(int param);     // Retail: 0x004e5a50 | PDB: 0x004e7340
bool XboxPcAutosaveCompleted(int param);        // Retail: 0x004e5a80 | PDB: 0x004e7370
bool XboxPcIsTimeTrial(int param);              // Retail: 0x004e5ab0 | PDB: 0x004e73a0
bool XboxPcNormalPlay(int param);               // Retail: 0x004e5b30 | PDB: 0x004e7420
bool PcIsValidDisplaySetting(int param);        // Retail: 0x004e5bb0 | PDB: 0x004e74a0
bool PcHasRumble(int param);                    // Retail: 0x004e5cc0 | PDB: 0x004e75a0
bool CanLoadGame(int param);                    // Retail: 0x004e6500 | PDB: 0x004e7b10
bool IsSaveRewards(int param);                  // Retail: 0x004e6530 | PDB: 0x004e7b40
bool PcGamepadAxesEnabled(int param);           // Retail: 0x004e6590 | PDB: 0x004e75c0

// ICF constant-return predicates (PDB: 0x00450380 = false, 0x0061c550 = true)
bool IsPlatformXbox(int param);                 // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsPlatformPS2(int param);                  // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsNotNorthAmericanSKU(int param);          // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsMansionSaveSlotEnabled(int param);       // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsSaveGameSlotCompleted(int param);        // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsSaveGameSlotFilled(int param);           // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsSaveGameSlotEmpty(int param);            // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsSaveGameCorrupt(int param);              // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsNewSavePossible(int param);              // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IsSignedIntoXboxLive(int param);           // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool FriendIsOnline(int param);                 // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool FriendHasVoiceMessage(int param);          // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool FriendIsInvited(int param);                // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool MenuGameInvite(int param);                 // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool MenuFriendRequest(int param);              // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IngameGameInvite(int param);               // Retail: ICF 0x0042ef30 | PDB: 0x00450380
bool IngameFriendRequest(int param);            // Retail: ICF 0x0042ef30 | PDB: 0x00450380

bool IsControllerPresent(int param);            // Retail: ICF 0x0040fb80 | PDB: 0x0061c550
bool IsPlatformPC(int param);                   // Retail: ICF 0x0040fb80 | PDB: 0x0061c550
bool IsNotEuropeanSKU(int param);               // Retail: ICF 0x0040fb80 | PDB: 0x0061c550
bool CanLoadGameSlot(int param);                // Retail: ICF 0x0040fb80 | PDB: 0x0061c550

#endif // GAME_MENU_MENUCOMMAND_H
